#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace av;

juce::AudioProcessorValueTreeState::ParameterLayout AnVilleProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout L;
    for (int p = 0; p < NumP; ++p) {
        const auto& i = paramInfo (p); juce::ParameterID id { i.id, 1 };
        if (i.isInt) {
            juce::StringArray names;
            if (p == pVoice) for (auto& s : voiceNames()) names.add (s);
            else if (p == pTransMode) for (auto& s : transformNames()) names.add (s);
            else if (p == pRevLen) for (auto& s : revLenNames()) names.add (s);
            else for (auto& s : rateNames()) names.add (s);
            L.add (std::make_unique<juce::AudioParameterChoice> (id, i.name, names, (int) i.def));
        } else {
            juce::String unit = p == pPitch ? " st" : p == pOut ? " dB" : "";
            L.add (std::make_unique<juce::AudioParameterFloat> (id, i.name, juce::NormalisableRange<float> (i.lo, i.hi, 0.f), i.def,
                juce::AudioParameterFloatAttributes().withLabel (unit)));
        }
    }
    return L;
}

AnVilleProcessor::AnVilleProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AnVille2000", layout()) {
    for (int p = 0; p < NumP; ++p) params.push_back (apvts.getParameter (paramInfo (p).id));
}

bool AnVilleProcessor::isBusesLayoutSupported (const BusesLayout& l) const {
    auto o = l.getMainOutputChannelSet();
    if (o != juce::AudioChannelSet::stereo() && o != juce::AudioChannelSet::mono()) return false;
    return l.getMainInputChannelSet() == o;
}

void AnVilleProcessor::prepareToPlay (double sampleRate, int block) { sr = sampleRate; engine.prepare (sampleRate, block); }

float AnVilleProcessor::realValue (int p) const {
    auto* rp = params[(size_t) p];
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (rp)) return (float) c->getIndex();
    return rp->convertFrom0to1 (rp->getValue());
}

juce::File AnVilleProcessor::userFolder() {
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("AnVille 2000");
    f.createDirectory(); return f;
}

void AnVilleProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(); if (n <= 0) return;
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, n);
    Transport t;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) {
        if (auto b = pos->getBpm()) t.bpm = *b;
        if (auto q = pos->getPpqPosition()) t.ppq = *q;
        t.playing = pos->getIsPlaying();
    }
    uiPpq = t.ppq; uiBpm = t.bpm; uiPlaying = t.playing;
    if (lanesDirty) { const juce::SpinLock::ScopedTryLockType l (laneLock); if (l.isLocked()) { audioLanes = lanes; lanesDirty = false; } }
    float v[NumP]; for (int p = 0; p < NumP; ++p) v[p] = realValue (p);
    float* L = buffer.getWritePointer (0); float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (R) engine.process (L, R, n, t, v, audioLanes);
    else { juce::HeapBlock<float> tmp ((size_t) n); std::copy (L, L + n, tmp.get()); engine.process (L, tmp.get(), n, t, v, audioLanes); }
    if (previewOn) renderPreview (L, R ? R : L, n, t.bpm);
}

// ---------- preview synth: rough sketch sounds so you can hear the pattern ----------
void AnVilleProcessor::startPreview (const GenResult& g, bool drums, int role) {
    { const juce::SpinLock::ScopedLockType l (prevLock); prevNotes = g.notes; prevBars = g.bars; prevDrums = drums; prevRole = role; }
    prevDirty = true; previewOn = true;
}
void AnVilleProcessor::renderPreview (float* L, float* R, int n, double bpm) {
    if (prevDirty) { const juce::SpinLock::ScopedTryLockType l (prevLock); if (l.isLocked()) { audioPrev = prevNotes; prevDirty = false; prevPos = 0; for (auto& v : pv) v.on = false; } }
    const double tps = bpm / 60.0 * PPQ / sr; const double loop = (double) prevBars * PPQ * 4;
    for (int i = 0; i < n; ++i) {
        double p0 = prevPos, p1 = prevPos + tps;
        for (auto& nt : audioPrev) if ((nt.start >= p0 && nt.start < p1) || (p1 >= loop && nt.start < p1 - loop)) {
            for (auto& v : pv) if (!v.on) {
                v.on = true; v.pitch = nt.pitch; v.age = 0; v.len = (int) (nt.len / tps); v.vel = nt.vel / 127.f; v.ph = v.ph2 = 0;
                int r = prevRole;
                if (prevDrums) { if (r == RDrums) { int pc = nt.pitch; v.kind = (pc == 60 || pc == 36) ? 1 : (pc == 62 || pc == 61 || pc == 38 || pc == 39) ? 2 : (pc == 66 || pc == 68 || pc == 42 || pc == 46) ? 3 : (pc == 73 || pc == 49) ? 5 : 4; }
                                 else v.kind = r == RKick ? 1 : (r == RSnares || r == RClaps) ? 2 : r == RHats ? 3 : r == RCrash ? 5 : 4; }
                else v.kind = r == R808 ? 6 : 0;
                break; }
        }
        float o = 0;
        for (auto& v : pv) if (v.on) {
            float t = (float) v.age / (float) sr, s = 0;
            switch (v.kind) {
                case 1: { float f = 50 + 120 * std::exp (-t * 30); v.ph += f / (float) sr; s = std::sin (2 * kPi * v.ph) * std::exp (-t * 7); if (t > .5f) v.on = false; } break;
                case 2: s = (rnd.nextFloat() * 2 - 1) * std::exp (-t * 22) * .7f + std::sin (2 * kPi * 190 * t) * std::exp (-t * 30) * .4f; if (t > .3f) v.on = false; break;
                case 3: { float x = rnd.nextFloat() * 2 - 1; s = (x - v.ph2) * std::exp (-t * 60) * .5f; v.ph2 = x; if (t > .12f) v.on = false; } break;
                case 5: { float x = rnd.nextFloat() * 2 - 1; s = (x - v.ph2) * std::exp (-t * 3) * .3f; v.ph2 = x; if (t > 1.5f) v.on = false; } break;
                case 4: s = std::sin (2 * kPi * 420 * t) * std::exp (-t * 40) * .5f; if (t > .15f) v.on = false; break;
                case 6: { float f = 440.f * std::pow (2.f, (v.pitch - 69 - 12) / 12.f); v.ph += f / (float) sr; s = std::tanh (std::sin (2 * kPi * v.ph) * 2.5f) * .6f; if (v.age > v.len) s *= std::exp (-(float) (v.age - v.len) / (float) sr * 30); if (v.age > v.len + (int) (sr * .2)) v.on = false; } break;
                default: { float f = 440.f * std::pow (2.f, (v.pitch - 69) / 12.f); v.ph += f / (float) sr; v.ph -= std::floor (v.ph); s = ((2 * v.ph - 1) * .35f + std::sin (2 * kPi * v.ph) * .4f) * std::min (1.f, t * 200) * (prevRole == RPluck || prevRole == RArp ? std::exp (-t * 8) : 1.f);
                           if (v.age > v.len) s *= std::exp (-(float) (v.age - v.len) / (float) sr * 25); if (v.age > v.len + (int) (sr * .25)) v.on = false; } break;
            }
            o += s * v.vel * .35f; ++v.age;
        }
        L[i] += o; if (R != L) R[i] += o;
        prevPos = p1; if (prevPos >= loop) prevPos -= loop;
    }
}

// ---------- saving with the FL project ----------
void AnVilleProcessor::getStateInformation (juce::MemoryBlock& dest) {
    auto state = apvts.copyState();
    juce::ValueTree g ("Gen");
    g.setProperty ("style", gen.style, nullptr); g.setProperty ("role", gen.role, nullptr); g.setProperty ("root", gen.root, nullptr); g.setProperty ("scale", gen.scale, nullptr);
    g.setProperty ("bars", gen.bars, nullptr); g.setProperty ("bpm", gen.bpm, nullptr); g.setProperty ("octave", gen.octave, nullptr); g.setProperty ("drumMap", gen.drumMap, nullptr);
    g.setProperty ("complexity", gen.complexity, nullptr); g.setProperty ("seed", gen.seed, nullptr);
    g.setProperty ("bankStyle", gen.bankStyle, nullptr); g.setProperty ("bankRole", gen.bankRole, nullptr); g.setProperty ("bankTier", gen.bankTier, nullptr); g.setProperty ("bankItem", gen.bankItem, nullptr); g.setProperty ("tab", gen.tab, nullptr);
    juce::ValueTree ln ("Lanes");
    for (auto& l : getLanes()) {
        juce::ValueTree t ("Lane"); t.setProperty ("target", l.target, nullptr); t.setProperty ("start", l.startBar, nullptr); t.setProperty ("len", l.lengthBars, nullptr);
        t.setProperty ("loop", l.loop, nullptr); t.setProperty ("on", l.enabled, nullptr); t.setProperty ("step", l.step, nullptr); t.setProperty ("name", juce::String (l.name), nullptr);
        juce::String pts; for (auto& p : l.pts) pts << juce::String (p.x, 4) << "," << juce::String (p.y, 4) << ";";
        t.setProperty ("pts", pts, nullptr); ln.appendChild (t, nullptr);
    }
    state.removeChild (state.getChildWithName ("Gen"), nullptr); state.removeChild (state.getChildWithName ("Lanes"), nullptr);
    state.appendChild (g, nullptr); state.appendChild (ln, nullptr); state.setProperty ("version", 1, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}
void AnVilleProcessor::setStateInformation (const void* data, int size) {
    auto xml = getXmlFromBinary (data, size); if (!xml) return;
    auto state = juce::ValueTree::fromXml (*xml); if (!state.isValid() || !state.hasType (apvts.state.getType())) return;
    auto g = state.getChildWithName ("Gen"); auto ln = state.getChildWithName ("Lanes");
    if (g.isValid()) {
        gen.style = g.getProperty ("style", gen.style); gen.role = g.getProperty ("role", gen.role); gen.root = g.getProperty ("root", gen.root); gen.scale = g.getProperty ("scale", gen.scale);
        gen.bars = g.getProperty ("bars", gen.bars); gen.bpm = g.getProperty ("bpm", gen.bpm); gen.octave = g.getProperty ("octave", gen.octave); gen.drumMap = g.getProperty ("drumMap", gen.drumMap);
        gen.complexity = (float) (double) g.getProperty ("complexity", gen.complexity); gen.seed = (juce::int64) g.getProperty ("seed", (juce::int64) gen.seed);
        gen.bankStyle = g.getProperty ("bankStyle", 0); gen.bankRole = g.getProperty ("bankRole", 0); gen.bankTier = g.getProperty ("bankTier", 1); gen.bankItem = g.getProperty ("bankItem", 0); gen.tab = g.getProperty ("tab", 0);
    }
    std::vector<Lane> v;
    if (ln.isValid()) for (auto t : ln) {
        Lane l; l.target = juce::jlimit (0, NumP - 1, (int) t.getProperty ("target", 0)); l.startBar = t.getProperty ("start", 0.0); l.lengthBars = juce::jmax (0.0625, (double) t.getProperty ("len", 1.0));
        l.loop = t.getProperty ("loop", false); l.enabled = t.getProperty ("on", true); l.step = t.getProperty ("step", false); l.name = t.getProperty ("name", "Lane").toString().toStdString();
        for (auto& p : juce::StringArray::fromTokens (t.getProperty ("pts").toString(), ";", "")) { auto xy = juce::StringArray::fromTokens (p, ",", ""); if (xy.size() == 2) l.pts.push_back ({ xy[0].getFloatValue(), xy[1].getFloatValue() }); }
        if (!l.pts.empty()) v.push_back (l);
    }
    state.removeChild (g, nullptr); state.removeChild (ln, nullptr);
    apvts.replaceState (state);
    setLanes (std::move (v)); ++stateVersion;
}

juce::AudioProcessorEditor* AnVilleProcessor::createEditor() { return new AnVilleEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AnVilleProcessor(); }
