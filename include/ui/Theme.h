#pragma once

#include <imgui.h>
#include <string>

namespace nexys::ui {

// -----------------------------------------------------------------------------
// Font Awesome 6 Solid glyphs used across the interface.
// -----------------------------------------------------------------------------
namespace Icons {
inline constexpr const char* Home        = u8"\uf015";
inline constexpr const char* User        = u8"\uf007";
inline constexpr const char* Gamepad     = u8"\uf11b";
inline constexpr const char* Palette     = u8"\uf53f";
inline constexpr const char* Gear        = u8"\uf013";
inline constexpr const char* Search      = u8"\uf002";
inline constexpr const char* ChevronDown = u8"\uf078";
inline constexpr const char* Check       = u8"\uf00c";
inline constexpr const char* Sliders     = u8"\uf1de";
inline constexpr const char* Bolt        = u8"\uf0e7";
inline constexpr const char* Keyboard    = u8"\uf11c";
inline constexpr const char* ChartLine   = u8"\uf201";
inline constexpr const char* Monitor     = u8"\uf108";
inline constexpr const char* Layers      = u8"\uf5fd";
inline constexpr const char* Clock       = u8"\uf017";
inline constexpr const char* Shield      = u8"\uf3ed";
inline constexpr const char* Circle      = u8"\uf111";
inline constexpr const char* CircleCheck = u8"\uf058";
inline constexpr const char* Sparkles    = u8"\uf890";
inline constexpr const char* Mouse       = u8"\uf245";
inline constexpr const char* Crosshairs  = u8"\uf05b";
inline constexpr const char* Terminal    = u8"\uf120";
inline constexpr const char* Server      = u8"\uf233";
inline constexpr const char* Wifi        = u8"\uf1eb";
inline constexpr const char* Eye         = u8"\uf06e";
inline constexpr const char* Lock        = u8"\uf023";
inline constexpr const char* Power       = u8"\uf011";
inline constexpr const char* Info        = u8"\uf05a";
} // namespace Icons

struct Palette {
    ImVec4 bg;          // #0D0F12
    ImVec4 panel;       // #111316
    ImVec4 surface;     // #15171B
    ImVec4 card;        // #15171B
    ImVec4 cardHover;   // #191C21
    ImVec4 control;     // #24272C
    ImVec4 controlHover;
    ImVec4 border;      // #24272C
    ImVec4 borderSoft;
    ImVec4 text;        // #E8E8E8
    ImVec4 muted;       // #777B83
    ImVec4 dim;
    ImVec4 accent;      // #E8E8E8 by default
    ImVec4 success;
    ImVec4 warning;
    ImVec4 danger;
    ImVec4 shadow;
};

struct Fonts {
    ImFont* body      = nullptr;
    ImFont* caption   = nullptr; // ("small" is a legacy macro on Windows)
    ImFont* tiny      = nullptr;
    ImFont* title     = nullptr;
    ImFont* logo      = nullptr;
    ImFont* icon      = nullptr;
    ImFont* iconSmall = nullptr;
};

// ---- Scale / palette / fonts ------------------------------------------------
float   Scale();
void    SetScale(float scale);
float   Px(float designUnits);

Palette& Colors();
Fonts&   GetFonts();
ImVec4   Mix(const ImVec4& a, const ImVec4& b, float t);
ImU32    U32(const ImVec4& color, float alphaMul = 1.0f);
ImU32    MixU32(ImU32 a, ImU32 b, float t);

// ---- Fade alpha used by all hand-drawn primitives ---------------------------
float& GlobalAlpha();

// ---- Motion helpers ---------------------------------------------------------
bool  MotionEnabled();
void  SetMotionEnabled(bool enabled);
bool  HoverEnabled();
void  SetHoverEnabled(bool enabled);
float MotionSpeed();
void  SetMotionSpeed(float percent);
int   EaseMode();
void  SetEaseMode(int mode);

float EaseOutCubic(float t);
float EaseInOutCubic(float t);
float AnimTo(float current, float target, float dt, float duration);
float AnimHover(float current, float target, float dt);

// ---- Style / assets ---------------------------------------------------------
void ApplyStyle();
bool LoadFonts(float scale);
std::string AssetPath(const std::string& relative);

// ---- Text helpers -----------------------------------------------------------
void DrawTextSpaced(ImDrawList* drawList, ImFont* font, ImVec2 pos, ImU32 color,
                    const char* text, float spacing = 1.0f);
void DrawTextCentered(ImDrawList* drawList, ImFont* font, ImVec2 center,
                      ImU32 color, const char* text);

} // namespace nexys::ui
