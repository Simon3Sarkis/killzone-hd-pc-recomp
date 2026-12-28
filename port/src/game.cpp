// Everything that the game adds to the kit: which function of ours is asked where. Each entry is explained in the kit's runtime/src/game.h and docs/INTERFACE.md; one that is not filled is left out.
#include "game.h"
#include "rt.h"
#include "input.h"
#include "gpu.h"
#include "moves.h"
#include "upscale.h"
#include <cstdlib>
#include <utility>
#include <windows.h>
namespace tmx::rt {
namespace mlaa { void start(); void marked(u32 number); }
namespace pace { bool hook(Ppu& c, u8* m, u32 at); void start(); void rate(u32 fps); u32 where(u32 port); }      // pace.cpp
#include "own_keys.h"
[[maybe_unused]] static const bool light_somewhere = (gpu::scene_two_samples_ever = gpu::scene_glow = true);      // the general shaders can keep light above white (HDR, colours); before anything is prepared
[[maybe_unused]] static const bool on = [] {
    game.rate_changed = pace::rate; game.code_ready = [] { pace::start(); mlaa::start();
        // for upscalers: the scene is complete at our mark (edges.cpp); constants 256 to 259 take a point of a thing to the screen, 260 to 263 into the world
        gpu::scene_marked = true; mixes_surround = rear_alone = true;      /* it mixes 5.1 and 7.1 itself (runs so6, so8, 26 December 2026): both rear channels carry sound of their own */ gpu::counting_label = 0xC00;      /* it counts there before every draw. The menus blur their background in 24 steps in main memory, and each was brought back: 45 pictures a second. What the SPUs read (110998) has a label of its own, FE0, behind the copy */ gpu::move_mark.product = 256; gpu::move_mark.own = 260; gpu::upscale::effects = true;
        for (auto [n, e] : { std::pair{ "upscaling", "TMX_UPSCALING" }, { "upscaling_quality", "TMX_UPSCALING_QUALITY" }, { "dlss_preset", "TMX_DLSS_PRESET" } }) if (const char* v = getenv(e); v && *v) gpu::upscale::set(n, v); }; game.code_hook = pace::hook; game.marked = mlaa::marked; game.where = pace::where; game.first_port = [] { return 0; }; input::own_keys(kKeys, true);
    return true;
}();
}
