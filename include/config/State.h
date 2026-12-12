#pragma once

#include <array>
#include <string>
#include <unordered_map>
#include <vector>

namespace nexys {

// Sidebar pages.
enum class Page : int {
    Home = 0,
    Profile,
    Controls,
    Appearance,
    Settings
};

// Top navigation tabs. Mirrors the reference project's categories while the
// four "function" tabs keep the four-card grid.
enum class HomeTab : int {
    Aim = 0,
    ESP,
    Player,
    Players,
    Exploit,
    Config,
    Count
};

// Generic key/value store for the ported feature rows (Aimbot, ESP, Player,
// Exploit...). It mirrors the reference project's Toggle/Value/Choice maps so
// new functions can be added without declaring a field per control.
struct FeatureStore {
    std::unordered_map<std::string, bool>  toggles;
    std::unordered_map<std::string, float> values;
    std::unordered_map<std::string, int>   choices;
    std::unordered_map<std::string, std::array<float, 4>> colors;
};

// A named snapshot of the feature store. Saving copies every toggle / slider /
// choice so the user can restore a whole combination of active functions later.
struct FeaturePreset {
    std::string  name;
    FeatureStore features;
};

// Persisted / live settings for the demonstration interface.
// Everything here is local UI state; nothing touches another process.
struct Settings {
    FeatureStore features;
    std::vector<FeaturePreset> presets;
    // -- Behavior / motion -----------------------------------------------------
    bool  motion            = true;   // master switch for micro-animations
    bool  hoverFeedback     = true;   // smooth hover transitions
    bool  reduceTransparency = false; // force a fully opaque surface
    int   transitionCurve   = 0;      // 0 = ease out, 1 = ease in-out, 2 = linear
    int   framePacing       = 0;      // 0 = 60, 1 = 120, 2 = 144, 3 = unlimited

    float accentIntensity   = 100.0f; // 0..100 (%)
    float surfaceOpacity    = 100.0f; // 60..100 (%); 100 = no desktop tint
    float cornerRadius      = 14.0f;  // 6..24 px
    float motionSpeed       = 100.0f; // 50..200 (%)

    bool  softShadows       = true;
    bool  liveMetrics       = true;
    bool  statusPills       = true;

    // -- Inputs ---------------------------------------------------------------
    char  profileName[64]   = "Nexys Main";
    char  searchAlias[32]   = "/";
    int   inputMode         = 0;      // 0 raw / 1 system
    int   captureKey        = 1;      // key shown in the dropdown

    // -- Color ----------------------------------------------------------------
    float accent[4]         = { 0.909804f, 0.909804f, 0.909804f, 1.0f }; // #E8E8E8

    // -- Appearance -----------------------------------------------------------
    int   theme             = 0;      // 0 obsidian, 1 graphite, 2 midnight
    bool  glow              = true;
    int   statusStyle       = 0;      // 0 dots, 1 bars, 2 text

    // -- Controls -------------------------------------------------------------
    int   menuKey           = 0;
    int   toggleKey         = 1;
    float sensitivity       = 54.0f;
    bool  rawInput          = true;

    // -- Settings -------------------------------------------------------------
    bool  startWithWindows  = false;
    bool  notifications     = true;
    bool  diagnostics       = false;
};

struct AppState {
    Page    page = Page::Home;
    HomeTab tab  = HomeTab::Player;

    Settings settings;

    char  search[128] = "";

    // Profile / presets scratch state.
    char  presetName[64] = "";
    int   activePreset = -1; // index of the last applied preset (-1 = none)
};

AppState& State();

} // namespace nexys
