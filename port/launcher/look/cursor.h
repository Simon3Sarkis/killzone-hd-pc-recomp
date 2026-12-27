// The mouse pointer of Killzone: a slim blade of white light on black steel, cut at the same angle as the line round the tabs of the game's menu, with one bright spot running in its edge. Drawn from code, nothing of the game is in it
#pragma once
#include <rex/ui/menu_cursor.h>
namespace tmx::ui {
inline rex::ui::MenuCursorStyle make_menu_cursor() {
    using Layer = rex::ui::MenuCursorLayer; using Points = std::vector<std::array<float, 2>>; using C = rex::ui::MenuCursorColor;
    const Points blade = { { 0, 0 }, { 0, 0.86f }, { 0.155f, 0.70f }, { 0.255f, 0.70f }, { 0.60f, 0.60f } };                       // the tip, straight down, the cut, across
    const Points steel = { { 0.055f, 0.145f }, { 0.055f, 0.725f }, { 0.135f, 0.645f }, { 0.245f, 0.645f }, { 0.475f, 0.578f } };
    const Points shine = { { 0.055f, 0.145f }, { 0.055f, 0.50f }, { 0.155f, 0.40f }, { 0.155f, 0.25f } }; Points spot; for (int i = 0; i < 12; i++) { static const float c[12] = { 1, .866f, .5f, 0, -.5f, -.866f, -1, -.866f, -.5f, 0, .5f, .866f }; spot.push_back({ 0.027f + 0.030f * c[i], 0.40f + 0.075f * c[(i + 9) % 12] }); }
    const auto make = [&](C edge, C low, C top, C bottom, C glow, float wide) { return std::vector<Layer>{ { blade, 0.03f, wide, 0.012f, 0.018f, glow, glow }, { blade, 0.034f, 0, 0, 0, { 4, 5, 6, 255 }, { 4, 5, 6, 255 } }, { blade, 0, 0, 0, 0, edge, low }, { steel, 0, 0, 0, 0, top, bottom }, { shine, 0, 0, 0, 0, { 255, 255, 255, 60 }, { 255, 255, 255, 0 } }, { spot, 0, 0.05f, 0, 0, { 255, 255, 255, 235 }, { 255, 255, 255, 235 } } }; };
    rex::ui::MenuCursorStyle s; s.normal = make({ 238, 240, 242, 255 }, { 138, 142, 147, 255 }, { 46, 49, 53, 255 }, { 14, 15, 17, 255 }, { 0, 0, 0, 180 }, 0.09f); s.pressed = make({ 255, 255, 255, 255 }, { 226, 229, 232, 255 }, { 206, 210, 214, 255 }, { 128, 133, 138, 255 }, { 226, 234, 240, 130 }, 0.13f); return s;
}
}
