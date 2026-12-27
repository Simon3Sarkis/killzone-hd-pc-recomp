// The films of the story are skipped by holding CROSS or START for a second, with a sign that says so, and no longer by one press (player standard 3.8; the kit's skip.h has the rules, player.cpp draws the sign). The logos and texts before the main menu go at one press, as the game has it; there the sign says SKIP.
// How: while a film runs, START, CROSS and CIRCLE do not reach the game (pads_guard); when one of them was held long enough, START and CROSS are pressed for the player in turn until the game ends the film itself. The films behind the menus (menu/...) are none of these. TMX_SKIP_PRESS=1, tests: as the game has it, one press
#include "game.h"
#include "input.h"
#include "pads.h"
#include "rt.h"
#include "skip.h"
#include <atomic>
#include <cstdlib>
#include <mutex>
namespace tmx::rt {
extern std::atomic<bool> main_menu_there;                              // skip_start.cpp
namespace {
void (*flip_was)(u8*); std::mutex lock; skip::Skipper skipper; skip::Sign shown() { std::lock_guard l(lock); return skipper.sign(seconds()); }
constexpr u32 kButtons = 1u << PAD_START | 1u << PAD_CROSS | 1u << PAD_CIRCLE;
void flip(u8* m) {
    if (flip_was) flip_was(m); static const bool plain = [] { const char* e = getenv("TMX_SKIP_PRESS"); return e && !strcmp(e, "1"); }(), straight = [] { const char* e = getenv("TMX_SKIP_INTRO"); return e && !strcmp(e, "1"); }(); if (plain) return;
    std::string name; const u32 film = film_playing(&name); const bool story = film && name.find("Movies/") != name.npos; const double t = seconds(); std::lock_guard l(lock); static u32 ending; static int tries; static double next;
    if (story && !(straight && !main_menu_there)) { pads_guard(kButtons); if (skipper.step(t, film, skip::How::HOLD, pads_held(true) & kButtons)) { log("skip: %s after %.1f s", name.c_str(), t); ending = film; tries = 0; next = 0; }
        if (ending == film && tries < 10 && t >= next) { pads_tap(tries++ & 1 ? PAD_CROSS : PAD_START, 0); next = t + 0.4; } }      // the film of the start goes with CROSS, those between the levels with START: both in turn until this film is over
    else if (!film && !main_menu_there && !straight) { if (skipper.step(t, 1ull << 32, skip::How::PRESS, pads_held(true) & (1u << PAD_START | 1u << PAD_CIRCLE), 6)) pads_tap(PAD_CROSS, 0); }      // CROSS the game sees itself; the others stand for it
}
[[maybe_unused]] const bool on = [] { flip_was = game.flip; game.flip = flip; skip::what_plays = shown; return true; }();
}
}
