#include "PluginEditor.h"
#include "core/Rng.h"
using namespace av;
using namespace avui;

static juce::Font F (float h, bool bold = false) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }
static const float TIER_CX[3] = { .15f, .5f, .88f };
static const char* TIER_NAME[3] = { "Simple", "Genius", "Surprisingly unique" };
static constexpr int BANK_ITEMS = 50;

// ======================= look =======================
Look::Look() {
    setColour (juce::ResizableWindow::backgroundColourId, C::bg);
    setColour (juce::TextButton::buttonColourId, C::panel); setColour (juce::TextButton::buttonOnColourId, C::acc);
    setColour (juce::TextButton::textColourOffId, C::text); setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::ComboBox::backgroundColourId, C::panel); setColour (juce::ComboBox::textColourId, C::text); setColour (juce::ComboBox::outlineColourId, C::line); setColour (juce::ComboBox::arrowColourId, C::acc2);
    setColour (juce::PopupMenu::backgroundColourId, C::panel); setColour (juce::PopupMenu::textColourId, C::text); setColour (juce::PopupMenu::highlightedBackgroundColourId, C::acc); setColour (juce::PopupMenu::headerTextColourId, C::acc2);
    setColour (juce::Label::textColourId, C::text);
    setColour (juce::Slider::textBoxTextColourId, C::text); setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack); setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::trackColourId, C::acc); setColour (juce::Slider::backgroundColourId, C::line); setColour (juce::Slider::thumbColourId, C::acc2);
    setColour (juce::ListBox::backgroundColourId, C::panel); setColour (juce::ListBox::outlineColourId, C::line);
    setColour (juce::TabbedComponent::backgroundColourId, C::bg); setColour (juce::TabbedComponent::outlineColourId, C::line);
    setColour (juce::ScrollBar::thumbColourId, C::line); setColour (juce::ToggleButton::textColourId, C::text); setColour (juce::ToggleButton::tickColourId, C::acc);
}
void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) {
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4); float d = std::min (r.getWidth(), r.getHeight()); r = r.withSizeKeepingCentre (d, d);
    auto c = r.getCentre(); float rad = d / 2 - 3, ang = a0 + pos * (a1 - a0);
    juce::Path bgArc; bgArc.addCentredArc (c.x, c.y, rad, rad, 0, a0, a1, true); g.setColour (C::line); g.strokePath (bgArc, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path arc; arc.addCentredArc (c.x, c.y, rad, rad, 0, a0, ang, true); g.setColour (C::acc); g.strokePath (arc, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (C::bg); g.fillEllipse (r.reduced (8)); g.setColour (C::acc2);
    g.drawLine (c.x + std::sin (ang) * (rad - 12), c.y - std::cos (ang) * (rad - 12), c.x + std::sin (ang) * (rad - 4), c.y - std::cos (ang) * (rad - 4), 2.f);
}
void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced (1); bool on = b.getToggleState();
    g.setColour (on ? C::acc : (down ? C::line.brighter (.2f) : over ? C::line : C::panel)); g.fillRoundedRectangle (r, 4);
    g.setColour (on ? C::acc.brighter (.3f) : C::line); g.drawRoundedRectangle (r, 4, 1);
}
juce::Font Look::getTextButtonFont (juce::TextButton&, int h) { return F (std::min (14.f, h * .5f), true); }
void Look::drawTabButton (juce::TabBarButton& b, juce::Graphics& g, bool over, bool) {
    auto r = b.getLocalBounds().toFloat(); bool on = b.getToggleState();
    g.setColour (on ? C::panel : C::bg); g.fillRect (r);
    if (on) { g.setColour (C::acc); g.fillRect (r.removeFromBottom (3)); }
    g.setColour (on ? C::text : over ? C::acc2 : C::dim); g.setFont (F (15, true)); g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

// ======================= piano roll =======================
void PianoRoll::paint (juce::Graphics& gr) {
    auto r = getLocalBounds().toFloat(); gr.setColour (C::panel); gr.fillRoundedRectangle (r, 6); gr.setColour (C::line); gr.drawRoundedRectangle (r.reduced (.5f), 6, 1);
    r = r.reduced (10, 22);
    const int bars = std::max (1, g.bars), total = bars * PPQ * 4;
    for (int b = 0; b <= bars * 4; ++b) { float x = r.getX() + r.getWidth() * b / (bars * 4.f); gr.setColour (b % 4 == 0 ? C::line.brighter (.3f) : C::line); gr.drawVerticalLine ((int) x, r.getY(), r.getBottom()); }
    if (g.notes.empty()) { gr.setColour (C::dim); gr.setFont (F (14)); gr.drawText ("Nothing here yet", getLocalBounds(), juce::Justification::centred); return; }
    int lo = 127, hi = 0; for (auto& n : g.notes) { lo = std::min (lo, n.pitch); hi = std::max (hi, n.pitch); }
    lo -= 1; hi += 1; float rowH = r.getHeight() / (float) (hi - lo + 1);
    for (auto& n : g.notes) {
        float x = r.getX() + r.getWidth() * n.start / (float) total, w = std::max (2.f, r.getWidth() * n.len / (float) total);
        float y = r.getBottom() - (n.pitch - lo + 1) * rowH;
        gr.setColour (C::acc.interpolatedWith (C::acc2, n.vel / 127.f * .7f)); gr.fillRoundedRectangle (x, y, w - 1, std::max (2.f, rowH - 1), 1.5f);
    }
    gr.setColour (C::dim); gr.setFont (F (12));
    gr.drawText (juce::String (g.name) + "   ·   " + juce::String ((int) g.notes.size()) + " notes", getLocalBounds().reduced (10, 3).removeFromTop (16), juce::Justification::left);
    gr.setColour (C::acc2); gr.drawText (hint.isEmpty() ? juce::String ("Drag me into FL Studio") : hint, getLocalBounds().reduced (10, 3).removeFromBottom (16), juce::Justification::right);
}

// ======================= lane editor =======================
void LaneEditor::load() { lanes = proc.getLanes(); if (index >= (int) lanes.size()) index = (int) lanes.size() - 1; repaint(); }
juce::Point<float> LaneEditor::toXY (const LanePoint& p) const { auto r = getLocalBounds().toFloat().reduced (12, 14); return { r.getX() + p.x * r.getWidth(), r.getBottom() - p.y * r.getHeight() }; }
LanePoint LaneEditor::fromXY (juce::Point<float> q) const { auto r = getLocalBounds().toFloat().reduced (12, 14); return { juce::jlimit (0.f, 1.f, (q.x - r.getX()) / r.getWidth()), juce::jlimit (0.f, 1.f, (r.getBottom() - q.y) / r.getHeight()) }; }
void LaneEditor::paint (juce::Graphics& g) {
    auto r = getLocalBounds().toFloat(); g.setColour (C::panel); g.fillRoundedRectangle (r, 6); g.setColour (C::line); g.drawRoundedRectangle (r.reduced (.5f), 6, 1);
    if (index < 0 || index >= (int) lanes.size()) { g.setColour (C::dim); g.setFont (F (14)); g.drawText ("Add a move or a blank lane, then draw its curve here", getLocalBounds(), juce::Justification::centred); return; }
    auto& l = lanes[(size_t) index]; auto in = r.reduced (12, 14);
    int beats = (int) std::round (l.lengthBars * 4); for (int b = 0; b <= std::min (beats, 64); ++b) { float x = in.getX() + in.getWidth() * b / std::max (1, beats); g.setColour (b % 4 == 0 ? C::line.brighter (.3f) : C::line); g.drawVerticalLine ((int) x, in.getY(), in.getBottom()); }
    juce::Path p; for (size_t i = 0; i < l.pts.size(); ++i) { auto q = toXY (l.pts[i]); if (i == 0) { p.startNewSubPath (in.getX(), q.y); p.lineTo (q); } else { if (l.step) p.lineTo (q.x, toXY (l.pts[i - 1]).y); p.lineTo (q); } }
    if (!l.pts.empty()) p.lineTo (in.getRight(), toXY (l.pts.back()).y);
    g.setColour (C::acc); g.strokePath (p, juce::PathStrokeType (2.f));
    for (auto& pt : l.pts) { auto q = toXY (pt); g.setColour (C::acc2); g.fillEllipse (q.x - 5, q.y - 5, 10, 10); }
    auto& pi = paramInfo (l.target); g.setColour (C::dim); g.setFont (F (12));
    g.drawText (juce::String (pi.name) + "  ·  top " + juce::String (pi.hi, pi.isInt ? 0 : 1) + "  ·  bottom " + juce::String (pi.lo, pi.isInt ? 0 : 1) + "   (click to add a point, drag to move, double-click to delete)", getLocalBounds().reduced (12, 1).removeFromTop (14), juce::Justification::left);
}
void LaneEditor::mouseDown (const juce::MouseEvent& e) {
    if (index < 0 || index >= (int) lanes.size()) return; auto& pts = lanes[(size_t) index].pts; dragPt = -1;
    for (size_t i = 0; i < pts.size(); ++i) if (toXY (pts[i]).getDistanceFrom (e.position) < 9) { dragPt = (int) i; return; }
    auto np = fromXY (e.position); auto it = std::lower_bound (pts.begin(), pts.end(), np, [] (const LanePoint& a, const LanePoint& b) { return a.x < b.x; });
    dragPt = (int) (pts.insert (it, np) - pts.begin()); repaint();
}
void LaneEditor::mouseDrag (const juce::MouseEvent& e) {
    if (index < 0 || dragPt < 0 || index >= (int) lanes.size()) return; auto& pts = lanes[(size_t) index].pts; if (dragPt >= (int) pts.size()) return;
    auto np = fromXY (e.position); float lo = dragPt > 0 ? pts[(size_t) dragPt - 1].x : 0.f, hi = dragPt + 1 < (int) pts.size() ? pts[(size_t) dragPt + 1].x : 1.f;
    np.x = juce::jlimit (lo, hi, np.x); pts[(size_t) dragPt] = np; repaint();
}
void LaneEditor::mouseUp (const juce::MouseEvent&) { if (index >= 0) proc.setLanes (lanes); dragPt = -1; }
void LaneEditor::mouseDoubleClick (const juce::MouseEvent& e) {
    if (index < 0 || index >= (int) lanes.size()) return; auto& pts = lanes[(size_t) index].pts;
    for (size_t i = 0; i < pts.size(); ++i) if (toXY (pts[i]).getDistanceFrom (e.position) < 9 && pts.size() > 1) { pts.erase (pts.begin() + (long) i); proc.setLanes (lanes); repaint(); return; }
}

// ======================= shared helpers =======================
GenResult AnVilleEditor::bankResult (int style, int role, int tier, int item) const {
    GenParams p; p.style = style; p.role = role; p.bars = 4; p.complexity = juce::jlimit (0.f, 1.f, TIER_CX[tier] + (item % 5) * .02f - .04f);
    p.seed = hashMix ((uint64_t) (style * 1000 + role), (uint64_t) (tier * 1000 + item + 1)); p.drumMap = proc.gen.drumMap; return generate (p);
}
GenResult AnVilleEditor::genResult() const {
    const auto& s = proc.gen; GenParams p; p.style = s.style; p.role = s.role; p.root = s.root; p.scale = s.scale; p.bars = s.bars; p.complexity = s.complexity;
    p.seed = (uint64_t) s.seed; p.bpm = s.bpm; p.octave = s.octave; p.drumMap = s.drumMap; return generate (p);
}
juce::File AnVilleEditor::writeMidi (const GenResult& g, const juce::File& folder) const {
    folder.createDirectory(); auto bytes = writeSmf (g, g.name);
    auto f = folder.getChildFile (juce::String (safeFileName (g.name)) + ".mid");
    f.replaceWithData (bytes.data(), bytes.size()); return f;
}
void AnVilleEditor::setParamReal (int p, float value) { auto* rp = proc.param (p); rp->beginChangeGesture(); rp->setValueNotifyingHost (rp->convertTo0to1 (value)); rp->endChangeGesture(); }

// ======================= MIDI BANK page =======================
struct AnVilleEditor::BankPage : Page, juce::ListBoxModel {
    struct StyleModel : juce::ListBoxModel {
        BankPage& b; explicit StyleModel (BankPage& p) : b (p) {}
        int getNumRows() override { return (int) styles().size(); }
        void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel) override {
            if (row < 0 || row >= getNumRows()) return; auto& s = styles()[(size_t) row];
            if (sel) { g.setColour (C::acc); g.fillRect (0, 0, w, h); }
            bool firstOfGroup = row == 0 || styles()[(size_t) row - 1].group != s.group;
            g.setColour (sel ? juce::Colours::white : C::text); g.setFont (F (14, firstOfGroup)); g.drawText (s.name, 10, 0, w - 70, h, juce::Justification::centredLeft);
            g.setColour (sel ? juce::Colours::white : C::dim); g.setFont (F (11)); g.drawText (s.group == "Genre" ? "GENRE" : "TYPE", w - 60, 0, 52, h, juce::Justification::centredRight);
        }
        void selectedRowsChanged (int r) override { if (r >= 0) { if (r != b.ed.proc.gen.bankStyle) b.ed.proc.gen.bankItem = 0; b.ed.proc.gen.bankStyle = r; b.rebuild(); } }
    };
    StyleModel sm { *this }; juce::ListBox styleList { "styles", nullptr }, itemList { "items", nullptr };
    juce::OwnedArray<juce::TextButton> roleBtns, tierBtns;
    PianoRoll roll; juce::TextButton prev { "Preview" }, expList { "Save these 50" }, expAll { "Save whole bank" }, openF { "Open folder" };
    juce::Label title, about, msg; std::vector<GenResult> items;
    explicit BankPage (AnVilleEditor& e) : Page (e) {
        styleList.setModel (&sm); styleList.setRowHeight (24); addAndMakeVisible (styleList);
        itemList.setModel (this); itemList.setRowHeight (26); addAndMakeVisible (itemList);
        for (int r = 0; r < NumRoles; ++r) { auto* b = roleBtns.add (new juce::TextButton (roleNames()[(size_t) r])); b->setClickingTogglesState (false); b->onClick = [this, r] { ed.proc.gen.bankRole = r; ed.proc.gen.bankItem = 0; rebuild(); }; addAndMakeVisible (b); }
        for (int t = 0; t < 3; ++t) { auto* b = tierBtns.add (new juce::TextButton (TIER_NAME[t])); b->onClick = [this, t] { ed.proc.gen.bankTier = t; rebuild(); }; addAndMakeVisible (b); }
        roll.onDrag = [this] { auto f = ed.writeMidi (current(), AnVilleProcessor::userFolder().getChildFile ("Dragged")); juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, &roll); };
        addAndMakeVisible (roll);
        prev.onClick = [this] { if (ed.proc.isPreviewing()) ed.proc.stopPreview(); else ed.proc.startPreview (current(), roleIsDrum (ed.proc.gen.bankRole), ed.proc.gen.bankRole); };
        expList.onClick = [this] { auto& s = styles()[(size_t) ed.proc.gen.bankStyle]; auto dir = folderFor (ed.proc.gen.bankStyle, ed.proc.gen.bankRole, ed.proc.gen.bankTier);
            for (int i = 0; i < BANK_ITEMS; ++i) { auto g = ed.bankResult (ed.proc.gen.bankStyle, ed.proc.gen.bankRole, ed.proc.gen.bankTier, i); g.name = juce::String (i + 1).paddedLeft ('0', 2).toStdString() + " - " + g.name; ed.writeMidi (g, dir); }
            msg.setText ("Saved 50 files to " + dir.getFullPathName(), juce::dontSendNotification); juce::ignoreUnused (s); dir.revealToUser(); };
        expAll.onClick = [this] { exportAll(); };
        openF.onClick = [] { AnVilleProcessor::userFolder().revealToUser(); };
        for (auto* b : { &prev, &expList, &expAll, &openF }) addAndMakeVisible (b);
        title.setFont (F (20, true)); about.setFont (F (13)); about.setColour (juce::Label::textColourId, C::dim); msg.setFont (F (12)); msg.setColour (juce::Label::textColourId, C::acc2);
        for (auto* l : { &title, &about, &msg }) addAndMakeVisible (l);
        refresh();
    }
    ~BankPage() override { itemList.setModel (nullptr); styleList.setModel (nullptr); }
    static juce::File folderFor (int s, int r, int t) {
        auto& st = styles()[(size_t) s];
        return AnVilleProcessor::userFolder().getChildFile ("MIDI Bank").getChildFile (st.group).getChildFile (safeFileName (st.name)).getChildFile (safeFileName (roleNames()[(size_t) r])).getChildFile (juce::String (t + 1) + " " + TIER_NAME[t]);
    }
    void exportAll() {
        expAll.setEnabled (false); msg.setText ("Saving the whole bank (10 per tier)…", juce::dontSendNotification);
        juce::Component::SafePointer<BankPage> sp (this); auto* edp = &ed;
        juce::Thread::launch ([sp, edp] {
            int n = 0;
            for (int s = 0; s < (int) styles().size(); ++s) for (int r = 0; r < NumRoles; ++r) for (int t = 0; t < 3; ++t) { auto dir = folderFor (s, r, t); for (int i = 0; i < 10; ++i) { auto g = edp->bankResult (s, r, t, i); g.name = juce::String (i + 1).paddedLeft ('0', 2).toStdString() + " - " + g.name; auto bytes = writeSmf (g, g.name); dir.createDirectory(); dir.getChildFile (juce::String (safeFileName (g.name)) + ".mid").replaceWithData (bytes.data(), bytes.size()); ++n; } }
            juce::MessageManager::callAsync ([sp, n] { if (sp) { sp->expAll.setEnabled (true); sp->msg.setText ("Saved " + juce::String (n) + " MIDI files to Documents/AnVille 2000/MIDI Bank", juce::dontSendNotification); AnVilleProcessor::userFolder().getChildFile ("MIDI Bank").revealToUser(); } });
        });
    }
    GenResult current() const { auto& s = ed.proc.gen; int i = juce::jlimit (0, (int) items.size() - 1, s.bankItem); return items.empty() ? GenResult() : items[(size_t) i]; }
    void rebuild() {
        auto& s = ed.proc.gen; items.clear(); for (int i = 0; i < BANK_ITEMS; ++i) items.push_back (ed.bankResult (s.bankStyle, s.bankRole, s.bankTier, i));
        for (int r = 0; r < NumRoles; ++r) roleBtns[r]->setToggleState (r == s.bankRole, juce::dontSendNotification);
        for (int t = 0; t < 3; ++t) tierBtns[t]->setToggleState (t == s.bankTier, juce::dontSendNotification);
        auto& st = styles()[(size_t) s.bankStyle]; title.setText (juce::String (st.name) + "  ·  " + juce::String (roleNames()[(size_t) s.bankRole]), juce::dontSendNotification);
        about.setText (juce::String (st.about) + "   ·   " + feelName (st.feel) + " feel, " + juce::String (st.bpmLo) + "-" + juce::String (st.bpmHi) + " bpm", juce::dontSendNotification);
        itemList.updateContent(); itemList.selectRow (juce::jlimit (0, BANK_ITEMS - 1, s.bankItem), true, true); itemList.repaint();
        roll.g = current(); roll.drums = roleIsDrum (s.bankRole); roll.repaint();
        if (ed.proc.isPreviewing()) ed.proc.startPreview (current(), roleIsDrum (s.bankRole), s.bankRole);
    }
    void refresh() override { styleList.selectRow (ed.proc.gen.bankStyle, false, true); rebuild(); }
    void tick() override { prev.setButtonText (ed.proc.isPreviewing() ? "Stop" : "Preview"); }
    // items list
    int getNumRows() override { return (int) items.size(); }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel) override {
        if (row < 0 || row >= (int) items.size()) return; auto& it = items[(size_t) row];
        if (sel) { g.setColour (C::acc); g.fillRect (0, 0, w, h); }
        g.setColour (sel ? juce::Colours::white : C::text); g.setFont (F (14, true)); g.drawText (juce::String (row + 1).paddedLeft ('0', 2), 8, 0, 30, h, juce::Justification::centredLeft);
        g.setFont (F (13)); g.drawText (juce::String (it.keyName) + "  ·  " + juce::String (it.bpm) + " bpm  ·  " + juce::String ((int) it.notes.size()) + " notes", 40, 0, w - 120, h, juce::Justification::centredLeft);
        g.setColour (sel ? juce::Colours::white : C::dim); g.setFont (F (11)); g.drawText ("drag", w - 50, 0, 42, h, juce::Justification::centredRight);
    }
    void selectedRowsChanged (int r) override { if (r >= 0 && r < (int) items.size()) { ed.proc.gen.bankItem = r; roll.g = items[(size_t) r]; roll.repaint(); if (ed.proc.isPreviewing()) ed.proc.startPreview (current(), roleIsDrum (ed.proc.gen.bankRole), ed.proc.gen.bankRole); } }
    juce::var getDragSourceDescription (const juce::SparseSet<int>& rows) override { return rows.isEmpty() ? juce::var() : juce::var ("bank:" + juce::String (rows[0])); }
    void resized() override {
        auto r = getLocalBounds().reduced (12);
        styleList.setBounds (r.removeFromLeft (250)); r.removeFromLeft (12);
        auto top = r.removeFromTop (52); title.setBounds (top.removeFromTop (28)); about.setBounds (top);
        auto grid = r.removeFromTop (104); int bw = grid.getWidth() / 8;
        for (int i = 0; i < NumRoles; ++i) roleBtns[i]->setBounds (grid.getX() + (i % 8) * bw, grid.getY() + (i / 8) * 34, bw - 4, 30);
        auto tier = grid.withTrimmedTop (72); int tw = tier.getWidth() / 3; for (int t = 0; t < 3; ++t) tierBtns[t]->setBounds (tier.getX() + t * tw, tier.getY(), tw - 4, 30);
        r.removeFromTop (8); auto bottom = r.removeFromBottom (36); msg.setBounds (r.removeFromBottom (20));
        int bbw = bottom.getWidth() / 4; for (auto* b : { &prev, &expList, &expAll, &openF }) b->setBounds (bottom.removeFromLeft (bbw).reduced (2, 2));
        itemList.setBounds (r.removeFromLeft (300)); r.removeFromLeft (10); roll.setBounds (r);
    }
};

// ======================= GENERATOR page =======================
struct AnVilleEditor::GenPage : Page {
    juce::ComboBox style, role, key, scale, bars, octave, drumMap; juce::Slider cx, bpm; juce::Label cxName, cxLab, bpmLab, info, msg;
    juce::TextButton gen { "Generate" }, back { "Previous" }, prev { "Preview" }, save { "Save MIDI" }, kit { "Make full kit" }, dragChip { "Drag into FL" };
    PianoRoll roll; std::vector<juce::int64> history; juce::OwnedArray<juce::Label> labels;
    void lab (juce::Component& c, const juce::String& t) { auto* l = labels.add (new juce::Label ({}, t)); l->setFont (F (12)); l->setColour (juce::Label::textColourId, C::dim); l->attachToComponent (&c, false); }
    explicit GenPage (AnVilleEditor& e) : Page (e) {
        juce::String grp; int id = 1;
        for (auto& s : styles()) { if (s.group != grp) { grp = s.group; style.addSectionHeading (grp == "Genre" ? "Genres" : "Artist types"); } style.addItem (s.name, id++); }
        for (int r = 0; r < NumRoles; ++r) role.addItem (roleNames()[(size_t) r], r + 1);
        key.addItem ("Auto", 1); const char* nm[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" }; for (int k = 0; k < 12; ++k) key.addItem (nm[k], k + 2);
        scale.addItem ("Style default", 1); for (int s = 0; s < NumScales; ++s) scale.addItem (scaleName (s), s + 2);
        for (int b : { 1, 2, 4, 8 }) bars.addItem (juce::String (b) + (b == 1 ? " bar" : " bars"), b);
        for (int o = -2; o <= 2; ++o) octave.addItem (o == 0 ? "Normal" : (o > 0 ? "+" : "") + juce::String (o) + " oct", o + 3);
        drumMap.addItem ("One sample per channel (C5)", 1); drumMap.addItem ("FPC / General MIDI kit", 2);
        for (auto* c : { &style, &role, &key, &scale, &bars, &octave, &drumMap }) { addAndMakeVisible (c); c->onChange = [this] { pull(); }; }
        lab (style, "Genre / sound"); lab (role, "Part"); lab (key, "Key"); lab (scale, "Scale"); lab (bars, "Length"); lab (octave, "Octave"); lab (drumMap, "Drum notes");
        cx.setSliderStyle (juce::Slider::LinearHorizontal); cx.setRange (0, 1, .01); cx.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); cx.onValueChange = [this] { pull(); };
        bpm.setSliderStyle (juce::Slider::LinearHorizontal); bpm.setRange (0, 200, 1); bpm.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 20);
        bpm.textFromValueFunction = [] (double v) { return v < 50 ? juce::String ("Auto") : juce::String ((int) v) + " bpm"; }; bpm.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue(); };
        bpm.onValueChange = [this] { pull(); };
        cxLab.setText ("Simple                     Genius                     Surprisingly unique", juce::dontSendNotification); cxLab.setFont (F (12)); cxLab.setColour (juce::Label::textColourId, C::dim);
        cxName.setFont (F (16, true)); cxName.setColour (juce::Label::textColourId, C::acc2); bpmLab.setText ("Tempo", juce::dontSendNotification); bpmLab.setFont (F (12)); bpmLab.setColour (juce::Label::textColourId, C::dim);
        for (auto* c : std::initializer_list<juce::Component*> { &cx, &bpm, &cxLab, &cxName, &bpmLab, &info, &msg, &gen, &back, &prev, &save, &kit, &dragChip, &roll }) addAndMakeVisible (c);
        gen.setToggleState (true, juce::dontSendNotification);
        gen.onClick = [this] { history.push_back (ed.proc.gen.seed); ed.proc.gen.seed = (juce::int64) (juce::Random::getSystemRandom().nextInt64() & 0x7fffffffffffLL) + 1; update(); };
        back.onClick = [this] { if (!history.empty()) { ed.proc.gen.seed = history.back(); history.pop_back(); update(); } };
        prev.onClick = [this] { if (ed.proc.isPreviewing()) ed.proc.stopPreview(); else ed.proc.startPreview (roll.g, roleIsDrum (ed.proc.gen.role), ed.proc.gen.role); };
        save.onClick = [this] { auto f = ed.writeMidi (roll.g, AnVilleProcessor::userFolder().getChildFile ("Generated")); msg.setText ("Saved " + f.getFileName(), juce::dontSendNotification); f.revealToUser(); };
        kit.onClick = [this] { makeKit(); };
        auto drag = [this] { auto f = ed.writeMidi (roll.g, AnVilleProcessor::userFolder().getChildFile ("Dragged")); juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, &roll); };
        roll.onDrag = drag; dragChip.onClick = [this] { msg.setText ("Click and drag the piano roll (or a row in the bank) onto a channel or the playlist in FL.", juce::dontSendNotification); };
        info.setFont (F (13)); info.setColour (juce::Label::textColourId, C::dim); msg.setFont (F (12)); msg.setColour (juce::Label::textColourId, C::acc2);
        refresh();
    }
    void makeKit() {
        auto& s = ed.proc.gen; GenParams p; p.style = s.style; p.root = s.root; p.scale = s.scale; p.bars = s.bars; p.complexity = s.complexity; p.seed = (uint64_t) s.seed; p.bpm = s.bpm; p.octave = s.octave; p.drumMap = s.drumMap;
        p.role = R808; auto first = generate (p);
        auto dir = AnVilleProcessor::userFolder().getChildFile ("Kits").getChildFile (juce::String (safeFileName (styles()[(size_t) s.style].name)) + " - " + first.keyName + " - " + juce::String (first.bpm) + "bpm - " + juce::String (s.seed % 100000));
        for (int r = 0; r < NumRoles; ++r) { p.role = r; auto g = generate (p); ed.writeMidi (g, dir); }
        msg.setText ("Saved a matching 16-part kit (same key, tempo and chords) to " + dir.getFileName(), juce::dontSendNotification); dir.revealToUser();
    }
    void pull() {
        auto& s = ed.proc.gen; s.style = style.getSelectedId() - 1; s.role = role.getSelectedId() - 1; s.root = key.getSelectedId() - 2; s.scale = scale.getSelectedId() - 2;
        s.bars = bars.getSelectedId(); s.octave = octave.getSelectedId() - 3; s.drumMap = drumMap.getSelectedId() - 1; s.complexity = (float) cx.getValue(); s.bpm = bpm.getValue() < 50 ? 0 : (int) bpm.getValue();
        update();
    }
    void update() {
        auto& s = ed.proc.gen; roll.g = ed.genResult(); roll.drums = roleIsDrum (s.role); roll.repaint();
        cxName.setText (juce::String ("Complexity: ") + complexityName (s.complexity), juce::dontSendNotification);
        info.setText (juce::String (roll.g.keyName) + "  ·  " + juce::String (roll.g.bpm) + " bpm  ·  seed " + juce::String (s.seed % 1000000) + "  ·  every part made with the same seed fits together", juce::dontSendNotification);
        if (ed.proc.isPreviewing()) ed.proc.startPreview (roll.g, roleIsDrum (s.role), s.role);
    }
    void refresh() override {
        auto& s = ed.proc.gen; auto n = juce::dontSendNotification;
        style.setSelectedId (s.style + 1, n); role.setSelectedId (s.role + 1, n); key.setSelectedId (s.root + 2, n); scale.setSelectedId (s.scale + 2, n); bars.setSelectedId (s.bars, n);
        octave.setSelectedId (s.octave + 3, n); drumMap.setSelectedId (s.drumMap + 1, n); cx.setValue (s.complexity, n); bpm.setValue (s.bpm, n); update();
    }
    void tick() override { prev.setButtonText (ed.proc.isPreviewing() ? "Stop" : "Preview"); }
    void resized() override {
        auto r = getLocalBounds().reduced (12); r.removeFromTop (18);
        auto row = r.removeFromTop (30); int w = row.getWidth() / 7;
        for (auto* c : { &style, &role, &key, &scale, &bars, &octave, &drumMap }) c->setBounds (row.removeFromLeft (w).reduced (3, 0));
        r.removeFromTop (14); auto cxr = r.removeFromTop (62); cxName.setBounds (cxr.removeFromTop (22)); cx.setBounds (cxr.removeFromTop (24).removeFromLeft (cxr.getWidth() * 2 / 3)); cxLab.setBounds (cxr.removeFromLeft (cxr.getWidth() * 2 / 3));
        auto br = r.removeFromTop (28); bpmLab.setBounds (br.removeFromLeft (60)); bpm.setBounds (br.removeFromLeft (360));
        r.removeFromTop (8); auto btn = r.removeFromTop (38); int bw = btn.getWidth() / 6;
        for (auto* b : { &gen, &back, &prev, &save, &kit, &dragChip }) b->setBounds (btn.removeFromLeft (bw).reduced (3, 2));
        r.removeFromTop (4); info.setBounds (r.removeFromTop (20)); msg.setBounds (r.removeFromBottom (20)); roll.setBounds (r.reduced (0, 4));
    }
};

// ======================= MOVES / AUTOMATION page =======================
struct AnVilleEditor::MovesPage : Page, juce::ListBoxModel {
    struct Knob { std::unique_ptr<juce::Slider> s; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a; std::unique_ptr<juce::Label> name, live; int p; };
    struct Combo { std::unique_ptr<juce::ComboBox> c; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> a; std::unique_ptr<juce::Label> name; int p; };
    std::vector<Knob> knobs; std::vector<Combo> combos; juce::OwnedArray<juce::TextButton> moveBtns;
    juce::Slider startBar; juce::ComboBox lenBox, target; juce::TextButton fromHead { "Use playhead" }, blank { "+ Blank lane" }, clearAll { "Clear lanes" };
    juce::ToggleButton loopT { "Loop" }, stepT { "Steps" }; juce::Label startLab, lenLab, help, laneHead;
    juce::ListBox laneList { "lanes", nullptr }; LaneEditor editor;
    explicit MovesPage (AnVilleEditor& e) : Page (e), editor (e.proc) {
        for (int p : { pPitch, pPitchMix, pStutter, pGlitch, pReverse, pTape, pFilter, pTransform, pGate, pRiser, pSpace, pMix, pOut }) {
            Knob k; k.p = p; k.s = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow); k.s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
            k.a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (e.proc.apvts, paramInfo (p).id, *k.s);
            k.name = std::make_unique<juce::Label> ("", paramInfo (p).name); k.name->setJustificationType (juce::Justification::centred); k.name->setFont (F (12, true));
            k.live = std::make_unique<juce::Label>(); k.live->setJustificationType (juce::Justification::centred); k.live->setFont (F (11)); k.live->setColour (juce::Label::textColourId, C::acc);
            addAndMakeVisible (*k.s); addAndMakeVisible (*k.name); addAndMakeVisible (*k.live); knobs.push_back (std::move (k));
        }
        for (int p : { pStutRate, pRevLen, pTransMode, pGateRate }) {
            Combo c; c.p = p; c.c = std::make_unique<juce::ComboBox>(); auto* ch = dynamic_cast<juce::AudioParameterChoice*> (e.proc.param (p));
            for (int i = 0; i < ch->choices.size(); ++i) c.c->addItem (ch->choices[i], i + 1);
            c.a = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (e.proc.apvts, paramInfo (p).id, *c.c);
            c.name = std::make_unique<juce::Label> ("", paramInfo (p).name); c.name->setFont (F (11)); c.name->setColour (juce::Label::textColourId, C::dim);
            addAndMakeVisible (*c.c); addAndMakeVisible (*c.name); combos.push_back (std::move (c));
        }
        for (int m = 0; m < (int) moves().size(); ++m) { auto* b = moveBtns.add (new juce::TextButton (moves()[(size_t) m].name)); b->setTooltip (moves()[(size_t) m].about); b->onClick = [this, m] { addMove (m); }; addAndMakeVisible (b); }
        startBar.setSliderStyle (juce::Slider::IncDecButtons); startBar.setRange (1, 999, 1); startBar.setValue (1); startBar.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 50, 24);
        for (auto [t, v] : std::vector<std::pair<const char*, int>> { { "1/4 bar", 1 }, { "1/2 bar", 2 }, { "1 bar", 4 }, { "2 bars", 8 }, { "4 bars", 16 }, { "8 bars", 32 }, { "16 bars", 64 } }) lenBox.addItem (t, v);
        lenBox.setSelectedId (8);
        for (int p = 0; p < NumP; ++p) target.addItem (paramInfo (p).name, p + 1);
        target.onChange = [this] { auto L = ed.proc.getLanes(); int i = editor.index; if (i >= 0 && i < (int) L.size()) { L[(size_t) i].target = target.getSelectedId() - 1; L[(size_t) i].step = paramInfo (L[(size_t) i].target).isInt; ed.proc.setLanes (L); } };
        stepT.onClick = [this] { auto L = ed.proc.getLanes(); int i = editor.index; if (i >= 0 && i < (int) L.size()) { L[(size_t) i].step = stepT.getToggleState(); ed.proc.setLanes (L); } };
        fromHead.onClick = [this] { startBar.setValue (std::floor (ed.proc.uiPpq.load() / 4.0) + 1); };
        blank.onClick = [this] { Lane l; l.target = pPitch; l.startBar = startBar.getValue() - 1; l.lengthBars = lenBox.getSelectedId() / 4.0; l.loop = loopT.getToggleState(); l.pts = { { 0, .5f }, { 1, .5f } }; l.name = "Lane"; auto L = ed.proc.getLanes(); L.push_back (l); ed.proc.setLanes (L); editor.index = (int) L.size() - 1; };
        clearAll.onClick = [this] { ed.proc.setLanes ({}); editor.index = -1; };
        startLab.setText ("Start bar", juce::dontSendNotification); lenLab.setText ("Length", juce::dontSendNotification);
        for (auto* l : { &startLab, &lenLab }) { l->setFont (F (12)); l->setColour (juce::Label::textColourId, C::dim); }
        laneHead.setText ("Lanes (play in sync with FL's song position, saved with your project)", juce::dontSendNotification); laneHead.setFont (F (12, true)); laneHead.setColour (juce::Label::textColourId, C::acc2);
        help.setText ("FL automation clips: move any knob, then Tools > Last tweaked > Create automation clip. Moves below add drawn lanes instead (no clip needed).", juce::dontSendNotification);
        help.setFont (F (12)); help.setColour (juce::Label::textColourId, C::dim);
        laneList.setModel (this); laneList.setRowHeight (24);
        for (auto* c : std::initializer_list<juce::Component*> { &startBar, &lenBox, &target, &fromHead, &blank, &clearAll, &loopT, &stepT, &startLab, &lenLab, &help, &laneHead, &laneList, &editor }) addAndMakeVisible (c);
        refresh();
    }
    ~MovesPage() override { laneList.setModel (nullptr); }
    void addMove (int m) {
        double len = lenBox.getSelectedId() / 4.0; auto add = makeMove (m, startBar.getValue() - 1, len);
        if (loopT.getToggleState()) for (auto& l : add) l.loop = true;
        auto L = ed.proc.getLanes(); for (auto& l : add) L.push_back (l); ed.proc.setLanes (L); editor.index = (int) L.size() - 1;
    }
    int lastV = -1;
    void tick() override {
        for (auto& k : knobs) { float v = ed.proc.effective (k.p), h = ed.proc.realValue (k.p); k.live->setText (std::fabs (v - h) > 1e-3f ? "lane: " + juce::String (v, 2) : juce::String(), juce::dontSendNotification); }
        if (lastV != ed.proc.lanesVersion.load()) { lastV = ed.proc.lanesVersion.load(); editor.load(); laneList.updateContent(); laneList.repaint(); if (editor.index >= 0) laneList.selectRow (editor.index, true, true); syncLaneControls(); }
    }
    void syncLaneControls() { auto& L = editor.lanes; int i = editor.index; bool ok = i >= 0 && i < (int) L.size(); target.setEnabled (ok); stepT.setEnabled (ok); if (ok) { target.setSelectedId (L[(size_t) i].target + 1, juce::dontSendNotification); stepT.setToggleState (L[(size_t) i].step, juce::dontSendNotification); } }
    void refresh() override { lastV = -1; tick(); }
    // lane list
    int getNumRows() override { return (int) editor.lanes.size(); }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel) override {
        if (row < 0 || row >= (int) editor.lanes.size()) return; auto& l = editor.lanes[(size_t) row];
        if (sel) { g.setColour (C::line); g.fillRect (0, 0, w, h); }
        g.setColour (l.enabled ? C::acc : C::dim); g.fillEllipse (8, h / 2.f - 5, 10, 10);
        g.setColour (l.enabled ? C::text : C::dim); g.setFont (F (13, true)); g.drawText (l.name, 26, 0, 170, h, juce::Justification::centredLeft);
        g.setFont (F (12)); g.setColour (C::dim);
        g.drawText (juce::String (paramInfo (l.target).name) + "  ·  bar " + juce::String (l.startBar + 1, 2).trimCharactersAtEnd ("0").trimCharactersAtEnd (".") + " for " + juce::String (l.lengthBars, 2).trimCharactersAtEnd ("0").trimCharactersAtEnd (".") + (l.loop ? "  ·  loops" : ""), 196, 0, w - 240, h, juce::Justification::centredLeft);
        g.setColour (C::acc2); g.drawText ("x", w - 28, 0, 20, h, juce::Justification::centred);
    }
    void listBoxItemClicked (int row, const juce::MouseEvent& e) override {
        auto L = ed.proc.getLanes(); if (row < 0 || row >= (int) L.size()) return;
        if (e.x < 22) { L[(size_t) row].enabled = !L[(size_t) row].enabled; ed.proc.setLanes (L); return; }
        if (e.x > laneList.getWidth() - 40) { L.erase (L.begin() + row); editor.index = std::min (row, (int) L.size() - 1); ed.proc.setLanes (L); return; }
        editor.index = row; editor.load(); syncLaneControls();
    }
    void resized() override {
        auto r = getLocalBounds().reduced (12);
        auto kr = r.removeFromTop (112); int kw = kr.getWidth() / (int) knobs.size();
        for (auto& k : knobs) { auto c = kr.removeFromLeft (kw); k.name->setBounds (c.removeFromTop (16)); k.live->setBounds (c.removeFromBottom (14)); k.s->setBounds (c); }
        auto cr = r.removeFromTop (44); int cw = cr.getWidth() / 4;
        for (auto& c : combos) { auto b = cr.removeFromLeft (cw).reduced (4, 0); c.name->setBounds (b.removeFromTop (16)); c.c->setBounds (b.removeFromTop (26)); }
        r.removeFromTop (6); help.setBounds (r.removeFromTop (18)); r.removeFromTop (4);
        auto mg = r.removeFromTop (3 * 32); int mw = mg.getWidth() / 8;
        for (int i = 0; i < moveBtns.size(); ++i) moveBtns[i]->setBounds (mg.getX() + (i % 8) * mw, mg.getY() + (i / 8) * 32, mw - 4, 28);
        r.removeFromTop (6); auto ctl = r.removeFromTop (30);
        startLab.setBounds (ctl.removeFromLeft (64)); startBar.setBounds (ctl.removeFromLeft (120)); fromHead.setBounds (ctl.removeFromLeft (110).reduced (3, 0));
        lenLab.setBounds (ctl.removeFromLeft (54)); lenBox.setBounds (ctl.removeFromLeft (100)); loopT.setBounds (ctl.removeFromLeft (70).reduced (4, 0));
        blank.setBounds (ctl.removeFromLeft (120).reduced (3, 0)); clearAll.setBounds (ctl.removeFromLeft (110).reduced (3, 0)); ctl.removeFromLeft (10); target.setBounds (ctl.removeFromLeft (170)); stepT.setBounds (ctl.removeFromLeft (80).reduced (4, 0));
        r.removeFromTop (6); laneHead.setBounds (r.removeFromTop (18));
        laneList.setBounds (r.removeFromLeft (440)); r.removeFromLeft (10); editor.setBounds (r);
    }
};

// ======================= VOICE FX page =======================
struct AnVilleEditor::VoicePage : Page {
    juce::OwnedArray<juce::TextButton> vb; juce::Slider amt, mix, out; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> aA, aM, aO;
    juce::Label amtL { {}, "Voice amount" }, mixL { {}, "Mix" }, outL { {}, "Output" }, desc, help;
    static juce::String about (int v) {
        static const char* d[] = { "No voice effect", "Shifted up with ring-mod shimmer, chorus and echoes", "Breathy, high-passed, huge reverb, trembling", "Two pitched-down layers, driven and dark", "Octave-up halo, chorus and a bright cathedral",
            "Pitched way down, growling ring-mod and grit", "Nasal and pinched", "Pitched up with brighter tone (not true formant shifting)", "Stacked harmonies in a heavenly reverb", "Gritty saturation with breath noise",
            "Chorus, gated-style reverb, slap echo, slight crunch", "Metallic ring-mod, bitcrush and comb", "Fast and squeaky", "Huge and slow", "AM radio crunch", "Thin phone line", "Muffled with a slow wobble",
            "Half machine: comb, ring-mod and crunch", "Creepy toy voice with tremolo", "Wide group of detuned voices", "Three octaves at once", "Tiny sparkling voice with echoes", "Snarling double low layer",
            "Broken transmission from the other side", "Wobbly worn-out cassette", "Endless stone hall", "Dark infinite echo", "Buzzing high ring-mod", "Lower, heavier voice", "Pitch swings up and down", "Lazy seasick detune",
            "Cackling, nasal and breathy", "Crushed, high, glitched echoes", "Small dusty room", "Radio from orbit" };
        return v >= 0 && v < (int) (sizeof d / sizeof d[0]) ? juce::String (d[v]) : juce::String();
    }
    explicit VoicePage (AnVilleEditor& e) : Page (e) {
        for (int v = 0; v < (int) voiceNames().size(); ++v) { auto* b = vb.add (new juce::TextButton (voiceNames()[(size_t) v])); b->setTooltip (about (v)); b->onClick = [this, v] { ed.setParamReal (pVoice, (float) v); }; addAndMakeVisible (b); }
        for (auto* s : { &amt, &mix, &out }) { s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16); addAndMakeVisible (s); }
        aA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (e.proc.apvts, "voiceAmt", amt);
        aM = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (e.proc.apvts, "mix", mix);
        aO = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (e.proc.apvts, "out", out);
        for (auto* l : { &amtL, &mixL, &outL }) { l->setJustificationType (juce::Justification::centred); l->setFont (F (12, true)); addAndMakeVisible (l); }
        desc.setFont (F (18, true)); desc.setColour (juce::Label::textColourId, C::acc2); addAndMakeVisible (desc);
        help.setText ("Put An(Ville) 2000 on your vocal's mixer track. To switch voices mid-song, automate \"Voice effect\" (click a voice, then Tools > Last tweaked > Create automation clip). It morphs between voices instead of clicking. Automate \"Voice amount\" to fade a voice in and out. The Moves tab has one-click Demon and Ghost takeovers.", juce::dontSendNotification);
        help.setFont (F (13)); help.setColour (juce::Label::textColourId, C::dim); help.setJustificationType (juce::Justification::topLeft); addAndMakeVisible (help);
    }
    int lastV = -2;
    void tick() override { int v = (int) std::round (ed.proc.effective (pVoice)); if (v != lastV) { lastV = v; for (int i = 0; i < vb.size(); ++i) vb[i]->setToggleState (i == v, juce::dontSendNotification); desc.setText (juce::String (voiceNames()[(size_t) juce::jlimit (0, (int) voiceNames().size() - 1, v)]) + "  -  " + about (v), juce::dontSendNotification); } }
    void resized() override {
        auto r = getLocalBounds().reduced (12); auto right = r.removeFromRight (230);
        auto kr = right.removeFromTop (130); int kw = kr.getWidth() / 3;
        for (auto [s, l] : std::vector<std::pair<juce::Slider*, juce::Label*>> { { &amt, &amtL }, { &mix, &mixL }, { &out, &outL } }) { auto c = kr.removeFromLeft (kw); l->setBounds (c.removeFromTop (16)); s->setBounds (c); }
        right.removeFromTop (10); help.setBounds (right.reduced (4, 0));
        desc.setBounds (r.removeFromTop (34)); r.removeFromTop (6);
        const int cols = 6, rows = (vb.size() + cols - 1) / cols; int bw = r.getWidth() / cols, bh = std::min (52, r.getHeight() / rows);
        for (int i = 0; i < vb.size(); ++i) vb[i]->setBounds (r.getX() + (i % cols) * bw, r.getY() + (i / cols) * bh, bw - 6, bh - 6);
    }
};

// ======================= editor =======================
struct Tabs : juce::TabbedComponent { std::function<void (int)> onChange; Tabs() : TabbedComponent (juce::TabbedButtonBar::TabsAtTop) {} void currentTabChanged (int i, const juce::String&) override { if (onChange) onChange (i); } };

AnVilleEditor::AnVilleEditor (AnVilleProcessor& p) : AudioProcessorEditor (&p), proc (p) {
    setLookAndFeel (&look);
    auto* t = new Tabs(); tabs.reset (t); t->setTabBarDepth (40); t->setOutline (0);
    auto* bank = new BankPage (*this); auto* gen = new GenPage (*this); auto* mv = new MovesPage (*this); auto* vo = new VoicePage (*this);
    t->addTab ("MIDI BANK", C::bg, bank, true); t->addTab ("GENERATOR", C::bg, gen, true); t->addTab ("MOVES / AUTOMATION", C::bg, mv, true); t->addTab ("VOICE FX", C::bg, vo, true);
    pages = { bank, gen, mv, vo };
    t->setCurrentTabIndex (juce::jlimit (0, 3, proc.gen.tab), false);
    t->onChange = [this] (int i) { proc.gen.tab = i; };
    addAndMakeVisible (*tabs);
    status.setFont (F (12)); status.setColour (juce::Label::textColourId, C::dim); status.setJustificationType (juce::Justification::centredRight); addAndMakeVisible (status);
    setSize (1100, 700);
    lastState = proc.stateVersion.load();
    startTimerHz (15);
}
AnVilleEditor::~AnVilleEditor() { stopTimer(); tabs.reset(); setLookAndFeel (nullptr); }
void AnVilleEditor::paint (juce::Graphics& g) {
    g.fillAll (C::bg);
    auto top = getLocalBounds().removeFromTop (44).reduced (14, 0);
    g.setColour (C::text); g.setFont (F (26, true)); g.drawText ("An(Ville) 2000", top, juce::Justification::centredLeft);
    g.setColour (C::acc); g.fillRect (14, 41, 170, 2);
}
void AnVilleEditor::resized() { auto r = getLocalBounds(); auto top = r.removeFromTop (44); status.setBounds (top.reduced (14, 0).removeFromRight (420)); tabs->setBounds (r); }
void AnVilleEditor::refreshAll() { for (auto* pg : pages) pg->refresh(); tabs->setCurrentTabIndex (juce::jlimit (0, 3, proc.gen.tab), false); }
void AnVilleEditor::timerCallback() {
    if (proc.stateVersion.load() != lastState) { lastState = proc.stateVersion.load(); refreshAll(); }
    int i = tabs->getCurrentTabIndex(); if (i >= 0 && i < (int) pages.size()) pages[(size_t) i]->tick();
    double ppq = proc.uiPpq.load(); status.setText ((proc.uiPlaying.load() ? juce::String ("PLAYING  ·  bar ") : juce::String ("stopped  ·  bar ")) + juce::String ((int) std::floor (ppq / 4.0) + 1) + "  ·  " + juce::String (proc.uiBpm.load(), 1) + " bpm", juce::dontSendNotification);
}
bool AnVilleEditor::shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails& d, juce::StringArray& files, bool& canMove) {
    auto s = d.description.toString(); canMove = false;
    if (s.startsWith ("bank:")) { int row = s.fromFirstOccurrenceOf (":", false, false).getIntValue(); auto& g = proc.gen;
        auto f = writeMidi (bankResult (g.bankStyle, g.bankRole, g.bankTier, row), AnVilleProcessor::userFolder().getChildFile ("Dragged")); files.add (f.getFullPathName()); return true; }
    return false;
}
