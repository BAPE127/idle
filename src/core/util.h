#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <ctime>
#include <string>
#include <vector>
#include <map>
#include <array>
#include <algorithm>
#include <functional>
#include <memory>

typedef int64_t i64;
template <class T> static inline T clampv(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }

// Small, fast, deterministic RNG (xorshift128+). Used by combat, summoning and idle drops.
struct Rng {
    uint64_t s0, s1;
    explicit Rng(uint64_t seed = 88172645463325252ULL) { reseed(seed); }
    void reseed(uint64_t seed) {
        auto sm = [&](uint64_t& z) { z += 0x9E3779B97F4A7C15ULL; uint64_t x = z; x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL; x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL; return x ^ (x >> 31); };
        uint64_t z = seed; s0 = sm(z); s1 = sm(z); if (!s0 && !s1) s1 = 1;
    }
    uint64_t next() { uint64_t x = s0, y = s1; s0 = y; x ^= x << 23; s1 = x ^ y ^ (x >> 17) ^ (y >> 26); return s1 + y; }
    double uni() { return (next() >> 11) * (1.0 / 9007199254740992.0); }
    int range(int n) { return n <= 0 ? 0 : (int)(next() % (uint64_t)n); }
    bool chance(double p) { return uni() < p; }
};

std::string fmtNum(double v);                  // 12.3K, 4.5M ...
std::string fmtTime(i64 sec);                  // "7h 32m"
std::string strf(const char* fmt, ...);
uint32_t crc32(const void* data, size_t n);
i64 nowSec();                                  // wall clock, seconds
int dayKey(i64 t);                             // YYYYMMDD local
int weekKey(i64 t);
i64 ticksMs();                                 // monotonic ms
extern bool g_verbose;
extern bool g_devUlt;        // --ultdemo: heroes start battles with nearly full energy (presentation demos / screenshots)
extern int g_devCleared;     // --cleared N: unlock campaign up to stage N (dev screenshots only)
#define LOGF(...) do { fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } while (0)

// Battle frame-cost statistics (raw ms per frame), printed at exit when ED_PERF is set.
struct PerfStats { double sum[3] = {0, 0, 0}, mx[3] = {0, 0, 0}; long n[3] = {0, 0, 0}; void add(int k, double ms) { sum[k] += ms; n[k]++; if (ms > mx[k]) mx[k] = ms; } };
extern PerfStats g_perf;
