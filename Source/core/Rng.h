#pragma once
#include <cstdint>
#include <vector>
#include <cmath>
namespace av {
// Small, fast, deterministic random generator (PCG32). Same seed gives the same MIDI on every machine.
struct Rng {
    uint64_t state = 0x853c49e6748fea9bULL, inc = 0xda3e39cb94b95bdbULL;
    explicit Rng (uint64_t seed = 1, uint64_t seq = 54) { state = 0; inc = (seq << 1u) | 1u; next(); state += seed; next(); }
    uint32_t next() { uint64_t o = state; state = o * 6364136223846793005ULL + inc; uint32_t x = (uint32_t) (((o >> 18u) ^ o) >> 27u); uint32_t r = (uint32_t) (o >> 59u); return (x >> r) | (x << ((-r) & 31)); }
    double uni() { return next() * (1.0 / 4294967296.0); }
    bool chance (double p) { return uni() < p; }
    int range (int lo, int hi) { return hi <= lo ? lo : lo + (int) (uni() * (hi - lo + 1)); } // inclusive
    double rangef (double lo, double hi) { return lo + uni() * (hi - lo); }
    template <typename T> const T& pick (const std::vector<T>& v) { return v[(size_t) (uni() * v.size()) % v.size()]; }
};
inline uint64_t hashMix (uint64_t a, uint64_t b) { uint64_t x = a * 0x9E3779B97F4A7C15ULL ^ (b + 0x632BE59BD9B4E019ULL + (a << 6) + (a >> 2)); x ^= x >> 31; x *= 0xBF58476D1CE4E5B9ULL; x ^= x >> 27; return x; }
}
