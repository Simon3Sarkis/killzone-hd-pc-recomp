// The mouse in the game's menus. The menus are scripts, but everything that can be chosen in them is one of two things of the game's own program: a list (rows of cells), or a "selection" (groups side by side, each with entries below each other).
// Both are asked once a picture for the keys; right before that we look what lies under the pointer and make it the chosen one, exactly as the keys leave it. A click is the button for "yes", sent like a press: so whatever a page does with it stays its own work.
// A list (261C78): +41 active, +170 1 = rows are chosen (0: columns), +104 number of rows, +10C the rows, 16 bytes each: +4 number of cells, +C the cells, 12 bytes each: +8 the thing drawn; +12C the chosen row.   A selection (276D30 up and down, 276F38 left and right): +8 number of groups, +10 the groups, 16 bytes each: +0 number, +8 the entries, 8 bytes each, +C the chosen one; +18 the chosen group.
// A thing drawn: +40 can be chosen, +42 is chosen, +60 left, top, right, bottom on a picture of 512 x 448.
#include "game.h"
#include "gpu.h"
#include "input.h"
#include "pads.h"
#include "rt.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>
namespace tmx::rt {
namespace pace { u32 where(u32); }
extern std::atomic<float> picture_shape;                               // surfaces.cpp, 0: 16:9
std::atomic<u64> shoulders_painted;                                   // a sign of L1 to R3 was painted, when: of the menus only the page of the controls has them (letters.cpp)
namespace {
struct Spot { float x, y; u32 moves, clicks; bool there, held; };
Fn *list_was, *rows_was, *groups_was; const bool tell = getenv("TMX_POINT_LOG") != nullptr;
Spot spot() {                                                         // where the pointer is; moves and clicks only grow
    static u32 moves; static float was_x = -1, was_y = -1; float x = 0, y = 0; u32 clicks = input::clicks_seen(); bool held = pad_host.key && pad_host.key(VK_LBUTTON) < 0; static const char* script = getenv("TMX_POINT");      // tests: "20:256,166;21:256,166,click;22:300,166,held" = seconds: a place in 512 x 448
    if (script) {
        const double t = seconds(); double at; float a, b; bool any = false; held = false; clicks = 0; for (const char* p = script; p && *p; p = strchr(p, ';'), p = p ? p + 1 : p) if (sscanf(p, "%lf:%f,%f", &at, &a, &b) == 3 && at <= t) { x = a; y = b; any = true; const char* d = strstr(p, "held"); held = d && (!strchr(p, ';') || d < strchr(p, ';')); const char *c = strstr(p, "click"), *e = strchr(p, ';'); clicks += c && (!e || c < e); } if (!any) return {};
    } else {
        struct Real { DPI_AWARENESS_CONTEXT was = SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); ~Real() { SetThreadDpiAwarenessContext(was); } } real;      // this is the game's thread, the window has another: both have to count the same pixels
        HWND h = gpu::window(); POINT p; RECT r; if (!input::mouse_leads() || !h || GetForegroundWindow() != h || !GetCursorPos(&p) || !ScreenToClient(h, &p) || !GetClientRect(h, &r) || r.right < 1 || r.bottom < 1) return {}; const float shape = picture_shape > 0 ? picture_shape.load() : 16 / 9.f, high = std::min((float)r.bottom, (float)r.right / shape), wide = high * std::min(shape, 16 / 9.f);      // in a wider picture the menus keep the middle (wide.cpp)
        x = ((float)p.x - ((float)r.right - wide) / 2) / wide * 512; y = ((float)p.y - ((float)r.bottom - high) / 2) / high * 448;
    }
    input::pointing(true); if (std::abs(x - was_x) + std::abs(y - was_y) > 0.2f) { moves++; was_x = x; was_y = y; } return { x, y, moves, clicks, true, held };
}
bool sane(u32 a) { return a >= 0x10000 && a < 0xE0000000 && !(a & 3); }
bool over(const u8* m, u32 o, const Spot& s) { return sane(o) && ld8(m + o + 0x40) && s.x >= ldf(m + o + 0x60) && s.x < ldf(m + o + 0x68) && s.y >= ldf(m + o + 0x64) && s.y < ldf(m + o + 0x6C); }
void moved_sound(Ppu& c, u8* m) { Ppu was = c; c.r[3] = ld32(m + 0x12D330C); c.lr = 0x276E84; g_code[(0x274518 - g_code_begin) / 4](c, m); c = was; }
struct Seen { u32 what, moves, clicks; u64 at; } seen[8];              // what was asked lately: a pointer that rests takes nothing away from the keys, and a click counts once
// Whether the pointer may choose here now, and whether it was clicked
bool news(u32 what, const Spot& s, bool& click) {
    Seen* k = &seen[0]; for (auto& x : seen) { if (x.what == what) { k = &x; break; } if (x.at < k->at) k = &x; }
    const u64 t = micros(); if (k->what != what || t - k->at > 300000) *k = { what, s.moves, s.clicks, t }; click = s.clicks != k->clicks; const bool move = s.moves != k->moves; *k = { what, s.moves, s.clicks, t }; return move || click;      // a page that has just opened keeps its own choice until the mouse moves
}
struct Later { u32 thing; u64 from, to; } later;                       // a click on a heading while the lines of another one are open: first back, then this one
int row_chosen = -1;
struct Sign { float x, y, to, low; PadInput button; u64 at; bool alone; }; std::vector<Sign> signs;
u32 used;                                                             // the click that somebody has taken: it counts once, also when a question opens under the pointer right after it
// A question lies over the page: its answers are texts of their own with one sign each (the line at the bottom of a page has all its signs in one text). The page behind goes on asking for the keys, but the pointer belongs to the question
bool question() { const u64 now = micros(); bool yes = false, no = false; for (auto& x : signs) if (x.alone && now - x.at < 150000) yes |= x.button == PAD_CROSS, no |= x.button != PAD_CROSS; return yes && no; }
void yes(const char* what, int a, int b, const Spot& s) { if (used == s.clicks) return; used = s.clicks; pads_send(PAD_CROSS); static u32 told; if (told < 200) { told++; log("the pointer: a click on %s %d %d at %.0f, %.0f", what, a, b, s.x, s.y); } }
void slide(u8* m, u32 a, const Spot& s) { stf(m + a + 0x1C4, std::clamp((s.x - ldf(m + a + 0x60) - 240) / 151, 0.0, 1.0)); stf(m + a + 0x1D4, 0.001f); }
void list(Ppu& c, u8* m) {
    const u32 o = (u32)c.r[3], n = ld32(m + o + 0x104), rows = ld32(m + o + 0x10C);
    if (tell) { static u32 last[4]; static int k; if (std::find(last, last + 4, o ^ n << 24) == last + 4) { last[k++ & 3] = o ^ n << 24; log("a list %X: %u rows, active %u, %u, chosen %d, %.0f %.0f %.0f %.0f", o, n, ld8(m + o + 0x41), ld32(m + o + 0x170), (int)ld32(m + o + 0x12C), ldf(m + o + 0x60), ldf(m + o + 0x64), ldf(m + o + 0x68), ldf(m + o + 0x6C));
        for (u32 i = 0; i < n && i < 12; i++) for (u32 j = 0; j < ld32(m + rows + i * 16 + 4) && j < 6; j++) { const u32 d = ld32(m + ld32(m + rows + i * 16 + 12) + j * 12 + 8); if (sane(d)) log("   row %u cell %u %X %X: %u %u %u, %.0f %.0f %.0f %.0f", i, j, d, ld32(m + d), ld8(m + d + 0x40), ld8(m + d + 0x41), ld8(m + d + 0x42), ldf(m + d + 0x60), ldf(m + d + 0x64), ldf(m + d + 0x68), ldf(m + d + 0x6C)); } } }
    if (ld8(m + o + 0x41) && ld32(m + o + 0x170) == 1 && n && n < 1000 && sane(rows)) if (const Spot s = spot(); s.there) { bool click; const bool fresh = news(o, s, click) && !question();
        // a slider (table 567020): its bar lies 240 to 391 right of the row's left edge, 1C4 is its value, 0 to 1, and 1D4 its movement: with a very small one the game hands the value on by itself, as with the keys
        static u32 drag; if (!s.held && !click) drag = 0; if (drag && fresh) { bool there = false; for (u32 i = 0; i < n; i++) if (const u32 cells = ld32(m + rows + i * 16 + 12); sane(cells) && ld32(m + cells + 8) == drag) there = true; if (!there) drag = 0; else { slide(m, drag, s); c.pad0 = 1; return list_was(c, m); } }
        if (fresh) for (u32 i = 0; i < n; i++) {
        const u32 cells = ld32(m + rows + i * 16 + 12), many = ld32(m + rows + i * 16 + 4); if (!many || !sane(cells)) continue; const u32 a = ld32(m + cells + 8); if (!sane(a) || !ld8(m + a + 0x40)) continue;
        const float top = ldf(m + a + 0x64), end = ldf(m + a + 0x6C); if (s.y < top || s.y >= end || s.x < ldf(m + o + 0x60) || s.x >= ldf(m + o + 0x68) || s.y < ldf(m + o + 0x64) || s.y >= ldf(m + o + 0x6C)) continue;      // a list that rolls has rows outside
        if (ld32(m + o + 0x12C) != i) { st32(m + o + 0x12C, i); moved_sound(c, m); } row_chosen = (int)i; if (ld32(m + a) == 0x567020) { const double left = ldf(m + a + 0x60) + 240; if (click && s.x > left - 8 && s.x < left + 159) { drag = a; slide(m, a, s); } break; } if (click) yes("row", (int)i, (int)n, s); break; } }
    c.pad0 = 1; list_was(c, m);
}
void selection(Ppu& c, u8* m) {
    const u32 o = (u32)c.r[3], n = ld32(m + o + 8), groups = ld32(m + o + 0x10); if (!n || n > 32 || !sane(groups)) return;
    auto entry = [&](u32 g, u32 i) { const u32 e = ld32(m + groups + g * 16 + 8); return sane(e) ? ld32(m + e + i * 8) : 0u; };
    if (tell) { static u32 last[4]; static int k; const u32 id = o ^ n << 24 ^ ld32(m + o + 0x18) << 28; if (std::find(last, last + 4, id) == last + 4) { last[k++ & 3] = id; log("a selection %X: %u groups, chosen %u", o, n, ld32(m + o + 0x18));
        for (u32 g = 0; g < n; g++) for (u32 i = 0; i < ld32(m + groups + g * 16) && i < 12; i++) if (const u32 d = entry(g, i); sane(d)) log("   group %u entry %u%s %X: %u %u %u, %.0f %.0f %.0f %.0f", g, i, ld32(m + groups + g * 16 + 12) == i ? "*" : "", d, ld8(m + d + 0x40), ld8(m + d + 0x41), ld8(m + d + 0x42), ldf(m + d + 0x60), ldf(m + d + 0x64), ldf(m + d + 0x68), ldf(m + d + 0x6C)); } }
    const Spot s = spot(); bool click = false; const bool fresh = s.there && news(o, s, click) && !question(); click &= fresh; const u32 now = ld32(m + o + 0x18); const u64 t = micros();
    static u64 column_at; const u32 a0 = entry(now < n ? now : 0, 0), a1 = entry(now < n ? now : 0, 1); const bool beside = n > 1 || (ld32(m + groups + now * 16) > 1 && sane(a0) && sane(a1) && std::abs(ldf(m + a0 + 0x64) - ldf(m + a1 + 0x64)) < 1); if (!beside) column_at = t; const bool under = beside && t - column_at < 250000;      // the headings of the main menu are asked too while the lines of one of them are open
    if (later.thing && t > later.to) later.thing = 0; if (later.thing ? t < later.from || under : !fresh) return;
    for (u32 k = 0; k < n; k++) { const u32 g = (now + k) % n, many = ld32(m + groups + g * 16); for (u32 i = 0; i < many && i < 200; i++) { const u32 d = entry(g, i); if (later.thing ? d != later.thing : !over(m, d, s)) continue;      // the chosen group first: others may lie below it, hidden
        if (under) { if (click && !(g == now && i == ld32(m + groups + g * 16 + 12))) { later = { d, t + 300000, t + 2000000 }; pads_send(PAD_CIRCLE); } return; } if (later.thing) { later.thing = 0; click = true; }
        const u32 old = ld32(m + groups + g * 16 + 12); if (g != now || old != i) {
            for (u32 a = 0; a < n; a++) for (u32 b = 0; b < ld32(m + groups + a * 16) && b < 200; b++) if (const u32 x = entry(a, b); sane(x)) st8(m + x + 0x42, 0);      // as the keys do it
            st32(m + o + 0x18, g); st32(m + groups + g * 16 + 12, i); st8(m + d + 0x42, 1); moved_sound(c, m); }
        if (click) yes("entry", (int)g, (int)i, s); return; } }
}
void rows(Ppu& c, u8* m) { selection(c, m); c.pad0 = 1; rows_was(c, m); }
void groups(Ppu& c, u8* m) { selection(c, m); c.pad0 = 1; groups_was(c, m); }
// The line at the bottom of a page: signs of buttons, each with a word. A click on one is that button. 106548 paints a text: +8 number of lines, +10 the lines, 24 bytes each: +0 number of pieces, +8 the pieces, 44 bytes each: +4 width, +10 its letters (+8 how many, +10 the letters), +14 the font. A sign is one letter of a font of signs.
Fn* words_was;
void on_sign() {                                                      // asked when signs are painted, and only in menus: spot() takes the left mouse button away from the keys, and in play it is the weapon
    const Spot s = spot(); static u32 had; if (!s.there || had == s.clicks) return; had = s.clicks; if (used == s.clicks) return; for (auto& x : signs) if (s.x >= x.x && s.x < x.to && s.y >= x.y && s.y < x.low) { used = s.clicks; pads_send(x.button); static u32 told; if (told < 200) { told++; log("the pointer: a click on the sign of %s at %.0f, %.0f", pad_input_name(x.button), s.x, s.y); } return; }
}
void words(Ppu& c, u8* m) {
    const u32 t = (u32)c.r[3], at = (u32)c.r[4], n = ld32(m + t + 8), lines = ld32(m + t + 0x10); const u64 now = micros(); std::erase_if(signs, [&](const Sign& x) { return now - x.at > 100000; });
    if (n == 1 && sane(lines) && c.f[1] == 1) { const u32 g = ld32(m + lines + 8), many = ld32(m + lines); float x = ldf(m + at); const float y = ldf(m + at + 4), high = ldf(m + lines + 0x10);
        const int side = (s8)ld8(m + lines + 0x14); const float wide = ldf(m + lines + 0xC); if (side > 0) x = ldf(m + at + 8) - wide; else if (!side) x += (ldf(m + at + 8) - x - wide) / 2;      // as 106548 does it: -1 left, 0 middle, 1 right
        for (u32 k = 0; k < many && k < 40 && sane(g); k++) if (const u32 w = ld32(m + g + k * 44 + 0x10); sane(w) && ld32(m + w + 8) == 1 && ld8(m + w + 0x10) >= 0x24 && ld8(m + w + 0x10) <= 0x29 && ldf(m + g + k * 44 + 4) > 14) { static u64 met[6]; met[ld8(m + w + 0x10) - 0x24] = now; int n = 0; for (u64 x : met) n += now - x < 100000; if (n >= 3) shoulders_painted = now; }      /* three different ones: the page Audio paints a "%", which has the number of one of them */
        u32 mine = 0; if (many >= 2 && many < 40 && sane(g)) for (u32 k = 0, open = 0; k < many; k++) { const u32 e = g + k * 44, w = ld32(m + e + 0x10); const float width = ldf(m + e + 4); static constexpr PadInput kSign[] = { PAD_CROSS, PAD_TRIANGLE, PAD_SQUARE, PAD_CIRCLE };
            const u32 letter = sane(w) && ld32(m + w + 8) == 1 ? ld8(m + w + 0x10) : 0; if (letter >= 0x20 && letter <= 0x23 && width > 17 && width < 21) { signs.push_back({ x, y - 4, x + width, y + high + 4, kSign[letter - 0x20], now, false }); open = 1; mine++; } else if (open) signs.back().to = x + width;
            x += width; }
        if (mine == 1) signs.back().alone = true;
        if (!signs.empty() && signs.back().at == now && pace::where(0) == input::IN_MENU) on_sign(); }
    c.pad0 = 1; words_was(c, m);
}
void (*ready_was)(); void ready() { if (ready_was) ready_was(); auto hook = [](u32 at, Fn* f, Fn*& was) { Fn*& x = g_code[(at - g_code_begin) / 4]; was = x; x = f; }; input::menus_point_everywhere(true); hook(0x261C78, list, list_was); hook(0x276D30, rows, rows_was); hook(0x276F38, groups, groups_was); hook(0x106548, words, words_was); }
const bool set = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
}
int pointer_row() { return std::exchange(row_chosen, -1); }              // for the pages of ours (menus.cpp): the row that the pointer has chosen since the last question, -1 = none
}
