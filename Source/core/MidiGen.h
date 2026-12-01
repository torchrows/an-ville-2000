#pragma once
#include "Styles.h"
#include <vector>
#include <string>
#include <cstdint>
namespace av {
constexpr int PPQ = 96;
struct Note { int start, len, pitch, vel; };
struct GenParams {
    int style = 0, role = RDrums;
    int root = -1;          // 0..11, -1 = pick from seed
    int scale = -1;         // Scale enum, -1 = style default
    int bars = 4;           // 1,2,4,8
    float complexity = .4f; // 0 simple .. 0.5 genius .. 1 surprisingly unique
    uint64_t seed = 1;
    int bpm = 0;            // 0 = from style
    int octave = 0;         // transpose melodic roles by octaves
    int drumMap = 0;        // 0 = single-sound files at C5 (FL root), 1 = General MIDI (FPC)
};
struct GenResult { std::vector<Note> notes; int bpm = 140, root = 0, scale = 0, bars = 4; std::string name, keyName; };
GenResult generate (const GenParams&);
std::string keyName (int root, int scale);
const char* scaleName (int s);
const char* complexityName (float c);
std::vector<uint8_t> writeSmf (const GenResult&, const std::string& trackName);
std::string safeFileName (std::string s);
}
