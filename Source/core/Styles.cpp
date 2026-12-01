#include "Styles.h"
namespace av {
const char* feelName (Feel f) {
    static const char* n[] = { "Trap", "Rage", "Plugg", "Drill", "Boom bap", "House", "Techno", "Rock", "Post punk", "Indie", "Jersey club", "Dance", "Funk / disco", "Pop", "Ambient / design", "Psych", "Alt R&B", "Hyper" };
    return n[(int) f];
}
const std::vector<std::string>& roleNames() {
    static const std::vector<std::string> r { "Drums (full kit)", "Kick", "808 / Bass", "Hi-hats", "Claps", "Snares", "Crash", "Percs", "Lead", "Backing lead", "Pluck", "Arp", "Piano", "Chords", "Synth pad", "Sample chops" };
    return r;
}
const std::vector<Style>& styles() {
    using F = Feel;
    //  name, group, feel, bpmLo, bpmHi, swing, scales, hatRoll, hatBusy, kickBusy, ghost, glide, chord, chordRhythm, leadOct, leadBusy, weird, bright, bell, about
    static const std::vector<Style> s {
    // ---------------- genres ----------------
    { "Hip-hop", "Genre", F::BoomBap, 86, 98, .18f, {Minor, Dorian, MinPenta}, .05f, .5f, .45f, .5f, .1f, 1, 0, 5, .45f, .2f, .35f, .2f, "Dusty swung drums, jazzy 7th chords" },
    { "Trap", "Genre", F::Trap, 130, 150, 0, {Minor, HarmMinor, Phrygian}, .6f, .7f, .5f, .2f, .45f, 0, 0, 5, .5f, .25f, .2f, .5f, "Halftime snares, rolling hats, gliding 808s" },
    { "Underground rap", "Genre", F::Trap, 140, 165, 0, {Phrygian, Minor, Locrian}, .5f, .55f, .55f, .3f, .55f, 5, 0, 5, .45f, .55f, .1f, .55f, "Blown-out, dark and off-kilter" },
    { "Rage", "Genre", F::Rage, 150, 170, 0, {Minor, Phrygian, HarmMinor}, .3f, .45f, .7f, .1f, .35f, 0, 3, 6, .55f, .3f, .2f, .15f, "Distorted synth stabs, stomping 808s" },
    { "Plugg / pluggnb", "Genre", F::Plugg, 140, 160, 0, {Major, Lydian, Dorian}, .35f, .55f, .45f, .2f, .5f, 2, 0, 6, .5f, .2f, .75f, .85f, "Dreamy bells, lush 9ths, bouncy 808" },
    { "Drill", "Genre", F::Drill, 138, 146, 0, {HarmMinor, Minor, Phrygian}, .45f, .65f, .5f, .3f, .75f, 0, 0, 5, .45f, .3f, .15f, .3f, "Sliding 808s, skippy triplet hats" },
    { "House", "Genre", F::House, 120, 126, .12f, {Minor, Dorian, Major}, 0, .75f, 0, .2f, 0, 2, 2, 5, .45f, .2f, .55f, .3f, "Four on the floor, offbeat chords" },
    { "Techno", "Genre", F::Techno, 128, 138, 0, {Phrygian, Minor, Locrian}, 0, .85f, 0, .3f, 0, 5, 1, 5, .55f, .55f, .1f, .2f, "Hypnotic, metallic, repeating" },
    { "Rock", "Genre", F::Rock, 110, 150, 0, {Minor, Mixolydian, MinPenta}, 0, .55f, .4f, .3f, 0, 3, 4, 5, .45f, .15f, .4f, 0, "Big backbeat, power chords" },
    { "Post punk", "Genre", F::PostPunk, 140, 170, 0, {Minor, Dorian, Phrygian}, 0, .6f, .5f, .2f, 0, 3, 3, 5, .5f, .35f, .2f, .1f, "Motorik drive, cold minor chords" },
    { "Indie / alternative", "Genre", F::Indie, 95, 130, .05f, {Major, Mixolydian, Dorian}, 0, .5f, .35f, .45f, 0, 4, 4, 5, .45f, .3f, .6f, .2f, "Loose drums, jangly sus chords" },
    { "Jersey club", "Genre", F::Jersey, 138, 145, 0, {Minor, Dorian}, .2f, .4f, .9f, .1f, .2f, 1, 1, 5, .55f, .3f, .35f, .4f, "Bed-squeak kick runs, chopped vocals" },
    { "Dance / EDM", "Genre", F::Dance, 124, 128, 0, {Minor, Major}, 0, .65f, 0, .1f, 0, 0, 3, 6, .55f, .15f, .6f, .35f, "Big supersaw drops, pumping chords" },
    { "Hyperpop", "Genre", F::Hyper, 150, 180, 0, {Major, Lydian, MajPenta}, .55f, .6f, .6f, .1f, .5f, 2, 3, 6, .7f, .6f, .8f, .7f, "Sugary, glitchy, too much on purpose" },
    { "Funk / disco", "Genre", F::Funk, 110, 122, .1f, {Dorian, Mixolydian, Minor}, 0, .8f, .3f, .55f, 0, 1, 5, 5, .55f, .2f, .65f, .1f, "Sixteenth hats, octave bass, stabs" },
    { "Sound design", "Genre", F::Ambient, 70, 140, 0, {WholeTone, Locrian, Phrygian}, .3f, .2f, .2f, .1f, .3f, 5, 0, 6, .25f, .95f, .3f, .4f, "Unstable textures, odd rhythms, drones" },
    // ---------------- artist-type styles ----------------
    { "Kanye West type", "Artist type", F::BoomBap, 84, 96, .12f, {Major, Minor, Dorian}, .1f, .45f, .5f, .4f, .2f, 2, 0, 5, .4f, .45f, .55f, .2f, "Soul chops, gospel chords, hard drums" },
    { "Bleood type", "Artist type", F::Rage, 150, 175, 0, {Phrygian, Locrian, Minor}, .4f, .5f, .65f, .1f, .45f, 5, 3, 6, .5f, .75f, .05f, .2f, "Corroded, noisy, dark rage" },
    { "Che type", "Artist type", F::Rage, 150, 170, 0, {Phrygian, Minor}, .45f, .55f, .75f, .1f, .5f, 5, 1, 6, .55f, .7f, .1f, .25f, "Blown-out 808s, aggressive glitch stabs" },
    { "2hollis type", "Artist type", F::Hyper, 140, 165, 0, {Minor, Dorian, Lydian}, .35f, .55f, .7f, .1f, .3f, 2, 3, 6, .55f, .55f, .45f, .5f, "Trance-y supersaws, club kicks, emotional" },
    { "Ken Carson type", "Artist type", F::Rage, 150, 170, 0, {Minor, HarmMinor, Phrygian}, .35f, .45f, .7f, .05f, .45f, 0, 3, 6, .6f, .4f, .2f, .3f, "Distorted lead synths, simple stomping drums" },
    { "Destroy Lonely type", "Artist type", F::Plugg, 140, 160, 0, {Minor, Dorian}, .45f, .55f, .5f, .15f, .5f, 2, 0, 6, .45f, .35f, .35f, .55f, "Hazy, spacey melodies, smooth 808s" },
    { "Playboi Carti type", "Artist type", F::Rage, 145, 165, 0, {Minor, Phrygian, HarmMinor}, .4f, .5f, .65f, .05f, .4f, 0, 3, 6, .55f, .5f, .15f, .3f, "Vamp synths, minimal and loud" },
    { "Tana type", "Artist type", F::Plugg, 145, 165, 0, {Minor, Major, Lydian}, .5f, .6f, .55f, .1f, .5f, 2, 0, 6, .55f, .35f, .5f, .65f, "Glittery plugg, bouncy and melodic" },
    { "SoFaygo type", "Artist type", F::Plugg, 140, 160, 0, {Major, Lydian, Dorian}, .45f, .55f, .5f, .15f, .45f, 2, 0, 6, .5f, .3f, .65f, .7f, "Bright bells, happy-sad melodies" },
    { "Travis Scott type", "Artist type", F::Trap, 128, 150, 0, {Minor, Phrygian, HarmMinor}, .45f, .55f, .5f, .2f, .5f, 4, 0, 5, .4f, .45f, .15f, .35f, "Dark psychedelic pads, wide 808s" },
    { "Rae Sremmurd type", "Artist type", F::Trap, 135, 150, 0, {Minor, Dorian, Major}, .5f, .65f, .55f, .2f, .45f, 1, 1, 6, .55f, .25f, .5f, .5f, "Bouncy, catchy, party trap" },
    { "Fetty Wap type", "Artist type", F::Trap, 140, 150, 0, {Major, Minor}, .45f, .6f, .5f, .2f, .35f, 0, 1, 5, .5f, .2f, .6f, .4f, "Anthemic piano, singalong trap" },
    { "Chief Keef type", "Artist type", F::Drill, 135, 155, 0, {HarmMinor, Minor}, .35f, .55f, .55f, .2f, .4f, 0, 1, 6, .5f, .35f, .2f, .5f, "Orchestral bells, raw early drill" },
    { "Tyler the Creator type", "Artist type", F::AltRnB, 85, 105, .15f, {Lydian, Dorian, Major}, .05f, .45f, .45f, .55f, .2f, 2, 0, 5, .45f, .55f, .7f, .3f, "Jazzy 9ths, synth bass, surprising turns" },
    { "Lady Gaga type", "Artist type", F::Dance, 118, 128, 0, {Minor, HarmMinor}, 0, .65f, 0, .15f, 0, 0, 3, 5, .55f, .3f, .45f, .2f, "Dark dance-pop, punchy synth stabs" },
    { "Olivia Rodrigo type", "Artist type", F::Rock, 140, 170, 0, {Major, Mixolydian, Minor}, 0, .55f, .4f, .2f, 0, 3, 4, 5, .45f, .2f, .5f, .1f, "Pop punk energy, big piano ballad moments" },
    { "My Chemical Romance type", "Artist type", F::Rock, 140, 180, 0, {Minor, HarmMinor}, 0, .6f, .55f, .2f, 0, 3, 4, 5, .55f, .35f, .25f, .1f, "Theatrical emo, driving power chords" },
    { "Nettspend type", "Artist type", F::Plugg, 140, 165, 0, {Lydian, Major, Dorian}, .5f, .6f, .55f, .1f, .5f, 2, 0, 6, .55f, .55f, .6f, .7f, "Ethereal glitter, wobbly melodies" },
    { "Pi'erre Bourne type", "Artist type", F::Plugg, 140, 155, 0, {Major, Lydian, MajPenta}, .4f, .55f, .55f, .15f, .4f, 2, 1, 6, .6f, .35f, .7f, .65f, "Bouncy video-game synths, playful counter melodies" },
    { "Skaiwater type", "Artist type", F::Hyper, 145, 170, 0, {Major, Lydian}, .5f, .6f, .65f, .1f, .4f, 2, 3, 6, .65f, .45f, .65f, .6f, "Bright club-rage hybrid, euphoric" },
    { "Hi-C type", "Artist type", F::Rage, 145, 170, 0, {Phrygian, Minor}, .4f, .5f, .7f, .1f, .45f, 5, 1, 6, .5f, .65f, .1f, .3f, "Grimy, distorted, underground" },
    { "Izaya Tiji type", "Artist type", F::Rage, 150, 170, 0, {Minor, Phrygian}, .45f, .55f, .7f, .1f, .5f, 0, 3, 6, .6f, .45f, .2f, .35f, "Chaotic rage synths, hard kicks" },
    { "Devstacks type", "Artist type", F::Plugg, 145, 165, 0, {Dorian, Major}, .45f, .55f, .55f, .15f, .5f, 2, 0, 6, .5f, .4f, .5f, .6f, "Underground plugg, airy and spaced out" },
    { "Iayze type", "Artist type", F::Plugg, 145, 160, 0, {Major, Lydian, Dorian}, .5f, .6f, .55f, .1f, .5f, 2, 0, 6, .55f, .4f, .6f, .75f, "Sweet bells, fast flows over bounce" },
    { "Fakemink type", "Artist type", F::Hyper, 140, 165, 0, {Minor, Dorian, Lydian}, .35f, .5f, .6f, .1f, .3f, 2, 3, 6, .55f, .6f, .45f, .4f, "UK underground, glossy and strange" },
    { "Lucy Bedroque type", "Artist type", F::Ambient, 130, 160, 0, {Lydian, WholeTone, Dorian}, .4f, .45f, .5f, .1f, .45f, 5, 0, 6, .5f, .8f, .5f, .6f, "Dreamy, broken, unpredictable" },
    { "Jaydes type", "Artist type", F::Rage, 150, 170, 0, {Minor, Phrygian}, .4f, .5f, .7f, .1f, .5f, 0, 3, 6, .6f, .5f, .2f, .3f, "Rage stabs with weird melodic twists" },
    { "Yuke type", "Artist type", F::Plugg, 140, 160, 0, {Minor, Dorian}, .45f, .55f, .55f, .1f, .5f, 2, 0, 6, .5f, .55f, .35f, .55f, "Underground, hazy and odd" },
    { "Lil Uzi Vert type", "Artist type", F::Trap, 145, 165, 0, {Minor, Major, HarmMinor}, .5f, .65f, .55f, .15f, .45f, 1, 1, 6, .65f, .4f, .45f, .45f, "Spacey bouncy leads, fast hats" },
    { "Frank Ocean type", "Artist type", F::AltRnB, 70, 100, .1f, {Lydian, Major, Dorian}, 0, .3f, .3f, .3f, .1f, 2, 0, 5, .3f, .5f, .6f, .15f, "Sparse, warm, unusual chords" },
    { "Ronmulas type", "Artist type", F::Rage, 150, 175, 0, {Phrygian, Locrian}, .45f, .5f, .7f, .1f, .5f, 5, 1, 6, .5f, .7f, .1f, .3f, "Abrasive underground textures" },
    { "A$AP Rocky type", "Artist type", F::Trap, 70, 140, .05f, {Minor, Phrygian, Dorian}, .35f, .5f, .45f, .25f, .4f, 4, 0, 5, .4f, .5f, .2f, .3f, "Cloudy, screwed, psychedelic" },
    { "Kid Cudi type", "Artist type", F::Psych, 90, 115, .05f, {Minor, Dorian}, .05f, .45f, .4f, .3f, .2f, 4, 0, 5, .4f, .45f, .3f, .2f, "Moody synth hums, spacey" },
    { "J. Cole type", "Artist type", F::BoomBap, 84, 96, .2f, {Dorian, Minor}, .05f, .45f, .45f, .55f, .1f, 1, 0, 5, .4f, .2f, .4f, .1f, "Soulful samples, warm keys" },
    { "Drake type", "Artist type", F::AltRnB, 70, 110, .05f, {Minor, Dorian}, .3f, .4f, .4f, .2f, .3f, 1, 0, 5, .35f, .25f, .3f, .2f, "Moody, muted pads, sparse drums" },
    { "Tame Impala type", "Artist type", F::Psych, 100, 120, .05f, {Major, Mixolydian, Dorian}, 0, .55f, .5f, .55f, .1f, 2, 0, 5, .5f, .45f, .65f, .15f, "Phased synths, heavy fills, dreamy" },
    { "Pharrell Williams type", "Artist type", F::Funk, 100, 115, .15f, {Dorian, Mixolydian}, 0, .7f, .4f, .5f, 0, 2, 5, 5, .55f, .35f, .7f, .2f, "Minimal funky stabs, quirky rhythm" },
    { "Daft Punk type", "Artist type", F::Funk, 110, 124, .05f, {Dorian, Minor, Mixolydian}, 0, .75f, 0, .3f, 0, 1, 3, 5, .55f, .3f, .55f, .2f, "Filtered disco, robotic loops" },
    { "Justin Timberlake type", "Artist type", F::Funk, 100, 120, .12f, {Minor, Dorian}, .05f, .75f, .45f, .5f, 0, 1, 5, 5, .55f, .3f, .5f, .2f, "Timbaland-style beatbox grooves" },
    { "Michael Jackson type", "Artist type", F::Funk, 110, 125, .08f, {Minor, Dorian, Mixolydian}, 0, .8f, .3f, .5f, 0, 1, 5, 5, .6f, .25f, .55f, .1f, "Tight funk-pop, syncopated bass" },
    };
    return s;
}
}
