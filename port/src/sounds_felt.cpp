// Haptics "Full" out of the game's own effects: whatever can be heard near the player can be felt, at the same moment, with its distance and its side: every weapon, explosions, steps, hits (felt.h in the kit).
// The game plays through Sony's sound library. A sound that lies whole in memory begins in 86544 (its table of functions: 5515E0); music, speech and wind are streams with tables of their own (86D88, 873F8) and stay out.
//   86544(sound, -, round and round; how many times as fast, how loud 0 to 1, where: an angle, 0 = in front, how much of it goes to the echo) -> voice, -1 = none     869F8(sound, voice; the same four): once a picture while it plays     37D9D4(voice): over
//   a sound: +08 channels   +0C samples a second   +18 where it lies (a whole MP3)   +1C bytes
// What belongs to the player has no place in the world: its angle is exactly -2 pi. Measured in three missions (29 December 2026): own rifle 0.051 and 0.034 together, a grenade launched 0.051, thrown 0.043, reloading 0.043, own steps 0.017 every 0.4 s, own bullets where they hit 0.047; the war of the others 0.002 to 0.08
// The name of this file comes after game.cpp in the alphabet, as it must: that one sets code_ready
#include "game.h"
#include "rt.h"
#include "input.h"
#include <atomic>
#include <cmath>
namespace tmx::rt {
namespace pace { bool plays(u32 port); }
namespace {
constexpr u32 VOICES = 256; Fn *begin_was, *go_was, *over_was; const bool tell = getenv("TMX_FELT_SAY") != nullptr; std::atomic<bool> hooked;
struct Was { bool on = false; float loud = 0, angle = 0, fast = 1; } was[VOICES]; u32 rates[VOICES];                    // of the game's thread only
std::atomic<u64> own_at[VOICES], shot_at[2];                           // when a sound of the player's own began, when a player's weapon last lost a round: whoever comes second joins the two
std::atomic<u32> silent[2];                                            // shots in a row whose sound was not heard: the game's effects are turned down, and the shot is a kick as before (haptics.h)
constexpr u64 JOINS = 40000;                                            // microseconds; measured: 0.1 to 6 ms apart, either way round
bool own(float angle) { return std::fabs(angle + 6.2831853f) < 1e-3f; }
void sides(float loud, float angle, float& l, float& r) { const float s = std::sin(angle); l = loud * (1 - .8f * std::max(s, 0.f)); r = loud * (1 - .8f * std::max(-s, 0.f)); }
float strength(float loud, bool mine) { return mine && loud > .008f ? .06f + .35f * loud : loud; }      // what one does oneself is nearer than its sound is loud: a step about a third of the full strength, reloading 0.45
void begin(Ppu& c, u8* m) {
    const u32 s = (u32)c.r[3]; const bool round = c.r[5] & 255; const float fast = (float)c.f[1], loud = (float)c.f[2], angle = (float)c.f[3]; c.pad0 = 1; begin_was(c, m); const u32 v = (u32)c.r[3]; if (v >= VOICES) return; was[v].on = false; if (!input::sounds_wanted()) return;
    const u32 at = ld32(m + s + 0x18), bytes = ld32(m + s + 0x1C), rate = ld32(m + s + 0xC); if (at < 0x20000000 || at >= 0x30000000 || bytes < 64 || bytes > 0x30000000 - at || m[at] != 0xFF || (m[at + 1] & 0xE0) != 0xE0 || rate < 4000 || rate > 48000 || !(fast > .05f && fast < 20)) return;
    const u64 now = micros(); const bool mine = own(angle); u32 who = 0; if (mine) for (u32 i = 0; i < 2; i++) if (now - shot_at[i] < JOINS && pace::plays(i)) who |= 1u << i; float l, r; sides(strength(loud, mine), angle, l, r); const bool shot = who && loud > .03f; if (shot) for (u32 i = 0; i < 2; i++) if (who >> i & 1) silent[i] = 0;
    input::sound_begins_mp3((int)v, m + at, bytes, round, (float)rate, fast, l, r, shot ? 1.f : mine && !pace::plays(1) ? .4f : 0.f, shot ? who : ~0u); own_at[v] = mine && loud > .03f && !shot ? now : 0; was[v] = { true, loud, angle, fast }; rates[v] = rate;
    const u64 took = tell ? micros() - now : 0; if (tell && loud > .01f) log("felt: voice %u sound %X, %u bytes, %u Hz, fast %.2f loud %.3f angle %.3f%s%s", v, at, bytes, rate, (double)fast, (double)loud, (double)angle, round ? ", goes on" : "", shot ? ", a shot" : mine ? ", the player's" : "");
    if (took > 200) log("felt: a beginning took %llu us", (unsigned long long)took);      // tests: the game must never wait for us
}
void go(Ppu& c, u8* m) {
    const u32 v = (u32)c.r[4]; const float fast = (float)c.f[1], loud = (float)c.f[2], angle = (float)c.f[3];
    if (v < VOICES && was[v].on) if (Was& w = was[v]; std::fabs(loud - w.loud) > .1f * w.loud + .001f || std::fabs(std::remainder(angle - w.angle, 6.2831853f)) > .1f || std::fabs(fast - w.fast) > .03f * w.fast) { w.loud = loud; w.angle = angle; w.fast = fast; float l, r; sides(strength(loud, own(angle)), angle, l, r); input::sound_goes((int)v, (float)rates[v] * fast, l, r); }
    c.pad0 = 1; go_was(c, m);
}
void over(Ppu& c, u8* m) { const u32 v = (u32)c.r[3]; if (v < VOICES && std::exchange(was[v].on, false)) { own_at[v] = 0; input::sound_ends((int)v); } c.pad0 = 1; over_was(c, m); }
void (*ready_was)(); void ready() {
    if (ready_was) ready_was(); if (const char* e = getenv("TMX_FELT"); e && *e == '0') return; input::sounds_heard(.03f, .13f)      /* the war all around stays faint, a shot or an explosion close by does not */; auto put = [](u32 at, Fn*& before, Fn* now) { Fn*& f = g_code[(at - g_code_begin) / 4]; before = f; f = now; };
    put(0x86544, begin_was, begin); put(0x869F8, go_was, go); put(0x37D9D4, over_was, over); hooked = true;
}
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; return true; }();
}
// triggers.cpp: a weapon of this player has lost a round. true: its sound is felt as the shot, no other kick is needed
bool shot_felt(u32 port) {
    if (!hooked || port > 1) return false; const u64 now = micros(); shot_at[port] = now; silent[port]++; for (u32 v = 0; v < VOICES; v++) if (const u64 t = own_at[v]; t && now - t < JOINS) { own_at[v] = 0; silent[port] = 0; input::sound_mine((int)v, 1, 1u << port); if (tell) log("felt: voice %u was a shot, %llu us before", v, (unsigned long long)(now - t)); } return silent[port] < 3;
}
}
