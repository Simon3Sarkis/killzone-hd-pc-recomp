// SHA-256 (FIPS 180-4) of a piece of memory: names a piece of the game without having it here
#pragma once
#include "rt.h"
#include <array>
#include <bit>
#include <cstring>
#include <string>
namespace tmx::rt {
inline std::array<u8, 32> sha256(const void* data, size_t bytes) {
    static constexpr u32 k[64] = { 0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
        0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624,
        0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };
    u32 h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    auto block = [&](const u8* p) {
        u32 w[64], v[8]; memcpy(v, h, sizeof v); for (u32 i = 0; i < 16; i++) w[i] = (u32)ld32(p + i * 4); auto turn = [](u32 x, int n) { return std::rotr(x, n); };
        for (u32 i = 16; i < 64; i++) w[i] = w[i - 16] + (turn(w[i - 15], 7) ^ turn(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (turn(w[i - 2], 17) ^ turn(w[i - 2], 19) ^ w[i - 2] >> 10);
        for (u32 i = 0; i < 64; i++) { const u32 a = v[7] + (turn(v[4], 6) ^ turn(v[4], 11) ^ turn(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + k[i] + w[i], b = (turn(v[0], 2) ^ turn(v[0], 13) ^ turn(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2])); memmove(v + 1, v, 28); v[4] += a; v[0] = a + b; }
        for (u32 i = 0; i < 8; i++) h[i] += v[i]; };
    const u8* p = (const u8*)data; size_t left = bytes; for (; left >= 64; left -= 64, p += 64) block(p);
    u8 last[128]{}; if (left) memcpy(last, p, left); last[left] = 0x80; const size_t size = left < 56 ? 64 : 128; st64(last + size - 8, (u64)bytes * 8); block(last); if (size == 128) block(last + 64);
    std::array<u8, 32> r; for (u32 i = 0; i < 8; i++) st32(&r[i * 4], h[i]); return r;
}
inline bool is_sha256(const void* data, size_t bytes, const char* hex) { static const char d[] = "0123456789abcdef"; std::string s; for (u8 x : sha256(data, bytes)) { s += d[x >> 4]; s += d[x & 15]; } return s == hex; }
}
