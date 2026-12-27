// What the photo mode needs of Killzone HD (runtime/parts/photo/photo.h of the kit, struct Game).
//   The camera: once a picture 1FD970 has put the player's view into a camera (view +3C): +20 four rows: right, ahead, up, place (metres, z is up), +70 the angle up and down in degrees, +74 the shape. Ours is written over it right behind that, and everything is worked out from there: what is drawn, what is left out, sound.
//   The weapon in the hands is drawn by 1F7EC0 with a view of its own; left out when the camera is away from the eyes, or when the player hides it.
//   Sound: the console's sound clock stands too (sound_stands), so a sentence that somebody speaks goes on where it was.
//   Time: pace.cpp gives the game a step of next to nothing while the photo mode stands (photo_frozen). The signs: the renderer leaves out what is drawn over the finished scene.
//   Out of the pause menu: the menu is left first (CIRCLE, as the player would), and the first picture in which the player can move again stands still.
//   Tests: TMX_PHOTO_OPEN=SECOND opens it then, as the key F3 does; TMX_PHOTO_CLOSE=SECOND closes it; TMX_PHOTO_FLY=METRES: the camera goes so far back (below 0: ahead) and a third of it up by itself
#include "../parts/photo/photo.h"
#include "game.h"
#include "pads.h"
#include "sound.h"
#include "rt.h"
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
namespace tmx::rt {
namespace pace { bool plays(u32 port); u32 player_of(const u8* m, u32 port); }
namespace {
using photo::P; using photo::Eye; constexpr double kDegree = 3.14159265358979 / 180;
std::atomic<bool> want, frozen, two, away_; std::atomic<u64> seen, soon; bool taken; Fn *view_was, *weapon_was;
float rf(const u8* m, u32 a) { return (float)ldf(m + a); }
std::string why() { if (two) return "Not in split screen."; if (micros() - seen > 500000 || !pace::plays(0)) return "Only while you play."; return ""; }
bool still() { return frozen; } void stand(bool on) { want = on; if (!on) sound_stands = false; } void take() {} void back() { want = false; sound_stands = false; }      // all else is done in view(), on the game's thread
void view(Ppu& c, u8* m) {                                             // 1FD970(view, ..)
    const u32 v = (u32)c.r[3]; c.pad0 = 1; view_was(c, m); const u32 player = pace::player_of(m, 0); if (!player) return; two = pace::player_of(m, 1) != 0; if (v != (u32)ld32(m + player + 0xD8)) return; const u32 cam = (u32)ld32(m + v + 0x3C); if (cam < 0x20000000 || cam >= 0x40000000) return;
    const u64 now = micros(); seen = now; static const bool first = [] { pads_photo = [] { photo::ask(true); }; return true; }(); (void)first;
    static double at = [] { const char* e = getenv("TMX_PHOTO_OPEN"); return e && *e ? atof(e) : 0.; }(), end = [] { const char* e = getenv("TMX_PHOTO_CLOSE"); return e && *e ? atof(e) : 0.; }(); if (at > 0 && seconds() >= at) at = 0, photo::ask(true); if (end > 0 && seconds() >= end) end = 0, photo::ask(false);
    if (want != frozen && (want || !pads_busy())) frozen = want.load(), sound_stands = frozen.load(); if (!photo::open()) { taken = false; away_ = false; return; }
    P row[4]; for (u32 r = 0; r < 4; r++) for (u32 k = 0; k < 3; k++) (&row[r].x)[k] = rf(m, cam + 0x20 + r * 16 + k * 4); const double fov = rf(m, cam + 0x70) * kDegree; const P place = row[3]; const photo::Box around{ place - P{ 400, 400, 100 }, place + P{ 400, 400, 200 } };
    const Eye own = photo::eye_of(place, row[1], row[2], fov); static const double flies = getenv("TMX_PHOTO_FLY") ? atof(getenv("TMX_PHOTO_FLY")) : 0; Eye e = photo::step({ own, around, [](P, P, photo::Hit&) { return false; } }); if (!photo::open()) return; taken = true;
    if (flies != 0) { e.x -= row[1].x * flies; e.y -= row[1].y * flies; e.z += std::fabs(flies) / 3; }
    const photo::Axes a = photo::axes(e); const P mine[4] = { a.right, a.ahead, a.up, { (float)e.x, (float)e.y, (float)e.z } }; for (u32 r = 0; r < 4; r++) for (u32 k = 0; k < 3; k++) stf(m + cam + 0x20 + r * 16 + k * 4, (&mine[r].x)[k]); stf(m + cam + 0x70, (float)(e.fov / kDegree));
    const P far_ = mine[3] - place; away_ = camera::dot(far_, far_) > 0.0025f || std::fabs(e.fov - fov) > 0.02 || photo::hides().mine;
}
// Out of the pause menu, once a picture (there the game makes no camera): CIRCLE until it is gone, then the photo mode as the key opens it
void (*flip_was)(u8*); void flip(u8* m) {
    if (flip_was) flip_was(m); if (!soon) return; static u64 pressed; const u64 now = micros(); if (now < soon) return; const bool menu = game.paused && game.paused();
    if (now - soon > 6000000) { soon = 0; log("photo: the pause menu did not go"); } else if (!menu && pace::plays(0)) { soon = 0; photo::ask(true); } else if (menu && now - pressed > 700000) pressed = now, pads_tap(PAD_CIRCLE, 0);
}
void weapon(Ppu& c, u8* m) { if (photo::open() && away_) return; c.pad0 = 1; weapon_was(c, m); }
void (*ready_was)(); void ready() { if (ready_was) ready_was(); auto hook = [](u32 at, Fn* f, Fn*& was) { Fn*& x = g_code[(at - g_code_begin) / 4]; was = x; x = f; }; hook(0x1FD970, view, view_was); hook(0x1F7EC0, weapon, weapon_was); }
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; flip_was = game.flip; game.flip = flip; return true; }();
}
namespace photo { const Game game{ "Killzone HD", why, still, stand, take, back, 3, 1 | 8, 1, false, "MY WEAPON", "Your weapon and hands. They are only to be seen from your own place.", "", "" }; }
bool photo_frozen() { return frozen; } bool photo_there() { return frozen || photo::open(); }
std::string photo_why_not() { return two ? "Not in split screen." : seen ? "" : "Only while you play."; }      // for PC settings in the pause menu, where there is no camera
void photo_from_menu() { soon = micros() + 300000; }
}
