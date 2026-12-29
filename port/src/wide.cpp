// Pictures wider than 16:9 and a free field of view (settings.ini: [picture] aspect, fov, fov_weapon, hud, hud_size, crosshair_size).
//   Every view of the world has a camera (its owner: +3C, or +C in scenes) with two numbers: +74 is width / height (1.7778, with two players 3.5556), +70 the angle up and down in degrees. Matrix, what is left out at the sides and places on the screen are all made from there.
//   Four places set them, each time a picture is made: 1FD970 for a player, 1CD3F8, 1CE678 and 2114F0 for scenes. All of them have the picture's shape in a register while they ask 20E144 how many play. So there the shape is made wider, and nothing else is touched: the angle up and down stays, more is seen at the sides.
//   A player's angle does not depend on the shape; in scenes the game divides 75 (at 82872C, degrees) by it, which is put right afterwards. The kit then stretches the game's picture to the wanted shape and draws what is flat narrower (game.flat). With 16:9 and fov 1 nothing at all is changed.
#include "game.h"
#include "upscale.h"
#include "hdr.h"
#include "colour.h"
#include "gpu.h"
#include "input.h"
#include "rt.h"
#include <algorithm>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <span>
#include <string>
namespace tmx::rt {
namespace pace { u32 where(u32); bool plays(u32 port); extern std::atomic<u32> pictures_made; }
namespace comfort { bool set(const std::string& name, const std::string& value); } namespace walk { bool set(const std::string& value); bool zoom(const std::string& value); bool sprint(const std::string& value); } namespace ps2 { bool set(const std::string& value); }
extern std::atomic<float> picture_shape, window_shape;                 // surfaces.cpp, width / height: what it makes of the game's picture (0: as it comes), and the window it shows it in
namespace {
constexpr float k169 = 16 / 9.f; constexpr u32 kAngle = 0x82872C, kWeapon = 0x1F7EB8;
struct Asked { float shape = k169, more = 1, weapon = 0; bool edges = true; };    // shape 0: as the window. weapon 0: as wide as the view
std::mutex asking; Asked asked; std::atomic<bool> edges; std::atomic<float> squeeze{ 1 }, across{ 1 }, more{ 1 }, hud_size{ 1 }, cross_size{ 1 }; std::atomic<bool> cross_still{ false }; std::atomic<u32> flips; u32 film_at = ~0u - 9; Fn *players_was, *scene_was, *third_was;
bool understand(Asked& a, const std::string& name, const std::string& v) {
    if (name == "fov") { char* e; float x = strtof(v.c_str(), &e); if (e == v.c_str() || !(x >= 0.5f && x <= 2)) return false; a.more = x; return true; }
    if (name == "fov_weapon") { if (v == "auto") { a.weapon = 0; return true; } char* e; float x = strtof(v.c_str(), &e); if (e == v.c_str() || !(x >= 0.5f && x <= 2)) return false; a.weapon = x; return true; }
    if (name == "crosshair_shake") { if (v != "0" && v != "1") return false; cross_still = v == "0"; return true; }
    if (name == "hud_size" || name == "crosshair_size") { char* e; float x = strtof(v.c_str(), &e); if (e == v.c_str() || !(x >= 0.25f && x <= 2)) return false; (name == "hud_size" ? hud_size : cross_size) = x; return true; }
    if (name == "hud") { if (v != "centre" && v != "edges") return false; a.edges = v == "edges"; return true; }
    if (name != "aspect") return false; if (v == "auto") { a.shape = 0; return true; } float x = 0, y = 0; if (sscanf(v.c_str(), "%f:%f", &x, &y) != 2 || !(x > 0 && y > 0)) return false; a.shape = std::clamp(x / y, 4 / 3.f, 5.f); return true;
}
float wider(float degrees, float k) { return (float)(std::atan(std::tan(degrees * 0.008726646259971648) * k) * 114.59155902616465); }
void players(Ppu& c, u8* m) {
    const float k = across; const u32 from = (u32)c.lr; if (k != 1) { if (from == 0x1FDA14) c.f[28] = (float)(c.f[28] * k); else if (from == 0x1CD4C4 || from == 0x2115A8) c.f[29] = (float)(c.f[29] * k); else if (from == 0x1CE8BC) c.f[30] = (float)(c.f[30] * k); }
    c.pad0 = 1; players_was(c, m);
}
void upright(u8* m, u32 owner) {                                      // scenes: the angle was divided by the wide shape
    const float k = across; const u32 cam = owner ? ld32(m + owner + 0xC) : 0; if (k == 1 || !cam) return; const double shape = ldf(m + cam + 0x74), angle = ldf(m + cam + 0x70), all = ldf(m + kAngle); if (shape > 0 && std::abs(shape * angle / all - 1) < 1e-4) stf(m + cam + 0x70, wider((float)(75 * k / shape), k < 1 ? 1 / k : 1));
}
void scene(Ppu& c, u8* m) { const u32 o = (u32)c.r[3]; c.pad0 = 1; scene_was(c, m); upright(m, o); }
void third(Ppu& c, u8* m) { const u32 o = (u32)c.r[3]; c.pad0 = 1; third_was(c, m); upright(m, o); }
bool sheet_of(const gpu::State& s) { const auto con = [&](u32 row, u32 n) { return std::bit_cast<float>(s.constants[row][n]); }; return con(256, 0) > 0 && !s.constants[256][1] && !s.constants[256][3] && con(259, 0) == -1 && con(259, 1) == 1 && con(259, 3) == 1; }
void corners(const gpu::State& s, std::span<const u32> words, bool letters, float& x0, float& x1, float& y0, float& y1) {
    const auto con = [&](u32 row, u32 n) { return std::bit_cast<float>(s.constants[row][n]); };
    const float whole = 2 / con(256, 0); x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; if (s.memory && words.empty() && (s(0x1740) & 0xF) == 2) {      // the place of its first four corners, in parts of the picture
        const u32 at = s(0x1680), step = s(0x1740) >> 8 & 0xFF; if (const u8* v = step ? s.memory->at(at >> 31 ? gpu::MAIN : gpu::LOCAL, (at & 0x7FFFFFFF) + s(0x1738), 3 * step + 8) : nullptr) for (u32 i = 0; i < 4; i++) {
            const float x = std::bit_cast<float>((u32)ld32(v + i * step)), y = std::bit_cast<float>((u32)ld32(v + i * step + 4)), a = letters ? (con(466, 0) + x * con(464, 0)) / whole : (x * con(260, 0) + y * con(261, 0) + con(263, 0)) / whole, b = letters ? (con(466, 1) + y * con(464, 0)) * -con(257, 1) / 2 : (x * con(260, 1) + y * con(261, 1) + con(263, 1)) * -con(257, 1) / 2; x0 = std::min(x0, a); x1 = std::max(x1, a); y0 = std::min(y0, b); y1 = std::max(y1, b); } }
}
// Signs. (Tests: TMX_FLAT_TELL=SECOND: every kind of draw without a depth test in some seconds from then on, once)
gpu::Flat place(const gpu::State& s, u32 primitive, std::span<const u32> words, float* at4) {
    static const double tell = getenv("TMX_FLAT_TELL") ? atof(getenv("TMX_FLAT_TELL")) : 0; if (tell && seconds() > tell && seconds() < tell + 3) {
        static std::map<std::string, int> seen; static int told; std::string k; char b[200]; auto add = [&](const char* f, auto... a) { snprintf(b, sizeof b, f, a...); k += b; };
        add("prim %u target %ux%u depth %u blend %u inline %zu tex %X %ux%u fp %X attr", primitive, s(0x200) >> 16, s(0x204) >> 16, s(0xA74), s(0x310), words.size(), s(0x1A04), s(0x1A18) >> 16, s(0x1A18) & 0xFFFF, s(0x8E4)); for (u32 a = 0; a < 16; a++) if (s(0x1740 + a * 4) >> 4 & 15) add(" %u:%X", a, s(0x1740 + a * 4) & 0xFFFF);
        add(" dfunc %X write %X cull %X", s(0xA6C), s(0xA70), s(0x183C)); if (!seen[k]++ && told++ < 400) { std::string c; if (const u32 f0 = s(0x1740); s.memory && words.empty()) if (const u8* v = s.memory->at(s(0x1680) >> 31 ? gpu::MAIN : gpu::LOCAL, (s(0x1680) & 0x7FFFFFFF) + s(0x1738), 80 * (f0 >> 8 & 0xFF) + 16)) for (u32 i = 0; i < ((s(0x8E4) & 0xFFFF) == 0x8081 ? 72u : 4u); i++) { const u8* q = v + i * (f0 >> 8 & 0xFF); snprintf(b, sizeof b, " (%.4g %.4g %.4g %.4g)", std::bit_cast<float>((u32)ld32(q)), std::bit_cast<float>((u32)ld32(q + 4)), std::bit_cast<float>((u32)ld32(q + 8)), std::bit_cast<float>((u32)ld32(q + 12))); c += b; }
            for (size_t i = 0; i < words.size() && i < 24; i++) { snprintf(b, sizeof b, " %.4g", std::bit_cast<float>(words[i])); c += b; } c += " |"; for (u32 r = 0; r < 468 && c.size() < 700; r++) if (s.constants[r][0] | s.constants[r][1] | s.constants[r][3]) { snprintf(b, sizeof b, " %u: %.4g %.4g %.4g %.4g", r, std::bit_cast<float>(s.constants[r][0]), std::bit_cast<float>(s.constants[r][1]), std::bit_cast<float>(s.constants[r][2]), std::bit_cast<float>(s.constants[r][3])); c += b; } log("flat? %s%s", k.c_str(), c.c_str()); } }
    const float k = squeeze.load(std::memory_order_relaxed); if (k >= 1 || s(0x200) >> 16 != 1280 || s(0x204) >> 16 != 720) return {};
    const auto con = [&](u32 row, u32 n) { return std::bit_cast<float>(s.constants[row][n]); }; const u32 kind = s(0x1A04), tw = s(0x1A18) >> 16, th = s(0x1A18) & 0xFFFF; const gpu::Flat middle{ k, (1 - k) / 2 };
    const bool target = (kind >> 8 & 0xFFF) == 0x1A5 && ((tw == 1280 && th == 720) || (tw == 640 && th == 360)), sheet = con(256, 0) > 0 && !s.constants[256][1] && !s.constants[256][3] && con(259, 0) == -1 && con(259, 1) == 1 && con(259, 3) == 1;      // target: a picture that was painted here, it has the wide shape already
    if (sheet && target) return {}; const bool film = sheet && (kind >> 8 & 0xFFF) == 0x1A5 && tw == 2048 && th == 1024; const u32 now = flips.load(std::memory_order_relaxed);
    const bool letters = (kind >> 8 & 0xFFF) == 0x1A1;                 // text: its place is in 466, its size in 464
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; if (sheet) corners(s, words, letters, x0, x1, y0, y1);
    if (at4) at4[0] = x0, at4[1] = x1, at4[2] = y0, at4[3] = y1;
    const bool known = x0 > -0.2f && x1 < 1.2f && x1 > x0; const bool full = known && x0 <= 0.01f && x1 >= 0.99f;
    if (film && full) { film_at = now; return { k, (1 - k) / 2, true }; } if (now - film_at <= 2) return middle;      // behind the menus a film runs: then the whole page keeps the shape of the console, the people on it too
    if (!sheet) return {}; if (!known) return middle; if (full || (y0 <= 0.01f && y1 >= 0.99f)) return {};      // the second: strips from top to bottom that cover the picture together
    if (edges && y0 > 0.8f && pace::where(0) == input::IN_AIM) return { k, 0, false, 1 - k };                  // the line at the bottom: life at the left, ammunition at the right, painted in one draw
    if (primitive == 5) return middle;                                 // many corners in one draw, and only the first are known
    if (x0 <= 0.004f && x1 > 0.02f) return { ((1 - k) / 2 + k * x1) / x1, 0 }; if (x1 >= 0.996f && x0 < 0.98f) { const float to = 1 - ((1 - k) / 2 + k * x0), part = to / (1 - x0); return { part, 1 - part }; }      // what hangs at an edge of the picture still does
    return middle;
}
// Signs of another size ([picture] hud_size, crosshair_size), only while the first player plays alone. The crosshair: small, in the very middle; it grows round its own middle, which jumps up with every shot (at most seen: 22 of 720 lines; the bullets still go to the middle of the picture). crosshair_shake 0: it stays there. Two signs, 120 x 90 and 60 x 45. Life and ammunition: at the bottom, painted in one draw, so its left half grows out of the left corner and its right half out of the right one
gpu::Flat sized(gpu::Flat f, const gpu::State& s, u32 primitive, std::span<const u32> words) {
    const float cross = cross_size.load(std::memory_order_relaxed), size = hud_size.load(std::memory_order_relaxed); const bool still = cross_still.load(std::memory_order_relaxed); if ((cross == 1 && size == 1 && !still) || primitive != 5 || s(0x200) >> 16 != 1280 || s(0x204) >> 16 != 720 || f.alone || !sheet_of(s) || pace::where(0) != input::IN_AIM || pace::plays(1)) return f;
    const bool letters = (s(0x1A04) >> 8 & 0xFFF) == 0x1A1; float x0, x1, y0, y1; corners(s, words, letters, x0, x1, y0, y1); if (!(x1 > x0)) return f;
    const float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2, wide_ = (x1 - x0) * 1280, high = (y1 - y0) * 720;
    if ((cross != 1 || still) && !letters && std::fabs(cx - 0.5f) < 0.01f && x1 - x0 < 0.2f && (std::fabs(cy - 0.5f) < 0.01f || (std::fabs(cy - 0.5f) < 0.12f && wide_ > 20 && std::fabs(high - 0.75f * wide_) < 0.1f * wide_))) { f.from += f.part * cx * (1 - cross); f.part *= cross; f.tall = cross; f.top = still ? 0.5f - cross * cy : cy * (1 - cross); return f; }
    if (size == 1 || y0 < (letters ? 0.9f : 0.8f) || (x1 > 0.35f && x0 < 0.65f) || (letters && x0 < 0.75f)) return f;      // of letters only the first is known: a long line may begin at the left, the number of rounds stands far to the right
    const float end = (f.right > -1 ? f.right : f.from) + f.part * (1 - size); f.part *= size; f.tall = size; f.top = 1 - size; if (!letters) f.right = end; else if (x0 > 0.5f) f.from = end; f.alone = false; return f;
}
gpu::Flat flat(const gpu::State& s, u32 primitive, std::span<const u32> words) {      // on "graphics", for every draw
    static const double tell = getenv("TMX_FLAT_ONE") ? atof(getenv("TMX_FLAT_ONE")) : 0; if (!tell || seconds() < tell) return sized(place(s, primitive, words, nullptr), s, primitive, words);      // tests: every flat draw of one picture and where it goes
    static u32 first = flips; float at[4] = {}; const gpu::Flat f = place(s, primitive, words, at); if (flips - first == 1 && s(0x200) >> 16 == 1280 && at[0] < 1e8f && at[0] != at[1]) log("ONE prim %u tex %X %ux%u fp %X step %X draw %X: %.3f to %.3f, %.3f to %.3f -> part %.3f from %.3f", primitive, s(0x1A04), s(0x1A18) >> 16, s(0x1A18) & 0xFFFF, s(0x8E4), s(0x1740), s(0x1814), at[0], at[1], at[2], at[3], f.part, f.from); return f;
}
bool set(const std::string& name, const std::string& value) { std::lock_guard l(asking); return understand(asked, name, value); }
bool settle(const std::string& name, const std::string& value) { if (name == "diagonal_speed") return walk::set(value); if (name == "zoom_button") return walk::zoom(value); if (name == "sprint_button") return walk::sprint(value); if (name == "effects_style") return ps2::set(value); if (name == "button_layout") return true;      /* its buttons are rows of their own */ return name == "motion_blur" || name == "grain" || name == "camera_sway" ? comfort::set(name, value) : set(name, value); }
void (*flip_was)(u8*); void picture(u8* m) {                                 // at every flip, on the game's thread
    if (flip_was) flip_was(m); flips++; pace::pictures_made++; static float shape_now = k169, more_now = 1, weapon_now = 1; Asked a; { std::lock_guard l(asking); a = asked; } edges = a.edges;
    float shape = a.shape ? a.shape : window_shape.load(); if (!(shape > 0)) shape = shape_now; shape = std::clamp(shape, 4 / 3.f, 5.f); if (std::fabs(shape / k169 - 1) < 0.01f) shape = k169; const float hands = a.weapon ? a.weapon : a.more; if (shape == shape_now && a.more == more_now && hands == weapon_now) return;
    if (const float up = std::min(shape / k169, 1.f); true) stf(m + kAngle, wider(75, a.more) * wider(56.25f, 1 / up) / 56.25f);      // a picture that is higher than 16:9 loses nothing at the sides and shows more above and below
    // The weapon in the hands is drawn with a view of its own (1F7EC0): 60 degrees (1F7EB8) times 4/3, divided by the shape of the picture and by the zoom: 45 up and down in 16:9. In a wider picture that made it larger, and it never knew of the field of view. Now it keeps its size in every shape and goes with the world
    stf(m + kWeapon, 60 * wider(wider(45, hands), 1 / std::min(shape / k169, 1.f)) / 45 * shape / k169);
    static const bool tell = getenv("TMX_FOV_TELL") != nullptr; if (tell) log("CAMERAS at %.0f %%, shape %.3f: world %.2f degrees up and down, weapon %.2f", a.more * 100, shape, ldf(m + kAngle) * .75f, ldf(m + kWeapon) * 4 / 3 / shape);
    shape_now = shape; more_now = a.more; weapon_now = hands; more = a.more; across = shape / k169; picture_shape = shape == k169 ? 0.f : shape; squeeze = shape <= k169 ? 1.f : k169 / shape; log("the picture is %.3f wide for a height of 1, field of view times %.2f, weapon %.2f", shape, a.more, hands);
}
void (*ready_was)(); void ready() {
    if (ready_was) ready_was(); for (auto [name, variable] : { std::pair{ "aspect", "TMX_ASPECT" }, { "fov", "TMX_FOV" }, { "hud", "TMX_HUD" }, { "fov_weapon", "TMX_FOV_WEAPON" }, { "hud_size", "TMX_HUD_SIZE" }, { "crosshair_size", "TMX_CROSSHAIR_SIZE" }, { "crosshair_shake", "TMX_CROSSHAIR_SHAKE" }, { "motion_blur", "TMX_MOTION_BLUR" }, { "grain", "TMX_GRAIN" }, { "camera_sway", "TMX_CAMERA_SWAY" }, { "effects_style", "TMX_EFFECTS_STYLE" } }) if (const char* s = getenv(variable); s && *s && !settle(name, s)) log("%s=%s is not understood", variable, s);
    auto hook = [](u32 at, Fn* f, Fn*& was) { Fn*& x = g_code[(at - g_code_begin) / 4]; was = x; x = f; }; hook(0x20E144, players, players_was); hook(0x1CE678, scene, scene_was); hook(0x2114F0, third, third_was);
}
[[maybe_unused]] const bool on = [] { ready_was = game.code_ready; game.code_ready = ready; flip_was = game.flip; game.flip = picture; game.option = [](const std::string& name, const std::string& value) { if (name.starts_with("hdr")) return hdr::set(name, value); if (name.starts_with("colour_")) return colour::set(name.substr(7), value); return name.starts_with("upscaling") || name == "dlss_preset" ? gpu::upscale::set(name, value) : settle(name, value); }; game.flat = flat; game.standard = [](const char* part, const char* name) -> const char* { static const char* const modern[][3] = { { "picture", "button_layout", "modern" }, { "picture", "zoom_button", "hold" }, { "buttons", "r1", "Pad R2" }, { "buttons", "r2", "Pad R1" }, { "buttons", "r3", "Pad L2" }, { "buttons", "l2", "Pad right" }, { "buttons", "circle", "Pad right stick press" } };      /* for new players, as in launcher/src/options.cpp */ for (auto& x : modern) if (!strcmp(part, x[0]) && !strcmp(name, x[1])) return x[2]; return !strcmp(part, "picture") && !strcmp(name, "hud") ? "edges" : !strcmp(part, "picture") && !strcmp(name, "fov_weapon") ? "auto" : nullptr; }; return true; }();
}
float wide_squeeze() { return squeeze; }
}
