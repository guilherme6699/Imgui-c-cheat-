#pragma once

#include <d3d11.h>
#include <dcomp.h>
#include <dxgi1_3.h>
#include <wrl/client.h>

#include <windows.h>

namespace nexys {

// -----------------------------------------------------------------------------
// DirectX 11 renderer using a composition swap chain + DirectComposition.
//
// The swap chain uses DXGI_ALPHA_MODE_PREMULTIPLIED and the back buffer is
// cleared to transparent black. Dear ImGui's standard DX11 blend state writes
// premultiplied colors when drawing into a transparent target, which lets the
// desktop show through the rounded corners and the drop shadow of the panel.
// -----------------------------------------------------------------------------
class D3D11Renderer {
public:
    bool Initialize(HWND hwnd, UINT width, UINT height);
    void Shutdown();
    void Resize(UINT width, UINT height);

    void BeginFrame();
    bool EndFrame();

    ID3D11Device* Device() const { return device_.Get(); }
    ID3D11DeviceContext* Context() const { return context_.Get(); }
    UINT Width() const { return width_; }
    UINT Height() const { return height_; }

private:
    bool CreateDevice();
    bool CreateSwapChain(UINT width, UINT height);
    bool CreateComposition();
    bool CreateRenderTarget();

    HWND hwnd_ = nullptr;
    UINT width_ = 0;
    UINT height_ = 0;

    Microsoft::WRL::ComPtr<ID3D11Device> device_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context_;
    Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain_;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTarget_;

    Microsoft::WRL::ComPtr<IDCompositionDevice> compositionDevice_;
    Microsoft::WRL::ComPtr<IDCompositionTarget> compositionTarget_;
    Microsoft::WRL::ComPtr<IDCompositionVisual> compositionVisual_;
};

} // namespace nexys
