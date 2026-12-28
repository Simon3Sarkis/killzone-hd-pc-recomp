// What a player may switch off (settings.ini, [picture]: motion_blur, grain, camera_sway).
//   Blur and grain are numbers of the game's own picture settings ("Motion blur, Strength", "Noise, Strength, Grain size", 2999B8): in the record of the colouring (29B048, pace.cpp) +40 and +44. The blur when the player dies is another one (110674, edges.cpp).
//   The sway: once a picture 1FD970 puts the player's view into a camera (view +3C): +20 four rows: right, ahead, up, place (metres, z is up). Measured: it looks where the player's turn (body +6C) and lift (view +14C) say, to the last digit, while they stand.
//   Walking adds up to 0.2 degrees to the turn, 0.7 to the lift, and moves the eyes by 2 cm sideways, 5 ahead and 4 up and down, two and a half times a second. Without sway these go, only while the player walks. What comes while standing (the kick of the weapon, a hit) stays, and whatever is larger (a fall, a ladder).
//   Ducking stays quick: the calm height is never more than 9 cm behind the true one.
//   Tests: TMX_PACE_CAM=file keeps, of every picture, time, place, turn and lift of the player and the camera's rows (work/killzone1/cam.py)
#include "game.h"
#include "rt.h"
#include "rate.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
namespace tmx::rt {
namespace pace { u32 player_of(const u8* m, u32 port); extern float open_angle[2]; }
namespace comfort {
static std::atomic<bool> blur_{ true }, grain_{ true }, sway_{ true };
bool blur() { return blur_; } bool grain() { return grain_; } bool sway() { return sway_; }
bool set(const std::string& name, const std::string& v) { if (v != "0" && v != "1") return false; (name == "motion_blur" ? blur_ : name == "grain" ? grain_ : sway_) = v == "1"; return true; }
namespace {
float rf(const u8* m, u32 a) { return (float)ldf(m + a); } Fn* view_was;
struct Calm { double weight, last; float calm[3], was_at[2], hands[12]; } calms[2];      // one for each player
void still(u8* m, u32 v, u32 cam, u32 body, Calm& of) {
    auto& [weight, last, calm, was_at, hands] = of;
    const double now = seconds(), step = now - last; last = now; const float x = rf(m, body + 0x50), y = rf(m, body + 0x54), z = rf(m, body + 0x58), turn = rf(m, body + 0x6C), lift = rf(m, v + 0x14C); float r[12]; for (u32 i = 0; i < 12; i++) r[i] = rf(m, cam + 0x20 + i / 3 * 16 + i % 3 * 4);
    const float c = std::cos(turn), s = std::sin(turn), dx = r[9] - x, dy = r[10] - y, eye[3] = { dx * c + dy * s, dy * c - dx * s, r[11] - z }, moved = std::hypot(x - was_at[0], y - was_at[1]); was_at[0] = x; was_at[1] = y;
    const float more_turn = std::remainder(std::atan2(-r[3], r[4]) - turn, 6.2831853f), more_lift = std::asin(std::clamp(r[5], -1.f, 1.f)) - lift;
    if (!(step > 0 && step < 0.25) || moved > 1) { weight = 0; memcpy(calm, eye, sizeof calm); return; }      // the first picture, or put somewhere else
    if (step < 0.0005) return; const bool walks = moved / step > 0.3 && std::fabs(more_turn) < 0.03f && std::fabs(more_lift) < 0.04f && std::fabs(r[2]) < 0.1f && r[8] > 0 && !ld32(m + body + 0x45C); weight = std::clamp(weight + (walks ? step : -step) / 0.15, 0., 1.);
    const float share = (float)(1 - std::exp(-step / 0.5)); for (u32 i = 0; i < 3; i++) calm[i] = std::clamp(calm[i] + (eye[i] - calm[i]) * share, eye[i] - 0.09f, eye[i] + 0.09f); if (weight <= 0) return;
    const float w = (float)weight, h = turn + more_turn * (1 - w), p = lift + more_lift * (1 - w), ch = std::cos(h), sh = std::sin(h), cp = std::cos(p), sp = std::sin(p); float e[3]; for (u32 i = 0; i < 3; i++) e[i] = eye[i] + (calm[i] - eye[i]) * w;
    const float tilt = std::atan2(r[2], r[8]), ct = std::cos(tilt), st = std::sin(tilt), right[3] = { ch, sh, 0 }, up[3] = { sh * sp, -ch * sp, cp };      // a tilt to the side, as firing gives it, stays
    const float to[12] = { right[0] * ct + up[0] * st, right[1] * ct + up[1] * st, up[2] * st, -sh * cp, ch * cp, sp, up[0] * ct - right[0] * st, up[1] * ct - right[1] * st, up[2] * ct, x + e[0] * c - e[1] * s, y + e[0] * s + e[1] * c, z + e[2] };
    // The hands and the weapon (view +A0: four rows like the camera's) carry the sway in themselves, that is where the camera has it from. So they go along: where the camera saw them they stay. Until 28 December 2026 they did not, and jumped about (issue 18). They are made anew for every picture; if one were not, it is ours already
    float h4[12]; for (u32 i = 0; i < 12; i++) h4[i] = rf(m, v + 0xA0 + i / 3 * 16 + i % 3 * 4);
    if (memcmp(h4, hands, sizeof h4)) { for (u32 row = 0; row < 4; row++) { const float* q = h4 + row * 3; const float d[3] = { q[0] - (row == 3 ? r[9] : 0), q[1] - (row == 3 ? r[10] : 0), q[2] - (row == 3 ? r[11] : 0) }; float o[3] = {}; for (u32 a = 0; a < 3; a++) { const float by = d[0] * r[a * 3] + d[1] * r[a * 3 + 1] + d[2] * r[a * 3 + 2]; for (u32 k = 0; k < 3; k++) o[k] += by * to[a * 3 + k]; } for (u32 k = 0; k < 3; k++) hands[row * 3 + k] = o[k] + (row == 3 ? to[9 + k] : 0); }
        for (u32 i = 0; i < 12; i++) stf(m + v + 0xA0 + i / 3 * 16 + i % 3 * 4, hands[i]); }
    for (u32 i = 0; i < 12; i++) stf(m + cam + 0x20 + i / 3 * 16 + i % 3 * 4, to[i]);
}
void view(Ppu& c, u8* m) {                                             // 1FD970(view, ..)
    const u32 v = (u32)c.r[3]; c.pad0 = 1; view_was(c, m); u32 which = 0, player = 0; for (; which < 2; which++) if (player = pace::player_of(m, which); player && v == (u32)ld32(m + player + 0xD8)) break; if (which == 2) return; const u32 cam = (u32)ld32(m + v + 0x3C), body = (u32)ld32(m + v + 0x31C); if (cam < 0x20000000 || cam >= 0x40000000 || !body) return;
    pace::open_angle[which] = rf(m, cam + 0x70) * std::max(rf(m, body + 0x430), 1.f);
    if (!sway_) still(m, v, cam, body, calms[which]); else calms[which].weight = 0; if (which) return;
    static FILE* const f = getenv("TMX_PACE_CAM") ? fopen(getenv("TMX_PACE_CAM"), "wb") : nullptr; if (!f) return;
    float x[40]; u32 n = 0; x[n++] = (float)seconds(); for (u32 o : { 0x50, 0x54, 0x58, 0x6C, 0x45C, 0x430 }) x[n++] = rf(m, body + o); for (u32 o : { 0x148, 0x14C, 0x2A8, 0x2AC, 0x170, 0x174, 0x164, 0x168, 0x290, 0x294, 0x298, 0x154, 0x158 }) x[n++] = rf(m, v + o);
    for (u32 r = 0; r < 4; r++) for (u32 k = 0; k < 3; k++) x[n++] = rf(m, cam + 0x20 + r * 16 + k * 4); fwrite(x, 4, 32, f); fflush(f);
}
void (*ready_was)(); void ready() { if (ready_was) ready_was(); Fn*& x = g_code[(0x1FD970 - g_code_begin) / 4]; view_was = x; x = view; }
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();      // this file has to come after game.cpp in the alphabet: what is hung in before it is lost
}
}
}
