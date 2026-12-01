#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/Engine.h"
#include "core/MidiGen.h"

// Settings the generator and browser remember inside the FL project.
struct GenState {
    int style = 1, role = 0, root = -1, scale = -1, bars = 4, bpm = 0, octave = 0, drumMap = 0;
    float complexity = .45f; juce::int64 seed = 1;
    int bankStyle = 0, bankRole = 0, bankTier = 1, bankItem = 0, tab = 0;
};

class AnVilleProcessor : public juce::AudioProcessor {
public:
    AnVilleProcessor();
    ~AnVilleProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "An(Ville) 2000"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    GenState gen;
    juce::RangedAudioParameter* param (int p) { return params[(size_t) p]; }
    float realValue (int p) const;

    // lanes (drawn automation) - edited on the UI thread, played on the audio thread
    std::vector<av::Lane> getLanes() const { const juce::SpinLock::ScopedLockType l (laneLock); return lanes; }
    void setLanes (std::vector<av::Lane> v) { { const juce::SpinLock::ScopedLockType l (laneLock); lanes = std::move (v); } lanesDirty = true; ++lanesVersion; }
    std::atomic<int> lanesVersion { 0 };

    // MIDI preview through the plugin's output
    void startPreview (const av::GenResult& g, bool drums, int role);
    void stopPreview() { previewOn = false; }
    bool isPreviewing() const { return previewOn; }

    std::atomic<double> uiPpq { 0 }, uiBpm { 120 }; std::atomic<bool> uiPlaying { false };
    float effective (int p) const { return engine.effective[p]; }
    std::atomic<int> stateVersion { 0 };   // bumps when a project is loaded, so the UI refreshes

    static juce::File userFolder();
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::vector<juce::RangedAudioParameter*> params;
    av::Engine engine;
    mutable juce::SpinLock laneLock; std::vector<av::Lane> lanes, audioLanes; std::atomic<bool> lanesDirty { false };
    // preview synth
    juce::SpinLock prevLock; std::vector<av::Note> prevNotes, audioPrev; std::atomic<bool> prevDirty { false }, previewOn { false };
    bool prevDrums = false; int prevRole = 0, prevBars = 4; double prevPos = 0; double sr = 44100;
    struct Voice { bool on = false; int pitch = 60, len = 0, age = 0; float vel = 1, ph = 0, ph2 = 0; int kind = 0; } pv[24];
    juce::Random rnd;
    void renderPreview (float* L, float* R, int n, double bpm);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AnVilleProcessor)
};
