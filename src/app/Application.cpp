#include "app/Application.h"

#include <objbase.h>

#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#include <algorithm>
#include <cmath>

#include "config/Config.h"
#include "ui/Interface.h"
#include "ui/Theme.h"

namespace nexys {
namespace {

// Physical pixels per design unit on the primary monitor (96 DPI = 1.0).
float SystemDpiScale() {
    HDC dc = GetDC(nullptr);
    const int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSX) : 96;
    if (dc) ReleaseDC(nullptr, dc);
    return (dpi > 0) ? static_cast<float>(dpi) / 96.0f : 1.0f;
}

} // namespace

Application::Application() = default;

Application::~Application() {
    Shutdown();
}

bool Application::Initialize(HINSTANCE instance) {
    instance_ = instance;

    // Per-monitor V2 awareness (falls back automatically on older systems).
    ImGui_ImplWin32_EnableDpiAwareness();

    // DComposition is COM based; apartment-threaded is enough for the UI thread.
    if (SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) {
        comReady_ = true;
    }

    // ---- Scale -----------------------------------------------------------
    // The panel is authored at 96 DPI. We respect the monitor DPI but never let
    // the overlay grow larger than the available work area.
    const float designW = config::kPanelWidth + config::kShadowMargin * 2.0f;
    const float designH = config::kPanelHeight + config::kShadowMargin * 2.0f;

    RECT work = { 0, 0, 1920, 1080 };
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    const float availW = static_cast<float>(work.right - work.left);
    const float availH = static_cast<float>(work.bottom - work.top);

    const float dpiScale = SystemDpiScale();
    const float fitScale = std::min((availW - 40.0f) / designW,
                                    (availH - 40.0f) / designH);
    float scale = std::min(dpiScale, fitScale);
    scale = std::clamp(scale, 0.60f, 2.50f);
    ui::SetScale(scale);

    const int width  = static_cast<int>(std::lround(designW * scale));
    const int height = static_cast<int>(std::lround(designH * scale));
    const int x = work.left + (static_cast<int>(availW) - width) / 2;
    const int y = work.top + (static_cast<int>(availH) - height) / 2;

    // ---- Window ----------------------------------------------------------
    if (!window_.Create(instance, x, y, width, height)) {
        return false;
    }

    // ---- Renderer --------------------------------------------------------
    if (!renderer_.Initialize(window_.Handle(),
                              static_cast<UINT>(width),
                              static_cast<UINT>(height))) {
        return false;
    }
    rendererReady_ = true;

    // ---- Dear ImGui ------------------------------------------------------
    if (!CreateImGui()) {
        return false;
    }

    window_.Show();
    return true;
}

bool Application::CreateImGui() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; // no imgui.ini next to the executable
    io.LogFilename = nullptr;
    // Keep keyboard input for the text fields: navigation never captures it,
    // which matches the other overlays in this workspace and avoids stray
    // focus/highlight artefacts while typing.
    io.ConfigFlags |= ImGuiConfigFlags_NavNoCaptureKeyboard;
    io.ConfigFlags &= ~ImGuiConfigFlags_ViewportsEnable;
    io.ConfigWindowsMoveFromTitleBarOnly = true;

    if (!ImGui_ImplWin32_Init(window_.Handle())) {
        return false;
    }
    if (!ImGui_ImplDX11_Init(renderer_.Device(), renderer_.Context())) {
        return false;
    }

    ui::ApplyStyle();
    if (!ui::LoadFonts(ui::Scale())) {
        // LoadFonts already falls back to the built-in font when the TTF files
        // are missing, so this is not fatal.
    }

    interface_ = std::make_unique<ui::Interface>();
    imguiReady_ = true;
    return true;
}

int Application::Run() {
    MSG msg = {};
    bool running = true;

    while (running) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                running = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        if (!running) break;
        if (!window_.Handle() || !IsWindow(window_.Handle())) break;

        // Clear the transparent back buffer first, then let ImGui fill it.
        renderer_.BeginFrame();

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        if (interface_) {
            interface_->Draw(window_);
        }

        ImGui::Render();
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        if (!renderer_.EndFrame()) {
            break; // device removed / reset
        }
    }

    return 0;
}

void Application::Shutdown() {
    interface_.reset();

    if (imguiReady_) {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        imguiReady_ = false;
    }

    if (rendererReady_) {
        renderer_.Shutdown();
        rendererReady_ = false;
    }

    window_.Destroy();

    if (comReady_) {
        CoUninitialize();
        comReady_ = false;
    }
}

} // namespace nexys
