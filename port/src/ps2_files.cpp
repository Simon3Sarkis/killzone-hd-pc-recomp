// The muzzle flashes, the glow of eyes and lamps and the sparks on barbed wire as on the PlayStation 2 ([picture] effects_style). They are data, so the game is shown its archive with a few changes (changed_archive.h), made from the player's own files at its first look at it, in half a second.
// How it looked there was read out of the disc of the PlayStation 2 game: its files name the same shapes and pictures, and its vertex program says how bright they are. Places and numbers of objects belong to exactly these files; every piece is known by its SHA-256 or its first bytes, and with any other nothing is changed. Nothing of the game is in here
//   How bright. All these are flat panels. PlayStation 2: |facing|, how squarely a panel stands to the eye, with the normals as they lie there: five bits for each axis, cut towards zero, read as n * 8 / 124 - 1 (1 is 0.94, 0 is -0.03). HD: 0.5 + 0.5 * facing, with normals of length 1: a streak that is seen from its edge still has half of its light, and a lamp that is turned away keeps half of its glow
//   Instructions of a vertex program are four words. Changed are: word 0, bit 21, the size of source 0 without its sign; word 1, bits 22 to 26, what is done (2: times, 4: times and plus), bits 12 to 20, which constant, bits 0 to 7 with word 2, bits 23 to 31, source 0; word 2, bits 6 to 22, source 1
#include "changed_archive.h"
#include "ps2_style.h"
#include "sha256.h"
#include <cmath>
#include <map>
#include <memory>
#include <set>
#include <span>
namespace tmx::rt::ps2 {
namespace {
using Archive = ChangedArchive; using Read = FileView::Read;
u32 word(const Bytes& b, size_t at) { need(at + 4 <= b.size(), "a file is too short"); return (u32)ld32(&b[at]); }
float real(const Bytes& b, size_t at) { return std::bit_cast<float>(word(b, at)); }
void put(Bytes& b, size_t at, u32 x) { need(at + 4 <= b.size(), "a file is too short"); st32(&b[at], x); }
void put(Bytes& b, size_t at, float x) { put(b, at, std::bit_cast<u32>(x)); }
template <class T> void add(Bytes& b, T x) { b.resize(b.size() + 4); put(b, b.size() - 4, x); }
void fill(Bytes& b) { b.resize((b.size() + 15) & ~(size_t)15); }
float stored_normal(float n) { return (float)((15 + (int)(15 * n)) * 8 / 124.0 - 1); }
struct Field { u32 word, bit, bits, value; };
Bytes with(Bytes piece, const char* sha, std::initializer_list<Field> fields) { need(is_sha256(piece.data(), piece.size(), sha), "other bytes than expected"); for (auto& f : fields) { const u32 mask = (u32)((1ull << f.bits) - 1) << f.bit; put(piece, f.word * 4, (word(piece, f.word * 4) & ~mask) | f.value << f.bit); } return piece; }
constexpr u32 kOne = 3 | 0x55 << 8;                                   // as a source: the constant's y four times. That constant is (0.5, 1)
Bytes facing(const Bytes& i) { return with(i, "51a3c29884aad888d60978d5327d965a82326ffb36ade5bc22dc8770de6983e3", { { 0, 21, 1, 1 }, { 1, 22, 5, 2 }, { 2, 6, 17, kOne } }); }                          // 0.5 * facing + 0.5 becomes |facing| * 1
Bytes as_stored(const Bytes& i) { return with(i, "c6c6c917ad705bf3f1c7852d306895d2bee971ca572e9cf18ed35175d04068f7", { { 1, 12, 9, 466 }, { 1, 0, 8, kOne >> 9 }, { 2, 23, 9, kOne & 511 } }); }      // the normal divided by its length becomes the normal times 1

// ---- AllWeapons.Default.core: strings, then groups of objects of one kind, each with a row (size, number, name of 16 bytes, 8 more) and a body
class Weapons {
    struct Object { size_t group, row, at, bytes; }; struct Group { size_t head, rows_end, end; }; struct New { size_t group; Bytes row, body; }; struct Corner { float x, y, z, u, v; }; Bytes& d; std::map<u32, Object> objects; std::vector<Group> groups; std::map<u32, New> made; u32 next = 68000001;
    void read() {
        size_t at = 28; std::vector<std::string> names; for (u32 i = 0, n = word(d, 24); i < n; i++) { const u32 length = word(d, at); need(at + 4 + length < d.size(), "a file is too short"); names.emplace_back((const char*)&d[at + 4], strnlen((const char*)&d[at + 4], length)); for (char& c : names.back()) c = (char)tolower((u8)c); at = (at + 4 + length + 3) & ~(size_t)3; }
        const size_t behind = (24 + word(d, 20) + 3) & ~(size_t)3; for (size_t x : { behind, behind + 4 }) if (x >= at && word(d, x) >= 24 && (x + 4 + word(d, x)) % 16 == 0) { at = x; break; }      // the size of the strings may leave out their number: the first group says which
        while (word(d, at) != ~0u) {
            const size_t head = at + 4, bodies = head + word(d, at); const std::string& kind = names.at(word(d, head)); const u32 n = word(d, head + 4); size_t row = head + 16 + 16 * (size_t)word(d, head + 12), step = 8 + (word(d, row) ? 16 : 0) + (word(d, row + 4) ? 8 : 0); if (kind == "weaponpickupresource" || kind == "weaponmodelsetresource") step += 8;
            row += 8; at = bodies; for (u32 i = 0; i < n; i++, row += step) { at = (at + 15) & ~(size_t)15; const u32 bytes = word(d, row); if (step == 32) objects[word(d, row + 4)] = { groups.size(), row, at, bytes }; at = (at + bytes + 3) & ~(size_t)3; }
            if (at % 16 && !word(d, at)) at = (at + 15) & ~(size_t)15; groups.push_back({ head, row, at });
        }
    }
    Bytes body(u32 id) const { const Object& o = objects.at(id); need(o.at + o.bytes <= d.size(), "a file is too short"); return Bytes(d.begin() + (ptrdiff_t)o.at, d.begin() + (ptrdiff_t)(o.at + o.bytes)); }
    u32 copy(u32 id, Bytes b) {                                       // a new object beside this one, with a number and a name of its own
        const Object& o = objects.at(id); Bytes row(d.begin() + (ptrdiff_t)o.row, d.begin() + (ptrdiff_t)o.row + 32), name(row.begin() + 8, row.begin() + 24); add(name, next); const auto sum = sha256(name.data(), name.size()); std::copy_n(sum.begin(), 16, row.begin() + 8); put(row, 0, (u32)b.size()); put(row, 4, next); made[next] = { o.group, row, std::move(b) }; return next++;
    }
    void write() {
        for (size_t g = groups.size(); g-- > 0;) {
            Bytes rows, bodies; u32 n = 0; for (auto& [id, x] : made) if (x.group == g) { rows.insert(rows.end(), x.row.begin(), x.row.end()); bodies.insert(bodies.end(), x.body.begin(), x.body.end()); n++; } if (!n) continue; const Group& o = groups[g]; need(o.end % 16 == 0 && bodies.size() % 16 == 0, "a group that does not end evenly");
            d.insert(d.begin() + (ptrdiff_t)o.end, bodies.begin(), bodies.end()); d.insert(d.begin() + (ptrdiff_t)o.rows_end, rows.begin(), rows.end()); put(d, o.head - 4, word(d, o.head - 4) + (u32)rows.size()); put(d, o.head + 4, word(d, o.head + 4) + n);
        }
    }
    u32 with_picture(u32 material, u32 picture) { Bytes b = body(material); put(b, 32, picture); return copy(material, std::move(b)); }
    std::vector<u32> list(u32 id, size_t number_at, size_t first) const { const Bytes b = body(id); std::vector<u32> o; for (u32 i = 0; i < word(b, number_at); i++) o.push_back(word(b, first + 4 * i)); return o; }
    // Pictures of a flash one after the other. smoke: only its end is smoke
    u32 sequence(u32 like, const std::vector<u32>& pictures, bool smoke = false) { Bytes b = body(like); b.resize(36); if (smoke) { put(b, 20, 2.f); put(b, 32, 0x9FFFFFu); } put(b, 0, (u32)pictures.size()); for (u32 x : pictures) add(b, x); fill(b); return copy(like, std::move(b)); }
    // One picture of the M82's flash, like `like`: the six flames and the cap across the barrel of the mesh `from`; before them, if there is a `glow`, the wide faint sheet of that mesh
    u32 star(u32 like, u32 from, u32 material, u32 glow) {
        const Bytes old = body(like), flare = body(from); need(word(flare, 76) == 193, "another mesh than expected"); std::vector<Corner> v; for (u32 p : { 0, 1, 2, 3, 4, 5, 8 }) for (u32 i = 0; i < 4; i++) { const size_t q = 84 + 32 * (4 * p + i); v.push_back({ real(flare, q), real(flare, q + 4), real(flare, q + 8), real(flare, q + 24), real(flare, q + 28) }); }
        Bytes b = old, index; b.resize(84); put(b, 68, material); put(b, 72, (u32)v.size()); put(b, 76, 129u);      // 129: a corner is its place and where in the picture
        for (u32 i = 0; i < v.size(); i++) {
            for (float x : { v[i].x, v[i].y, v[i].z, v[i].u, v[i].v }) add(b, x); if (i % 4) continue; const double ax = (double)v[i + 1].x - v[i].x, az = (double)v[i + 1].z - v[i].z, bx = (double)v[i + 2].x - v[i].x, bz = (double)v[i + 2].z - v[i].z; const bool keep = ax * bz - az * bx > 0;      // the side that the shooter sees is the front
            for (u32 k : { 0, keep ? 1 : 2, keep ? 2 : 1, 2, keep ? 3 : 0, keep ? 0 : 3 }) { index.push_back((u8)((i + k) >> 8)); index.push_back((u8)(i + k)); }
        }
        add(b, (u32)index.size() / 2); add(b, 1u); b.insert(b.end(), index.begin(), index.end()); need(old.size() >= 184, "another mesh than expected"); b.insert(b.end(), old.begin() + 184, old.end()); fill(b);
        float low[3] = { v[0].x, v[0].y, v[0].z }, high[3] = { v[0].x, v[0].y, v[0].z }; for (auto& c : v) for (int k = 0; k < 3; k++) { const float x = k == 0 ? c.x : k == 1 ? c.y : c.z; low[k] = std::min(low[k], x); high[k] = std::max(high[k], x); }
        if (glow) { const Bytes s = body(glow); need(word(s, 64) == 2 && word(s, 72) == 13 && word(s, 76) == 161 && s.size() >= 516, "another mesh than expected"); b.insert(b.begin() + 68, s.begin() + 68, s.begin() + 516); put(b, 64, 2u); for (u32 k = 0; k < 3; k++) { low[k] = std::min(low[k], real(s, 40 + 4 * k)); high[k] = std::max(high[k], real(s, 52 + 4 * k)); } fill(b); }
        for (u32 k = 0; k < 3; k++) { put(b, 40 + 4 * k, low[k]); put(b, 52 + 4 * k, high[k]); } return copy(like, std::move(b));
    }
    // The M82 has another flash in HD. PlayStation 2: the flames and the cap of the rifle's flare, equally strong from every side, and over them and the gun a wide faint glow, which lights the gun up. HD has that glow at the chain gun, and the material of its M82 mixes as there; it gets the flare's picture. Three pictures of fire, then smoke
    void rifle() {
        const u32 hd[4] = { 26253656, 26253612, 26253568, 26253524 }, smoke_flare = 31963590, group = 28077082; const Bytes plain = body(word(body(hd[0]), 68));
        const u32 dim = star(hd[0], 31963634, with_picture(word(body(hd[0]), 68), 47045984), 31968518), full = star(hd[1], 31963612, with_picture(word(body(hd[1]), 68), 47047972), 31968496);
        const u32 smoke_material = word(body(smoke_flare), 68); Bytes haze = body(smoke_material); for (size_t at : { 56, 100, 104 }) put(haze, at, word(plain, at)); const u32 smoke = star(hd[3], smoke_flare, copy(smoke_material, haze), 0);      // the smoke's picture and mixing with the shaders of the other material
        const auto own = list(group, 4, 52); need(own.size() >= 3, "another group than expected"); const u32 now[3] = { sequence(own[0], { dim, dim, dim, smoke }), sequence(own[1], { full, full, full, smoke }), sequence(own[2], { dim, full, smoke }, true) };
        const Object& o = objects.at(group); Bytes b = body(group); b.resize(52); put(b, 4, 3u); for (u32 x : now) add(b, x); need(b.size() <= o.bytes, "another group than expected"); b.resize(o.bytes); std::copy(b.begin(), b.end(), d.begin() + (ptrdiff_t)o.at);
    }
    // All other flashes have the shapes and pictures of the PlayStation 2 in HD too, those of characters, vehicles and the mounted gun as well. Their materials get copies of the two shaders with its brightness, their meshes its normals. Nothing but flashes uses these materials
    void others() {
        std::map<u32, u32> now; for (u32 id : { 46887104, 45156228 }) { Bytes b = body(id); const size_t constant = 800, code = 888; need(b.size() >= code + 21 * 16 && real(b, constant) == 0.5f && real(b, constant + 4) == 1, "another shader than expected"); auto step = [&](size_t n, Bytes (*to)(const Bytes&)) { const auto at = b.begin() + (ptrdiff_t)(code + 16 * n); const Bytes x = to(Bytes(at, at + 16)); std::copy(x.begin(), x.end(), at); }; step(17, as_stored); step(20, facing); now[id] = copy(id, std::move(b)); }
        std::set<u32> materials; for (auto& [id, o] : objects) if (o.bytes == 128) if (auto to = now.find(word(d, o.at + 100)); to != now.end()) { put(d, o.at + 100, to->second); materials.insert(id); }
        u32 parts = 0; for (auto& [id, o] : objects) parts += normals(o, materials); need(materials.size() == 39 && parts == 39, "other flashes than expected");
    }
    u32 normals(const Object& o, const std::set<u32>& materials) {     // of the parts of this mesh with one of these materials: how many there are
        const size_t end = o.at + o.bytes; if (o.bytes < 100 || word(d, o.at + 64) > 8) return 0; u32 n = 0; size_t at = o.at + 68;
        for (u32 left = word(d, o.at + 64); left && at + 16 <= end; left--) {
            const u32 format = word(d, at + 8); const size_t step = format == 193 ? 32 : format == 161 ? 24 : format == 129 ? 20 : 0, index = at + 16 + step * word(d, at + 4); if (!step || index + 8 > end) break;      // no mesh, or none of a flash
            if (format == 193 && materials.count(word(d, at))) { n++; for (size_t v = at + 16; v < index; v += step) for (size_t q : { v + 12, v + 16, v + 20 }) put(d, q, stored_normal(real(d, q))); } at = index + 8 + 2 * (size_t)word(d, index) + 16;
        } return n;
    }
public:
    explicit Weapons(Bytes& file) : d(file) { need(is_sha256(d.data(), d.size(), "8d7539c989ad94fffc963f87a8f248e791ef2164d90ba43d9b1a1957f8c25540"), "another AllWeapons.Default.core"); read(); rifle(); others(); write(); }
};
void flashes(Archive& a, const Read& f) { a.edit(f, "allweapons.default.core", [](Bytes& b) { Weapons w(b); }); }

// ---- eyes of the Helghast, lamps, signs and the beams of light in the mall: the same shader lies in these files 17 times. Lamps and beams, which do not move, get the normals of the PlayStation 2 too; the eyes have eight bits for each axis there, as good as in HD.
// Two others that use the rule stay as they are, because they are no glow: the flies in the station of level 3 and a sheet of paper in its park
void glows(Archive& a, const Read& f) {
    struct Mesh { u32 at, corners, format; }; struct Core { const char* name; std::vector<u32> shaders; std::vector<Mesh> meshes = {}; bool eyes = false; };      // where the instruction stands, and the heads of the meshes. eyes: nothing else has the shader there
    static const Core cores[] = {
        { "entity.helghast.3rd.basecommander.core", { 33720 }, {}, true }, { "entity.helghast.3rd.bodyguard.core", { 26488 }, {}, true }, { "entity.helghast.3rd.elite.core", { 31784 }, {}, true }, { "entity.helghast.3rd.light.core", { 27384 }, {}, true }, { "entity.helghast.3rd.sniper.core", { 25496 }, {}, true },
        { "entity.helghast.3rd.soldier.core", { 30552 }, {}, true }, { "entity.player.3rd.hghonline.core", { 28168 }, {}, true }, { "level.9.alpinevalley.core", { 1299912 }, {}, true },
        { "level.3.station.core", { 1712424, 1834552 }, { { 17403508, 4, 193 }, { 19882044, 4, 225 }, { 19884956, 4, 225 } } }, { "level.4.lift.core", { 569352 }, { { 9747456, 4, 225 }, { 11090684, 4, 225 }, { 11093596, 4, 225 } } },
        { "level.4.mall.core", { 710520, 832616 }, { { 9722356, 43, 193 }, { 9724052, 43, 193 }, { 9725748, 61, 193 }, { 9728068, 46, 193 }, { 9729876, 35, 193 }, { 9731236, 35, 193 }, { 9735364, 48, 193 }, { 9737268, 178, 193 }, { 9907100, 4, 225 }, { 9910012, 4, 225 }, { 11783652, 4, 225 } } },
        { "level.4.street1.core", { 818200 }, { { 11402236, 4, 225 }, { 11405148, 4, 225 } } }, { "level.4.street2.core", { 1682488 }, { { 17553500, 4, 225 }, { 17556412, 4, 225 } } },
        { "level.shootingrange.core", { 111144 }, { { 1830924, 4, 225 }, { 1833836, 4, 225 } } }, { "level.superlevel.core", { 270328 }, { { 2748124, 4, 225 }, { 2751036, 4, 225 } } },
    };
    for (auto& core : cores) {
        std::vector<Archive::Change> all; auto step = [&](u64 at, Bytes (*to)(const Bytes&)) { const Bytes was = a.part(f, core.name, at, 16); all.push_back({ at, was, to(was) }); }; for (u32 at : core.shaders) { step(at, facing); if (!core.eyes) step(at - 48, as_stored); }
        for (auto& x : core.meshes) {
            const size_t size = x.format == 193 ? 32 : 36; const Bytes b = a.part(f, core.name, x.at, 16 + size * x.corners); need(word(b, 4) == x.corners && word(b, 8) == x.format, "another mesh than expected");
            for (size_t v = 16; v < b.size(); v += size) for (size_t q = v + 12; q < v + 24; q += 4) { Bytes now(4); put(now, 0, stored_normal(real(b, q))); all.push_back({ x.at + q, Bytes(b.begin() + (ptrdiff_t)q, b.begin() + (ptrdiff_t)q + 4), now }); }
        } a.change(f, core.name, all);
    }
}
// ---- what a bullet does to barbed wire: name, particles, sound, mark, four bytes each. On the PlayStation 2 the sparks of other metal; in HD the particles are missing for bullets and heavy bullets, everything else is there. They get those of soft metal
void sparks(Archive& a, const Read& f) {
    const char* name = "custom.materialeffects.core"; std::vector<Archive::Change> all; for (auto [at, sha] : { std::pair{ 23412u, "d477bbd0e189652cef589718196d5ebaa6345c89a55f8ac6dbf7c5164feba1c8" }, { 23428u, "a4551629d3faba6ad2ae40540687be70813ed3d892d2c7bf03ac0192203b4945" } }) { const Bytes was = a.part(f, name, at, 12); all.push_back({ at, was, with(was, sha, { { 1, 0, 32, 22865094 } }) }); } a.change(f, name, all);
}
}
std::shared_ptr<const FileView> archive(const std::string& guest, u64 bytes, const Read& f) {
    if (!asked || !guest.ends_with("/data_ps3.psarc")) return nullptr; std::shared_ptr<Archive> a;
    auto part = [&](const char* what, void (*change)(Archive&, const Read&)) { try { auto next = a ? std::make_shared<Archive>(*a) : std::make_shared<Archive>(f, bytes); change(*next, f); a = next; log("PlayStation 2 style: %s", what); return true; } catch (const std::exception& e) { log("PlayStation 2 style: not for %s, which stays as it is (%s)", what, e.what()); return false; } };      // each by itself: what fails leaves the archive as it was before it
    part("the glow of eyes and lamps", glows); flashes_changed = part("muzzle flashes", flashes); part("sparks on barbed wire", sparks); return a;
}
}
