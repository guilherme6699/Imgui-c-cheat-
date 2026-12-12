#include "ui/Theme.h"

#include <algorithm>
#include <cmath>
#include <filesystem>

#include <windows.h>

namespace nexys::ui {
namespace {

ImVec4 Hex(const char* value, float alpha = 1.0f) {
    if (!value) return ImVec4(1, 0, 1, 1);
    if (value[0] == '#') ++value;
    unsigned int v = 0;
    for (int i = 0; i < 6 && value[i]; ++i) {
        const char c = value[i];
        unsigned int nibble = 0;
        if (c >= '0' && c <= '9') nibble = static_cast<unsigned int>(c - '0');
        else if (c >= 'a' && c <= 'f') nibble = 10u + static_cast<unsigned int>(c - 'a');
        else if (c >= 'A' && c <= 'F') nibble = 10u + static_cast<unsigned int>(c - 'A');
        else break;
        v = (v << 4) | nibble;
    }
    return ImVec4(((v >> 16) & 0xFF) / 255.0f,
                  ((v >> 8) & 0xFF) / 255.0f,
                  (v & 0xFF) / 255.0f,
                  alpha);
}

Palette MakePalette() {
    Palette p{};
    // Neutral dark greys: every channel is balanced so the surface never picks
    // up the cold blue cast the old palette had (#0D0F12, #111316, ...).
    p.bg         = Hex("#0C0C0C");
    p.panel      = Hex("#101010");
    p.surface    = Hex("#141414");
    p.card       = Hex("#141414");
    p.cardHover  = Hex("#181818");
    p.control    = Hex("#232323");
    p.controlHover = Hex("#2B2B2B");
    p.border     = Hex("#232323");
    p.borderSoft = Hex("#191919");
    p.text       = Hex("#E8E8E8");
    p.muted      = Hex("#7A7A7A");
    p.dim        = Hex("#585858");
    p.accent     = Hex("#E8E8E8");
    p.success    = Hex("#7ED6A5");
    p.warning    = Hex("#E6C07A");
    p.danger     = Hex("#E06C75");
    p.shadow     = ImVec4(0.0f, 0.0f, 0.0f, 1.0f);
    return p;
}

float g_scale = 1.0f;
float g_globalAlpha = 1.0f;

bool  g_motion = true;
bool  g_hover = true;
float g_motionSpeed = 100.0f;
int   g_easeMode = 0;

Palette g_palette = MakePalette();
Fonts   g_fonts;

ImVector<ImWchar> g_iconRanges;

void AddIcon(ImFontGlyphRangesBuilder& builder, const char* icon) {
    if (icon && icon[0]) builder.AddText(icon);
}

// Length in bytes of the UTF-8 sequence that starts with "lead". Invalid
// bytes are treated as single-byte characters so the walk always advances.
int Utf8SequenceLength(unsigned char lead) {
    if ((lead & 0x80u) == 0x00u) return 1;
    if ((lead & 0xE0u) == 0xC0u) return 2;
    if ((lead & 0xF0u) == 0xE0u) return 3;
    if ((lead & 0xF8u) == 0xF0u) return 4;
    return 1;
}

} // namespace

float Scale() { return g_scale; }
void  SetScale(float scale) { g_scale = (scale > 0.1f) ? scale : 1.0f; }
float Px(float designUnits) { return designUnits * g_scale; }

Palette& Colors() { return g_palette; }
Fonts&   GetFonts() { return g_fonts; }

ImVec4 Mix(const ImVec4& a, const ImVec4& b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return ImVec4(a.x + (b.x - a.x) * t,
                  a.y + (b.y - a.y) * t,
                  a.z + (b.z - a.z) * t,
                  a.w + (b.w - a.w) * t);
}

ImU32 U32(const ImVec4& color, float alphaMul) {
    ImVec4 c = color;
    c.w *= g_globalAlpha * alphaMul;
    return ImGui::ColorConvertFloat4ToU32(c);
}

ImU32 MixU32(ImU32 a, ImU32 b, float t) {
    const ImVec4 ca = ImGui::ColorConvertU32ToFloat4(a);
    const ImVec4 cb = ImGui::ColorConvertU32ToFloat4(b);
    return ImGui::ColorConvertFloat4ToU32(Mix(ca, cb, t));
}

float& GlobalAlpha() { return g_globalAlpha; }

bool  MotionEnabled() { return g_motion; }
void  SetMotionEnabled(bool enabled) { g_motion = enabled; }
bool  HoverEnabled() { return g_hover; }
void  SetHoverEnabled(bool enabled) { g_hover = enabled; }
float MotionSpeed() { return g_motionSpeed; }
void  SetMotionSpeed(float percent) { g_motionSpeed = std::clamp(percent, 25.0f, 300.0f); }
int   EaseMode() { return g_easeMode; }
void  SetEaseMode(int mode) { g_easeMode = std::clamp(mode, 0, 2); }

float EaseOutCubic(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    const float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

float EaseInOutCubic(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return (t < 0.5f) ? (4.0f * t * t * t)
                      : (1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f);
}

float AnimTo(float current, float target, float dt, float duration) {
    if (!g_motion) return target;
    if (duration <= 0.0001f) return target;
    dt = std::clamp(dt, 0.0f, 0.1f);

    // Motion speed 100% = reference timing. Higher values make it snappier.
    const float speedFactor = std::max(0.25f, g_motionSpeed / 100.0f);
    const float scaledDuration = duration / speedFactor;

    if (g_easeMode == 2) {
        const float step = dt / scaledDuration;
        if (target > current) return std::min(target, current + step);
        return std::max(target, current - step);
    }

    // Exponential approach gives a smooth ease-out that settles in ~duration.
    const float tau = std::max(0.001f, scaledDuration * 0.32f);
    float factor = 1.0f - std::exp(-dt / tau);
    if (g_easeMode == 1) factor *= factor; // softer start
    return current + (target - current) * factor;
}

float AnimHover(float current, float target, float dt) {
    if (!g_hover) return target;
    return AnimTo(current, target, dt, 0.16f);
}

void ApplyStyle() {
    ImGuiStyle& style = ImGui::GetStyle();
    ImGui::StyleColorsDark();

    style.WindowPadding      = ImVec2(0.0f, 0.0f);
    style.FramePadding       = ImVec2(Px(10.0f), Px(6.0f));
    style.ItemSpacing        = ImVec2(Px(8.0f), Px(8.0f));
    style.ItemInnerSpacing   = ImVec2(Px(6.0f), Px(4.0f));
    style.CellPadding        = ImVec2(Px(4.0f), Px(2.0f));
    style.IndentSpacing      = Px(16.0f);
    style.ScrollbarSize      = Px(9.0f);
    style.GrabMinSize        = Px(9.0f);

    style.WindowBorderSize   = 0.0f;
    style.ChildBorderSize    = 0.0f;
    style.PopupBorderSize    = 1.0f;
    style.FrameBorderSize    = 0.0f;
    style.TabBorderSize      = 0.0f;

    style.WindowRounding     = 0.0f;
    style.ChildRounding      = 0.0f;
    style.FrameRounding      = Px(8.0f);
    style.PopupRounding      = Px(10.0f);
    style.ScrollbarRounding  = Px(6.0f);
    style.GrabRounding       = Px(6.0f);
    style.TabRounding        = Px(8.0f);

    style.WindowMinSize      = ImVec2(Px(10.0f), Px(10.0f));
    style.AntiAliasedLines   = true;
    style.AntiAliasedLinesUseTex = true;
    style.AntiAliasedFill    = true;

    const ImVec4 transparent(0, 0, 0, 0);
    const Palette& p = g_palette;
    ImVec4* c = style.Colors;

    c[ImGuiCol_Text]                  = p.text;
    c[ImGuiCol_TextDisabled]          = p.muted;
    c[ImGuiCol_WindowBg]              = transparent;
    c[ImGuiCol_ChildBg]               = transparent;
    c[ImGuiCol_PopupBg]               = p.surface;
    c[ImGuiCol_Border]                = p.border;
    c[ImGuiCol_BorderShadow]          = transparent;

    c[ImGuiCol_FrameBg]               = p.control;
    c[ImGuiCol_FrameBgHovered]        = p.controlHover;
    c[ImGuiCol_FrameBgActive]         = p.controlHover;
    c[ImGuiCol_TitleBg]               = transparent;
    c[ImGuiCol_TitleBgActive]         = transparent;
    c[ImGuiCol_TitleBgCollapsed]      = transparent;
    c[ImGuiCol_MenuBarBg]             = transparent;
    c[ImGuiCol_ScrollbarBg]           = transparent;
    c[ImGuiCol_ScrollbarGrab]         = p.control;
    c[ImGuiCol_ScrollbarGrabHovered]  = p.controlHover;
    c[ImGuiCol_ScrollbarGrabActive]   = p.muted;
    c[ImGuiCol_CheckMark]             = p.accent;
    c[ImGuiCol_SliderGrab]            = p.accent;
    c[ImGuiCol_SliderGrabActive]      = p.text;
    c[ImGuiCol_Button]                = p.control;
    c[ImGuiCol_ButtonHovered]         = p.controlHover;
    c[ImGuiCol_ButtonActive]          = p.border;
    c[ImGuiCol_Header]                = p.control;
    c[ImGuiCol_HeaderHovered]         = p.controlHover;
    c[ImGuiCol_HeaderActive]          = p.border;
    c[ImGuiCol_Separator]             = p.borderSoft;
    c[ImGuiCol_SeparatorHovered]      = p.border;
    c[ImGuiCol_SeparatorActive]       = p.muted;
    c[ImGuiCol_ResizeGrip]            = transparent;
    c[ImGuiCol_ResizeGripHovered]     = transparent;
    c[ImGuiCol_ResizeGripActive]      = transparent;
    c[ImGuiCol_Tab]                   = transparent;
    c[ImGuiCol_TabHovered]            = p.control;
    c[ImGuiCol_TabSelected]           = p.control;
    c[ImGuiCol_TabSelectedOverline]   = p.accent;
    c[ImGuiCol_TabDimmed]             = transparent;
    c[ImGuiCol_TabDimmedSelected]     = p.control;
    c[ImGuiCol_PlotLines]             = p.accent;
    c[ImGuiCol_PlotLinesHovered]      = p.text;
    c[ImGuiCol_PlotHistogram]         = p.accent;
    c[ImGuiCol_PlotHistogramHovered]  = p.text;
    c[ImGuiCol_TableHeaderBg]         = p.surface;
    c[ImGuiCol_TableBorderStrong]     = p.border;
    c[ImGuiCol_TableBorderLight]      = p.borderSoft;
    c[ImGuiCol_TableRowBg]            = transparent;
    c[ImGuiCol_TableRowBgAlt]         = ImVec4(1, 1, 1, 0.015f);
    c[ImGuiCol_TextSelectedBg]        = ImVec4(p.accent.x, p.accent.y, p.accent.z, 0.22f);
    c[ImGuiCol_DragDropTarget]        = p.accent;
    c[ImGuiCol_NavCursor]             = p.accent;
    c[ImGuiCol_NavWindowingHighlight] = p.accent;
    c[ImGuiCol_NavWindowingDimBg]     = ImVec4(0, 0, 0, 0.35f);
    c[ImGuiCol_ModalWindowDimBg]      = ImVec4(0, 0, 0, 0.35f);
}

std::string AssetPath(const std::string& relative) {
    std::filesystem::path exeDir;
    wchar_t buffer[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (length > 0) {
        exeDir = std::filesystem::path(std::wstring(buffer, buffer + length)).parent_path();
    }

    if (!exeDir.empty()) {
        const auto besideExe = exeDir / std::filesystem::path(relative);
        if (std::filesystem::exists(besideExe)) return besideExe.string();
    }

    std::error_code ec;
    const auto cwd = std::filesystem::current_path(ec);
    if (!ec) {
        const auto fromCwd = cwd / std::filesystem::path(relative);
        if (std::filesystem::exists(fromCwd)) return fromCwd.string();
    }

    return (exeDir / std::filesystem::path(relative)).string();
}

bool LoadFonts(float scale) {
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();

    ImFontGlyphRangesBuilder iconBuilder;
    AddIcon(iconBuilder, Icons::Home);
    AddIcon(iconBuilder, Icons::User);
    AddIcon(iconBuilder, Icons::Gamepad);
    AddIcon(iconBuilder, Icons::Palette);
    AddIcon(iconBuilder, Icons::Gear);
    AddIcon(iconBuilder, Icons::Search);
    AddIcon(iconBuilder, Icons::ChevronDown);
    AddIcon(iconBuilder, Icons::Check);
    AddIcon(iconBuilder, Icons::Sliders);
    AddIcon(iconBuilder, Icons::Bolt);
    AddIcon(iconBuilder, Icons::Keyboard);
    AddIcon(iconBuilder, Icons::ChartLine);
    AddIcon(iconBuilder, Icons::Monitor);
    AddIcon(iconBuilder, Icons::Layers);
    AddIcon(iconBuilder, Icons::Clock);
    AddIcon(iconBuilder, Icons::Shield);
    AddIcon(iconBuilder, Icons::Circle);
    AddIcon(iconBuilder, Icons::CircleCheck);
    AddIcon(iconBuilder, Icons::Sparkles);
    AddIcon(iconBuilder, Icons::Mouse);
    AddIcon(iconBuilder, Icons::Crosshairs);
    AddIcon(iconBuilder, Icons::Terminal);
    AddIcon(iconBuilder, Icons::Server);
    AddIcon(iconBuilder, Icons::Wifi);
    AddIcon(iconBuilder, Icons::Eye);
    AddIcon(iconBuilder, Icons::Lock);
    AddIcon(iconBuilder, Icons::Power);
    AddIcon(iconBuilder, Icons::Info);
    iconBuilder.BuildRanges(&g_iconRanges);

    ImFontConfig config;
    config.OversampleH = 2;
    config.OversampleV = 2;
    config.PixelSnapH = false;
    config.RasterizerDensity = 1.0f;

    const std::string interPath = AssetPath("fonts/Inter-Variable.ttf");
    const std::string iconPath  = AssetPath("fonts/fa-solid-900.ttf");

    ImFont* body = io.Fonts->AddFontFromFileTTF(interPath.c_str(), Px(15.0f), &config,
                                                io.Fonts->GetGlyphRangesDefault());
    if (!body) body = io.Fonts->AddFontDefault();
    g_fonts.body = body;

    g_fonts.caption = io.Fonts->AddFontFromFileTTF(interPath.c_str(), Px(12.5f), &config,
                                                   io.Fonts->GetGlyphRangesDefault());
    if (!g_fonts.caption) g_fonts.caption = body;

    g_fonts.tiny = io.Fonts->AddFontFromFileTTF(interPath.c_str(), Px(10.0f), &config,
                                                io.Fonts->GetGlyphRangesDefault());
    if (!g_fonts.tiny) g_fonts.tiny = g_fonts.caption;

    g_fonts.title = io.Fonts->AddFontFromFileTTF(interPath.c_str(), Px(30.0f), &config,
                                                 io.Fonts->GetGlyphRangesDefault());
    if (!g_fonts.title) g_fonts.title = body;

    g_fonts.logo = io.Fonts->AddFontFromFileTTF(interPath.c_str(), Px(19.0f), &config,
                                                io.Fonts->GetGlyphRangesDefault());
    if (!g_fonts.logo) g_fonts.logo = body;

    g_fonts.icon = io.Fonts->AddFontFromFileTTF(iconPath.c_str(), Px(15.0f), &config,
                                                g_iconRanges.Data);
    if (!g_fonts.icon) g_fonts.icon = body;

    g_fonts.iconSmall = io.Fonts->AddFontFromFileTTF(iconPath.c_str(), Px(11.0f), &config,
                                                     g_iconRanges.Data);
    if (!g_fonts.iconSmall) g_fonts.iconSmall = g_fonts.icon;

    io.FontDefault = g_fonts.body;
    io.Fonts->Build();
    (void)scale;
    return g_fonts.body != nullptr;
}

void DrawTextSpaced(ImDrawList* drawList, ImFont* font, ImVec2 pos, ImU32 color,
                    const char* text, float spacing) {
    if (!drawList || !font || !text) return;
    const float size = font->FontSize;
    for (const char* p = text; *p;) {
        // Decode one whole UTF-8 glyph at a time. Iterating raw bytes used to
        // split accented characters (LICENÇA, AÇÃO, ...) into broken glyphs.
        int length = Utf8SequenceLength(static_cast<unsigned char>(*p));
        char glyph[5] = {};
        for (int i = 0; i < length && p[i]; ++i) glyph[i] = p[i];

        drawList->AddText(font, size, pos, color, glyph);
        pos.x += font->CalcTextSizeA(size, FLT_MAX, 0.0f, glyph).x + spacing;
        p += length;
    }
}

void DrawTextCentered(ImDrawList* drawList, ImFont* font, ImVec2 center,
                      ImU32 color, const char* text) {
    if (!drawList || !font || !text) return;
    const ImVec2 size = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, text);
    drawList->AddText(font, font->FontSize,
                      ImVec2(center.x - size.x * 0.5f, center.y - size.y * 0.5f),
                      color, text);
}

} // namespace nexys::ui
