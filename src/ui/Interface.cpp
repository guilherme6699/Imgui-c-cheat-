#include "ui/Interface.h"

#include "app/OverlayWindow.h"
#include "config/Config.h"
#include "config/State.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace nexys::ui {
namespace {

float Dt() {
    return std::clamp(ImGui::GetIO().DeltaTime, 0.0f, 0.05f);
}

// ---- Tab metadata -----------------------------------------------------------
const char* TabLabel(HomeTab tab) {
    switch (tab) {
    case HomeTab::Aim:     return "Aim";
    case HomeTab::ESP:     return "ESP";
    case HomeTab::Player:  return "Player";
    case HomeTab::Players: return "Players";
    case HomeTab::Exploit: return "Exploit";
    case HomeTab::Config:  return "Config";
    default:               return "Player";
    }
}

const char* TabKey(HomeTab tab) {
    switch (tab) {
    case HomeTab::Aim:     return "aim";
    case HomeTab::ESP:     return "esp";
    case HomeTab::Player:  return "player";
    case HomeTab::Players: return "players";
    case HomeTab::Exploit: return "exploit";
    case HomeTab::Config:  return "config";
    default:               return "tab";
    }
}

// ---- Search helpers ---------------------------------------------------------
// Fold one UTF-8 byte of the Latin-1 supplement (the accented characters used
// by the Portuguese labels) to its plain ASCII base letter.
char FoldLatin1(unsigned char c) {
    if (c >= 0x80 && c <= 0x85) return 'a'; // À..Å
    if (c == 0x87)              return 'c'; // Ç
    if (c >= 0x88 && c <= 0x8B) return 'e'; // È..Ë
    if (c >= 0x8C && c <= 0x8F) return 'i'; // Ì..Ï
    if (c == 0x91)              return 'n'; // Ñ
    if (c >= 0x92 && c <= 0x96) return 'o'; // Ò..Ö
    if (c >= 0x99 && c <= 0x9C) return 'u'; // Ù..Ü
    if (c >= 0xA0 && c <= 0xA5) return 'a'; // à..å
    if (c == 0xA7)              return 'c'; // ç
    if (c >= 0xA8 && c <= 0xAB) return 'e'; // è..ë
    if (c >= 0xAC && c <= 0xAF) return 'i'; // ì..ï
    if (c == 0xB1)              return 'n'; // ñ
    if (c >= 0xB2 && c <= 0xB6) return 'o'; // ò..ö
    if (c >= 0xB9 && c <= 0xBC) return 'u'; // ù..ü
    return 0;
}

std::string Normalize(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if (c == 0xC3 && i + 1 < text.size()) {
            const char folded = FoldLatin1(static_cast<unsigned char>(text[i + 1]));
            if (folded) { out.push_back(folded); ++i; continue; }
        }
        if (c >= 'A' && c <= 'Z') out.push_back(static_cast<char>(c - 'A' + 'a'));
        else if (c < 0x80)        out.push_back(static_cast<char>(c));
        // Any other multi-byte glyph is dropped from the comparison.
    }
    return out;
}

std::string Trim(const char* text) {
    std::string s(text ? text : "");
    size_t begin = 0;
    size_t end = s.size();
    while (begin < end && (s[begin] == ' ' || s[begin] == '\t')) ++begin;
    while (end > begin && (s[end - 1] == ' ' || s[end - 1] == '\t')) --end;
    return s.substr(begin, end - begin);
}

bool Matches(const std::string& haystackNorm, const std::string& needleNorm) {
    return !needleNorm.empty() &&
           haystackNorm.find(needleNorm) != std::string::npos;
}

// ---- Shared choice data -----------------------------------------------------
const char* const kCurves[]       = { "Ease out", "Ease in-out", "Linear" };
const char* const kInputModes[]   = { "Raw input", "Sistema" };
const char* const kThemes[]       = { "Obsidian", "Graphite", "Midnight" };
const char* const kPacing[]       = { "60 Hz", "120 Hz", "144 Hz", "Ilimitado" };
const char* const kStatusStyles[] = { "Pontos", "Barras", "Texto" };
const char* const kKeys[]         = { "Nenhuma", "INSERT", "DELETE", "F1",
                                      "F2", "F3", "F4", "MOUSE 4", "MOUSE 5" };

// ---- Feature data ported from the reference project -------------------------
const char* const kKeyItems[]     = { "RMB", "V", "X1", "X2", "LMB", "E", "Sem Tecla" };
const char* const kModeItems[]    = { "Alternar", "Segurar", "Sempre" };
const char* const kBodyParts[]    = { "Cabeça", "Pescoço", "Peito", "Braços", "Pernas", "Pés" };
const char* const kBarPositions[] = { "Topo", "Direita", "Base", "Esquerda" };

// Lazy accessors over Settings::features. The maps keep every ported control
// alive between frames without one explicit field per feature.
bool& FeatureToggle(const char* key, bool def = false) {
    auto& map = State().settings.features.toggles;
    auto it = map.find(key);
    if (it == map.end()) it = map.emplace(key, def).first;
    return it->second;
}

float& FeatureValue(const char* key, float def = 0.0f) {
    auto& map = State().settings.features.values;
    auto it = map.find(key);
    if (it == map.end()) it = map.emplace(key, def).first;
    return it->second;
}

int& FeatureChoice(const char* key, int def = 0) {
    auto& map = State().settings.features.choices;
    auto it = map.find(key);
    if (it == map.end()) it = map.emplace(key, def).first;
    return it->second;
}

// ---- Geometry helpers -------------------------------------------------------
struct CardRect {
    ImVec2 pos;
    ImVec2 size;
};

CardRect GridCard(const ImVec2& origin, float cardW, float cardH, float gap,
                  int index) {
    const int col = index % 2;
    const int row = index / 2;
    return CardRect{
        ImVec2(origin.x + static_cast<float>(col) * (cardW + gap),
               origin.y + static_cast<float>(row) * (cardH + gap)),
        ImVec2(cardW, cardH)
    };
}

struct SplitLayout {
    CardRect left;
    CardRect rightTop;
    CardRect rightBottom;
};

SplitLayout MakeSplit(const ImVec2& origin, const ImVec2& size, float gap) {
    SplitLayout layout;
    const float leftW = (size.x - gap) * 0.56f;
    const float rightW = size.x - gap - leftW;
    const float topH = (size.y - gap) * 0.5f;

    layout.left.pos = origin;
    layout.left.size = ImVec2(leftW, size.y);

    layout.rightTop.pos = ImVec2(origin.x + leftW + gap, origin.y);
    layout.rightTop.size = ImVec2(rightW, topH);

    layout.rightBottom.pos = ImVec2(origin.x + leftW + gap, origin.y + topH + gap);
    layout.rightBottom.size = ImVec2(rightW, topH);
    return layout;
}

// ---- Visual helpers ---------------------------------------------------------
ImVec4 ThemePanel() {
    const Settings& s = State().settings;
    const Palette& p = Colors();
    switch (s.theme) {
    case 1: return Mix(p.panel, ImVec4(0.098f, 0.098f, 0.098f, 1.0f), 0.65f);
    case 2: return Mix(p.panel, ImVec4(0.035f, 0.050f, 0.090f, 1.0f), 0.70f);
    default: return p.panel;
    }
}

// A deliberately dangerous looking button used only to close the overlay.
bool DangerButton(const char* label, const ImVec2& pos, const ImVec2& size) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::PushID(label);
    ImGui::SetCursorScreenPos(pos);
    const bool clicked = ImGui::InvisibleButton("##danger", size);
    const bool hovered = ImGui::IsItemHovered();
    if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    ImGuiStorage* storage = ImGui::GetStateStorage();
    const ImGuiID hoverId = ImGui::GetID("##hover");
    float hover = storage->GetFloat(hoverId, 0.0f);
    hover = AnimHover(hover, hovered ? 1.0f : 0.0f, Dt());
    storage->SetFloat(hoverId, hover);

    const ImVec2 max(pos.x + size.x, pos.y + size.y);
    const ImVec4 fill = Mix(p.danger, ImVec4(1, 1, 1, 1), hover * 0.12f);
    dl->AddRectFilled(pos, max, U32(fill, 0.16f + 0.16f * hover), Px(9.0f));
    dl->AddRect(pos, max, U32(p.danger, 0.55f + 0.30f * hover), Px(9.0f), 0, Px(1.0f));

    const ImVec2 textSize = f.caption->CalcTextSizeA(f.caption->FontSize, FLT_MAX, 0.0f, label);
    const float centerY = pos.y + size.y * 0.5f;
    const float iconW = Px(16.0f);
    const float totalW = textSize.x + iconW;
    const float textX = pos.x + (size.x - totalW) * 0.5f;
    if (f.iconSmall) {
        DrawTextCentered(dl, f.iconSmall, ImVec2(textX + Px(5.0f), centerY),
                         U32(p.danger, 0.95f), Icons::Power);
    }
    dl->AddText(f.caption, f.caption->FontSize,
                ImVec2(textX + iconW, centerY - f.caption->FontSize * 0.5f),
                U32(p.text, 0.92f), label);

    ImGui::PopID();
    return clicked;
}

// =============================================================================
// Home feature registry
//
// The four function tabs (Aim / ESP / Player / Exploit) are described by one
// flat table. The grid view groups the rows into cards, and the search view
// filters the very same table, so both always stay in sync.
// =============================================================================
enum class RowKind { Toggle, Slider, Choice, Action };

struct FeatureRow {
    HomeTab tab = HomeTab::Aim;
    const char* group = "";
    const char* icon = Icons::Sliders;
    const char* label = "";
    RowKind kind = RowKind::Toggle;
    const char* key = "";
    bool defBool = false;
    float defVal = 0.0f;
    float minVal = 0.0f;
    float maxVal = 1.0f;
    const char* suffix = "";
    int precision = 0;
    const char* const* items = nullptr;
    int itemCount = 0;
    int defInt = 0;
};

FeatureRow MakeToggle(HomeTab tab, const char* group, const char* icon,
                      const char* label, const char* key, bool def = false) {
    FeatureRow r;
    r.tab = tab; r.group = group; r.icon = icon; r.label = label;
    r.kind = RowKind::Toggle; r.key = key; r.defBool = def;
    return r;
}

FeatureRow MakeSlider(HomeTab tab, const char* group, const char* icon,
                      const char* label, const char* key, float def,
                      float minValue, float maxValue,
                      const char* suffix = "", int precision = 0) {
    FeatureRow r;
    r.tab = tab; r.group = group; r.icon = icon; r.label = label;
    r.kind = RowKind::Slider; r.key = key; r.defVal = def;
    r.minVal = minValue; r.maxVal = maxValue;
    r.suffix = suffix; r.precision = precision;
    return r;
}

FeatureRow MakeChoice(HomeTab tab, const char* group, const char* icon,
                      const char* label, const char* key, int def,
                      const char* const* items, int count) {
    FeatureRow r;
    r.tab = tab; r.group = group; r.icon = icon; r.label = label;
    r.kind = RowKind::Choice; r.key = key; r.defInt = def;
    r.items = items; r.itemCount = count;
    return r;
}

FeatureRow MakeAction(HomeTab tab, const char* group, const char* icon,
                      const char* label) {
    FeatureRow r;
    r.tab = tab; r.group = group; r.icon = icon; r.label = label;
    r.kind = RowKind::Action;
    return r;
}

const FeatureRow kFeatures[] = {
    // ---- Aim ---------------------------------------------------------------
    MakeToggle(HomeTab::Aim, "Aimbot", Icons::Crosshairs, "Ativar Aimbot", "aim.enabled", true),
    MakeToggle(HomeTab::Aim, "Aimbot", Icons::Crosshairs, "Sem Keybind", "aim.nokey"),
    MakeChoice(HomeTab::Aim, "Aimbot", Icons::Crosshairs, "Tecla do Aimbot", "aim.key", 0, kKeyItems, 7),
    MakeChoice(HomeTab::Aim, "Aimbot", Icons::Crosshairs, "Modo", "aim.mode", 1, kModeItems, 3),
    MakeChoice(HomeTab::Aim, "Aimbot", Icons::Crosshairs, "Parte do Corpo", "aim.bone", 0, kBodyParts, 6),

    MakeSlider(HomeTab::Aim, "Mira", Icons::Sliders, "Velocidade", "aim.speed", 50.0f, 0.0f, 100.0f),
    MakeSlider(HomeTab::Aim, "Mira", Icons::Sliders, "FOV Horizontal", "aim.fovh", 8.0f, 0.0f, 180.0f),
    MakeSlider(HomeTab::Aim, "Mira", Icons::Sliders, "FOV Vertical", "aim.fovv", 8.0f, 0.0f, 180.0f),
    MakeSlider(HomeTab::Aim, "Mira", Icons::Sliders, "Distância Máxima", "aim.distance", 500.0f, 0.0f, 1000.0f),

    MakeToggle(HomeTab::Aim, "Correção", Icons::Shield, "Mostrar FOV", "aim.showFov", true),
    MakeToggle(HomeTab::Aim, "Correção", Icons::Shield, "Atraso de Fixação", "aim.delay"),
    MakeToggle(HomeTab::Aim, "Correção", Icons::Shield, "Ignorar NPCs", "aim.ignoreNpc"),
    MakeToggle(HomeTab::Aim, "Correção", Icons::Shield, "Ignorar Mortos", "aim.ignoreDead", true),
    MakeToggle(HomeTab::Aim, "Correção", Icons::Shield, "Apenas Visível", "aim.visible", true),

    MakeToggle(HomeTab::Aim, "Comportamento", Icons::Bolt, "Sticky Aim", "aim.sticky"),
    MakeToggle(HomeTab::Aim, "Comportamento", Icons::Bolt, "Modo Legit", "aim.legit", true),
    MakeToggle(HomeTab::Aim, "Comportamento", Icons::Bolt, "Previsão de Movimento", "aim.prediction"),
    MakeToggle(HomeTab::Aim, "Comportamento", Icons::Bolt, "Modo Curvo", "aim.curve"),
    MakeToggle(HomeTab::Aim, "Comportamento", Icons::Bolt, "Destacar Alvo", "aim.highlight"),

    // ---- ESP ---------------------------------------------------------------
    MakeToggle(HomeTab::ESP, "ESP de Jogadores", Icons::Eye, "Ativar ESP", "esp.player.enabled", true),
    MakeSlider(HomeTab::ESP, "ESP de Jogadores", Icons::Eye, "Distância Máxima", "esp.player.distance", 300.0f, 0.0f, 1000.0f),
    MakeToggle(HomeTab::ESP, "ESP de Jogadores", Icons::Eye, "Ignorar a Si Mesmo", "esp.player.ignoreSelf", true),
    MakeToggle(HomeTab::ESP, "ESP de Jogadores", Icons::Eye, "Ignorar NPCs", "esp.player.ignoreNpc"),
    MakeToggle(HomeTab::ESP, "ESP de Jogadores", Icons::Eye, "Ignorar Mortos", "esp.player.ignoreDead", true),

    MakeToggle(HomeTab::ESP, "Formas", Icons::Layers, "Caixa", "esp.player.box", true),
    MakeToggle(HomeTab::ESP, "Formas", Icons::Layers, "Caixa Preenchida", "esp.player.boxFill"),
    MakeToggle(HomeTab::ESP, "Formas", Icons::Layers, "Esqueleto", "esp.player.skeleton"),
    MakeToggle(HomeTab::ESP, "Formas", Icons::Layers, "Círculo na Cabeça", "esp.player.headCircle"),
    MakeToggle(HomeTab::ESP, "Formas", Icons::Layers, "Linhas Guia", "esp.player.snaplines"),

    MakeToggle(HomeTab::ESP, "Textos", Icons::ChartLine, "Texto de Vida", "esp.player.health"),
    MakeToggle(HomeTab::ESP, "Textos", Icons::ChartLine, "Texto de Colete", "esp.player.armor"),
    MakeToggle(HomeTab::ESP, "Textos", Icons::ChartLine, "Nome do Jogador", "esp.player.name", true),
    MakeToggle(HomeTab::ESP, "Textos", Icons::ChartLine, "Nome da Arma", "esp.player.weapon"),
    MakeToggle(HomeTab::ESP, "Textos", Icons::ChartLine, "Distância", "esp.player.distanceText"),

    MakeToggle(HomeTab::ESP, "Barras", Icons::Monitor, "Barra de Vida", "esp.player.healthBar", true),
    MakeChoice(HomeTab::ESP, "Barras", Icons::Monitor, "Posição da Vida", "esp.player.healthPos", 0, kBarPositions, 4),
    MakeToggle(HomeTab::ESP, "Barras", Icons::Monitor, "Barra de Colete", "esp.player.armorBar", true),
    MakeChoice(HomeTab::ESP, "Barras", Icons::Monitor, "Posição do Colete", "esp.player.armorPos", 0, kBarPositions, 4),

    // ---- Player ------------------------------------------------------------
    MakeToggle(HomeTab::Player, "Vida / Defesa", Icons::Shield, "Modo Deus", "player.god"),
    MakeToggle(HomeTab::Player, "Vida / Defesa", Icons::Shield, "Semi Modo Deus", "player.semiGod"),
    MakeToggle(HomeTab::Player, "Vida / Defesa", Icons::Shield, "Imortal (Anti-Lock)", "player.immortal"),

    MakeToggle(HomeTab::Player, "Movimento", Icons::Bolt, "Corrida Rápida", "player.sprint"),
    MakeSlider(HomeTab::Player, "Movimento", Icons::Bolt, "Multiplicador", "player.speed", 1.5f, 1.0f, 10.0f, "x", 1),
    MakeToggle(HomeTab::Player, "Movimento", Icons::Bolt, "Cinto de Segurança", "player.seatbelt", true),
    MakeToggle(HomeTab::Player, "Movimento", Icons::Bolt, "Roubar Carro", "player.carjack"),

    MakeSlider(HomeTab::Player, "Ações", Icons::Sparkles, "Cura (quantidade)", "player.healAmount", 100.0f, 0.0f, 200.0f),
    MakeAction(HomeTab::Player, "Ações", Icons::Sparkles, "Restaurar Vida"),
    MakeSlider(HomeTab::Player, "Ações", Icons::Sparkles, "Colete (quantidade)", "player.armorAmount", 100.0f, 0.0f, 200.0f),
    MakeAction(HomeTab::Player, "Ações", Icons::Sparkles, "Restaurar Colete"),
    MakeAction(HomeTab::Player, "Ações", Icons::Sparkles, "Reviver"),

    MakeToggle(HomeTab::Player, "Corpo a Corpo", Icons::Crosshairs, "Corpo a Corpo Explosivo", "player.explosiveMelee"),
    MakeToggle(HomeTab::Player, "Corpo a Corpo", Icons::Crosshairs, "Soco Único", "player.onePunch"),
    MakeSlider(HomeTab::Player, "Corpo a Corpo", Icons::Crosshairs, "Dano do Soco", "player.punchDamage", 100.0f, 0.0f, 500.0f),

    // ---- Exploit -----------------------------------------------------------
    MakeToggle(HomeTab::Exploit, "Anti AFK / Rede", Icons::Wifi, "Anti AFK", "exp.afk"),
    MakeSlider(HomeTab::Exploit, "Anti AFK / Rede", Icons::Wifi, "Intervalo (s)", "exp.afkInterval", 30.0f, 1.0f, 300.0f),
    MakeToggle(HomeTab::Exploit, "Anti AFK / Rede", Icons::Wifi, "Invisível", "exp.invisible"),
    MakeToggle(HomeTab::Exploit, "Anti AFK / Rede", Icons::Wifi, "Falsificar Rede", "exp.fakeNetwork"),
    MakeToggle(HomeTab::Exploit, "Anti AFK / Rede", Icons::Wifi, "Usar Flag Alpha", "exp.alphaFlag"),

    MakeToggle(HomeTab::Exploit, "Movimento", Icons::Bolt, "Rolamento Infinito", "exp.roll"),
    MakeToggle(HomeTab::Exploit, "Movimento", Icons::Bolt, "Impulso ao Correr", "exp.boost"),
    MakeToggle(HomeTab::Exploit, "Movimento", Icons::Bolt, "Super Pulo", "exp.superJump"),
    MakeToggle(HomeTab::Exploit, "Movimento", Icons::Bolt, "Pulo da Besta", "exp.beastJump"),
    MakeToggle(HomeTab::Exploit, "Movimento", Icons::Bolt, "No Clip", "exp.noClip"),

    MakeToggle(HomeTab::Exploit, "Proteção", Icons::Lock, "Bloquear Teleporte de Admin", "exp.blockAdminTp"),
    MakeSlider(HomeTab::Exploit, "Proteção", Icons::Lock, "Distância Máxima do Passo", "exp.maxStep", 50.0f, 0.0f, 500.0f),
    MakeToggle(HomeTab::Exploit, "Proteção", Icons::Lock, "Proteção Anti-Attach", "exp.antiAttach"),
    MakeToggle(HomeTab::Exploit, "Proteção", Icons::Lock, "Sessão Solo", "exp.solo"),

    MakeSlider(HomeTab::Exploit, "Teleporte / FOV", Icons::Monitor, "X", "exp.tpX", 0.0f, -10000.0f, 10000.0f),
    MakeSlider(HomeTab::Exploit, "Teleporte / FOV", Icons::Monitor, "Y", "exp.tpY", 0.0f, -10000.0f, 10000.0f),
    MakeSlider(HomeTab::Exploit, "Teleporte / FOV", Icons::Monitor, "Z", "exp.tpZ", 0.0f, -1000.0f, 2000.0f),
    MakeSlider(HomeTab::Exploit, "Teleporte / FOV", Icons::Monitor, "Valor do FOV", "exp.fovValue", 60.0f, 10.0f, 160.0f),
};

void RenderFeatureRow(const FeatureRow& row) {
    switch (row.kind) {
    case RowKind::Toggle:
        ToggleRow(row.label, &FeatureToggle(row.key, row.defBool));
        break;
    case RowKind::Slider:
        SliderRow(row.label, &FeatureValue(row.key, row.defVal),
                  row.minVal, row.maxVal, row.suffix, row.precision);
        break;
    case RowKind::Choice:
        ChoiceRow(row.label, &FeatureChoice(row.key, row.defInt),
                  row.items, row.itemCount);
        break;
    case RowKind::Action:
        ActionRow(row.label);
        break;
    }
}

// Guarantee that every registered feature key exists in the store, so a saved
// preset captures the complete state even for tabs the user has never opened.
void EnsureAllFeatures() {
    const int count = static_cast<int>(sizeof(kFeatures) / sizeof(kFeatures[0]));
    for (int i = 0; i < count; ++i) {
        const FeatureRow& row = kFeatures[i];
        switch (row.kind) {
        case RowKind::Toggle: FeatureToggle(row.key, row.defBool); break;
        case RowKind::Slider: FeatureValue(row.key, row.defVal); break;
        case RowKind::Choice: FeatureChoice(row.key, row.defInt); break;
        case RowKind::Action: break;
        }
    }
}

void DrawFeatureGrid(HomeTab tab, const CardRect* cards, const ImVec2& cardSize) {
    const int count = static_cast<int>(sizeof(kFeatures) / sizeof(kFeatures[0]));
    int slot = 0;
    for (int i = 0; i < count && slot < 4; ) {
        if (kFeatures[i].tab != tab) { ++i; continue; }
        const char* group = kFeatures[i].group;
        const char* icon = kFeatures[i].icon;
        char id[64];
        std::snprintf(id, sizeof(id), "home_%s_%d", TabKey(tab), slot);
        CardBegin(id, icon, group, cards[slot].pos, cardSize);
        while (i < count && kFeatures[i].tab == tab &&
               std::strcmp(kFeatures[i].group, group) == 0) {
            RenderFeatureRow(kFeatures[i]);
            ++i;
        }
        CardEnd();
        ++slot;
    }
}

void DrawPlayersTab(const CardRect* cards, const ImVec2& cardSize) {
    static const char* names[] = { "Michael", "Franklin", "Trevor", "Lamar", "Lester" };
    static const char* ids[]   = { "12", "27", "33", "41", "58" };
    static const char* dists[] = { "12 m", "46 m", "130 m", "231 m", "480 m" };

    CardBegin("players_list", Icons::User, "Lista de Jogadores", cards[0].pos, cardSize);
    SubCaption("JOGADORES PRÓXIMOS");
    for (int i = 0; i < 5; ++i) {
        char tag[16];
        std::snprintf(tag, sizeof(tag), "ID %s", ids[i]);
        StatusRow(names[i], dists[i], tag,
                  i == 0 ? Colors().success : Colors().muted);
    }
    CardEnd();

    CardBegin("players_filters", Icons::Layers, "Filtros", cards[1].pos, cardSize);
    ToggleRow("Ignorar Amigos", &FeatureToggle("players.ignoreFriends"));
    ToggleRow("Ignorar Staff", &FeatureToggle("players.ignoreStaff"));
    ToggleRow("Apenas Vivos", &FeatureToggle("players.onlyAlive", true));
    ToggleRow("Apenas na Mira", &FeatureToggle("players.onlyAim"));
    ToggleRow("Ordenar por Distância", &FeatureToggle("players.sortDistance", true));
    CardEnd();

    int& sel = FeatureChoice("players.selected", 0);
    if (sel < 0 || sel > 4) sel = 0;

    CardBegin("players_actions", Icons::Crosshairs, "Jogador Selecionado",
              cards[2].pos, cardSize);
    ChoiceRow("Jogador", &sel, names, 5);
    SliderRow("Distância de Teleporte", &FeatureValue("players.tpDistance", 2.0f),
              0.0f, 10.0f, " m", 1);
    ActionRow("Espectar Jogador");
    ActionRow("Teleportar para o Jogador");
    ActionRow("Trazer Jogador");
    CardEnd();

    CardBegin("players_info", Icons::ChartLine, "Informações", cards[3].pos, cardSize);
    StatusRow("Total", "5 jogadores", "ONLINE", Colors().success);
    StatusRow("Mais Próximo", names[0], dists[0], Colors().success);
    StatusRow("Selecionado", names[sel], "ALVO", Colors().warning);
    ToggleRow("Mostrar IDs no ESP", &FeatureToggle("players.showIds", true));
    CardEnd();
}

void DrawConfigTab(const CardRect* cards, const ImVec2& cardSize) {
    Settings& s = State().settings;

    CardBegin("config_theme", Icons::Palette, "Aparência", cards[0].pos, cardSize);
    ChoiceRow("Tema do painel", &s.theme, kThemes, 3);
    SliderRow("Intensidade do acento", &s.accentIntensity, 0.0f, 100.0f, "%", 0);
    ToggleRow("Glow do acento", &s.glow);
    ToggleRow("Sombras suaves", &s.softShadows);
    CardEnd();

    CardBegin("config_keys", Icons::Keyboard, "Teclas", cards[1].pos, cardSize);
    ChoiceRow("Tecla do menu", &s.menuKey, kKeys, 9);
    ChoiceRow("Tecla de toggle", &s.toggleKey, kKeys, 9);
    ChoiceRow("Tecla de captura", &s.captureKey, kKeys, 9);
    ToggleRow("Raw input", &s.rawInput);
    CardEnd();

    CardBegin("config_interface", Icons::Sliders, "Interface", cards[2].pos, cardSize);
    SliderRow("Opacidade da superfície", &s.surfaceOpacity, 60.0f, 100.0f, "%", 0);
    SliderRow("Raio dos cantos", &s.cornerRadius, 6.0f, 24.0f, " px", 0);
    ToggleRow("Feedback de hover", &s.hoverFeedback);
    ToggleRow("Métricas ao vivo", &s.liveMetrics);
    CardEnd();

    CardBegin("config_system", Icons::Gear, "Sistema", cards[3].pos, cardSize);
    TextRow("Nome do perfil", s.profileName,
            static_cast<int>(sizeof(s.profileName)), "Nome do perfil");
    TextRow("Alias de busca", s.searchAlias,
            static_cast<int>(sizeof(s.searchAlias)), "/");
    ToggleRow("Iniciar com Windows", &s.startWithWindows);
    if (ActionRow("Restaurar Padrões")) {
        s.features.toggles.clear();
        s.features.values.clear();
        s.features.choices.clear();
        s.features.colors.clear();
    }
    CardEnd();
}

void DrawSearchResults(const ImVec2& pos, const ImVec2& size,
                       const std::string& queryNorm) {
    CardBegin("search_results_card", Icons::Search, "Resultados da Busca",
              pos, size);

    // Fill the full-height result card row by row, reserving room for the
    // "+N more" line so a broad query can never clip its final entry.
    int shown = 0;
    int matches = 0;
    float used = 0.0f;
    const float budget = Px(430.0f);
    std::string lastGroupKey;
    char header[160];

    const int count = static_cast<int>(sizeof(kFeatures) / sizeof(kFeatures[0]));
    for (int i = 0; i < count; ++i) {
        const FeatureRow& row = kFeatures[i];
        const std::string hay = Normalize(std::string(row.group) + " " + row.label);
        if (!Matches(hay, queryNorm)) continue;
        ++matches;

        float rowHeight = Px(34.0f);
        if (row.kind == RowKind::Toggle)      rowHeight = Px(33.0f);
        else if (row.kind == RowKind::Slider) rowHeight = Px(42.0f);
        else if (row.kind == RowKind::Choice) rowHeight = Px(34.0f);

        char groupKey[96];
        std::snprintf(groupKey, sizeof(groupKey), "%s/%s", TabKey(row.tab), row.group);
        const bool needHeader = (lastGroupKey != groupKey);
        const float extra = rowHeight + (needHeader ? Px(18.0f) : 0.0f);
        if (used + extra > budget) continue; // keep counting for the "+N" line

        if (needHeader) {
            lastGroupKey = groupKey;
            std::snprintf(header, sizeof(header), "%s  ·  %s",
                          TabLabel(row.tab), row.group);
            SubCaption(header);
            used += Px(18.0f);
        }
        RenderFeatureRow(row);
        used += rowHeight;
        ++shown;
    }

    if (matches == 0) {
        SubCaption("Nenhuma função encontrada");
    } else if (matches > shown) {
        std::snprintf(header, sizeof(header),
                      "+ %d resultado(s) — refine a busca", matches - shown);
        SubCaption(header);
    }

    CardEnd();
}

} // namespace

// =============================================================================
// Frame metrics
// =============================================================================
void Interface::UpdateMetrics() {
    const float ms = std::clamp(ImGui::GetIO().DeltaTime * 1000.0f, 0.01f, 500.0f);

    // Shift the rolling window left by one and append the newest sample.
    for (size_t i = 1; i < frameSamples_.size(); ++i) {
        frameSamples_[i - 1] = frameSamples_[i];
    }
    frameSamples_[frameSamples_.size() - 1] = ms;
    if (frameCount_ < static_cast<int>(frameSamples_.size())) {
        ++frameCount_;
    }

    float sum = 0.0f;
    const int first = static_cast<int>(frameSamples_.size()) - frameCount_;
    for (int i = 0; i < frameCount_; ++i) {
        sum += frameSamples_[static_cast<size_t>(first + i)];
    }
    const float avg = (frameCount_ > 0) ? sum / static_cast<float>(frameCount_) : ms;
    fps_ = (avg > 0.001f) ? 1000.0f / avg : 0.0f;
}

// =============================================================================
// Root
// =============================================================================
void Interface::Draw(OverlayWindow& window) {
    AppState& st = State();
    Settings& s = st.settings;

    // Push live settings into the animation/colour systems.
    SetMotionEnabled(s.motion);
    SetHoverEnabled(s.hoverFeedback);
    SetMotionSpeed(s.motionSpeed);
    SetEaseMode(s.transitionCurve);

    // Accent colour + intensity control. At 100% the picked colour is used as
    // is; lower values dim it smoothly (the slider used to have no effect).
    const float intensity = std::clamp(s.accentIntensity / 100.0f, 0.0f, 1.0f);
    const float accentGain = 0.30f + 0.70f * intensity;
    Colors().accent = ImVec4(std::clamp(s.accent[0], 0.0f, 1.0f) * accentGain,
                             std::clamp(s.accent[1], 0.0f, 1.0f) * accentGain,
                             std::clamp(s.accent[2], 0.0f, 1.0f) * accentGain,
                             1.0f);

    UpdateMetrics();

    ImGuiIO& io = ImGui::GetIO();
    const float dt = Dt();
    const Palette& p = Colors();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // ---- Boot fade -------------------------------------------------------
    if (bootTime_ < 0.0f) bootTime_ = static_cast<float>(ImGui::GetTime());
    float boot = std::clamp((static_cast<float>(ImGui::GetTime()) - bootTime_) / 0.42f,
                            0.0f, 1.0f);
    boot = EaseOutCubic(boot);

    // Content transition. Tabs slide horizontally in the direction of travel;
    // page switches rise slightly. This animation is scoped to the content
    // area only - tying it to the root alpha made the whole panel (sidebar and
    // top bar) flash on every page change.
    const int pageIndex = static_cast<int>(st.page);
    const int tabIndex = static_cast<int>(st.tab);
    if (lastPage_ < 0) {
        lastPage_ = pageIndex;
        lastTab_ = tabIndex;
        pageAnim_ = 1.0f;
        pageDir_ = 0.0f;
    } else if (pageIndex != lastPage_) {
        lastPage_ = pageIndex;
        lastTab_ = tabIndex;
        pageDir_ = 0.0f;
        pageAnim_ = MotionEnabled() ? 0.0f : 1.0f;
    } else if (tabIndex != lastTab_) {
        pageDir_ = (tabIndex > lastTab_) ? 1.0f : -1.0f;
        lastTab_ = tabIndex;
        pageAnim_ = MotionEnabled() ? 0.0f : 1.0f;
    }
    if (!MotionEnabled()) {
        pageAnim_ = 1.0f; // master switch off: content switches instantly
    } else if (pageAnim_ < 1.0f) {
        const float speed = std::max(0.35f, MotionSpeed() / 100.0f);
        pageAnim_ = std::min(1.0f, pageAnim_ + dt * 5.4f * speed);
    }
    const float pageEase = EaseOutCubic(pageAnim_);

    const float alpha = boot;
    GlobalAlpha() = alpha;
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);
    if (!frontOnce_) {
        // Bring the real surface above Dear ImGui's implicit fallback window.
        ImGui::SetNextWindowFocus();
        frontOnce_ = true;
    }

    const ImGuiWindowFlags rootFlags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoNavFocus |
        ImGuiWindowFlags_NoBackground;

    ImGui::Begin("##nexys_root", nullptr, rootFlags);
    dl = ImGui::GetWindowDrawList();

    // ---- Panel geometry ---------------------------------------------------
    const ImVec2 panelSize(Px(config::kPanelWidth), Px(config::kPanelHeight));
    const ImVec2 panelPos((io.DisplaySize.x - panelSize.x) * 0.5f,
                          (io.DisplaySize.y - panelSize.y) * 0.5f);
    const ImVec2 panelEnd(panelPos.x + panelSize.x, panelPos.y + panelSize.y);

    const float panelRadius = Px(std::clamp(s.cornerRadius + 4.0f, 8.0f, 26.0f));
    const float opacity = s.reduceTransparency
        ? 1.0f
        : std::clamp(s.surfaceOpacity / 100.0f, 0.60f, 1.0f);

    // Soft elevation around the whole panel.
    for (int i = 16; i >= 1; --i) {
        const float expand = Px(1.5f * static_cast<float>(i));
        const float layer = 0.020f * (1.0f - static_cast<float>(i) / 18.0f);
        dl->AddRectFilled(ImVec2(panelPos.x - expand, panelPos.y - expand),
                          ImVec2(panelEnd.x + expand, panelEnd.y + expand),
                          U32(p.shadow, layer * 1.8f), panelRadius + expand);
    }

    // Optional accent bloom.
    if (s.glow) {
        const float glow = Px(7.0f);
        dl->AddRectFilled(ImVec2(panelPos.x - glow, panelPos.y - glow),
                          ImVec2(panelEnd.x + glow, panelEnd.y + glow),
                          U32(p.accent, 0.018f), panelRadius + glow);
    }

    // At 100% the fill is truly opaque, so the desktop behind the overlay can
    // never tint the dark surface. Lower values in Appearance let it blend again.
    const ImVec4 panelFill = ThemePanel();
    dl->AddRectFilled(panelPos, panelEnd, U32(panelFill, opacity), panelRadius);
    dl->AddRect(panelPos, panelEnd, U32(p.border, 0.75f), panelRadius, 0, Px(1.0f));

    // Sidebar background: rounded on the left only.
    const ImVec2 sidebarEnd(panelPos.x + Px(config::kSidebarWidth), panelEnd.y);
    dl->AddRectFilled(panelPos, sidebarEnd, U32(p.bg, opacity),
                      panelRadius, ImDrawFlags_RoundCornersLeft);

    // Vertical split line between sidebar and content.
    dl->AddLine(ImVec2(sidebarEnd.x, panelPos.y + panelRadius),
                ImVec2(sidebarEnd.x, panelEnd.y - panelRadius),
                U32(p.borderSoft, 0.55f), Px(1.0f));

    // ---- Chrome ----------------------------------------------------------
    DrawSidebar(panelPos, panelSize);

    const ImVec2 topBarPos(panelPos.x + Px(config::kSidebarWidth), panelPos.y);
    const ImVec2 topBarSize(panelSize.x - Px(config::kSidebarWidth), Px(config::kTopBarHeight));
    DrawTopBar(topBarPos, topBarSize);

    // ---- Content ---------------------------------------------------------
    const float pad = Px(config::kContentPadding);
    const ImVec2 contentPos(panelPos.x + Px(config::kSidebarWidth) + pad,
                            panelPos.y + Px(config::kTopBarHeight) + Px(18.0f));
    const ImVec2 contentSize(panelSize.x - Px(config::kSidebarWidth) - pad * 2.0f,
                             panelSize.y - Px(config::kTopBarHeight) - Px(18.0f) - pad);

    const float slideX = (1.0f - pageEase) * Px(26.0f) * pageDir_;
    const float slideY = (pageDir_ == 0.0f) ? (1.0f - pageEase) * Px(10.0f) : 0.0f;
    const float contentAlpha = 0.55f + 0.45f * pageEase;
    const ImVec2 pagePos(contentPos.x + slideX, contentPos.y + slideY);

    const float previousAlpha = GlobalAlpha();
    GlobalAlpha() = alpha * contentAlpha;
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha * contentAlpha);
    ImGui::PushClipRect(ImVec2(contentPos.x - Px(28.0f), contentPos.y - Px(28.0f)),
                        ImVec2(contentPos.x + contentSize.x + Px(28.0f),
                               contentPos.y + contentSize.y + Px(28.0f)), true);

    // Global search: typing in the top bar shows matching functions from every
    // category, no matter which page is currently selected.
    const std::string queryText = Trim(st.search);
    if (!queryText.empty()) {
        DrawHome(pagePos, contentSize); // DrawHome renders the search results and returns early
    } else {
        switch (st.page) {
        case Page::Home:       DrawHome(pagePos, contentSize); break;
        case Page::Profile:    DrawProfile(pagePos, contentSize); break;
        case Page::Controls:   DrawControls(pagePos, contentSize); break;
        case Page::Appearance: DrawAppearance(pagePos, contentSize); break;
        case Page::Settings:   DrawSettings(pagePos, contentSize, window); break;
        }
    }

    ImGui::PopClipRect();
    ImGui::PopStyleVar();
    GlobalAlpha() = previousAlpha;

    ImGui::End();

    ImGui::PopStyleVar();
    GlobalAlpha() = 1.0f;

    // Window dragging: pressing anywhere on the panel that is not an
    // interactive widget (or an open popup) moves the borderless overlay. The
    // cursor is never changed for this, matching the reference overlays.
    const bool overPanel = io.MousePos.x >= panelPos.x && io.MousePos.x <= panelEnd.x &&
                           io.MousePos.y >= panelPos.y && io.MousePos.y <= panelEnd.y;
    const bool anyPopup = ImGui::IsPopupOpen(
        nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
    const bool dragRegionHovered = overPanel && !anyPopup &&
                                   !ImGui::IsAnyItemActive() &&
                                   !ImGui::IsAnyItemHovered();

    // Real cursor position in client space: still valid before the overlay has
    // keyboard focus, unlike io.MousePos.
    POINT cursor = {};
    GetCursorPos(&cursor);
    ScreenToClient(window.Handle(), &cursor);
    const bool cursorInsidePanel = cursor.x >= panelPos.x && cursor.x <= panelEnd.x &&
                                   cursor.y >= panelPos.y && cursor.y <= panelEnd.y;

    window.UpdateWindowDrag(dragRegionHovered, cursorInsidePanel);
}

// =============================================================================
// Sidebar
// =============================================================================
void Interface::DrawSidebar(const ImVec2& panelPos, const ImVec2& panelSize) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    AppState& st = State();

    const float x = panelPos.x;
    const float y = panelPos.y;
    const float w = Px(config::kSidebarWidth);
    const float pad = Px(20.0f);

    // ---- Brand block -----------------------------------------------------
    const float logoSize = Px(42.0f);
    const ImVec2 logoMin(x + pad, y + Px(26.0f));
    const ImVec2 logoMax(logoMin.x + logoSize, logoMin.y + logoSize);

    dl->AddRectFilled(ImVec2(logoMin.x - Px(2.0f), logoMin.y - Px(2.0f)),
                      ImVec2(logoMax.x + Px(2.0f), logoMax.y + Px(2.0f)),
                      U32(p.accent, 0.045f), Px(15.0f));
    dl->AddRectFilled(logoMin, logoMax, U32(p.control, 0.58f), Px(13.0f));
    dl->AddRect(logoMin, logoMax, U32(p.border, 0.95f), Px(13.0f), 0, Px(1.0f));
    if (f.logo) {
        DrawTextCentered(dl, f.logo,
                         ImVec2((logoMin.x + logoMax.x) * 0.5f,
                                (logoMin.y + logoMax.y) * 0.5f),
                         U32(p.text, 0.96f), "NX");
    }

    const float nameX = logoMax.x + Px(12.0f);
    if (f.logo) {
        DrawTextSpaced(dl, f.logo, ImVec2(nameX, logoMin.y + Px(1.0f)),
                       U32(p.text, 0.96f), "Nexys External", Px(0.2f));
    }
    if (f.tiny) {
        DrawTextSpaced(dl, f.tiny, ImVec2(nameX, logoMin.y + Px(24.0f)),
                       U32(p.dim, 0.95f), "PREMIUM SUITE", Px(1.2f));
    }

    // ---- Navigation ------------------------------------------------------
    const float labelY = y + Px(98.0f);
    if (f.tiny) {
        DrawTextSpaced(dl, f.tiny, ImVec2(x + pad, labelY),
                       U32(p.dim, 0.9f), "MENU", Px(1.6f));
    }

    struct NavDef {
        Page page;
        const char* icon;
        const char* label;
    };
    const NavDef defs[] = {
        { Page::Profile,    Icons::User,    "Profile" },
        { Page::Controls,   Icons::Gamepad, "Controls" },
        { Page::Appearance, Icons::Palette, "Appearance" },
    };

    struct TabDef {
        HomeTab tab;
        const char* icon;
        const char* label;
    };
    const TabDef tabDefs[] = {
        { HomeTab::Aim,     Icons::Crosshairs, "Aim" },
        { HomeTab::ESP,     Icons::Eye,        "ESP" },
        { HomeTab::Player,  Icons::Shield,     "Player" },
        { HomeTab::Players, Icons::Layers,     "Players" },
        { HomeTab::Exploit, Icons::Bolt,       "Exploit" },
        { HomeTab::Config,  Icons::Sliders,    "Config" },
    };

    const float itemW = w - pad * 2.0f;
    const float itemH = Px(40.0f);
    const float gap = Px(6.0f);
    float navY = y + Px(114.0f);

    for (const NavDef& def : defs) {
        if (NavItem(def.icon, def.label, st.page == def.page,
                    ImVec2(x + pad, navY), ImVec2(itemW, itemH))) {
            st.page = def.page;
        }
        navY += itemH + gap;
    }

    // Function categories moved here from the old top bar. Selecting one shows
    // the matching card grid on the Home page.
    if (f.tiny) {
        DrawTextSpaced(dl, f.tiny, ImVec2(x + pad, navY + Px(2.0f)),
                       U32(p.dim, 0.9f), "FUNÇÕES", Px(1.6f));
    }
    navY += Px(22.0f);

    for (const TabDef& def : tabDefs) {
        const bool selected = (st.page == Page::Home && st.tab == def.tab);
        if (NavItem(def.icon, def.label, selected,
                    ImVec2(x + pad, navY), ImVec2(itemW, itemH))) {
            st.page = Page::Home;
            st.tab = def.tab;
        }
        navY += itemH + gap;
    }

    // Settings pinned to the bottom, above the profile card.
    const float userH = Px(60.0f);
    const ImVec2 userMin(x + pad, y + panelSize.y - Px(20.0f) - userH);
    const float settingsY = userMin.y - Px(14.0f) - itemH;
    if (NavItem(Icons::Gear, "Settings", st.page == Page::Settings,
                ImVec2(x + pad, settingsY), ImVec2(itemW, itemH))) {
        st.page = Page::Settings;
    }

    // ---- User card -------------------------------------------------------
    const ImVec2 userMax(x + w - pad, userMin.y + userH);
    dl->AddRectFilled(userMin, userMax, U32(p.surface, 0.52f), Px(12.0f));
    dl->AddRect(userMin, userMax, U32(p.border, 0.55f), Px(12.0f), 0, Px(1.0f));

    const ImVec2 avatarCenter(userMin.x + Px(30.0f), (userMin.y + userMax.y) * 0.5f);
    dl->AddCircleFilled(avatarCenter, Px(15.0f), U32(p.control, 0.85f));
    dl->AddCircle(avatarCenter, Px(15.0f), U32(p.border, 0.9f), 0, Px(1.0f));
    if (f.caption) {
        DrawTextCentered(dl, f.caption, avatarCenter, U32(p.text, 0.92f), "A");
    }

    if (f.caption) {
        dl->AddText(f.caption, f.caption->FontSize,
                    ImVec2(userMin.x + Px(54.0f), userMin.y + Px(15.0f)),
                    U32(p.text, 0.88f), "Nexys User");
    }
    StatusDot(ImVec2(userMin.x + Px(57.0f), userMin.y + Px(39.0f)), p.success, Px(2.2f));
    if (f.tiny) {
        dl->AddText(f.tiny, f.tiny->FontSize,
                    ImVec2(userMin.x + Px(64.0f), userMin.y + Px(33.0f)),
                    U32(p.muted, 0.9f), "Premium");
    }
    if (f.tiny) {
        dl->AddText(f.tiny, f.tiny->FontSize,
                    ImVec2(userMax.x - Px(48.0f), userMin.y + Px(15.0f)),
                    U32(p.dim, 0.85f), "v2.4");
    }
}

// =============================================================================
// Top bar: section title + search (the categories live in the sidebar now)
// =============================================================================
void Interface::DrawTopBar(const ImVec2& pos, const ImVec2& size) {
    const Palette& p = Colors();
    const Fonts& f = GetFonts();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    AppState& st = State();

    const float pad = Px(config::kContentPadding);

    // Divider under the top bar.
    dl->AddLine(ImVec2(pos.x + pad, pos.y + size.y),
                ImVec2(pos.x + size.x - pad, pos.y + size.y),
                U32(p.borderSoft, 0.45f), Px(1.0f));

    // Left: the current section. The function categories (Aim, ESP, ...) are
    // selected from the sidebar, so the top bar just reflects the active one.
    const char* title = "Player";
    const char* kicker = "FUNÇÃO";
    const bool searching = !Trim(st.search).empty();
    if (searching) {
        title = "Busca";
        kicker = "RESULTADOS";
    } else {
        switch (st.page) {
        case Page::Home:       title = TabLabel(st.tab); kicker = "FUNÇÃO"; break;
        case Page::Profile:    title = "Profile";     kicker = "CONTA";   break;
        case Page::Controls:   title = "Controls";    kicker = "ENTRADA"; break;
        case Page::Appearance: title = "Appearance";  kicker = "VISUAL";  break;
        case Page::Settings:   title = "Settings";    kicker = "SISTEMA"; break;
        }
    }

    const float centerY = pos.y + size.y * 0.5f - Px(6.0f);
    if (f.tiny) {
        DrawTextSpaced(dl, f.tiny, ImVec2(pos.x + pad, centerY - Px(13.0f)),
                       U32(p.dim, 0.9f), kicker, Px(1.6f));
    }
    if (f.title) {
        dl->AddText(f.title, f.title->FontSize,
                    ImVec2(pos.x + pad, centerY + Px(1.0f)),
                    U32(p.text, 0.96f), title);
    } else if (f.body) {
        dl->AddText(f.body, f.body->FontSize,
                    ImVec2(pos.x + pad, centerY),
                    U32(p.text, 0.96f), title);
    }

    // Search field on the right.
    const float searchW = Px(300.0f);
    const float searchH = Px(38.0f);
    const ImVec2 searchPos(pos.x + size.x - pad - searchW,
                           pos.y + (size.y - searchH) * 0.5f - Px(2.0f));
    SearchField("top_search", st.search, static_cast<int>(sizeof(st.search)),
                searchPos, ImVec2(searchW, searchH), "busque por 42 funções");
}

// =============================================================================
// Home - per-tab card grids + global search results
// =============================================================================
void Interface::DrawHome(const ImVec2& pos, const ImVec2& size) {
    const float gap = Px(config::kCardGap);
    const float cardW = (size.x - gap) * 0.5f;
    const float cardH = (size.y - gap) * 0.5f;
    const ImVec2 cardSize(cardW, cardH);

    CardRect cards[4] = {
        GridCard(pos, cardW, cardH, gap, 0),
        GridCard(pos, cardW, cardH, gap, 1),
        GridCard(pos, cardW, cardH, gap, 2),
        GridCard(pos, cardW, cardH, gap, 3)
    };

    // A non-empty query turns the whole page into a live result list matching
    // functions from every tab, not only the one currently selected.
    const std::string queryText = Trim(State().search);
    if (!queryText.empty()) {
        DrawSearchResults(pos, size, Normalize(queryText));
        return;
    }

    switch (State().tab) {
    case HomeTab::Aim:
    case HomeTab::ESP:
    case HomeTab::Player:
    case HomeTab::Exploit:
        DrawFeatureGrid(State().tab, cards, cardSize);
        break;
    case HomeTab::Players:
        DrawPlayersTab(cards, cardSize);
        break;
    case HomeTab::Config:
        DrawConfigTab(cards, cardSize);
        break;
    default:
        break;
    }
}

// =============================================================================
// Profile page
// =============================================================================
void Interface::DrawProfile(const ImVec2& pos, const ImVec2& size) {
    AppState& st = State();
    Settings& s = st.settings;
    const SplitLayout layout = MakeSplit(pos, size, Px(config::kCardGap));

    // ---- Identity / session -------------------------------------------------
    CardBegin("profile_identity", Icons::User, "PROFILE - IDENTITY",
              layout.left.pos, layout.left.size);
    SubCaption("IDENTIDADE");
    TextRow("Nome do perfil", s.profileName, static_cast<int>(sizeof(s.profileName)),
            "Nome do perfil");
    TextRow("Alias de busca", s.searchAlias, static_cast<int>(sizeof(s.searchAlias)), "/");
    DividerRow();
    SubCaption("LICENÇA");
    StatusRow("Plano", "Premium", "ATIVO", Colors().success);
    StatusRow("Membro desde", "Jan 2024", nullptr, ImVec4(0, 0, 0, 0));
    StatusRow("Região", "São Paulo, BR", nullptr, ImVec4(0, 0, 0, 0));
    StatusRow("Sessões", "128", "TOTAL", Colors().warning);
    DividerRow();
    SparklineRow(frameSamples_.data(), frameCount_, s.liveMetrics);
    CardEnd();

    // ---- Preset creation ----------------------------------------------------
    CardBegin("profile_presets_create", Icons::Sliders, "PROFILE - PREDEFINIÇÕES",
              layout.rightTop.pos, layout.rightTop.size);
    SubCaption("SALVAR CONFIGURAÇÃO ATUAL");
    TextRow("Nome da predefinição", st.presetName,
            static_cast<int>(sizeof(st.presetName)), "Ex.: Legit, Rage, PvP...");

    // Count how many feature toggles are currently active (for feedback).
    int activeCount = 0;
    for (const auto& kv : s.features.toggles) {
        if (kv.second) ++activeCount;
    }
    char activeText[48];
    std::snprintf(activeText, sizeof(activeText), "%d ativa(s)", activeCount);
    StatusRow("Funções ativas", activeText, "ATUAL", Colors().accent);

    if (ActionRow("Salvar Predefinição")) {
        std::string name = Trim(st.presetName);
        if (name.empty()) {
            // Default name when the user leaves the field blank.
            const int n = static_cast<int>(s.presets.size()) + 1;
            char fallback[32];
            std::snprintf(fallback, sizeof(fallback), "Predefinição %d", n);
            name = fallback;
        }

        // Capture the full feature state (including defaults for untouched rows).
        EnsureAllFeatures();
        FeatureStore snapshot = s.features;

        // Same name = overwrite the existing preset instead of duplicating it.
        int existing = -1;
        for (int i = 0; i < static_cast<int>(s.presets.size()); ++i) {
            if (s.presets[static_cast<size_t>(i)].name == name) { existing = i; break; }
        }
        if (existing >= 0) {
            s.presets[static_cast<size_t>(existing)].features = snapshot;
            st.activePreset = existing;
        } else {
            FeaturePreset preset;
            preset.name = name;
            preset.features = snapshot;
            s.presets.push_back(preset);
            st.activePreset = static_cast<int>(s.presets.size()) - 1;
        }
        st.presetName[0] = '\0';
    }

    SubCaption("SALVA AS OPÇÕES ATIVAS (TOGGLES, SLIDERS E ESCOLHAS).");
    CardEnd();

    // ---- Saved presets list -------------------------------------------------
    CardBegin("profile_presets_list", Icons::Layers, "PROFILE - SALVAS",
              layout.rightBottom.pos, layout.rightBottom.size);
    SubCaption("PREDEFINIÇÕES SALVAS");

    if (s.presets.empty()) {
        StatusRow("Nenhuma predefinição", "Salve a configuração atual acima",
                  "VAZIO", Colors().muted);
    } else {
        int removeIndex = -1;
        for (int i = 0; i < static_cast<int>(s.presets.size()); ++i) {
            const bool active = (st.activePreset == i);
            const int action = PresetRow(s.presets[static_cast<size_t>(i)].name.c_str(),
                                         active);
            if (action == 1) {
                // Apply the saved snapshot to the live feature store.
                s.features = s.presets[static_cast<size_t>(i)].features;
                st.activePreset = i;
            } else if (action == 2) {
                removeIndex = i;
            }
        }
        if (removeIndex >= 0) {
            s.presets.erase(s.presets.begin() + removeIndex);
            if (st.activePreset == removeIndex) st.activePreset = -1;
            else if (st.activePreset > removeIndex) --st.activePreset;
        }
    }

    DividerRow();
    char countText[32];
    std::snprintf(countText, sizeof(countText), "%d",
                  static_cast<int>(s.presets.size()));
    StatusRow("Total salvas", countText, nullptr, ImVec4(0, 0, 0, 0));
    CardEnd();
}

// =============================================================================
// Controls page
// =============================================================================
void Interface::DrawControls(const ImVec2& pos, const ImVec2& size) {
    Settings& s = State().settings;
    const SplitLayout layout = MakeSplit(pos, size, Px(config::kCardGap));

    CardBegin("controls_bindings", Icons::Keyboard, "CONTROLS - BINDINGS",
              layout.left.pos, layout.left.size);
    SubCaption("TECLAS");
    ChoiceRow("Abrir menu", &s.menuKey, kKeys, 9);
    ChoiceRow("Toggle overlay", &s.toggleKey, kKeys, 9);
    ChoiceRow("Captura", &s.captureKey, kKeys, 9);
    TextRow("Alias de busca", s.searchAlias, static_cast<int>(sizeof(s.searchAlias)), "/");
    DividerRow();
    SubCaption("ESTADO DOS ATALHOS");
    StatusRow("Abrir menu", kKeys[std::clamp(s.menuKey, 0, 8)], "LIVRE", Colors().success);
    StatusRow("Toggle overlay", kKeys[std::clamp(s.toggleKey, 0, 8)], "LIVRE", Colors().success);
    StatusRow("Captura", kKeys[std::clamp(s.captureKey, 0, 8)], "LIVRE", Colors().success);
    StatusRow("Fechar pelo Windows", "Bloqueado", "SAFE", Colors().warning);
    CardEnd();

    CardBegin("controls_mouse", Icons::Mouse, "CONTROLS - MOUSE",
              layout.rightTop.pos, layout.rightTop.size);
    SliderRow("Sensibilidade", &s.sensitivity, 1.0f, 100.0f, "%", 0);
    ToggleRow("Raw input", &s.rawInput);
    ChoiceRow("Modo de entrada", &s.inputMode, kInputModes, 2);
    CardEnd();

    CardBegin("controls_shortcuts", Icons::Clock, "CONTROLS - SHORTCUTS",
              layout.rightBottom.pos, layout.rightBottom.size);
    StatusRow("Abrir menu", kKeys[std::clamp(s.menuKey, 0, 8)], "BIND", Colors().muted);
    StatusRow("Toggle overlay", kKeys[std::clamp(s.toggleKey, 0, 8)], "BIND", Colors().muted);
    StatusRow("Buscar funções", s.searchAlias[0] ? s.searchAlias : "/", "FOCUS", Colors().success);
    StatusRow("Encerrar", "Settings", "ONLY", Colors().warning);
    CardEnd();
}

// =============================================================================
// Appearance page
// =============================================================================
void Interface::DrawAppearance(const ImVec2& pos, const ImVec2& size) {
    Settings& s = State().settings;
    const SplitLayout layout = MakeSplit(pos, size, Px(config::kCardGap));

    CardBegin("appearance_theme", Icons::Palette, "APPEARANCE - THEME",
              layout.left.pos, layout.left.size);
    SubCaption("PALETA");
    ChoiceRow("Tema", &s.theme, kThemes, 3);
    ColorRow("Cor de acento", s.accent);
    SliderRow("Raio dos cantos", &s.cornerRadius, 6.0f, 24.0f, " px", 0);
    SliderRow("Opacidade da superfície", &s.surfaceOpacity, 60.0f, 100.0f, "%", 0);
    DividerRow();
    ToggleRow("Glow do acento", &s.glow);
    ToggleRow("Sombras suaves", &s.softShadows);
    ToggleRow("Reduzir transparência", &s.reduceTransparency);
    CardEnd();

    CardBegin("appearance_surface", Icons::Layers, "APPEARANCE - SURFACE",
              layout.rightTop.pos, layout.rightTop.size);
    SliderRow("Intensidade do acento", &s.accentIntensity, 0.0f, 100.0f, "%", 0);
    SliderRow("Velocidade da animação", &s.motionSpeed, 50.0f, 200.0f, "%", 0);
    ChoiceRow("Curva de transição", &s.transitionCurve, kCurves, 3);
    CardEnd();

    CardBegin("appearance_status", Icons::ChartLine, "APPEARANCE - STATUS",
              layout.rightBottom.pos, layout.rightBottom.size);
    ChoiceRow("Estilo de status", &s.statusStyle, kStatusStyles, 3);
    ToggleRow("Pills de status", &s.statusPills);
    StatusRow("Renderizador", "DX11", "OK", Colors().success);
    StatusRow("Superfície", "Composition", "DCOMP", Colors().success);
    CardEnd();
}

// =============================================================================
// Settings page (contains the only explicit close action)
// =============================================================================
void Interface::DrawSettings(const ImVec2& pos, const ImVec2& size,
                             OverlayWindow& window) {
    Settings& s = State().settings;
    const SplitLayout layout = MakeSplit(pos, size, Px(config::kCardGap));

    CardBegin("settings_general", Icons::Gear, "SETTINGS - GENERAL",
              layout.left.pos, layout.left.size);
    SubCaption("SISTEMA");
    ToggleRow("Iniciar com o Windows", &s.startWithWindows);
    ToggleRow("Notificações", &s.notifications);
    ToggleRow("Diagnóstico", &s.diagnostics);
    DividerRow();
    SubCaption("DESEMPENHO");
    ChoiceRow("Frame pacing", &s.framePacing, kPacing, 4);
    SliderRow("Velocidade da animação", &s.motionSpeed, 50.0f, 200.0f, "%", 0);
    DividerRow();
    SubCaption("MOVIMENTO");
    ToggleRow("Movimento adaptativo", &s.motion);
    ToggleRow("Feedback de hover", &s.hoverFeedback);
    ToggleRow("Métricas ao vivo", &s.liveMetrics);
    CardEnd();

    CardBegin("settings_session", Icons::Info, "SETTINGS - SESSION",
              layout.rightTop.pos, layout.rightTop.size);
    StatusRow("Versão", "2.4.0", "STABLE", Colors().success);
    StatusRow("API", "DirectX 11", "DX11", Colors().success);
    StatusRow("Build", "Release x64", "MSVC", Colors().muted);
    StatusRow("Sessão", "Ativa", "LIVE", Colors().success);
    CardEnd();

    CardBegin("settings_close", Icons::Power, "SETTINGS - SESSION CONTROL",
              layout.rightBottom.pos, layout.rightBottom.size);
    SubCaption("AÇÃO EXPLÍCITA");
    StatusRow("Sempre no topo", "Sim", "TOPMOST", Colors().success);
    StatusRow("Fechar pelo Windows", "Bloqueado", "SAFE", Colors().warning);
    StatusRow("Barra de tarefas", "Oculto", "TOOL", Colors().muted);

    // The only path that closes the overlay: an explicit button. It must live
    // inside the card child window, otherwise the child would capture the hover
    // and the button would never register a click.
    const float pad = Px(22.0f);
    const ImVec2 buttonSize(layout.rightBottom.size.x - pad * 2.0f, Px(34.0f));
    const ImVec2 buttonPos(layout.rightBottom.pos.x + pad,
                           layout.rightBottom.pos.y + layout.rightBottom.size.y -
                               Px(22.0f) - buttonSize.y);
    if (DangerButton("ENCERRAR NEXYS", buttonPos, buttonSize)) {
        window.RequestClose();
    }
    CardEnd();
}

} // namespace nexys::ui
