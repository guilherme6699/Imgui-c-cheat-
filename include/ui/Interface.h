#pragma once

#include <array>

#include <imgui.h>

namespace nexys {

class OverlayWindow;

namespace ui {

// -----------------------------------------------------------------------------
// Interface
//
// Draws the complete Nexys External surface inside the transparent overlay
// window. There is no OS chrome: everything below - the panel, sidebar, top
// bar, cards, toggles and sliders - is hand drawn with the ImGui draw list.
// -----------------------------------------------------------------------------
class Interface {
public:
    void Draw(OverlayWindow& window);

private:
    void DrawSidebar(const ImVec2& panelPos, const ImVec2& panelSize);
    void DrawTopBar(const ImVec2& pos, const ImVec2& size);

    void DrawHome(const ImVec2& pos, const ImVec2& size);
    void DrawProfile(const ImVec2& pos, const ImVec2& size);
    void DrawControls(const ImVec2& pos, const ImVec2& size);
    void DrawAppearance(const ImVec2& pos, const ImVec2& size);
    void DrawSettings(const ImVec2& pos, const ImVec2& size,
                      OverlayWindow& window);

    void UpdateMetrics();

    // Rolling frame-time window used by the sparkline cards.
    std::array<float, 72> frameSamples_{};
    int   frameCount_ = 0;
    float fps_ = 0.0f;

    // Boot fade-in and content transition (tab = horizontal, page = rise).
    float bootTime_ = -1.0f;
    int   lastPage_ = -1;
    int   lastTab_ = -1;
    float pageAnim_ = 1.0f;
    float pageDir_ = 0.0f;

    // Dear ImGui always creates an implicit "Debug##Default" fallback window at
    // (60,60). If it ever sits above our root window it swallows hover and
    // clicks over the top-left of the panel, so we focus the root once at boot
    // to keep the fallback permanently behind it.
    bool  frontOnce_ = false;
};

} // namespace ui
} // namespace nexys
