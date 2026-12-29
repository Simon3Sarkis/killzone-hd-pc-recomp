// The look of the PlayStation 2 game (settings.ini, [picture]). effects_style: original or ps2, read at the start of the game.
//   Flashes and glows are data: ps2_files.cpp
//   Tracers: 1D3970 draws a bullet as a strip from +40 to age / life (+2C, +30: seconds), parts of its way, and then moves +40 up to the head, less up to a quarter of the strip. So a strip is as long as the bullet flew since the last picture: at 60 half of what it is at 30, at 120 a quarter. Its tail is put back to where it is at 30
//   Muzzle flashes: 27DFD8 shows the next picture of a flash with every picture of the game, and they were made for 30 a second. Each of them now stays for one thirtieth of the game's time
//   Leaves and wire: cut_outs_fine (gpu.h)
//   Reflections are pictures, looked up by where a surface faces, and the vertex programs of HD get both kinds wrong. They are mended when they were sent, so nothing of them is in here:
//     The mirrored view: HD takes the way from the surface to the eye, the picture needs the one from the eye to the surface. It stands upside down with left and right exchanged. A minus goes
//     The normal as the eye sees it (metal, plastic): PlayStation 2: u = 0.5 + 0.5 * right, v = 0.5 - 0.5 * up. HD has u = v = 1, so every surface has the one colour of a corner and nothing moves. 17 of the 3310 programs; sixteen steps are put before them. Their constants do not hold the axes of the eye, but x and y of 256 to 258 (object to screen) are its right and up, each times a scale: so they are divided by their length, as the normal is
// This file has to come after game.cpp in the alphabet: what is hung in before it is lost
#include "ps2_style.h"
#include "gpu.h"
#include "rate.h"
#include "rt.h"
#include "sha256.h"
#include <algorithm>
#include <cstring>
#include <unordered_map>
namespace tmx::rt {
namespace pace { extern std::atomic<u32> pictures_made; }
namespace ps2 {
static u32 mended_now(const gpu::State& s, u32 (*to)[4]);
// Only a game in this style gets the two: with the other one the kit takes the ways it always took
bool set(const std::string& v) { if (v != "original" && v != "ps2") return false; gpu::cut_outs_fine = asked = v == "ps2"; game.view = asked ? archive : nullptr; game.vertex_program = asked ? mended_now : nullptr; return true; }
namespace {
u32 word(const u8* m, u32 a) { return (u32)ld32(m + a); }
Fn* tracers_was; void tracers(Ppu& c, u8* m) {                          // 1D3970(the bullets): +40 it is drawn, +84 the list: how many, +8 the first, D8 bytes each
    const u32 of = (u32)c.r[3];
    if (flashes_changed && rate_now() != 30 && ld8(m + of + 0x40)) if (const u32 list = word(m, of + 0x84), n = list ? word(m, list) : 0; n) for (u32 i = 0, b = word(m, list + 8); b && i < n; i++, b += 0xD8) if (ld8(m + b + 0x38)) {
        constexpr double kLong = 1 / 30.0 * 8 / 7;                      // what is seen at 30 on average: the way of a thirtieth, and an eighth of the strip before it
        const double age = ldf(m + b + 0x2C), life = ldf(m + b + 0x30); if (life > 0 && age >= 0) stf(m + b + 0x40, (float)std::min(ldf(m + b + 0x40), std::max(0.0, (age - kLong) / life))); }
    c.pad0 = 1; tracers_was(c, m);
}
// 27DFD8(flash; times, +1C: the step in seconds), twice for a picture. +A8 which picture, +AC it is seen, +B4 what the light does (0 rises, 1 falls, 2 nothing), +10C its time, 0 with every shot, +108 the pictures, +24 of them how many
struct Shown { double age = 0; u32 number = 0, picture = 0; bool seen = false, falls = false, over = false; }; std::unordered_map<u32, Shown> all;
Fn* flash_was; void flash(Ppu& c, u8* m) {
    const u32 of = (u32)c.r[3], light = word(m, of + 0xB4), now = pace::pictures_made; const double step = ldf(m + (u32)c.r[4] + 0x1C); auto i = all.find(of);
    if (flashes_changed) if (const bool known = i != all.end(); (!word(m, of + 0x10C) && light != 2 && !(known && i->second.falls)) || (known && i->second.number && ld8(m + of + 0xAC) && !word(m, of + 0xA8))) { i = all.insert_or_assign(of, Shown{}).first; i->second.picture = now - 1; }      // a shot
    c.pad0 = 1; flash_was(c, m); if (i == all.end()) return; Shown& s = i->second; s.falls = !light && word(m, of + 0xB4) == 1;      // when the light begins to fall its time is 0 too
    if (s.over || !(s.seen |= !ld8(m + of + 0xAC) || word(m, of + 0xA8))) return;      // the time begins with the first picture
    if (now != s.picture) { s.picture = now; s.age += step; if ((s.age + step / 2) * 30 + 0.001 >= s.number + 1) s.number++; }      // half a step ahead: a picture ends as near to its time as it can. Below 30 none is left out, as in the game
    const u32 pictures = word(m, of + 0x108); const bool on = pictures && s.number < word(m, pictures + 0x24); st32(m + of + 0xA8, on ? s.number : 0); st8(m + of + 0xAC, on); s.over = !on;
}

// ---- reflections. A step of a vertex program is four words; a source of it has 17 bits: 0 and 1 the kind, 2 to 7 the number of a temporary one, then two each for what goes to w, z, y and x, and the sign
constexpr u32 TEMPORARY = 1, INPUT = 2, CONSTANT = 3, XYZW = 0x1B00, XXXX = 0, YYYY = 0x5500, ZZZZ = 0xAA00, WWWW = 0xFF00, MINUS = 1 << 16, kFront = 16;
constexpr u32 t(u32 n, u32 parts = XYZW) { return TEMPORARY | n << 2 | parts; }
bool jumps(const u32* w) { const u32 s = w[1] >> 27; return (s >= 8 && s <= 12) || s == 17 || s == 18; }
bool one_spot(const u32* w) { const u32 from = (w[1] & 255) << 9 | w[2] >> 23; return (w[1] >> 22 & 31) == 1 && w[0] >> 30 & 1 && (w[3] >> 13 & 15) == 12 && (from & ~(63u << 2)) == (CONSTANT | XXXX); }      // MOV output.xy, constant.xxxx
bool wrong_way(const u32* w) {                                         // MUL r3.xyz, r1.w, -r3: known by the SHA-256 of its first three words
    if ((w[0] >> 15 & 63) != 3 || w[1] >> 22 != 2 || !(w[2] >> 22 & 1)) return false; static u32 last[2][3]; for (u32 k = 0; k < 2; k++) if (!memcmp(last[k], w, 12)) return k;      // the last that was one, and the last that was not. Only "graphics" asks
    u8 b[12]; for (u32 i = 0; i < 3; i++) st32(b + i * 4, w[i]); const bool is = is_sha256(b, 12, "e74eb08c23e0f16b2318803b8cdf4deafa3434313f73f54ad2ac8d579837b0d0"); memcpy(last[is], w, 12); return is;
}
void front(u32 (*o)[4], u32 one) {                                     // r29.xy: where in the picture. one: the constant whose x is 1
    enum : u32 { MUL = 2, ADD = 3, MAD = 4, DP3 = 5, RCP = 2, RSQ = 4, X = 8, Y = 4, Z = 2, W = 1, XY = 12 }; const u32 N = INPUT, C = CONSTANT | XYZW, none = INPUT | XYZW, side = 256, up = 257, ahead = 258;
    auto put = [&](u32 vector, u32 scalar, u32 to, u32 parts, u32 constant, u32 a, u32 b, u32 c) { u32* w = *o++; w[0] = 0x1C6C | (scalar ? 63 : to) << 15; w[1] = scalar << 27 | vector << 22 | constant << 12 | 2 << 8 | a >> 9; w[2] = (a & 511) << 23 | b << 6 | c >> 11; w[3] = (c & 2047) << 21 | (scalar ? parts << 17 | to << 7 : parts << 13 | 63 << 7) | 31 << 2; };
    put(MUL, 0, 29, XY, up, N | YYYY, C, none); put(MAD, 0, 29, XY, side, N | XXXX, C, t(29)); put(MAD, 0, 29, XY, ahead, N | ZZZZ, C, t(29));      // the normal (input 2) along right and up, times their scales
    put(MUL, 0, 30, XY, side, C, C, none); put(MAD, 0, 30, XY, up, C, C, t(30)); put(MAD, 0, 30, XY, ahead, C, C, t(30)); put(DP3, 0, 30, Z, 0, N | XYZW, N | XYZW, none);      // the squares of the three lengths
    put(0, RSQ, 31, X, 0, none, none, t(30, XXXX)); put(0, RSQ, 31, Y, 0, none, none, t(30, YYYY)); put(0, RSQ, 31, Z, 0, none, none, t(30, ZZZZ)); put(MUL, 0, 29, XY, 0, t(29), t(31), none); put(MUL, 0, 29, XY, 0, t(29), t(31, ZZZZ), none);
    put(ADD, 0, 30, W, one, CONSTANT | XXXX, none, CONSTANT | XXXX); put(0, RCP, 31, W, 0, none, none, t(30, WWWW)); put(MAD, 0, 29, X, 0, t(29), t(31, WWWW), t(31, WWWW)); put(MAD, 0, 29, Y, 0, t(29) | MINUS, t(31, WWWW), t(31, WWWW));      // 1 / (1 + 1), then 0.5 + 0.5 * right and 0.5 - 0.5 * up
}
u32 mended(const gpu::State& s, u32 (*to)[4]) {
    if (!asked.load(std::memory_order_relaxed)) return 0; const u32 from = s.first_step(); u32 n = 0, spot = ~0u; bool wrong = false, jump = false;
    for (bool last = false; !last; n++) { if (from + n >= gpu::kProgram) return 0; const u32* w = s.step(from + n); wrong |= wrong_way(w); if (spot == ~0u && one_spot(w)) spot = n; jump |= jumps(w); last = w[3] & 1; }
    const u32 more = spot != ~0u ? kFront : 0; if ((!wrong && !more) || (jump && (more || from)) || n + more > gpu::kProgram) return 0; memcpy(to[more], s.step(from), n * 16);      // a jump goes to a fixed place, so such a program cannot be moved
    for (u32 i = more; i < more + n; i++) if (wrong_way(to[i])) to[i][2] &= ~(1u << 22);
    if (more) { u32* w = to[more + spot]; front(to, w[1] >> 12 & 511); w[1] = (w[1] & ~255u) | t(29) >> 9; w[2] = (w[2] & 0x7FFFFF) | t(29) << 23; } return n + more;
}
void (*ready_was)(); void ready() { if (ready_was) ready_was(); auto hook = [](u32 at, Fn* f, Fn*& was) { Fn*& x = g_code[(at - g_code_begin) / 4]; was = x; x = f; }; hook(0x1D3970, tracers, tracers_was); hook(0x27DFD8, flash, flash_was); }
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
}
static u32 mended_now(const gpu::State& s, u32 (*to)[4]) { return mended(s, to); }
}
}
