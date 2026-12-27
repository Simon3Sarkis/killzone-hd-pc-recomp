// The surfaces of the setup's window on Linux, painted by formulas in the manner of the game's menus: black with a weak light from above, thin light lines, a light bar on the row that is chosen. Nothing here comes from the game's files.
#include "art.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>
namespace tmx::ui {
static float dot_(int x, int y, u32 s) { u32 h = (u32)x * 374761393u + (u32)y * 668265263u + s * 1442695040u; h = (h ^ h >> 13) * 1274126177u; return (float)((h ^ h >> 16) & 0xFFFF) / 65535.f; }
float noise(float x, float y, u32 s) { const int a = (int)std::floor(x), b = (int)std::floor(y); float u = x - (float)a, v = y - (float)b; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); const float p = dot_(a, b, s) * (1 - u) + dot_(a + 1, b, s) * u, q = dot_(a, b + 1, s) * (1 - u) + dot_(a + 1, b + 1, s) * u; return p * (1 - v) + q * v; }
float cloud(float x, float y, u32 s, int n) { float r = 0, k = .5f, all = 0; for (int i = 0; i < n; i++, k *= .5f, x *= 2.03f, y *= 2.03f) r += noise(x, y, s + (u32)i) * k, all += k; return r / all; }
static u32 rgb(float r, float g, float b, float a = 1) { auto c = [&](float v) { return (u32)std::clamp(v * a, 0.f, 255.f); }; return (u32)std::clamp(a * 255, 0.f, 255.f) << 24 | c(r) << 16 | c(g) << 8 | c(b); }      // blue lowest, multiplied by alpha
Picture paint(Art kind, int w, int h, float k, u32 seed) {
    Picture p(std::max(w, 1), std::max(h, 1)); rows(p.height, [&](int y) { u32* o = p.row(y); for (int x = 0; x < p.width; x++) {
        const float X = (float)x / k, Y = (float)y / k, W = (float)w / k, H = (float)h / k, edge = std::min({ X, Y, W - X, H - Y }), grain = (cloud(X * .7f, Y * .7f, seed, 2) - .5f) * 5;
        switch (kind) {
        case Art::backdrop: { const float dx = X / W - .5f, dy = Y / H - .1f, light = std::exp(-(dx * dx * 3 + dy * dy * 2.2f)); o[x] = rgb(9 + 44 * light + grain, 10 + 48 * light + grain, 11 + 52 * light + grain); break; }
        case Art::panel: { const float line = edge < 1.5f ? 1.f : 0.f, up = std::clamp(1 - Y / H, 0.f, 1.f); o[x] = line > 0 ? rgb(150, 154, 158) : rgb(6 + 10 * up + grain * .4f, 7 + 11 * up + grain * .4f, 8 + 12 * up + grain * .4f); break; }
        case Art::bar_red: case Art::bar_dark: case Art::field: {
            const float fade = std::clamp(std::min(X, W - X) / (W * .12f), 0.f, 1.f), up = 1 - Y / H; if (kind == Art::field) { o[x] = edge < 1.2f ? rgb(120, 124, 128) : rgb(4, 5, 6, .92f); break; }
            o[x] = kind == Art::bar_red ? rgb(196 + 36 * up, 199 + 36 * up, 202 + 36 * up, .35f + .65f * fade) : rgb(38 + 14 * up, 40 + 14 * up, 43 + 14 * up, .35f + .55f * fade); break; }
        default: o[x] = rgb(10, 11, 12, .8f * std::clamp(edge / 8, 0.f, 1.f)); } } });
    return p;
}
static std::map<std::tuple<int, int, int>, std::unique_ptr<Texture>> kept;
const Texture& art(Art kind, int w, int h, float scale, u32 seed) { auto& t = kept[{ (int)kind, w, h }]; if (!t) t = std::make_unique<Texture>(paint(kind, w, h, scale, seed)); return *t; }
void art_forget() { kept.clear(); }
Picture icon_picture(int size) { return paint(Art::panel, size, size, (float)size / 64, 3); }
}
