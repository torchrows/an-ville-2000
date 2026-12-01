#include "Engine.h"
#include "Rng.h"
#include <cstring>
namespace av {
static const ParamInfo PI_[NumP] = {
    { "voice", "Voice effect", 0, 0, 0, true }, { "voiceAmt", "Voice amount", 0, 1, 1, false },
    { "pitch", "Pitch", -24, 24, 0, false }, { "pitchMix", "Pitch mix", 0, 1, 1, false },
    { "stutter", "Stutter", 0, 1, 0, false }, { "stutRate", "Stutter rate", 0, 5, 3, true },
    { "glitch", "Glitch / lag", 0, 1, 0, false }, { "reverse", "Reverse", 0, 1, 0, false }, { "revLen", "Reverse length", 0, 3, 2, true },
    { "tape", "Tape stop", 0, 1, 0, false }, { "filter", "Filter sweep", -1, 1, 0, false },
    { "transform", "Transform", 0, 1, 0, false }, { "transMode", "Transform into", 0, 8, 0, true },
    { "gate", "Gate", 0, 1, 0, false }, { "gateRate", "Gate rate", 0, 5, 3, true },
    { "riser", "Riser", 0, 1, 0, false }, { "space", "Space", 0, 1, 0, false },
    { "mix", "Mix", 0, 1, 1, false }, { "out", "Output", -24, 12, 0, false } };
const std::vector<std::string>& voiceNames() {
    static const std::vector<std::string> v { "Off", "Alien", "Ghost", "Demon", "Angel", "Monster", "Nerd", "Woman", "Goddess", "Raspy", "80s", "Robot", "Chipmunk", "Giant", "Radio", "Telephone", "Underwater", "Cyborg", "Haunted doll", "Choir", "Possessed", "Fairy", "Hellhound", "Static ghost", "Tape warble", "Cathedral", "Void", "Insect", "Deep man", "Siren", "Drunk", "Witch", "Glitch queen", "Basement", "Astronaut" };
    return v;
}
const ParamInfo& paramInfo (int p) { static ParamInfo t[NumP]; static bool init = false; if (!init) { std::memcpy (t, PI_, sizeof t); t[pVoice].hi = (float) voiceNames().size() - 1; init = true; } return t[p]; }
const std::vector<std::string>& transformNames() { static const std::vector<std::string> v { "Robot", "Metal", "Granular cloud", "Freeze", "Bitcrush", "Underwater", "Monster", "Old radio", "Shimmer" }; return v; }
const std::vector<std::string>& rateNames() { static const std::vector<std::string> v { "1/2", "1/4", "1/8", "1/16", "1/32", "1/64" }; return v; }
const std::vector<std::string>& revLenNames() { static const std::vector<std::string> v { "1/16", "1/8", "1/4", "1 bar" }; return v; }
static const double RATE_BEATS[6] = { 2, 1, .5, .25, .125, .0625 };
static const double REV_BEATS[4] = { .25, .5, 1, 4 };

const VoiceSettings& voicePreset (int i) {
    static std::vector<VoiceSettings> P;
    if (P.empty()) {
        auto V = [] { return VoiceSettings(); };
        VoiceSettings v;
        P.push_back (V());                                                                                                                  // Off
        v = V(); v.pA = 5; v.mA = .9f; v.dry = .15f; v.ringHz = 95; v.ringMix = .45f; v.chorus = .6f; v.delayBeats = .375f; v.delayFb = .35f; v.delayMix = .25f; v.formant = 1.3f; v.lfoHz = 6; v.lfoSemis = .4f; P.push_back (v); // Alien
        v = V(); v.pA = 12; v.mA = .25f; v.dry = .55f; v.hp = 350; v.breath = .5f; v.verbSize = .95f; v.verbMix = .7f; v.chorus = .5f; v.delayBeats = .75f; v.delayFb = .5f; v.delayMix = .25f; v.tremHz = 3; v.tremDepth = .35f; P.push_back (v); // Ghost
        v = V(); v.pA = -7; v.mA = .8f; v.pB = -12; v.mB = .6f; v.dry = .1f; v.drive = .45f; v.formant = .7f; v.lp = 6000; v.verbSize = .6f; v.verbMix = .25f; v.gain = -2; P.push_back (v); // Demon
        v = V(); v.pA = 12; v.mA = .45f; v.dry = .8f; v.chorus = .55f; v.hp = 180; v.formant = 1.15f; v.verbSize = .97f; v.verbMix = .6f; v.delayBeats = .5f; v.delayFb = .4f; v.delayMix = .2f; P.push_back (v); // Angel
        v = V(); v.pA = -10; v.mA = 1; v.dry = 0; v.ringHz = 32; v.ringMix = .35f; v.drive = .6f; v.formant = .65f; v.lp = 5000; v.gain = -3; P.push_back (v); // Monster
        v = V(); v.pA = 4; v.mA = 1; v.dry = 0; v.nasal = .8f; v.formant = 1.25f; v.hp = 300; v.lp = 7000; P.push_back (v); // Nerd
        v = V(); v.pA = 4; v.mA = 1; v.dry = 0; v.formant = 1.2f; v.hp = 150; v.chorus = .15f; P.push_back (v); // Woman (pitch + brighter formants; not true formant shifting)
        v = V(); v.pA = 7; v.mA = .5f; v.pB = 12; v.mB = .35f; v.dry = .8f; v.formant = 1.15f; v.chorus = .4f; v.verbSize = .98f; v.verbMix = .65f; v.delayBeats = .75f; v.delayFb = .45f; v.delayMix = .2f; P.push_back (v); // Goddess
        v = V(); v.drive = .55f; v.breath = .45f; v.nasal = .2f; v.hp = 120; v.lp = 9000; v.formant = 1.05f; P.push_back (v); // Raspy
        v = V(); v.chorus = .7f; v.delayBeats = .25f; v.delayFb = .2f; v.delayMix = .25f; v.verbSize = .55f; v.verbMix = .35f; v.bits = 12; v.down = 2; v.hp = 120; v.lp = 11000; P.push_back (v); // 80s
        v = V(); v.ringHz = 70; v.ringMix = .7f; v.bits = 8; v.down = 3; v.comb = .6f; v.formant = 1.0f; P.push_back (v); // Robot
        v = V(); v.pA = 9; v.mA = 1; v.dry = 0; v.formant = 1.35f; v.hp = 250; P.push_back (v); // Chipmunk
        v = V(); v.pA = -9; v.mA = 1; v.dry = 0; v.formant = .72f; v.verbSize = .7f; v.verbMix = .2f; P.push_back (v); // Giant
        v = V(); v.tele = 1; v.drive = .35f; v.breath = .15f; v.bits = 10; v.down = 2; P.push_back (v); // Radio
        v = V(); v.tele = 1; v.hp = 400; v.lp = 3200; v.drive = .2f; v.bits = 8; v.down = 4; P.push_back (v); // Telephone
        v = V(); v.lp = 650; v.wow = .8f; v.chorus = .6f; v.verbSize = .7f; v.verbMix = .35f; v.lfoHz = .7f; v.lfoSemis = .5f; v.pA = 0; v.mA = 1; v.dry = 0; P.push_back (v); // Underwater
        v = V(); v.pA = -3; v.mA = .7f; v.dry = .4f; v.ringHz = 140; v.ringMix = .3f; v.comb = .5f; v.bits = 10; v.down = 2; v.chorus = .3f; P.push_back (v); // Cyborg
        v = V(); v.pA = 8; v.mA = 1; v.dry = 0; v.tremHz = 7; v.tremDepth = .5f; v.wow = .5f; v.formant = 1.3f; v.verbSize = .8f; v.verbMix = .35f; v.lfoHz = 5; v.lfoSemis = .3f; P.push_back (v); // Haunted doll
        v = V(); v.pA = 4; v.mA = .45f; v.pB = -5; v.mB = .45f; v.dry = .6f; v.chorus = .9f; v.verbSize = .95f; v.verbMix = .5f; P.push_back (v); // Choir
        v = V(); v.pA = -12; v.mA = .7f; v.pB = -24; v.mB = .4f; v.dry = .6f; v.drive = .3f; v.verbSize = .8f; v.verbMix = .3f; v.delayBeats = .125f; v.delayFb = .2f; v.delayMix = .2f; P.push_back (v); // Possessed
        v = V(); v.pA = 12; v.mA = .8f; v.pB = 19; v.mB = .3f; v.dry = .2f; v.hp = 400; v.chorus = .5f; v.delayBeats = .1875f; v.delayFb = .5f; v.delayMix = .3f; v.verbSize = .9f; v.verbMix = .4f; P.push_back (v); // Fairy
        v = V(); v.pA = -5; v.mA = .7f; v.pB = -17; v.mB = .5f; v.dry = .3f; v.drive = .8f; v.ringHz = 45; v.ringMix = .25f; v.lp = 4500; P.push_back (v); // Hellhound
        v = V(); v.hp = 600; v.breath = .8f; v.bits = 7; v.down = 5; v.verbSize = .9f; v.verbMix = .5f; v.tremHz = 11; v.tremDepth = .4f; P.push_back (v); // Static ghost
        v = V(); v.wow = 1; v.lfoHz = 1.3f; v.lfoSemis = .6f; v.pA = 0; v.mA = 1; v.dry = 0; v.lp = 8000; v.drive = .15f; P.push_back (v); // Tape warble
        v = V(); v.verbSize = 1; v.verbMix = .85f; v.dry = .6f; v.hp = 100; v.delayBeats = 1; v.delayFb = .35f; v.delayMix = .2f; P.push_back (v); // Cathedral
        v = V(); v.pA = -12; v.mA = .6f; v.dry = .3f; v.lp = 2500; v.verbSize = 1; v.verbMix = .9f; v.delayBeats = 1.5f; v.delayFb = .6f; v.delayMix = .35f; P.push_back (v); // Void
        v = V(); v.pA = 7; v.mA = 1; v.dry = 0; v.ringHz = 520; v.ringMix = .5f; v.nasal = .7f; v.hp = 800; v.tremHz = 18; v.tremDepth = .4f; P.push_back (v); // Insect
        v = V(); v.pA = -5; v.mA = 1; v.dry = 0; v.formant = .8f; P.push_back (v); // Deep man
        v = V(); v.pA = 0; v.mA = 1; v.dry = 0; v.lfoHz = .5f; v.lfoSemis = 7; v.verbSize = .6f; v.verbMix = .25f; P.push_back (v); // Siren
        v = V(); v.pA = 0; v.mA = 1; v.dry = 0; v.lfoHz = .35f; v.lfoSemis = 1.5f; v.wow = .6f; v.chorus = .5f; P.push_back (v); // Drunk
        v = V(); v.pA = 3; v.mA = .7f; v.pB = -9; v.mB = .25f; v.dry = .4f; v.nasal = .5f; v.breath = .3f; v.tremHz = 5; v.tremDepth = .25f; v.verbSize = .7f; v.verbMix = .3f; P.push_back (v); // Witch
        v = V(); v.pA = 12; v.mA = .5f; v.dry = .7f; v.bits = 6; v.down = 6; v.ringHz = 300; v.ringMix = .2f; v.delayBeats = .0625f; v.delayFb = .6f; v.delayMix = .35f; P.push_back (v); // Glitch queen
        v = V(); v.lp = 1400; v.hp = 80; v.comb = .35f; v.verbSize = .5f; v.verbMix = .45f; v.drive = .2f; P.push_back (v); // Basement
        v = V(); v.tele = 1; v.breath = .35f; v.hp = 500; v.delayBeats = .5f; v.delayFb = .3f; v.delayMix = .2f; v.verbSize = .5f; v.verbMix = .2f; v.bits = 11; v.down = 1; P.push_back (v); // Astronaut
    }
    return P[(size_t) std::max (0, std::min (i, (int) P.size() - 1))];
}

const std::vector<Move>& moves() {
    static const std::vector<Move> m {
        { "Pitch dive", "Pitch slides down an octave" }, { "Pitch rise", "Pitch climbs an octave" }, { "Chipmunk flash", "Jumps up an octave on the last beat" },
        { "Stutter build", "Repeats get faster: 1/4 to 1/32" }, { "Stutter bar ends", "Stutters the last beat of every bar" },
        { "Tape stop", "Slows to a dead stop" }, { "Tape spin-up", "Starts stopped and speeds up" }, { "Reverse swell", "Plays backwards into a wash" },
        { "Glitch fill", "Lag glitches get heavier" }, { "Lag burst", "Hard jumps all over the place" },
        { "Intro filter open", "Muffled to full" }, { "Outro filter close", "Full to muffled" }, { "Riser transition", "High-pass sweep, noise riser, space" },
        { "Gate chop", "Sixteenth-note chop" }, { "Demon takeover", "Fades into the Demon voice" }, { "Ghost fade", "Fades into the Ghost voice with space" },
        { "Transform to robot", "Morphs into a robot" }, { "Freeze", "Freezes the sound in place" }, { "Pitch steps", "0, +5, +7, +12 per beat" },
        { "Drunk pitch", "Wobbly detune" }, { "Mute before drop", "Silence on the last beat" }, { "Granular dissolve", "Melts into a grain cloud" } };
    return m;
}
static Lane mk (int target, double s, double l, std::vector<LanePoint> p, const char* nm, bool loop = false, bool step = false) { Lane L; L.target = target; L.startBar = s; L.lengthBars = l; L.pts = std::move (p); L.name = nm; L.loop = loop; L.step = step; return L; }
static float norm (int p, float v) { auto& i = paramInfo (p); return (v - i.lo) / (i.hi - i.lo); }
std::vector<Lane> makeMove (int m, double s, double l) {
    std::vector<Lane> o; const float P0 = norm (pPitch, 0);
    switch (m) {
        case 0: o.push_back (mk (pPitch, s, l, { { 0, P0 }, { .3f, P0 }, { 1, norm (pPitch, -12) } }, "Pitch dive")); break;
        case 1: o.push_back (mk (pPitch, s, l, { { 0, P0 }, { 1, norm (pPitch, 12) } }, "Pitch rise")); break;
        case 2: o.push_back (mk (pPitch, s, l, { { 0, P0 }, { .75f, P0 }, { .75f, norm (pPitch, 12) }, { 1, norm (pPitch, 12) } }, "Chipmunk flash", false, true)); break;
        case 3: o.push_back (mk (pStutter, s, l, { { 0, 1 }, { 1, 1 } }, "Stutter on")); o.push_back (mk (pStutRate, s, l, { { 0, norm (pStutRate, 1) }, { .5f, norm (pStutRate, 2) }, { .75f, norm (pStutRate, 3) }, { .9f, norm (pStutRate, 4) }, { 1, norm (pStutRate, 4) } }, "Stutter rate", false, true)); break;
        case 4: o.push_back (mk (pStutter, s, 1, { { 0, 0 }, { .75f, 0 }, { .75f, 1 }, { 1, 1 } }, "Stutter bar ends", true, true)); o.push_back (mk (pStutRate, s, 1, { { 0, norm (pStutRate, 3) }, { 1, norm (pStutRate, 3) } }, "Stutter rate", true, true)); break;
        case 5: o.push_back (mk (pTape, s, l, { { 0, 0 }, { .5f, 0 }, { 1, 1 } }, "Tape stop")); break;
        case 6: o.push_back (mk (pTape, s, l, { { 0, 1 }, { 1, 0 } }, "Tape spin-up")); break;
        case 7: o.push_back (mk (pReverse, s, l, { { 0, 1 }, { 1, 1 } }, "Reverse")); o.push_back (mk (pSpace, s, l, { { 0, 0 }, { 1, .8f } }, "Space")); break;
        case 8: o.push_back (mk (pGlitch, s, l, { { 0, .2f }, { 1, .9f } }, "Glitch fill")); break;
        case 9: o.push_back (mk (pGlitch, s, l, { { 0, .9f }, { 1, .9f } }, "Lag burst")); break;
        case 10: o.push_back (mk (pFilter, s, l, { { 0, 0 }, { 1, .5f } }, "Filter open")); break;
        case 11: o.push_back (mk (pFilter, s, l, { { 0, .5f }, { 1, 0 } }, "Filter close")); break;
        case 12: o.push_back (mk (pFilter, s, l, { { 0, .5f }, { .98f, .92f }, { 1, .5f } }, "HP sweep")); o.push_back (mk (pRiser, s, l, { { 0, 0 }, { .98f, 1 }, { 1, 0 } }, "Riser")); o.push_back (mk (pSpace, s, l, { { 0, 0 }, { 1, .6f } }, "Space")); break;
        case 13: o.push_back (mk (pGate, s, l, { { 0, 1 }, { 1, 1 } }, "Gate")); o.push_back (mk (pGateRate, s, l, { { 0, norm (pGateRate, 3) }, { 1, norm (pGateRate, 3) } }, "Gate rate", false, true)); break;
        case 14: o.push_back (mk (pVoice, s, l, { { 0, norm (pVoice, 3) }, { 1, norm (pVoice, 3) } }, "Voice: Demon", false, true)); o.push_back (mk (pVoiceAmt, s, l, { { 0, 0 }, { 1, 1 } }, "Voice amount")); break;
        case 15: o.push_back (mk (pVoice, s, l, { { 0, norm (pVoice, 2) }, { 1, norm (pVoice, 2) } }, "Voice: Ghost", false, true)); o.push_back (mk (pVoiceAmt, s, l, { { 0, 0 }, { 1, 1 } }, "Voice amount")); o.push_back (mk (pSpace, s, l, { { 0, 0 }, { 1, .5f } }, "Space")); break;
        case 16: o.push_back (mk (pTransMode, s, l, { { 0, norm (pTransMode, 0) }, { 1, norm (pTransMode, 0) } }, "Into: Robot", false, true)); o.push_back (mk (pTransform, s, l, { { 0, 0 }, { 1, 1 } }, "Transform")); break;
        case 17: o.push_back (mk (pTransMode, s, l, { { 0, norm (pTransMode, 3) }, { 1, norm (pTransMode, 3) } }, "Into: Freeze", false, true)); o.push_back (mk (pTransform, s, l, { { 0, 1 }, { 1, 1 } }, "Freeze")); break;
        case 18: o.push_back (mk (pPitch, s, 1, { { 0, P0 }, { .25f, norm (pPitch, 5) }, { .5f, norm (pPitch, 7) }, { .75f, norm (pPitch, 12) }, { 1, norm (pPitch, 12) } }, "Pitch steps", true, true)); break;
        case 19: { std::vector<LanePoint> p; for (int i = 0; i <= 16; ++i) p.push_back ({ i / 16.f, norm (pPitch, (i % 2 ? .8f : -.8f) * (i % 4 == 1 ? 1.5f : 1.f)) }); o.push_back (mk (pPitch, s, l, p, "Drunk pitch")); } break;
        case 20: o.push_back (mk (pOut, s, l, { { 0, norm (pOut, 0) }, { 1 - .25f / (float) std::max (1.0, l), norm (pOut, 0) }, { 1 - .25f / (float) std::max (1.0, l), 0 }, { 1, 0 } }, "Mute before drop", false, true)); break;
        case 21: o.push_back (mk (pTransMode, s, l, { { 0, norm (pTransMode, 2) }, { 1, norm (pTransMode, 2) } }, "Into: Granular", false, true)); o.push_back (mk (pTransform, s, l, { { 0, 0 }, { 1, 1 } }, "Granular")); break;
    }
    return o;
}
float laneValue (const Lane& l, double bar, bool& active) {
    active = false; if (!l.enabled || l.pts.empty() || l.lengthBars <= 0) return 0;
    double pos = (bar - l.startBar) / l.lengthBars;
    if (l.loop) { if (pos < 0) return 0; pos -= std::floor (pos); } else if (pos < 0 || pos >= 1) return 0;
    active = true; const float x = (float) pos; const auto& p = l.pts;
    if (x <= p.front().x) return p.front().y;
    for (size_t i = 1; i < p.size(); ++i) if (x < p[i].x) { if (l.step) return p[i - 1].y; float k = (x - p[i - 1].x) / std::max (1e-6f, p[i].x - p[i - 1].x); return lerpf (p[i - 1].y, p[i].y, k); }
    return p.back().y;
}

// ================= engine =================
void Engine::prepare (double sampleRate, int) {
    sr = (float) sampleRate;
    for (int c = 0; c < 2; ++c) { psA[c].prepare (sr); psB[c].prepare (sr); psMove[c].prepare (sr); psTrans[c].prepare (sr); chorusDl[c].prepare ((int) (sr * .05f)); delayDl[c].prepare ((int) (sr * 4.5f)); wowDl[c].prepare ((int) (sr * .05f)); combDl[c].prepare ((int) (sr * .05f)); env[c].set (sr); }
    agVoice.set (sr); agTrans.set (sr);
    verb.prepare (sr); space.prepare (sr);
    int n = 1; while (n < (int) (sr * 12)) n <<= 1; for (auto& b : buf) b.assign ((size_t) n, 0.f); bmask = n - 1;
    for (int i = 0; i < NumP; ++i) { sm[i].set (sr, 20); sm[i].y = paramInfo (i).def; }
    reset();
}
void Engine::reset() {
    for (auto& b : buf) std::fill (b.begin(), b.end(), 0.f);
    for (int c = 0; c < 2; ++c) { psA[c].clear(); psB[c].clear(); psMove[c].clear(); psTrans[c].clear(); chorusDl[c].clear(); delayDl[c].clear(); wowDl[c].clear(); combDl[c].clear(); for (auto* b : { &hp[c], &lp[c], &f1[c], &f2[c], &nas[c], &tel1[c], &tel2[c], &breathBp[c], &fLP[c], &fHP[c], &tLP[c], &tBP[c] }) b->reset(); }
    verb.clear(); space.clear(); wpos = 0; capIdx = chunkIdx = stepIdx = -1; tapeOn = false; frozen = false; for (auto& g : gr) g.on = false; lastVoice = -1;
}
float Engine::rd (int ch, double pos) const {
    if (pos > (double) (wpos - 1)) pos = (double) (wpos - 1);
    if (pos < (double) (wpos - bmask + 8)) pos = (double) (wpos - bmask + 8);
    if (pos < 0) return 0;
    int64_t i = (int64_t) std::floor (pos); float f = (float) (pos - (double) i); const auto& b = buf[ch];
    float a = b[(size_t) (i & bmask)], c = b[(size_t) ((i + 1) & bmask)]; return a + (c - a) * f;
}
void Engine::applyVoice (int v, float) {
    const VoiceSettings& T = voicePreset (v);
    if (lastVoice < 0) cur = T;
    // glide every setting toward the target so automating the Voice param morphs instead of clicking
    float k = .12f; float* c = &cur.pA; const float* t = &T.pA; const int nF = (int) (sizeof (VoiceSettings) / sizeof (float));
    for (int i = 0; i < nF; ++i) c[i] += (t[i] - c[i]) * k;
    // pitch heads jump instead of gliding (gliding pitch sounds like a mistake)
    cur.pA = T.pA; cur.pB = T.pB; cur.bits = T.bits; cur.down = T.down; cur.tele = T.tele;
    lastVoice = v;
    if (std::fabs (cur.formant - lastFormant) > .002f || lastFormant < 0) {
        lastFormant = cur.formant; float g = (cur.formant - 1) * 14;
        for (int ch = 0; ch < 2; ++ch) { f1[ch].set (Biquad::HighShelf, sr, 2500, .7f, clampf (g, -9, 9)); f2[ch].set (Biquad::LowShelf, sr, 300, .7f, clampf (-g * .8f, -8, 8)); nas[ch].set (Biquad::BP, sr, 1300 * cur.formant, 4); breathBp[ch].set (Biquad::BP, sr, 3500, .8f); tel1[ch].set (Biquad::HP, sr, 450, .9f); tel2[ch].set (Biquad::LP, sr, 3000, .9f); }
    }
    if (std::fabs (cur.hp - lastHp) > 1 || std::fabs (cur.lp - lastLp) > 10) { lastHp = cur.hp; lastLp = cur.lp; for (int ch = 0; ch < 2; ++ch) { hp[ch].set (Biquad::HP, sr, cur.hp, .7f); lp[ch].set (Biquad::LP, sr, cur.lp, .7f); } }
}

void Engine::process (float* L, float* R, int n, const Transport& tr, const float* values, const std::vector<Lane>& lanes) {
    float v[NumP]; std::memcpy (v, values, sizeof v);
    const double bpm = tr.bpm > 1 ? tr.bpm : 120; const double ppqInc = bpm / 60.0 / sr; const double spb = sr * 60.0 / bpm;
    double ppq = tr.playing ? tr.ppq : freePpq;
    for (auto& l : lanes) { bool a; float y = laneValue (l, ppq / 4.0, a); if (a && l.target >= 0 && l.target < NumP) { auto& i = paramInfo (l.target); float x = i.lo + y * (i.hi - i.lo); v[l.target] = i.isInt ? std::round (x) : x; } }
    std::memcpy (effective, v, sizeof v);
    const int voice = (int) std::round (v[pVoice]); const int mode = (int) std::round (v[pTransMode]);
    const int stutR = (int) clampf (std::round (v[pStutRate]), 0, 5), gateR = (int) clampf (std::round (v[pGateRate]), 0, 5), revL = (int) clampf (std::round (v[pRevLen]), 0, 3);
    if (voice > 0 || lastVoice > 0) applyVoice (voice, v[pVoiceAmt]);
    const VoiceSettings& V = cur; const bool voiceOn = voice > 0 && v[pVoiceAmt] > .001f;
    const float ringInc = 2 * kPi * std::max (60.f, V.ringHz) / sr, tremInc = 2 * kPi * V.tremHz / sr;
    const float delaySamps = clampf ((float) (V.delayBeats * spb), 1.f, sr * 4.f), combSamps = sr / 110.f;
    float tShape = 1;
    for (int i = 0; i < n; ++i) {
        float s[2] = { L[i], R[i] }; const float dry[2] = { L[i], R[i] };
        float vv[NumP]; for (int p = 0; p < NumP; ++p) vv[p] = sm[p] (v[p]);
        if ((i & 15) == 0) {
            float lfo = V.lfoSemis * std::sin (lfoPh); lfoPh += 2 * kPi * V.lfoHz * 16 / sr; if (lfoPh > 2 * kPi) lfoPh -= 2 * kPi;
            for (int c = 0; c < 2; ++c) { psA[c].setSemis (V.pA + lfo); psB[c].setSemis (V.pB + lfo * .5f); psMove[c].setSemis (vv[pPitch]); psTrans[c].setSemis (mode == 6 ? -12.f : mode == 8 ? 12.f : mode == 5 ? .4f * std::sin (lfoPh * 3) : 0.f); }
            // filter sweep
            float f = vv[pFilter];
            if (std::fabs (f - fsLp) > .002f) { fsLp = f; float lpHz = f < 0 ? 20000.f * std::pow (0.01f, -f) : 20000.f, hpHz = f > 0 ? 20.f * std::pow (300.f, f) : 20.f; for (int c = 0; c < 2; ++c) { fLP[c].set (Biquad::LP, sr, lpHz, .9f); fHP[c].set (Biquad::HP, sr, hpHz, .9f); } }
            if (mode == 5 || mode == 7) for (int c = 0; c < 2; ++c) { tLP[c].set (Biquad::LP, sr, 550, .8f); tBP[c].set (Biquad::BP, sr, 1300, 1.3f); }
        }
        float nz = noise();
        // ---------- voice ----------
        if (voiceOn || lastVoice > 0) {
            float o[2]; const float amt = voiceOn ? vv[pVoiceAmt] : 0.f;
            for (int c = 0; c < 2; ++c) {
                float x = s[c], y = V.dry * x;
                float a = psA[c] (x), b = psB[c] (x); y += V.mA * a + V.mB * b;
                if (V.ringMix > 0) y = lerpf (y, y * std::sin (ringPh + c * .3f), V.ringMix);
                y = f2[c] (f1[c] (y)); if (V.nasal > 0) y += nas[c] (y) * V.nasal * 2.5f;
                y = lp[c] (hp[c] (y));
                if (V.tele > .01f) y = lerpf (y, tel2[c] (tel1[c] (y)) * 1.6f, V.tele);
                if (V.drive > .01f) { float g = 1 + V.drive * 9; y = std::tanh (y * g) / std::tanh (g) * (1 + V.drive); }
                if (V.bits >= 2) { if (c == 0) crushCnt += 1; if (crushCnt >= V.down || c == 1) { float q = std::pow (2.f, V.bits - 1); crushHold[c] = std::round (y * q) / q; } y = crushHold[c]; }
                float e = env[c] (x); if (V.breath > 0) y += breathBp[c] (nz) * e * V.breath * 4;
                if (V.chorus > 0) { chorusDl[c].push (y); float d = sr * (.012f + .005f * std::sin (chPh + c * 1.7f)); y = y * (1 - V.chorus * .4f) + chorusDl[c].read (d) * V.chorus * .7f; }
                if (V.wow > 0) { wowDl[c].push (y); y = wowDl[c].read (sr * (.006f + .004f * V.wow * std::sin (wowPh + c))); }
                if (V.comb > 0) { float d = combDl[c].read (combSamps); combDl[c].push (y + d * .82f * V.comb); y = y + d * V.comb; }
                if (V.tremDepth > 0) y *= 1 - V.tremDepth * (.5f + .5f * std::sin (tremPh));
                if (V.delayMix > 0) { float d = delayDl[c].read (delaySamps + c * sr * .011f); delayDl[c].push (y + d * V.delayFb); y += d * V.delayMix; }
                o[c] = y * dbToGain (V.gain);
            }
            if (V.verbMix > 0.001f) { float a, b; verb.process (o[0], o[1], V.verbSize, .35f, a, b); o[0] += a * V.verbMix * 1.6f; o[1] += b * V.verbMix * 1.6f; }
            if (V.bits >= 2 && crushCnt >= V.down) crushCnt = 0;
            { float g = agVoice ((s[0] + s[1]) * .5f, (o[0] + o[1]) * .5f); o[0] *= g; o[1] *= g; }
            for (int c = 0; c < 2; ++c) s[c] = lerpf (s[c], o[c], amt);
        }
        ringPh += ringInc; if (ringPh > 2 * kPi) ringPh -= 2 * kPi; tremPh += tremInc; if (tremPh > 2 * kPi) tremPh -= 2 * kPi;
        chPh += 2 * kPi * .9f / sr; if (chPh > 2 * kPi) chPh -= 2 * kPi; wowPh += 2 * kPi * 1.1f / sr; if (wowPh > 2 * kPi) wowPh -= 2 * kPi;
        // ---------- pitch move ----------
        { float pm = vv[pPitchMix]; bool on = std::fabs (vv[pPitch]) > .01f && pm > .001f; for (int c = 0; c < 2; ++c) { float y = psMove[c] (s[c]); if (on) s[c] = lerpf (s[c], y, pm); } }
        // ---------- transform ----------
        float ta = vv[pTransform];
        const float preT = (s[0] + s[1]) * .5f; float tOut[2] = { s[0], s[1] };
        if (ta > .001f) {
            for (int c = 0; c < 2; ++c) {
                float x = s[c], y = x;
                switch (mode) {
                    case 0: { y = x * (.55f + .45f * std::sin (ringPh * .8f)); float d = combDl[c].read (sr / 95.f); combDl[c].push (y + d * .6f); y = y + d; float q = 32; y = std::round (y * q) / q; } break;
                    case 1: { float d = combDl[c].read (sr / 220.f); combDl[c].push (x * .3f + d * .93f); y = d * 1.4f; } break;
                    case 4: { if (c == 0) crushCnt += 1; if (crushCnt >= 9 || c == 1) crushHold[c] = std::round (x * 8) / 8; y = crushHold[c]; if (c == 1 && crushCnt >= 9) crushCnt = 0; } break;
                    case 5: y = tLP[c] (psTrans[c] (x)) * 1.4f; break;
                    case 6: y = std::tanh (psTrans[c] (x) * 3) * .7f; break;
                    case 7: y = std::tanh (tBP[c] (x) * 5) * .6f + nz * .02f * (nz > .97f ? 8 : 1); break;
                    case 8: y = x + psTrans[c] (x) * .8f; break;
                    default: break; // 2,3 handled by the grain engine below
                }
                tOut[c] = y;
            }
            { float g = agTrans (preT, (tOut[0] + tOut[1]) * .5f); for (int c = 0; c < 2; ++c) s[c] = lerpf (s[c], tOut[c] * g, ta); }
            if (mode == 8) { float a, b; space.process (s[0], s[1], .97f, .2f, a, b); s[0] += a * ta * .22f; s[1] += b * ta * .22f; }
        }
        // ---------- beat buffer: record ----------
        buf[0][(size_t) (wpos & bmask)] = s[0]; buf[1][(size_t) (wpos & bmask)] = s[1];
        // grains (granular cloud + freeze) read the recorded past
        if (ta > .001f && (mode == 2 || mode == 3)) {
            if (mode == 3 && !frozen) { frozen = true; freezeStart = std::max<int64_t> (0, wpos - (int64_t) (sr * .3f)); }
            if (--grainTimer <= 0) { grainTimer = (int) (sr * (mode == 3 ? .02f : .035f)); for (auto& g : gr) if (!g.on) { g.on = true; g.age = 0; g.len = (int) (sr * (mode == 3 ? .12f : .09f)); Rng q ((uint64_t) wpos); double back = mode == 3 ? q.rangef (0, .18) : q.rangef (.05, 1.2); g.pos = mode == 3 ? (double) freezeStart + back * sr : (double) wpos - back * sr; g.inc = mode == 3 ? 1.0 : std::pow (2.0, q.pick (std::vector<int>{ -12, 0, 0, 7, 12, -5 }) / 12.0); break; } }
            float o[2] = { 0, 0 };
            for (auto& g : gr) if (g.on) { float w = std::sin (kPi * (float) g.age / (float) g.len); w *= w; o[0] += rd (0, g.pos) * w; o[1] += rd (1, g.pos + 37) * w; g.pos += g.inc; if (++g.age >= g.len) g.on = false; }
            for (int c = 0; c < 2; ++c) s[c] = lerpf (s[c], o[c] * .55f, ta);
        } else if (frozen && ta <= .001f) frozen = false;
        // ---------- beat effects: stutter / reverse / glitch (lag) / tape stop ----------
        double readPos = -1; float fxMix = 0, fxGain = 1;
        if (vv[pStutter] > .001f || v[pStutter] > .001f) {
            const double Lb = RATE_BEATS[stutR], cap = std::max (1.0, Lb); const int64_t ci = (int64_t) std::floor (ppq / cap);
            if (ci != capIdx) { capIdx = ci; capStart = wpos; }
            const double Ls = Lb * spb; double off = std::fmod ((ppq - (double) ci * cap) * spb, Ls); if (off < 0) off = 0;
            readPos = (double) capStart + off; fxMix = clampf (vv[pStutter] * 1.5f, 0, 1);
            const double fd = sr * .003; fxGain = (float) std::min (1.0, std::min (off / fd, (Ls - off) / fd));
        } else capIdx = -1;
        if (vv[pReverse] > .001f) {
            const double Lb = REV_BEATS[revL]; const int64_t ci = (int64_t) std::floor (ppq / Lb);
            if (ci != chunkIdx) { bool contiguous = (ci == chunkIdx + 1); prevChunkStart = contiguous ? chunkStart : -1; chunkStart = wpos; chunkIdx = ci; }
            if (prevChunkStart >= 0) { const double Lc = Lb * spb, off = (ppq - (double) ci * Lb) * spb; readPos = (double) prevChunkStart + Lc - 1 - off; fxMix = clampf (vv[pReverse] * 1.5f, 0, 1); const double fd = sr * .004; fxGain = (float) std::min (1.0, std::min (off / fd, (Lc - off) / fd)); }
        } else chunkIdx = -1;
        if (v[pGlitch] > .001f) {
            const double Lb = .25; const int64_t si = (int64_t) std::floor (ppq / Lb); const double Ls = Lb * spb;
            if (si != stepIdx) { prevStepStart = (si == stepIdx + 1) ? stepStart : wpos - (int64_t) Ls; stepStart = wpos; stepIdx = si; Rng q (hashMix ((uint64_t) si, 991)); glitchAct = q.chance (v[pGlitch]) ? q.range (1, 7) : 0; glitchSrc = stepStart - (int64_t) (Ls * q.range (2, 8)); }
            const double off = (ppq - (double) si * Lb) * spb;
            if (glitchAct) {
                switch (glitchAct) {
                    case 1: readPos = (double) prevStepStart + off; break;                                  // repeat last step
                    case 2: readPos = (double) glitchSrc + off; break;                                      // jump back in time
                    case 3: readPos = (double) prevStepStart + Ls - 1 - off; break;                         // reverse last step
                    case 4: readPos = (double) prevStepStart + off * .5; break;                             // half speed drag
                    case 5: readPos = (double) stepStart + std::fmod (off, Ls / 4); break;                  // tiny stutter
                    case 6: readPos = (double) wpos; fxGain = 0; break;                                     // dropout
                    case 7: readPos = (double) glitchSrc + off * 2; break;                                  // skip ahead fast
                }
                fxMix = 1; const double fd = sr * .002; if (glitchAct != 6) fxGain = (float) std::min (1.0, std::min (off / fd, (Ls - off) / fd));
            }
        } else stepIdx = -1;
        if (v[pTape] > .001f || tapeOn) {
            float tp = vv[pTape];
            if (!tapeOn && tp > .001f) { tapeOn = true; tapeHead = (double) wpos; }
            if (tapeOn) { double speed = 1.0 - clampf (tp, 0, 1); tapeHead += speed; if (tapeHead > (double) wpos) tapeHead = (double) wpos; readPos = tapeHead; fxMix = 1; fxGain = (float) std::min (1.0, speed * 3 + .0); if (tp <= .001f && v[pTape] <= .001f) tapeOn = false; }
        }
        if (readPos >= 0 && fxMix > 0) for (int c = 0; c < 2; ++c) s[c] = lerpf (s[c], rd (c, readPos) * fxGain, fxMix);
        ++wpos;
        // ---------- filter, gate, riser, space ----------
        if (std::fabs (vv[pFilter]) > .002f) for (int c = 0; c < 2; ++c) s[c] = fHP[c] (fLP[c] (s[c]));
        if (vv[pGate] > .001f) { const double rb = RATE_BEATS[gateR]; double ph = std::fmod (ppq, rb) / rb; float sh = ph < .45 ? 1.f : ph < .5 ? (float) ((.5 - ph) / .05) : 0.f; tShape = 1 - vv[pGate] * (1 - sh); s[0] *= tShape; s[1] *= tShape; }
        if (vv[pRiser] > .001f) { float r = vv[pRiser]; if ((i & 31) == 0) riseF.set (Biquad::HP, sr, 300 + r * r * 9000, .7f); float x = riseF (nz) * r * r * .35f; s[0] += x; s[1] += x * .9f; }
        if (vv[pSpace] > .002f) { float a, b; space.process (s[0], s[1], .93f, .45f, a, b); s[0] = s[0] * (1 - vv[pSpace] * .3f) + a * vv[pSpace] * .7f; s[1] = s[1] * (1 - vv[pSpace] * .3f) + b * vv[pSpace] * .7f; }
        // ---------- out ----------
        const float g = dbToGain (vv[pOut]), mx = vv[pMix];
        for (int c = 0; c < 2; ++c) { float y = lerpf (dry[c], s[c], mx) * g; if (!std::isfinite (y)) y = 0; if (std::fabs (y) > .95f) y = std::copysign (.95f + .05f * std::tanh ((std::fabs (y) - .95f) * 20.f), y); /* soft safety limiter */ (c ? R : L)[i] = y; }
        ppq += ppqInc;
    }
    if (!tr.playing) freePpq = ppq;
}
}
