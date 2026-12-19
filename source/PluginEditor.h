#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

namespace fxui {
constexpr int W = 1180, H = 868;

class LnF : public juce::LookAndFeel_V4 {
public:
    LnF();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
    juce::Font getTextButtonFont(juce::TextButton&, int) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void fillTextEditorBackground(juce::Graphics&, int, int, juce::TextEditor&) override;
    void drawTextEditorOutline(juce::Graphics&, int, int, juce::TextEditor&) override;
};

class Knob : public juce::Component {
public:
    Knob(juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& label, int size, bool bipolar = false);
    void resized() override; void paint(juce::Graphics&) override;
    juce::Slider slider; int size;
private:
    juce::String label; juce::RangedAudioParameter* param;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

class Pad : public juce::Component {
public:
    Pad(ShamanFXProcessor& p, int index) : proc(p), idx(index) {}
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override;
    std::function<bool()> assignMode;
private:
    ShamanFXProcessor& proc; int idx;
};

class DragButton : public juce::Component, public juce::SettableTooltipClient {   // drag the current sound into Ableton as a WAV file (or its pattern as MIDI)
public:
    explicit DragButton(ShamanFXProcessor& p, bool midiMode = false) : proc(p), midi(midiMode) { setMouseCursor(juce::MouseCursor::DraggingHandCursor); }
    bool midi;
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override { dragging = false; } void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override { dragging = false; }
private:
    ShamanFXProcessor& proc; bool dragging = false;
};

// 2.14 START / END markers on the SOURCE waveform (like Ableton's Simpler): drag the gold flags; the dark parts do not play. Double-click = reset.
// 2.18 an envelope graph you can play with: drag the points (ATTACK, DECAY + SUSTAIN, RELEASE), drag the small diamonds in the middle of
// a segment up / down to bend it (CURVE), double-click to reset. Live dots show where every sounding note is on its envelope.
class EnvGraph : public juce::Component, public juce::SettableTooltipClient {
public:
    EnvGraph(ShamanFXProcessor& p, bool filter);
    void paint(juce::Graphics&) override;
    void mouseMove(const juce::MouseEvent&) override; void mouseExit(const juce::MouseEvent&) override;
    void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void tick();   // from the panel's timer: repaint while notes move
private:
    enum Hit { None, NA, ND, NR, CA, CD, CR };
    struct Vals { double a, d, s, r, ca, cd, cr; };
    Vals read() const; double param(int k) const; void setP(int k, double v); void gesture(Hit h, bool begin);
    void layout(const Vals& v); float X(double t) const; float Y(double lv) const; double T(float x) const;
    juce::Point<float> at(Hit h, const Vals& v) const; Hit hitTest(juce::Point<float> p, const Vals& v) const;
    double level(double t, const Vals& v) const;   // the curve, same math as the engine (Env.h)
    juce::String readout(Hit h, const Vals& v) const;
    int state() const;   // filter only: 0 on, 1 AMOUNT 0, 2 filter fully open
    ShamanFXProcessor& proc; const bool isFilter; const char* ids[7];
    double span = 1.5, hold = 0.3; Hit hot = None, drag = None; double c0 = 0, lastSig = -1; float y0 = 0; bool hadDots = false;
};

class WaveMarks : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit WaveMarks(ShamanFXProcessor& p) : proc(p) { setRepaintsOnMouseActivity(true); }
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override; void mouseMove(const juce::MouseEvent&) override;
private:
    float xOf(float v) const { return 4.0f + (getWidth() - 8.0f) * v; }
    float valOf(float x) const { return juce::jlimit(0.0f, 1.0f, (x - 4.0f) / juce::jmax(1.0f, getWidth() - 8.0f)); }
    void setParam(const char* id, float v);
    ShamanFXProcessor& proc; const char* dragId = nullptr;
};

class Panel : public juce::Component, private juce::Timer {
public:
    explicit Panel(ShamanFXProcessor&);
    ~Panel() override;
    void paint(juce::Graphics&) override; void resized() override;
    void showPreset(int preset) { choose(preset, false); setTab(shamanfx::presets()[(size_t) preset].category); }   // used by the snapshot tool
private:
    void timerCallback() override;
    struct FamilyModel; struct PresetModel; struct CategoryModel;
    std::unique_ptr<FamilyModel> famModel; std::unique_ptr<PresetModel> preModel; std::unique_ptr<CategoryModel> catModel;
    friend struct FamilyModel; friend struct PresetModel; friend struct CategoryModel;
    void setTab(int t); void rebuildPresetList(bool keepSelection = true); void step(int dir); void choose(int preset, bool audition);
    void randomPreset();
    std::vector<int> familiesForTab() const; std::vector<int> visiblePresets;
    bool searching() const { return search.getText().trim().isNotEmpty(); }
    bool matches(int preset) const;

    ShamanFXProcessor& proc; LnF lnf; juce::Image emblem;
    juce::TextButton showHidden { "SHOW HIDDEN" }, prev { juce::String(juce::CharPointer_UTF8("\xe2\x97\x80")) }, next { juce::String(juce::CharPointer_UTF8("\xe2\x96\xb6")) },
        play { juce::String(juce::CharPointer_UTF8("\xe2\x96\xb6  PLAY")) }, fav { "LIKE" }, nope { "DISLIKE" }, hide { "HIDE" }, sendRatings { "SEND RATINGS" },
        newNotes { "NEW NOTES" }, newSound { "NEW SOUND" }, sub { "SUB" }, assign { "ASSIGN PAD" }, stop { "STOP" }, playKeys { "PLAY BY KEYS" }, oneshot { "ONE SHOT" }, random { "RANDOM" }, reverse { "REVERSE" }, loopBtn { "LOOP" };
    juce::TextEditor search;
    juce::ListBox categoryList, familyList, presetList;
    juce::ComboBox keyBox, octBox, scaleBox, lengthBox, ftypeBox, lfoRateBox, lfoShapeBox, keyModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAtt, octAtt, scaleAtt, lengthAtt, ftypeAtt, lfoRateAtt, lfoShapeAtt, keyModeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> subAtt, oneAtt, revAtt, keysAtt, loopAtt;
    juce::TextButton padKeysBtn { "PAD KEYS" }; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> padKeysAtt;   // 2.16
    juce::ComboBox lfoDestBox, lfoFeelBox, lfoTrigBox; std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> lfoAtts;
    Knob psych, tone, space, volume, cutoff, res, drive, lfoDepth, envAmt, envDecay, width, glide, kAtk, kDec, kSus, kRel, fAtk, fSus, fRel, fKey, fVel, velAmp, bendK;
    DragButton drag, dragMidi;
    Knob lfoSmoothK, lfoRiseK;                              // 2.12 MOTION
    std::array<juce::TextButton, 6> ftBtn;                 // v3.0 filter type as a row of buttons (C layout)
    const void* waveFor = nullptr; std::vector<float> waveMin, waveMax;   // the rendered sound's waveform (SOURCE display)
    juce::String shapedKey; double shapedAt = 0; std::vector<float> shapedMin, shapedMax;   // 2.10.1: the same waveform after FILTER / DRIVE / ENVELOPE / TONE
    void updateShapedWave();
    void drawBackground(juce::Graphics&);
    // live FX rack: 7 rows (2.12: RISE DRIVE PHASER DELAY REVERB DUCK OUTPUT), the selected one's controls below
    struct FxModule { juce::String name, onId; std::vector<juce::Component*> controls; };
    std::vector<FxModule> fxMods; int fxSel = 3; float lastRiseView = -1; bool lastHasNotes = false;
    static constexpr int numFx = 7;
    std::array<juce::TextButton, numFx> fxRow, fxPower; juce::TextButton fxFreeze { "FREEZE" }, riseGo { "RISE" }, fxDuckSc { "SIDECHAIN" }, fxRiseGap { "GAP" };
    // 2.14 MY SOUNDS: SAVE in the header, the list at the top of the CATEGORY column (rows < 0 in visiblePresets = mine[-row-1])
    WaveMarks waveMarks { proc };
    EnvGraph ampGraph { proc, false }, filtGraph { proc, true };   // 2.18
    juce::TextButton oneShots { "ONE-SHOTS" }; juce::ComboBox hitBox; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> hitAtt;   // 2.15
    bool shows(int i) const;
    juce::TextButton saveBtn { "SAVE" }; juce::Array<juce::File> mine; std::unique_ptr<juce::AlertWindow> saveWin; void saveMine(); void deleteMine(int i);
    // 2.13: MACROS - 8 knobs (MiniLab mkII knobs 2-8 and 10) shown in place of the pads row
    juce::TextButton macrosBtn { "MACROS" }; std::vector<std::unique_ptr<Knob>> macroKnobs; bool showMacros = false; void setMacrosShown(bool on);
    std::vector<std::unique_ptr<Knob>> fxKnobs; juce::ComboBox fxDrvType, fxPhaRate, fxDlyTime, fxRiseLen;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> fxBtnAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> fxBoxAtt;
    void selectFx(int m); juce::String fxSummary(int m) const;
    std::vector<std::unique_ptr<Pad>> pads;
    int tab = 0, family = 0, shownPreset = -1; bool syncing = false; juce::Random rng;
};
} // namespace fxui

class ShamanFXEditor : public juce::AudioProcessorEditor {
public:
    explicit ShamanFXEditor(ShamanFXProcessor&);
    void resized() override;
    fxui::Panel panel;
};
