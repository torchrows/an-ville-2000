#pragma once
#include "Dsp.h"
#include <array>
#include <string>
#include <vector>
namespace av {
// ---- every automatable control. The plugin exposes each one to FL Studio. ----
enum P {
    pVoice, pVoiceAmt, pPitch, pPitchMix, pStutter, pStutRate, pGlitch, pReverse, pRevLen, pTape,
    pFilter, pTransform, pTransMode, pGate, pGateRate, pRiser, pSpace, pMix, pOut, NumP
};
struct ParamInfo { const char* id; const char* name; float lo, hi, def; bool isInt; };
const ParamInfo& paramInfo (int p);
const std::vector<std::string>& voiceNames();
const std::vector<std::string>& transformNames();
const std::vector<std::string>& rateNames();      // stutter / gate rates
const std::vector<std::string>& revLenNames();

// A drawn automation lane that the engine plays in sync with FL's song position.
struct LanePoint { float x, y; };   // x 0..1 across the lane, y 0..1 of the param range
struct Lane { int target = pPitch; double startBar = 0, lengthBars = 1; bool loop = false, enabled = true, step = false; std::vector<LanePoint> pts; std::string name; };
struct Move { const char* name; const char* about; };
const std::vector<Move>& moves();
std::vector<Lane> makeMove (int moveIndex, double startBar, double lengthBars);
float laneValue (const Lane& l, double bar, bool& active);

struct VoiceSettings {
    float pA = 0, mA = 0, pB = 0, mB = 0, dry = 1, ringHz = 0, ringMix = 0, drive = 0, bits = 0, down = 1, hp = 20, lp = 20000,
          formant = 1, nasal = 0, chorus = 0, delayBeats = 0, delayFb = 0, delayMix = 0, verbSize = 0, verbMix = 0,
          breath = 0, tremHz = 0, tremDepth = 0, wow = 0, tele = 0, lfoHz = 0, lfoSemis = 0, comb = 0, gain = 0;
};
const VoiceSettings& voicePreset (int i);

struct Transport { double ppq = 0, bpm = 120; bool playing = false; };

class Engine {
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();
    // values: one per P, in each param's real range. Lanes override them while active.
    void process (float* L, float* R, int n, const Transport& t, const float* values, const std::vector<Lane>& lanes);
    float effective[NumP] {};      // what is actually playing (for the UI meters)
private:
    float sr = 44100; double freePpq = 0;
    // voice
    PitchShifter psA[2], psB[2], psMove[2], psTrans[2]; Biquad hp[2], lp[2], f1[2], f2[2], nas[2], tel1[2], tel2[2], breathBp[2], fLP[2], fHP[2], tLP[2], tBP[2];
    DelayLine chorusDl[2], delayDl[2], wowDl[2], combDl[2]; Reverb verb, space; Noise noise; Env env[2]; Biquad riseF; AutoGain agVoice, agTrans;
    float ringPh = 0, tremPh = 0, chPh = 0, wowPh = 0, lfoPh = 0, crushHold[2] {}, crushCnt = 0, gatePh = 0;
    VoiceSettings cur; int lastVoice = -1; float lastFormant = -1, lastHp = -1, lastLp = -1;
    Smooth sm[NumP];
    // beat buffer
    std::vector<float> buf[2]; int64_t wpos = 0; int bmask = 0;
    int64_t capStart = 0, capIdx = -1, chunkStart = 0, prevChunkStart = 0, chunkIdx = -1, stepIdx = -1, stepStart = 0, prevStepStart = 0;
    int glitchAct = 0; int64_t glitchSrc = 0; double tapeHead = 0; bool tapeOn = false; float tapeX = 0;
    // freeze / grains
    int64_t freezeStart = 0; bool frozen = false; struct Grain { double pos = 0, inc = 1; int len = 0, age = 0; bool on = false; } gr[6]; int grainTimer = 0;
    float rd (int ch, double pos) const;
    void applyVoice (int v, float amt);
    float fsHp = -1, fsLp = -1;
};
}
