#include "PluginEditor.h"
#include "NativeDrag.h"
#include "BinaryData.h"
using namespace juce;

namespace fxui {
const Colour gold { 0xffffc83d }, goldLight { 0xfffff1b0 }, goldDeep { 0xffc98a10 }, lavender { 0xffd9c4ff }, dim { 0xff9c8bc0 },
    violetBright { 0xffb07cff }, hairline { 0xff4a2a80 }, black { 0xff07030c }, well { 0xff0c0616 }, raised { 0xff231340 };

// Embedded fonts: never depend on fonts installed on the computer.
struct Fonts { Typeface::Ptr display, sans, mono;
    Fonts() { display = Typeface::createSystemTypefaceFor(BinaryData::ArchivoBlackRegular_ttf, BinaryData::ArchivoBlackRegular_ttfSize);
              sans = Typeface::createSystemTypefaceFor(BinaryData::InterBold_otf, BinaryData::InterBold_otfSize);
              mono = Typeface::createSystemTypefaceFor(BinaryData::DejaVuSansMono_ttf, BinaryData::DejaVuSansMono_ttfSize); }
    static Fonts& get() { static Fonts f; return f; } };
static Font displayFont(float s) { return Font(FontOptions(Fonts::get().display).withHeight(s)); }
static Font sansFont(float s) { return Font(FontOptions(Fonts::get().sans).withHeight(s)); }
static Font monoFont(float s) { return Font(FontOptions(Fonts::get().mono).withHeight(s)); }
static Font silk(float s) { return sansFont(s).withExtraKerningFactor(0.14f); }
static bool ascii(const String& t) { for (auto c : t) if ((int) c > 127) return false; return true; }

static void goldText(Graphics& g, const String& text, Font f, float x, float baseline) {
    GlyphArrangement ga; ga.addLineOfText(f, text, x, baseline); Path p; ga.createPath(p); auto b = p.getBounds();
    g.setGradientFill(ColourGradient(goldLight, 0, b.getY(), goldDeep, 0, b.getBottom(), false)); g.fillPath(p);
}

// ------------------------------------------------------------------ look & feel (design D: hardware panel)
LnF::LnF() {
    setColour(ComboBox::backgroundColourId, well); setColour(ComboBox::outlineColourId, hairline); setColour(ComboBox::textColourId, gold);
    setColour(ComboBox::arrowColourId, lavender);
    setColour(PopupMenu::backgroundColourId, Colour(0xff170b2b)); setColour(PopupMenu::textColourId, lavender);
    setColour(PopupMenu::highlightedBackgroundColourId, raised); setColour(PopupMenu::highlightedTextColourId, gold);
    setColour(ListBox::backgroundColourId, Colours::transparentBlack); setColour(ListBox::outlineColourId, Colours::transparentBlack);
    setColour(ScrollBar::thumbColourId, hairline);
    setColour(TextButton::textColourOffId, lavender); setColour(TextButton::textColourOnId, Colour(0xff160a24));
}
void LnF::drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&) {
    const float s = (float) jmin(w, h) / 120.0f, cx = x + w * 0.5f, cy = y + h * 0.5f;
    auto P = [&](float deg, float r) { float a = degreesToRadians(deg); return Point<float>(cx + r * s * std::cos(a), cy + r * s * std::sin(a)); };
    g.setColour(lavender.withAlpha(0.55f));
    for (int i = 0; i <= 10; ++i) { auto p = P(135.0f + 27.0f * i, 53); float r = (i % 5 == 0 ? 2.6f : 1.6f) * s; g.fillEllipse(p.x - r, p.y - r, 2 * r, 2 * r); }
    g.setColour(black); g.fillEllipse(cx - 44 * s, cy - 44 * s, 88 * s, 88 * s);
    g.setColour(Colour(0xff2e1d48)); for (int i = 0; i < 40; ++i) g.drawLine(Line<float>(P(i * 9.0f, 36), P(i * 9.0f, 44)), 2.2f * s);
    g.setGradientFill(ColourGradient(Colour(0xff3b2a55), cx - 6 * s, cy - 12 * s, Colour(0xff140a22), cx + 24 * s, cy + 28 * s, true));
    g.fillEllipse(cx - 34 * s, cy - 34 * s, 68 * s, 68 * s);
    const float ang = a0 + pos * (a1 - a0); Point<float> c(cx, cy);
    g.setColour(gold); g.drawLine(Line<float>(c.getPointOnCircumference(20 * s, ang), c.getPointOnCircumference(40 * s, ang)), 4.0f * s);
}
void LnF::drawButtonBackground(Graphics& g, Button& b, const Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(0.5f); bool on = b.getToggleState();
    if (on) g.setGradientFill(ColourGradient(goldLight, 0, r.getY(), goldDeep, 0, r.getBottom(), false));
    else g.setColour(down ? Colour(0xff2e1a52) : over ? Colour(0xff2a1749) : raised);
    g.fillRoundedRectangle(r, 4);
    g.setColour(on ? goldDeep : hairline); g.drawRoundedRectangle(r, 4, 1);
}
Font LnF::getTextButtonFont(TextButton& b, int h) { float s = jmin(13.0f, h * 0.45f); return ascii(b.getButtonText()) ? silk(s) : monoFont(s + 2); }
Font LnF::getComboBoxFont(ComboBox&) { return sansFont(13.0f); }
Font LnF::getPopupMenuFont() { return sansFont(14.0f); }
void LnF::drawComboBox(Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box) {
    auto r = Rectangle<float>(0, 0, (float) w, (float) h).reduced(0.5f);
    g.setColour(well); g.fillRoundedRectangle(r, 4); g.setColour(box.hasKeyboardFocus(false) ? violetBright : hairline); g.drawRoundedRectangle(r, 4, 1);
    Path a; float ax = w - 14.0f, ay = h * 0.5f; a.addTriangle(ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3); g.setColour(lavender); g.fillPath(a);
}

// ------------------------------------------------------------------ knob
Knob::Knob(AudioProcessorValueTreeState& st, const String& id, const String& lab, int sz) : size(sz), label(lab), param(st.getParameter(id)) {
    slider.setSliderStyle(Slider::RotaryHorizontalVerticalDrag); slider.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters(degreesToRadians(225.0f), degreesToRadians(495.0f), true);
    slider.setMouseDragSensitivity(240); slider.setVelocityModeParameters(0.4, 1, 0.0, true, ModifierKeys::shiftModifier);
    addAndMakeVisible(slider);
    att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(st, id, slider);
    slider.setDoubleClickReturnValue(true, param->convertFrom0to1(param->getDefaultValue()));
    slider.onValueChange = [this] { repaint(); };
}
void Knob::resized() { slider.setBounds((getWidth() - size) / 2, 0, size, size); }
void Knob::paint(Graphics& g) {
    g.setFont(silk(11.0f)); g.setColour(lavender); g.drawText(label, 0, size + 2, getWidth(), 15, Justification::centred);
    g.setFont(sansFont(12.5f)); g.setColour(gold); g.drawText(param->getCurrentValueAsText(), 0, size + 18, getWidth(), 15, Justification::centred);
}

// ------------------------------------------------------------------ pads (MiniLab pads 1-8)
void Pad::paint(Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(2); int flash = proc.padFlash[(size_t) idx].load();
    if (flash > 0) { g.setColour(gold.withAlpha(0.25f)); g.fillRoundedRectangle(r.expanded(2), 8); }
    g.setGradientFill(ColourGradient(Colour(0xff2a1a40), r.getX(), r.getY(), Colour(0xff120a1e), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 6);
    g.setColour(flash > 0 ? gold : (assignMode && assignMode() ? violetBright : hairline)); g.drawRoundedRectangle(r, 6, flash > 0 ? 2.0f : 1.0f);
    g.setFont(displayFont(15.0f)); g.setColour(flash > 0 ? gold : dim); g.drawText(String(idx + 1), r.reduced(8, 6).toNearestInt(), Justification::topLeft);
    const auto& name = shamanfx::presets()[(size_t) proc.pads[(size_t) idx]].name;
    g.setFont(sansFont(11.5f)); g.setColour(lavender);
    g.drawFittedText(String(name), r.reduced(8, 8).withTrimmedTop(18).toNearestInt(), Justification::bottomLeft, 3, 0.9f);
}
void Pad::mouseUp(const MouseEvent&) { if (!(assignMode && assignMode())) proc.releasePad(idx); }
void Pad::mouseDown(const MouseEvent&) {
    if (assignMode && assignMode()) proc.assignPad(idx, proc.currentPreset()); else proc.previewPad(idx);
    repaint();
}

// ------------------------------------------------------------------ drag to Ableton
void DragButton::paint(Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(raised); g.fillRoundedRectangle(r, 4); g.setColour(violetBright); g.drawRoundedRectangle(r, 4, 1);
    g.setFont(silk(12.0f)); g.setColour(lavender);
    g.drawFittedText("DRAG TO ABLETON", getLocalBounds().reduced(6, 4).withTrimmedBottom(14), Justification::centred, 1);
    g.setFont(sansFont(10.5f)); g.setColour(dim); g.drawText("grab & drop on a track", getLocalBounds().withTrimmedTop(getHeight() - 22), Justification::centred);
}
void DragButton::mouseDrag(const MouseEvent& e) {
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    auto f = proc.renderToWavFile();
    if (f.existsAsFile()) shamanape::dragFileToHost(f, this);   // Explorer-style drag on the UI thread (see NativeDrag.h)
    dragging = false;
}

// ------------------------------------------------------------------ list models
static const int kFav = 99;
static const std::vector<int>& catOrder() { static const std::vector<int> o = { shamanfx::CatEarCandy, shamanfx::CatVoices, shamanfx::CatDark, shamanfx::CatJungle, shamanfx::CatAnimals, shamanfx::CatForest,
    shamanfx::CatRain, shamanfx::CatOcean, shamanfx::CatTribal, shamanfx::CatIndia, shamanfx::CatSciFi, shamanfx::CatArps, shamanfx::CatAtmos, shamanfx::CatPerc,
    shamanfx::CatRisers, shamanfx::CatImpacts, shamanfx::CatDowns, kFav }; return o; }
struct Panel::CategoryModel : public ListBoxModel {
    Panel& p; explicit CategoryModel(Panel& o) : p(o) {}
    int getNumRows() override { return (int) catOrder().size(); }
    void paintListBoxItem(int row, Graphics& g, int w, int h, bool sel) override {
        if (row >= getNumRows()) return; int c = catOrder()[(size_t) row];
        if (sel) { g.setColour(raised); g.fillRoundedRectangle(2.0f, 1.0f, w - 4.0f, h - 2.0f, 3); g.setColour(gold); g.fillRect(2, 4, 3, h - 8); }
        bool fav = c == kFav; g.setFont(fav ? monoFont(11.5f) : silk(10.0f)); g.setColour(sel ? gold : fav ? gold.withAlpha(0.8f) : lavender);
        g.drawText(fav ? String(CharPointer_UTF8("\xe2\x98\x85 Favourites")) : String(shamanfx::categoryName(c)).toUpperCase(), 12, 0, w - 14, h, Justification::centredLeft);
    }
    void selectedRowsChanged(int row) override { if (!p.syncing && row >= 0 && row < getNumRows()) p.setTab(catOrder()[(size_t) row]); }
};
struct Panel::FamilyModel : public ListBoxModel {
    Panel& p; explicit FamilyModel(Panel& o) : p(o) {}
    int getNumRows() override { return (int) p.familiesForTab().size(); }
    void paintListBoxItem(int row, Graphics& g, int w, int h, bool sel) override {
        auto fams = p.familiesForTab(); if (row >= (int) fams.size()) return;
        if (sel) { g.setColour(raised); g.fillRoundedRectangle(2.0f, 1.0f, w - 4.0f, h - 2.0f, 3); g.setColour(gold); g.fillRect(2, 4, 3, h - 8); }
        g.setFont(sansFont(13.0f)); g.setColour(sel ? gold : lavender);
        g.drawText(fams[(size_t) row] < 0 ? String("All favourites") : String(shamanfx::familyName(fams[(size_t) row])), 12, 0, w - 14, h, Justification::centredLeft);
    }
    void selectedRowsChanged(int row) override { auto fams = p.familiesForTab(); if (row >= 0 && row < (int) fams.size()) { p.family = fams[(size_t) row]; p.rebuildPresetList(false); } }
};
struct Panel::PresetModel : public ListBoxModel {
    Panel& p; explicit PresetModel(Panel& o) : p(o) {}
    int getNumRows() override { return (int) p.visiblePresets.size(); }
    void paintListBoxItem(int row, Graphics& g, int w, int h, bool sel) override {
        if (row >= (int) p.visiblePresets.size()) return; int idx = p.visiblePresets[(size_t) row];
        if (sel) { g.setColour(raised); g.fillRoundedRectangle(2.0f, 1.0f, w - 4.0f, h - 2.0f, 3); g.setColour(gold); g.fillRect(2, 4, 3, h - 8); }
        bool hid = p.proc.hidden.count(idx) > 0;
        g.setFont(sansFont(13.0f)); g.setColour(hid ? dim.withAlpha(0.6f) : sel ? gold : lavender);
        const auto& pr = shamanfx::presets()[(size_t) idx];
        g.drawText(String(p.tab == 99 ? pr.name : pr.shortName), 12, 0, w - 40, h, Justification::centredLeft);
        if (p.proc.favourites.count(idx)) { g.setFont(monoFont(14.0f)); g.setColour(gold); g.drawText(String(CharPointer_UTF8("\xe2\x98\x85")), w - 28, 0, 20, h, Justification::centred); }
    }
    void selectedRowsChanged(int row) override { if (!p.syncing && row >= 0 && row < (int) p.visiblePresets.size()) p.choose(p.visiblePresets[(size_t) row], true); }
    void listBoxItemDoubleClicked(int row, const MouseEvent&) override { if (row >= 0 && row < (int) p.visiblePresets.size()) p.proc.preview(); }
};

std::vector<int> Panel::familiesForTab() const {
    std::vector<int> v;
    if (tab == kFav) { v.push_back(-1); return v; }
    for (int f = 0; f < shamanfx::NumFamilies; ++f) if (shamanfx::categoryOf(f) == tab) v.push_back(f);
    return v;
}
void Panel::rebuildPresetList(bool keepSelection) {
    visiblePresets.clear();
    for (int i = 0; i < shamanfx::numPresets(); ++i) {
        const auto& pr = shamanfx::presets()[(size_t) i];
        bool hid = proc.hidden.count(i) > 0; if (hid && !showHidden.getToggleState()) continue;
        if (tab == kFav) { if (proc.favourites.count(i)) visiblePresets.push_back(i); }
        else if (pr.sp.family == family) visiblePresets.push_back(i);
    }
    presetList.updateContent(); syncing = true;
    auto it = std::find(visiblePresets.begin(), visiblePresets.end(), proc.currentPreset());
    if (it != visiblePresets.end()) presetList.selectRow((int) (it - visiblePresets.begin()), true, true); else presetList.deselectAllRows();
    syncing = false; presetList.repaint(); (void) keepSelection;
}
void Panel::setTab(int t) {
    tab = t; syncing = true;
    for (size_t i = 0; i < catOrder().size(); ++i) if (catOrder()[i] == t) categoryList.selectRow((int) i, true, true);
    syncing = false;
    auto fams = familiesForTab(); int cur = shamanfx::presets()[(size_t) proc.currentPreset()].sp.family;
    family = fams[0]; for (auto f : fams) if (f == cur) family = f;
    familyList.updateContent(); syncing = true;
    for (size_t i = 0; i < fams.size(); ++i) if (fams[i] == family) familyList.selectRow((int) i, true, true);
    syncing = false; rebuildPresetList(false);
}
void Panel::choose(int preset, bool audition) { proc.selectPreset(preset); shownPreset = preset; if (audition) proc.preview(); repaint(); }
void Panel::step(int dir) {                     // previous / next inside what the browser shows, wrapping into the next family
    std::vector<int> order;
    for (int i = 0; i < shamanfx::numPresets(); ++i) {
        const auto& pr = shamanfx::presets()[(size_t) i];
        if (proc.hidden.count(i) && !showHidden.getToggleState()) continue;
        if (tab == kFav ? proc.favourites.count(i) > 0 : pr.category == tab) order.push_back(i);
    }
    if (order.empty()) return;
    auto it = std::find(order.begin(), order.end(), proc.currentPreset());
    int pos = it == order.end() ? 0 : (int) ((it - order.begin()) + dir + (int) order.size()) % (int) order.size();
    int target = order[(size_t) pos]; choose(target, true);
    if (tab != kFav) setTab(tab); else rebuildPresetList();
}

// ------------------------------------------------------------------ panel
Panel::Panel(ShamanFXProcessor& p)
    : proc(p), psych(p.apvts, "psych", "PSYCH", 76), tone(p.apvts, "tone", "TONE", 76), space(p.apvts, "space", "SPACE", 76),
      volume(p.apvts, "volume", "VOLUME", 76), drag(p) {
    setLookAndFeel(&lnf);
    emblem = ImageCache::getFromMemory(BinaryData::emblem_png, BinaryData::emblem_pngSize);
    famModel = std::make_unique<FamilyModel>(*this); preModel = std::make_unique<PresetModel>(*this);
    familyList.setModel(famModel.get()); presetList.setModel(preModel.get());
    catModel = std::make_unique<CategoryModel>(*this); categoryList.setModel(catModel.get()); categoryList.setRowHeight(17);
    familyList.setRowHeight(26); presetList.setRowHeight(26);
    for (auto* c : std::initializer_list<Component*> { &categoryList, &familyList, &presetList, &octBox, &keyBox, &scaleBox, &lengthBox, &psych, &tone, &space, &volume, &drag,
                                                      &stop, &oneshot, &showHidden, &prev, &next, &play, &fav, &hide, &vary, &sub, &assign })
        addAndMakeVisible(c);
    showHidden.setClickingTogglesState(true); showHidden.onClick = [this] { rebuildPresetList(); };
    assign.setClickingTogglesState(true); assign.onClick = [this] { for (auto& pd : pads) pd->repaint(); };
    prev.onClick = [this] { step(-1); }; next.onClick = [this] { step(1); };
    play.onClick = [this] { proc.preview(); };
    stop.onClick = [this] { proc.stopAll(); };
    fav.onClick = [this] { proc.toggleFavourite(proc.currentPreset()); rebuildPresetList(); repaint(); };
    hide.onClick = [this] { int c = proc.currentPreset(); proc.toggleHidden(c); if (proc.hidden.count(c) && !showHidden.getToggleState()) step(1); rebuildPresetList(); };
    vary.onClick = [this] { if (auto* v = proc.apvts.getParameter("variation")) { v->setValueNotifyingHost(v->convertTo0to1((float) ((roundToInt(v->convertFrom0to1(v->getValue())) + 1) % 100))); proc.preview(); } };
    sub.setClickingTogglesState(true);
    StringArray keys; for (int k = 0; k < 12; ++k) keys.add(ShamanFXProcessor::keyName(k));
    keyBox.addItemList(keys, 1);
    octBox.addItemList({ "-2 oct", "-1 oct", "0 oct", "+1 oct", "+2 oct" }, 1);
    octAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, "octave", octBox);
    for (int s = 0; s < shamanfx::NumScales; ++s) scaleBox.addItem(shamanfx::scaleName(s), s + 1);
    lengthBox.addItemList({ "1 bar", "2 bars", "4 bars", "8 bars", "16 bars" }, 1);
    keyAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, "key", keyBox);
    scaleAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, "scale", scaleBox);
    lengthAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, "length", lengthBox);
    subAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(p.apvts, "sub", sub);
    oneshot.setClickingTogglesState(true);
    oneAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(p.apvts, "oneshot", oneshot);
    for (int i = 0; i < ShamanFXProcessor::numPads; ++i) {
        pads.push_back(std::make_unique<Pad>(p, i)); pads.back()->assignMode = [this] { return assign.getToggleState(); }; addAndMakeVisible(*pads.back());
    }
    setTab(shamanfx::presets()[(size_t) p.currentPreset()].category);
    shownPreset = p.currentPreset();
    startTimerHz(30);
}
Panel::~Panel() { setLookAndFeel(nullptr); categoryList.setModel(nullptr); familyList.setModel(nullptr); presetList.setModel(nullptr); }

void Panel::resized() {
    prev.setBounds(552, 28, 36, 44); next.setBounds(944, 28, 36, 44);
    showHidden.setBounds(486, 104, 84, 20);
    categoryList.setBounds(62, 150, 140, 306); familyList.setBounds(210, 150, 150, 306); presetList.setBounds(368, 150, 202, 306);
    psych.setBounds(596, 126, 90, 112); tone.setBounds(686, 126, 90, 112); space.setBounds(776, 126, 90, 112); volume.setBounds(880, 126, 100, 112);
    keyBox.setBounds(598, 264, 66, 28); octBox.setBounds(670, 264, 78, 28); scaleBox.setBounds(754, 264, 128, 28); lengthBox.setBounds(888, 264, 90, 28);
    sub.setBounds(598, 318, 80, 32); vary.setBounds(684, 318, 90, 32); oneshot.setBounds(780, 318, 104, 32);
    play.setBounds(598, 376, 88, 72); stop.setBounds(692, 376, 60, 72); drag.setBounds(758, 376, 120, 72); fav.setBounds(884, 376, 44, 72); hide.setBounds(934, 376, 44, 72);
    assign.setBounds(888, 480, 92, 24);
    for (int i = 0; i < (int) pads.size(); ++i) pads[(size_t) i]->setBounds(62 + i * 115, 512, 108, 94);
}

void Panel::paint(Graphics& g) {
    g.fillAll(Colour(0xff09050f));
    auto cheek = [&](float x, bool left) { ColourGradient wd(Colour(0xff1a0f08), x, 0, Colour(0xff24160b), x + 28, 0, false); wd.addColour(left ? 0.45 : 0.55, Colour(0xff3d2614));
        g.setGradientFill(wd); g.fillRoundedRectangle(x, 0, 28, (float) H, 8); };
    cheek(0, true); cheek(W - 28.0f, false);
    ColourGradient fg(Colour(0xff24123f), 0, 0, Colour(0xff120822), 0, (float) H, false); fg.addColour(0.18, Colour(0xff170b2b));
    g.setGradientFill(fg); g.fillRect(28.0f, 0.0f, W - 56.0f, (float) H);
    g.setColour(Colours::white.withAlpha(0.018f)); for (float x = 28; x < W - 28; x += 3) g.fillRect(x, 0.0f, 1.0f, (float) H);
    for (auto pt : { Point<float>(41, 13), Point<float>(W - 41.0f, 13), Point<float>(41, H - 13.0f), Point<float>(W - 41.0f, H - 13.0f) }) {
        g.setColour(Colour(0xff2a1a40)); g.fillEllipse(pt.x - 6.5f, pt.y - 6.5f, 13, 13); g.setColour(Colour(0xff4a3a62)); g.fillEllipse(pt.x - 5, pt.y - 5, 10, 10);
        g.setColour(Colour(0xff150b24)); g.drawLine(pt.x - 3.5f, pt.y - 1, pt.x + 3.5f, pt.y + 1, 1.6f); }
    // header
    g.drawImage(emblem, Rectangle<float>(64, 20, 52, 52), RectanglePlacement::centred);
    goldText(g, "SHAMAN APE", displayFont(24.0f).withExtraKerningFactor(0.04f), 128, 46);
    g.setFont(silk(11.0f)); g.setColour(lavender);
    g.drawText(String(CharPointer_UTF8("FX  \xc2\xb7  PSYCHEDELIC SOUND GENERATOR")), 128, 54, 360, 16, Justification::centredLeft);
    // display
    Rectangle<float> d(594, 22, 344, 56);
    g.setColour(Colour(0xff050208)); g.fillRoundedRectangle(d, 4); g.setColour(Colour(0xff2a1650)); g.drawRoundedRectangle(d, 4, 2);
    auto sp = proc.currentSound(); const auto& pr = shamanfx::presets()[(size_t) proc.currentPreset()];
    g.setFont(monoFont(17.0f)); g.setColour(gold);
    g.drawFittedText(String(pr.name) + (proc.favourites.count(proc.currentPreset()) ? String(CharPointer_UTF8(" \xe2\x98\x85")) : String()), d.reduced(12, 6).withHeight(24).toNearestInt(), Justification::centredLeft, 1);
    g.setFont(monoFont(11.0f)); g.setColour(violetBright);
    String info = String(shamanfx::categoryName(pr.category)).toUpperCase() + (sp.octave ? "  " + String(sp.octave > 0 ? "+" : "") + String(sp.octave) + " OCT" : String()) + "  " + String(CharPointer_UTF8("\xc2\xb7")) + "  " + ShamanFXProcessor::keyName(sp.key) + " "
                + shamanfx::scaleName(sp.scale) + "  " + String(CharPointer_UTF8("\xc2\xb7")) + "  " + String(roundToInt(sp.bpm)) + " BPM" + (proc.rendering ? "  ..." : "");
    g.drawText(info, d.reduced(12, 6).withTrimmedTop(26).toNearestInt(), Justification::centredLeft);
    g.setColour(Colour(0xff3a1f66)); g.fillRect(52.0f, 90.0f, W - 104.0f, 1.0f);
    // sections
    struct Sec { Rectangle<float> r; const char* t; };
    for (auto s : { Sec { { 52, 100, 528, 366 }, "BROWSER" }, Sec { { 586, 100, 402, 366 }, "SOUND" }, Sec { { 52, 474, 936, 142 }, "PADS  \xc2\xb7  MINILAB 1-8" } }) {
        g.setColour(hairline); g.drawRoundedRectangle(s.r, 4, 1);
        g.setFont(silk(11.0f)); g.setColour(lavender); g.drawText(String(CharPointer_UTF8(s.t)), s.r.toNearestInt().withHeight(24).translated(12, 2), Justification::centredLeft);
    }
    g.setColour(Colour(0xff2a1650)); g.fillRect(205.0f, 150.0f, 1.0f, 306.0f); g.fillRect(363.0f, 150.0f, 1.0f, 306.0f);
    g.setFont(silk(10.0f)); g.setColour(dim);
    g.drawText("KEY", 598, 248, 66, 14, Justification::centredLeft); g.drawText("OCTAVE", 670, 248, 78, 14, Justification::centredLeft);
    g.drawText("SCALE", 754, 248, 120, 14, Justification::centredLeft); g.drawText("LENGTH", 888, 248, 90, 14, Justification::centredLeft);
    g.drawText("CATEGORY", 74, 130, 130, 14, Justification::centredLeft); g.drawText("FAMILY", 222, 130, 130, 14, Justification::centredLeft);
    g.drawText("SOUND", 380, 130, 130, 14, Justification::centredLeft);
    g.drawText("VAR " + String(roundToInt(proc.apvts.getRawParameterValue("variation")->load())), 892, 318, 90, 32, Justification::centredLeft);
    g.drawText(String(CharPointer_UTF8("Notes 36-43 = pads  \xc2\xb7  any other note = current sound")), 220, 476, 560, 24, Justification::centredLeft);
}

void Panel::timerCallback() {
    bool padsChanged = false;
    for (auto& f : proc.padFlash) if (f.load() > 0) { f--; padsChanged = true; }
    if (proc.mainFlash.load() > 0) proc.mainFlash--;
    if (padsChanged) for (auto& pd : pads) pd->repaint();
    play.setToggleState(proc.mainFlash.load() > 0, dontSendNotification);
    if (proc.currentPreset() != shownPreset) {        // preset changed from Ableton (automation / mapped MiniLab knob)
        shownPreset = proc.currentPreset(); setTab(tab == kFav ? 3 : shamanfx::presets()[(size_t) shownPreset].category);
    }
    repaint(590, 18, 352, 64); repaint(886, 316, 96, 36);
}
} // namespace fxui

ShamanFXEditor::ShamanFXEditor(ShamanFXProcessor& p) : AudioProcessorEditor(p), panel(p) {
    addAndMakeVisible(panel);
    setResizable(true, true); setResizeLimits(fxui::W * 3 / 4, fxui::H * 3 / 4, fxui::W * 3 / 2, fxui::H * 3 / 2);
    getConstrainer()->setFixedAspectRatio((double) fxui::W / fxui::H); setSize(fxui::W, fxui::H);
}
void ShamanFXEditor::resized() { panel.setBounds(0, 0, fxui::W, fxui::H); panel.setTransform(AffineTransform::scale((float) getWidth() / fxui::W)); }
