#pragma once

// -----------------------------------------------------------------------------
// Nexys External - shared layout constants.
//
// Every value is expressed in "design units" (96 DPI). The application computes
// a DPI/fit scale at startup and multiplies these values through ui::Px().
// -----------------------------------------------------------------------------
namespace nexys::config {

inline constexpr float kPanelWidth     = 1180.0f;
inline constexpr float kPanelHeight    = 740.0f;
inline constexpr float kShadowMargin   = 22.0f;
inline constexpr float kSidebarWidth   = 236.0f;
inline constexpr float kTopBarHeight   = 76.0f;
inline constexpr float kContentPadding = 28.0f;
inline constexpr float kCardGap        = 16.0f;

} // namespace nexys::config
