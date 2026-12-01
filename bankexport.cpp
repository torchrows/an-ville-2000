// Builds the downloadable MIDI pack from the same generator the plugin uses.
#include "../Source/core/MidiGen.h"
#include "../Source/core/Rng.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
using namespace av; namespace fs = std::filesystem;
int main (int argc, char** argv) {
    fs::path out = argc > 1 ? argv[1] : "pack"; int per = argc > 2 ? atoi (argv[2]) : 6; long files = 0, notes = 0, empty = 0;
    const float cxs[] = { .15f, .5f, .9f }; const char* cxn[] = { "1 Simple", "2 Genius", "3 Surprisingly unique" };
    for (size_t s = 0; s < styles().size(); ++s) for (int r = 0; r < NumRoles; ++r) for (int k = 0; k < 3; ++k) for (int i = 0; i < per; ++i) {
        GenParams p; p.style = (int) s; p.role = r; p.complexity = cxs[k]; p.bars = 4; p.seed = hashMix (s * 100 + r, i * 3 + k + 1);
        auto g = generate (p); if (g.notes.empty()) ++empty; notes += (long) g.notes.size();
        fs::path dir = out / styles()[s].group / safeFileName (styles()[s].name) / safeFileName (roleNames()[r]) / cxn[k]; fs::create_directories (dir);
        char nm[300]; snprintf (nm, sizeof nm, "%02d - %s.mid", i + 1, safeFileName (g.name).c_str());
        auto bytes = writeSmf (g, g.name); std::ofstream f (dir / nm, std::ios::binary); f.write ((const char*) bytes.data(), (std::streamsize) bytes.size()); ++files;
    }
    printf ("%ld files, %ld notes, %ld empty, %zu styles\n", files, notes, empty, styles().size());
}
