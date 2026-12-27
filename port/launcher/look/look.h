// Killzone HD: the look of the game's own menus. Black, a thin line of light that steps down round what is open, a bar of white light with brighter spots on what is chosen, black letters on it, grey ones beside.
// Everything is drawn from the shapes below; nothing of the game is in it. How such a file works: launcher/overlay/style.h of the kit, which this one replaces.
#pragma once
#include <rex/ui/overlay/pause_menu_style.h>
#include <rex/ui/overlay/perf_overlay.h>
#include <cstdint>
#include <vector>
#include <overlay/setup_look.h>
namespace tmx::ui {
inline constexpr uint32_t kGround = 0xFF040303, kNote = 0xFFD8D4D2;       // 0xAABBGGRR
inline rex::ui::pause_menu::Shapes light_bar(float strong, bool spots, bool left) {      // left: it begins at full strength (rows with their text on the left), else it fades at both ends
    using namespace rex::ui::pause_menu; const auto c = [&](uint32_t rgb, float a) { return Color(rgb << 8 | (uint32_t)(255 * a * strong)); }; Shapes s;
    if (left) s = { Fill({ Near(-34), Near(0), Near(0), Far(0) }, Across(c(0xC8CBCE, 0), c(0xD6D9DC, 1))), Fill({ Near(0), Near(0), At(0.55f), Far(0) }, Across(c(0xD6D9DC, 1), c(0xB4B7BA, 0.92f))), Fill({ At(0.55f), Near(0), Far(0), Far(0) }, Across(c(0xB4B7BA, 0.92f), c(0x4C4E50, 0.12f))) };
    else s = { Fill({ Near(0), Near(0), At(0.5f), Far(0) }, Across(c(0x606264, 0.05f), c(0xDCDFE2, 1))), Fill({ At(0.5f), Near(0), Far(0), Far(0) }, Across(c(0xDCDFE2, 1), c(0x606264, 0.05f))) };
    s.push_back(Fill({ Near(0), Near(0), Far(0), At(0.5f) }, Down(c(0xFFFFFF, 0.16f), c(0xFFFFFF, 0))));
    if (spots) { s.push_back(Radial({ At(0.60f, -16), At(-0.25f), At(0.60f, 20), At(1.25f) }, c(0xFFFFFF, 0.95f))); s.push_back(Radial({ At(0.80f, -18), At(-0.30f), At(0.80f, 18), At(1.30f) }, c(0xFFFFFF, 0.42f))); s.push_back(Radial({ At(0.30f, -30), At(-0.45f), At(0.30f, 30), At(1.10f) }, c(0xFFFFFF, 0.30f))); }
    return s;
}
// The line that steps down round a part: from the left, at x0 down, at x1 up again, on to the right
inline rex::ui::pause_menu::Shapes step_line(rex::ui::pause_menu::Edge y, float deep, rex::ui::pause_menu::Edge x0, rex::ui::pause_menu::Edge x1, rex::ui::pause_menu::Edge from, rex::ui::pause_menu::Edge to, float strong) {
    using namespace rex::ui::pause_menu; const auto by = [](Edge e, float u) { e.units += u; return e; }; const float run = deep * 1.15f; const auto line = [&](Color c, float w) { return Stroke({ { from, y }, { by(x0, -run), y }, { x0, by(y, deep) }, { x1, by(y, deep) }, { by(x1, run), y }, { to, y } }, Flat(c), w); };
    return { line(Color(0xFFFFFF00u | (uint32_t)(26 * strong)), 9), line(Color(0xFFFFFF00u | (uint32_t)(38 * strong)), 5), line(Color(0xB9B4B200u | (uint32_t)(255 * strong)), 2.2f) };
}
inline rex::ui::PauseMenuStyle make_pause_style() {
    using namespace rex::ui::pause_menu; PauseMenuStyle s; s.uppercase = false; auto& l = s.layout;
    l.title_top = 70; l.title_height = 70; l.rows_top = 214; l.row_height = 50; l.row_gap = 9; l.row_padding = 26; l.panel_top = 190; l.panel_gap = 64; l.panel_padding = 34; l.tab_height = 48; l.tab_gap = 6; l.setting_height = 50; l.setting_gap = 4; l.footer_bottom = 34; l.box_width = 740; l.button_width = 240; l.button_height = 52;
    constexpr Color bright = 0xF2F4F6FF, text = 0xC2C5C8FF, dim = 0x7C7F82FF, black = 0x000000C0, ink = 0x0A0B0CFF, none = 0x00000000;
    s.title = { 46, bright, black, 1, 2 }; s.row = { 25, text, black, 1, 1 }; s.row_focused = { 25, ink, none, 0, 0 }; s.row_open = { 25, bright, black, 1, 1 }; s.panel_title = { 29, bright, black, 1, 1 }; s.help = { 19, 0xAEB1B4FF, black, 1, 1 };
    s.tab = { 19, dim, black, 1, 1 }; s.tab_open = { 19, bright, black, 1, 1 }; s.setting = { 20, text, black, 1, 1 }; s.setting_focused = { 20, ink, none, 0, 0 }; s.value = { 19, text, black, 1, 1 }; s.value_focused = { 19, 0xFFFFFFFF, black, 1, 1 }; s.restart = { 12, 0xC9CCCFFF }; s.restart_focused = { 12, 0xFFFFFFFF };
    s.box_title = { 31, bright, black, 1, 1 }; s.box_text = { 20, 0xBDC0C3FF, black, 1, 1 }; s.button = { 22, text, black, 1, 1 }; s.button_focused = { 22, ink, none, 0, 0 }; s.footer = { 18, 0xAEB1B4FF, black, 1, 1 };
    s.scrim = { Fill({}, Flat(0x020203F4)), Radial({ At(-0.2f), At(-0.5f), At(0.8f), At(0.5f) }, 0x5A5E6426), Radial({ At(0.45f), At(0.6f), At(1.4f), At(1.5f) }, 0x4A4E5422) };
    { Shapes t = step_line(Far(-24), 34, Near(-12), Near(1196), Near(-160), Far(160), 0.9f); t.push_back(Radial({ Near(820), Far(-10), Near(900), Far(30) }, 0xFFFFFF58)); t.push_back(Radial({ Near(1420), Far(-42), Near(1480), Far(-8) }, 0xFFFFFF40)); s.title_part = t; }
    const Shapes glass{ Fill({}, Down(0x0C0D0FE8, 0x060708F0)), Outline({}, Down(0x6E716F80, 0x2A2C2E60), 1.4f) }; s.settings_panel = s.help_panel = glass;
    s.box = { Glow({}, Flat(0x000000C0), 26, 0), Fill({}, Down(0x111214FC, 0x08090AFC)), Outline({}, Down(0xB9B4B2D0, 0x55585AB0), 1.8f), Radial({ At(0.7f), Near(-14), At(0.7f, 60), Near(14) }, 0xFFFFFF70) }; s.box_scrim = { Fill({}, Flat(0x000000C8)) };
    s.row_part = { Fill({ Near(26), Far(0), Far(-60), Far(1) }, Across(0xFFFFFF1C, 0xFFFFFF00)) }; s.row_focused_part = light_bar(1, true, true); s.row_open_part = light_bar(0.22f, false, true);
    s.tabs_part = { Fill({ Near(0), Far(5), Far(0), Far(6.5f) }, Flat(0xB9B4B270)) }; s.tab_open_part = { Fill({ Near(2), Far(2), Far(-2), Far(7) }, Flat(0xE6E8EAFF)), Radial({ At(0.5f, -46), Far(-12), At(0.5f, 46), Far(20) }, 0xFFFFFF48) };
    s.setting_part = { Fill({ Near(0), Far(0), Far(0), Far(1) }, Flat(0xFFFFFF14)) }; s.setting_focused_part = { Fill({ Near(0), Near(0), At(0.42f), Far(0) }, Across(0xD6D9DCFF, 0xB4B7BAF0)), Fill({ At(0.42f), Near(0), At(0.56f), Far(0) }, Across(0xB4B7BAF0, 0x2A2C2EC0)), Fill({ At(0.56f), Near(0), Far(0), Far(0) }, Flat(0x2A2C2EC0)), Radial({ At(0.36f, -16), At(-0.25f), At(0.36f, 18), At(1.25f) }, 0xFFFFFFB0) };
    s.settings_help = { Fill({ Near(0), Near(0), Far(0), Near(1) }, Flat(0xB9B4B250)) }; s.button_part = { Fill({}, Flat(0x1A1B1DFF)), Outline({}, Flat(0x5A5D60C0), 1.2f) }; s.button_focused_part = light_bar(1, true, false); s.footer_part = { Fill({ WindowNear(), Near(-14), WindowFar(), WindowFar() }, Down(0x00000000, 0x000000D0)) };
    s.arrow = 0x8E919480; s.arrow_focused = 0xFFFFFFFF; s.track = 0xFFFFFF24; s.track_focused = 0xFFFFFF40; s.mark = 0xAEB1B4FF; s.mark_focused = 0xFFFFFFFF; s.scroll_track = 0xFFFFFF10; s.scroll_thumb = 0xB9BCBFC0;
    s.key_fill = 0x1C1D1FFF; s.key_edge = 0x9A9DA0FF; s.key_text = bright; s.pad_fill = 0x0C0D0EFF; s.pad_edge = 0x9A9DA060; s.pad_text = bright; return s;
}
// The setup window: the same black, the same bar of light on the button that goes on
#define TMX_LOOK_SETUP
inline SetupLook make_setup_look(bool, float, float) {
    using namespace rex::ui::pause_menu; SetupLook k; k.ground = { Fill({}, Down(0x0A0B0CFF, 0x030304FF)), Radial({ At(-0.3f), At(-0.4f), At(0.7f), At(0.5f) }, 0x5A5E6428), Radial({ At(0.5f), At(0.6f), At(1.5f), At(1.5f) }, 0x4A4E5424) };
    k.screen = { Fill({}, Down(0x0D0E10F0, 0x070809F4)), Outline({}, Down(0xB9B4B290, 0x44474A80), 1.4f) }; k.button = { Fill({}, Flat(0x1A1B1DFF)), Outline({}, Flat(0x6A6D70C0), 1.2f) }; k.button_lit = light_bar(1, true, false); k.button_lit.insert(k.button_lit.begin(), Fill({}, Flat(0x3A3C3EFF))); k.shine = { Fill({}, Flat(0xFFFFFF20)) }; k.pressed = { Fill({}, Flat(0x00000060)) };
    k.track = { Fill({}, Flat(0x1C1D1FFF)), Outline({}, Flat(0x55585AC0), 1) }; k.bar = { Fill(Inset(2), Across(0x9A9DA0FF, 0xF2F4F6FF)), Radial({ Far(-26), At(-0.6f), Far(10), At(1.6f) }, 0xFFFFFFA0) }; k.width = 720; k.margin = 64; k.above = 40; k.below = 38; k.reach = 0; k.capitals = false;
    k.text = 0xD0D3D6; k.text2 = 0x9A9DA0; k.off = 0x5C5F62; k.head = 0xF2F4F6; k.head2 = 0xDADDE0; k.link = 0xF2F4F6; k.line = 0x2E3033; k.on_button = 0xDADDE0; k.on_main = 0x0A0B0C; k.success = 0xBFE3C0; k.caution = 0xE8C784; k.error = 0xF08070; return k;
}
inline rex::ui::perf_overlay::Theme make_perf_theme() {
    rex::ui::perf_overlay::Theme t; t.box = 0x050607D4; t.border = 0x8E9194FF; t.text = 0xF2F4F6FF; t.label = 0xA6A9ACFF; t.graph_line = 0xE6E8EAFF; t.graph_fill = 0xC2C5C830; t.graph_target = 0xFFFFFF50; t.graph_spike = 0xE8543AFF; t.text_size = 22; t.small_text_size = 16; t.border_width = 1.3f; t.uppercase = false; t.corner = 0; return t;
}
}
