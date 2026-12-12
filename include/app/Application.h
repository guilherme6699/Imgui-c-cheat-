#pragma once

#include <windows.h>

#include <memory>

#include "app/D3D11Renderer.h"
#include "app/OverlayWindow.h"

namespace nexys {

namespace ui {
class Interface;
}

// -----------------------------------------------------------------------------
// Application
//
// Owns the lifetime of every subsystem:
//   1. Computes a DPI/fit scale so the 1180x740 design always fits the screen.
//   2. Creates the borderless, always-on-top overlay window.
//   3. Brings up DirectX 11 + DirectComposition.
//   4. Creates the Dear ImGui context and the Win32/DX11 backends.
//   5. Runs the message + render loop and tears everything down in reverse.
// -----------------------------------------------------------------------------
class Application {
public:
    Application();
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    bool Initialize(HINSTANCE instance);
    int  Run();
    void Shutdown();

private:
    bool CreateImGui();

    HINSTANCE instance_ = nullptr;
    OverlayWindow window_;
    D3D11Renderer renderer_;
    std::unique_ptr<ui::Interface> interface_;

    bool comReady_ = false;
    bool rendererReady_ = false;
    bool imguiReady_ = false;
};

} // namespace nexys
