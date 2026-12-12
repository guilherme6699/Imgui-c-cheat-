#include "app/OverlayWindow.h"

#include <imgui_impl_win32.h>

#include <dwmapi.h>

#include <algorithm>

// The Dear ImGui backend intentionally keeps this declaration inside an
// "#if 0" block (to avoid forcing <windows.h> on every include). The official
// integration guide is to forward declare it in the file that needs it.
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg,
                                                             WPARAM wParam, LPARAM lParam);

#ifndef WS_EX_NOREDIRECTIONBITMAP
#define WS_EX_NOREDIRECTIONBITMAP 0x00200000L
#endif

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif

#ifndef DWMWCP_DONOTROUND
#define DWMWCP_DONOTROUND 1
#endif

namespace nexys {
namespace {

constexpr wchar_t kWindowClass[] = L"NexysExternalOverlayWindow";

} // namespace

OverlayWindow::~OverlayWindow() {
    Destroy();
}

bool OverlayWindow::Create(HINSTANCE instance, int x, int y, int width, int height) {
    instance_ = instance;
    fixedWidth_ = width;
    fixedHeight_ = height;

    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_DBLCLKS;
    wc.lpfnWndProc   = &OverlayWindow::WndProc;
    wc.hInstance     = instance;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr; // no system background: DirectComposition owns the pixels
    wc.lpszClassName = kWindowClass;

    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    const DWORD style = WS_POPUP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;
    const DWORD exStyle = WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOREDIRECTIONBITMAP;

    hwnd_ = CreateWindowExW(exStyle, kWindowClass, L"Nexys External",
                            style, x, y, width, height,
                            nullptr, nullptr, instance, this);
    if (!hwnd_) return false;

    // No Windows 11 rounded corners or dark frame around our composition.
    const BOOL dark = TRUE;
    DwmSetWindowAttribute(hwnd_, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));

    const DWORD corner = DWMWCP_DONOTROUND;
    DwmSetWindowAttribute(hwnd_, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));

    SetWindowPos(hwnd_, HWND_TOPMOST, x, y, width, height,
                 SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    return true;
}

void OverlayWindow::Show() {
    if (!hwnd_) return;
    ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
    SetWindowPos(hwnd_, HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void OverlayWindow::Destroy() {
    if (hwnd_) {
        EndDrag();
        HWND hwnd = hwnd_;
        hwnd_ = nullptr;
        DestroyWindow(hwnd);
    }
}

void OverlayWindow::RequestClose() {
    closeAllowed_ = true;
    EndDrag();
    if (hwnd_) PostMessageW(hwnd_, WM_CLOSE, 0, 0);
}

void OverlayWindow::UpdateWindowDrag(bool allowDragRegionHovered, bool cursorInsidePanel) {
    if (!hwnd_) return;

    // GetAsyncKeyState is used instead of ImGui's item state so the drag keeps
    // tracking even while the window is being moved under the cursor.
    const bool leftDown = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;

    if (!dragging_) {
        if (!leftDown) {
            previousLeftDown_ = false;
            pressPending_ = false;
            return;
        }

        if (!previousLeftDown_) {
            // Leading edge of the press: remember whether it began over the
            // panel. Using the OS cursor (not io.MousePos) makes the very first
            // click work even when the overlay is not focused yet.
            previousLeftDown_ = true;
            pressPending_ = cursorInsidePanel;
        }

        if (!pressPending_) return;

        // Wait until ImGui confirms the cursor is over empty panel space. While
        // the window is gaining focus this can take a frame; while the cursor
        // is over a widget it never becomes true, so clicks are not stolen.
        if (!allowDragRegionHovered) return;

        pressPending_ = false;
        dragging_ = true;
        GetCursorPos(&dragStartCursor_);
        GetWindowRect(hwnd_, &dragStartRect_);
        return;
    }

    previousLeftDown_ = leftDown;
    if (!leftDown) {
        EndDrag();
        return;
    }

    POINT cursor = {};
    if (!GetCursorPos(&cursor)) return;

    int x = dragStartRect_.left + (cursor.x - dragStartCursor_.x);
    int y = dragStartRect_.top + (cursor.y - dragStartCursor_.y);

    // Never let the overlay be dragged completely off the desktop.
    const int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
    const int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    const int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    const int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (vw > 0 && vh > 0) {
        const int keepVisible = 96;
        x = std::clamp(x, vx + keepVisible - fixedWidth_, vx + vw - keepVisible);
        y = std::clamp(y, vy + keepVisible - fixedHeight_, vy + vh - keepVisible);
    }

    SetWindowPos(hwnd_, nullptr, x, y, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSENDCHANGING);
}

void OverlayWindow::EndDrag() {
    dragging_ = false;
    previousLeftDown_ = false;
    pressPending_ = false;
}

LRESULT CALLBACK OverlayWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // Let Dear ImGui receive input first.
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam))
        return TRUE;

    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }

    auto* self = reinterpret_cast<OverlayWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self) return self->HandleMessage(hwnd, msg, wParam, lParam);
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT OverlayWindow::HandleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_NCCALCSIZE:
        // Remove any non-client area (even for WS_POPUP this keeps it explicit).
        if (wParam == TRUE) return 0;
        break;

    case WM_NCACTIVATE:
        return TRUE;

    case WM_NCPAINT:
        return 0;

    case WM_NCHITTEST:
        // Always client: no thick frame, no resize handles.
        return HTCLIENT;

    case WM_GETMINMAXINFO: {
        auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
        info->ptMinTrackSize.x = fixedWidth_;
        info->ptMinTrackSize.y = fixedHeight_;
        info->ptMaxTrackSize.x = fixedWidth_;
        info->ptMaxTrackSize.y = fixedHeight_;
        return 0;
    }

    case WM_SYSCOMMAND: {
        const WPARAM command = wParam & 0xFFF0;
        if (command == SC_MINIMIZE || command == SC_MAXIMIZE ||
            command == SC_RESTORE || command == SC_MOVE || command == SC_CLOSE) {
            return 0;
        }
        break;
    }

    case WM_CLOSE:
        if (closeAllowed_) {
            DestroyWindow(hwnd);
            return 0;
        }
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_MOUSEACTIVATE:
        return MA_ACTIVATE;

    default:
        break;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace nexys
