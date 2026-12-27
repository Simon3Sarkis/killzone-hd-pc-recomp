// "Skip intro" (TMX_SKIP_INTRO=1): straight to the main menu. Before it come the warning about health, the makers' names, the film of the story and the title: about 25 seconds and 3 minutes of film. The game itself ends them: its script of the intro ends with CROSS from the sixth second on, the title with START (read in its own scripts, 27 December 2026).
// The first of them is ended by its own word "finished" (menus.cpp, UpdateTime), so no button is pressed while a question of the game may stand there (a memory that is full, a damaged save). When the script of the main menu begins, START is pressed here until the film behind the menu runs. Nothing else of the game is changed, and what it loads meanwhile it loads as ever. Only at a real start: who comes back from the campaign finds everything as always.
#include "game.h"
#include "pads.h"
#include "rt.h"
#include <atomic>
#include <cstdlib>
#include "new_version_menu.h"
#include <cstring>
#include <string>
namespace tmx::rt {
void our_texts_speak(); std::atomic<bool> main_menu_there;                                     // menus.cpp
namespace {
void (*flip_was)(u8*);
void flip(u8* m) {
    if (flip_was) flip_was(m); if (static u32 n; main_menu_there && ++n % 30 == 0) { std::string behind; film_playing(&behind); our_texts_speak(); menus::updates_tick(behind.find("frontendassets") != behind.npos); }      // a new version of the port is only spoken of in the main menu: its film runs behind it
    static const bool asked = [] { const char* e = getenv("TMX_SKIP_INTRO"); return e && !strcmp(e, "1"); }(); static bool over; static double next; static u32 taps; if (over || !asked) return;
    std::string film; film_playing(&film); const bool there = main_menu_there && film.find("frontendassets") != film.npos; const double t = seconds();
    if (there || taps == 60) { over = true; log("skip: %s after %.1f s, pressed %u times", there ? "the main menu is there" : "the main menu did not come,", t, taps); return; }
    if (main_menu_there && t >= next) { pads_tap(PAD_START, 0); taps++; next = t + 0.5; }
}
[[maybe_unused]] const bool on = [] { flip_was = game.flip; game.flip = flip; return true; }();
}
}
