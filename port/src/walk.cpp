// Walking and changing weapons. This file has to come after game.cpp in the alphabet: what is hung in before it is lost.
//   Diagonal walking ([picture] diagonal_speed). The game is slower that way, at 30 pictures a second and with its own controller too: both keys, or a stick in the very corner, give 3.72 m/s instead of 4.86, and a stick that goes round (0.7 and 0.7) only 1.8.
//   A stick is therefore spread to the corners, and the step is made longer by what is missing: 22EFA8 multiplies it with the "speed modifier" of the body (+364), once for each step. Backwards the game is slower in itself (3.56), and between that and 4.86 to the side lie 4.06. Sprinting it is not slower to the side: the caller (282280) holds the place now (r31 +56) and the next one (r30), and the step is never made longer than a walk straight on. work/killzone1/spd.py measures it
//   The game's own page Controls can move every button and exchange the sticks ("Left Handed"): pace.cpp reads there which button changes the weapon and which stick walks
//   Next and previous weapon: up and down of the direction pad and the wheel, which the game needs only while a scope is used. The game knows only "the next one"; in a list of three two further is one back, and it takes presses 120 ms apart. A press that has begun counts: what is wanted meanwhile is reckoned from the weapon it brings
//   Zoom while the button is held ([picture] zoom_button = hold; the game: one press on, one press off). The game gets one press when the button goes down and one when it is let go, and only while its own view says that it still zooms: it ends the zoom by itself too (reloading, another weapon), and some weapons have none
#include "game.h"
#include "input.h"
#include "pads.h"
#include "rt.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>
namespace tmx::rt {
namespace pace { struct Wish { std::atomic<u32> body; std::atomic<float> side, zoom; std::atomic<int> weapons, change, zooms; std::atomic<bool> right; std::atomic<u64> at; }; extern Wish wishes[2]; }
namespace walk {
static std::atomic<bool> full{ true }, backwards[2];
bool set(const std::string& v) { if (v != "0" && v != "1") return false; full = v == "1"; return true; }
static std::atomic<bool> hold{ false }; bool zoom(const std::string& v) { if (v != "toggle" && v != "hold") return false; hold = v == "hold"; return true; }
namespace {
bool here(u32 port) { return port < 2 && micros() - pace::wishes[port].at < 200000; }
int button(int code) { switch (code) { case 4: return PAD_TRIANGLE; case 5: return PAD_CIRCLE; case 6: return PAD_CROSS; case 7: return PAD_SQUARE; case 8: return PAD_L1; case 9: return PAD_R1; case 10: return PAD_L2; case 11: return PAD_R2; case 14: return PAD_L3; case 15: return PAD_R3; } return -1; }
struct Zoom { bool down, wanted, ours, had, leaving; u64 at; int tries; };      // wanted: the button went down and the game has not been told yet; ours: a press of ours put the zoom on; had: it was there while the button was held, so it comes back after reloading; leaving: that press was to end it, a scope takes a moment; tries: while a weapon is loaded the game does not hear the press, so it comes again, a few times; at: when the last press of ours began
void hold_zoom(Zoom& z, u32& press, bool zoomed, u64 t) {
    const bool down = press != 0; const u64 gone = t - z.at; if (down && !z.down) z.wanted = true, z.had = false, z.tries = 0; z.down = down;
    if (down) { z.had |= zoomed && !z.wanted; if (z.wanted) { if (gone >= 150000) { if (!zoomed || z.leaving) z.at = t, z.leaving = false; z.ours = true; z.wanted = false; } } else if (!zoomed && gone >= 700000 && (z.had || z.tries++ < 6)) z.at = t, z.leaving = false; }
    else { z.wanted = false; if (z.ours && gone >= (z.leaving ? 700000 : 150000)) { if (zoomed) z.at = t, z.leaving = true; else if (gone > 1500000) z.ours = z.leaving = false; } } press = t - z.at < 60000 ? 255 : 0;
    if (static const bool tell = getenv("TMX_ZOOM_TELL") != nullptr; tell) if (static int was = -1; was != (down | zoomed << 1 | (press != 0) << 2)) { was = down | zoomed << 1 | (press != 0) << 2; log("ZOOM button %d, view %d, press %d", down, zoomed, press != 0); }
}
void hands(u32 port, u32* press, u32* axis) {
    static struct Now { bool up, down; int left; u64 since; } now[2]; if (port > 1) return; Now& n = now[port]; const bool up = press[PAD_UP] != 0, down = press[PAD_DOWN] != 0; const u64 t = micros(); static Zoom zooms[2]; if (!here(port)) { n = { up, down, 0, 0 }; zooms[port].down = zooms[port].had = false; return; } const auto& w = pace::wishes[port]; const int sx = w.right ? 0 : 2, sy = sx + 1; backwards[port] = axis[sy] > 140;
    if (full) { const float x = ((float)axis[sx] - 127.5f) / 127.5f, y = ((float)axis[sy] - 127.5f) / 127.5f, most = std::max(std::fabs(x), std::fabs(y)); if (most > 0.1f) { const float k = std::min(std::hypot(x, y) / most, 1 / most); axis[sx] = (u32)std::clamp((int)std::lround(127.5f + x * k * 127.5f), 0, 255); axis[sy] = (u32)std::clamp((int)std::lround(127.5f + y * k * 127.5f), 0, 255); } }
    if (const int z = button(w.zooms); hold && z >= 0) hold_zoom(zooms[port], press[z], w.zoom >= 1.01f, t); else zooms[port] = {};
    const int change = button(w.change); if (change < 0) n.left = 0; else if (w.zoom < 1.01f) { const int many = w.weapons - 1, by = (up && !n.up) - (down && !n.down); if (many > 1 && by) { if (n.left) n.left = 1 + (n.left - 1 + by + many) % many; else { n.left = (by + many) % many; n.since = t; } } press[PAD_UP] = press[PAD_DOWN] = 0; }
    n.up = up; n.down = down; if (n.left > 0) { const u64 gone = t - n.since; if (gone >= 120000) { n.left--; n.since = t; } if (n.left > 0 && t - n.since < 60000) press[change] = 255; }
}
Fn* speed_was; void speed(Ppu& c, u8* m) {                             // 22EFA8(body; factor) -> factor
    const u32 body = (u32)c.r[3]; c.pad0 = 1; speed_was(c, m); if (!full || (u32)c.lr != 0x2823D8) return;
    for (u32 i = 0; i < 2; i++) if (here(i) && pace::wishes[i].body == body) { const float s = std::fabs(pace::wishes[i].side); if (s > 0.01f && s < 0.9999f) {
        const double dx = ldf(m + (u32)c.r[30]) - ldf(m + (u32)c.r[31] + 56), dy = ldf(m + (u32)c.r[30] + 4) - ldf(m + (u32)c.r[31] + 60), step = c.f[31], fast = step > 0 ? std::hypot(dx, dy) / step : 0;
        c.f[1] *= std::min(1 + (backwards[i] ? 0.21 : 0.306) * 2 * s * std::sqrt(1 - s * s), std::max(1.0, 4.87 / std::max(fast, 0.01)));
        if (static const bool tell = getenv("TMX_WALK_TELL") != nullptr; tell) if (static u64 told; micros() - told > 200000) { told = micros(); log("SPEED step %.5f, %.3f m/s, factor %.3f", step, fast, (double)c.f[1]); }
    } return; }
}
void (*ready_was)(); void ready() { if (ready_was) ready_was(); Fn*& x = g_code[(0x22EFA8 - g_code_begin) / 4]; speed_was = x; x = speed; if (const char* e = getenv("TMX_DIAGONAL_SPEED")) set(e); if (const char* e = getenv("TMX_ZOOM_BUTTON")) zoom(e); }
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; game.hands = hands; return true; }();
}
}
}
