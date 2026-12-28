// The pace of the game at any picture rate. The game counts time in thirds of a tenth of a second: 21C0A8 waits until at least one 1/30 s has passed since the last picture and gives every picture 1 to 4 of them (main object: 54 the length of one, 58 how fast time runs,
// 5C the time of the game, 68 how many, 6C and 70 their count now and before, 74 the most). Every object is handed a record with the time and the step in seconds and in whole milliseconds. So the game stands uneven steps; what it does not know is less than 1/30 s.
// With another rate than 30 a picture gets the time that has really passed, as ONE step of that length. With 30 the game's own function runs, instruction for instruction
#include "game.h"
#include "rt.h"
#include "rate.h"
#include "input.h"
#include "pads.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <string>
namespace tmx { u32 code_marks[1024]; }                                  // test builds only (work/killzone1/marks.sh): how often the marked places ran
namespace tmx::rt { bool photo_frozen(); namespace comfort { bool blur(); bool grain(); } }                               // photo_game.cpp
namespace tmx::rt {
namespace pace {
constexpr u32 kTick = 0x21C0A8; constexpr double kLongest = 4 / 30.0;      // the game's own limit: below 7.5 pictures a second it goes slower
static Fn* tick_was;                                                 // to be called with pad0 = 1, else it asks the table again and lands here
static u32 script_calls;                                              // how often the mission's script was asked, for tests
static double last, thirds; static double ms_sum; static u32 step_ms = 33;
static double seconds_now() { return (double)timebase() / 79800000; }
static float rf(u8* m, u32 a) { return (float)ldf(m + a); }
static void watch(u8* m, u32 main) {                                   // TMX_PACE=1: twice a second the time of the game and where the player stands, for comparing rates
    static const bool on = getenv("TMX_PACE") != nullptr; if (!on) return; static double next; const double now = seconds_now(); if (now < next) return; next = std::max(next + 0.5, now - 0.5);
    auto word = [&](u32 a) { return (u32)ld32(m + a); }; const u32 world = word(main + 0x78), players = world ? word(world + 0x220) : 0, body = players && (s32)word(world + 0x218) > 0 ? word(players + 0xD4) : 0;
    static const bool marks = getenv("TMX_PACE_MARKS") != nullptr; static u32 turn, before[1024], pictures; if (marks && !(++turn % 10)) { std::string x; for (u32 i = 0; i < 1024; i++) if (const u32 n = code_marks[i] - before[i]) { x += " " + std::to_string(i) + ":" + std::to_string(n); before[i] = code_marks[i]; } log("MARKS %u pictures:%s", flips_asked - pictures, x.c_str()); pictures = flips_asked; }
    log("PACE real %.3f game %.3f step %.4f x%.2f at %.3f %.3f %.3f script %u", now, rf(m, main + 0x5C), rf(m, main + 0x54), rf(m, main + 0x58), body ? rf(m, body + 0x50) : 0, body ? rf(m, body + 0x54) : 0, body ? rf(m, body + 0x58) : 0, script_calls);
}
// TMX_PACE_FILE=name: ten times a second of the GAME's time everything around the first player, to compare two rates field by field (work/killzone1/fields.py). { time (float), number of blocks }, then blocks of { name, address, bytes }: the player's place in the list, and what its words point to
static void record(u8* m, u32 main) {
    static FILE* const f = [] { const char* n = getenv("TMX_PACE_FILE"); return n ? fopen(n, "wb") : nullptr; }(); if (!f) return; static double next; const float t = rf(m, main + 0x5C); if (t < next - 1) next = 0; if (t < next) return; next = std::floor(t * 10 + 1) / 10;
    auto word = [&](u32 a) { return (u32)ld32(m + a); }; auto good = [&](u32 a, u32 n) { MEMORY_BASIC_INFORMATION x; return a >= 0x20000000 && a < 0x40000000 && !(a & 3) && VirtualQuery(m + a, &x, sizeof x) && x.State == MEM_COMMIT && (u8*)x.BaseAddress + x.RegionSize >= m + a + n; };
    const u32 world = word(main + 0x78), player = world ? word(world + 0x220) : 0; if (!good(player, 0x1E0) || (s32)word(world + 0x218) <= 0) return; std::vector<std::array<u32, 3>> b{ { 0, player, 0x1E0 } }; for (u32 o = 0; o < 0x1E0; o += 4) if (const u32 p = word(player + o); good(p, 0x800)) b.push_back({ o, p, 0x800 });
    if (const u32 body = word(player + 0xD4); good(body, 0x800)) for (u32 o = 0; o < 0x800; o += 4) if (const u32 p = word(body + o); p != body && good(p, 0x400) && b.size() < 160) b.push_back({ 0x10000 + o, p, 0x400 });
    const u32 n = (u32)b.size(); fwrite(&t, 4, 1, f); fwrite(&n, 4, 1, f); for (auto& x : b) { fwrite(x.data(), 4, 3, f); fwrite(m + x[1], 1, x[2], f); } fflush(f);
}
static void dump(u8* m) {                                              // TMX_PACE_DUMP=SECONDS:FILE, tests: once the game's memory, 20000000 to 40000000; what is not there is zero
    static double at = -1; static const char* file = nullptr; if (at == -1) { at = 0; if (const char* e = getenv("TMX_PACE_DUMP")) { at = atof(e); file = strchr(e, ':') + 1; } } if (!file || seconds() < at) return; FILE* f = fopen(file, "wb"); file = nullptr; if (!f) return;
    for (u64 a = 0x20000000; a < 0x40000000;) { MEMORY_BASIC_INFORMATION x; if (!VirtualQuery(m + a, &x, sizeof x)) break; const u64 end = std::min<u64>((u64)((u8*)x.BaseAddress + x.RegionSize - m), 0x40000000); if (x.State == MEM_COMMIT && !(x.Protect & (PAGE_NOACCESS | PAGE_GUARD))) fwrite(m + a, 1, end - a, f); else _fseeki64(f, (long long)(end - a), SEEK_CUR); a = end; }
    fclose(f); log("PACE: the memory is in the file");
}
static void hold_health(u8* m, u32 main) {                              // tests. TMX_PACE_GOD=1, to go far into a level: the first player's health goes back to the most it ever was
    static const bool on = getenv("TMX_PACE_GOD") != nullptr; if (!on) return; auto word = [&](u32 a) { return (u32)ld32(m + a); }; const u32 world = word(main + 0x78), player = world ? word(world + 0x220) : 0, body = player && (s32)word(world + 0x218) > 0 ? word(player + 0xD4) : 0; if (body < 0x20000000 || body >= 0x40000000) return;
    static u32 whose; static float most; const float h = rf(m, body + 0x1FC); if (whose != body) { whose = body; most = 0; } if (h > most && h < 1000) most = h; if (h > 0 && h < most) stf(m + body + 0x1FC, most);
}
static void put_there(u8* m, u32 main) {                                // tests. TMX_PACE_PUT=x,y,z: the first player stands there from the third second of the part on, for speed at the heaviest places (work/killzone1/heavy.sh)
    static float to[3]; static const bool on = [] { const char* e = getenv("TMX_PACE_PUT"); return e && sscanf(e, "%f,%f,%f", &to[0], &to[1], &to[2]) == 3; }(); if (!on) return; const float t = rf(m, main + 0x5C); if (t < 3 || t > 3.6f) return;
    auto word = [&](u32 a) { return (u32)ld32(m + a); }; const u32 world = word(main + 0x78), player = world ? word(world + 0x220) : 0, body = player && (s32)word(world + 0x218) > 0 ? word(player + 0xD4) : 0; if (body < 0x20000000 || body >= 0x40000000) return; for (u32 i = 0; i < 3; i++) stf(m + body + 0x50 + i * 4, to[i]);
}
static void finish(Ppu& c, u8* m, u32 main) {                         // TMX_PACE_FINISH=seconds, tests: every part of the game counts as finished after so many seconds of its own time (21758C, what follows when its script says so): the way through the whole campaign, with what lies between the parts
    static const float after = [] { const char* e = getenv("TMX_PACE_FINISH"); return e ? (float)atof(e) : 0.f; }(); static u32 of, parts; static float last; const float t = rf(m, main + 0x5C); const u32 script = (u32)ld32(m + main + 0x164);
    if (after <= 0) return; if (script != of || (last >= 0 && t < last) || (last < 0 && t < 1)) { if (!script) return; of = script; last = 0; } if (last < 0 || t < after || ld8(m + main + 0x51)) { if (last >= 0) last = t; return; } last = -1; parts++;
    const Ppu was = c; log("PACE: part number %u of this run is finished by order after %.1f seconds", parts, t); c.r[3] = main; c.r[4] = 1; call(c, m, 0x21BD14, 0x21758C); c = was;
}
static void tick(Ppu& c, u8* m) {
    const u32 main = (u32)c.r[3]; CodeState& s = code_state(); watch(m, main); record(m, main); dump(m); hold_health(m, main); put_there(m, main); finish(c, m, main);
    if (static const char* eyes = getenv("TMX_PACE_EYES"); eyes) { if (FILE* f = fopen(eyes, "w")) { fprintf(f, "%lu %llu\n", GetCurrentProcessId(), (unsigned long long)m); fclose(f); } eyes = nullptr; }      // tests: for a player outside that looks into the memory (work/killzone1/player.py)
    if (photo_frozen()) { stf(m + main + 0x54, 1e-6f); st32(m + main + 0x68, 1); st32(m + main + 0x70, (u32)ld32(m + main + 0x6C)); s.tick = false; s.part = 1e-4; step_ms = 0; last = seconds_now(); c.pad0 = 1; tick_was(c, m); return; }      // the photo mode: everything is drawn, and next to no time goes by
    if (rate_now() == 30 || ld32(m + main + 0x64) == 1) { stf(m + main + 0x54, 1 / 30.0f); c.pad0 = 1; tick_was(c, m); last = seconds_now(); s.part = 1; s.tick = true; s.number++; step_ms = 33; return; }      // the step first: the game sets it only when a session begins (2192D0), and after a higher rate our last one stands there
    double now = seconds_now(); while (now - last < 1.0 / rate_most()) { sleep_micros(100); now = seconds_now(); } const double step = std::min(now - last, kLongest); last = now;
    stf(m + main + 0x54, (float)step); st32(m + main + 0x68, 1); st32(m + main + 0x70, (u32)ld32(m + main + 0x6C)); st32(m + main + 0x6C, (u32)(s32)((double)timebase() / 79800 * 0.03));
    const double before = std::floor(thirds); thirds += step * 30; s.tick = std::floor(thirds) != before; if (s.tick) s.number++; s.part = std::min(step * 30, 1.0);
    // whole milliseconds with the rest carried on. The console has 33 for 33.33, so whatever counts in them runs 1 % slower there than what counts in seconds: kept
    const double speed = rf(m, main + 0x58), was = std::floor(ms_sum); ms_sum += step * speed * 990; step_ms = (u32)(std::floor(ms_sum) - was); if (ms_sum > 1e9) ms_sum = 0;
}
bool hook(Ppu& c, u8* m, u32 at) {                                     // patches.txt, group FPS: the step in milliseconds goes into the record
    switch (at) { case 0x21AC80: st32(m + (u32)c.r[1] + 0x1F0, step_ms); return true; case 0x21AD08: st32(m + (u32)c.r[1] + 0x210, step_ms); return true; case 0x219A80: st32(m + (u32)c.r[1] + 0x4E8, step_ms); return true; }
    return false;
}
// 29B048(now, goal; step in seconds): the colouring of the picture (red after a hit, scopes, places) goes half of the way to its goal in every picture, 16 numbers at 0 to 3C; its other three, 40 to 48, go by the time. The same way in the same time: after k of a thirtieth 1 - 0.5^k is left behind
// TMX_PACE_COLOUR=file keeps time, now and goal of every picture (work/killzone1/col.py, pulse.py, hits.py)
static Fn* colour_was;
static void colour(Ppu& c, u8* m) {
    static FILE* const file = getenv("TMX_PACE_COLOUR") ? fopen(getenv("TMX_PACE_COLOUR"), "wb") : nullptr; if (file) { const double t = seconds_now(); fwrite(&t, 8, 1, file); float x[20]; for (u32 i = 0; i < 20; i++) x[i] = rf(m, (u32)c.r[3] + i * 4); fwrite(x, 4, 20, file); for (u32 i = 0; i < 20; i++) x[i] = rf(m, (u32)c.r[4] + i * 4); fwrite(x, 4, 20, file); }
    const u32 record = (u32)c.r[3]; struct Off { u8* m; u32 at; ~Off() { if (!comfort::blur()) st32(m + at + 0x40, 0); if (!comfort::grain()) st32(m + at + 0x44, 0); } } off{ m, record };      // strength of blur and of grain (steady.cpp)
    const float k = (float)code_state().part; if (k >= 1) { c.pad0 = 1; return colour_was(c, m); } const u32 now = (u32)c.r[3]; float old[16]; for (u32 i = 0; i < 16; i++) old[i] = rf(m, now + i * 4);
    c.pad0 = 1; colour_was(c, m); const float share = 2 - 2 * std::exp2(-k); for (u32 i = 0; i < 16; i++) stf(m + now + i * 4, old[i] + (rf(m, now + i * 4) - old[i]) * share);
}
// 29B908(colours, record): the goals of the colouring. A hit sets a time at +20 (hundredths of a second) and as long as it runs the goal is red: on the console always whole pictures, so one thirtieth. Without this the red gets only 6 tenths as strong at 120
static Fn* goals_was;
static void goals(Ppu& c, u8* m) {
    const u32 at = (u32)c.r[3] + 0x20; struct Player { u32 of; float left; }; static Player all[4]; static u32 next; Player* p = nullptr; for (auto& x : all) if (x.of == at) p = &x; if (!p) { p = &all[next++ % 4]; *p = { at, 0 }; }      // one for each player: 21BA94 asks for all of them in every picture
    const float now = rf(m, at); if (code_state().part < 1 && now > 0 && now > p->left) stf(m + at, std::ceil(now * 30 - 0.001f) / 30 - 0.002f);      // a little less: 4 steps of a 120th, not 5
    c.pad0 = 1; goals_was(c, m); p->left = rf(m, at);
}
// 1FA648(view, step in seconds): the player's view for this picture, not in menus. The record of what the player wants (4B6150 of view+320) holds the stick: +18 turns the body (to the left), +88 lifts the view, each by stick * its own speed (entries 408 and 420 of the body) * step.
// The mouse adds its own way to these two, divided by the same speed and step: so the view turns by exactly that, and everything that hangs on it (body, limits, animations) stays the game's. 0.05 degrees for one count, times the player's option; through a scope so much less that the picture goes as far under the hand as without one
// The players stand in a row of the world: +218 how many, +220 the first, 1E0 bytes each. Bots stand there too, but only people have a profile (+80)
static bool there(u32 a) { return a >= 0x20000000 && a < 0x2CDF0000 && !(a & 3); }
u32 player_of(const u8* m, u32 port) {
    const u32 main = (u32)ld32(m + 0x828734), world = there(main) ? (u32)ld32(m + main + 0x78) : 0; if (!there(world)) return 0; const u32 many = std::min<u32>((u32)ld32(m + world + 0x218), 16), first = (u32)ld32(m + world + 0x220); if (!there(first)) return 0;
    for (u32 i = 0; i < many; i++) if (const u32 p = first + i * 0x1E0; there(p) && there((u32)ld32(m + p + 0x80)) && !port--) return p; return 0;
}
// What the game's own page Controls says stands in a record of its own: profile (player +80), +10, 0 (never at a fixed distance: with two players it lies elsewhere; the copy at +18 of the profile does not follow the page). In it +F4 walk, strafe, look up, turn (64 and 65 the left stick, 66 and 67 the right one, negative: turned round; "Left Handed" exchanges them), +108 sprint, fire, second fire, action, +118 select weapon, grenade, heat vision, reload, crouch, zoom (4 triangle, 5 circle, 6 cross, 7 square, 8 L1, 9 R1, A L2, B R2, E L3, F R3)
u32 controls(const u8* m, u32 player) { const u32 profile = (u32)ld32(m + player + 0x80), cell = there(profile) ? (u32)ld32(m + profile + 0x10) : 0, set = there(cell) ? (u32)ld32(m + cell) : 0; return there(set) ? set : 0; }
// What the first two players want now, for walk.cpp: how far to the side (-1 to 1, the sine of the way), the zoom of the view, how many weapons they carry (number 0 of the list is none of them), the button that changes them, the one that zooms, and whether they walk with the right stick
struct Wish { std::atomic<u32> body; std::atomic<float> side, zoom; std::atomic<int> weapons, change, zooms; std::atomic<bool> right; std::atomic<u64> at; std::atomic<int> step; std::atomic<int> jobs[10]; }; Wish wishes[2];      // step: so many weapons further (walk.cpp), in the order of the list, back below 0. jobs: the buttons of +108 to +12C, in that order
float open_angle[2];                                                 // how many degrees up and down the camera of each player would see without a zoom (steady.cpp): the game divides that angle by the zoom of the body (+430)
static Fn* look_was; std::atomic<u32> pictures_made; struct Seen { std::atomic<u64> at; std::atomic<u32> picture; void now() { at = micros(); picture = pictures_made.load(); } }; static Seen looked, looked_two;      // when the view of the first and of the second player was last made, and at which picture (wide.cpp counts them)
static u32 of_object(Ppu& c, u8* m, u32 object, u32 way, u32 site) { c.r[3] = object; call(c, m, site, (u32)ld32(m + (u32)ld32(m + (u32)ld32(m + object) + way)) & ~3u); return (u32)c.r[3]; }
static struct { u32 at, ours, was; } lent; static struct { float asked, from, rest; } owed;                             // the mounted machine gun reads the turn after this function: it stays there until the next picture. The gun turns by its own step, which is that of another picture: what it turned too little or too much comes with the next one (owed)
static void look(Ppu& c, u8* m) {
    u32 turned = 0, turn = 0; bool gun = false;
    const u32 view = (u32)c.r[3], main = (u32)ld32(m + 0x828734), world = main ? (u32)ld32(m + main + 0x78) : 0, player = world && (s32)ld32(m + world + 0x218) > 0 ? (u32)ld32(m + world + 0x220) : 0;
    if (world && (s32)ld32(m + world + 0x218) > 1) if (const u32 two = player_of(m, 1); two && view == (u32)ld32(m + two + 0xD8)) looked_two.now();
    for (u32 i = 0; i < 2; i++) if (const u32 p = player_of(m, i); p && view == (u32)ld32(m + p + 0xD8) && ld32(m + view + 0x324)) { const u32 of = (u32)ld32(m + view + 0x31C); const Ppu was = c; const u32 w = of_object(c, m, (u32)ld32(m + (u32)ld32(m + view + 0x32C)), 92, 0x4B6184); c = was; wishes[i].side = rf(m, w + 0x10); wishes[i].zoom = rf(m, of + 0x430); wishes[i].weapons = (int)ld32(m + of + 0x194); wishes[i].body = of; const u32 set = controls(m, p); wishes[i].change = set ? (int)ld32(m + set + 0x118) : -1; wishes[i].zooms = set ? (int)ld32(m + set + 0x12C) : -1; const int side = set ? (int)ld32(m + set + 0xF8) : 0; wishes[i].right = side == 0x67 || side == -0x67; const bool stood = micros() - wishes[i].at > 200000; wishes[i].at = micros(); for (u32 k = 0; k < 10; k++) wishes[i].jobs[k] = set ? (int)ld32(m + set + 0x108 + k * 4) : -1;
        // The weapon that is wanted: a place in the list, here in +34; the game takes it from there right after this and changes once, however far away it is. Its own button only knows the next one: two presses for the one before showed the weapon between them and rocked the view twice (issue 5, 28 December 2026). One that was pressed just before a pause is dropped
        if (const int by = stood ? wishes[i].step.exchange(0) * 0 : wishes[i].step.exchange(0), n = wishes[i].weapons - 1, now_ = (int)ld32(m + w + 0x34); by && n > 1 && now_ > 0 && now_ <= n && !ld32(m + of + 0x45C)) st32(m + w + 0x34, (u32)(1 + ((now_ - 1 + by) % n + n) % n)); }
    if (player && view == (u32)ld32(m + player + 0xD8)) {
        if (lent.at) { if ((u32)ld32(m + lent.at) == lent.ours) st32(m + lent.at, lent.was); lent.at = 0; }
        looked.now(); const double step = c.f[1]; const u32 body = (u32)ld32(m + view + 0x31C), wants = ld32(m + view + 0x324) ? (u32)ld32(m + (u32)ld32(m + view + 0x32C)) : 0;
        constexpr double k = 0.05 * 3.14159265358979 / 180; const bool mounted = body && ld32(m + body + 0x45C); if (!mounted) owed = {};
        if (owed.asked) { const float missing = owed.asked - (float)std::remainder(rf(m, body + 0x6C) - owed.from, 6.283185307179586); owed.rest = (owed.asked > 0 ? missing : -missing) < 0.9f * std::fabs(owed.asked) && std::fabs(missing) > 1e-5f ? missing : 0; owed.asked = 0; }      // next to nothing was turned: it stands at the end of its way
        float right = 0, down = 0; const bool moved = body && wants && step > 0 && pads_mouse(0, right, down); if (!moved) right = down = 0; else if (const float by = rf(m, body + 0x430), all = open_angle[0]; by > 1.001f && all > 1) { constexpr double half = 3.14159265358979 / 360; const float s = input::mouse_zoomed((float)(std::tan(all / by * half) / std::tan(all * half))); right *= s; down *= s; }      // the stick is slowed by the game itself, 408 and 420 are divided by the zoom
        if (body && wants && step > 0 && (moved || owed.rest)) {
            // The gun: 55 degrees in one picture at most, past half a circle the game takes the other end of its way
            if (mounted) { right = std::clamp(right - (float)(owed.rest / k), -1100.f, 1100.f); owed = { 0, 0, 0 }; } const u64 r3 = c.r[3], lr = c.lr; const double f1 = c.f[1]; const u32 stick = of_object(c, m, wants, 92, 0x4B6184); of_object(c, m, body, 408, 0x1FAC90); const double across = c.f[1]; of_object(c, m, body, 420, 0x1FA764); const double up = c.f[1]; c.r[3] = r3; c.lr = lr; c.f[1] = f1;
            gun = ld32(m + body + 0x45C) != 0; turned = stick; turn = (u32)ld32(m + stick + 0x18); if (gun && !(turn & 0x7FFFFFFF) && across > 0) owed = { (float)(-right * k), rf(m, body + 0x6C), 0 }; if (across > 0) stf(m + stick + 0x18, ldf(m + stick + 0x18) - right * k / (across * step)); if (up > 0) stf(m + stick + 0x88, ldf(m + stick + 0x88) - down * k / (up * step));
        }
    }
    if (static const bool tell = getenv("TMX_PACE_TELL") != nullptr; tell && player && view == (u32)ld32(m + player + 0xD8)) if (const u32 body = (u32)ld32(m + view + 0x31C); body) if (static u64 told; micros() - told > (getenv("TMX_PACE_FAST") ? 20000 : 250000)) { told = micros(); if (static const bool more = getenv("TMX_PACE_WANTS") != nullptr; more) { const Ppu was = c; const u32 w = of_object(c, m, (u32)ld32(m + (u32)ld32(m + view + 0x32C)), 92, 0x4B6184); c = was; std::string t; char b[40]; for (u32 o = 0; o < 0xA0; o += 4) if (ld32(m + w + o)) { snprintf(b, sizeof b, " %X:%.4g/%X", o, ldf(m + w + o), (u32)ld32(m + w + o)); t += b; } log("WANTS%s | change %X %X right %d weapons %d in hand %d", t.c_str(), (u32)wishes[0].change, (u32)wishes[1].change, (int)wishes[0].right, (int)ld32(m + body + 0x194), (int)ld32(m + body + 0x1AC)); } { const Ppu was = c; of_object(c, m, body, 408, 0x1FAC90); const double across = c.f[1]; of_object(c, m, body, 420, 0x1FA764); const double up = c.f[1]; c = was; c.r[3] = view; c.lr = 0x1FEB34; g_code[(0x1F6E68 - g_code_begin) / 4](c, m); const u32 arm = (u32)c.r[3], kind = arm ? (u32)ld32(m + arm + 8) : 0; c = was; static float z[3]; if (static const bool as = [] { const char* e = getenv("TMX_PACE_ZOOM"); return e && sscanf(e, "%f,%f,%f", &z[0], &z[1], &z[2]) == 3; }(); as && kind) for (u32 i = 0; i < 3; i++) stf(m + kind + 380 + i * 4, z[i]);      /* tests: the zoom of another weapon */
        const u32 cam = (u32)ld32(m + view + 0x3C); log("SEEN zoom %.4f camera %.4f degrees, the stick's speed %.4f %.4f, weapon %X zooms %.2f to %.2f in %.2f", rf(m, body + 0x430), cam ? rf(m, cam + 0x70) : 0, across, up, kind, kind ? rf(m, kind + 380) : 0, kind ? rf(m, kind + 384) : 0, kind ? rf(m, kind + 388) : 0); } log("LOOK mounted %X state %X gun %.4f yaw %.4f pitch %.4f view %.4f at %.2f %.2f %.2f", (u32)ld32(m + body + 0x45C), (u32)ld32(m + body + 0x438), ld32(m + body + 0x45C) ? rf(m, (u32)ld32(m + body + 0x45C) + 0x6C) : 0, rf(m, body + 0x6C), rf(m, view + 0x14C), rf(m, view + 0x148), rf(m, body + 0x50), rf(m, body + 0x54), rf(m, body + 0x58)); }
    c.pad0 = 1; look_was(c, m); if (turned && gun) lent = { turned + 0x18, (u32)ld32(m + turned + 0x18), turn }; else if (turned) st32(m + turned + 0x18, turn);      // it is not made anew for every picture
}
// This player walks and looks round now. A fifth of a second without a view is a menu only when pictures were made meanwhile: a hitch makes none, and until 28 December 2026 it counted as a menu (a moved button that was held went dead)
bool plays(u32 port) { const Seen& s = port ? looked_two : looked; const u64 at = s.at, gone = micros() - at; return at && (gone < 200000 || (gone < 3000000 && pictures_made - s.picture < 4)); }
bool just_now() { const u64 at = looked.at; return at && micros() - at < 200000; }      // for the pause that comes by itself: in a hitch it rather does not come than fall into the film behind it
u32 where(u32 port) { return plays(0) || (port == 1 && plays(1)) ? input::IN_AIM : input::IN_MENU; }      // what the keys, the mouse and the buttons do. The second player also plays while the first one's view stands still
// The scripts of the missions and of the kinds of game (Lua: OnUpdate, called at 21ADCC and 21ADE8) count their time in calls: "Timer = Timer + 1", at 180 the next speech, at 2500 the next attack. The console calls them once a picture, 30 times a second.
// So at any other rate they get only the pictures in which a thirtieth of a second has passed. TMX_NO_SCRIPT_PACE=1: as it was, tests
// And they fetch their messages in that call ("the wire is open", "area reached"), from a box at [main+B4] (+8 how many, +C room for, +10 the messages) that the loop empties in every picture right behind the scripts (21AE70). In a picture without scripts the messages are taken
// out before, and laid back in front of the new ones when the box is asked next, 186568 in the next picture: every message is seen exactly once.
struct Box { u32 at, script, many, room, list; u64 time; } kept; u32 kept_many, kept_twice; Fn *script_was, *box_was;
// TMX_PACE_CALL=SECONDS:NAME, tests: once, so many seconds into a part, this function of its script runs, the way OnUpdate does (InitializeISAHMG puts the first mission's machine gun there)
void order(Ppu& c, u8* m) {
    static const char* const e = getenv("TMX_PACE_CALL"); static const char* const name = e && strchr(e, ':') ? strchr(e, ':') + 1 : nullptr; static bool done; if (!name || done || rf(m, (u32)c.r[31] + 0x5C) < atof(e)) return; done = true;
    const Ppu was = c; const u32 at = ((u32)c.r[1] - 0x400) & ~15u; strcpy((char*)m + at, name); c.r[1] = at - 0x100; st64(m + (u32)c.r[1], was.r[1]); c.r[4] = at; c.pad0 = 1; script_was(c, m); c = was; log("PACE: the script's %s ran", name);
}
void script(Ppu& c, u8* m) {
    if (const u32 from = (u32)c.lr; from == 0x21ADCC || from == 0x21ADE8) {
        static const bool off = getenv("TMX_NO_SCRIPT_PACE") != nullptr; if (photo_frozen() || (!off && rate_now() != 30 && !code_state().tick)) {
            const u32 main = (u32)c.r[31], q = (u32)ld32(m + main + 0xB4); if (q) if (const u32 n = (u32)ld32(m + q + 8)) { kept = { q, (u32)ld32(m + main + 0x164), n, (u32)ld32(m + q + 0xC), (u32)ld32(m + q + 0x10), micros() }; kept_many += n; for (u32 o : { 8, 0xC, 0x10 }) st32(m + q + o, 0); }
            return; }
        if (from == 0x21ADE8) { script_calls++; order(c, m); } }
    c.pad0 = 1; script_was(c, m);
}
void box(Ppu& c, u8* m) {
    const u32 q = (u32)c.r[3], main = (u32)c.r[31]; if (kept.many && kept.at == q && kept.script == (u32)ld32(m + main + 0x164) && micros() - kept.time < 1000000) {
        const u32 n = (u32)ld32(m + q + 8), list = (u32)ld32(m + q + 0x10); const auto ask = [&](u32 f, u64 a, u64 b) { const Ppu was = c; c.r[3] = a; c.r[4] = b; c.lr = 0x186764; g_code[(f - g_code_begin) / 4](c, m); const u32 r = (u32)c.r[3]; c = was; return r; };
        if (n) { kept_twice++; if (kept.many + n > kept.room) { kept.room = kept.many + n + 2; kept.list = ask(0x633B8, kept.list, kept.room * 4); } for (u32 i = 0; i < n; i++) st32(m + kept.list + (kept.many + i) * 4, (u32)ld32(m + list + i * 4)); }
        if (list) ask(0x63190, list, 0); st32(m + q + 8, kept.many + n); st32(m + q + 0xC, kept.room); st32(m + q + 0x10, kept.list); }
    kept.many = 0; c.pad0 = 1; box_was(c, m);
}
void start() { { Fn*& f = g_code[(0x69A3C - g_code_begin) / 4]; script_was = f; f = script; Fn*& b = g_code[(0x186568 - g_code_begin) / 4]; box_was = b; b = box; }
    if (getenv("TMX_NO_MLAA")) code_state().on[TEST] = 1; Fn*& f = g_code[(kTick - g_code_begin) / 4]; tick_was = f; f = tick; Fn*& g = g_code[(0x29B048 - g_code_begin) / 4]; colour_was = g; g = colour; Fn*& h = g_code[(0x29B908 - g_code_begin) / 4]; goals_was = h; h = goals; Fn*& l = g_code[(0x1FA648 - g_code_begin) / 4]; look_was = l; l = look; }
void rate(u32 fps) { code_state().on[FPS] = fps != 30; }
}
}
