#include "app/D3D11Renderer.h"

#include <iterator>

namespace nexys {

bool D3D11Renderer::CreateDevice() {
    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;

    const D3D_FEATURE_LEVEL levels11[] = {
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0
    };

    D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_0;
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
                                   levels11, static_cast<UINT>(std::size(levels11)),
                                   D3D11_SDK_VERSION,
                                   device_.ReleaseAndGetAddressOf(), &featureLevel,
                                   context_.ReleaseAndGetAddressOf());

    if (hr == E_INVALIDARG) {
        // D3D_FEATURE_LEVEL_11_1 is not recognized by very old runtimes.
        const D3D_FEATURE_LEVEL levels11_0[] = {
            D3D_FEATURE_LEVEL_11_0,
            D3D_FEATURE_LEVEL_10_1,
            D3D_FEATURE_LEVEL_10_0
        };
        hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
                               levels11_0, static_cast<UINT>(std::size(levels11_0)),
                               D3D11_SDK_VERSION,
                               device_.ReleaseAndGetAddressOf(), &featureLevel,
                               context_.ReleaseAndGetAddressOf());
    }

    if (FAILED(hr)) {
        // Software fallback (RDP / virtual machines / broken drivers).
        const D3D_FEATURE_LEVEL levelsWarp[] = { D3D_FEATURE_LEVEL_11_0 };
        hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags,
                               levelsWarp, static_cast<UINT>(std::size(levelsWarp)),
                               D3D11_SDK_VERSION,
                               device_.ReleaseAndGetAddressOf(), &featureLevel,
                               context_.ReleaseAndGetAddressOf());
    }

    return SUCCEEDED(hr) && device_ && context_;
}

bool D3D11Renderer::CreateSwapChain(UINT width, UINT height) {
    Microsoft::WRL::ComPtr<IDXGIDevice> dxgiDevice;
    if (FAILED(device_.As(&dxgiDevice))) return false;

    Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
    if (FAILED(dxgiDevice->GetAdapter(adapter.GetAddressOf()))) return false;

    Microsoft::WRL::ComPtr<IDXGIFactory2> factory;
    if (FAILED(adapter->GetParent(IID_PPV_ARGS(factory.GetAddressOf())))) return false;

    DXGI_SWAP_CHAIN_DESC1 desc = {};
    desc.Width = width;
    desc.Height = height;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.Stereo = FALSE;
    desc.SampleDesc.Count = 1;
    desc.SampleDesc.Quality = 0;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.Scaling = DXGI_SCALING_STRETCH;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    desc.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
    desc.Flags = 0;

    return SUCCEEDED(factory->CreateSwapChainForComposition(
        device_.Get(), &desc, nullptr, swapChain_.ReleaseAndGetAddressOf()));
}

bool D3D11Renderer::CreateComposition() {
    Microsoft::WRL::ComPtr<IDXGIDevice> dxgiDevice;
    if (FAILED(device_.As(&dxgiDevice))) return false;

    if (FAILED(DCompositionCreateDevice(dxgiDevice.Get(),
                                        IID_PPV_ARGS(compositionDevice_.ReleaseAndGetAddressOf())))) {
        return false;
    }

    if (FAILED(compositionDevice_->CreateTargetForHwnd(hwnd_, TRUE,
                                                      compositionTarget_.ReleaseAndGetAddressOf()))) {
        return false;
    }

    if (FAILED(compositionDevice_->CreateVisual(compositionVisual_.ReleaseAndGetAddressOf()))) {
        return false;
    }

    if (FAILED(compositionVisual_->SetContent(swapChain_.Get()))) return false;

    if (FAILED(compositionTarget_->SetRoot(compositionVisual_.Get()))) return false;
    if (FAILED(compositionDevice_->Commit())) return false;

    return true;
}

bool D3D11Renderer::CreateRenderTarget() {
    Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
    if (FAILED(swapChain_->GetBuffer(0, IID_PPV_ARGS(backBuffer.ReleaseAndGetAddressOf())))) {
        return false;
    }

    renderTarget_.Reset();
    return SUCCEEDED(device_->CreateRenderTargetView(backBuffer.Get(), nullptr,
                                                     renderTarget_.ReleaseAndGetAddressOf()));
}

bool D3D11Renderer::Initialize(HWND hwnd, UINT width, UINT height) {
    hwnd_ = hwnd;
    width_ = width;
    height_ = height;

    if (!CreateDevice()) return false;
    if (!CreateSwapChain(width, height)) return false;
    if (!CreateComposition()) return false;
    if (!CreateRenderTarget()) return false;

    return true;
}

void D3D11Renderer::Shutdown() {
    if (context_) context_->ClearState();
    renderTarget_.Reset();
    compositionVisual_.Reset();
    compositionTarget_.Reset();
    compositionDevice_.Reset();
    swapChain_.Reset();
    context_.Reset();
    device_.Reset();
    hwnd_ = nullptr;
    width_ = 0;
    height_ = 0;
}

void D3D11Renderer::Resize(UINT width, UINT height) {
    if (!swapChain_ || !device_ || !context_) return;
    if (width == 0 || height == 0) return;
    if (width == width_ && height == height_) return;

    context_->OMSetRenderTargets(0, nullptr, nullptr);
    renderTarget_.Reset();

    const HRESULT hr = swapChain_->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
    if (FAILED(hr)) return;

    width_ = width;
    height_ = height;
    if (!CreateRenderTarget()) return;

    // The visual still references the same swap chain object, but committing
    // makes the new surface available immediately to the compositor.
    if (compositionDevice_) compositionDevice_->Commit();
}

void D3D11Renderer::BeginFrame() {
    if (!context_ || !renderTarget_) return;

    // Fully transparent outside the panel and its shadow.
    const float clearColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    context_->OMSetRenderTargets(1, renderTarget_.GetAddressOf(), nullptr);
    context_->ClearRenderTargetView(renderTarget_.Get(), clearColor);

    D3D11_VIEWPORT viewport = {};
    viewport.TopLeftX = 0.0f;
    viewport.TopLeftY = 0.0f;
    viewport.Width = static_cast<float>(width_);
    viewport.Height = static_cast<float>(height_);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    context_->RSSetViewports(1, &viewport);
}

bool D3D11Renderer::EndFrame() {
    if (!swapChain_) return false;

    const HRESULT hr = swapChain_->Present(1, 0);
    if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) {
        return false;
    }
    return SUCCEEDED(hr) || hr == DXGI_STATUS_OCCLUDED;
}

} // namespace nexys
