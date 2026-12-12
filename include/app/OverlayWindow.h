#pragma once

#include <windows.h>

namespace nexys {

// -----------------------------------------------------------------------------
// Borderless, always-on-top overlay window.
//
// - WS_POPUP, no caption / thick frame / system menu.
// - WS_EX_TOOLWINDOW (hidden from taskbar and Alt+Tab).
// - WS_EX_NOREDIRECTIONBITMAP because all pixels are presented through
//   DirectComposition with per-pixel alpha.
// - WM_SYSCOMMAND is filtered so the window cannot be minimized, maximized,
//   restored or closed with Alt+F4. Closing is only possible through
//   RequestClose(), which is called by the explicit "Encerrar" action.
// -----------------------------------------------------------------------------
class OverlayWindow {
public:
    OverlayWindow() = default;
    ~OverlayWindow();

    bool Create(HINSTANCE instance, int x, int y, int width, int height);
    void Show();
    void Destroy();

    HWND Handle() const { return hwnd_; }
    bool IsDragging() const { return dragging_; }
    bool CloseRequested() const { return closeAllowed_; }

    // Explicit close path used by the Settings page.
    void RequestClose();

    // Window move. Call once per frame after the UI has been submitted. When
    // "allowDragRegionHovered" is true (cursor over the panel and not over any
    // interactive item or popup), pressing the left button starts moving the
    // borderless window. The cursor is left untouched, exactly like the other
    // overlays in this workspace.
    //
    // "cursorInsidePanel" is latched on the leading edge of the press and is
    // measured from the real OS cursor, so the first click still works before
    // the overlay receives focus (ImGui reports no mouse position until then).
    void UpdateWindowDrag(bool allowDragRegionHovered, bool cursorInsidePanel);
    void EndDrag();

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    HWND hwnd_ = nullptr;
    HINSTANCE instance_ = nullptr;
    int fixedWidth_ = 0;
    int fixedHeight_ = 0;
    bool closeAllowed_ = false;

    bool dragging_ = false;
    bool previousLeftDown_ = false;
    bool pressPending_ = false;
    POINT dragStartCursor_ = {};
    RECT  dragStartRect_ = {};
};

} // namespace nexys
