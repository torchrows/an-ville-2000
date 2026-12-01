#include "MidiGen.h"
#include "Rng.h"
#include <algorithm>
#include <cstring>
namespace av {
static const int SC[NumScales][8] = {
    {0,2,3,5,7,8,10,7}, {0,1,3,5,7,8,10,7}, {0,2,3,5,7,8,11,7}, {0,2,3,5,7,9,10,7}, {0,2,4,5,7,9,11,7}, {0,2,4,5,7,9,10,7},
    {0,2,4,6,7,9,11,7}, {0,3,5,7,10,0,0,5}, {0,2,4,7,9,0,0,5}, {0,1,4,5,7,8,10,7}, {0,1,3,5,6,8,10,7}, {0,2,4,6,8,10,0,6} };
static const char* NOTE[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
const char* scaleName (int s) { static const char* n[] = { "minor","phrygian","harmonic minor","dorian","major","mixolydian","lydian","minor pentatonic","major pentatonic","phrygian dominant","locrian","whole tone" }; return n[s]; }
std::string keyName (int r, int s) { return std::string (NOTE[((r % 12) + 12) % 12]) + " " + scaleName (s); }
const char* complexityName (float c) { return c < .2f ? "simple" : c < .4f ? "solid" : c < .6f ? "genius" : c < .8f ? "advanced" : "surprisingly unique"; }
static int scaleLen (int s) { return SC[s][7]; }
// pitch of scale degree d (can be negative / beyond octave) above root midi base
static int deg (int base, int s, int d) { int n = scaleLen (s); int o = (d >= 0 ? d / n : -((-d + n - 1) / n)); int i = d - o * n; return base + o * 12 + SC[s][i]; }
static int nearestInScale (int p, int root, int s) { for (int k = 0; k < 12; ++k) for (int sg : {-1, 1}) { int q = p + sg * k; int pc = ((q - root) % 12 + 12) % 12; int n = scaleLen (s); for (int i = 0; i < n; ++i) if (SC[s][i] == pc) return q; } return p; }

struct Ctx {
    const Style* st; GenParams P; Rng* r; int root, scale, bars, bpm, bar = PPQ * 4, s16 = PPQ / 4; float cx;
    std::vector<int> prog;            // scale degree per bar
    std::vector<std::vector<int>> chordTones; // pitch classes offsets per bar (relative to root, absolute semitones)
    std::vector<int> kickSteps;       // ticks of kicks in first 2 bars (for 808 follow)
    std::vector<Note> out;
    void add (int start, int len, int pitch, int vel) {
        if (start < 0 || start >= bars * bar) return;
        len = std::max (6, std::min (len, bars * bar - start));
        // swing the off sixteenths
        if (st->swing > 0 && (start % (2 * s16)) == s16) start += (int) (st->swing * s16);
        vel = std::max (1, std::min (127, vel));
        pitch = std::max (0, std::min (127, pitch));
        out.push_back ({ start, len, pitch, vel });
    }
    int hv (int v, int spread = 10) { return v + r->range (-spread, spread); }
};

// ---------------- harmony ----------------
static void buildHarmony (Ctx& c, Rng& hr) {
    const bool major = (c.scale == Major || c.scale == Lydian || c.scale == Mixolydian || c.scale == MajPenta);
    std::vector<std::vector<int>> pool = major
        ? std::vector<std::vector<int>> { {0,4,5,3}, {0,5,3,4}, {3,0,4,5}, {0,3,5,4}, {0,2,3,4}, {3,4,2,5}, {0,0,3,3}, {5,3,0,4} }
        : std::vector<std::vector<int>> { {0,5,2,6}, {0,3,4,0}, {0,5,3,4}, {0,6,5,6}, {0,2,5,4}, {0,0,5,5}, {0,1,0,6}, {5,6,0,0}, {0,3,0,4}, {0,6,3,4} };
    auto p = hr.pick (pool);
    if (c.st->feel == Feel::Techno || c.st->feel == Feel::Rage) { if (hr.chance (.6)) p = { 0, 0, hr.chance (.5) ? 1 : 5, 0 }; }
    if (c.cx > .55f && hr.chance (.6)) p[hr.range (1, 3)] += hr.range (-2, 2);
    c.prog.clear(); c.chordTones.clear();
    int n = scaleLen (c.scale);
    for (int b = 0; b < c.bars; ++b) {
        int d = p[b % p.size()];
        if (c.bars >= 8 && b >= 4 && c.cx > .35f && hr.chance (.35)) d = (d + hr.pick (std::vector<int>{ 2, 4, 5 })) % n;
        c.prog.push_back (d);
        std::vector<int> ct;
        int ext = c.st->chord;
        auto tone = [&] (int k) { return deg (0, c.scale, d + k); };
        if (n < 7) { ct = { tone (0), tone (2), tone (3) }; }
        else if (ext == 3) ct = { tone (0), tone (0) + 7, tone (0) + 12 };            // power
        else if (ext == 4) ct = { tone (0), tone (3), tone (4) };                     // sus4-ish
        else { ct = { tone (0), tone (2), tone (4) }; if (ext >= 1 || c.cx > .45f) ct.push_back (tone (6)); if (ext >= 2 || c.cx > .7f) ct.push_back (tone (8)); if (ext == 5) ct.push_back (tone (0) + 1); }
        // "surprisingly unique": borrowed / chromatic colour notes
        if (c.cx > .82f && hr.chance (.5)) { int k = hr.range (0, (int) ct.size() - 1); ct[k] += hr.chance (.5) ? 1 : -1; }
        c.chordTones.push_back (ct);
    }
}

// ---------------- drums ----------------
enum DV { DK, DS, DC, DH, DO, DCR, DP, DRIM };
static int gm (int v) { static const int m[] = { 36, 38, 39, 42, 46, 49, 47, 37 }; return m[v]; }
struct DrumOut { std::vector<std::pair<int, Note>> v; };

static void drumKit (Ctx& c, std::vector<std::pair<int, Note>>& D) {
    Rng& r = *c.r; const Style& st = *c.st; const int S = c.s16, B = c.bar; float cx = c.cx;
    auto hit = [&] (int voice, int t, int vel, int len = 0) { if (t < 0 || t >= c.bars * B) return; D.push_back ({ voice, { t, len ? len : S, 60, std::max (1, std::min (127, vel)) } }); };
    Feel f = st.feel;
    const bool halftime = (f == Feel::Trap || f == Feel::Rage || f == Feel::Plugg || f == Feel::Drill || f == Feel::Hyper);
    // kick template (16 steps, 2 bars) built once and varied per bar
    std::vector<int> k1, k2;
    auto rnd = [&] (std::vector<int> base, float add) { std::vector<int> o = base; for (int s = 0; s < 16; ++s) if (std::find (o.begin(), o.end(), s) == o.end() && s % 4 != 0 && r.chance (add)) o.push_back (s); return o; };
    switch (f) {
        case Feel::House: case Feel::Techno: case Feel::Dance: k1 = { 0, 4, 8, 12 }; if (cx > .6f && r.chance (.4)) k1.push_back (r.pick (std::vector<int>{ 3, 7, 11, 14, 15 })); k2 = k1; break;
        case Feel::Jersey: k1 = r.pick (std::vector<std::vector<int>> { { 0, 4, 8, 11, 14 }, { 0, 3, 6, 8, 11, 14 }, { 0, 4, 7, 10, 12, 14 } }); k2 = r.chance (.5) ? k1 : std::vector<int>{ 0, 2, 4, 8, 10, 11, 12, 14 }; break;
        case Feel::BoomBap: k1 = rnd ({ 0, 10 }, st.kickBusy * .25f); k2 = rnd ({ 0, 7, 10 }, st.kickBusy * .25f); break;
        case Feel::Rock: case Feel::Indie: case Feel::Psych: k1 = rnd ({ 0, 8 }, st.kickBusy * .2f); k2 = rnd ({ 0, 6, 8 }, st.kickBusy * .2f); break;
        case Feel::PostPunk: k1 = { 0, 4, 8, 12 }; if (r.chance (.5)) k1 = { 0, 2, 8, 10 }; k2 = k1; break;
        case Feel::Funk: k1 = rnd ({ 0, 3, 8 }, .2f); k2 = rnd ({ 0, 6, 10 }, .25f); break;
        case Feel::AltRnB: k1 = rnd ({ 0 }, .18f); k2 = rnd ({ 0, 11 }, .15f); break;
        case Feel::Ambient: for (int s = 0; s < 16; ++s) { if (r.chance (.18)) k1.push_back (s); if (r.chance (.18)) k2.push_back (s); } if (k1.empty()) k1 = { 0 }; break;
        case Feel::Drill: k1 = r.pick (std::vector<std::vector<int>> { { 0, 6, 11 }, { 0, 3, 10, 13 }, { 0, 7, 10 } }); k2 = r.pick (std::vector<std::vector<int>> { { 2, 6, 11, 14 }, { 0, 6, 9 }, { 3, 10, 12 } }); break;
        default: { // trap family halftime: 16 steps = 1 bar, snare on step 8
            std::vector<std::vector<int>> T { { 0, 7, 10 }, { 0, 3, 10, 11 }, { 0, 6, 11 }, { 0, 10, 13 }, { 0, 2, 7, 10 }, { 0, 3, 6, 10 } };
            k1 = T[r.range (0, (int) T.size() - 1)]; k2 = T[r.range (0, (int) T.size() - 1)];
            if (f == Feel::Rage || f == Feel::Hyper) { k1.push_back (r.pick (std::vector<int>{ 4, 12, 14 })); k2.push_back (r.pick (std::vector<int>{ 4, 12, 15 })); }
            k1 = rnd (k1, st.kickBusy * .08f * (1 + cx)); k2 = rnd (k2, st.kickBusy * .1f * (1 + cx));
        }
    }
    c.kickSteps.clear();
    for (int b = 0; b < c.bars; ++b) {
        auto& K = (b % 2 == 0) ? k1 : k2; const int o = b * B; const bool last = (b == c.bars - 1);
        for (int s : K) { int t = o + s * S; hit (DK, t, c.hv (112)); if (b < 2) c.kickSteps.push_back (t); }
        // kick ratchets / displacement at higher complexity
        if (cx > .55f && r.chance (cx * .5)) { int s = r.pick (std::vector<int>{ 5, 13, 15 }); hit (DK, o + s * S, c.hv (92)); if (cx > .8f && r.chance (.5)) hit (DK, o + s * S + S / 2, c.hv (78)); }
        // snares / claps
        std::vector<int> sn;
        if (halftime) sn = { 8 }; else if (f == Feel::Ambient) sn = { r.pick (std::vector<int>{ 6, 8, 10 }) }; else if (f == Feel::Jersey) sn = { 4, 12 }; else sn = { 4, 12 };
        if (f == Feel::Drill) sn = { 8, (b % 2) ? 14 : 15 };
        if (f == Feel::AltRnB && r.chance (.5)) sn = { 8 };
        for (int s : sn) { hit (DS, o + s * S, c.hv (110)); hit (DC, o + s * S, c.hv (104)); }
        if (f == Feel::Jersey && r.chance (.6)) hit (DC, o + 10 * S, c.hv (90));
        if (halftime && cx > .3f && r.chance (.25 + cx * .3)) hit (DC, o + r.pick (std::vector<int>{ 6, 14, 15 }) * S, c.hv (80));
        // ghost snares
        if (st.ghost > .2f) for (int s = 1; s < 16; s += 2) if (r.chance (st.ghost * .22 * (0.4 + cx))) hit (DS, o + s * S, c.hv (42, 8));
        // hats
        if (f == Feel::Techno || f == Feel::House || f == Feel::Dance) { for (int q = 0; q < 4; ++q) hit (DO, o + (q * 4 + 2) * S, c.hv (90), S * 2); }
        int div = (st.hatBusy > .6f || f == Feel::Funk) ? 1 : 2; // 16ths or 8ths
        if (f == Feel::AltRnB || f == Feel::Ambient) div = 2;
        for (int s = 0; s < 16; s += div) {
            if (f == Feel::Ambient && !r.chance (.5)) continue;
            int t = o + s * S; int vel = (s % 4 == 0) ? 96 : (s % 2 == 0 ? 78 : 62);
            // rolls: 1/16 triplets, 1/32, ratchets
            if (st.hatRoll > 0 && s % 4 != 0 && r.chance (st.hatRoll * (.12 + cx * .35))) {
                int kind = r.range (0, cx > .7f ? 4 : 2); int span = (kind == 4 ? 2 : 1) * S * (r.chance (.5) ? 2 : 1);
                int sub = kind == 0 ? S * 2 / 3 : kind == 1 ? S / 2 : kind == 2 ? S / 3 : kind == 3 ? S * 2 / 5 : S / 4;
                for (int x = 0, n = 0; x < span; x += sub, ++n) hit (DH, t + x, c.hv (70 + (n % 2) * 12 + (kind == 2 ? n * 3 : 0), 6), sub);
                s += (span / S) - div; if (s < 0) s = 0; continue;
            }
            if (f == Feel::Funk && s % 4 == 2 && r.chance (.3)) { hit (DO, t, c.hv (88), S * 2); continue; }
            hit (DH, t, c.hv (vel, 8));
        }
        if ((f == Feel::Rock || f == Feel::Indie || f == Feel::Psych || f == Feel::Trap || f == Feel::Rage) && r.chance (.12 + cx * .2)) hit (DO, o + 14 * S, c.hv (86), S * 2);
        // crash on phrase start
        if (b % 4 == 0) hit (DCR, o, c.hv (105), B);
        else if (b % 2 == 0 && cx > .35f && r.chance (.6)) hit (DCR, o, c.hv (92), B);
        if (cx > .7f && r.chance (.35)) { int s = r.pick (std::vector<int>{ 6, 10, 14 }); hit (DCR, o + s * S, c.hv (88), S * 2); if (cx > .85f) hit (DCR, o + s * S + S, c.hv (70), S); }
        // percs
        float pd = .08f + cx * .18f + (f == Feel::Funk || f == Feel::House || f == Feel::Techno ? .15f : 0);
        if (cx > .75f) { // polyrhythmic 3-over-4 perc line
            for (int t = 0; t < B; t += S * 3) hit (DP, o + t, c.hv (74));
        } else for (int s = 0; s < 16; ++s) if (s % 4 != 0 && r.chance (pd)) hit (r.chance (.5) ? DP : DRIM, o + s * S, c.hv (70));
        // fills at the end of phrases
        if (last || (b % 4 == 3 && r.chance (.5))) {
            if (cx > .25f) {
                int n = 4 + (int) (cx * 6); int start = o + B - n * (S / (cx > .6f ? 2 : 1));
                int stp = S / (cx > .6f ? 2 : 1);
                for (int i = 0; i < n; ++i) hit (halftime ? DS : (i % 2 ? DP : DS), start + i * stp, 60 + i * 6);
                if (cx > .85f) for (int i = 0; i < 5; ++i) hit (DK, o + B - S * 2 + i * (S * 2 / 5), 70 + i * 8);
            }
        }
    }
}

static void drums (Ctx& c, int role) {
    std::vector<std::pair<int, Note>> D; drumKit (c, D);
    auto want = [&] (int v) {
        switch (role) {
            case RDrums: return true; case RKick: return v == DK; case RHats: return v == DH || v == DO; case RClaps: return v == DC;
            case RSnares: return v == DS; case RCrash: return v == DCR; case RPercs: return v == DP || v == DRIM; default: return false; }
    };
    for (auto& [v, n] : D) {
        if (!want (v)) continue;
        int p = 60;
        if (role == RDrums && c.P.drumMap == 1) p = gm (v);
        else if (role == RDrums) { static const int m[] = { 60, 62, 61, 66, 68, 73, 64, 63 }; p = m[v]; } // C5 kit for FPC-style layout in FL
        else if (role == RHats && v == DO) p = 60;
        else if (role == RPercs) p = (v == DRIM) ? 60 : 60 + (c.cx > .5f ? c.r->pick (std::vector<int>{ 0, 2, 5, 7 }) : 0);
        c.add (n.start, n.len, p, n.vel);
    }
}

// ---------------- 808 / bass ----------------
static void bass (Ctx& c) {
    Rng& r = *c.r; const Style& st = *c.st; Feel f = st.feel; const int S = c.s16, B = c.bar;
    const int base = 48 + c.root; // FL "C4" octave: one octave under an 808 sample tuned to C5
    const bool trapish = (f == Feel::Trap || f == Feel::Rage || f == Feel::Plugg || f == Feel::Drill || f == Feel::Hyper || f == Feel::AltRnB || f == Feel::BoomBap);
    if (c.kickSteps.empty()) { std::vector<std::pair<int, Note>> D; Rng tmp = r; Ctx cc = c; cc.r = &tmp; drumKit (cc, D); c.kickSteps = cc.kickSteps; }
    for (int b = 0; b < c.bars; ++b) {
        const int o = b * B; int rootP = base + c.chordTones[b][0]; while (rootP > base + 7) rootP -= 12;
        if (trapish) {
            std::vector<int> ks; for (int t : c.kickSteps) if ((t / B) == (b % 2)) ks.push_back (t % B);
            std::sort (ks.begin(), ks.end()); ks.erase (std::unique (ks.begin(), ks.end()), ks.end());
            if (ks.empty() || ks[0] != 0) ks.insert (ks.begin(), 0);
            for (size_t i = 0; i < ks.size(); ++i) {
                int t = o + ks[i], end = (i + 1 < ks.size()) ? o + ks[i + 1] : o + B; int p = rootP;
                if (i > 0 && r.chance (.18 + c.cx * .35)) p += r.pick (std::vector<int>{ 12, 7, -5, 12, c.cx > .7f ? 1 : 12, c.cx > .7f ? 6 : 10 });
                p = nearestInScale (p, c.root, c.scale);
                const bool glide = (end - t) >= S * 4 && r.chance (st.glide * (.4 + c.cx * .6));
                if (!glide) { c.add (t, end - t - 2, p, c.hv (110, 6)); continue; }
                int gp = nearestInScale (p + r.pick (std::vector<int>{ 12, -12, 7, 5, -7, 3 }), c.root, c.scale); int gt = end - S * 2;
                c.add (t, gt - t + S / 2, p, c.hv (110, 6));        // overlap = slide in FL (turn on Porta / slide on the 808)
                c.add (gt, end - gt - 2, gp, c.hv (100, 6));
            }
        } else if (f == Feel::House || f == Feel::Dance || f == Feel::Techno) {
            for (int q = 0; q < 4; ++q) { int t = o + q * 4 * S + 2 * S; int p = rootP + 12 + ((c.cx > .5f && r.chance (.3)) ? r.pick (std::vector<int>{ 7, 12, -2 }) : 0); c.add (t, S * 2 - 4, nearestInScale (p, c.root, c.scale), c.hv (104)); if (f == Feel::Techno && c.cx > .4f) c.add (t + S, S - 2, rootP + 12, c.hv (80)); }
        } else if (f == Feel::Funk) {
            std::vector<int> pat = r.pick (std::vector<std::vector<int>> { { 0, 3, 6, 8, 10, 11, 14 }, { 0, 2, 7, 8, 10, 13 }, { 0, 4, 6, 9, 10, 12, 15 } });
            for (int s : pat) { int p = rootP + 12 + ((s % 4 == 2 || s % 4 == 3) && r.chance (.5) ? 12 : 0); if (c.cx > .5f && r.chance (.2)) p += r.pick (std::vector<int>{ 7, 10, 3 }); c.add (o + s * S, S - 3, nearestInScale (p, c.root, c.scale), c.hv (s % 4 == 0 ? 112 : 92)); }
        } else { // rock / post punk / indie / psych / ambient: driving eighths on the root
            int step = (f == Feel::Ambient) ? 8 : 2;
            for (int s = 0; s < 16; s += step) { int p = rootP + 12; if (c.cx > .45f && s == 14 && r.chance (.5)) p = nearestInScale (rootP + 12 + c.chordTones[(b + 1) % c.bars][0] - c.chordTones[b][0] - 1, c.root, c.scale); c.add (o + s * S, step * S - 4, p, c.hv (s % 4 == 0 ? 108 : 94)); }
        }
    }
}

// ---------------- chords / piano / pads ----------------
static std::vector<int> voicing (Ctx& c, int b, int center, bool spread) {
    std::vector<int> v; for (int pc : c.chordTones[b]) { int p = center - 6 + (((c.root + pc) - (center - 6)) % 12 + 12) % 12; v.push_back (p); }
    std::sort (v.begin(), v.end()); v.erase (std::unique (v.begin(), v.end()), v.end());
    if (spread && v.size() > 2) { v[0] -= 12; v.back() += (c.cx > .5f ? 12 : 0); }
    return v;
}
static void chords (Ctx& c, int role) {
    Rng& r = *c.r; const Style& st = *c.st; const int S = c.s16, B = c.bar;
    int rhythm = st.chordRhythm; if (role == RSynth) rhythm = 0; if (role == RPiano && rhythm == 3) rhythm = 1;
    for (int b = 0; b < c.bars; ++b) {
        const int o = b * B; auto v = voicing (c, b, role == RSynth ? 64 : 62, role == RSynth || c.cx > .5f);
        auto play = [&] (int t, int len, int vel, int strum = 0) { for (size_t i = 0; i < v.size(); ++i) c.add (t + (int) i * strum, len - (int) i * strum, v[i], c.hv (vel - (int) i * 2, 6)); };
        switch (rhythm) {
            case 0: play (o, B, 84, role == RPiano ? 3 : 0); if (role == RPiano) { c.add (o, B, v[0] - 12, c.hv (80)); } break;
            case 1: { std::vector<int> pat = r.pick (std::vector<std::vector<int>> { { 0, 6, 12 }, { 0, 3, 10 }, { 0, 10 }, { 0, 7, 8, 14 } }); for (int s : pat) play (o + s * S, S * 2 - 6, 96); } break;
            case 2: for (int q = 0; q < 4; ++q) play (o + (q * 4 + 2) * S, S * 2 - 4, 92); if (c.cx > .45f) play (o + 7 * S, S - 2, 76); break;
            case 3: for (int s = 0; s < 16; s += 2) play (o + s * S, S * 2 - 4, (s % 4 == 0) ? 96 : 76); break;
            case 4: for (int s : { 0, 3, 6, 8, 11, 14 }) play (o + s * S, S * 3 - 4, s % 8 == 0 ? 100 : 84, 4); break;
            case 5: for (int s : { 0, 3, 6, 10, 12 }) play (o + s * S, S - 3, 98); break;
        }
        if (role == RPiano && c.cx > .3f) { // broken left hand + top-note melody
            int lh = v[0] - 12; for (int s = 0; s < 16; s += (c.cx > .6f ? 2 : 4)) c.add (o + s * S, S * 2, lh + ((s / 2) % 3 == 1 ? 7 : (s / 2) % 3 == 2 ? 12 : 0), c.hv (70));
            if (c.cx > .55f) { int top = v.back() + 12; for (int s : { 4, 7, 10 }) if (r.chance (.6)) c.add (o + s * S, S * 2, nearestInScale (top + r.range (-3, 3), c.root, c.scale), c.hv (78)); }
        }
    }
}

// ---------------- melodies ----------------
static void melody (Ctx& c, int role) {
    Rng& r = *c.r; const Style& st = *c.st; const int S = c.s16, B = c.bar; float cx = c.cx;
    int base = 12 * (st.leadOct + 1) + c.root; if (role == RBackLead) base -= (r.chance (.5) ? 12 : 0); if (role == RPluck) base += 0;
    float busy = st.leadBusy * (role == RBackLead ? .55f : role == RPluck ? 1.25f : 1.f) * (0.75f + cx * .5f);
    // motif: rhythm + contour over one bar (or half bar for plucks)
    int motifLen = (role == RPluck || st.feel == Feel::Rage) ? 8 : 16;
    std::vector<int> rhythm; for (int s = 0; s < motifLen; ++s) { float p = busy * (s % 4 == 0 ? 1.1f : s % 2 == 0 ? .75f : .45f); if (cx > .7f && s % 3 == 0) p += .2f; if (r.chance (p)) rhythm.push_back (s); }
    if (rhythm.empty()) rhythm = { 0, motifLen / 2 };
    std::vector<int> contour; int d = r.range (0, 4); for (size_t i = 0; i < rhythm.size(); ++i) { contour.push_back (d); int stp = r.pick (std::vector<int>{ -1, 1, -2, 2, 0, 1, -1 }); if (cx > .5f && r.chance (.25)) stp *= 2; if (cx > .8f && r.chance (.25)) stp = r.pick (std::vector<int>{ 4, -5, 6 }); d = std::max (-4, std::min (9, d + stp)); }
    for (int b = 0; b < c.bars; ++b) {
        const int o = b * B; const bool answer = (b % 2 == 1);
        for (int rep = 0; rep < 16 / motifLen; ++rep) for (size_t i = 0; i < rhythm.size(); ++i) {
            int s = rhythm[i] + rep * motifLen; if (answer && cx > .3f && s >= 12 && r.chance (.5)) continue;
            int dd = contour[i] + (answer && r.chance (.5) ? -1 : 0);
            if (cx > .45f && b % 4 == 3 && i + 1 == rhythm.size()) dd += r.pick (std::vector<int>{ 2, 4, -3 });
            int p = deg (base, c.scale, dd);
            // pull strong beats toward chord tones
            if (s % 4 == 0) { int best = p, bd = 99; for (int pc : c.chordTones[b]) for (int oc = -1; oc <= 1; ++oc) { int q = base + pc + oc * 12; if (std::abs (q - p) < bd) { bd = std::abs (q - p); best = q; } } if (bd <= 2) p = best; }
            if (cx > .8f && r.chance (.12)) p += r.chance (.5) ? 1 : -1; // chromatic surprise
            int next = (i + 1 < rhythm.size()) ? rhythm[i + 1] + rep * motifLen : 16 + rep * motifLen;
            int len = role == RPluck ? S - 4 : std::max (S - 4, (next - s) * S - (r.chance (.3) ? S : 6));
            if (role == RBackLead) { p = nearestInScale (p - (r.chance (.5) ? 3 : 4), c.root, c.scale); len = std::max (len, S * 3); if (r.chance (.35)) continue; }
            c.add (o + s * S, len, p, c.hv (s % 4 == 0 ? 100 : 84));
            if (cx > .6f && role == RLead && r.chance (.15)) c.add (o + s * S, len, p + 12, c.hv (70));
        }
        if (cx > .5f && role != RPluck && r.chance (.5)) { contour[r.range (0, (int) contour.size() - 1)] += r.pick (std::vector<int>{ -2, 2, 3 }); }
    }
}
static void arp (Ctx& c) {
    Rng& r = *c.r; const int S = c.s16, B = c.bar; float cx = c.cx;
    int type = r.range (0, cx > .6f ? 5 : 3); int sub = (cx > .7f && r.chance (.4)) ? S * 2 / 3 : S; int oct = (cx > .4f) ? 2 : 1;
    for (int b = 0; b < c.bars; ++b) {
        auto v = voicing (c, b, 12 * (c.st->leadOct + 1), false); std::vector<int> seq;
        for (int o = 0; o < oct; ++o) for (int p : v) seq.push_back (p + 12 * o);
        if (type == 1) std::reverse (seq.begin(), seq.end());
        if (type == 2) { auto d = seq; std::reverse (d.begin(), d.end()); seq.insert (seq.end(), d.begin() + 1, d.end() - 1); }
        if (type == 4) { std::vector<int> pd; for (int p : seq) { pd.push_back (seq[0] - 12); pd.push_back (p); } seq = pd; }
        int n = 0;
        for (int t = 0; t < B; t += sub, ++n) {
            int p = (type == 3) ? seq[r.range (0, (int) seq.size() - 1)] : type == 5 ? seq[(n * 3) % seq.size()] + ((n / 5) % 2 ? 12 : 0) : seq[n % seq.size()];
            c.add (b * B + t, sub - 3, p, c.hv ((t % (S * 4)) == 0 ? 96 : 78));
        }
    }
}
static void sample (Ctx& c) {
    Rng& r = *c.r; const int S = c.s16, B = c.bar; float cx = c.cx;
    // notes C5..D#6 (60..75) = slices of a chopped sample (FL Slicex / Fruity Slicer layout)
    int nSl = 8 + (int) (cx * 8);
    std::vector<int> pat; for (int s = 0; s < 16; ++s) if (s % 4 == 0 || r.chance (.25 + cx * .3)) pat.push_back (s);
    std::vector<int> sl; for (size_t i = 0; i < pat.size(); ++i) sl.push_back (r.range (0, nSl - 1));
    for (int b = 0; b < c.bars; ++b) for (size_t i = 0; i < pat.size(); ++i) {
        int s = pat[i], next = (i + 1 < pat.size()) ? pat[i + 1] : 16; int slice = sl[i];
        if (b % 2 && cx > .35f && r.chance (.3)) slice = r.range (0, nSl - 1);
        if (cx > .6f && r.chance (.18)) { for (int k = 0; k < 4; ++k) c.add (b * B + s * S + k * S / 4, S / 4 - 2, 60 + slice, 90 - k * 6); continue; } // stutter
        c.add (b * B + s * S, (next - s) * S - 4, 60 + slice, c.hv (96));
    }
}

GenResult generate (const GenParams& P) {
    const auto& ST = styles(); const Style& st = ST[std::min ((size_t) P.style, ST.size() - 1)];
    Rng hr (hashMix (P.seed, (uint64_t) P.style * 7919 + 1));
    Ctx c; c.st = &st; c.P = P; c.cx = std::max (0.f, std::min (1.f, P.complexity)); c.bars = P.bars < 1 ? 1 : P.bars > 16 ? 16 : P.bars;
    c.scale = P.scale >= 0 ? P.scale : hr.pick (st.scales);
    c.root = P.root >= 0 ? P.root : hr.range (0, 11);
    c.bpm = P.bpm > 0 ? P.bpm : hr.range (st.bpmLo, st.bpmHi);
    buildHarmony (c, hr);
    // drums share one random stream so every drum role from one seed locks together
    Rng dr (hashMix (P.seed, (uint64_t) P.style * 31 + 777));
    Rng rr (hashMix (P.seed, (uint64_t) P.role * 1009 + (uint64_t) P.style * 131));
    c.r = &dr;
    if (roleIsDrum (P.role)) drums (c, P.role);
    else {
        { std::vector<std::pair<int, Note>> D; drumKit (c, D); } // fills kickSteps from the shared drum stream
        c.r = &rr;
        switch (P.role) {
            case R808: bass (c); break; case RChords: case RPiano: case RSynth: chords (c, P.role); break;
            case RArp: arp (c); break; case RSample: sample (c); break; default: melody (c, P.role); break;
        }
    }
    if (c.out.empty()) c.out.push_back ({ 0, PPQ, roleIsDrum (P.role) ? 60 : 48 + c.root + c.chordTones[0][0], 100 }); // never hand back an empty file
    if (P.octave && !roleIsDrum (P.role)) for (auto& n : c.out) n.pitch = std::max (0, std::min (127, n.pitch + 12 * P.octave));
    std::sort (c.out.begin(), c.out.end(), [] (const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    GenResult g; g.notes = std::move (c.out); g.bpm = c.bpm; g.root = c.root; g.scale = c.scale; g.bars = c.bars; g.keyName = keyName (c.root, c.scale);
    g.name = st.name + " - " + roleNames()[P.role] + " - " + g.keyName + " - " + std::to_string (g.bpm) + "bpm";
    return g;
}

// ---------------- Standard MIDI File writer ----------------
static void vlq (std::vector<uint8_t>& o, uint32_t v) { uint8_t b[5]; int n = 0; b[n++] = v & 0x7f; while (v >>= 7) b[n++] = 0x80 | (v & 0x7f); while (n) o.push_back (b[--n]); }
std::vector<uint8_t> writeSmf (const GenResult& g, const std::string& trackName) {
    struct Ev { int t; int ord; uint8_t a, b, c; };
    std::vector<Ev> ev; for (auto& n : g.notes) { ev.push_back ({ n.start + n.len, 0, 0x80, (uint8_t) n.pitch, 0 }); ev.push_back ({ n.start, 1, 0x90, (uint8_t) n.pitch, (uint8_t) n.vel }); }
    std::stable_sort (ev.begin(), ev.end(), [] (const Ev& x, const Ev& y) { return x.t != y.t ? x.t < y.t : x.ord < y.ord; });
    std::vector<uint8_t> tr;
    auto meta = [&] (uint8_t type, const std::vector<uint8_t>& d) { tr.push_back (0); tr.push_back (0xff); tr.push_back (type); vlq (tr, (uint32_t) d.size()); tr.insert (tr.end(), d.begin(), d.end()); };
    meta (0x03, std::vector<uint8_t> (trackName.begin(), trackName.end()));
    uint32_t us = (uint32_t) (60000000.0 / std::max (1, g.bpm)); meta (0x51, { (uint8_t) (us >> 16), (uint8_t) (us >> 8), (uint8_t) us });
    meta (0x58, { 4, 2, 24, 8 });
    int last = 0; for (auto& e : ev) { vlq (tr, (uint32_t) (e.t - last)); last = e.t; tr.push_back (e.a); tr.push_back (e.b); tr.push_back (e.c); }
    int end = std::max (last, g.bars * PPQ * 4); vlq (tr, (uint32_t) (end - last)); tr.push_back (0xff); tr.push_back (0x2f); tr.push_back (0);
    std::vector<uint8_t> o = { 'M','T','h','d', 0,0,0,6, 0,0, 0,1, (uint8_t) (PPQ >> 8), (uint8_t) PPQ, 'M','T','r','k' };
    uint32_t L = (uint32_t) tr.size(); o.push_back (L >> 24); o.push_back (L >> 16); o.push_back (L >> 8); o.push_back (L); o.insert (o.end(), tr.begin(), tr.end());
    return o;
}
std::string safeFileName (std::string s) { for (auto& ch : s) if (std::strchr ("\\/:*?\"<>|$", ch)) ch = ch == '$' ? 'S' : '-'; return s; }
}
