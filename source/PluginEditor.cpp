#include "PluginEditor.h"
#include "NativeDrag.h"
#include "BinaryData.h"
using namespace juce;

namespace fxui {
// v2.0 palette: calm studio-hardware dark, one warm accent (gold), one cool accent (violet) for modulation only.
const Colour bg { 0xff0b0a10 }, panelC { 0xff13111b }, panelHi { 0xff1a1724 }, line { 0xff2a2638 }, lineHi { 0xff3a3550 },
    text { 0xffdcd7e8 }, dim { 0xff8a8499 }, faint { 0xff5c576b }, gold { 0xffe8b64c }, goldLight { 0xfff6dc98 }, goldDeep { 0xffb9852a },
    violet { 0xff9a7bff }, well { 0xff09080d };

// Embedded fonts: never depend on fonts installed on the computer.
struct Fonts { Typeface::Ptr display, sans, mono;
    Fonts() { display = Typeface::createSystemTypefaceFor(BinaryData::ArchivoBlackRegular_ttf, BinaryData::ArchivoBlackRegular_ttfSize);
              sans = Typeface::createSystemTypefaceFor(BinaryData::InterBold_otf, BinaryData::InterBold_otfSize);
              mono = Typeface::createSystemTypefaceFor(BinaryData::DejaVuSansMono_ttf, BinaryData::DejaVuSansMono_ttfSize); }
    static Fonts& get() { static Fonts f; return f; } };
static Font displayFont(float s) { return Font(FontOptions(Fonts::get().display).withHeight(s)); }
static Font sansFont(float s) { return Font(FontOptions(Fonts::get().sans).withHeight(s)); }
static Font monoFont(float s) { return Font(FontOptions(Fonts::get().mono).withHeight(s)); }
static Font caps(float s) { return sansFont(s).withExtraKerningFactor(0.12f); }
static bool ascii(const String& t) { for (auto c : t) if ((int) c > 127) return false; return true; }

static void goldText(Graphics& g, const String& t, Font f, float x, float baseline) {
    GlyphArrangement ga; ga.addLineOfText(f, t, x, baseline); Path p; ga.createPath(p); auto b = p.getBounds();
    g.setGradientFill(ColourGradient(goldLight, 0, b.getY(), goldDeep, 0, b.getBottom(), false)); g.fillPath(p);
}

static void drawHeart(Graphics& g, Rectangle<float> r, bool on, Colour c) {
    Path h; float x = r.getX(), y = r.getY(), w = r.getWidth(), ht = r.getHeight();
    h.startNewSubPath(x + w * 0.5f, y + ht * 0.92f);
    h.cubicTo(x - w * 0.15f, y + ht * 0.45f, x + w * 0.12f, y - ht * 0.05f, x + w * 0.5f, y + ht * 0.25f);
    h.cubicTo(x + w * 0.88f, y - ht * 0.05f, x + w * 1.15f, y + ht * 0.45f, x + w * 0.5f, y + ht * 0.92f); h.closeSubPath();
    if (on) { g.setColour(c); g.fillPath(h); } else { g.setColour(c); g.strokePath(h, PathStrokeType(1.2f)); }
}
static void drawCross(Graphics& g, Rectangle<float> r, bool on, Colour c) {
    g.setColour(c); float t = on ? 2.0f : 1.2f;
    g.drawLine(r.getX(), r.getY(), r.getRight(), r.getBottom(), t); g.drawLine(r.getRight(), r.getY(), r.getX(), r.getBottom(), t);
}
const Colour heartC { 0xffff5a7a }, crossC { 0xffff8a3d };

// ------------------------------------------------------------------ look & feel
LnF::LnF() {
    setColour(ComboBox::backgroundColourId, well); setColour(ComboBox::outlineColourId, line); setColour(ComboBox::textColourId, text);
    setColour(ComboBox::arrowColourId, dim);
    setColour(PopupMenu::backgroundColourId, Colour(0xff15131d)); setColour(PopupMenu::textColourId, text);
    setColour(PopupMenu::highlightedBackgroundColourId, lineHi); setColour(PopupMenu::highlightedTextColourId, goldLight);
    setColour(ListBox::backgroundColourId, Colours::transparentBlack); setColour(ListBox::outlineColourId, Colours::transparentBlack);
    setColour(ScrollBar::thumbColourId, lineHi);
    setColour(TextButton::textColourOffId, text); setColour(TextButton::textColourOnId, Colour(0xff17120a));
    setColour(TextEditor::textColourId, text); setColour(TextEditor::highlightColourId, lineHi); setColour(CaretComponent::caretColourId, gold);
    setColour(TextEditor::backgroundColourId, well); setColour(TextEditor::outlineColourId, line); setColour(TextEditor::focusedOutlineColourId, goldDeep);
}
void LnF::drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s) {
    const float d = (float) jmin(w, h), r = d * 0.5f - 3, cx = x + w * 0.5f, cy = y + h * 0.5f;
    const bool bip = (bool) s.getProperties()["bipolar"];
    // track
    Path track; track.addCentredArc(cx, cy, r, r, 0, a0, a1, true);
    g.setColour(line); g.strokePath(track, PathStrokeType(3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    // value arc (from the centre for bipolar knobs)
    const float ang = a0 + pos * (a1 - a0), from = bip ? (a0 + a1) * 0.5f : a0;
    if (std::abs(ang - from) > 0.01f) { Path v; v.addCentredArc(cx, cy, r, r, 0, jmin(from, ang), jmax(from, ang), true);
        g.setColour(s.isMouseOverOrDragging() ? goldLight : gold); g.strokePath(v, PathStrokeType(3.0f, PathStrokeType::curved, PathStrokeType::rounded)); }
    // body
    const float br = r - 7;
    g.setGradientFill(ColourGradient(Colour(0xff2a2636), cx, cy - br, Colour(0xff14121b), cx, cy + br, false));
    g.fillEllipse(cx - br, cy - br, 2 * br, 2 * br);
    g.setColour(Colour(0xff3a3548)); g.drawEllipse(cx - br, cy - br, 2 * br, 2 * br, 1.0f);
    Point<float> c(cx, cy);
    g.setColour(text); g.drawLine(Line<float>(c.getPointOnCircumference(br * 0.35f, ang), c.getPointOnCircumference(br - 2, ang)), 2.2f);
}
void LnF::drawButtonBackground(Graphics& g, Button& b, const Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(0.5f); bool on = b.getToggleState();
    if (on) g.setGradientFill(ColourGradient(goldLight, 0, r.getY(), gold, 0, r.getBottom(), false));
    else g.setColour(down ? Colour(0xff26222f) : over ? Colour(0xff201d29) : panelHi);
    g.fillRoundedRectangle(r, 3);
    g.setColour(on ? goldDeep : over ? lineHi : line); g.drawRoundedRectangle(r, 3, 1);
}
Font LnF::getTextButtonFont(TextButton& b, int h) { float s = jmin(12.0f, h * 0.42f); return ascii(b.getButtonText()) ? caps(s) : monoFont(s + 3); }
Font LnF::getComboBoxFont(ComboBox&) { return sansFont(12.5f); }
Font LnF::getPopupMenuFont() { return sansFont(14.0f); }
void LnF::drawComboBox(Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box) {
    auto r = Rectangle<float>(0, 0, (float) w, (float) h).reduced(0.5f);
    g.setColour(well); g.fillRoundedRectangle(r, 3); g.setColour(box.isMouseOver(true) ? lineHi : line); g.drawRoundedRectangle(r, 3, 1);
    Path a; float ax = w - 12.0f, ay = h * 0.5f; a.addTriangle(ax - 3.5f, ay - 1.5f, ax + 3.5f, ay - 1.5f, ax, ay + 2.5f); g.setColour(dim); g.fillPath(a);
}
void LnF::fillTextEditorBackground(Graphics& g, int w, int h, TextEditor&) { g.setColour(well); g.fillRoundedRectangle(0, 0, (float) w, (float) h, 3); }
void LnF::drawTextEditorOutline(Graphics& g, int w, int h, TextEditor& e) {
    g.setColour(e.hasKeyboardFocus(true) ? goldDeep : line); g.drawRoundedRectangle(0.5f, 0.5f, w - 1.0f, h - 1.0f, 3, 1); }

// ------------------------------------------------------------------ knob: label above, value readout below
Knob::Knob(AudioProcessorValueTreeState& st, const String& id, const String& lab, int sz, bool bipolar) : size(sz), label(lab), param(st.getParameter(id)) {
    slider.setSliderStyle(Slider::RotaryHorizontalVerticalDrag); slider.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters(degreesToRadians(225.0f), degreesToRadians(495.0f), true);
    slider.setMouseDragSensitivity(220); slider.setVelocityModeParameters(0.4, 1, 0.0, true, ModifierKeys::shiftModifier);
    slider.getProperties().set("bipolar", bipolar);
    addAndMakeVisible(slider);
    att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(st, id, slider);
    slider.setDoubleClickReturnValue(true, param->convertFrom0to1(param->getDefaultValue()));
    slider.setTooltip(lab + "  (double-click = reset, shift-drag = fine)");
    slider.onValueChange = [this] { repaint(); };
}
void Knob::resized() { slider.setBounds((getWidth() - size) / 2, 16, size, size); }
void Knob::paint(Graphics& g) {
    g.setFont(caps(10.0f)); g.setColour(dim); g.drawText(label, 0, 0, getWidth(), 14, Justification::centred);
    g.setFont(monoFont(11.5f)); g.setColour(slider.isMouseOverOrDragging() ? goldLight : text);
    g.drawText(param->getCurrentValueAsText(), 0, size + 18, getWidth(), 14, Justification::centred);
}

// ------------------------------------------------------------------ pads (MiniLab pads 1-8)
void Pad::paint(Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(1.5f); int flash = proc.padFlash[(size_t) idx].load();
    g.setColour(flash > 0 ? Colour(0xff2a2414) : panelHi); g.fillRoundedRectangle(r, 4);
    g.setColour(flash > 0 ? gold : (assignMode && assignMode() ? violet : line)); g.drawRoundedRectangle(r, 4, flash > 0 ? 1.6f : 1.0f);
    g.setColour(flash > 0 ? gold : lineHi); g.fillRoundedRectangle(r.getX() + 8, r.getY() + 8, 18, 3, 1.5f);
    g.setFont(monoFont(11.0f)); g.setColour(flash > 0 ? gold : dim); g.drawText("PAD " + String(idx + 1), r.reduced(8, 14).toNearestInt(), Justification::topLeft);
    const auto& pr = shamanfx::presets()[(size_t) proc.pads[(size_t) idx]];
    g.setFont(caps(9.0f)); g.setColour(faint);
    g.drawText(String(shamanfx::categoryName(pr.category)).toUpperCase(), r.reduced(8, 8).withTrimmedTop(32).withHeight(12).toNearestInt(), Justification::topLeft);
    g.setFont(sansFont(12.0f)); g.setColour(text);
    g.drawFittedText(String(pr.name), r.reduced(8, 8).withTrimmedTop(46).toNearestInt(), Justification::topLeft, 3, 0.9f);
}
void Pad::mouseUp(const MouseEvent&) { if (!(assignMode && assignMode())) proc.releasePad(idx); }
void Pad::mouseDown(const MouseEvent&) {
    if (assignMode && assignMode()) proc.assignPad(idx, proc.currentPreset()); else proc.previewPad(idx);
    repaint();
}

// ------------------------------------------------------------------ drag to Ableton
void DragButton::paint(Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(isMouseOver() ? Colour(0xff201d29) : panelHi); g.fillRoundedRectangle(r, 3); g.setColour(isMouseOver() ? gold : lineHi); g.drawRoundedRectangle(r, 3, 1);
    bool off = false; g.setFont(caps(11.0f)); g.setColour(off ? faint : text);
    g.drawFittedText(midi ? "DRAG MIDI" : "DRAG WAV", getLocalBounds().reduced(6, 2), Justification::centred, 1);
}
void DragButton::mouseDrag(const MouseEvent& e) {
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    auto f = midi ? proc.exportMidi() : proc.renderToWavFile();
    if (f.existsAsFile()) shamanape::dragFileToHost(f, this);   // Explorer-style drag on the UI thread (see NativeDrag.h)
    dragging = false;
}

// ------------------------------------------------------------------ list models
static const int kFav = 99;
static const std::vector<int>& catOrder() { static const std::vector<int> o = { shamanfx::CatEarCandy, shamanfx::CatClassics, shamanfx::CatInstruments, shamanfx::CatVoices, shamanfx::CatDark, shamanfx::CatJungle, shamanfx::CatAnimals, shamanfx::CatHorror, shamanfx::CatForest,
    shamanfx::CatRain, shamanfx::CatOcean, shamanfx::CatTribal, shamanfx::CatIndia, shamanfx::CatSciFi, shamanfx::CatArps, shamanfx::CatAtmos, shamanfx::CatPerc,
    shamanfx::CatMachines, shamanfx::CatZaps, shamanfx::CatRisers, shamanfx::CatImpacts, shamanfx::CatDowns, kFav }; return o; }
static void rowBg(Graphics& g, int w, int h, bool sel) {
    if (sel) { g.setColour(panelHi.brighter(0.08f)); g.fillRect(0, 0, w, h); g.setColour(gold); g.fillRect(0, 3, 2, h - 6); } }
struct Panel::CategoryModel : public ListBoxModel {
    Panel& p; explicit CategoryModel(Panel& o) : p(o) {}
    int getNumRows() override { return (int) catOrder().size(); }
    void paintListBoxItem(int row, Graphics& g, int w, int h, bool sel) override {
        if (row >= getNumRows()) return; int c = catOrder()[(size_t) row]; sel = sel && !p.searching(); rowBg(g, w, h, sel);
        bool fav = c == kFav; g.setFont(fav ? monoFont(11.0f) : caps(10.0f)); g.setColour(sel ? goldLight : p.searching() ? faint : fav ? gold : text);
        if (fav) { drawHeart(g, Rectangle<float>(10, h * 0.5f - 4.5f, 10, 9), true, heartC); g.setFont(caps(10.0f)); g.setColour(sel ? goldLight : text); g.drawText("LIKED", 26, 0, w - 28, h, Justification::centredLeft); }
        else g.drawText(String(shamanfx::categoryName(c)).toUpperCase(), 10, 0, w - 12, h, Justification::centredLeft);
    }
    void selectedRowsChanged(int row) override { if (!p.syncing && row >= 0 && row < getNumRows()) { p.search.clear(); p.setTab(catOrder()[(size_t) row]); } }
};
struct Panel::FamilyModel : public ListBoxModel {
    Panel& p; explicit FamilyModel(Panel& o) : p(o) {}
    int getNumRows() override { return (int) p.familiesForTab().size(); }
    void paintListBoxItem(int row, Graphics& g, int w, int h, bool sel) override {
        auto fams = p.familiesForTab(); if (row >= (int) fams.size()) return; sel = sel && !p.searching(); rowBg(g, w, h, sel);
        g.setFont(sansFont(12.5f)); g.setColour(sel ? goldLight : p.searching() ? faint : text);
        g.drawText(fams[(size_t) row] < 0 ? String("All liked sounds") : String(shamanfx::familyName(fams[(size_t) row])), 10, 0, w - 12, h, Justification::centredLeft);
    }
    void selectedRowsChanged(int row) override { auto fams = p.familiesForTab(); if (!p.syncing && row >= 0 && row < (int) fams.size()) { p.search.clear(); p.family = fams[(size_t) row]; p.rebuildPresetList(false); } }
};
struct Panel::PresetModel : public ListBoxModel {
    Panel& p; explicit PresetModel(Panel& o) : p(o) {}
    int getNumRows() override { return (int) p.visiblePresets.size(); }
    void paintListBoxItem(int row, Graphics& g, int w, int h, bool sel) override {
        if (row >= (int) p.visiblePresets.size()) return; int idx = p.visiblePresets[(size_t) row]; rowBg(g, w, h, sel);
        bool hid = p.proc.hidden.count(idx) > 0, liked = p.proc.favourites.count(idx) > 0, nope = p.proc.disliked.count(idx) > 0;
        g.setFont(sansFont(12.5f)); g.setColour(hid || nope ? faint : sel ? goldLight : text);
        const auto& pr = shamanfx::presets()[(size_t) idx];
        g.drawText(String(p.tab == kFav || p.searching() ? pr.name : pr.shortName), 10, 0, w - 58, h, Justification::centredLeft);
        // rating icons: click the heart = good, click the X = bad (saved, and exported with SEND RATINGS)
        drawHeart(g, Rectangle<float>((float) w - 46, h * 0.5f - 5.5f, 12, 11), liked, liked ? heartC : (sel ? dim : lineHi));
        drawCross(g, Rectangle<float>((float) w - 21, h * 0.5f - 4.5f, 9, 9), nope, nope ? crossC : (sel ? dim : lineHi));
    }
    void listBoxItemClicked(int row, const MouseEvent& e) override {
        if (row < 0 || row >= (int) p.visiblePresets.size()) return; int idx = p.visiblePresets[(size_t) row], w = p.presetList.getVisibleRowWidth();
        if (e.x >= w - 52 && e.x < w - 30) { p.proc.toggleLiked(idx); p.presetList.repaintRow(row); p.repaint(); }
        else if (e.x >= w - 28) { p.proc.toggleDisliked(idx); p.presetList.repaintRow(row); p.repaint(); }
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
bool Panel::matches(int i) const {   // every word of the search must appear in "category family preset"
    const auto& pr = shamanfx::presets()[(size_t) i];
    String hay = (String(shamanfx::categoryName(pr.category)) + " " + pr.name).toLowerCase();
    for (auto& w : StringArray::fromTokens(search.getText().toLowerCase(), " ", "")) if (w.isNotEmpty() && !hay.contains(w)) return false;
    return true;
}
void Panel::rebuildPresetList(bool keepSelection) {
    visiblePresets.clear();
    for (int i = 0; i < shamanfx::numPresets(); ++i) {
        const auto& pr = shamanfx::presets()[(size_t) i];
        bool hid = proc.hidden.count(i) > 0; if (hid && !showHidden.getToggleState()) continue;
        if (searching()) { if (matches(i)) visiblePresets.push_back(i); }
        else if (tab == kFav) { if (proc.favourites.count(i)) visiblePresets.push_back(i); }
        else if (pr.sp.family == family) visiblePresets.push_back(i);
    }
    presetList.updateContent(); syncing = true;
    auto it = std::find(visiblePresets.begin(), visiblePresets.end(), proc.currentPreset());
    if (it != visiblePresets.end()) presetList.selectRow((int) (it - visiblePresets.begin()), true, true); else presetList.deselectAllRows();
    syncing = false; presetList.repaint(); categoryList.repaint(); familyList.repaint(); repaint(16, 88, 540, 40); (void) keepSelection;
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
void Panel::step(int dir) {                     // previous / next inside what the browser shows
    std::vector<int> order;
    if (searching()) order = visiblePresets;
    else for (int i = 0; i < shamanfx::numPresets(); ++i) {
        const auto& pr = shamanfx::presets()[(size_t) i];
        if (proc.hidden.count(i) && !showHidden.getToggleState()) continue;
        if (tab == kFav ? proc.favourites.count(i) > 0 : pr.category == tab) order.push_back(i);
    }
    if (order.empty()) return;
    auto it = std::find(order.begin(), order.end(), proc.currentPreset());
    int pos = it == order.end() ? 0 : (int) ((it - order.begin()) + dir + (int) order.size()) % (int) order.size();
    int target = order[(size_t) pos]; choose(target, true);
    if (searching() || tab == kFav) rebuildPresetList(); else setTab(tab);
}
void Panel::randomPreset() {                    // surprise me: a random sound from what the browser shows (category / favourites / search)
    std::vector<int> pool;
    if (searching()) pool = visiblePresets;
    else for (int i = 0; i < shamanfx::numPresets(); ++i) {
        if (proc.hidden.count(i)) continue;
        if (tab == kFav ? proc.favourites.count(i) > 0 : shamanfx::presets()[(size_t) i].category == tab) pool.push_back(i);
    }
    if (pool.empty()) return;
    choose(pool[(size_t) rng.nextInt((int) pool.size())], true);
    if (searching() || tab == kFav) rebuildPresetList(); else setTab(tab);
}

// ------------------------------------------------------------------ panel
Panel::Panel(ShamanFXProcessor& p)
    : proc(p), psych(p.apvts, "psych", "PSYCH", 50), tone(p.apvts, "tone", "TONE", 50), space(p.apvts, "space", "SPACE", 50),
      volume(p.apvts, "volume", "VOLUME", 50),
      cutoff(p.apvts, "cutoff", "CUTOFF", 54), res(p.apvts, "res", "RESONANCE", 46), drive(p.apvts, "drive", "DRIVE", 46),
      lfoDepth(p.apvts, "lfodepth", "LFO DEPTH", 46), envAmt(p.apvts, "envamt", "AMOUNT", 40, true), envDecay(p.apvts, "envdecay", "DECAY", 40),
      width(p.apvts, "width", "WIDTH", 46), glide(p.apvts, "glide", "GLIDE", 40), kAtk(p.apvts, "katk", "ATTACK", 40), kDec(p.apvts, "kdec", "DECAY", 40),
      kSus(p.apvts, "ksus", "SUSTAIN", 40), kRel(p.apvts, "krel", "RELEASE", 40),
      fAtk(p.apvts, "fatk", "ATTACK", 40), fSus(p.apvts, "fsus", "SUSTAIN", 40), fRel(p.apvts, "frel", "RELEASE", 40), fKey(p.apvts, "fkey", "KEYTRACK", 46),
      fVel(p.apvts, "fvel", "VEL > FILTER", 46), velAmp(p.apvts, "velamp", "VEL > VOL", 40), bendK(p.apvts, "bend", "BEND", 40), drag(p), dragMidi(p, true) {
    setLookAndFeel(&lnf);
    emblem = ImageCache::getFromMemory(BinaryData::emblem_png, BinaryData::emblem_pngSize);
    famModel = std::make_unique<FamilyModel>(*this); preModel = std::make_unique<PresetModel>(*this);
    familyList.setModel(famModel.get()); presetList.setModel(preModel.get());
    catModel = std::make_unique<CategoryModel>(*this); categoryList.setModel(catModel.get()); categoryList.setRowHeight(15);
    familyList.setRowHeight(22); presetList.setRowHeight(22);
    for (auto* c : std::initializer_list<Component*> { &categoryList, &familyList, &presetList, &search, &random, &showHidden, &octBox, &keyBox, &scaleBox, &lengthBox,
                                                      &psych, &tone, &space, &volume, &cutoff, &res, &drive, &lfoDepth, &envAmt, &envDecay, &width,
                                                      &ftypeBox, &lfoRateBox, &lfoShapeBox, &reverse, &drag, &dragMidi, &playKeys, &stop, &oneshot, &prev, &next, &play, &fav, &nope, &hide, &sendRatings, &newNotes, &newSound, &sub, &assign,
                                                      &keyModeBox, &glide, &kAtk, &kDec, &kSus, &kRel, &loopBtn, &fAtk, &fSus, &fRel, &fKey, &fVel, &velAmp, &bendK })
        addAndMakeVisible(c);
    search.setTextToShowWhenEmpty(String(CharPointer_UTF8("Search sounds\xe2\x80\xa6  e.g. jungle goa")), dim);
    search.setFont(sansFont(13.0f)); search.setIndents(8, 5);
    search.onTextChange = [this] { rebuildPresetList(); categoryList.repaint(); familyList.repaint(); };
    search.onEscapeKey = [this] { search.clear(); setTab(tab); };
    showHidden.setClickingTogglesState(true); showHidden.onClick = [this] { rebuildPresetList(); };
    assign.setClickingTogglesState(true); assign.onClick = [this] { for (auto& pd : pads) pd->repaint(); };
    prev.onClick = [this] { step(-1); }; next.onClick = [this] { step(1); };
    random.onClick = [this] { randomPreset(); };
    play.onClick = [this] { proc.preview(); };
    stop.onClick = [this] { proc.stopAll(); };
    fav.onClick = [this] { proc.toggleLiked(proc.currentPreset()); rebuildPresetList(); repaint(); };
    nope.onClick = [this] { proc.toggleDisliked(proc.currentPreset()); rebuildPresetList(); repaint(); };
    sendRatings.setTooltip("Writes 'SHAMAN FX ratings.txt' to your Desktop - send it to Boni");
    sendRatings.onClick = [this] { auto f = proc.exportRatings(); if (f.existsAsFile()) f.revealToUser(); };
    hide.onClick = [this] { int c = proc.currentPreset(); proc.toggleHidden(c); if (proc.hidden.count(c) && !showHidden.getToggleState()) step(1); rebuildPresetList(); };
    auto bump = [this](const char* id) { if (auto* v = proc.apvts.getParameter(id)) { int cur = roundToInt(v->convertFrom0to1(v->getValue()));
            v->setValueNotifyingHost(v->convertTo0to1((float) (cur % 999 + 1))); proc.preview(); repaint(); } };
    newNotes.onClick = [this, bump] { bump("patternvar"); };
    newSound.onClick = [this, bump] { bump("soundvar"); };
    newNotes.setTooltip("New notes / rhythm - the SOUND stays the same. Choosing a preset again brings back its original.");
    newSound.setTooltip("New sound / colour - the NOTES stay the same. Choosing a preset again brings back its original.");
    sub.setClickingTogglesState(true);
    StringArray keys; for (int k = 0; k < 12; ++k) keys.add(ShamanFXProcessor::keyName(k));
    keyBox.addItemList(keys, 1);
    octBox.addItemList({ "-2 oct", "-1 oct", "0 oct", "+1 oct", "+2 oct" }, 1);
    for (int s = 0; s < shamanfx::NumScales; ++s) scaleBox.addItem(shamanfx::scaleName(s), s + 1);
    lengthBox.addItemList({ "1 bar", "2 bars", "4 bars", "8 bars", "16 bars" }, 1);
    for (int t = 0; t < shamanfx::NumFilterTypes; ++t) ftypeBox.addItem(shamanfx::filterTypeName(t), t + 1);
    for (int i = 0; i < 7; ++i) lfoRateBox.addItem(shamanfx::lfoRateName(i), i + 1);
    for (int i = 0; i < shamanfx::NumLfoShapes; ++i) lfoShapeBox.addItem(shamanfx::lfoShapeName(i), i + 1);
    using CA = AudioProcessorValueTreeState::ComboBoxAttachment; using BA = AudioProcessorValueTreeState::ButtonAttachment;
    octAtt = std::make_unique<CA>(p.apvts, "octave", octBox); keyAtt = std::make_unique<CA>(p.apvts, "key", keyBox);
    scaleAtt = std::make_unique<CA>(p.apvts, "scale", scaleBox); lengthAtt = std::make_unique<CA>(p.apvts, "length", lengthBox);
    keyModeBox.addItemList({ "POLY", "MONO", "LEGATO" }, 1); keyModeAtt = std::make_unique<CA>(p.apvts, "keymode", keyModeBox);
    keyModeBox.setTooltip("POLY = chords. MONO = one note at a time. LEGATO = hold a key and press the next: it slides without a new attack (303 style)");
    ftypeAtt = std::make_unique<CA>(p.apvts, "ftype", ftypeBox); lfoRateAtt = std::make_unique<CA>(p.apvts, "lforate", lfoRateBox);
    lfoShapeAtt = std::make_unique<CA>(p.apvts, "lfoshape", lfoShapeBox);
    subAtt = std::make_unique<BA>(p.apvts, "sub", sub);
    oneshot.setClickingTogglesState(true); oneAtt = std::make_unique<BA>(p.apvts, "oneshot", oneshot);
    reverse.setClickingTogglesState(true); revAtt = std::make_unique<BA>(p.apvts, "reverse", reverse);
    loopBtn.setClickingTogglesState(true); loopAtt = std::make_unique<BA>(p.apvts, "loop", loopBtn);
    loopBtn.setTooltip("LOOP: the sound becomes a seamless loop of exactly LENGTH bars - no swell in, no fade out. Holding a pad or key keeps it going, PLAY loops until STOP, DRAG WAV exports the loop");
    playKeys.setClickingTogglesState(true); keysAtt = std::make_unique<BA>(p.apvts, "playkeys", playKeys);
    playKeys.setTooltip("ON: every key plays ONE note of this sound, tuned to the key - play it yourself or use DRAG MIDI. Pads stay pads.");
    dragMidi.setTooltip("Drag the notes of this sound into Ableton as a MIDI clip; with PLAY BY KEYS on, the plugin plays your edited clip");
    for (int i = 0; i < ShamanFXProcessor::numPads; ++i) {
        pads.push_back(std::make_unique<Pad>(p, i)); pads.back()->assignMode = [this] { return assign.getToggleState(); }; addAndMakeVisible(*pads.back());
    }
    setTab(shamanfx::presets()[(size_t) p.currentPreset()].category);
    shownPreset = p.currentPreset();
    startTimerHz(30);
}
Panel::~Panel() { setLookAndFeel(nullptr); categoryList.setModel(nullptr); familyList.setModel(nullptr); presetList.setModel(nullptr); }

// Layout grid (W 1180 x H 868; v2.8 KEYS row 740-856): header 0-76 | browser 16-556 x 88-504 | SOUND 568-1164 x 88-284 | SHAPE 568-1164 x 296-504 | pads + transport 16-1164 x 516-688
void Panel::resized() {
    prev.setBounds(568, 18, 34, 44); next.setBounds(1130, 18, 34, 44);
    // browser 16..556 x 88..544
    search.setBounds(28, 120, 222, 26); random.setBounds(256, 120, 76, 26); showHidden.setBounds(338, 120, 96, 26); sendRatings.setBounds(440, 120, 104, 26);
    categoryList.setBounds(28, 172, 150, 364); familyList.setBounds(186, 172, 160, 364); presetList.setBounds(354, 172, 190, 364);
    // SOUND 568..1164 x 88..284
    int kx = 580; for (auto* k : { &psych, &tone, &space, &volume }) { k->setBounds(kx, 116, 84, 100); kx += 88; }
    keyBox.setBounds(944, 130, 64, 26); octBox.setBounds(1014, 130, 70, 26); lengthBox.setBounds(1090, 130, 64, 26);
    scaleBox.setBounds(944, 186, 140, 26);
    loopBtn.setBounds(866, 236, 72, 30); sub.setBounds(944, 236, 46, 30); newNotes.setBounds(994, 236, 78, 30); newSound.setBounds(1076, 236, 78, 30); oneshot.setBounds(1090, 186, 64, 26);
    // SHAPE 568..1164 x 296..544: FILTER | MOTION | OUTPUT, graphs in the middle row
    ftypeBox.setBounds(580, 338, 126, 26);
    cutoff.setBounds(580, 436, 84, 106); res.setBounds(664, 442, 80, 100); drive.setBounds(744, 442, 80, 100);
    lfoRateBox.setBounds(840, 338, 110, 26); lfoShapeBox.setBounds(956, 338, 110, 26);
    lfoDepth.setBounds(840, 442, 76, 100); fKey.setBounds(918, 442, 76, 100); fVel.setBounds(996, 442, 76, 100);   // v2.9: keytrack + velocity > filter
    width.setBounds(1086, 442, 72, 100); reverse.setBounds(1086, 338, 72, 26);
    // pads + transport 16..1164 x 556..728
    for (int i = 0; i < (int) pads.size(); ++i) pads[(size_t) i]->setBounds(28 + i * 104, 588, 98, 128);
    play.setBounds(876, 588, 92, 30); stop.setBounds(972, 588, 56, 30); playKeys.setBounds(1032, 588, 124, 30);
    drag.setBounds(876, 622, 138, 30); dragMidi.setBounds(1018, 622, 138, 30);
    fav.setBounds(876, 658, 56, 28); nope.setBounds(936, 658, 70, 28); hide.setBounds(1010, 658, 52, 28); assign.setBounds(1066, 658, 90, 28);
    // v2.8 KEYS 16..1164 x 740..856: MODE + GLIDE | ATTACK DECAY SUSTAIN RELEASE | envelope picture | guide
    keyModeBox.setBounds(28, 790, 120, 26); glide.setBounds(160, 766, 76, 88);
    int ax = 256; for (auto* k : { &kAtk, &kDec, &kSus, &kRel }) { k->setBounds(ax, 766, 74, 88); ax += 74; }                   // AMP
    ax = 566; for (auto* k : { &envAmt, &fAtk, &envDecay, &fSus, &fRel }) { k->setBounds(ax, 766, 74, 88); ax += 74; }   // FILTER ENV (per note)
    velAmp.setBounds(950, 766, 74, 88); bendK.setBounds(1024, 766, 74, 88);
}

void Panel::paint(Graphics& g) {
    g.fillAll(bg);
    // header
    g.setColour(Colour(0xff0f0d15)); g.fillRect(0, 0, W, 76); g.setColour(line); g.fillRect(0, 76, W, 1);
    g.drawImage(emblem, Rectangle<float>(20, 14, 48, 48), RectanglePlacement::centred);
    goldText(g, "SHAMAN APE", displayFont(22.0f).withExtraKerningFactor(0.05f), 80, 40);
    g.setFont(caps(10.5f)); g.setColour(dim);
    g.drawText(String(CharPointer_UTF8("FX  \xc2\xb7  PSYCHEDELIC SOUND GENERATOR  \xc2\xb7  v")) + JucePlugin_VersionString, 80, 46, 420, 14, Justification::centredLeft);
    // display
    Rectangle<float> d(608, 14, 516, 52);
    g.setColour(well); g.fillRoundedRectangle(d, 3); g.setColour(line); g.drawRoundedRectangle(d, 3, 1);
    auto sp = proc.currentSound(); const auto& pr = shamanfx::presets()[(size_t) proc.currentPreset()];
    g.setFont(caps(9.5f)); g.setColour(dim);
    g.drawText(String(shamanfx::categoryName(pr.category)).toUpperCase() + String(CharPointer_UTF8("  \xe2\x80\xba  ")) + String(shamanfx::familyName(pr.sp.family)).toUpperCase(),
               d.reduced(12, 6).withHeight(12).toNearestInt(), Justification::centredLeft);
    g.setFont(sansFont(17.0f)); g.setColour(goldLight);
    g.drawFittedText(String(pr.name) + (proc.favourites.count(proc.currentPreset()) ? String(CharPointer_UTF8("  \xe2\x98\x85")) : String()),
                     d.reduced(12, 6).withTrimmedTop(13).withHeight(24).withTrimmedRight(170).toNearestInt(), Justification::centredLeft, 1);
    g.setFont(monoFont(11.0f)); g.setColour(text);
    String info = ShamanFXProcessor::keyName(sp.key) + " " + shamanfx::scaleName(sp.scale) + (sp.octave ? "  " + String(sp.octave > 0 ? "+" : "") + String(sp.octave) : String())
                + "  " + String(roundToInt(sp.bpm)) + " BPM";
    { int nn = (int) proc.apvts.getRawParameterValue("patternvar")->load(), ns = (int) proc.apvts.getRawParameterValue("soundvar")->load();
      if (nn || ns) info = (nn ? "NOTES " + String(nn) + "  " : String()) + (ns ? "SOUND " + String(ns) + "  " : String()) + String(CharPointer_UTF8("\xc2\xb7  ")) + info; }
    g.drawText(info, d.reduced(12, 6).withTrimmedTop(15).toNearestInt(), Justification::centredRight);
    if (proc.rendering) { g.setColour(violet); g.fillEllipse(d.getRight() - 14, d.getY() + 8, 6, 6); }
    // sections
    auto section = [&](Rectangle<float> r, const String& t, const String& right = {}) {
        g.setColour(panelC); g.fillRoundedRectangle(r, 4); g.setColour(line); g.drawRoundedRectangle(r, 4, 1);
        g.setFont(caps(10.5f)); g.setColour(text); g.drawText(t, r.toNearestInt().withHeight(26).withTrimmedLeft(12), Justification::centredLeft);
        if (right.isNotEmpty()) { g.setFont(monoFont(10.5f)); g.setColour(dim); g.drawText(right, r.toNearestInt().withHeight(26).withTrimmedRight(12), Justification::centredRight); }
        g.setColour(line); g.fillRect(r.getX() + 1, r.getY() + 26, r.getWidth() - 2, 1.0f);
    };
    String count = String((int) visiblePresets.size()) + (searching() ? " found" : " sounds") + String(CharPointer_UTF8("  \xc2\xb7  ")) + String(shamanfx::numPresets()) + " total";
    section({ 16, 88, 540, 456 }, "BROWSER", count);
    section({ 568, 88, 596, 196 }, "SOUND");
    section({ 568, 296, 596, 248 }, "SHAPE", String(CharPointer_UTF8("live  \xc2\xb7  instant")));
    section({ 16, 556, 1148, 172 }, String(CharPointer_UTF8("PADS  \xc2\xb7  MINILAB 1-8")), proc.apvts.getRawParameterValue("playkeys")->load() > 0.5f ? String(CharPointer_UTF8("notes 36-43 = pads  \xc2\xb7  keys = one note each, in tune")) : String(CharPointer_UTF8("notes 36-43 = pads  \xc2\xb7  other notes = current sound")));
    section({ 16, 740, 1148, 116 }, String(CharPointer_UTF8("VOICE  \xc2\xb7  EVERY NOTE ITS OWN ENVELOPES + FILTER")),
            proc.apvts.getRawParameterValue("playkeys")->load() > 0.5f ? String("PLAY BY KEYS on") : String("PLAY BY KEYS off - keys play the whole sound"));
    {   g.setFont(caps(9.5f)); g.setColour(gold.withAlpha(0.85f)); g.drawText("MODE", 28, 774, 120, 14, Justification::centredLeft);
        g.drawText("AMP ENVELOPE", 256, 760, 200, 12, Justification::centredLeft);
        g.setColour(Colour(0xff3fd1c4)); g.drawText("FILTER ENVELOPE", 566, 760, 200, 12, Justification::centredLeft);
        g.setColour(gold.withAlpha(0.85f)); g.drawText("PLAYING", 950, 760, 140, 12, Justification::centredLeft);
        g.setColour(line); for (float x : { 246.0f, 556.0f, 940.0f, 1104.0f }) g.fillRect(x, 772.0f, 1.0f, 76.0f);
        // live picture of both envelopes (amp gold, filter teal), drawn from the knob values
        auto v = [this](const char* id) { return (double) proc.apvts.getRawParameterValue(id)->load(); };
        Rectangle<float> gr(1110, 772, 48, 76); g.setColour(well); g.fillRoundedRectangle(gr, 3);
        auto curve = [&](double a, double d, double su, double rl, Colour c) { const double hold = 0.6, total = a + d + hold + rl;
            auto X = [&](double t) { return gr.getX() + 3 + (float) (t / total) * (gr.getWidth() - 6); }; auto Y = [&](double lv) { return gr.getBottom() - 4 - (float) lv * (gr.getHeight() - 8); };
            Path pth; pth.startNewSubPath(X(0), Y(0)); pth.lineTo(X(a), Y(1));
            for (int i = 1; i <= 16; ++i) { double t = d * i / 16.0; pth.lineTo(X(a + t), Y(su + (1 - su) * std::exp(-4.6 * t / d))); }
            pth.lineTo(X(a + d + hold), Y(su)); for (int i = 1; i <= 16; ++i) { double t = rl * i / 16.0; pth.lineTo(X(a + d + hold + t), Y(su * std::exp(-6.9 * t / rl))); }
            g.setColour(c); g.strokePath(pth, PathStrokeType(1.3f)); };
        curve(v("katk"), v("kdec"), v("ksus"), v("krel"), gold); curve(v("fatk"), v("envdecay"), v("fsus"), v("frel"), Colour(0xff3fd1c4)); }
    g.setFont(caps(9.5f)); g.setColour(dim);
    g.drawText("CATEGORY", 38, 154, 140, 14, Justification::centredLeft); g.drawText("FAMILY", 196, 154, 150, 14, Justification::centredLeft);
    g.drawText(searching() ? "RESULTS" : tab == kFav ? "LIKED" : "SOUND", 364, 154, 150, 14, Justification::centredLeft);
    g.setColour(line); g.fillRect(182.0f, 172.0f, 1.0f, 364.0f); g.fillRect(350.0f, 172.0f, 1.0f, 364.0f);
    g.setColour(dim);
    g.drawText("KEY", 944, 114, 64, 14, Justification::centredLeft); g.drawText("OCTAVE", 1014, 114, 70, 14, Justification::centredLeft);
    g.drawText("LENGTH", 1090, 114, 64, 14, Justification::centredLeft); g.drawText("SCALE", 944, 170, 140, 14, Justification::centredLeft);
    // SHAPE group captions + dividers
    g.setFont(caps(9.5f)); g.setColour(gold.withAlpha(0.85f));
    g.drawText("FILTER", 580, 322, 120, 14, Justification::centredLeft); g.drawText("MOTION", 840, 322, 120, 14, Justification::centredLeft);
    g.drawText("OUTPUT", 1086, 322, 72, 14, Justification::centredLeft);
    g.setColour(line); g.fillRect(830.0f, 330.0f, 1.0f, 204.0f); g.fillRect(1078.0f, 330.0f, 1.0f, 204.0f);
    // live filter response: the curve moves with CUTOFF / RESONANCE / LFO / ENV, the dot is the cutoff right now
    {
        Rectangle<float> gr(580, 372, 244, 58); g.setColour(well); g.fillRoundedRectangle(gr, 3); g.setColour(line); g.drawRoundedRectangle(gr, 3, 1);
        g.setColour(line.withAlpha(0.6f)); for (double f : { 100.0, 1000.0, 10000.0 }) { float x = gr.getX() + (float) (std::log(f / 30) / std::log(20000.0 / 30)) * gr.getWidth(); g.fillRect(x, gr.getY() + 2, 1.0f, gr.getHeight() - 4); }
        int type = (int) proc.apvts.getRawParameterValue("ftype")->load(); float rs = proc.apvts.getRawParameterValue("res")->load();
        double knobFc = proc.apvts.getRawParameterValue("cutoff")->load(), liveFc = proc.cutoffView.load();
        bool open = type <= 1 && knobFc >= 15900 && rs < 1e-4f && proc.apvts.getRawParameterValue("lfodepth")->load() < 1e-4f && std::abs(proc.apvts.getRawParameterValue("envamt")->load()) < 1e-4f;
        if (type == 5 && knobFc >= 15900 && rs < 1e-4f) open = true;
        double fc = open ? 20000.0 : (liveFc > 20 ? liveFc : knobFc);   // liveFc < 0 until audio runs
        Path c; for (int i = 0; i <= 120; ++i) { double f = 30 * std::pow(20000.0 / 30, i / 120.0), m = open ? 1.0 : shamanfx::VoiceChain::magnitude(type, fc, rs, f);
            double db = jlimit(-36.0, 30.0, 20 * std::log10(m + 1e-9)); float x = gr.getX() + gr.getWidth() * i / 120.0f, y = gr.getY() + gr.getHeight() * (float) (0.62 - db / 66.0 * 0.95);
            y = jlimit(gr.getY() + 2, gr.getBottom() - 2, y); if (i == 0) c.startNewSubPath(x, y); else c.lineTo(x, y); }
        Path fill = c; fill.lineTo(gr.getRight(), gr.getBottom()); fill.lineTo(gr.getX(), gr.getBottom()); fill.closeSubPath();
        g.setGradientFill(ColourGradient(gold.withAlpha(0.28f), 0, gr.getY(), gold.withAlpha(0.02f), 0, gr.getBottom(), false)); g.fillPath(fill);
        g.setColour(gold); g.strokePath(c, PathStrokeType(1.6f));
        if (!open) { float x = gr.getX() + (float) (std::log(fc / 30) / std::log(20000.0 / 30)) * gr.getWidth(); g.setColour(goldLight); g.fillEllipse(x - 3, gr.getY() + 3, 6, 6); }
        g.setFont(monoFont(10.0f)); g.setColour(dim); g.drawText(open ? String("OPEN") : (fc >= 1000 ? String(fc / 1000, 2) + " kHz" : String(roundToInt(fc)) + " Hz"), gr.reduced(6, 3).toNearestInt(), Justification::topRight);
    }
    // LFO shape with a moving dot
    {
        Rectangle<float> lr(840, 372, 226, 58); g.setColour(well); g.fillRoundedRectangle(lr, 3); g.setColour(line); g.drawRoundedRectangle(lr, 3, 1);
        int shp = (int) proc.apvts.getRawParameterValue("lfoshape")->load(); float depth = proc.apvts.getRawParameterValue("lfodepth")->load();
        auto val = [shp](double f) { switch (shp) { case 1: return f < 0.5 ? 4 * f - 1 : 3 - 4 * f; case 2: return 2 * f - 1; case 3: return 1 - 2 * f; case 4: return f < 0.5 ? 1.0 : -1.0;
                                                     case 5: { static const double v[] = { 0.3, -0.7, 0.9, -0.2, 0.5, -0.9, 0.1, 0.7 }; return v[(int) (f * 8) % 8]; } default: return std::sin(2 * MathConstants<double>::pi * f); } };
        Path c; for (int i = 0; i <= 100; ++i) { double f = std::fmod(i / 50.0, 1.0); float x = lr.getX() + 6 + (lr.getWidth() - 12) * i / 100.0f, y = lr.getCentreY() - (float) val(f) * (lr.getHeight() * 0.36f);
            if (i == 0) c.startNewSubPath(x, y); else c.lineTo(x, y); }
        g.setColour(violet.withAlpha(depth > 0.001f ? 0.9f : 0.3f)); g.strokePath(c, PathStrokeType(1.5f));
        float lv = proc.lfoView.load(); g.setColour(violet.withAlpha(depth > 0.001f ? 1.0f : 0.3f));
        g.fillEllipse(lr.getRight() - 16, lr.getCentreY() - lv * lr.getHeight() * 0.36f - 4, 8, 8);
        g.setFont(monoFont(10.0f)); g.setColour(dim); g.drawText(depth > 0.001f ? "LFO > CUTOFF" : "LFO OFF", lr.reduced(6, 3).toNearestInt(), Justification::topLeft);
    }
}

void Panel::timerCallback() {
    bool padsChanged = false;
    for (auto& f : proc.padFlash) if (f.load() > 0) { f--; padsChanged = true; }
    if (proc.mainFlash.load() > 0) proc.mainFlash--;
    if (padsChanged) for (auto& pd : pads) pd->repaint();
    play.setToggleState(proc.mainFlash.load() > 0, dontSendNotification);
    newNotes.setEnabled(proc.hasPattern.load()); newNotes.setAlpha(proc.hasPattern.load() ? 1.0f : 0.35f);
    { static bool lastNotes = false; bool hn = proc.hasNotes.load(); if (hn != lastNotes) { lastNotes = hn; dragMidi.repaint(); } }
    if (proc.currentPreset() != shownPreset) {        // preset changed from Ableton (automation / mapped MiniLab knob)
        shownPreset = proc.currentPreset(); if (!searching()) setTab(tab == kFav ? kFav : shamanfx::presets()[(size_t) shownPreset].category); else rebuildPresetList();
    }
    repaint(600, 10, 532, 60); repaint(1086, 182, 72, 34); repaint(578, 370, 490, 62);
}
} // namespace fxui

ShamanFXEditor::ShamanFXEditor(ShamanFXProcessor& p) : AudioProcessorEditor(p), panel(p) {
    addAndMakeVisible(panel);
    setResizable(true, true); setResizeLimits(fxui::W * 2 / 3, fxui::H * 2 / 3, fxui::W * 3 / 2, fxui::H * 3 / 2);
    getConstrainer()->setFixedAspectRatio((double) fxui::W / fxui::H); setSize(fxui::W, fxui::H);
}
void ShamanFXEditor::resized() { panel.setBounds(0, 0, fxui::W, fxui::H); panel.setTransform(AffineTransform::scale((float) getWidth() / fxui::W)); }
