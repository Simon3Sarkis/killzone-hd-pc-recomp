// What a DualSense's triggers feel like (input_triggers.h). The game fires with R1 and has no feeling of its own for triggers; a player who puts the fire button on R2, on the game's own page of the controls or on ours, feels the weapon in the hands there.
// Everything comes from the game's own numbers. A player (pace.cpp, player_of): +80 profile, +D4 body. The profile holds a button for each action (+30 fire, +34 second fire, +40 grenade, +50 zoom). The body: +194 how many weapons,
// +19C a list of them, +1AC the one in the hands, +20C life. A weapon: +10 how many ways of firing, +18 a list of them; one of these: +8 its description, +180 rounds in it. The description: +40 the kind (7: a blow), +5C shots at once, +65 one shot a pull, +68 shots a second, +6C shares the rounds of the first, +1A0 a projectile.
#include "game.h"
#include "haptics.h"
#include "input.h"
#include "rt.h"
namespace tmx::rt { bool shot_felt(u32 port);                              // sounds_felt.cpp
namespace pace { bool plays(u32 port); u32 player_of(const u8* m, u32 port); u32 controls(const u8* m, u32 player); }
namespace {
using input::Feel; bool sane(u32 a) { return a >= 0x20000000 && a < 0x2CDF0000 && !(a & 3); }
input::Input button(u32 id) {                                         // the game's number of a button
    static constexpr input::Input k[16] = { input::RIGHT, input::LEFT, input::UP, input::DOWN, input::TRIANGLE, input::CIRCLE, input::CROSS, input::SQUARE, input::L1, input::R1, input::L2, input::R2, input::SELECT, input::START, input::L3, input::R3 }; return id < 16 ? k[id] : input::INPUTS;
}
Feel of_weapon(const u8* m, u32 way, u32 first) {
    const u32 text = ld32(m + way + 8); if (!sane(text)) return {}; const bool shares = m[text + 0x6C] && sane(first); if ((s32)ld32(m + (shares ? first : way) + 0x180) <= 0) return {};      // nothing in it: the trigger goes loose
    const float rate = ldf(m + text + 0x68); const u32 kind = ld32(m + text + 0x40), shots = ld32(m + text + 0x5C); const bool flies = ld32(m + text + 0x1A0) != 0, single = m[text + 0x65] != 0;
    if (kind == 7) return { Feel::SHOT, 3, 5, 3, 0, true }; if (flies) return kind == 5 ? Feel{ Feel::PEDAL, 1, 0, 4, 0 } : Feel{ Feel::SHOT, 3, 7, 8, 0, true };      // a blow; a grenade that is thrown; a rocket or a launched grenade
    if (!single) return { Feel::BUZZ, 2, 0, (u8)(rate >= 12 ? 4 : 5), (u8)std::clamp(rate > 0 ? rate : 10.0f, 4.0f, 30.0f), true };      // keeps firing: a kick for every shot
    return shots > 1 ? Feel{ Feel::SHOT, 3, 6, 8, 0, true } : rate <= 1.5f ? Feel{ Feel::SHOT, 4, 6, 7, 0, true } : Feel{ Feel::SHOT, 3, 5, 5, 0, true };      // shotgun; sniper rifle and bursts; pistol
}
void put(input::Feels& o, u32 id, const Feel& f) { const input::Input i = button(id); if (i == input::L2) o.left = f; else if (i == input::R2) o.right = f; else if (i < 16) o.other[i] = f; }
void triggers(u32 port, input::Feels& o) {
    const u8* m = g; if (port > 1 || !pace::plays(port)) return;
    const u32 player = pace::player_of(m, port); if (!player) return; const u32 keys = pace::controls(m, player), body = ld32(m + player + 0xD4); if (!sane(keys) || !sane(body) || !(ldf(m + body + 0x20C) > 0)) return;
    const u32 many = ld32(m + body + 0x194), list = ld32(m + body + 0x19C), in_hand = ld32(m + body + 0x1AC); if (many > 16 || !sane(list)) return;
    const auto ways = [&](u32 k, u32& n) { n = 0; const u32 w = k < many ? (u32)ld32(m + list + k * 4) : 0; if (!sane(w)) return 0u; const u32 l = ld32(m + w + 0x18); n = ld32(m + w + 0x10); if (n > 8 || !sane(l)) n = 0; return n ? l : 0u; };
    u32 n; if (const u32 l = ways(in_hand, n)) { const u32 first = ld32(m + l); if (sane(first)) put(o, ld32(m + keys + 0x10C), of_weapon(m, first, 0)); if (n > 1) if (const u32 second = ld32(m + l + 4); sane(second)) put(o, ld32(m + keys + 0x110), of_weapon(m, second, first)); }
    for (u32 k = 0; k < many; k++) if (const u32 l = ways(k, n)) if (const u32 way = ld32(m + l); sane(way) && sane(ld32(m + way + 8)) && ld32(m + (u32)ld32(m + way + 8) + 0x14) == 13) { put(o, ld32(m + keys + 0x11C), (s32)ld32(m + way + 0x180) > 0 ? Feel{ Feel::PEDAL, 1, 0, 4, 0 } : Feel{}); break; }      // 13: the hand grenades
}
// Real haptics (haptics.h), the row on "Full": everything that sounds near the player (sounds_felt.cpp), and from here which of it is an own shot, and the blows the player takes. Out of the same numbers: a shot is a round less in the same weapon (a reload throws all of them away at once and makes them more, another weapon begins anew), a hit is less life (body +1FC). The game's own vibration goes on beside it
void happens(u32 port, input::Happens& out) {
    struct Was { u32 way[2]{}; s32 rounds[2]{}; u32 body = 0; float life = 0; input::Happens all; }; static Was was[2]; out = {}; if (port > 1) return; Was& w = was[port]; const auto forget = [&] { w.way[0] = w.way[1] = w.body = 0; }; out = w.all;
    const u8* m = g; const u32 player = pace::plays(port) ? pace::player_of(m, port) : 0, body = player ? (u32)ld32(m + player + 0xD4) : 0; if (!sane(body)) return forget();
    const float life = ldf(m + body + 0x1FC); if (body == w.body && life < w.life - .5f && w.life < 10000) { w.all.blows++; w.all.blow = std::clamp((w.life - std::max(life, 0.f)) / 30, .25f, 1.f); } w.body = body; w.life = life;
    const u32 many = ld32(m + body + 0x194), list = ld32(m + body + 0x19C), k = ld32(m + body + 0x1AC), gun = many <= 16 && k < many && sane(list) ? (u32)ld32(m + list + k * 4) : 0, ways = sane(gun) ? (u32)ld32(m + gun + 0x18) : 0; if (!sane(ways)) { w.way[0] = w.way[1] = 0; out = w.all; return; }
    for (u32 i = 0; i < 2; i++) {
        const u32 way = i < (u32)ld32(m + gun + 0x10) ? (u32)ld32(m + ways + i * 4) : 0, text = sane(way) ? (u32)ld32(m + way + 8) : 0; if (!sane(text) || (i && m[text + 0x6C])) { w.way[i] = 0; continue; }      // the second one shares the rounds of the first: counted there
        const s32 rounds = (s32)ld32(m + way + 0x180); if (static const bool tell = getenv("TMX_SHOTS_TELL") != nullptr; tell && port == 0 && way == w.way[i] && rounds != w.rounds[i]) log("test: haptics: rounds of way %u: %d, now %d", i, w.rounds[i], rounds);
        const s32 gone = way == w.way[i] ? w.rounds[i] - rounds : 0; if ((gone == 1 || (gone > 1 && gone <= 3 && rounds > 0)) && !shot_felt(port)) (ld32(m + text + 0x1A0) || ld32(m + text + 0x5C) > 1 || ldf(m + text + 0x68) <= 1.5f ? w.all.heavy : w.all.shots) += 1; w.way[i] = way; w.rounds[i] = rounds;
    }
    if (static const bool tell = getenv("TMX_SHOTS_TELL") != nullptr; tell && port == 0) { static u32 told; if (const u32 n = w.all.shots + w.all.heavy * 1000 + w.all.blows * 1000000; n != told) { told = n; log("test: haptics: shots %u, heavy %u, blows %u (%.2f), life %.0f, rounds %d", w.all.shots, w.all.heavy, w.all.blows, w.all.blow, life, w.rounds[0]); } }
    out = w.all;
}
[[maybe_unused]] const bool on = [] { game.triggers = triggers; game.happens = happens; return true; }();
}
}
