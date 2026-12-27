// Killzone HD: what the player has already: the saved game in their RPCS3, or everything in the folder of an earlier test version of this port. Only looked at and copied. See bring_saves.h of the kit.
// Every edition of the game calls its save after itself (four letters and five digits: BCES01743 here, another name for the American one). A save of another edition is known by its title, its size and its sum, and gets this edition's name in the copy; the profile itself holds no name.
// The game keeps one save (savedata/BCES01743, "Profile and Checkpoint Data"): options, how far each character has come, the checkpoint. A sum over its first 0x640 bytes stands at 0C (CRC-32, without the last inversion or with it).
#include "bring_saves.h"
#include "options.h"
#include "one_folder.h"
#include "prepare.h"
#include <algorithm>
#include <ctime>
#include <windows.h>
namespace tmx::ui {
static const std::string kName = "BCES01743"; static const char* const kProfile = "PROFILE.SAV"; static constexpr size_t kSize = 2048, kSummed = 0x640;
static bool same(const fs::path& a, const fs::path& b) { std::string x, y; return read_file(a.wstring(), x) && read_file(b.wstring(), y) && x == y; }
static uint32_t sum_of(const std::string& d) { uint32_t c = ~0u; for (size_t i = 0; i < kSummed; i++) { c ^= i >= 12 && i < 16 ? 0u : (uint8_t)d[i]; for (int k = 0; k < 8; k++) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0u); } return c; }
static bool edition(const std::string& n) { return n.size() == 9 && std::all_of(n.begin(), n.begin() + 4, [](char c) { return c >= 'A' && c <= 'Z'; }) && std::all_of(n.begin() + 4, n.end(), [](char c) { return c >= '0' && c <= '9'; }); }
static bool of_this_game(const std::map<std::string, std::string>& s) { auto n = s.find("SAVEDATA_DIRECTORY"), t = s.find("TITLE"); if (n == s.end()) return false; if (n->second == kName) return true; std::string x = t == s.end() ? "" : t->second; for (char& c : x) if (c >= 'a' && c <= 'z') c -= 32; return edition(n->second) && x.starts_with("KILLZONE"); }
bool save_is_whole(const std::string& sfo, const std::string& d) {
    if (d.size() != kSize || !d.starts_with("KLZ_PP__")) return false; if (!of_this_game(read_sfo(sfo))) return false;
    uint32_t want = 0; for (int k = 12; k < 16; k++) want = want << 8 | (uint8_t)d[(size_t)k]; const uint32_t is = sum_of(d); return want == is || want == ~is;
}
std::string day_of(int64_t t) { std::tm m{}; __time64_t x = t; if (_localtime64_s(&m, &x)) return "?"; char b[32]; strftime(b, sizeof b, "%Y-%m-%d %H:%M", &m); return b; }
static int64_t when(const fs::path& p) { WIN32_FILE_ATTRIBUTE_DATA a{}; if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) return 0; const int64_t x = (int64_t)((uint64_t)a.ftLastWriteTime.dwHighDateTime << 32 | a.ftLastWriteTime.dwLowDateTime); return x > 116444736000000000 ? (x - 116444736000000000) / 10000000 : 0; }
static bool look(const fs::path& at, OldSave& o) { std::string sfo, d; if (!read_file((at / "PARAM.SFO").wstring(), sfo) || !read_file((at / kProfile).wstring(), d) || !save_is_whole(sfo, d)) return false; if (read_sfo(sfo)["SAVEDATA_DIRECTORY"] != utf8(at.filename())) return false; o.at = at; o.name = kName; o.title = read_sfo(sfo)["TITLE"]; o.bytes = sfo.size() + d.size(); o.written = when(at / kProfile); return true; }
static fs::path drive_of(const fs::path& save) { return save.parent_path().parent_path().parent_path().parent_path(); }      // DRIVE/home/USER/savedata/NAME
std::vector<OldSave> old_saves(const std::vector<fs::path>& drives) {
    std::vector<OldSave> v; std::error_code e; for (auto& d : drives) { const bool ours = d.parent_path().filename() == L"user"; for (auto i = fs::directory_iterator(d / "home", e); !e && i != fs::directory_iterator(); i.increment(e)) { std::error_code w0; for (auto j = fs::directory_iterator(i->path() / "savedata", w0); !w0 && j != fs::directory_iterator(); j.increment(w0)) { OldSave o; if (!edition(utf8(j->path().filename())) || !look(j->path(), o)) continue; o.user = utf8(i->path().filename()); o.ours = ours; if (std::none_of(v.begin(), v.end(), [&](auto& x) { std::error_code w; return fs::equivalent(x.at, o.at, w); })) v.push_back(o); } } }
    std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.written > b.written; }); return v;
}
std::vector<fs::path> old_drives(const fs::path& decrypt, const std::vector<fs::path>& beside) {
    std::error_code e; std::vector<fs::path> r; auto exe = [&](fs::path p) { if (fs::is_directory(p, e)) p /= "rpcs3.exe"; if (!_wcsicmp(p.filename().c_str(), L"rpcs3.exe") && fs::is_regular_file(p, e)) r.push_back(rpcs3_drive(p, "/dev_hdd0/")); }; if (!decrypt.empty()) exe(decrypt); if (r.empty() && !getenv("TMX_LOOK_ONLY_HERE")) if (const fs::path p = find_rpcs3(beside); !p.empty()) exe(p); return r;
}
std::vector<OldSave> old_saves_of(const fs::path& user) {             // user: data/user of the installation. A test version (its folder has "user" and start.txt beside the program) may lie beside it, or beside the folder it came in
    Ini i; std::string s, rpcs3, decrypt, from; if (read_file((user / "setup.ini").wstring(), s)) i.parse(s); i.find("setup", "rpcs3_from", rpcs3); i.find("setup", "decrypt", decrypt); i.find("setup", "came_from", from); const fs::path home = user.parent_path().parent_path(); std::vector<fs::path> d = old_drives(fs::u8path(rpcs3.empty() ? decrypt : rpcs3), { home }); std::error_code e;
    auto places = near_by(home); if (!from.empty()) for (auto& f : near_by(fs::u8path(from))) places.push_back(f); for (auto& f : places) if (fs::is_regular_file(f / "start.txt", e) && fs::is_directory(f / "user/dev_hdd0/home", e)) d.push_back(f / "user/dev_hdd0"); return old_saves(d);
}
bool own_save(const fs::path& user, OldSave& o) { std::error_code e; for (auto i = fs::directory_iterator(user / "dev_hdd0/home", e); !e && i != fs::directory_iterator(); i.increment(e)) if (look(i->path() / "savedata" / kName, o)) return true; return false; }
static fs::path coming(const fs::path& user) { return user / "dev_hdd0/home/00000001/savedata" / (kName + "~coming"); }
bool brought(const fs::path& user) { std::error_code e; return fs::is_directory(coming(user), e); } void take_back(const fs::path& user) { std::error_code e; fs::remove_all(coming(user), e); }
struct Quiet : rex::ui::setup::StepContext { void Progress(double) override {} void Detail(std::string) override {} bool Cancelled() const override { return false; } };
std::string bring(const OldSave& o, const fs::path& user) {
    std::error_code e; const fs::path drive = drive_of(o.at); if (o.ours) { Quiet q; OldSave own; const fs::path mine = user / "settings.ini", kept = user / "settings.ini.kept"; if (fs::exists(drive.parent_path() / "settings.ini", e) && !own_save(user, own)) fs::rename(mine, kept, e); std::string bad = bring_user(drive.parent_path(), user, q), t; if (fs::exists(mine, e)) fs::remove(kept, e); else if (fs::exists(kept, e)) fs::rename(kept, mine, e); if (bad.empty() && read_file((drive.parent_path().parent_path() / "start.txt").wstring(), t)) if (size_t a = t.find("\nbusy="); a != t.npos) { const size_t b = t.find_first_of("\r\n", a + 1); Ini i; std::string s; const std::wstring f = (user / "setup.ini").wstring(); if (read_file(f, s)) { i.parse(s); i.set("setup", "busy", t.substr(a + 6, b == t.npos ? b : b - a - 6)); write_file(f, i.text()); } } return bad; }      // from us: saves, settings, everything, and what is newer here stays. Nobody has played here yet: then the settings here are only those that a first start makes
    OldSave now; if (!look(o.at, now)) return "The saved game is not there any more, or it is damaged."; const fs::path half = coming(user), last = half.parent_path() / (kName + "~half"); fs::remove_all(last, e); fs::create_directories(last, e); if (e) return "Couldn't write below " + utf8(user) + ".";
    for (const char* n : { "PARAM.SFO", kProfile, "ICON0.PNG" }) if (fs::exists(o.at / n, e)) { fs::copy_file(o.at / n, last / n, fs::copy_options::overwrite_existing, e); if (e || !same(o.at / n, last / n)) { fs::remove_all(last, e); return "Couldn't copy " + utf8(o.at / n) + "."; } }
    const std::string was = utf8(o.at.filename()); if (was != kName) { std::string t; const std::wstring f = (last / "PARAM.SFO").wstring(); if (!read_file(f, t)) return "Couldn't read " + utf8(last) + "."; for (size_t a = 0; (a = t.find(was, a)) != t.npos; a += was.size()) t.replace(a, was.size(), kName); std::string d; if (!write_file(f, t) || !read_file((last / kProfile).wstring(), d) || !save_is_whole(t, d) || read_sfo(t)["SAVEDATA_DIRECTORY"] != kName) { fs::remove_all(last, e); return "The saved game of the other edition could not be taken over."; } }      // the same length, so nothing in the file moves
    fs::remove_all(half, e); fs::rename(last, half, e); return e ? "Couldn't write below " + utf8(user) + "." : std::string();
}
std::map<int, uint64_t> won_trophies(const std::string&) { return {}; }      // trophies of RPCS3 are not taken over yet
}
