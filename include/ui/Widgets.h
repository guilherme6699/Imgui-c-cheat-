#pragma once

#include <imgui.h>

namespace nexys::ui {

// ---- Cards ------------------------------------------------------------------
void CardBegin(const char* id, const char* icon, const char* title,
               const ImVec2& pos, const ImVec2& size);
void CardEnd();

// ---- Card rows --------------------------------------------------------------
bool ToggleRow(const char* label, bool* value);
bool SliderRow(const char* label, float* value, float minValue, float maxValue,
               const char* suffix = "%", int decimals = 0);
bool ChoiceRow(const char* label, int* index, const char* const* items, int count);
bool TextRow(const char* label, char* buffer, int bufferSize, const char* hint);
bool ColorRow(const char* label, float color[4]);
void StatusRow(const char* label, const char* value, const char* tag,
               const ImVec4& dotColor);
bool ActionRow(const char* label);
// Saved-preset row: name on the left, "Aplicar" / "Remover" buttons on the
// right. Returns 0 (nothing), 1 (apply) or 2 (remove).
int  PresetRow(const char* label, bool active);
void DividerRow();
void SubCaption(const char* text);
void SparklineRow(const float* values, int count, bool live);

// ---- Navigation / chrome ----------------------------------------------------
bool NavItem(const char* icon, const char* label, bool selected,
             const ImVec2& pos, const ImVec2& size);
bool TabItem(const char* label, bool selected,
             const ImVec2& pos, const ImVec2& size, float& hoverAnim);
bool SearchField(const char* id, char* buffer, int bufferSize,
                 const ImVec2& pos, const ImVec2& size, const char* hint);
void DrawPill(const ImVec2& pos, const ImVec2& size, const char* text,
              const char* icon, const ImVec4& dotColor, bool filled);
bool GhostButton(const char* label, const ImVec2& pos, const ImVec2& size);

// ---- Small decorative helpers ----------------------------------------------
void StatusDot(const ImVec2& center, const ImVec4& color, float radius);
void IconText(ImDrawList* drawList, ImFont* font, const ImVec2& pos,
              const ImVec4& color, const char* icon);

} // namespace nexys::ui
