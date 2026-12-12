#include "ui/Widgets.h"

#include "config/State.h"
#include "ui/Theme.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string>

namespace nexys::ui {
namespace {

float Dt() {
    return std::clamp(ImGui::GetIO().DeltaTime, 0.0f, 0.05f);
}

float TextWidth(ImFont* font, const char* text) {
    if (!font || !text) return 0.0f;
    return font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, text).x;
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

void TextRight(ImDrawList* drawList, ImFont* font, const ImVec2& right,
               ImU32 color, const char* text) {
    if (!font || !text) return;
    const ImVec2 size = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, text);
    drawList->AddText(font, font->FontSize,
                      ImVec2(right.x - size.x, right.y), color, text);
}

void TextEllipsis(ImDrawList* drawList, ImFont* font, const ImVec2& pos,
                  float maxWidth, ImU32 color, const char* text) {
    if (!font || !text) return;
    if (maxWidth <= 1.0f) return;

    const float fullWidth = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, text).x;
    if (fullWidth <= maxWidth) {
        drawList->AddText(font, font->FontSize, pos, color, text);
        return;
    }

    const float ellipsisWidth = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, "...").x;
    std::string clipped;
    for (const char* p = text; *p;) {
        // Clip whole UTF-8 glyphs only, so accented text never ends up with a
        // half-encoded character.
        const int length = Utf8SequenceLength(static_cast<unsigned char>(*p));
        if (clipped.size() + static_cast<size_t>(length) > std::strlen(text)) break;

        clipped.append(p, static_cast<size_t>(length));
        const float width = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, clipped.c_str()).x;
        if (width + ellipsisWidth > maxWidth) {
            clipped.resize(clipped.size() - static_cast<size_t>(length));
            break;
        }
        p += length;
    }
    clipped += "...";
    drawList->AddText(font, font->FontSize, pos, color, clipped.c_str());
}

float PanelAlpha() {
    const Settings& s = State().settings;
    if (s.reduceTransparency) return 1.0f;
    return std::clamp(s.surfaceOpacity / 100.0f, 0.55f, 1.0f);
}

float CardRadius() {
    return Px(std::clamp(State().settings.cornerRadius, 6.0f, 22.0f));
}

ImVec2 RowOrigin() {
    return ImGui::GetCursorScreenPos();
}

float RowWidth() {
    return ImGui::GetContentRegionAvail().x;
}

void AdvanceRow(const ImVec2& origin, float height, float gap) {
    ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + height + gap));
}

} // namespace

// =============================================================================
// Card
// =============================================================================
void CardBegin(const char* id, const char* icon, const char* title,
               const ImVec2& pos, const ImVec2& size) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImGuiStorage* storage = ImGui::GetStateStorage();

    const ImGuiID hoverId = ImGui::GetID(id);
    float hover = storage->GetFloat(hoverId, 0.0f);
    const bool mouseOver = ImGui::IsMouseHoveringRect(pos, ImVec2(pos.x + size.x, pos.y + size.y));
    hover = AnimHover(hover, mouseOver ? 1.0f : 0.0f, Dt());
    storage->SetFloat(hoverId, hover);

    const float radius = CardRadius();
    const float alpha = PanelAlpha();
    const Settings& settings = State().settings;

    // Soft drop shadow.
    if (settings.softShadows) {
        for (int i = 7; i >= 1; --i) {
            const float expand = Px(1.4f * static_cast<float>(i));
            const float layerAlpha = (0.022f + 0.008f * hover) *
                                     (1.0f - static_cast<float>(i) / 8.5f);
            dl->AddRectFilled(ImVec2(pos.x - expand, pos.y - expand),
                              ImVec2(pos.x + size.x + expand, pos.y + size.y + expand),
                              U32(p.shadow, layerAlpha), radius + expand);
        }
    }

    const ImVec4 cardFill = Mix(p.card, p.cardHover, hover);
    dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                      U32(cardFill, alpha), radius);

    const ImVec4 border = Mix(p.border, p.text, hover * 0.09f);
    dl->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                U32(border, 0.85f), radius, 0, Px(1.0f));

    // Very subtle top highlight.
    dl->AddLine(ImVec2(pos.x + radius, pos.y + Px(1.0f)),
                ImVec2(pos.x + size.x - radius, pos.y + Px(1.0f)),
                U32(p.text, 0.028f), Px(1.0f));

    const float pad = Px(22.0f);
    const float bottomPad = Px(18.0f);
    const float chip = Px(22.0f);
    const ImVec2 chipMin(pos.x + pad, pos.y + pad);
    const ImVec2 chipMax(chipMin.x + chip, chipMin.y + chip);

    dl->AddRectFilled(chipMin, chipMax, U32(p.control, 0.58f), Px(6.0f));
    dl->AddRect(chipMin, chipMax, U32(p.border, 0.85f), Px(6.0f), 0, Px(1.0f));
    if (f.iconSmall) {
        DrawTextCentered(dl, f.iconSmall,
                         ImVec2((chipMin.x + chipMax.x) * 0.5f, (chipMin.y + chipMax.y) * 0.5f),
                         U32(Mix(p.muted, p.accent, 0.65f), 0.95f), icon);
    }

    const float titleX = chipMax.x + Px(10.0f);
    const float titleY = chipMin.y + (chip - f.caption->FontSize) * 0.5f;
    DrawTextSpaced(dl, f.caption, ImVec2(titleX, titleY), U32(p.text, 0.92f), title, Px(0.7f));

    const float separatorY = chipMax.y + Px(11.0f);
    dl->AddLine(ImVec2(pos.x + pad, separatorY),
                ImVec2(pos.x + size.x - pad, separatorY),
                U32(p.borderSoft, 0.95f), Px(1.0f));

    const float bodyY = separatorY + Px(11.0f);
    const float bodyH = pos.y + size.y - bodyY - bottomPad;

    // Vertical padding keeps the first row from touching the header separator
    // and the last row from touching the bottom rounded corner.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pad, Px(8.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    // AlwaysUseWindowPadding is required: ImGui drops the padding of a
    // borderless child window, which used to glue every row to the card edge.
    ImGui::SetCursorScreenPos(ImVec2(pos.x, bodyY));
    ImGui::BeginChild(id, ImVec2(size.x, bodyH),
                      ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar |
                      ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings);
    ImGui::PushID(title);
}

void CardEnd() {
    ImGui::PopID();
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

// =============================================================================
// Toggle
// =============================================================================
bool ToggleRow(const char* label, bool* value) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::PushID(label);
    const ImVec2 pos = RowOrigin();
    const float width = RowWidth();
    const float rowH = Px(30.0f);

    ImGui::SetCursorScreenPos(pos);
    const bool clicked = ImGui::InvisibleButton("##row", ImVec2(width, rowH));
    const bool hovered = ImGui::IsItemHovered();
    if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    if (clicked) *value = !*value;

    ImGuiStorage* storage = ImGui::GetStateStorage();
    const ImGuiID animId = ImGui::GetID("##anim");
    const ImGuiID hoverId = ImGui::GetID("##hover");
    float t = storage->GetFloat(animId, *value ? 1.0f : 0.0f);
    t = AnimTo(t, *value ? 1.0f : 0.0f, Dt(), 0.18f);
    storage->SetFloat(animId, t);
    float hover = storage->GetFloat(hoverId, 0.0f);
    hover = AnimHover(hover, hovered ? 1.0f : 0.0f, Dt());
    storage->SetFloat(hoverId, hover);

    const float switchW = Px(36.0f);
    const float switchH = Px(20.0f);
    const float switchX = pos.x + width - switchW;
    const float switchY = pos.y + (rowH - switchH) * 0.5f;

    const ImVec4 labelColor = Mix(p.muted, p.text, 0.45f + 0.55f * hover);
    TextEllipsis(dl, f.body, ImVec2(pos.x, pos.y + (rowH - f.body->FontSize) * 0.5f),
                 switchX - pos.x - Px(40.0f), U32(labelColor), label);

    const char* stateText = (*value) ? "ON" : "OFF";
    const ImVec4 stateColor = Mix(p.dim, p.text, 0.35f + 0.35f * t);
    TextRight(dl, f.tiny, ImVec2(switchX - Px(8.0f),
                                 pos.y + (rowH - f.tiny->FontSize) * 0.5f),
              U32(stateColor, 0.9f), stateText);

    // Glow behind the active track.
    if (t > 0.01f) {
        dl->AddRectFilled(ImVec2(switchX - Px(2.0f), switchY - Px(2.0f)),
                          ImVec2(switchX + switchW + Px(2.0f), switchY + switchH + Px(2.0f)),
                          U32(p.accent, 0.055f * t), (switchH + Px(4.0f)) * 0.5f);
    }

    const ImVec4 track = Mix(p.control, p.accent, t);
    const ImVec4 trackHover = Mix(track, p.text, 0.06f * hover);
    dl->AddRectFilled(ImVec2(switchX, switchY),
                      ImVec2(switchX + switchW, switchY + switchH),
                      U32(trackHover, 0.95f), switchH * 0.5f);
    dl->AddRect(ImVec2(switchX, switchY),
                ImVec2(switchX + switchW, switchY + switchH),
                U32(Mix(p.border, p.text, 0.08f * hover), 0.9f), switchH * 0.5f, 0, Px(1.0f));

    const float knobDiameter = Px(14.0f) + Px(1.2f) * hover;
    const float knobTravel = switchW - Px(6.0f) - Px(14.0f);
    const float knobCX = switchX + Px(3.0f) + Px(7.0f) + knobTravel * t;
    const float knobCY = switchY + switchH * 0.5f;
    const ImVec4 knobColor = Mix(p.muted, p.bg, t);

    dl->AddCircleFilled(ImVec2(knobCX, knobCY + Px(0.7f)), knobDiameter * 0.5f + Px(0.8f),
                        U32(p.shadow, 0.22f));
    dl->AddCircleFilled(ImVec2(knobCX, knobCY), knobDiameter * 0.5f, U32(knobColor));
    dl->AddCircle(ImVec2(knobCX, knobCY), knobDiameter * 0.5f,
                  U32(p.text, 0.07f), 0, Px(1.0f));

    AdvanceRow(pos, rowH, Px(3.0f));
    ImGui::PopID();
    return clicked;
}

// =============================================================================
// Slider
// =============================================================================
bool SliderRow(const char* label, float* value, float minValue, float maxValue,
               const char* suffix, int decimals) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::PushID(label);
    const ImVec2 pos = RowOrigin();
    const float width = std::max(Px(40.0f), RowWidth());
    const float rowH = Px(40.0f);

    ImGui::SetCursorScreenPos(pos);
    ImGui::InvisibleButton("##slider", ImVec2(width, rowH));
    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();
    // The slider must be usable without changing the OS cursor (the reference
    // overlays never switch to a resize arrow inside the panel).

    bool changed = false;
    if (active) {
        const float mouseX = ImGui::GetIO().MousePos.x;
        float fraction = (mouseX - pos.x) / width;
        fraction = std::clamp(fraction, 0.0f, 1.0f);
        float next = minValue + (maxValue - minValue) * fraction;
        if (decimals <= 0) next = std::round(next);
        else {
            const float factor = std::pow(10.0f, static_cast<float>(decimals));
            next = std::round(next * factor) / factor;
        }
        next = std::clamp(next, std::min(minValue, maxValue), std::max(minValue, maxValue));
        if (next != *value) {
            *value = next;
            changed = true;
        }
    }

    const float actual = (maxValue - minValue) > 0.0001f
        ? std::clamp((*value - minValue) / (maxValue - minValue), 0.0f, 1.0f)
        : 0.0f;

    ImGuiStorage* storage = ImGui::GetStateStorage();
    const ImGuiID dispId = ImGui::GetID("##disp");
    const ImGuiID hoverId = ImGui::GetID("##hover");
    float disp = storage->GetFloat(dispId, actual);
    disp = AnimTo(disp, actual, Dt(), active ? 0.10f : 0.14f);
    storage->SetFloat(dispId, disp);
    float hover = storage->GetFloat(hoverId, 0.0f);
    hover = AnimHover(hover, hovered ? 1.0f : 0.0f, Dt());
    storage->SetFloat(hoverId, hover);

    const ImVec4 labelColor = Mix(p.muted, p.text, 0.40f + 0.60f * hover);
    TextEllipsis(dl, f.body, ImVec2(pos.x, pos.y + Px(1.0f)),
                 width - Px(58.0f), U32(labelColor), label);

    char valueText[64];
    std::snprintf(valueText, sizeof(valueText), "%.*f%s",
                  std::max(0, decimals), *value, suffix ? suffix : "");
    TextRight(dl, f.caption, ImVec2(pos.x + width, pos.y + Px(2.0f)),
              U32(Mix(p.muted, p.text, 0.35f + 0.45f * hover), 0.95f), valueText);

    const float trackY = pos.y + Px(26.0f);
    const float trackH = Px(4.0f);
    const float trackR = trackH * 0.5f;
    dl->AddRectFilled(ImVec2(pos.x, trackY), ImVec2(pos.x + width, trackY + trackH),
                      U32(p.control, 0.92f), trackR);

    const float fillW = width * disp;
    if (fillW > Px(1.0f)) {
        const ImU32 fillLeft = U32(Mix(p.accent, p.text, 0.10f), 0.98f);
        const ImU32 fillRight = U32(Mix(p.accent, p.bg, 0.30f), 0.98f);
        dl->AddRectFilledMultiColor(ImVec2(pos.x, trackY),
                                    ImVec2(pos.x + fillW, trackY + trackH),
                                    fillLeft, fillRight, fillRight, fillLeft);
    }

    const float thumbX = pos.x + fillW;
    const float thumbY = trackY + trackH * 0.5f;
    const float thumbR = Px(5.0f) + Px(1.3f) * hover + (active ? Px(0.5f) : 0.0f);
    if (hover > 0.01f || active) {
        dl->AddCircleFilled(ImVec2(thumbX, thumbY), thumbR + Px(4.0f),
                            U32(p.accent, 0.10f * (hover + (active ? 0.5f : 0.0f))));
    }
    dl->AddCircleFilled(ImVec2(thumbX, thumbY + Px(0.5f)), thumbR + Px(0.7f),
                        U32(p.shadow, 0.20f));
    dl->AddCircleFilled(ImVec2(thumbX, thumbY), thumbR, U32(p.accent));
    dl->AddCircle(ImVec2(thumbX, thumbY), thumbR, U32(p.bg, 0.85f), 0, Px(1.2f));

    AdvanceRow(pos, rowH, Px(2.0f));
    ImGui::PopID();
    return changed;
}

// =============================================================================
// Dropdown
// =============================================================================
bool ChoiceRow(const char* label, int* index, const char* const* items, int count) {
    if (!items || count <= 0) return false;

    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::PushID(label);
    const ImVec2 pos = RowOrigin();
    const float width = RowWidth();
    const float rowH = Px(31.0f);
    const float controlW = std::min(Px(154.0f), width * 0.48f);
    const float controlH = Px(26.0f);
    const float controlX = pos.x + width - controlW;
    const float controlY = pos.y + (rowH - controlH) * 0.5f;

    ImGui::SetCursorScreenPos(ImVec2(controlX, controlY));
    const bool clicked = ImGui::InvisibleButton("##combo", ImVec2(controlW, controlH));
    const bool hovered = ImGui::IsItemHovered();
    if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    ImGuiStorage* storage = ImGui::GetStateStorage();
    const ImGuiID hoverId = ImGui::GetID("##hover");
    float hover = storage->GetFloat(hoverId, 0.0f);
    hover = AnimHover(hover, hovered ? 1.0f : 0.0f, Dt());
    storage->SetFloat(hoverId, hover);

    const bool popupOpen = ImGui::IsPopupOpen("##popup", ImGuiPopupFlags_None);
    if (clicked) ImGui::OpenPopup("##popup");
    const int safeIndex = std::clamp(*index, 0, count - 1);

    TextEllipsis(dl, f.body, ImVec2(pos.x, pos.y + (rowH - f.body->FontSize) * 0.5f),
                 controlX - pos.x - Px(12.0f),
                 U32(Mix(p.muted, p.text, 0.42f + 0.55f * hover)), label);

    const ImVec4 bg = Mix(p.control, p.controlHover, hover);
    dl->AddRectFilled(ImVec2(controlX, controlY),
                      ImVec2(controlX + controlW, controlY + controlH),
                      U32(bg, popupOpen ? 0.95f : 0.78f), Px(7.0f));
    dl->AddRect(ImVec2(controlX, controlY),
                ImVec2(controlX + controlW, controlY + controlH),
                U32(popupOpen ? p.accent : p.border, popupOpen ? 0.55f : 0.9f),
                Px(7.0f), 0, Px(1.0f));

    const float textX = controlX + Px(10.0f);
    const float textY = controlY + (controlH - f.caption->FontSize) * 0.5f;
    TextEllipsis(dl, f.caption, ImVec2(textX, textY),
                 controlW - Px(32.0f), U32(p.text, 0.88f), items[safeIndex]);

    if (f.iconSmall) {
        DrawTextCentered(dl, f.iconSmall,
                         ImVec2(controlX + controlW - Px(14.0f), controlY + controlH * 0.5f),
                         U32(p.muted, 0.9f), Icons::ChevronDown);
    }

    bool changed = false;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Px(6.0f), Px(6.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, Px(9.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, Px(2.0f)));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, p.surface);
    ImGui::PushStyleColor(ImGuiCol_Border, p.border);

    const float estimatedH = Px(12.0f) + static_cast<float>(count) * Px(26.0f);
    ImVec2 popupPos(controlX, controlY + controlH + Px(4.0f));
    if (popupPos.y + estimatedH > ImGui::GetIO().DisplaySize.y - Px(10.0f)) {
        popupPos.y = controlY - estimatedH - Px(4.0f);
    }
    popupPos.y = std::max(Px(8.0f), popupPos.y);
    ImGui::SetNextWindowPos(popupPos, ImGuiCond_Appearing);
    // An auto-sized popup has (almost) no content width on its first frame, so
    // the item buttons below used to collapse into a thin strip and never
    // received clicks. Pin the width to the control width instead.
    ImGui::SetNextWindowSize(ImVec2(controlW, 0.0f), ImGuiCond_Appearing);

    if (ImGui::BeginPopup("##popup", ImGuiWindowFlags_NoMove)) {
        ImDrawList* popupDraw = ImGui::GetWindowDrawList();
        const float itemH = Px(26.0f);
        for (int i = 0; i < count; ++i) {
            ImGui::PushID(i);
            const ImVec2 itemPos = ImGui::GetCursorScreenPos();
            const float itemW = ImGui::GetContentRegionAvail().x;
            const bool itemHovered = ImGui::IsMouseHoveringRect(
                itemPos, ImVec2(itemPos.x + itemW, itemPos.y + itemH));
            const bool selected = (i == safeIndex);

            if (ImGui::InvisibleButton("##item", ImVec2(itemW, itemH))) {
                *index = i;
                changed = true;
                ImGui::CloseCurrentPopup();
            }

            if (itemHovered || selected) {
                popupDraw->AddRectFilled(itemPos,
                                         ImVec2(itemPos.x + itemW, itemPos.y + itemH),
                                         U32(p.control, itemHovered ? 0.86f : 0.42f),
                                         Px(6.0f));
            }

            TextEllipsis(popupDraw, f.caption,
                         ImVec2(itemPos.x + Px(9.0f),
                                itemPos.y + (itemH - f.caption->FontSize) * 0.5f),
                         itemW - Px(36.0f),
                         U32(selected ? p.text : p.muted, selected ? 0.98f : 0.92f),
                         items[i]);

            if (selected && f.iconSmall) {
                DrawTextCentered(popupDraw, f.iconSmall,
                                 ImVec2(itemPos.x + itemW - Px(14.0f), itemPos.y + itemH * 0.5f),
                                 U32(p.accent, 0.95f), Icons::Check);
            }
            ImGui::PopID();
        }
        ImGui::EndPopup();
    }

    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);

    AdvanceRow(pos, rowH, Px(3.0f));
    ImGui::PopID();
    return changed;
}

// =============================================================================
// Text input
// =============================================================================
bool TextRow(const char* label, char* buffer, int bufferSize, const char* hint) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::PushID(label);
    const ImVec2 pos = RowOrigin();
    const float width = RowWidth();
    const float rowH = Px(34.0f);
    const float labelW = std::min(Px(128.0f), width * 0.40f);
    const float inputX = pos.x + labelW + Px(8.0f);
    const float inputW = std::max(Px(90.0f), width - labelW - Px(8.0f));
    const float inputH = Px(28.0f);
    const float inputY = pos.y + (rowH - inputH) * 0.5f;

    TextEllipsis(dl, f.body, ImVec2(pos.x, pos.y + (rowH - f.body->FontSize) * 0.5f),
                 labelW - Px(8.0f), U32(p.muted, 0.95f), label);

    const bool mouseOver = ImGui::IsMouseHoveringRect(
        ImVec2(inputX, inputY), ImVec2(inputX + inputW, inputY + inputH));
    dl->AddRectFilled(ImVec2(inputX, inputY),
                      ImVec2(inputX + inputW, inputY + inputH),
                      U32(p.bg, mouseOver ? 0.74f : 0.58f), Px(8.0f));
    dl->AddRect(ImVec2(inputX, inputY),
                ImVec2(inputX + inputW, inputY + inputH),
                U32(p.border, mouseOver ? 1.0f : 0.8f), Px(8.0f), 0, Px(1.0f));

    ImGui::SetCursorScreenPos(ImVec2(inputX, inputY));
    ImGui::SetNextItemWidth(inputW);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(Px(10.0f), (inputH - ImGui::GetTextLineHeight()) * 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Px(8.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, ImVec4(p.muted.x, p.muted.y, p.muted.z, 0.72f));
    ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, ImVec4(p.accent.x, p.accent.y, p.accent.z, 0.22f));

    const bool changed = ImGui::InputTextWithHint("##input", hint, buffer, bufferSize);
    const bool active = ImGui::IsItemActive();
    const bool hovered = ImGui::IsItemHovered();

    ImGui::PopStyleColor(5);
    ImGui::PopStyleVar(3);

    if (active || hovered) {
        dl->AddRect(ImVec2(inputX, inputY),
                    ImVec2(inputX + inputW, inputY + inputH),
                    U32(active ? p.accent : p.border, active ? 0.62f : 0.95f),
                    Px(8.0f), 0, Px(1.0f));
    }

    AdvanceRow(pos, rowH, Px(3.0f));
    ImGui::PopID();
    return changed;
}

// =============================================================================
// Color picker
// =============================================================================
bool ColorRow(const char* label, float color[4]) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::PushID(label);
    const ImVec2 pos = RowOrigin();
    const float width = RowWidth();
    const float rowH = Px(31.0f);
    const float swatchW = Px(44.0f);
    const float swatchH = Px(22.0f);
    const float swatchX = pos.x + width - swatchW;
    const float swatchY = pos.y + (rowH - swatchH) * 0.5f;

    ImGui::SetCursorScreenPos(ImVec2(swatchX, swatchY));
    const bool clicked = ImGui::InvisibleButton("##swatch", ImVec2(swatchW, swatchH));
    const bool hovered = ImGui::IsItemHovered();
    if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    ImGuiStorage* storage = ImGui::GetStateStorage();
    const ImGuiID hoverId = ImGui::GetID("##hover");
    float hover = storage->GetFloat(hoverId, 0.0f);
    hover = AnimHover(hover, hovered ? 1.0f : 0.0f, Dt());
    storage->SetFloat(hoverId, hover);

    const bool popupOpen = ImGui::IsPopupOpen("##color_popup", ImGuiPopupFlags_None);
    if (clicked) ImGui::OpenPopup("##color_popup");

    TextEllipsis(dl, f.body, ImVec2(pos.x, pos.y + (rowH - f.body->FontSize) * 0.5f),
                 swatchX - pos.x - Px(78.0f), U32(p.muted, 0.95f), label);

    char hex[32];
    // Build the label from the RGB components directly: the packed ImU32 layout
    // is ABGR, so masking it used to print the colour channels reversed.
    const int hexR = static_cast<int>(std::lround(std::clamp(color[0], 0.0f, 1.0f) * 255.0f));
    const int hexG = static_cast<int>(std::lround(std::clamp(color[1], 0.0f, 1.0f) * 255.0f));
    const int hexB = static_cast<int>(std::lround(std::clamp(color[2], 0.0f, 1.0f) * 255.0f));
    std::snprintf(hex, sizeof(hex), "#%02X%02X%02X", hexR, hexG, hexB);
    TextRight(dl, f.tiny, ImVec2(swatchX - Px(8.0f),
                                 pos.y + (rowH - f.tiny->FontSize) * 0.5f),
              U32(p.muted, 0.85f), hex);

    if (hover > 0.01f || popupOpen) {
        dl->AddRectFilled(ImVec2(swatchX - Px(2.0f), swatchY - Px(2.0f)),
                          ImVec2(swatchX + swatchW + Px(2.0f), swatchY + swatchH + Px(2.0f)),
                          U32(p.accent, 0.06f + 0.04f * hover), Px(7.0f));
    }
    dl->AddRectFilled(ImVec2(swatchX, swatchY),
                      ImVec2(swatchX + swatchW, swatchY + swatchH),
                      ImGui::ColorConvertFloat4ToU32(ImVec4(color[0], color[1], color[2], 1.0f)),
                      Px(6.0f));
    dl->AddRect(ImVec2(swatchX, swatchY),
                ImVec2(swatchX + swatchW, swatchY + swatchH),
                U32(popupOpen ? p.accent : p.border, popupOpen ? 0.65f : 0.95f),
                Px(6.0f), 0, Px(1.0f));

    bool changed = false;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Px(10.0f), Px(10.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, Px(10.0f));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, p.surface);
    ImGui::PushStyleColor(ImGuiCol_Border, p.border);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, p.bg);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, p.control);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, p.control);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Px(6.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, Px(6.0f));

    const float popupW = Px(246.0f);
    const float popupH = Px(306.0f);
    ImVec2 popupPos(swatchX + swatchW - popupW, swatchY + swatchH + Px(8.0f));
    if (popupPos.y + popupH > ImGui::GetIO().DisplaySize.y - Px(10.0f)) {
        popupPos.y = swatchY - popupH - Px(8.0f);
    }
    popupPos.x = std::clamp(popupPos.x, Px(10.0f),
                            ImGui::GetIO().DisplaySize.x - popupW - Px(10.0f));
    popupPos.y = std::max(Px(10.0f), popupPos.y);
    ImGui::SetNextWindowPos(popupPos, ImGuiCond_Appearing);
    ImGui::SetNextWindowSize(ImVec2(popupW, 0.0f), ImGuiCond_Appearing);

    if (ImGui::BeginPopup("##color_popup", ImGuiWindowFlags_NoMove)) {
        ImGui::TextColored(ImVec4(p.muted.x, p.muted.y, p.muted.z, 1.0f),
                           "ACCENT COLOR");
        ImGui::Dummy(ImVec2(0.0f, Px(4.0f)));
        const ImGuiColorEditFlags flags =
            ImGuiColorEditFlags_AlphaBar |
            ImGuiColorEditFlags_NoSidePreview |
            ImGuiColorEditFlags_NoInputs |
            ImGuiColorEditFlags_PickerHueBar;
        changed = ImGui::ColorPicker4("##picker", color, flags);
        ImGui::EndPopup();
    }

    ImGui::PopStyleVar(4);
    ImGui::PopStyleColor(5);

    AdvanceRow(pos, rowH, Px(3.0f));
    ImGui::PopID();
    return changed;
}

// =============================================================================
// Status row / divider / caption
// =============================================================================
void StatusRow(const char* label, const char* value, const char* tag,
               const ImVec4& dotColor) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    const ImVec2 pos = RowOrigin();
    const float width = RowWidth();
    const float rowH = Px(27.0f);
    const float centerY = pos.y + rowH * 0.5f;

    float right = pos.x + width;
    if (tag && tag[0] && State().settings.statusPills) {
        const float pillW = TextWidth(f.tiny, tag) + Px(14.0f);
        const float pillH = Px(18.0f);
        const ImVec2 pillMin(right - pillW, centerY - pillH * 0.5f);
        dl->AddRectFilled(pillMin, ImVec2(right, centerY + pillH * 0.5f),
                          U32(p.control, 0.45f), pillH * 0.5f);
        dl->AddRect(pillMin, ImVec2(right, centerY + pillH * 0.5f),
                    U32(p.border, 0.8f), pillH * 0.5f, 0, Px(1.0f));
        DrawTextCentered(dl, f.tiny, ImVec2(right - pillW * 0.5f, centerY),
                         U32(p.muted, 0.95f), tag);
        right -= pillW + Px(10.0f);
    }

    const float valueW = TextWidth(f.caption, value);
    const float valueX = right - valueW;
    TextRight(dl, f.caption, ImVec2(right, centerY - f.caption->FontSize * 0.5f),
              U32(p.text, 0.88f), value);

    float dotX = valueX - Px(10.0f);
    if (dotColor.w > 0.01f) {
        StatusDot(ImVec2(dotX, centerY), dotColor, Px(3.0f));
    } else {
        dotX = valueX;
    }

    TextEllipsis(dl, f.caption, ImVec2(pos.x, centerY - f.caption->FontSize * 0.5f),
                 dotX - pos.x - Px(14.0f), U32(p.muted, 0.95f), label);

    AdvanceRow(pos, rowH, Px(2.0f));
}

bool ActionRow(const char* label) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::PushID(label);
    const ImVec2 pos = RowOrigin();
    const float width = std::max(Px(40.0f), RowWidth());
    const float rowH = Px(31.0f);
    const float btnH = Px(28.0f);
    const float btnY = pos.y + (rowH - btnH) * 0.5f;

    ImGui::SetCursorScreenPos(ImVec2(pos.x, btnY));
    const bool clicked = ImGui::InvisibleButton("##action", ImVec2(width, btnH));
    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();
    if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    ImGuiStorage* storage = ImGui::GetStateStorage();
    const ImGuiID hoverId = ImGui::GetID("##hover");
    float hover = storage->GetFloat(hoverId, 0.0f);
    hover = AnimHover(hover, hovered ? 1.0f : 0.0f, Dt());
    storage->SetFloat(hoverId, hover);

    const ImVec4 bg = Mix(p.control, p.accent, 0.16f * hover + (active ? 0.18f : 0.0f));
    dl->AddRectFilled(ImVec2(pos.x, btnY), ImVec2(pos.x + width, btnY + btnH),
                      U32(bg, 0.60f + 0.14f * hover), Px(8.0f));
    dl->AddRect(ImVec2(pos.x, btnY), ImVec2(pos.x + width, btnY + btnH),
                U32(Mix(p.border, p.accent, 0.45f * hover), 0.9f), Px(8.0f), 0,
                Px(1.0f));

    TextEllipsis(dl, f.caption,
                 ImVec2(pos.x + Px(12.0f), btnY + (btnH - f.caption->FontSize) * 0.5f),
                 width - Px(24.0f),
                 U32(Mix(p.muted, p.text, 0.35f + 0.60f * hover), 0.96f), label);

    AdvanceRow(pos, rowH, Px(3.0f));
    ImGui::PopID();
    return clicked;
}

// =============================================================================
// Saved preset row
// =============================================================================
int PresetRow(const char* label, bool active) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::PushID(label);
    const ImVec2 pos = RowOrigin();
    const float width = std::max(Px(150.0f), RowWidth());
    const float rowH = Px(38.0f);
    const float btnH = Px(26.0f);
    const float btnW = Px(60.0f);
    const float btnGap = Px(6.0f);
    const float rightX = pos.x + width;
    const float removeX = rightX - btnW;
    const float applyX = removeX - btnGap - btnW;
    const float btnY = pos.y + (rowH - btnH) * 0.5f;

    // Row plate (slightly brighter when this preset is the active one).
    const ImVec4 plate = active ? Mix(p.surface, p.accent, 0.06f) : p.surface;
    dl->AddRectFilled(pos, ImVec2(rightX, pos.y + rowH),
                      U32(plate, active ? 0.68f : 0.36f), Px(8.0f));
    dl->AddRect(pos, ImVec2(rightX, pos.y + rowH),
                U32(Mix(p.borderSoft, active ? p.accent : p.borderSoft,
                        active ? 0.35f : 0.0f), 0.72f),
                Px(8.0f), 0, Px(1.0f));
    if (active) {
        dl->AddRectFilled(ImVec2(pos.x + Px(4.0f), pos.y + Px(8.0f)),
                          ImVec2(pos.x + Px(7.0f), pos.y + rowH - Px(8.0f)),
                          U32(p.accent, 0.95f), Px(1.5f));
    }

    TextEllipsis(dl, f.body,
                 ImVec2(pos.x + Px(14.0f), pos.y + (rowH - f.body->FontSize) * 0.5f),
                 applyX - pos.x - Px(22.0f),
                 U32(active ? p.text : Mix(p.muted, p.text, 0.55f), 0.96f), label);

    int result = 0;

    // Apply button.
    ImGui::SetCursorScreenPos(ImVec2(applyX, btnY));
    const bool apply = ImGui::InvisibleButton("##apply", ImVec2(btnW, btnH));
    const bool applyHover = ImGui::IsItemHovered();
    if (applyHover) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    dl->AddRectFilled(ImVec2(applyX, btnY), ImVec2(applyX + btnW, btnY + btnH),
                      U32(Mix(p.control, p.success, 0.16f + 0.16f * (applyHover ? 1.0f : 0.0f)),
                          0.9f), Px(7.0f));
    dl->AddRect(ImVec2(applyX, btnY), ImVec2(applyX + btnW, btnY + btnH),
                U32(p.success, 0.45f + 0.35f * (applyHover ? 1.0f : 0.0f)),
                Px(7.0f), 0, Px(1.0f));
    DrawTextCentered(dl, f.tiny,
                     ImVec2(applyX + btnW * 0.5f, btnY + btnH * 0.5f),
                     U32(Mix(p.muted, p.success, 0.65f + 0.35f * (applyHover ? 1.0f : 0.0f)), 0.98f),
                     "Aplicar");
    if (apply) result = 1;

    // Remove button.
    ImGui::SetCursorScreenPos(ImVec2(removeX, btnY));
    const bool remove = ImGui::InvisibleButton("##remove", ImVec2(btnW, btnH));
    const bool removeHover = ImGui::IsItemHovered();
    if (removeHover) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    dl->AddRectFilled(ImVec2(removeX, btnY), ImVec2(removeX + btnW, btnY + btnH),
                      U32(Mix(p.control, p.danger, 0.14f + 0.16f * (removeHover ? 1.0f : 0.0f)),
                          0.9f), Px(7.0f));
    dl->AddRect(ImVec2(removeX, btnY), ImVec2(removeX + btnW, btnY + btnH),
                U32(p.danger, 0.40f + 0.35f * (removeHover ? 1.0f : 0.0f)),
                Px(7.0f), 0, Px(1.0f));
    DrawTextCentered(dl, f.tiny,
                     ImVec2(removeX + btnW * 0.5f, btnY + btnH * 0.5f),
                     U32(Mix(p.muted, p.danger, 0.65f + 0.35f * (removeHover ? 1.0f : 0.0f)), 0.98f),
                     "Remover");
    if (remove) result = 2;

    AdvanceRow(pos, rowH, Px(4.0f));
    ImGui::PopID();
    return result;
}

void DividerRow() {
    const Palette& p = Colors();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 pos = RowOrigin();
    const float width = RowWidth();
    const float y = pos.y + Px(5.0f);
    dl->AddLine(ImVec2(pos.x, y), ImVec2(pos.x + width, y),
                U32(p.borderSoft, 0.9f), Px(1.0f));
    AdvanceRow(pos, Px(12.0f), Px(3.0f));
}
void SubCaption(const char* text) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 pos = RowOrigin();
    DrawTextSpaced(dl, f.tiny, ImVec2(pos.x, pos.y + Px(1.0f)),
                   U32(p.dim, 0.95f), text, Px(1.0f));
    AdvanceRow(pos, Px(16.0f), Px(2.0f));
}

void SparklineRow(const float* values, int count, bool live) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 pos = RowOrigin();
    const float width = RowWidth();
    const float height = Px(42.0f);

    dl->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height),
                      U32(p.bg, 0.52f), Px(8.0f));
    dl->AddRect(pos, ImVec2(pos.x + width, pos.y + height),
                U32(p.borderSoft, 0.75f), Px(8.0f), 0, Px(1.0f));

    DrawTextSpaced(dl, f.tiny, ImVec2(pos.x + Px(9.0f), pos.y + Px(7.0f)),
                   U32(p.dim, 0.95f), "FRAME TIME", Px(0.9f));

    float last = 0.0f;
    if (values && count > 0) last = values[count - 1];
    char valueText[32];
    std::snprintf(valueText, sizeof(valueText), "%.2f ms", last);
    TextRight(dl, f.tiny, ImVec2(pos.x + width - Px(9.0f), pos.y + Px(7.0f)),
              U32(p.muted, 0.95f), valueText);

    const float graphX = pos.x + Px(9.0f);
    const float graphY = pos.y + Px(21.0f);
    const float graphW = width - Px(18.0f);
    const float graphH = height - Px(28.0f);
    if (graphW <= 2.0f || graphH <= 2.0f) {
        AdvanceRow(pos, height, Px(3.0f));
        return;
    }

    for (int i = 1; i <= 3; ++i) {
        const float gy = graphY + graphH * (static_cast<float>(i) / 4.0f);
        dl->AddLine(ImVec2(graphX, gy), ImVec2(graphX + graphW, gy),
                    U32(p.borderSoft, 0.32f), Px(1.0f));
    }

    float maxValue = 20.0f;
    if (values) {
        for (int i = 0; i < count; ++i) maxValue = std::max(maxValue, values[i] * 1.15f);
    }

    ImVec2 points[96];
    const int maxPoints = static_cast<int>(std::size(points));
    const int pointCount = std::min(std::max(count, 2), maxPoints);
    for (int i = 0; i < pointCount; ++i) {
        float v = 0.0f;
        if (values && count > 0) {
            const int index = (count >= pointCount) ? (count - pointCount + i) : i;
            v = values[std::clamp(index, 0, count - 1)];
        }
        const float x = graphX + graphW * (pointCount > 1 ? static_cast<float>(i) / (pointCount - 1) : 0.0f);
        const float y = graphY + graphH - std::clamp(v / maxValue, 0.0f, 1.0f) * graphH;
        points[i] = ImVec2(x, y);
    }

    const ImU32 lineColor = U32(p.accent, live ? 0.92f : 0.35f);
    dl->AddPolyline(points, pointCount, U32(p.accent, 0.08f), 0, Px(3.2f));
    dl->AddPolyline(points, pointCount, lineColor, 0, Px(1.25f));
    if (live) {
        dl->AddCircleFilled(points[pointCount - 1], Px(2.2f), U32(p.accent, 0.95f));
        dl->AddCircleFilled(points[pointCount - 1], Px(5.0f), U32(p.accent, 0.08f));
    }

    AdvanceRow(pos, height, Px(3.0f));
}

// =============================================================================
// Sidebar item
// =============================================================================
bool NavItem(const char* icon, const char* label, bool selected,
             const ImVec2& pos, const ImVec2& size) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::PushID(label);
    ImGui::SetCursorScreenPos(pos);
    const bool clicked = ImGui::InvisibleButton("##nav", size);
    const bool hovered = ImGui::IsItemHovered();
    if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    ImGuiStorage* storage = ImGui::GetStateStorage();
    const ImGuiID hoverId = ImGui::GetID("##hover");
    float hover = storage->GetFloat(hoverId, selected ? 1.0f : 0.0f);
    hover = AnimHover(hover, (hovered || selected) ? 1.0f : 0.0f, Dt());
    storage->SetFloat(hoverId, hover);

    const float radius = Px(9.0f);
    const ImVec4 bg = selected
        ? Mix(p.surface, p.cardHover, 0.4f)
        : Mix(p.panel, p.surface, hover * 0.55f);
    if (selected || hover > 0.01f) {
        dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                          U32(bg, selected ? 0.95f : 0.55f * hover), radius);
        dl->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                    U32(p.border, selected ? 0.85f : 0.45f * hover),
                    radius, 0, Px(1.0f));
    }

    if (selected) {
        const float barH = Px(16.0f);
        dl->AddRectFilled(ImVec2(pos.x + Px(6.0f), pos.y + (size.y - barH) * 0.5f),
                          ImVec2(pos.x + Px(9.0f), pos.y + (size.y + barH) * 0.5f),
                          U32(p.accent, 0.95f), Px(1.5f));
    }

    if (f.icon) {
        DrawTextCentered(dl, f.icon,
                         ImVec2(pos.x + Px(25.0f), pos.y + size.y * 0.5f),
                         U32(Mix(p.muted, selected ? p.accent : p.text,
                                 selected ? 1.0f : hover * 0.6f), 0.95f),
                         icon);
    }

    TextEllipsis(dl, f.body,
                 ImVec2(pos.x + Px(43.0f), pos.y + (size.y - f.body->FontSize) * 0.5f),
                 size.x - Px(58.0f),
                 U32(Mix(p.muted, p.text, selected ? 1.0f : 0.30f + 0.65f * hover),
                     selected ? 0.98f : 0.94f),
                 label);

    ImGui::PopID();
    return clicked;
}

// =============================================================================
// Top tab
// =============================================================================
bool TabItem(const char* label, bool selected, const ImVec2& pos, const ImVec2& size,
             float& hoverAnim) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::PushID(label);
    ImGui::SetCursorScreenPos(pos);
    const bool clicked = ImGui::InvisibleButton("##tab", size);
    const bool hovered = ImGui::IsItemHovered();
    if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    hoverAnim = AnimHover(hoverAnim, hovered ? 1.0f : 0.0f, Dt());

    if (!selected && hoverAnim > 0.01f) {
        dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                          U32(p.surface, 0.30f * hoverAnim), Px(8.0f));
    }

    const ImVec4 color = selected
        ? p.text
        : Mix(p.muted, p.text, 0.35f + 0.55f * hoverAnim);
    DrawTextCentered(dl, f.body,
                     ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f),
                     U32(color, selected ? 1.0f : 0.90f), label);

    ImGui::PopID();
    return clicked;
}

// =============================================================================
// Search
// =============================================================================
bool SearchField(const char* id, char* buffer, int bufferSize,
                 const ImVec2& pos, const ImVec2& size, const char* hint) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::PushID(id);
    const bool mouseOver = ImGui::IsMouseHoveringRect(pos, ImVec2(pos.x + size.x, pos.y + size.y));

    ImGuiStorage* storage = ImGui::GetStateStorage();
    const ImGuiID hoverId = ImGui::GetID("##hover");
    float hover = storage->GetFloat(hoverId, 0.0f);
    hover = AnimHover(hover, mouseOver ? 1.0f : 0.0f, Dt());
    storage->SetFloat(hoverId, hover);

    dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                      U32(Mix(p.surface, p.cardHover, hover * 0.55f), 0.92f), Px(9.0f));
    dl->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                U32(Mix(p.border, p.text, hover * 0.05f), 0.9f), Px(9.0f), 0, Px(1.0f));

    if (f.icon) {
        DrawTextCentered(dl, f.icon,
                         ImVec2(pos.x + Px(19.0f), pos.y + size.y * 0.5f),
                         U32(p.muted, 0.9f), Icons::Search);
    }

    // Right-side count badge.
    const float badgeW = Px(28.0f);
    const float badgeH = Px(18.0f);
    const ImVec2 badgeMin(pos.x + size.x - badgeW - Px(9.0f), pos.y + (size.y - badgeH) * 0.5f);
    dl->AddRectFilled(badgeMin, ImVec2(badgeMin.x + badgeW, badgeMin.y + badgeH),
                      U32(p.control, 0.55f), Px(5.0f));
    dl->AddRect(badgeMin, ImVec2(badgeMin.x + badgeW, badgeMin.y + badgeH),
                U32(p.border, 0.8f), Px(5.0f), 0, Px(1.0f));
    DrawTextCentered(dl, f.tiny, ImVec2(badgeMin.x + badgeW * 0.5f, badgeMin.y + badgeH * 0.5f),
                     U32(p.muted, 0.95f), "42");

    const float inputX = pos.x + Px(36.0f);
    const float inputW = std::max(Px(60.0f), size.x - Px(36.0f) - badgeW - Px(24.0f));
    ImGui::SetCursorScreenPos(ImVec2(inputX, pos.y));
    ImGui::SetNextItemWidth(inputW);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(0.0f, (size.y - ImGui::GetTextLineHeight()) * 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Px(9.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, ImVec4(p.muted.x, p.muted.y, p.muted.z, 0.72f));
    ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, ImVec4(p.accent.x, p.accent.y, p.accent.z, 0.22f));

    const bool changed = ImGui::InputTextWithHint("##search", hint, buffer, bufferSize);
    const bool active = ImGui::IsItemActive();

    ImGui::PopStyleColor(5);
    ImGui::PopStyleVar(3);

    if (active) {
        dl->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                    U32(p.accent, 0.55f), Px(9.0f), 0, Px(1.0f));
    }

    ImGui::PopID();
    return changed;
}

void DrawPill(const ImVec2& pos, const ImVec2& size, const char* text,
              const char* icon, const ImVec4& dotColor, bool filled) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float radius = size.y * 0.5f;

    dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                      U32(filled ? p.control : p.surface, filled ? 0.58f : 0.38f), radius);
    dl->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                U32(p.border, 0.85f), radius, 0, Px(1.0f));

    float textX = pos.x + Px(10.0f);
    const float centerY = pos.y + size.y * 0.5f;
    if (dotColor.w > 0.01f) {
        StatusDot(ImVec2(textX + Px(2.0f), centerY), dotColor, Px(2.5f));
        textX += Px(12.0f);
    } else if (icon && icon[0] && f.iconSmall) {
        DrawTextCentered(dl, f.iconSmall, ImVec2(textX + Px(4.0f), centerY),
                         U32(p.muted, 0.9f), icon);
        textX += Px(13.0f);
    }

    dl->AddText(f.caption, f.caption->FontSize,
                ImVec2(textX, centerY - f.caption->FontSize * 0.5f),
                U32(p.text, 0.82f), text);
}

bool GhostButton(const char* label, const ImVec2& pos, const ImVec2& size) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::PushID(label);
    ImGui::SetCursorScreenPos(pos);
    const bool clicked = ImGui::InvisibleButton("##button", size);
    const bool hovered = ImGui::IsItemHovered();
    if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    ImGuiStorage* storage = ImGui::GetStateStorage();
    const ImGuiID hoverId = ImGui::GetID("##hover");
    float hover = storage->GetFloat(hoverId, 0.0f);
    hover = AnimHover(hover, hovered ? 1.0f : 0.0f, Dt());
    storage->SetFloat(hoverId, hover);

    dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                      U32(Mix(p.surface, p.control, hover * 0.7f), 0.90f), Px(8.0f));
    dl->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                U32(Mix(p.border, p.text, hover * 0.08f), 0.9f), Px(8.0f), 0, Px(1.0f));
    DrawTextCentered(dl, f.caption, ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f),
                     U32(Mix(p.muted, p.text, hover * 0.8f), 0.95f), label);

    ImGui::PopID();
    return clicked;
}

void StatusDot(const ImVec2& center, const ImVec4& color, float radius) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    float pulse = 0.5f;
    if (MotionEnabled()) {
        pulse = 0.5f + 0.5f * std::sin(static_cast<float>(ImGui::GetTime()) * 2.4f);
    }
    dl->AddCircleFilled(center, radius + Px(3.2f) + pulse * Px(1.2f),
                        U32(color, 0.07f + pulse * 0.05f));
    dl->AddCircleFilled(center, radius, U32(color, 0.95f));
}

void IconText(ImDrawList* drawList, ImFont* font, const ImVec2& pos,
              const ImVec4& color, const char* icon) {
    if (!drawList || !font || !icon) return;
    drawList->AddText(font, font->FontSize, pos, U32(color), icon);
}

} // namespace nexys::ui
