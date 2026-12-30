// What the game does with a finished scene. It lets the SPUs do it: 110998 (after the scene is drawn) waits for the SPUs, has the chip copy the scene into main memory and the picture before it, now finished, back onto the screen;
// 110E24 (when the chip says that the copy is there, at the latest at the swap) starts 42 pieces of work. Four of them, 2 to 5, smooth the edges (what has an edge, then mixing; first columns, then rows).
// The others move, blur and light the scene as two small pictures say (640 x 360: strength and direction; light to add). 110674 paints these two for every picture. Nearly always they say "nothing": strength 0, no light. Then the 38 pieces give back what they got.
// Here the card smooths the scene where it lies (kit: runtime/src/edges_scene.inc). With nothing else to do that is all: no copy, no waiting, and the picture on the screen is not one late. With a strength or light the 38 pieces do their work on the smooth scene and the result comes back, as on the console.
// The blur the card does as well (kit: blur_along): strength 0.1 when the player dies, up to 1.5 in every sprint. How strong it is stands in the small picture, in bytes, so there is no limit. Until 1.0.3 all above 0.1 went to the SPUs: a player's Deck fell from 90 to 45 pictures in every sprint (issue 10). 
// The light is heat vision: 110674 gets 1 and paints what is warm into the second small picture; blurred widely it lies over the scene as a glow. The card does that too since 30 December 2026 (kit: glow_over); until then heat vision went the SPUs' way, with a quarter of the pictures (378 -> 86). Any other light, never seen: the SPUs. TMX_BLUR=spu: always they.
// TMX_EDGES=spu: the game's own way
#include "game.h"
#include "rt.h"
#include "rate.h"
#include "gpu.h"
#include <string>
#include <tuple>
#include <vector>
namespace tmx::rt { namespace comfort { bool blur(); } namespace mlaa {
static Fn *start_was, *take_was, *scene_was, *paint_was; static bool on_card = true, effect, effect_before, by_card, moves, lights;      // effect: the two small pictures say something. by_card: only what the card can do too. moves, lights: which of the two
static u32 word(u8* m, u32 at) { return (u32)ld32(m + at); }
static void mark(Ppu& c, u8* m, u32 value) {                          // two words among the graphics commands, as the game's own library writes them: 5EE4A0 its table, there the list: +14 begin, +18 end, +1C where it goes on, +20 who makes room
    const u32 list = word(m, 0x5EE4A0 - 30796), room = list + 20; if (word(m, list + 28) + 8 > word(m, list + 24)) { const u32 who = word(m, list + 32); const u64 r2 = c.r[2], r3 = c.r[3], r4 = c.r[4], lr = c.lr; c.r[3] = room; c.r[4] = 2; c.r[2] = word(m, who + 4); call(c, m, 0x360778, word(m, who) & ~3u); const bool bad = (u32)c.r[3] != 0; c.r[2] = r2; c.r[3] = r3; c.r[4] = r4; c.lr = lr; if (bad) return; }
    const u32 at = word(m, list + 28); st32(m + at, 1u << 18 | 0x1800); st32(m + at + 4, value); st32(m + list + 28, at + 8);
}
static struct Place { u32 at, pitch, w, h, least, share, way, light; } places[16];      // for the marks on their way; the graphics thread is never 16 pictures behind
static u32 ask(Ppu& c, u8* m, u32 object, u32 way, u32 site) { c.r[3] = object; c.r[4] = 0; call(c, m, site, word(m, word(m, word(m, object) + way)) & ~3u); return (u32)c.r[3]; }
static u32 views, views_before;                                       // how often the two were painted for this picture and for the last one: with two players once for each half
static void paint(Ppu& c, u8* m) {
    static const bool never = getenv("TMX_BLUR") && !strcmp(getenv("TMX_BLUR"), "spu"); if (!comfort::blur()) c.f[1] = 0; const float strength = (float)c.f[1]; const u32 light = (u32)c.r[6] & 0xFF; const bool now = strength != 0 || light;
    if (!views++) { effect = moves = lights = false; by_card = !never; } effect |= now; moves |= strength != 0; lights |= light != 0; by_card &= light < 2;
    if (static const bool tell = getenv("TMX_BLUR_TELL") != nullptr; tell && now) if (static u64 told; micros() - told > 200000) { told = micros(); log("BLUR strength %.4f light %08X card %d", strength, (u32)c.r[6], (int)by_card); }
    static bool was; static u32 n; if (now != was) { was = now; if (n++ < 40) log("edges: movement and blur %s (strength %g, light %u)", now ? "on" : "off", strength, light); if (const char* e = now ? getenv("TMX_BLUR_SHOTS") : nullptr) shots_wanted = (u32)atoi(e); }
    if (on_card && !now && views_before < 2) return; c.pad0 = 1; paint_was(c, m);      // the blur is a fixed pattern towards the edges, no way from picture to picture: measured the same at 30 and 120
}      // 110674(object, camera, -, light to add; strength). With "nothing" nobody looks at the two, and as they lie in main memory they would go there every time. With two players "nothing" is painted too: the other half may have something
static void scene(Ppu& c, u8* m) {                                    // 110998(object, one more thing to draw first: 1 with two players)
    const u32 o = (u32)c.r[3]; views_before = views; views = 0; if (!on_card) { c.pad0 = 1; return scene_was(c, m); }
    const u64 lr = c.lr, r3 = c.r[3], r4 = c.r[4]; const bool now = effect && !by_card; if ((r4 & 0xFF) && !now) { c.r[3] = word(m, 0x7E3388); c.r[4] = word(m, o + 420); call(c, m, 0x110A14, 0x4E89C); }      // as the function itself does it, before the edges
    const u32 picture = ask(c, m, ask(c, m, word(m, 0x7E3388), 108, 0x110A44), 32, 0x110AA0);      // the picture that the game draws the scene on, asked for as it does itself: +8 its number, +0C, +10 its size, +14 bytes a line
    const u32 table = word(m, word(m, word(m, 0x5EE4A0 - 32728)) + 5804), at = word(m, word(m, word(m, table + word(m, picture + 8) * 4) + 64 + 4) + 4); c.lr = lr; c.r[3] = r3; c.r[4] = r4;
    if (at >= 0xC0000000 && at < 0xD0000000 && word(m, o + 0x20) & 0x100) { static u32 n; n = (n + 1) & 15; places[n] = { at - 0xC0000000, word(m, picture + 0x14), word(m, picture + 0xC), word(m, picture + 0x10), ld8(m + o), ld8(m + o + 1), effect && by_card && moves ? chip_offset_of(word(m, o + 0x98)) : ~0u, effect && by_card && lights ? chip_offset_of(word(m, o + 0xD0)) : ~0u }; mark(c, m, 0x70000000 | n << 24); }
    if (now) { if (!effect_before) st8(m + o + 0x19C, 0); c.pad0 = 1; scene_was(c, m); } effect_before = now;      // +19C: a finished picture lies there to be copied back. The first time it would be an old one
}
void marked(u32 n) {                                                   // on the graphics thread, when the mark's turn has come
    const Place& p = places[n]; static bool said; if (gpu::chip_scene_finished(gpu::LOCAL, p.at, p.pitch, p.w, p.h)) {}      /* an upscaler has made it large and smooth */ else if (!gpu::smooth_edges(gpu::LOCAL, p.at, p.pitch, p.w, p.h, p.least, p.share) && !said) { said = true; log("edges: the card cannot smooth the picture at %X, %u x %u", p.at, p.w, p.h); }
    static bool told; if (p.way != ~0u && !gpu::blur_along(gpu::LOCAL, p.at, p.pitch, p.w, p.h, gpu::MAIN, p.way, 640 * 4) && !told) { told = true; log("edges: the card cannot blur the picture at %X", p.at); }
    if (p.light != ~0u && !gpu::glow_over(gpu::LOCAL, p.at, p.pitch, p.w, p.h, gpu::MAIN, p.light, 640 * 4) && !told) { told = true; log("edges: the card cannot light the picture at %X", p.at); }
}
static bool smooths(u8* m, u32 piece) { if (!word(m, piece + 4)) return false; const u32 job = word(m, word(m, piece + 12) + 4), program = word(m, job + 20); return program == 0x5AEE00 || program == 0x5B1F80; }

// Tests. TMX_MLAA_FILE=folder: the picture before and after the SPUs' smoothing, twelve times, and the two small pictures the chip draws for the other work (small1_, small2_). TMX_MLAA_PUT=file: pictures of our own (1280x720 A R G B, one after the other) go to the SPUs in place of the game's, from the 60th picture on. TMX_MLAA_LIGHT=file: the same for the picture of light (640x360)
static u32 kept, source; static bool begun; static const char* folder() { static const char* const f = getenv("TMX_MLAA_FILE"); return f; }
static void keep(u8* m, u32 at, u32 bytes, const char* name) { FILE* f = fopen((std::string(folder()) + "/" + name + std::to_string(kept) + ".bin").c_str(), "wb"); if (f) { fwrite(m + at, 1, bytes, f); fclose(f); } }
static std::vector<u8> file_of(const char* variable) { std::vector<u8> d; const char* n = getenv(variable); if (FILE* f = n ? fopen(n, "rb") : nullptr) { fseek(f, 0, SEEK_END); d.resize((size_t)ftell(f)); fseek(f, 0, SEEK_SET); d.resize(fread(d.data(), 1, d.size(), f)); fclose(f); } return d; }
static const std::vector<u8>& puts() { static const std::vector<u8> v = file_of("TMX_MLAA_PUT"); return v; }
static void begin(Ppu& c, u8* m) {                                     // 110D00(piece). The object with the pictures is told by its caller, 110E24 (r30)
    static const bool blur_only = getenv("TMX_MLAA_BLUR") != nullptr;      // tests: our pictures only while movement and blur are on, and without the smoothing
    if ((on_card || blur_only) && c.lr == 0x110F70 && smooths(m, (u32)c.r[3])) return;
    if (folder() && c.lr == 0x110F70 && !begun) {                     // the first piece of a picture
        begun = true; const u32 o = (u32)c.r[30]; static u32 n; if (!blur_only || effect) n++; constexpr u32 size = 1280 * 720 * 4; static const u32 from = getenv("TMX_MLAA_FROM") ? (u32)atoi(getenv("TMX_MLAA_FROM")) : 5u; const bool own = !puts().empty();
        if (own ? n >= (blur_only ? from : 60u) && kept < puts().size() / size : kept < 12 && n % (blur_only ? 35 : 75) == 0 && (!blur_only || effect)) { source = word(m, o + 0x30); if (own) memcpy(m + source, puts().data() + (size_t)kept * size, size); if (static const std::vector<u8> light = file_of("TMX_MLAA_LIGHT"); light.size() >= ((size_t)kept + 1) * 640 * 360 * 4) memcpy(m + word(m, o + 0xD0), light.data() + (size_t)kept * 640 * 360 * 4, 640 * 360 * 4); keep(m, o, 0x1B0, "object"); keep(m, source, size, "before"); keep(m, word(m, o + 0x98), 640 * 360 * 4, "small1_"); keep(m, word(m, o + 0xD0), 640 * 360 * 4, "small2_"); }
    }
    c.pad0 = 1; start_was(c, m);
}
static void done(Ppu& c, u8* m) { c.pad0 = 1; take_was(c, m); if ((u32)c.lr != 0x1109FC) return; begun = false; if (source) { keep(m, source, 1280 * 720 * 4, "after"); kept++; source = 0; } }      // 67ADC(which, rest): waits for the work
void start() {
    const char* e = getenv("TMX_EDGES"); on_card = !folder() && !(e && !strcmp(e, "spu")); log("edges: smoothed on the %s", on_card ? "graphics card" : "SPUs"); auto hook = [](u32 at, Fn* f, Fn*& was) { Fn*& x = g_code[(at - g_code_begin) / 4]; was = x; x = f; };
    hook(0x110D00, &begin, start_was); hook(0x110998, &scene, scene_was); hook(0x110674, &paint, paint_was); if (folder()) hook(0x67ADC, &done, take_was);
}
} }
