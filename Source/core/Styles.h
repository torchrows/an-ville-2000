#pragma once
#include <string>
#include <vector>
namespace av {
enum class Feel { Trap, Rage, Plugg, Drill, BoomBap, House, Techno, Rock, PostPunk, Indie, Jersey, Dance, Funk, Pop, Ambient, Psych, AltRnB, Hyper };
enum Scale { Minor, Phrygian, HarmMinor, Dorian, Major, Mixolydian, Lydian, MinPenta, MajPenta, PhrygDom, Locrian, WholeTone, NumScales };
// Everything the generator needs to know about a style. Values are 0..1 unless noted.
struct Style {
    std::string name, group;     // group: "Genre" or "Artist type"
    Feel feel;
    int bpmLo, bpmHi;
    float swing;                 // 0..0.35, delays off-16ths
    std::vector<int> scales;     // preferred scales
    float hatRoll, hatBusy, kickBusy, ghost;
    float glide;                 // 808 slides
    int  chord;                  // 0 triad 1 seventh 2 ninth 3 power 4 sus 5 cluster
    int  chordRhythm;            // 0 sustained 1 stabs 2 house offbeat 3 pumping 8ths 4 rock strum 5 funk 16ths
    int  leadOct;                // MIDI octave base for leads (5 = C4..)
    float leadBusy, weird, bright, bell;
    std::string about;           // shown in the UI
};
const std::vector<Style>& styles();
const char* feelName (Feel f);
const std::vector<std::string>& roleNames();
enum Role { RDrums, RKick, R808, RHats, RClaps, RSnares, RCrash, RPercs, RLead, RBackLead, RPluck, RArp, RPiano, RChords, RSynth, RSample, NumRoles };
inline bool roleIsDrum (int r) { return r <= RPercs && r != R808; }
}
