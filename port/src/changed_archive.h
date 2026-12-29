// An archive of the game (PSARC, packed with zlib) in which some files are changed. Nothing is written and the player's archive stays as it is, the game only reads it through this (game.view):
//   the head and its tables   from memory: size and place of what changed, more sizes of blocks
//   every other file          from the player's archive, further back by what the tables grew
//   what changed              behind the end: the changed blocks from memory, the others from the player's archive
// What is not as expected throws std::runtime_error. Tests: tests/ps2_style.py
#pragma once
#include "game.h"
#include "programs.h"
#include <algorithm>
#include <cstring>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>
namespace tmx::rt::ps2 {
using Bytes = std::vector<u8>;
inline void need(bool right, const char* what) { if (!right) throw std::runtime_error(what); }
inline u64 big(const u8* p, int n) { u64 x = 0; while (n--) x = x << 8 | *p++; return x; }
inline void put_big(u8* p, u64 x, int n) { while (n--) { p[n] = (u8)x; x >>= 8; } }
class ChangedArchive : public FileView {
public:
    struct Change { u64 at; Bytes was, now; };                        // in the unpacked file, inside one block; `was` has to stand there
    ChangedArchive(const Read& f, u64 bytes) : end(bytes), all(bytes) {
        u8 h[32]; need(f(0, h, 32) == 32, "too short"); const u64 table = big(h + 12, 4); files = (u32)big(h + 20, 4);
        need(!memcmp(h, "PSAR", 4) && !memcmp(h + 8, "zlib", 4) && big(h + 16, 4) == ROW && big(h + 24, 4) == BLOCK && files > 1 && files < 1u << 20 && 32 + ROW * (u64)files <= table && table <= std::min<u64>(bytes, 64 << 20), "not an archive that is known");
        head.resize(table); need(f(0, head.data(), table) == table, "too short"); names = unpacked(f, 0); for (u8& c : names) c = c == '\\' ? '/' : c >= 'A' && c <= 'Z' ? (u8)(c + 32) : c;
    }
    // `name` in small letters, without its folder. change: all at once, the file may grow. Each file only once, by one of these two
    void edit(const Read& f, const std::string& name, const std::function<void(Bytes&)>& change) {
        const u32 file = find(name); Bytes d = unpacked(f, file); const size_t before = blocks(d.size()); change(d); const size_t after = blocks(d.size()), more = 2 * (after - before); need(after >= before && d.size() < 512u << 20, "a file got shorter");
        const u32 first = first_of(file); head.insert(head.begin() + (ptrdiff_t)(sizes() + 2 * (first + before)), more, 0); moved += more; all += more; put_big(&head[12], head.size(), 4);      // the sizes of its new blocks stand behind its own, and all that follows moves
        for (u32 i = 0; i < files; i++) { if (const u32 k = first_of(i); k >= first + before) put_big(row(i) + 16, k + more / 2, 4); put_big(row(i) + 25, big(row(i) + 25, 5) + more, 5); }
        put_big(row(file) + 20, d.size(), 5); put_big(row(file) + 25, all, 5); for (size_t b = 0; b < after; b++) store(&d[b * BLOCK], std::min<size_t>(BLOCK, d.size() - b * BLOCK), size_at(first + b));
    }
    void change(const Read& f, const std::string& name, const std::vector<Change>& changes) {
        const u32 file = find(name); const u64 bytes = big(row(file) + 20, 5); u64 from = place_of(file); put_big(row(file) + 25, all, 5); for (auto& c : changes) need(c.was.size() == c.now.size() && c.at + c.was.size() <= bytes && c.at % BLOCK + c.was.size() <= BLOCK, "a change does not fit");
        for (u64 at = 0; at < bytes; at += BLOCK) {
            u8* size = size_at(first_of(file) + at / BLOCK); const size_t full = (size_t)std::min<u64>(BLOCK, bytes - at), packed = packed_size(size); Bytes d;
            for (auto& c : changes) if (c.at / BLOCK == at / BLOCK) { if (d.empty()) d = block(f, from, packed, full); const auto to = d.begin() + (ptrdiff_t)(c.at % BLOCK); need(std::equal(c.was.begin(), c.was.end(), to), "other bytes than expected"); std::copy(c.now.begin(), c.now.end(), to); }
            if (d.empty()) add(false, from, packed); else store(d.data(), full, size); from += packed;
        }
    }
    Bytes part(const Read& f, const std::string& name, u64 at, size_t n) {      // of a file that is not changed yet
        const u32 file = find(name); const u64 bytes = big(row(file) + 20, 5); u64 from = place_of(file); need(at + n <= bytes, "a file is too short"); Bytes o;
        for (u64 b = 0; b * BLOCK < at + n; b++) { const u64 start = b * BLOCK; const size_t packed = packed_size(size_at(first_of(file) + b)); if (start + BLOCK > at) { const Bytes d = block(f, from, packed, (size_t)std::min<u64>(BLOCK, bytes - start)); o.insert(o.end(), d.begin() + (ptrdiff_t)(at > start ? at - start : 0), d.begin() + (ptrdiff_t)std::min<u64>(d.size(), at + n - start)); } from += packed; } return o;
    }
    u64 size() const override { return all; }
    u64 read(const Read& f, u64 at, void* to, u64 bytes) const override {
        u8* o = (u8*)to; u64 done = 0;
        while (done < bytes && at < all) {
            u64 n = bytes - done, from = at - moved; const u8* memory = nullptr;
            if (at < head.size()) { n = std::min<u64>(n, head.size() - at); memory = &head[at]; } else if (at < end + moved) n = std::min(n, end + moved - at);
            else { const u64 x = at - end - moved; const Piece& p = *(std::upper_bound(pieces.begin(), pieces.end(), x, [](u64 a, const Piece& b) { return a < b.at; }) - 1); n = std::min(n, p.at + p.bytes - x); from = p.from + x - p.at; if (p.ours) memory = &tail[from]; }
            if (memory) memcpy(o + done, memory, n); else if (const u64 got = f(from, o + done, n); got < n) return done + got;
            done += n; at += n;
        } return done;
    }
private:
    static constexpr u32 ROW = 30, BLOCK = 65536; struct Piece { u64 at, bytes, from; bool ours; };      // what lies behind the end of the player's archive: out of `tail`, or out of that archive once more
    Bytes head, tail, names; std::vector<Piece> pieces; u64 end, all, moved = 0; u32 files = 0;
    static size_t blocks(size_t n) { return (n + BLOCK - 1) / BLOCK; }
    static size_t packed_size(const u8* size) { const size_t n = (size_t)big(size, 2); return n ? n : BLOCK; }
    size_t sizes() const { return 32 + ROW * (size_t)files; }
    u8* size_at(size_t k) { need(sizes() + 2 * k + 2 <= head.size(), "a wrong table"); return &head[sizes() + 2 * k]; }
    u8* row(u32 i) { return &head[32 + ROW * (size_t)i]; }
    u32 first_of(u32 i) { return (u32)big(row(i) + 16, 4); }
    u64 place_of(u32 i) { return big(row(i) + 25, 5) - moved; }
    u32 find(const std::string& name) const {
        u32 hit = 0, line = 1; for (size_t a = 0; a < names.size(); line++) { const size_t e = (size_t)(std::find(names.begin() + (ptrdiff_t)a, names.end(), '\n') - names.begin()); std::string s((const char*)&names[a], e - a); if (s.ends_with('\r')) s.pop_back(); if (s.substr(s.rfind('/') + 1) == name) { need(!hit, "a file is there twice"); hit = line; } a = e + 1; }
        need(hit && hit < files, "a file is missing"); return hit;
    }
    void add(bool ours, u64 from, u64 n) { if (!pieces.empty() && pieces.back().ours == ours && pieces.back().from + pieces.back().bytes == from) pieces.back().bytes += n; else pieces.push_back({ all - end - moved, n, from, ours }); all += n; }
    void store(const u8* d, size_t n, u8* size) {                     // a whole block stands there as it is (size 0). A shorter one, the last, is packed in the game's own archive: here it gets zlib's head and sum, but is not made smaller
        const size_t from = tail.size(); const bool packed = n + 11 < BLOCK;
        if (packed) { u8 h[7] = { 0x78, 1, 1, (u8)n, (u8)(n >> 8), (u8)~n, (u8)(~n >> 8) }; tail.insert(tail.end(), h, h + 7); } tail.insert(tail.end(), d, d + n);
        if (packed) { u32 a = 1, b = 0; for (size_t i = 0; i < n; i++) { a = (a + d[i]) % 65521; b = (b + a) % 65521; } u8 sum[4]; put_big(sum, b << 16 | a, 4); tail.insert(tail.end(), sum, sum + 4); }
        put_big(size, (tail.size() - from) % BLOCK, 2); add(true, from, tail.size() - from);
    }
    static Bytes block(const Read& f, u64 at, size_t packed, size_t full) { Bytes in(packed), o(full); need(f(at, in.data(), packed) == packed, "too short"); if (packed == full) return in; need(gpu::inflate(in.data(), packed, o.data(), full), "a damaged block"); return o; }
    Bytes unpacked(const Read& f, u32 file) {
        const u64 bytes = big(row(file) + 20, 5); u64 from = place_of(file); need(bytes <= 512u << 20, "a file is too long"); Bytes o; o.reserve(bytes);
        for (u32 k = first_of(file); o.size() < bytes; k++) { const size_t packed = packed_size(size_at(k)); const Bytes d = block(f, from, packed, (size_t)std::min<u64>(BLOCK, bytes - o.size())); o.insert(o.end(), d.begin(), d.end()); from += packed; } return o;
    }
};
}
