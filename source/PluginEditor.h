#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

namespace fxui {
constexpr int W = 1040, H = 630;

class LnF : public juce::LookAndFeel_V4 {
public:
    LnF();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    juce::Font getTextButtonFont(juce::TextButton&, int) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
};

class Knob : public juce::Component {
public:
    Knob(juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& label, int size);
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

class DragButton : public juce::Component {   // drag the current sound into Ableton as a WAV file
public:
    explicit DragButton(ShamanFXProcessor& p) : proc(p) { setMouseCursor(juce::MouseCursor::DraggingHandCursor); }
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override { dragging = false; } void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override { dragging = false; }
private:
    ShamanFXProcessor& proc; bool dragging = false;
};

class Panel : public juce::Component, private juce::Timer {
public:
    explicit Panel(ShamanFXProcessor&);
    ~Panel() override;
    void paint(juce::Graphics&) override; void resized() override;
private:
    void timerCallback() override;
    struct FamilyModel; struct PresetModel; struct CategoryModel;
    std::unique_ptr<FamilyModel> famModel; std::unique_ptr<PresetModel> preModel; std::unique_ptr<CategoryModel> catModel;
    friend struct FamilyModel; friend struct PresetModel; friend struct CategoryModel;
    void setTab(int t); void rebuildPresetList(bool keepSelection = true); void step(int dir); void choose(int preset, bool audition);
    std::vector<int> familiesForTab() const; std::vector<int> visiblePresets;

    ShamanFXProcessor& proc; LnF lnf; juce::Image emblem;
    juce::TextButton tabCandy { "EAR CANDY" }, tabDark { "DARK" }, tabRisers { "RISERS & IMPACTS" }, tabFav { juce::String(juce::CharPointer_UTF8("\xe2\x98\x85 FAVOURITES")) },
        showHidden { "SHOW HIDDEN" }, prev { juce::String(juce::CharPointer_UTF8("\xe2\x97\x80")) }, next { juce::String(juce::CharPointer_UTF8("\xe2\x96\xb6")) },
        play { juce::String(juce::CharPointer_UTF8("\xe2\x96\xb6  PLAY")) }, fav { juce::String(juce::CharPointer_UTF8("\xe2\x98\x85")) }, hide { "HIDE" },
        vary { "VARY" }, sub { "SUB" }, assign { "ASSIGN" }, stop { "STOP" }, oneshot { "ONE SHOT" };
    juce::ListBox categoryList, familyList, presetList;
    juce::ComboBox keyBox, octBox, scaleBox, lengthBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAtt, octAtt, scaleAtt, lengthAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> subAtt, oneAtt;
    Knob psych, tone, space, volume;
    DragButton drag;
    std::vector<std::unique_ptr<Pad>> pads;
    int tab = 0, family = 0, shownPreset = -1; bool syncing = false;
};
} // namespace fxui

class ShamanFXEditor : public juce::AudioProcessorEditor {
public:
    explicit ShamanFXEditor(ShamanFXProcessor&);
    void resized() override;
private:
    fxui::Panel panel;
};
