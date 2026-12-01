#pragma once
// Small, dependency-free DSP blocks. Everything is allocation-free after prepare().
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>
namespace av {
constexpr float kPi = 3.14159265358979f;
inline float clampf (float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float lerpf (float a, float b, float k) { return a + (b - a) * k; }
inline float dbToGain (float db) { return std::pow (10.f, db / 20.f); }
inline float flushDenorm (float x) { return std::fabs (x) < 1e-15f ? 0.f : x; }

struct Smooth { float y = 0, k = .001f; void set (float sr, float ms) { k = 1.f - std::exp (-1.f / (sr * ms * .001f)); } float operator() (float x) { y += (x - y) * k; return y; } };

struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    enum Type { LP, HP, BP, Peak, LowShelf, HighShelf };
    void set (Type t, float sr, float f, float q, float gainDb = 0) {
        f = clampf (f, 10.f, sr * .45f); q = std::max (.05f, q);
        float A = std::pow (10.f, gainDb / 40.f), w = 2 * kPi * f / sr, cs = std::cos (w), sn = std::sin (w), al = sn / (2 * q), a0 = 1;
        switch (t) {
            case LP: b0 = (1 - cs) / 2; b1 = 1 - cs; b2 = b0; a0 = 1 + al; a1 = -2 * cs; a2 = 1 - al; break;
            case HP: b0 = (1 + cs) / 2; b1 = -(1 + cs); b2 = b0; a0 = 1 + al; a1 = -2 * cs; a2 = 1 - al; break;
            case BP: b0 = al; b1 = 0; b2 = -al; a0 = 1 + al; a1 = -2 * cs; a2 = 1 - al; break;
            case Peak: b0 = 1 + al * A; b1 = -2 * cs; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * cs; a2 = 1 - al / A; break;
            case LowShelf: { float s = 2 * std::sqrt (A) * al; b0 = A * ((A + 1) - (A - 1) * cs + s); b1 = 2 * A * ((A - 1) - (A + 1) * cs); b2 = A * ((A + 1) - (A - 1) * cs - s); a0 = (A + 1) + (A - 1) * cs + s; a1 = -2 * ((A - 1) + (A + 1) * cs); a2 = (A + 1) + (A - 1) * cs - s; } break;
            case HighShelf: { float s = 2 * std::sqrt (A) * al; b0 = A * ((A + 1) + (A - 1) * cs + s); b1 = -2 * A * ((A - 1) + (A + 1) * cs); b2 = A * ((A + 1) + (A - 1) * cs - s); a0 = (A + 1) - (A - 1) * cs + s; a1 = 2 * ((A - 1) - (A + 1) * cs); a2 = (A + 1) - (A - 1) * cs - s; } break;
        }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0;
    }
    float operator() (float x) { float y = b0 * x + z1; z1 = flushDenorm (b1 * x - a1 * y + z2); z2 = flushDenorm (b2 * x - a2 * y); return y; }
    void reset() { z1 = z2 = 0; }
};

// Mono delay line with fractional read.
struct DelayLine {
    std::vector<float> d; int mask = 0, w = 0;
    void prepare (int minLen) { int n = 1; while (n < minLen) n <<= 1; d.assign ((size_t) n, 0.f); mask = n - 1; w = 0; }
    void push (float x) { d[(size_t) w] = x; w = (w + 1) & mask; }
    float read (float delaySamples) const { float p = (float) w - 1.f - delaySamples; while (p < 0) p += (float) (mask + 1); int i = (int) p; float f = p - (float) i; float a = d[(size_t) (i & mask)], b = d[(size_t) ((i + 1) & mask)]; return a + (b - a) * f; }
    void clear() { std::fill (d.begin(), d.end(), 0.f); }
};

// Two-head delay-line pitch shifter (cheap, characterful, works on vocals).
struct PitchShifter {
    DelayLine dl; float phase = 0, win = 2048, ratio = 1;
    void prepare (float sr) { dl.prepare ((int) (sr * .2f)); win = sr * .045f; }
    void setSemis (float s) { ratio = std::pow (2.f, s / 12.f); }
    float operator() (float x) {
        dl.push (x);
        if (std::fabs (ratio - 1.f) < 1e-4f) return dl.read (0);
        phase += (1.f - ratio) / win; phase -= std::floor (phase);
        float p2 = phase + .5f; p2 -= std::floor (p2);
        float g1 = std::sin (kPi * phase), g2 = std::sin (kPi * p2);
        return dl.read (phase * win + 2) * g1 + dl.read (p2 * win + 2) * g2;
    }
    void clear() { dl.clear(); }
};

// Freeverb-style reverb (4 combs + 2 allpasses per side).
struct Reverb {
    struct Comb { std::vector<float> b; int i = 0; float store = 0; float tick (float x, float fb, float damp) { float y = b[(size_t) i]; store = flushDenorm (y * (1 - damp) + store * damp); b[(size_t) i] = x + store * fb; if (++i >= (int) b.size()) i = 0; return y; } };
    struct All { std::vector<float> b; int i = 0; float tick (float x) { float y = b[(size_t) i]; b[(size_t) i] = x + y * .5f; if (++i >= (int) b.size()) i = 0; return y - x; } };
    Comb c[2][4]; All a[2][2];
    void prepare (float sr) {
        const int cl[4] = { 1116, 1188, 1277, 1356 }, al[2] = { 556, 441 }; float k = sr / 44100.f;
        for (int s = 0; s < 2; ++s) { for (int j = 0; j < 4; ++j) c[s][j].b.assign ((size_t) ((cl[j] + s * 23) * k), 0.f); for (int j = 0; j < 2; ++j) a[s][j].b.assign ((size_t) ((al[j] + s * 23) * k), 0.f); }
    }
    void process (float inL, float inR, float size, float damp, float& oL, float& oR) {
        float fb = .7f + size * .28f, in = (inL + inR) * .15f; float o[2] = { 0, 0 };
        for (int s = 0; s < 2; ++s) { for (auto& cb : c[s]) o[s] += cb.tick (in, fb, damp); for (auto& ap : a[s]) o[s] = ap.tick (o[s]); }
        oL = o[0]; oR = o[1];
    }
    void clear() { for (auto& s : c) for (auto& cb : s) { std::fill (cb.b.begin(), cb.b.end(), 0.f); cb.store = 0; } for (auto& s : a) for (auto& ap : s) std::fill (ap.b.begin(), ap.b.end(), 0.f); }
};

// Keeps an effect section about as loud as what went into it (so presets do not jump in volume).
struct AutoGain { float pin = 1e-4f, pout = 1e-4f, g = 1, k = .0001f, kg = .0002f; void set (float sr) { k = 1 - std::exp (-1 / (sr * .35f)); kg = 1 - std::exp (-1 / (sr * .08f)); }
    float operator() (float in, float out, float maxBoostDb = 6, float maxCutDb = -20) { pin += (in * in - pin) * k; pout += (out * out - pout) * k; float t = std::sqrt ((pin + 1e-7f) / (pout + 1e-7f)); t = clampf (t, dbToGain (maxCutDb), dbToGain (maxBoostDb)); if (pin < 1e-6f) t = std::min (t, 1.f); g += (t - g) * kg; return g; } };
struct Noise { uint32_t s = 22222; float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * (1.f / 2147483648.f); } };
struct Env { float y = 0, a = .01f, r = .0005f; void set (float sr) { a = 1 - std::exp (-1 / (sr * .004f)); r = 1 - std::exp (-1 / (sr * .12f)); } float operator() (float x) { x = std::fabs (x); y += (x - y) * (x > y ? a : r); return y; } };
}
