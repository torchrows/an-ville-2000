#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace avui {
struct Look : juce::LookAndFeel_V4 {
    Look();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    void drawTabButton (juce::TabBarButton&, juce::Graphics&, bool over, bool down) override;
};
namespace C {
    const juce::Colour bg { 0xff0c0b0d }, panel { 0xff16151a }, line { 0xff2a2830 }, text { 0xffe9e4da }, dim { 0xff8d877e }, acc { 0xffc21d1d }, acc2 { 0xffd9c9a3 };
}
}

class AnVilleEditor;

// Piano-roll view of a generated pattern. Drag it straight into FL Studio.
struct PianoRoll : juce::Component {
    av::GenResult g; bool drums = false; juce::String hint;
    std::function<void()> onDrag;
    void paint (juce::Graphics&) override;
    bool dragging = false;
    void mouseDown (const juce::MouseEvent&) override { dragging = false; }
    void mouseDrag (const juce::MouseEvent& e) override { if (!dragging && e.getDistanceFromDragStart() > 6 && onDrag && !g.notes.empty()) { dragging = true; onDrag(); } }
    void mouseEnter (const juce::MouseEvent&) override { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
};

// Drawn automation lane editor.
struct LaneEditor : juce::Component {
    AnVilleProcessor& proc; int index = -1; int dragPt = -1;
    explicit LaneEditor (AnVilleProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::Point<float> toXY (const av::LanePoint& p) const; av::LanePoint fromXY (juce::Point<float>) const;
    std::vector<av::Lane> lanes; void load();
};

class AnVilleEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer {
public:
    explicit AnVilleEditor (AnVilleProcessor&);
    ~AnVilleEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails&, juce::StringArray& files, bool& canMoveFiles) override;
    void dragOperationEnded (const juce::DragAndDropTarget::SourceDetails&) override {}

    AnVilleProcessor& proc;
    // helpers shared by pages
    av::GenResult bankResult (int style, int role, int tier, int item) const;
    av::GenResult genResult() const;
    juce::File writeMidi (const av::GenResult&, const juce::File& folder) const;
    void refreshAll();
    void setParamReal (int p, float value);
private:
    void timerCallback() override;
    avui::Look look;
    struct Page : juce::Component { AnVilleEditor& ed; explicit Page (AnVilleEditor& e) : ed (e) {} virtual void refresh() {} virtual void tick() {} };
    struct BankPage; struct GenPage; struct MovesPage; struct VoicePage;
    std::unique_ptr<juce::TabbedComponent> tabs;
    std::vector<Page*> pages;
    int lastState = -1;
    juce::Label status;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AnVilleEditor)
};
