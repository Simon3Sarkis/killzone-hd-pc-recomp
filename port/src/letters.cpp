// The buttons that the game's hints and menus show. The game writes them in its texts as <buttonimage name=cross> or <buttonimage function=reload>; 239930 makes a letter of a font of signs from it, and all of these lie on one picture. The hints in play also show a drawn controller, on a second one.
// Both are exchanged on their way to the graphics card (gpu::stand_in), four times as sharp as the game's: the keys and the mouse as they are set now, or the signs of the controller that was used last. With a PlayStation controller the game keeps its own.
// In the game's memory only the names of two hints change ("$Tutorial.Look around": use the right stick), in the table that 4C7988 fills: with keys and mouse they are sentences of ours. The painter is that of our the second game ports.
#include "game.h"
#include "gpu.h"
#include "input.h"
#include "rt.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <memory>
#include <string>
#include <thread>
#include <vector>
namespace tmx::rt {
float wide_squeeze();                                                 // wide.cpp
extern std::atomic<u64> shoulders_painted;                            // pointer.cpp
namespace pace { u32 where(u32); }
extern std::atomic<u32> language_known;                               // menus.cpp
namespace {
constexpr int K = 4;                                                  // our pictures have so many times as many pixels each way
using input::Input;
enum Sign { S_CROSS, S_TRIANGLE, S_SQUARE, S_CIRCLE, S_L1, S_L2, S_L3, S_R1, S_R2, S_R3, S_UP, S_DOWN, SIGNS };
struct Place { int x, y, w, h; }; struct Sheet { u64 content; int w, h; }; constexpr int kSheets = 3;
constexpr Sheet kSheet[kSheets] = { { 0x434BEFDF3A39F3B0ull, 1024, 128 }, { 0xDA67E8F089E7CD41ull, 512, 256 }, { 0x434BEFDF3A39F3B0ull, 1024, 128 } }; constexpr u64 kPageCopy = 0xC917C675667B649Full;      // the signs; the drawn controller; the signs once more, the copy of the page Controls (its smaller levels differ: kPageCopy is the hash of the whole), where they stand for what the buttons do in play, while a question over that page wants the keys of a menu. content: of the first level, content_of()
constexpr Place kPlace[SIGNS] = { { 4, 3, 43, 43 }, { 57, 3, 43, 43 }, { 110, 3, 43, 43 }, { 163, 3, 43, 43 }, { 384, 10, 48, 34 }, { 449, 10, 48, 34 }, { 518, 7, 41, 43 }, { 574, 10, 48, 34 }, { 8, 65, 49, 34 }, { 75, 63, 43, 43 }, { 279, 4, 34, 40 }, { 332, 4, 34, 40 } };
constexpr Input kButton[SIGNS] = { input::CROSS, input::TRIANGLE, input::SQUARE, input::CIRCLE, input::L1, input::L2, input::L3, input::R1, input::R2, input::R3, input::UP, input::DOWN };
u64 content_of(const u8* b, size_t n) { u64 h = 0xCBF29CE484222325ull; for (size_t i = 0; i < n; i += 8) { u64 v; memcpy(&v, b + i, 8); h = (h ^ v) * 0x100000001B3ull; } return h; }
// ---- what is to be shown
constexpr std::array<int, SIGNS> kInPlace = [] { std::array<int, SIGNS> a{}; for (int i = 0; i < SIGNS; i++) a[(size_t)i] = i; return a; }();
int sign_of(input::Input b) { for (int i = 0; i < SIGNS; i++) if (kButton[i] == b) return i; return -1; }
struct Look { float narrow = 1;                             // of the drawn keyboard and mouse: their bar goes over the whole of a wide picture (wide.cpp), so they are drawn narrower beforehand
    input::Pictures set = input::PLAYSTATION; std::array<int, SIGNS> key{}; std::array<std::string, SIGNS> name; std::array<int, SIGNS> at = kInPlace;      // at: whose sign stands there, when the player has given a job to another button
    bool moved() const { return at != kInPlace; } bool operator==(const Look&) const = default; };
Look look_now(bool page) {
    const bool play = page && micros() - shoulders_painted < 300000;      // the page of the controls: its signs stand for what the buttons do in play
    Look l; l.set = input::pictures(); if (l.set == input::KEYBOARD) l.narrow = wide_squeeze(); const bool menu = !play && pace::where(0) == input::IN_MENU;      // there the buttons keep their standard jobs (kit, menu_buttons)
    if (l.set != input::KEYBOARD) for (int i = 0; i < SIGNS; i++) { const int k = sign_of(input::stands_on(kButton[i], menu)), c = input::pad_code(kButton[i], menu) - input::PAD_CODE; l.at[(size_t)i] = k >= 0 ? k : c >= 0 && c < 32 ? SIGNS + c : i; } if (l.set == input::PLAYSTATION) return l;
    if (l.set != input::KEYBOARD) { for (int i = 0; i < SIGNS; i++) if (kButton[i] != input::INPUTS) if (l.at[(size_t)i] < SIGNS) l.name[(size_t)i] = input::label(l.set, kButton[l.at[(size_t)i]]); return l; }
    for (int i = 0; i < SIGNS; i++) if (kButton[i] != input::INPUTS) l.key[(size_t)i] = play ? input::prompt_key(kButton[i], input::IN_AIM, input::CLASSIC) : input::prompt_key(kButton[i]);
    return l;
}
// ---- drawing, in pixels of the large picture. Colours not multiplied by alpha, red lowest
struct Paper {
    const int W, H; std::vector<u32> px; Paper(int w, int h) : W(w), H(h), px((size_t)W * K * H * K) {}
    void put(int x, int y, u32 colour, float a) {                     // colour 0xRRGGBB over what is there
        if (x < 0 || y < 0 || x >= W * K || y >= H * K || a <= 0) return; u32& d = px[(size_t)y * W * K + x]; const float da = (float)(d >> 24) / 255, o = a + da * (1 - a); u32 v = (u32)lroundf(o * 255) << 24; for (int i = 0; i < 3; i++) { const float s = (float)(colour >> (16 - 8 * i) & 255), e = (float)(d >> 8 * i & 255); v |= (u32)lroundf(std::clamp((s * a + e * da * (1 - a)) / std::max(o, 1e-4f), 0.0f, 255.0f)) << 8 * i; } d = v;
    }
    template <class F> void field(float x0, float y0, float x1, float y1, u32 colour, F distance) { for (int y = (int)y0 - 1; y <= (int)y1 + 1; y++) for (int x = (int)x0 - 1; x <= (int)x1 + 1; x++) put(x, y, colour, std::clamp(0.5f - distance((float)x + 0.5f, (float)y + 0.5f), 0.0f, 1.0f)); }
    static float box(float x, float y, float x0, float y0, float x1, float y1, float r) { const float dx = std::abs(x - (x0 + x1) / 2) - (x1 - x0) / 2 + r, dy = std::abs(y - (y0 + y1) / 2) - (y1 - y0) / 2 + r; return std::hypot(std::max(dx, 0.0f), std::max(dy, 0.0f)) + std::min(std::max(dx, dy), 0.0f) - r; }
    static float line(float x, float y, float ax, float ay, float bx, float by) { const float ux = bx - ax, uy = by - ay, t = std::clamp(((x - ax) * ux + (y - ay) * uy) / std::max(ux * ux + uy * uy, 1e-4f), 0.0f, 1.0f); return std::hypot(x - ax - t * ux, y - ay - t * uy); }
    void round(float x0, float y0, float x1, float y1, float r, u32 colour) { field(x0, y0, x1, y1, colour, [=](float x, float y) { return box(x, y, x0, y0, x1, y1, r); }); }
    void ring(float x0, float y0, float x1, float y1, float r, float wide, u32 colour) { field(x0, y0, x1, y1, colour, [=](float x, float y) { return std::abs(box(x, y, x0, y0, x1, y1, r) + wide / 2) - wide / 2; }); }
    void stroke(float ax, float ay, float bx, float by, float wide, u32 colour) { field(std::min(ax, bx) - wide, std::min(ay, by) - wide, std::max(ax, bx) + wide, std::max(ay, by) + wide, colour, [=](float x, float y) { return line(x, y, ax, ay, bx, by) - wide / 2; }); }
    void head(float x, float y, float dx, float dy, float size, u32 colour) {      // the point of an arrow, at x, y, looking to dx, dy
        const float bx = x - dx * size, by = y - dy * size, px_ = -dy * size * 0.72f, py_ = dx * size * 0.72f; const float ax[3] = { x, bx + px_, bx - px_ }, ay[3] = { y, by + py_, by - py_ };
        field(x - size * 1.5f, y - size * 1.5f, x + size * 1.5f, y + size * 1.5f, colour, [&](float a, float b) { float d = -1e9f; for (int i = 0; i < 3; i++) { const int j = (i + 1) % 3; const float ex = ax[j] - ax[i], ey = ay[j] - ay[i], l = std::hypot(ex, ey); d = std::max(d, ((a - ax[i]) * ey - (b - ay[i]) * ex) / l * (((ax[1] - ax[0]) * (ay[2] - ay[0]) - (ay[1] - ay[0]) * (ax[2] - ax[0])) > 0 ? 1.0f : -1.0f)); } return d; });
    }
    void text(const std::wstring& t, float x, float y, float wide, float high, u32 colour) {       // in the middle of x, y, its capitals `high` at most and no wider than `wide`
        static thread_local HDC dc = CreateCompatibleDC(nullptr); static const std::wstring face = [] { HFONT f = CreateFontW(-40, 0, 0, 0, 700, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, 0, ANTIALIASED_QUALITY, 0, L"Game Menu"); HGDIOBJ o = SelectObject(dc, f); wchar_t n[64] = {}; GetTextFaceW(dc, 64, n); SelectObject(dc, o); DeleteObject(f); return std::wstring(wcscmp(n, L"Game Menu") ? L"Segoe UI" : n); }();
        const float capital = face == L"Game Menu" ? 0.727f : 0.7f; float size = high / capital; SIZE s{}; HFONT f = nullptr; HGDIOBJ o = nullptr; int narrow = 0; for (int k = 0; k < 2; k++) { if (f) { SelectObject(dc, o); DeleteObject(f); } f = CreateFontW(-(int)lroundf(size), narrow, 0, 0, 700, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, 0, ANTIALIASED_QUALITY, 0, face.c_str()); o = SelectObject(dc, f); GetTextExtentPoint32W(dc, t.c_str(), (int)t.size(), &s); if ((float)s.cx <= wide || k) break; TEXTMETRICW n; GetTextMetricsW(dc, &n); const float fit = wide / (float)s.cx * 0.98f, slim = std::max(fit, 0.68f); size *= fit / slim; narrow = std::max(1, (int)((float)n.tmAveCharWidth * slim * fit / slim)); }      // too long: narrower letters first, then smaller ones
        TEXTMETRICW m; GetTextMetricsW(dc, &m); const int w = s.cx + 8, h = m.tmHeight + 8; BITMAPINFO i{}; i.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0 }; void* bits = nullptr; HBITMAP b = CreateDIBSection(dc, &i, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (b) { HGDIOBJ ob = SelectObject(dc, b); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, 0xFFFFFF); TextOutW(dc, 4, 4, t.c_str(), (int)t.size()); GdiFlush(); const u32* q = (const u32*)bits; int top = h, low = 0, from = w, to = 0; for (int v = 0; v < h; v++) for (int u = 0; u < w; u++) if ((q[v * w + u] >> 8 & 255) > 100) { top = std::min(top, v); low = std::max(low, v); from = std::min(from, u); to = std::max(to, u); }
            if (low >= top) { const int ox = (int)lroundf(x - (float)(from + to + 1) / 2), oy = (int)lroundf(y - (float)(top + low + 1) / 2); for (int v = 0; v < h; v++) for (int u = 0; u < w; u++) put(ox + u, oy + v, colour, (float)(q[v * w + u] >> 8 & 255) / 255); } SelectObject(dc, ob); DeleteObject(b); }
        SelectObject(dc, o); DeleteObject(f);
    }
};
constexpr u32 kInk = 0xF6F4EC, kDark = 0x0E0E0C, kEdge = 0x77766C, kLit = 0xF0D86A;
std::wstring short_name(int key) {                                    // what stands on the key
    switch (key) {
    case VK_ESCAPE: return L"ESC"; case VK_SPACE: return L"SPACE"; case VK_TAB: return L"TAB"; case VK_LCONTROL: case VK_RCONTROL: case VK_CONTROL: return L"CTRL"; case VK_LSHIFT: case VK_RSHIFT: case VK_SHIFT: return L"SHIFT"; case VK_LMENU: case VK_RMENU: case VK_MENU: return L"ALT"; case VK_CAPITAL: return L"CAPS";
    case VK_DELETE: return L"DEL"; case VK_INSERT: return L"INS"; case VK_PRIOR: return L"PG UP"; case VK_NEXT: return L"PG DN"; case VK_HOME: return L"HOME"; case VK_END: return L"END"; case VK_XBUTTON1: return L"M4"; case VK_XBUTTON2: return L"M5"; }
    const std::string n = input::key_name(key); std::wstring w((size_t)MultiByteToWideChar(CP_UTF8, 0, n.data(), (int)n.size(), nullptr, 0), 0); MultiByteToWideChar(CP_UTF8, 0, n.data(), (int)n.size(), w.data(), (int)w.size()); if (w.rfind(L"Numpad ", 0) == 0) w = L"N" + w.substr(7); CharUpperBuffW(w.data(), (DWORD)w.size()); return w;
}
void mouse(Paper& p, float x, float y, float high, int key, bool moves) {      // a mouse from above; the button that is meant is lit
    const float w = high * 0.66f, x0 = x - w / 2, x1 = x + w / 2, y0 = y - high / 2, y1 = y + high / 2, r = w * 0.48f, t = high * 0.055f, split = y0 + high * 0.42f; p.round(x0, y0, x1, y1, r, kDark);
    if (key == VK_LBUTTON || key == VK_RBUTTON) p.field(x0, y0, x1, split, kLit, [=](float a, float b) { return std::max({ Paper::box(a, b, x0 + t, y0 + t, x1 - t, y1 - t, r - t), b - split, key == VK_LBUTTON ? a - x : x - a }); });
    p.ring(x0, y0, x1, y1, r, t, kInk); p.stroke(x0 + t / 2, split, x1 - t / 2, split, t, kInk); p.stroke(x, y0, x, split, t, kInk);
    if (key == VK_MBUTTON || key == input::WHEEL_UP || key == input::WHEEL_DOWN) { p.round(x - w * 0.15f, y0 + high * 0.1f, x + w * 0.15f, y0 + high * 0.36f, w * 0.14f, kLit); if (key != VK_MBUTTON) p.head(x, key == input::WHEEL_UP ? split + high * 0.1f : y1 - high * 0.1f, 0, key == input::WHEEL_UP ? -1.0f : 1.0f, high * 0.24f, kLit); }
    if (moves) for (int i = 0; i < 4; i++) { const float dx = i == 0 ? -1.0f : i == 1 ? 1.0f : 0.0f, dy = i == 2 ? -1.0f : i == 3 ? 1.0f : 0.0f; p.head(x + dx * high * 0.72f, y + dy * high * 0.72f, dx, dy, high * 0.17f, kInk); }
}
void cap(Paper& p, float x, float y, float w, float h, int key) {     // a key, or what stands for it
    if (key == VK_LBUTTON || key == VK_RBUTTON || key == VK_MBUTTON || key == input::WHEEL_UP || key == input::WHEEL_DOWN) return mouse(p, x, y, h, key, false);
    const float x0 = x - w / 2, x1 = x + w / 2, y0 = y - h / 2, y1 = y + h / 2, r = h * 0.17f, t = h * 0.045f; p.round(x0, y0, x1, y1, r, kDark); p.ring(x0, y0, x1, y1, r, t, kEdge); p.stroke(x0 + r, y0 + t / 2, x1 - r, y0 + t / 2, t, 0xB9B7A8);
    const float s = h * 0.27f; const auto arrow = [&](float dx, float dy) { p.stroke(x - dx * s, y - dy * s, x + dx * s * 0.5f, y + dy * s * 0.5f, h * 0.09f, kInk); p.head(x + dx * s * 1.15f, y + dy * s * 1.15f, dx, dy, h * 0.27f, kInk); };
    if (key == VK_UP) return arrow(0, -1); if (key == VK_DOWN) return arrow(0, 1); if (key == VK_LEFT) return arrow(-1, 0); if (key == VK_RIGHT) return arrow(1, 0);
    if (key == VK_RETURN) { const float a = y + h * 0.1f; p.stroke(x + w * 0.24f, y - h * 0.2f, x + w * 0.24f, a, h * 0.09f, kInk); p.stroke(x + w * 0.24f, a, x - w * 0.1f, a, h * 0.09f, kInk); p.head(x - w * 0.3f, a, -1, 0, h * 0.26f, kInk); return; }
    if (key == VK_BACK) return arrow(-1, 0); const std::wstring n = short_name(key); p.text(n, x, y, w - h * 0.17f, n.size() < 2 ? h * 0.54f : h * 0.47f, kInk);
}
void disc(Paper& p, float x, float y, float d) { p.round(x - d / 2, y - d / 2, x + d / 2, y + d / 2, d / 2, kDark); }
void other_sign(Paper& p, int code, const Place& at, const Look& l) {      // a button that the game has no sign for: left and right of the cross, Select, Start, and what only newer controllers have
    const float x = ((float)at.x + (float)at.w / 2) * K, y = ((float)at.y + (float)at.h / 2) * K, w = (float)at.w * K, h = (float)std::min(at.h, 34) * K - 2;
    if (code == 13 || code == 14) { const float d = code == 13 ? -1.f : 1.f; disc(p, x, y, h); return p.head(x + d * h * 0.28f, y, d, 0, h * 0.5f, kInk); }
    static const std::pair<int, const wchar_t*> k[] = { { 5, L"HOME" }, { 15, L"SHARE" }, { 16, L"P1" }, { 17, L"P2" }, { 18, L"P3" }, { 19, L"P4" }, { 20, L"TOUCH" } }; std::wstring t = L"?"; for (auto& [c, n] : k) if (c == code) t = n; if (code == 4 || code == 6) { const std::string n = input::label(l.set, code == 4 ? input::SELECT : input::START); t.assign(n.begin(), n.end()); for (wchar_t& c : t) c = towupper(c); }
    p.round(x - w / 2, y - h / 2, x + w / 2, y + h / 2, h * 0.2f, kDark); p.ring(x - w / 2, y - h / 2, x + w / 2, y + h / 2, h * 0.2f, h * 0.04f, kEdge); p.text(t, x, y, w * 0.86f, h * 0.54f, kInk);
}
void sign(Paper& p, int i, const Place& at, const Look& l) {
    if (l.set != input::KEYBOARD && l.at[(size_t)i] >= SIGNS) return other_sign(p, l.at[(size_t)i] - SIGNS, at, l);
    const float x = ((float)at.x + (float)at.w / 2) * K, y = ((float)at.y + (float)at.h / 2) * K, w = (float)at.w * K, h = (float)at.h * K - 2; const size_t n = (size_t)i;
    if (l.set == input::KEYBOARD) {
        const std::wstring t = short_name(l.key[n]); const bool one = t.size() < 2 || l.key[n] == VK_RETURN || (l.key[n] >= VK_LEFT && l.key[n] <= VK_DOWN); return cap(p, x, y, one ? std::min(w, h) : std::min(w, h * (0.62f + 0.3f * (float)t.size())), h, l.key[n]);
    }
    const std::string& name = l.name[n]; i = l.at[n]; std::wstring t(name.begin(), name.end());
    if (i <= S_CIRCLE) { disc(p, x, y, h); u32 c = kInk; if (l.set == input::XBOX) c = name == "A" ? 0x6CC24A : name == "B" ? 0xF0503C : name == "X" ? 0x4C9BE8 : 0xF5C518; return p.text(t, x, y, h * 0.7f, h * 0.56f, c); }
    if (i == S_L3 || i == S_R3) { if (t.size() > 3) t = i == S_L3 ? L"LS" : L"RS"; disc(p, x, y, h); p.ring(x - h / 2, y - h / 2, x + h / 2, y + h / 2, h / 2, h * 0.05f, kEdge); return p.text(t, x, y, h * 0.62f, h * 0.4f, kInk); }
    p.round(x - w / 2, y - h / 2, x + w / 2, y + h / 2, h * 0.2f, kDark); p.ring(x - w / 2, y - h / 2, x + w / 2, y + h / 2, h * 0.2f, h * 0.04f, kEdge); p.text(t, x, y, w * 0.8f, h * 0.54f, kInk);
}
bool keeps(int i, const Look& l) { return (i >= S_UP && l.at[(size_t)i] == i && !(l.set == input::KEYBOARD && (l.key[(size_t)i] == input::WHEEL_UP || l.key[(size_t)i] == input::WHEEL_DOWN))) || (l.set == input::KEYBOARD && !l.key[(size_t)i]); }      // the game's own stays: the arrows (not where the wheel does it, for the zoom), and a button that no key does
// ---- the game's picture, larger
std::vector<u32> unpacked(const u8* b, int W, int H, bool even) {      // DXT5, or with alpha in even steps (DXT3)
    std::vector<u32> o((size_t)W * H); for (int by = 0; by < (H + 3) / 4; by++) for (int bx = 0; bx < (W + 3) / 4; bx++, b += 16) {
        int a[8] = { b[0], b[1] }; for (int i = 1; i < 7; i++) a[i + 1] = b[0] > b[1] ? ((7 - i) * b[0] + i * b[1]) / 7 : i < 5 ? ((5 - i) * b[0] + i * b[1]) / 5 : i == 5 ? 0 : 255; u64 ab = 0; for (int i = 0; i < 6; i++) ab |= (u64)b[2 + i] << 8 * i; const u32 c[2] = { (u32)(b[8] | b[9] << 8), (u32)(b[10] | b[11] << 8) }, bits = (u32)b[12] | (u32)b[13] << 8 | (u32)b[14] << 16 | (u32)b[15] << 24;
        int p[4][3]; for (int i = 0; i < 2; i++) { p[i][0] = (int)(c[i] >> 11) * 255 / 31; p[i][1] = (int)(c[i] >> 5 & 63) * 255 / 63; p[i][2] = (int)(c[i] & 31) * 255 / 31; } for (int i = 0; i < 3; i++) { p[2][i] = (2 * p[0][i] + p[1][i]) / 3; p[3][i] = (p[0][i] + 2 * p[1][i]) / 3; }
        for (int k = 0; k < 16; k++) { if (by * 4 + k / 4 >= H || bx * 4 + k % 4 >= W) continue; const int* q = p[bits >> 2 * k & 3]; o[(size_t)(by * 4 + k / 4) * W + bx * 4 + k % 4] = (u32)q[0] | (u32)q[1] << 8 | (u32)q[2] << 16 | (u32)(even ? (b[k / 2] >> 4 * (k & 1) & 15) * 17 : a[ab >> 3 * k & 7]) << 24; } }
    return o;
}
void enlarge(const std::vector<u32>& s, Paper& p) {                   // as the card does it
    const int W = p.W, H = p.H;
    for (int y = 0; y < H * K; y++) for (int x = 0; x < W * K; x++) { const float u = std::max(((float)x + 0.5f) / K - 0.5f, 0.0f), v = std::max(((float)y + 0.5f) / K - 0.5f, 0.0f); const int ix = (int)u, iy = (int)v, jx = std::min(ix + 1, W - 1), jy = std::min(iy + 1, H - 1); const float fx = u - (float)ix, fy = v - (float)iy; u32 o = 0;
        for (int c = 0; c < 32; c += 8) { const auto at = [&](int a, int b) { return (float)(s[(size_t)b * W + a] >> c & 255); }; o |= (u32)lroundf((at(ix, iy) * (1 - fx) + at(jx, iy) * fx) * (1 - fy) + (at(ix, jy) * (1 - fx) + at(jx, jy) * fx) * fy) << c; } p.px[(size_t)y * W * K + x] = o; }
}
// ---- the drawn controller of the hints: with keys and mouse a mouse and a key in its place, and none of the lit parts; with other controllers their letters on the four buttons
void drawing(Paper& p, const Look& l) {
    const auto clear = [&](int x0, int y0, int x1, int y1) { for (int y = y0 * K; y < y1 * K; y++) for (int x = x0 * K; x < x1 * K; x++) p.px[(size_t)y * p.W * K + x] = 0; };
    if (l.set == input::KEYBOARD) {
        clear(0, 0, 216, 184); clear(226, 0, 330, 126); clear(330, 106, 512, 256); constexpr u32 grey = 0xC9C2C6; const float k = K;
        p.ring(8 * k, 62 * k, 138 * k, 128 * k, 7 * k, 1.7f * k, grey); for (int row = 0; row < 3; row++) for (int i = 0; i < 8 - row % 2; i++) { const float x = (15 + 15 * (float)i + 7 * (float)(row % 2)) * k, y = (69 + 14 * (float)row) * k; p.ring(x, y, x + 11 * k, y + 11 * k, 2.5f * k, 1.2f * k, grey); }
        p.ring(40 * k, 112 * k, 104 * k, 122 * k, 2.5f * k, 1.2f * k, grey); p.ring(158 * k, 52 * k, 204 * k, 128 * k, 22 * k, 1.7f * k, grey); p.stroke(159 * k, 84 * k, 203 * k, 84 * k, 1.4f * k, grey); p.stroke(181 * k, 53 * k, 181 * k, 84 * k, 1.4f * k, grey);
        if (l.narrow < 1) { const std::vector<u32> own = p.px; const int row = p.W * K, end = 216 * K; for (int y = 0; y < 184 * K; y++) for (int x = 0; x < end; x++) { const float at = (float)end / 2 + ((float)x + 0.5f - (float)end / 2) / l.narrow - 0.5f; const int i = (int)std::floor(at); const float part = at - (float)i; u32 o = 0;
            for (int c = 0; c < 32; c += 8) { const auto v = [&](int a) { return a < 0 || a >= end ? 0.f : (float)(own[(size_t)y * row + a] >> c & 255); }; o |= (u32)lroundf(v(i) * (1 - part) + v(i + 1) * part) << c; } p.px[(size_t)y * row + x] = o; } }
        return; }
    constexpr Place at[4] = { { 172, 109, 14, 14 }, { 173, 68, 14, 14 }, { 155, 89, 14, 14 }, { 190, 89, 14, 14 } }; for (int i = 0; i < 4; i++) {      // the middle of cross, triangle, square, circle
        const float x = (float)at[i].x * K + K / 2.f, y = (float)at[i].y * K + K / 2.f, r = 6.3f * K; p.round(x - r, y - r, x + r, y + r, r, 0x2A2228); const std::string n = input::label(l.set, kButton[i]); p.text(std::wstring(n.begin(), n.end()), x, y, 9.f * K, 7.5f * K, 0xE4DEE2); }
}
// ---- two hints of the sniper rifle say "up button" and "down button" in words, with every device. Ours have the sign. They are longer than the names in the program, so they lie in a page of our own, and the game's table (133ACA0, 8 bytes each, the name in the second word) points there
constexpr u32 kPage = 0x1F000000, kTable = 0x133ACA0 + 4;
void zoom_hints() {
    static u32 spoken; static bool page; const u32 k = language_known; if (!k || k > 6) return; if (!page && !VirtualAlloc(g + kPage, 4096, MEM_COMMIT, PAGE_READWRITE)) return; page = true;
    static const char* const kIn[6] = { "Zoom in with the sniper rifle: ", "Zoom avant du fusil de pr\xE9" "cision : ", "Scharfsch\xFCtzengewehr heranzoomen: ", "Zoom avanti del fucile da cecchino: ", "Acercar el zoom del rifle: ", "Inzoomen met het sluipschuttersgeweer: " };
    static const char* const kOut[6] = { "Zoom out with the sniper rifle: ", "Zoom arri\xE8re du fusil de pr\xE9" "cision : ", "Scharfsch\xFCtzengewehr herauszoomen: ", "Zoom indietro del fucile da cecchino: ", "Alejar el zoom del rifle: ", "Uitzoomen met het sluipschuttersgeweer: " };
    static const bool test = getenv("TMX_LETTERS_ZOOM") != nullptr; for (u32 i = 0; i < 2; i++) { const u32 text = kPage + i * 256, name = i ? 0x56568A : 0x565673; if (k != spoken) snprintf((char*)g + text, 256, "%s<buttonimage name=%s>", (i ? kOut : kIn)[k - 1], i ? "DOWN" : "UP"); for (u32 e = 0; e < 40; e++) { const u32 at = kTable + e * 8, is = (u32)ld32(g + at); if (is == name || (test && e == i && is && is != text)) { st32(g + at, text); static u32 told; if (told++ < 2) log("a hint of the sniper zoom has its sign"); } } } spoken = k;
}
// ---- two hints name the sticks in words. Their names lie in the program's own data, 22 bytes each; a name without $ is shown as it is
void say(const Look& l) {
    struct Hint { u32 at; const char* name; }; constexpr Hint kHint[2] = { { 0x5654FE, "$Tutorial.Look around" }, { 0x565514, "$Tutorial.Walk around" } }; std::string now[2] = { kHint[0].name, kHint[1].name };
    if (const u32 k = language_known; k && l.set == input::KEYBOARD) {
        static const char* const kLook[6] = { "Look with the mouse.", "Regarder : souris", "Umsehen: Maus", "Guardare: mouse", "Mirar: rat\xF3n", "Rondkijken: muis" }; static const char* const kWalk[6] = { "Walk with ", "Marcher : ", "Gehen: ", "Camminare: ", "Andar: ", "Lopen: " }; const Input way[4] = { input::LY_MINUS, input::LX_MINUS, input::LY_PLUS, input::LX_PLUS };
        now[0] = kLook[k - 1]; std::string w = kWalk[k - 1]; for (Input i : way) { for (wchar_t c : short_name(input::prompt_key(i))) if (c < 128) w += (char)c; if (i != input::LX_PLUS) w += ' '; } if (k == 1) w += '.'; if (w.size() < 22) now[1] = w; }
    if (getenv("TMX_LETTERS_HINTS") && (u32)ld32(g + 0x133ACA0 + 12) == 0x5654BF) { st32(g + 0x133ACA0 + 4, 0x5654FE); st32(g + 0x133ACA0 + 12, 0x565514); }      // tests: these two in the place of the first two hints
    for (int i = 0; i < 2; i++) { char* p = (char*)g + kHint[i].at; static bool right = !strcmp((char*)g + kHint[0].at, kHint[0].name) && !strcmp((char*)g + kHint[1].at, kHint[1].name); if (!right) return; DWORD was; if (now[i].size() < 22 && strcmp(p, now[i].c_str()) && VirtualProtect(p, 22, PAGE_READWRITE, &was)) { memcpy(p, now[i].c_str(), now[i].size() + 1); VirtualProtect(p, 22, was, &was); } }
}
// ---- keeping it up to date, on a thread of its own
struct State { std::atomic<const gpu::StandIn*> now{ nullptr }; std::vector<u32> own; std::atomic<bool> there{ false }; } sheets[kSheets];
void copy_sign(Paper& p, const std::vector<u32>& all, const Place& from, const Place& to, bool empty) {      // as large as it fits, in the middle
    const float s = std::min({ (float)to.w / (float)from.w, (float)to.h / (float)from.h, 1.f }); const int W = p.W * K; const float cx = ((float)to.x + (float)to.w / 2) * K, cy = ((float)to.y + (float)to.h / 2) * K, fx = ((float)from.x + (float)from.w / 2) * K, fy = ((float)from.y + (float)from.h / 2) * K;
    for (int y = (to.y - 1) * K; y < (to.y + to.h + 1) * K; y++) for (int x = (to.x - 1) * K; x < (to.x + to.w + 1) * K; x++) { if (x < 0 || y < 0 || x >= W || y >= p.H * K) continue; const float u = fx + ((float)x + 0.5f - cx) / s, v = fy + ((float)y + 0.5f - cy) / s; const bool in = u >= (float)(from.x - 1) * K && u < (float)(from.x + from.w + 1) * K && v >= (float)std::max(from.y - 1, 0) * K && v < (float)(from.y + from.h + 1) * K; p.px[(size_t)y * W + x] = in && !empty ? all[(size_t)v * W + (size_t)u] : 0; }
}
void paint(int k, Paper& p, const Look& l) {
    enlarge(sheets[k].own, p); if (l.set == input::PLAYSTATION) { if (k != 1) { const std::vector<u32> all = p.px; for (int i = 0; i < SIGNS; i++) if (const int k = l.at[(size_t)i]; k != i) copy_sign(p, all, kPlace[std::min(k, SIGNS - 1)], kPlace[i], k >= SIGNS), k >= SIGNS ? other_sign(p, k - SIGNS, kPlace[i], l) : (void)0; } return; } if (k == 1) return drawing(p, l); for (int i = 0; i < SIGNS; i++) if (const Place& a = kPlace[i]; a.w && !keeps(i, l)) {
        for (int y = std::max((a.y - 1) * K, 0); y < (a.y + a.h + 1) * K; y++) for (int x = (a.x - 1) * K; x < (a.x + a.w + 1) * K; x++) p.px[(size_t)y * p.W * K + x] = 0; sign(p, i, a, l); }
}
void keeper() {
    SetThreadDescription(GetCurrentThread(), L"button letters"); Look shown[2], wanted[2]; std::vector<std::pair<std::unique_ptr<gpu::StandIn>, double>> old; bool first[2] = { true, true }; u32 number = 0, spoken = 0; bool had[kSheets] = {}; for (;; Sleep(25)) {
        if (static const char* script = getenv("TMX_LETTERS"); script) { static double done = -1; double at; char n[16]; for (const char* q = script; q; q = strchr(q, ','), q = q ? q + 1 : q) if (sscanf(q, "%lf:%15[a-z]", &at, n) == 2 && at <= seconds() && at > done) { done = at; input::set("pictures", n); } }      // tests: "40:xbox,44:keyboard"
        zoom_hints(); for (int q = 0; q < 2; q++) { const Look l = look_now(q); bool fresh = false; for (int k = q * 2; k < 2 + q; k++) fresh |= sheets[k].there && !had[k]; if (!(l == wanted[q])) { wanted[q] = l; if (!first[q]) continue; } if (l == shown[q] && !fresh && (q || spoken == language_known)) continue;      // the same for two looks: while one thing goes over to another nothing is drawn
        const double t = seconds(); bool any = false; const bool all = !(l == shown[q]); for (int k = q * 2; k < 2 + q; k++) if (sheets[k].there && (all || !had[k])) { had[k] = any = true; if (l.set == input::PLAYSTATION && (k == 1 || !l.moved())) { sheets[k].now = nullptr; continue; }
            Paper p(kSheet[k].w, kSheet[k].h); paint(k, p, l); if (const char* f = getenv("TMX_BUTTON_SHEET")) if (FILE* o = fopen((std::string(f) + std::to_string(k) + "_" + std::to_string((int)l.set) + "_" + std::to_string(p.W * K) + "x" + std::to_string(p.H * K) + (l.key[S_CROSS] == VK_RETURN ? "_menu" : "") + ".rgba").c_str(), "wb")) { fwrite(p.px.data(), 4, p.px.size(), o); fclose(o); }      // for tests
            auto s = std::make_unique<gpu::StandIn>(); s->width = (u32)(p.W * K); s->height = (u32)(p.H * K); s->number = ++number; s->px = std::move(p.px); sheets[k].now = s.get(); old.emplace_back(std::move(s), 0.); }
        if (!q && (!(l == shown[q]) || first[q] || spoken != language_known)) { spoken = language_known; say(l); } shown[q] = l; if (!any) continue; first[q] = false; gpu::stand_in_news++; static const char* const kNames[] = { "PlayStation", "Xbox", "Nintendo", "keys and mouse" }; static u32 told; if (told++ < 40) log("the buttons in the game's hints and menus: %s (%.0f ms, on a thread of its own)", kNames[std::min<int>(l.set, 3)], (seconds() - t) * 1000);
        const double after = seconds(); std::erase_if(old, [&](auto& o) { for (auto& s : sheets) if (s.now == o.first.get()) { o.second = 0; return false; } if (!o.second) o.second = after; return after - o.second > 2; });      // 2 s from when another one took its place: the graphics thread may still be copying it
    } }
}
// The game has the same signs several times in its memory (a question over a page has its own), and the bytes behind them differ, so their hashes do too: every copy that was seen is known (issue 23: with only the last one, the others went back to the PlayStation's signs)
const gpu::StandIn* stand(const gpu::TextureInfo& i, u64 hash, const u8* blocks) {
    static std::array<u64, 16> known[kSheets]; static u32 met[kSheets]; if (i.chip_format != 0x88 || i.linear) return nullptr; int k = -1; for (int q = 0; q < 2; q++) if (i.width == (u32)kSheet[q].w && i.height == (u32)kSheet[q].h) k = q; if (k < 0) return nullptr; if (!k && hash == kPageCopy) k = 2;
    if (blocks && content_of(blocks, (size_t)i.width * i.height) == kSheet[k].content) { if (std::find(known[k].begin(), known[k].end(), hash) == known[k].end()) { known[k][met[k]++ % known[k].size()] = hash; if (met[k] < 9) log("the buttons in the game's hints and menus: picture %d, copy %u at %X, %d levels, hash %llX", k, met[k], i.offset, (int)i.levels, (unsigned long long)hash); } if (!sheets[k].there) { sheets[k].own = unpacked(blocks, (int)i.width, (int)i.height, false); sheets[k].there = true; log("the buttons in the game's hints and menus: picture %d found", k); } }
    return met[k] && std::find(known[k].begin(), known[k].begin() + std::min<size_t>(met[k], known[k].size()), hash) != known[k].begin() + std::min<size_t>(met[k], known[k].size()) ? sheets[k].now.load() : nullptr;
}
// The name of this file has to come after game.cpp in the alphabet: that one sets code_ready without looking who is there, and the parts are started in this order
void (*ready_was)(); void ready() { if (ready_was) ready_was(); if (const char* e = getenv("TMX_BUTTON_LETTERS"); e && *e == '0') return; gpu::stand_in = stand; std::thread(keeper).detach(); }
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
}
}
