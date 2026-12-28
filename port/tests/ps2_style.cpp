// The effects of the PlayStation 2 (src/ps2_*.cpp, src/changed_archive.h) without the game: ps2_style.py builds and starts this
//   ps2_style IN OUT              IN: an archive that ps2_style.py has made up; what the game would read of it, changed, goes to OUT
//   ps2_style --game ARCHIVE      the player's archive: SHA-256 of every file that is changed, and whether all others are as before
#include "../src/ps2_files.cpp"
#include "../src/ps2_style.cpp"
#include <cstdarg>
#include <cstdio>
#include <random>
namespace tmx { u8 memory[1 << 16]; Fn** g_code; u32 g_code_begin; }
namespace tmx::rt { void log(const char* f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); printf("\n"); } static u32 rate = 30; u32 rate_now() { return rate; } namespace pace { std::atomic<u32> pictures_made; } }
using namespace tmx; using namespace tmx::rt; using namespace tmx::rt::ps2;
static int wrong; static void check(bool right, const char* what) { if (!right) { wrong++; printf("WRONG: %s\n", what); } }
static FileView::Read reader(FILE* f) { return [f](u64 at, void* to, u64 n) -> u64 { return _fseeki64(f, (long long)at, SEEK_SET) ? 0 : fread(to, 1, (size_t)n, f); }; }
static u64 length(FILE* f) { _fseeki64(f, 0, SEEK_END); return (u64)_ftelli64(f); }

static void made_up(const char* in, const char* out) {
    FILE* f = fopen(in, "rb"); const auto r = reader(f); ChangedArchive a(r, length(f)); check(a.part(r, "small.bin", 3, 4).size() == 4, "a part of a file");
    a.edit(r, "grows.bin", [](Bytes& b) { b[5] ^= 255; b.resize(b.size() + 150000, 7); }); const Bytes was = a.part(r, "large.bin", 70000, 4); Bytes now = was; now[1] ^= 255; a.change(r, "large.bin", { { 70000, was, now } }); const Bytes end = a.part(r, "small.bin", 0, 1); a.change(r, "small.bin", { { 0, end, { 99 } } });
    auto fails = [&](auto what) { try { ChangedArchive b(a); what(b); } catch (const std::exception&) { return true; } return false; }; check(fails([&](auto& b) { b.edit(r, "none.bin", [](Bytes&) {}); }), "a file that is not there"); check(fails([&](auto& b) { b.change(r, "other.bin", { { 0, { 1, 2, 3, 4 }, { 0, 0, 0, 0 } } }); }), "other bytes than expected");
    Bytes all(a.size()); check(a.read(r, 0, all.data(), all.size()) == all.size(), "all at once"); std::mt19937 g(1); for (int i = 0; i < 3000; i++) { const u64 at = g() % (all.size() + 10), n = g() % (i % 3 ? 300 : 200000); Bytes x(n + 1, 0xEE); const u64 got = a.read(r, at, x.data(), n); check(got == (at < all.size() ? std::min(n, all.size() - at) : 0) && (!got || !memcmp(x.data(), &all[at], got)) && x[n] == 0xEE, "a piece"); }
    FILE* o = fopen(out, "wb"); fwrite(all.data(), 1, all.size(), o); fclose(o); fclose(f);
}

static void the_game(const char* in) {
    FILE* f = fopen(in, "rb"); if (!f) { check(false, "the archive cannot be opened"); return; } const auto r = reader(f); set("ps2"); const auto v = archive("/dev_bdvd/PS3_GAME/USRDIR/data_ps3.psarc", length(f), r); check(v && flashes_changed, "the archive was not changed"); if (!v) return; const auto& a = *(const ChangedArchive*)v.get(); check(!archive("/dev_bdvd/PS3_GAME/USRDIR/other.psarc", 1, r), "another file");
    struct Table { Bytes b; u32 files; u64 at(u32 i, int from, int n) const { return big(&b[32 + 30 * i + from], n); } u64 packed(u64 k) const { return big(&b[32 + 30 * files + 2 * k], 2); } }; auto table = [](auto read) { Bytes h(32); read(0, h.data(), 32); Table t{ Bytes(big(&h[12], 4)), (u32)big(&h[20], 4) }; read(0, t.b.data(), t.b.size()); return t; };
    auto now = [&](u64 at, void* to, u64 n) { return a.read(r, at, to, n); }; const Table x = table(r), y = table(now); check(x.files == y.files, "how many files"); u32 same = 0, changed = 0; const u64 grown = y.b.size() - x.b.size(); auto file = [](const Table& t, u32 i, const auto& read) { Bytes o; u64 from = t.at(i, 25, 5), size = t.at(i, 20, 5); for (u64 k = t.at(i, 16, 4); o.size() < size; k++) { u64 p = t.packed(k); if (!p) p = 65536; const size_t full = (size_t)std::min<u64>(65536, size - o.size()); Bytes in(p), d(full); read(from, in.data(), p); if (p == full) d = in; else check(gpu::inflate(in.data(), p, d.data(), full), "a damaged block"); o.insert(o.end(), d.begin(), d.end()); from += p; } return o; };
    std::string list; { const Bytes n = file(y, 0, now); list.assign(n.begin(), n.end()); } std::vector<std::string> names{ "" }; for (size_t i = 0; i < list.size();) { const size_t e = std::min(list.find('\n', i), list.size()); names.push_back(list.substr(i, e - i)); i = e + 1; }
    for (u32 i = 0; i < y.files; i++) if (y.at(i, 25, 5) == x.at(i, 25, 5) + grown) { same++; const u64 n = (x.at(i, 20, 5) + 65535) / 65536; for (u64 k = 0; k < n; k++) check(x.packed(x.at(i, 16, 4) + k) == y.packed(y.at(i, 16, 4) + k), "the size of a block"); u8 p[64], q[64]; const u64 s = std::min<u64>(64, std::max<u64>(x.packed(x.at(i, 16, 4)), 1)); r(x.at(i, 25, 5), p, s); now(y.at(i, 25, 5), q, s); check(!memcmp(p, q, s), "the beginning of a file"); }
        else { changed++; const Bytes b = file(y, i, now); printf("file %s ", names.at(i).c_str()); for (u8 c : sha256(b.data(), b.size())) printf("%02x", c); printf("\n"); }
    printf("%u files changed, %u as before\n", changed, same); fclose(f);
}

// ---- reflections: a small program of its own with such a step in it runs before and after, on numbers
struct Four { float f[4]; }; struct Machine { Four in[16], constant[512], temporary[64], out[32]; };
static u32 run(Machine& m, const u32 (*w)[4], u32 most) {              // only what these programs use
    for (u32 n = 1; n <= most; n++, w++) {
        const u32 *i = *w, raw[3] = { (i[1] & 255) << 9 | i[2] >> 23, i[2] >> 6 & 0x1FFFF, (i[2] & 63) << 11 | i[3] >> 21 }; Four s[3]; for (int k = 0; k < 3; k++) { const u32 kind = raw[k] & 3; const Four& v = kind == 1 ? m.temporary[raw[k] >> 2 & 63] : kind == 2 ? m.in[i[1] >> 8 & 15] : m.constant[i[1] >> 12 & 511]; for (int j = 0; j < 4; j++) s[k].f[j] = v.f[raw[k] >> (14 - 2 * j) & 3] * (raw[k] >> 16 ? -1.f : 1.f); }
        const u32 vector = i[1] >> 22 & 31, scalar = i[1] >> 27, to = i[0] >> 15 & 63, scalar_to = i[3] >> 7 & 63, out = i[3] >> 2 & 31; const float x = s[2].f[0], one = scalar == 2 ? 1 / x : scalar == 4 ? 1 / std::sqrt(std::fabs(x)) : 0; if (vector > 5 || (scalar && scalar != 2 && scalar != 4)) return 0;
        for (int j = 0; j < 4; j++) { const float a = s[0].f[j], b = s[1].f[j], c = s[2].f[j], y = vector == 1 ? a : vector == 2 ? a * b : vector == 3 ? a + c : vector == 4 ? a * b + c : s[0].f[0] * s[1].f[0] + s[0].f[1] * s[1].f[1] + s[0].f[2] * s[1].f[2]; if (vector && i[3] >> (16 - j) & 1) { if (to != 63) m.temporary[to].f[j] = y; if (i[0] >> 30 & 1 && out != 31) m.out[out].f[j] = y; } if (scalar && i[3] >> (20 - j) & 1 && scalar_to != 63) m.temporary[scalar_to].f[j] = one; }
        if (i[3] & 1) return n;
    } return 0;
}
static void step(u32* w, u32 vector, u32 scalar, int out, u32 parts, u32 constant, u32 a, u32 b, u32 c, u32 scalar_to, u32 scalar_parts) { w[0] = 0x1C6C | 63 << 15 | (out >= 0 ? 1u << 30 : 0); w[1] = scalar << 27 | vector << 22 | constant << 12 | 2 << 8 | a >> 9; w[2] = (a & 511) << 23 | b << 6 | c >> 11; w[3] = (c & 2047) << 21 | scalar_parts << 17 | parts << 13 | scalar_to << 7 | (out >= 0 ? (u32)out : 31u) << 2; }
static void reflections() {
    static gpu::State s; const u32 N = ps2::INPUT | XYZW, at = 40; auto* p = &s.program[at]; s.reg[0x1EA0 >> 2] = at; static u32 to[gpu::kProgram][4];      // o3 = N * c260; o10.xy = c460.x, and r1.x = 1 / N.w beside it; o5 = r1.x
    step(p[0], 2, 0, 3, 15, 260, N, CONSTANT | XYZW, N, 63, 0); step(p[1], 1, 2, 10, 12, 460, CONSTANT | XXXX, N, ps2::INPUT | WWWW, 1, 8); step(p[2], 1, 0, 5, 15, 0, t(1, XXXX), N, N, 63, 0); p[2][3] |= 1;
    set("original"); check(!mended(s, to), "switched off"); set("ps2"); check(mended(s, to) == 3 + kFront, "sixteen steps more"); std::mt19937 g(1); auto rnd = [&] { return (float)g() / 4294967296.f * 2 - 1; }; auto unit = [](float* v) { const float l = std::hypot(v[0], v[1], v[2]); for (int i = 0; i < 3; i++) v[i] /= l; };
    for (int k = 0; k < 300; k++) {
        static Machine a, b; a = {}; for (auto& v : a.in) for (float& x : v.f) x = rnd(); for (auto& v : a.constant) for (float& x : v.f) x = rnd(); a.constant[460] = { { 1, 0, 0, 0 } }; float side[3] = { rnd(), rnd(), rnd() }, up[3] = { rnd(), rnd(), rnd() }, n[3]; unit(side); const float d = side[0] * up[0] + side[1] * up[1] + side[2] * up[2]; for (int i = 0; i < 3; i++) up[i] -= d * side[i]; unit(up);
        const float w = 0.1f + std::fabs(rnd()), h = 0.1f + std::fabs(rnd()); for (int i = 0; i < 3; i++) { a.constant[256 + i].f[0] = side[i] * w; a.constant[256 + i].f[1] = up[i] * h; } memcpy(n, a.in[2].f, 12); unit(n); b = a; check(run(a, p, 3) == 3 && run(b, to, 3 + kFront) == 3 + kFront, "both run to their end");
        const float u = 0.5f + 0.5f * (n[0] * side[0] + n[1] * side[1] + n[2] * side[2]), v = 0.5f - 0.5f * (n[0] * up[0] + n[1] * up[1] + n[2] * up[2]); check(a.out[10].f[0] == 1 && a.out[10].f[1] == 1, "before: one corner"); check(std::fabs(b.out[10].f[0] - u) < 2e-4f && std::fabs(b.out[10].f[1] - v) < 2e-4f, "after: where the PlayStation 2 looks"); check(!memcmp(&a.out[3], &b.out[3], 16) && !memcmp(&a.out[5], &b.out[5], 16), "all else as before"); }
    p[0][1] = (p[0][1] & 0x7FFFFFF) | 9u << 27; check(!mended(s, to), "a program that jumps stays"); step(p[0], 2, 0, 3, 15, 260, N, CONSTANT | XYZW, N, 63, 0); step(p[1], 1, 0, 10, 12, 460, CONSTANT | YYYY, N, N, 63, 0); check(!mended(s, to), "another step stays"); check(!set("custom") && asked, "what there is not");
}

// ---- time: a flash of five pictures and the tracer of a bullet at any rate
static void game_flash(Ppu& c, u8* m) { const u32 f = (u32)c.r[3]; if (ld8(m + f + 0xAC)) { const u32 n = (u32)ld32(m + f + 0xA8) + 1; if (n < 5) st32(m + f + 0xA8, n); else st8(m + f + 0xAC, 0); } stf(m + f + 0x10C, ldf(m + f + 0x10C) + 0.001); }
static void nothing(Ppu&, u8*) {}
static void times() {
    flash_was = game_flash; tracers_was = nothing; static Ppu c; u8* m = memory; const u32 f = 0x1000, times = 0x2000, pictures = 0x3000, of = 0x4000, list = 0x5000, bullet = 0x6000;
    for (u32 fps : { 20, 30, 45, 60, 144, 240 }) { memset(memory, 0, sizeof memory); rate = fps; all.clear(); st32(m + f + 0x108, pictures); st32(m + pictures + 0x24, 5); stf(m + times + 0x1C, 1.0 / fps); st8(m + f + 0xAC, 1); std::map<u32, double> seen; for (u32 k = 0; k < fps; k++) { pace::pictures_made++; for (int twice = 0; twice < 2; twice++) { c.r[3] = f; c.r[4] = times; flash(c, m); } if (ld8(m + f + 0xAC)) seen[(u32)ld32(m + f + 0xA8)] += 1.0 / fps; }
        double sum = 0; for (auto& [n, x] : seen) { sum += x; check(fps < 30 || std::fabs(x - 1 / 30.0) < 1.01 / fps, "how long a picture is seen"); } check(seen.size() >= 4 && seen.size() <= 5 && (fps < 30 || std::fabs(sum - 5 / 30.0) < 1.01 / fps + 1 / 30.0), "how long the flash is seen"); }
    st32(m + of + 0x84, list); st8(m + of + 0x40, 1); st32(m + list, 1); st32(m + list + 8, bullet); auto tail = [&](double age, double was) { st8(m + bullet + 0x38, 1); stf(m + bullet + 0x2C, (float)age); stf(m + bullet + 0x30, 1); stf(m + bullet + 0x40, (float)was); c.r[3] = of; tracers(c, m); return ldf(m + bullet + 0x40); };
    rate = 30; check(tail(0.5, 0.49) == (float)0.49, "at 30 as the game has it"); rate = 120; check(std::fabs(tail(0.5, 0.49) - (0.5 - 1 / 26.25)) < 1e-5, "as long as at 30"); check(tail(0.01, 0.005) == 0, "not behind the weapon"); check(std::fabs(tail(0.5, 0.2) - 0.2) < 1e-6, "never shorter than the game's"); flashes_changed = false; check(tail(0.5, 0.49) == (float)0.49, "switched off");
}
int main(int n, char** a) {
    if (n == 3 && !strcmp(a[1], "--game")) the_game(a[2]); else if (n == 3) { made_up(a[1], a[2]); reflections(); flashes_changed = true; times(); } else return 2; printf("%d wrong\n", wrong); return wrong != 0;
}
