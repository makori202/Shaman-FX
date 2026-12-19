#include "PluginEditor.h"
#include "../core/Env.h"
#include "../core/PresetTags.h"
#include "NativeDrag.h"
#include "BinaryData.h"
using namespace juce;

namespace fxui {
// v3.0 SHAMAN APE brand palette (design system "SHAMAN APE"): violet is the night, gold is the signal. Panels are slightly see-through so
// the ape and the sacred geometry behind them show (layout "C2", chosen by Yaniv).
const Colour bg { 0xff09050f }, panelC { 0x9e170b2b }, panelHi { 0xff231340 }, line { 0xff35205f }, lineHi { 0xff4a2d80 },
    text { 0xfff5f0ff }, dim { 0xff9c8bc0 }, faint { 0xff6a5a8c }, gold { 0xffffc83d }, goldLight { 0xffffe58a }, goldDeep { 0xffd89a12 },
    violet { 0xffb07cff }, well { 0xe609050f }, lav { 0xffd9c4ff }, teal { 0xff3fd1c4 };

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
    g.setGradientFill(ColourGradient(Colour(0xff3a2266), cx, cy - br, Colour(0xff160a29), cx, cy + br, false));
    g.fillEllipse(cx - br, cy - br, 2 * br, 2 * br);
    g.setColour(Colour(0xff2c1850)); g.drawEllipse(cx - br, cy - br, 2 * br, 2 * br, 1.0f);
    Point<float> c(cx, cy);
    g.setColour(goldLight); g.drawLine(Line<float>(c.getPointOnCircumference(br * 0.35f, ang), c.getPointOnCircumference(br - 2, ang)), 2.2f);
}
void LnF::drawButtonBackground(Graphics& g, Button& b, const Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(0.5f); bool on = b.getToggleState() || (bool) b.getProperties()["primary"];   // v3.0: PLAY is always the gold button
    if (on) g.setGradientFill(ColourGradient(goldLight, 0, r.getY(), gold, 0, r.getBottom(), false));
    else g.setColour(down ? Colour(0xff2e1a52) : over ? Colour(0xff2a1749) : panelHi);
    g.fillRoundedRectangle(r, 7);
    g.setColour(on ? goldDeep : over ? lineHi : line); g.drawRoundedRectangle(r, 7, 1);
}
void LnF::drawButtonText(Graphics& g, TextButton& b, bool over, bool down) {
    if ((bool) b.getProperties()["row"]) {           // FX rack row: name left, current setting right
        auto r = b.getLocalBounds().reduced(10, 0); const bool sel = b.getToggleState();
        g.setFont(caps(10.5f)); g.setColour(sel ? Colour(0xff1a0d02) : Colour(0xfff5f0ff)); g.drawText(b.getButtonText(), r, Justification::centredLeft);
        g.setFont(monoFont(10.0f)); g.setColour(sel ? Colour(0xff3a2400) : Colour(0xffffc83d)); g.drawText(b.getProperties()["summary"].toString(), r, Justification::centredRight); return; }
    if ((bool) b.getProperties()["power"]) {         // FX on/off: a lamp
        auto r = b.getLocalBounds().toFloat().withSizeKeepingCentre(10, 10); g.setColour(b.getToggleState() ? Colour(0xffffc83d) : Colour(0xff4a2d80)); g.fillEllipse(r);
        if (b.getToggleState()) { g.setColour(Colour(0x55ffc83d)); g.fillEllipse(r.expanded(4)); } return; }
    LookAndFeel_V4::drawButtonText(g, b, over, down);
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
    g.setFont(caps(10.0f)); g.setColour(lav); g.drawText(label, 0, 0, getWidth(), 14, Justification::centred);
    g.setFont(monoFont(11.5f)); g.setColour(slider.isMouseOverOrDragging() ? goldLight : gold);
    g.drawText(param->getCurrentValueAsText(), 0, size + 18, getWidth(), 14, Justification::centred);
}

// ------------------------------------------------------------------ pads (MiniLab pads 1-8)
void Pad::paint(Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(1.5f); int flash = proc.padFlash[(size_t) idx].load();
    g.setColour(flash > 0 ? panelHi.brighter(0.2f) : Colour(0xd010081f)); g.fillRoundedRectangle(r, 9);
    g.setColour(flash > 0 ? gold : (assignMode && assignMode() ? violet : line)); g.drawRoundedRectangle(r, 9, flash > 0 ? 1.6f : 1.0f);
    const auto& pr = shamanfx::presets()[(size_t) proc.pads[(size_t) idx]];
    g.setFont(caps(8.5f)); g.setColour(dim);
    g.drawText("PAD " + String(idx + 1) + String(CharPointer_UTF8(" \xc2\xb7 ")) + String(shamanfx::categoryName(pr.category)).toUpperCase(), r.reduced(8, 5).withHeight(12).toNearestInt(), Justification::topLeft);
    g.setFont(sansFont(11.5f)); g.setColour(flash > 0 ? gold : text);
    g.drawFittedText(String(pr.name), r.reduced(8, 4).withTrimmedTop(15).toNearestInt(), Justification::topLeft, 2, 0.85f);
}
void WaveMarks::setParam(const char* id, float v) { if (auto* q = proc.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); }
void WaveMarks::paint(Graphics& g) {
    const float st = proc.apvts.getRawParameterValue("sstart")->load(), en = proc.apvts.getRawParameterValue("send")->load();
    const float h = (float) getHeight(), xs = xOf(st), xe = xOf(en);
    g.setColour(Colour(0xc0100818)); if (st > 0) g.fillRect(2.0f, 2.0f, xs - 2.0f, h - 4); if (en < 1) g.fillRect(xe, 2.0f, (float) getWidth() - 2 - xe, h - 4);   // the parts that do not play
    const bool hot = isMouseOverOrDragging(), set = st > 0 || en < 1;
    for (int k = 0; k < 2; ++k) { const float x = k == 0 ? xs : xe; const bool atEdge = k == 0 ? st <= 0 : en >= 1;
        if (atEdge && !hot) continue;                                           // untouched: invisible until the mouse is over the waveform
        g.setColour(Colour(0xffffd36b).withAlpha(atEdge ? 0.45f : 1.0f)); g.fillRect(x - 0.75f, 2.0f, 1.5f, h - 4);
        Path f; if (k == 0) f.addTriangle(x, 2, x + 9, 2, x, 11); else f.addTriangle(x, 2, x - 9, 2, x, 11); g.fillPath(f);
        g.setFont(FontOptions(9.0f, Font::bold)); g.drawText(k == 0 ? "S" : "E", (int) (k == 0 ? x + 3 : x - 13), (int) h - 14, 10, 12, Justification::centred); }
    ignoreUnused(set); }
void WaveMarks::mouseMove(const MouseEvent&) { setMouseCursor(MouseCursor::LeftRightResizeCursor); }
void WaveMarks::mouseDown(const MouseEvent& e) {
    const float st = proc.apvts.getRawParameterValue("sstart")->load(), en = proc.apvts.getRawParameterValue("send")->load();
    dragId = std::abs(e.position.x - xOf(st)) <= std::abs(e.position.x - xOf(en)) ? "sstart" : "send";
    if (auto* q = proc.apvts.getParameter(dragId)) q->beginChangeGesture(); mouseDrag(e); }
void WaveMarks::mouseDrag(const MouseEvent& e) {
    if (dragId == nullptr) return; const float v = valOf(e.position.x);
    const float st = proc.apvts.getRawParameterValue("sstart")->load(), en = proc.apvts.getRawParameterValue("send")->load();
    if (String(dragId) == "sstart") setParam("sstart", jmin(v, en - 0.02f)); else setParam("send", jmax(v, st + 0.02f)); repaint(); }
void WaveMarks::mouseUp(const MouseEvent&) { if (dragId) if (auto* q = proc.apvts.getParameter(dragId)) q->endChangeGesture(); dragId = nullptr; }
void WaveMarks::mouseDoubleClick(const MouseEvent&) { setParam("sstart", 0); setParam("send", 1); repaint(); }

// ------------------------------------------------------------------ 2.18 envelope graphs
EnvGraph::EnvGraph(ShamanFXProcessor& p, bool filter) : proc(p), isFilter(filter) {
    static const char* a[7] = { "katk", "kdec", "ksus", "krel", "kcatk", "kcdec", "kcrel" };
    static const char* f[7] = { "fatk", "envdecay", "fsus", "frel", "fcatk", "fcdec", "fcrel" };
    for (int k = 0; k < 7; ++k) ids[k] = filter ? f[k] : a[k];
    setRepaintsOnMouseActivity(true);
    setTooltip(filter ? "FILTER ENVELOPE: drag the points, drag a diamond up / down to bend that part, double-click = reset. Needs AMOUNT (and a CUTOFF below fully open)"
                      : "AMP ENVELOPE: drag the points, drag a diamond up / down to bend that part, double-click = reset"); }
double EnvGraph::param(int k) const { return (double) proc.apvts.getRawParameterValue(ids[k])->load(); }
void EnvGraph::setP(int k, double v) { if (auto* q = proc.apvts.getParameter(ids[k])) q->setValueNotifyingHost(q->convertTo0to1((float) v)); }
EnvGraph::Vals EnvGraph::read() const { return { param(0), param(1), param(2), param(3), param(4), param(5), param(6) }; }
void EnvGraph::layout(const Vals& v) {   // the time axis: fixed while you drag (so the point stays under the mouse), then it fits again
    if (drag != None) return; const double content = v.a + v.d + v.r; hold = std::max(0.06, 0.22 * content);
    static const double nice[] = { 0.1, 0.15, 0.2, 0.3, 0.4, 0.5, 0.75, 1, 1.5, 2, 3, 4, 5, 6, 8, 10, 12 };
    span = 12; for (double n : nice) if (n >= (content + hold) * 1.06) { span = n; break; } }
float EnvGraph::X(double t) const { return 8.0f + (float) (t / span) * (getWidth() - 16.0f); }
float EnvGraph::Y(double lv) const { return getHeight() - 7.0f - (float) lv * (getHeight() - 16.0f); }
double EnvGraph::T(float x) const { return (x - 8.0) / std::max(1.0, getWidth() - 16.0) * span; }
double EnvGraph::level(double t, const Vals& v) const {
    using shamanfx::EnvCurve;
    if (t <= v.a) return EnvCurve::rise(t / std::max(1e-6, v.a), v.ca); t -= v.a;
    if (t <= v.d) { const double x = t / std::max(1e-6, v.d); return v.s + (1 - v.s) * (EnvCurve::flat(v.cd) ? EnvCurve::classicDecay(x) : EnvCurve::fall(x, v.cd, 4.6)); }
    t -= v.d; const double sl = v.s + (1 - v.s) * (EnvCurve::flat(v.cd) ? EnvCurve::classicDecay(1) : 0.0);
    if (t <= hold) return t < 1e-9 ? sl : v.s;   // the held part: SUSTAIN
    t -= hold; const double x = t / std::max(1e-6, v.r); if (x >= 1 && !EnvCurve::flat(v.cr)) return 0;
    return v.s * (EnvCurve::flat(v.cr) ? EnvCurve::classicRelease(x) : EnvCurve::fall(x, v.cr, 6.9)); }
juce::Point<float> EnvGraph::at(Hit h, const Vals& v) const {
    switch (h) {
        case NA: return { X(v.a), Y(1) };
        case ND: return { X(v.a + v.d), Y(v.s) };
        case NR: return { X(v.a + v.d + hold + v.r), Y(0) };
        case CA: return { X(v.a * 0.5), Y(level(v.a * 0.5, v)) };
        case CD: return { X(v.a + v.d * 0.5), Y(level(v.a + v.d * 0.5, v)) };
        case CR: return { X(v.a + v.d + hold + v.r * 0.5), Y(level(v.a + v.d + hold + v.r * 0.5, v)) };
        default: return {}; } }
EnvGraph::Hit EnvGraph::hitTest(juce::Point<float> p, const Vals& v) const {
    Hit best = None; float bd = 9.0f;
    for (Hit h : { NA, ND, NR }) { const float d = p.getDistanceFrom(at(h, v)); if (d < bd) { bd = d; best = h; } }
    if (best != None) return best; bd = 8.0f;
    for (Hit h : { CA, CD, CR }) { const float d = p.getDistanceFrom(at(h, v)); if (d < bd) { bd = d; best = h; } }
    return best; }
int EnvGraph::state() const {
    if (!isFilter) return 0;
    auto v = [this](const char* id) { return proc.apvts.getRawParameterValue(id)->load(); };
    const float amt = v("envamt"), fc = v("cutoff"); const int type = (int) v("ftype");
    if (std::abs(amt) < 1e-4f) return 1;
    if (((type <= 1 || type == 5) && fc >= 15900 && amt > 0) || (type == 3 && fc <= 41 && amt < 0)) return 2;
    return 0; }
static String msText(double s) { if (s < 1.0) return String(juce::roundToInt(s * 1000)) + " ms"; String t(s, s < 10 ? 2 : 1); while (t.containsChar('.') && (t.endsWithChar('0') || t.endsWithChar('.'))) t = t.dropLastCharacters(1); return t + " s"; }
static String curveText(double c) { const int p = juce::roundToInt(c * 100); return p == 0 ? String("curve 0") : "curve " + String(p > 0 ? "+" : "") + String(p) + "%"; }
juce::String EnvGraph::readout(Hit h, const Vals& v) const {
    switch (h) {
        case NA: return "ATTACK " + msText(v.a);
        case ND: return "DECAY " + msText(v.d) + String(CharPointer_UTF8(" \xc2\xb7 ")) + "SUSTAIN " + String(juce::roundToInt(v.s * 100)) + "%";
        case NR: return "RELEASE " + msText(v.r);
        case CA: return "ATTACK " + curveText(v.ca);
        case CD: return "DECAY " + curveText(v.cd);
        case CR: return "RELEASE " + curveText(v.cr);
        default: return {}; } }
void EnvGraph::paint(Graphics& g) {
    const Vals v = read(); layout(v); const int st = state(); const bool live = st == 0;
    const Colour col = isFilter ? teal : gold; const float w = (float) getWidth(), h = (float) getHeight();
    g.setColour(well); g.fillRoundedRectangle(getLocalBounds().toFloat(), 8);
    // time grid: real milliseconds, so a 150 ms decay looks short and a 2 s one looks long
    { static const double steps[] = { 0.01, 0.02, 0.05, 0.1, 0.2, 0.25, 0.5, 1, 2 }; double stp = 2; for (double s : steps) if (span / s <= 7) { stp = s; break; }
      g.setFont(sansFont(8.0f));
      for (int k = 1; k * stp < span - 1e-9; ++k) { const float x = X(k * stp); g.setColour(line.withAlpha(0.55f)); g.drawVerticalLine((int) x, 4.0f, h - 4);
          g.setColour(faint); g.drawText(msText(k * stp), (int) x + 2, (int) h - 12, 44, 10, Justification::centredLeft); } }
    // the curve, filled underneath
    Path p, fill; const int n = 220; for (int i = 0; i <= n; ++i) { const double t = span * i / n; const float x = X(t), y = Y(level(t, v));
        if (i == 0) { p.startNewSubPath(x, y); fill.startNewSubPath(x, Y(0)); } else p.lineTo(x, y); fill.lineTo(x, y); }
    fill.lineTo(X(span), Y(0)); fill.closeSubPath();
    g.setGradientFill(ColourGradient(col.withAlpha(live ? 0.28f : 0.08f), 0, Y(1), col.withAlpha(0.02f), 0, Y(0), false)); g.fillPath(fill);
    g.setColour(col.withAlpha(live ? 1.0f : 0.35f)); g.strokePath(p, PathStrokeType(2.0f));
    // the points and the curve diamonds
    const bool over = isMouseOverOrDragging();
    for (Hit hh : { CA, CD, CR }) { const auto q = at(hh, v); const bool on = hh == hot || hh == drag; if (!over && !on) continue;
        Path d; d.addQuadrilateral(q.x, q.y - 4.5f, q.x + 4.5f, q.y, q.x, q.y + 4.5f, q.x - 4.5f, q.y);
        g.setColour(bg); g.fillPath(d); g.setColour(col.withAlpha(on ? 1.0f : 0.6f)); g.strokePath(d, PathStrokeType(on ? 1.6f : 1.1f)); }
    for (Hit hh : { NA, ND, NR }) { const auto q = at(hh, v); const bool on = hh == hot || hh == drag; const float r = on ? 5.5f : 4.0f;
        g.setColour(bg); g.fillEllipse(q.x - r, q.y - r, 2 * r, 2 * r); g.setColour(col.withAlpha(live || on ? 1.0f : 0.45f)); g.drawEllipse(q.x - r, q.y - r, 2 * r, 2 * r, on ? 2.0f : 1.5f); }
    // live dots: where every sounding note is right now
    auto& dots = isFilter ? proc.filtDot : proc.ampDot;
    for (int i = 7; i >= 0; --i) { const int s = dots[(size_t) i].st.load(); if (s < 0) continue; const double t = dots[(size_t) i].t.load(); const float lv = dots[(size_t) i].lv.load();
        const double tt = s == 0 ? std::min(t, v.a) : s == 1 ? (t <= v.d ? v.a + t : v.a + v.d + std::min(t - v.d, hold)) : v.a + v.d + hold + std::min(t, v.r);
        const float x = X(tt), y = Y(juce::jlimit(0.0f, 1.0f, lv)), a = i == 0 ? 1.0f : 0.55f;
        g.setColour(col.withAlpha(0.25f * a)); g.fillEllipse(x - 7, y - 7, 14, 14); g.setColour((isFilter ? teal : goldLight).withAlpha(a)); g.fillEllipse(x - 3.5f, y - 3.5f, 7, 7); }
    // what you are touching, or why the filter envelope is silent
    g.setFont(caps(9.0f));
    const Hit show = drag != None ? drag : hot;
    if (show != None) { g.setColour(col); g.drawText(readout(show, v), 10, 4, (int) w - 20, 12, Justification::centredRight); }
    else if (st == 1) { g.setColour(lav); g.drawText("AMOUNT 0% = OFF - TURN AMOUNT UP", 10, 4, (int) w - 20, 12, Justification::centredRight); }
    else if (st == 2) { g.setColour(lav); g.drawText("FILTER FULLY OPEN - LOWER CUTOFF", 10, 4, (int) w - 20, 12, Justification::centredRight); } }
void EnvGraph::tick() {   // repaint while notes move, or when a knob / automation changed the envelope
    auto& dots = isFilter ? proc.filtDot : proc.ampDot; bool any = false; for (auto& d : dots) if (d.st.load() >= 0) { any = true; break; }
    const Vals v = read(); const double sig = v.a * 1.3 + v.d * 2.7 + v.s * 5.1 + v.r * 7.9 + v.ca * 11.3 + v.cd * 13.7 + v.cr * 17.1 + state() * 19.0;
    if (any || hadDots || sig != lastSig) repaint(); hadDots = any; lastSig = sig; }
void EnvGraph::mouseMove(const MouseEvent& e) { const Hit h = hitTest(e.position, read()); if (h != hot) { hot = h; repaint(); }
    setMouseCursor(h == None ? MouseCursor::NormalCursor : (h == CA || h == CD || h == CR) ? MouseCursor::UpDownResizeCursor : MouseCursor::DraggingHandCursor); }
void EnvGraph::mouseExit(const MouseEvent&) { hot = None; repaint(); }
void EnvGraph::gesture(Hit h, bool begin) {
    std::vector<int> ks; switch (h) { case NA: ks = { 0 }; break; case ND: ks = { 1, 2 }; break; case NR: ks = { 3 }; break; case CA: ks = { 4 }; break; case CD: ks = { 5 }; break; case CR: ks = { 6 }; break; default: break; }
    for (int k : ks) if (auto* q = proc.apvts.getParameter(ids[k])) { if (begin) q->beginChangeGesture(); else q->endChangeGesture(); } }
void EnvGraph::mouseDown(const MouseEvent& e) { const Vals v = read(); layout(v); drag = hitTest(e.position, v); if (drag == None) return;
    c0 = drag == CA ? v.ca : drag == CD ? v.cd : v.cr; y0 = e.position.y; gesture(drag, true); mouseDrag(e); }
void EnvGraph::mouseDrag(const MouseEvent& e) {
    if (drag == None) return; const Vals v = read(); const double t = T(e.position.x);
    const double lv = juce::jlimit(0.0, 1.0, (double) ((getHeight() - 7.0f - e.position.y) / (getHeight() - 16.0f)));
    auto lim = [this](int k, double x) { auto* q = proc.apvts.getParameter(ids[k]); auto* rp = dynamic_cast<juce::RangedAudioParameter*>(q); if (!rp) return x;
        const auto& r = rp->getNormalisableRange(); return juce::jlimit((double) r.start, (double) r.end, x); };
    switch (drag) {
        case NA: setP(0, lim(0, t)); break;
        case ND: setP(1, lim(1, t - v.a)); setP(2, lv); break;
        case NR: setP(3, lim(3, t - v.a - v.d - hold)); break;
        case CA: setP(4, juce::jlimit(-1.0, 1.0, c0 + (y0 - e.position.y) / 45.0)); break;         // up = a faster, punchier start
        case CD: setP(5, juce::jlimit(-1.0, 1.0, c0 - (y0 - e.position.y) / 45.0)); break;         // up = the curve bulges up (holds, then falls)
        case CR: setP(6, juce::jlimit(-1.0, 1.0, c0 - (y0 - e.position.y) / 45.0)); break;
        default: break; }
    repaint(); }
void EnvGraph::mouseUp(const MouseEvent&) { if (drag != None) gesture(drag, false); drag = None; repaint(); }
void EnvGraph::mouseDoubleClick(const MouseEvent& e) {   // back to the default of what you clicked
    const Hit h = hitTest(e.position, read()); if (h == None) return;
    auto reset = [this](int k) { if (auto* q = proc.apvts.getParameter(ids[k])) { q->beginChangeGesture(); q->setValueNotifyingHost(q->getDefaultValue()); q->endChangeGesture(); } };
    switch (h) { case NA: reset(0); break; case ND: reset(1); reset(2); break; case NR: reset(3); break; case CA: reset(4); break; case CD: reset(5); break; case CR: reset(6); break; default: break; }
    repaint(); }

void Pad::mouseUp(const MouseEvent&) { if (!(assignMode && assignMode())) proc.releasePad(idx); }
void Pad::mouseDown(const MouseEvent&) {
    if (assignMode && assignMode()) proc.assignPad(idx, proc.currentPreset()); else proc.previewPad(idx);
    repaint();
}

// ------------------------------------------------------------------ drag to Ableton
void DragButton::paint(Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(0.5f);
    g.setGradientFill(ColourGradient(isMouseOver() ? Colour(0xff3a2266) : panelHi, 0, r.getY(), Colour(0xff170b2b), 0, r.getBottom(), false)); g.fillRoundedRectangle(r, 8);
    g.setColour(isMouseOver() ? gold : goldDeep.withAlpha(0.7f)); g.drawRoundedRectangle(r, 8, 1.2f);
    bool off = false; g.setFont(caps(12.0f)); g.setColour(off ? faint : goldLight);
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
static const int kFav = 99, kMine = 98;
static bool catHasShots(int c);   // 2.15.1   // 2.14: MY SOUNDS (your saved sounds) sits at the top of the CATEGORY list
static const std::vector<int>& catOrder() { static const std::vector<int> o = { kMine, shamanfx::CatEarCandy, shamanfx::CatClassics, shamanfx::CatInstruments, shamanfx::CatVoices, shamanfx::CatDark, shamanfx::CatJungle, shamanfx::CatAnimals, shamanfx::CatAnimals2, shamanfx::CatHorror, shamanfx::CatForest,
    shamanfx::CatRain, shamanfx::CatOcean, shamanfx::CatTribal, shamanfx::CatIndia, shamanfx::CatSciFi, shamanfx::CatArps, shamanfx::CatPads, shamanfx::CatAtmosBG, shamanfx::CatAtmos, shamanfx::CatHats, shamanfx::CatShakers, shamanfx::CatClaps, shamanfx::CatPerc, shamanfx::CatPerc2,
    shamanfx::CatMachines, shamanfx::CatZaps, shamanfx::CatRisers, shamanfx::CatImpacts, shamanfx::CatDowns, kFav }; return o; }
static void rowBg(Graphics& g, int w, int h, bool sel) {
    if (sel) { g.setColour(panelHi); g.fillRoundedRectangle(1.0f, 1.0f, w - 2.0f, h - 2.0f, 6.0f); g.setColour(gold); g.fillRect(1, 4, 3, h - 8); } }
struct Panel::CategoryModel : public ListBoxModel {
    Panel& p; explicit CategoryModel(Panel& o) : p(o) {}
    int getNumRows() override { return (int) catOrder().size(); }
    void paintListBoxItem(int row, Graphics& g, int w, int h, bool sel) override {
        if (row >= getNumRows()) return; int c = catOrder()[(size_t) row]; sel = sel && !p.searching(); rowBg(g, w, h, sel);
        if (p.oneShots.getToggleState() && c != kMine && c != kFav && !catHasShots(c)) {   // 2.15.1: ONE-SHOTS on - this category has none (dimmed, still clickable)
            g.setFont(caps(10.0f)); g.setColour(faint); g.drawText(String(shamanfx::categoryName(c)), 10, 0, w - 12, h, Justification::centredLeft); return; }
        if (c == kMine) { g.setFont(caps(10.0f)); g.setColour(sel ? goldLight : p.searching() ? faint : gold);
            g.drawText(String(CharPointer_UTF8("\xe2\x98\x85  MY SOUNDS")), 10, 0, w - 12, h, Justification::centredLeft); return; }
        bool fav = c == kFav; g.setFont(fav ? monoFont(11.0f) : caps(10.0f)); g.setColour(sel ? goldLight : p.searching() ? faint : fav ? gold : text);
        if (fav) { drawHeart(g, Rectangle<float>(10, h * 0.5f - 4.5f, 10, 9), true, heartC); g.setFont(caps(10.0f)); g.setColour(sel ? goldLight : text); g.drawText("LIKED", 26, 0, w - 28, h, Justification::centredLeft); }
        else { g.setFont(sansFont(12.5f)); g.drawText(String(shamanfx::categoryName(c)), 10, 0, w - 12, h, Justification::centredLeft); }
    }
    void selectedRowsChanged(int row) override { if (!p.syncing && row >= 0 && row < getNumRows()) { p.search.clear(); p.setTab(catOrder()[(size_t) row]); } }
};
struct Panel::FamilyModel : public ListBoxModel {
    Panel& p; explicit FamilyModel(Panel& o) : p(o) {}
    int getNumRows() override { return (int) p.familiesForTab().size(); }
    void paintListBoxItem(int row, Graphics& g, int w, int h, bool sel) override {
        auto fams = p.familiesForTab(); if (row >= (int) fams.size()) return; sel = sel && !p.searching(); rowBg(g, w, h, sel);
        g.setFont(sansFont(12.5f)); g.setColour(sel ? goldLight : p.searching() ? faint : text);
        g.drawText(fams[(size_t) row] == -2 ? String("All my sounds") : fams[(size_t) row] < 0 ? String("All liked sounds") : String(shamanfx::familyName(fams[(size_t) row])), 10, 0, w - 12, h, Justification::centredLeft);
    }
    void selectedRowsChanged(int row) override { auto fams = p.familiesForTab(); if (!p.syncing && row >= 0 && row < (int) fams.size()) { p.search.clear(); p.family = fams[(size_t) row]; p.rebuildPresetList(false); } }
};
struct Panel::PresetModel : public ListBoxModel {
    Panel& p; explicit PresetModel(Panel& o) : p(o) {}
    int getNumRows() override { return (int) p.visiblePresets.size(); }
    void paintListBoxItem(int row, Graphics& g, int w, int h, bool sel) override {
        if (row >= (int) p.visiblePresets.size()) return; int idx = p.visiblePresets[(size_t) row]; rowBg(g, w, h, sel);
        if (idx < 0) {   // 2.14 a MY SOUND: its name, the preset it came from (small), an X to delete it
            const auto& f = p.mine[(size_t) (-idx - 1)]; g.setFont(sansFont(12.5f)); g.setColour(sel ? goldLight : text);
            g.drawText(f.getFileNameWithoutExtension(), 10, 0, w - 34, h, Justification::centredLeft);
            drawCross(g, Rectangle<float>((float) w - 21, h * 0.5f - 4.5f, 9, 9), false, sel ? dim : lineHi); return; }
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
        if (idx < 0) { if (e.x >= w - 28) p.deleteMine(-idx - 1); return; }
        if (e.x >= w - 52 && e.x < w - 30) { p.proc.toggleLiked(idx); p.presetList.repaintRow(row); p.repaint(); }
        else if (e.x >= w - 28) { p.proc.toggleDisliked(idx); p.presetList.repaintRow(row); p.repaint(); }
    }
    void selectedRowsChanged(int row) override { if (!p.syncing && row >= 0 && row < (int) p.visiblePresets.size()) p.choose(p.visiblePresets[(size_t) row], true); }   // < 0 = a MY SOUND
    void listBoxItemDoubleClicked(int row, const MouseEvent&) override { if (row >= 0 && row < (int) p.visiblePresets.size()) p.proc.preview(); }
};

std::vector<int> Panel::familiesForTab() const {
    std::vector<int> v;
    if (tab == kFav) { v.push_back(-1); return v; }
    if (tab == kMine) { v.push_back(-2); return v; }
    for (int f = 0; f < shamanfx::NumFamilies; ++f) if (shamanfx::categoryOf(f) == tab) {
        bool any = false; for (int i = 0; i < shamanfx::numPresets() && !any; ++i) if (shamanfx::presets()[(size_t) i].sp.family == f && shows(i)) any = true;   // 2.15: only families with something to show
        if (any) v.push_back(f); }
    return v;
}
static bool catHasShots(int c) { static std::vector<char> has = [] { std::vector<char> v(shamanfx::NumCategories + 1, 0);
        for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::isOneShot(i) && !shamanfx::isDuplicate(i)) { const int k = shamanfx::presets()[(size_t) i].category; if (k >= 0 && k < (int) v.size()) v[(size_t) k] = 1; }
        return v; }(); return c >= 0 && c < (int) has.size() && has[(size_t) c]; }
bool Panel::shows(int i) const {   // 2.15: hidden (yours), duplicates (hidden unless SHOW HIDDEN), and the ONE-SHOTS filter
    if ((proc.hidden.count(i) || shamanfx::isDuplicate(i)) && !showHidden.getToggleState()) return false;
    return !oneShots.getToggleState() || shamanfx::isOneShot(i); }
bool Panel::matches(int i) const {   // every word of the search must appear in "category family preset"
    const auto& pr = shamanfx::presets()[(size_t) i];
    String hay = (String(shamanfx::categoryName(pr.category)) + " " + pr.name).toLowerCase();
    for (auto& w : StringArray::fromTokens(search.getText().toLowerCase(), " ", "")) if (w.isNotEmpty() && !hay.contains(w)) return false;
    return true;
}
void Panel::rebuildPresetList(bool keepSelection) {
    visiblePresets.clear();
    if (tab == kMine && !searching()) {   // 2.14 MY SOUNDS: newest first
        mine = proc.mySounds(); for (int i = 0; i < mine.size(); ++i) visiblePresets.push_back(-(i + 1));
        presetList.updateContent(); syncing = true; presetList.deselectAllRows();
        for (int i = 0; i < mine.size(); ++i) if (proc.mySoundName.isNotEmpty() && mine[i].getFileNameWithoutExtension() == proc.mySoundName) { presetList.selectRow(i, true, true); break; }
        syncing = false; presetList.repaint(); categoryList.repaint(); familyList.repaint(); repaint(12, 76, 300, 80); return; }
    for (int i = 0; i < shamanfx::numPresets(); ++i) {
        const auto& pr = shamanfx::presets()[(size_t) i];
        if (!shows(i)) continue;
        if (searching()) { if (matches(i)) visiblePresets.push_back(i); }
        else if (tab == kFav) { if (proc.favourites.count(i)) visiblePresets.push_back(i); }
        else if (pr.sp.family == family) visiblePresets.push_back(i);
    }
    presetList.updateContent(); syncing = true;
    auto it = std::find(visiblePresets.begin(), visiblePresets.end(), proc.currentPreset());
    if (it != visiblePresets.end()) presetList.selectRow((int) (it - visiblePresets.begin()), true, true); else presetList.deselectAllRows();
    syncing = false; presetList.repaint(); categoryList.repaint(); familyList.repaint(); repaint(12, 76, 300, 80); (void) keepSelection;
}
void Panel::setTab(int t) {
    tab = t; syncing = true;
    for (size_t i = 0; i < catOrder().size(); ++i) if (catOrder()[i] == t) categoryList.selectRow((int) i, true, true);
    syncing = false;
    auto fams = familiesForTab(); int cur = shamanfx::presets()[(size_t) proc.currentPreset()].sp.family;
    family = fams.empty() ? -99 : fams[0]; for (auto f : fams) if (f == cur) family = f;   // 2.15.1: a category with nothing to show (ONE-SHOTS on) has no families - it crashed here
    familyList.updateContent(); syncing = true;
    for (size_t i = 0; i < fams.size(); ++i) if (fams[i] == family) familyList.selectRow((int) i, true, true);
    syncing = false; rebuildPresetList(false);
}
void Panel::choose(int preset, bool audition) {
    if (preset < 0) { const int i = -preset - 1; if (i < mine.size() && proc.loadMySound(mine[i])) { shownPreset = proc.currentPreset(); if (audition) proc.preview(); } repaint(); return; }   // 2.14 a MY SOUND
    proc.selectPreset(preset); shownPreset = preset; if (audition) proc.preview(); repaint(); }
void Panel::deleteMine(int i) {   // 2.14: the X on a MY SOUND - asks first, then moves the file to the recycle bin (you can get it back from there)
    if (i < 0 || i >= mine.size()) return; const File f = mine[i];
    auto opts = MessageBoxOptions().withIconType(MessageBoxIconType::QuestionIcon).withTitle("Delete from MY SOUNDS?")
                    .withMessage("\"" + f.getFileNameWithoutExtension() + "\" goes to the recycle bin.").withButton("DELETE").withButton("CANCEL").withAssociatedComponent(this);
    SafePointer<Panel> sp(this);
    AlertWindow::showAsync(opts, [sp, f](int r) { if (r == 1 && sp != nullptr) { f.moveToTrash(); sp->rebuildPresetList(); } }); }
void Panel::saveMine() {          // 2.14 SAVE: name it (or keep the suggestion) and it is in MY SOUNDS
    auto sv = proc.currentSound(); const auto& pr = shamanfx::presets()[(size_t) proc.currentPreset()];
    String suggest = String(pr.name); if (sv.soundSeed) suggest << " S" << (int) sv.soundSeed; if (sv.patternSeed) suggest << " N" << (int) sv.patternSeed;
    saveWin = std::make_unique<AlertWindow>("SAVE TO MY SOUNDS", "The sound as you hear it now - NEW NOTES, NEW SOUND and every knob.", MessageBoxIconType::NoIcon, this);
    saveWin->addTextEditor("name", suggest, "Name"); saveWin->addButton("SAVE", 1, KeyPress(KeyPress::returnKey)); saveWin->addButton("CANCEL", 0, KeyPress(KeyPress::escapeKey));
    SafePointer<Panel> sp(this);
    saveWin->enterModalState(true, ModalCallbackFunction::create([sp](int r) { if (sp == nullptr || sp->saveWin == nullptr) return;
        const String name = sp->saveWin->getTextEditorContents("name"); sp->saveWin->setVisible(false);
        if (r == 1) { if (sp->proc.saveMySound(name).existsAsFile()) { sp->search.clear(); sp->setTab(kMine); } }
        sp->repaint(); }), false); }
void Panel::step(int dir) {                     // previous / next inside what the browser shows
    if (tab == kMine && !searching()) { if (visiblePresets.empty()) return; int cur = presetList.getSelectedRow(); int n = (int) visiblePresets.size();
        int pos = cur < 0 ? 0 : (cur + dir + n) % n; presetList.selectRow(pos); return; }   // 2.14: through MY SOUNDS (selecting the row loads it)
    std::vector<int> order;
    if (searching()) order = visiblePresets;
    else for (int i = 0; i < shamanfx::numPresets(); ++i) {
        const auto& pr = shamanfx::presets()[(size_t) i];
        if (!shows(i)) continue;
        if (tab == kFav ? proc.favourites.count(i) > 0 : pr.category == tab) order.push_back(i);
    }
    if (order.empty()) return;
    auto it = std::find(order.begin(), order.end(), proc.currentPreset());
    int pos = it == order.end() ? 0 : (int) ((it - order.begin()) + dir + (int) order.size()) % (int) order.size();
    int target = order[(size_t) pos]; choose(target, true);
    if (searching() || tab == kFav) rebuildPresetList(); else setTab(tab);
}
void Panel::randomPreset() {                    // surprise me: a random sound from what the browser shows (category / favourites / search)
    if (tab == kMine && !searching()) { if (!visiblePresets.empty()) presetList.selectRow(rng.nextInt((int) visiblePresets.size())); return; }
    std::vector<int> pool;
    if (searching()) pool = visiblePresets;
    else for (int i = 0; i < shamanfx::numPresets(); ++i) {
        if (proc.hidden.count(i) || !shows(i)) continue;
        if (tab == kFav ? proc.favourites.count(i) > 0 : shamanfx::presets()[(size_t) i].category == tab) pool.push_back(i);
    }
    if (pool.empty()) return;
    choose(pool[(size_t) rng.nextInt((int) pool.size())], true);
    if (searching() || tab == kFav) rebuildPresetList(); else setTab(tab);
}

// ------------------------------------------------------------------ panel
Panel::Panel(ShamanFXProcessor& p)
    : proc(p), psych(p.apvts, "psych", "PSYCH", 50), tone(p.apvts, "tone", "TONE", 50), space(p.apvts, "space", "SPACE", 50),
      volume(p.apvts, "volume", "VOLUME", 34),
      cutoff(p.apvts, "cutoff", "CUTOFF", 54), res(p.apvts, "res", "RESONANCE", 46), drive(p.apvts, "drive", "DRIVE", 46),
      lfoDepth(p.apvts, "lfodepth", "LFO DEPTH", 46), envAmt(p.apvts, "envamt", "AMOUNT", 40, true), envDecay(p.apvts, "envdecay", "DECAY", 40),
      width(p.apvts, "width", "WIDTH", 46), glide(p.apvts, "glide", "GLIDE", 40), kAtk(p.apvts, "katk", "ATTACK", 40), kDec(p.apvts, "kdec", "DECAY", 40),
      kSus(p.apvts, "ksus", "SUSTAIN", 40), kRel(p.apvts, "krel", "RELEASE", 40),
      fAtk(p.apvts, "fatk", "ATTACK", 40), fSus(p.apvts, "fsus", "SUSTAIN", 40), fRel(p.apvts, "frel", "RELEASE", 40), fKey(p.apvts, "fkey", "KEYTRACK", 46),
      fVel(p.apvts, "fvel", "VEL > FILTER", 46), velAmp(p.apvts, "velamp", "VEL > VOL", 40), bendK(p.apvts, "bend", "BEND", 40), drag(p), dragMidi(p, true),
      lfoSmoothK(p.apvts, "lfosmooth", "SMOOTH", 30), lfoRiseK(p.apvts, "lforise", "RISE", 30) {
    setLookAndFeel(&lnf);
    emblem = ImageCache::getFromMemory(BinaryData::emblem_png, BinaryData::emblem_pngSize);
    famModel = std::make_unique<FamilyModel>(*this); preModel = std::make_unique<PresetModel>(*this);
    familyList.setModel(famModel.get()); presetList.setModel(preModel.get());
    catModel = std::make_unique<CategoryModel>(*this); categoryList.setModel(catModel.get()); categoryList.setRowHeight(22);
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
    showHidden.setClickingTogglesState(true); showHidden.onClick = [this] { setTab(tab); };
    oneShots.setClickingTogglesState(true); addAndMakeVisible(oneShots);   // 2.15 ONE-SHOTS: only short, separate sounds (for the background of a track)
    oneShots.setTooltip("ONE-SHOTS: show only sounds that are short separate hits (impacts, zaps, calls, perc...). For any other sound use HIT in SOURCE");
    oneShots.onClick = [this] { setTab(tab); };
    hitBox.addItemList({ "HIT OFF", "HIT 1/16", "HIT 1/8", "HIT 1/4", "HIT 1/2 beat", "HIT 1 beat", "HIT 2 beats" }, 1); addAndMakeVisible(hitBox);
    hitAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, "hit", hitBox);
    hitBox.setTooltip("HIT: turn any sound into a short one-shot - its first event, this long, with its natural tail (PLAY, keys, DRAG WAV and MIDI)");
    assign.setClickingTogglesState(true); assign.onClick = [this] { for (auto& pd : pads) pd->repaint(); };
    prev.onClick = [this] { step(-1); }; next.onClick = [this] { step(1); };
    random.onClick = [this] { randomPreset(); };
    play.onClick = [this] { proc.preview(); };
    play.getProperties().set("primary", true); play.setColour(TextButton::textColourOffId, Colour(0xff1a0d02));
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
    {   // 2.12 MOTION: destination, feel, trigger, smooth, rise
        lfoDestBox.addItemList({ "CUTOFF", "VOLUME", "PAN", "CUTOFF + PAN" }, 1); lfoFeelBox.addItemList({ "NORMAL", "DOTTED", "TRIPLET" }, 1); lfoTrigBox.addItemList({ "SYNC", "NOTE" }, 1);
        lfoAtts.push_back(std::make_unique<CA>(p.apvts, "lfodest", lfoDestBox)); lfoAtts.push_back(std::make_unique<CA>(p.apvts, "lfofeel", lfoFeelBox));
        lfoAtts.push_back(std::make_unique<CA>(p.apvts, "lfotrig", lfoTrigBox));
        for (auto* c : std::initializer_list<Component*> { &lfoDestBox, &lfoFeelBox, &lfoTrigBox, &lfoSmoothK, &lfoRiseK }) addAndMakeVisible(c);
        lfoDestBox.setTooltip("where the LFO goes: CUTOFF of every note, VOLUME (gate / tremolo), PAN, or CUTOFF + PAN");
        lfoFeelBox.setTooltip("STRAIGHT, DOTTED (x1.5) or TRIPLET rate"); lfoTrigBox.setTooltip("SYNC = locked to the song, NOTE = starts again with every note");
        }
    subAtt = std::make_unique<BA>(p.apvts, "sub", sub);
    oneshot.setClickingTogglesState(true); oneAtt = std::make_unique<BA>(p.apvts, "oneshot", oneshot);
    reverse.setClickingTogglesState(true); revAtt = std::make_unique<BA>(p.apvts, "reverse", reverse);
    loopBtn.setClickingTogglesState(true); loopAtt = std::make_unique<BA>(p.apvts, "loop", loopBtn);
    padKeysBtn.setClickingTogglesState(true); padKeysAtt = std::make_unique<BA>(p.apvts, "padkeys", padKeysBtn); addAndMakeVisible(padKeysBtn);   // 2.16
    padKeysBtn.setTooltip("PAD KEYS: on = notes C1-G1 (the MiniLab pads) fire the 8 pads. Off = C1-G1 play the sound like every other key; click the pads with the mouse");
    loopBtn.setTooltip("LOOP: the sound becomes a seamless loop of exactly LENGTH bars - no swell in, no fade out. Holding a pad or key keeps it going, PLAY loops until STOP, DRAG WAV exports the loop");
    playKeys.setClickingTogglesState(true); keysAtt = std::make_unique<BA>(p.apvts, "playkeys", playKeys);
    playKeys.setTooltip("ON: every key plays ONE note of this sound, tuned to the key - play it yourself or use DRAG MIDI. Pads stay pads.");
    dragMidi.setTooltip("Drag the notes of this sound into Ableton as a MIDI clip; with PLAY BY KEYS on, the plugin plays your edited clip");
    for (int i = 0; i < ShamanFXProcessor::numPads; ++i) {
        pads.push_back(std::make_unique<Pad>(p, i)); pads.back()->assignMode = [this] { return assign.getToggleState(); }; addAndMakeVisible(*pads.back());
    }
    {   // 2.13 MACROS: 8 knobs on the MiniLab (knobs 2-8 and 10 send CC 74 71 76 77 93 73 75 18); 0 = the sound as it is
        static const char* names[8] = { "FILTER", "RESONANCE", "MOTION", "DRIVE", "SPACE", "DELAY", "WIDTH", "PHASER" };
        static const char* knobsOn[8] = { "2", "3", "4", "5", "6", "7", "8", "10" };
        for (int m = 0; m < 8; ++m) { macroKnobs.push_back(std::make_unique<Knob>(p.apvts, "macro" + String(m + 1), names[m], 36)); addChildComponent(*macroKnobs.back());
            macroKnobs.back()->slider.setTooltip(String("MACRO ") + String(m + 1) + " - MiniLab knob " + knobsOn[m]); }
        macrosBtn.setClickingTogglesState(true); addAndMakeVisible(macrosBtn); macrosBtn.onClick = [this] { setMacrosShown(macrosBtn.getToggleState()); };
        macrosBtn.setTooltip("MACROS: 8 knobs that push several things at once (MiniLab knobs 2-8 and 10). Each at 0 = the sound unchanged"); }
    saveBtn.getProperties().set("primary", true); saveBtn.setColour(TextButton::textColourOffId, Colour(0xff1a0d02)); addAndMakeVisible(saveBtn);   // 2.14 SAVE -> MY SOUNDS
    saveBtn.onClick = [this] { saveMine(); };
    addAndMakeVisible(waveMarks); waveMarks.setBounds(334, 104, 518, 92);   // 2.14 START / END
    addAndMakeVisible(ampGraph); ampGraph.setBounds(334, 594, 252, 68); addAndMakeVisible(filtGraph); filtGraph.setBounds(598, 594, 254, 68);   // 2.18
    waveMarks.setTooltip("START / END: drag the gold flags to choose the part of the sound that plays (keys, PLAY, DRAG WAV). Double-click = whole sound");
    saveBtn.setTooltip("SAVE: keep this sound exactly as you hear it (NEW NOTES, NEW SOUND, every knob) in MY SOUNDS - top of the CATEGORY list");
    for (int t = 0; t < 6; ++t) { auto& b = ftBtn[(size_t) t]; b.setButtonText(shamanfx::filterTypeName(t)); b.setClickingTogglesState(false); addAndMakeVisible(b);
        b.onClick = [this, t] { if (auto* q = proc.apvts.getParameter("ftype")) q->setValueNotifyingHost(q->convertTo0to1((float) t)); for (int k = 0; k < 6; ++k) ftBtn[(size_t) k].setToggleState(k == t, dontSendNotification); repaint(); }; }
    ftypeBox.setVisible(false);
    {   // 2.11 FX rack
        using BA2 = AudioProcessorValueTreeState::ButtonAttachment; using CA2 = AudioProcessorValueTreeState::ComboBoxAttachment;
        auto knob = [&](const char* id, const char* lab, bool bip = false) { fxKnobs.push_back(std::make_unique<Knob>(proc.apvts, id, lab, 34, bip)); addChildComponent(*fxKnobs.back()); return (Component*) fxKnobs.back().get(); };
        fxDrvType.addItemList({ "TAPE", "FOLD", "CRUSH" }, 1); fxBoxAtt.push_back(std::make_unique<CA2>(proc.apvts, "fxdrv_type", fxDrvType));
        StringArray syncs; for (int k = 0; k < 8; ++k) syncs.add(shamanfx::syncName(k));
        fxPhaRate.addItemList(syncs, 1); fxBoxAtt.push_back(std::make_unique<CA2>(proc.apvts, "fxpha_rate", fxPhaRate));
        fxDlyTime.addItemList(syncs, 1); fxBoxAtt.push_back(std::make_unique<CA2>(proc.apvts, "fxdly_time", fxDlyTime));
        fxRiseLen.addItemList({ "2 bars", "4 bars", "8 bars", "16 bars" }, 1); fxBoxAtt.push_back(std::make_unique<CA2>(proc.apvts, "fxrise_len", fxRiseLen));
        for (auto* b : { &fxDrvType, &fxPhaRate, &fxDlyTime, &fxRiseLen }) addChildComponent(b);
        fxFreeze.setClickingTogglesState(true); fxBtnAtt.push_back(std::make_unique<BA2>(proc.apvts, "fxrev_freeze", fxFreeze)); addChildComponent(fxFreeze);
        fxFreeze.setTooltip("FREEZE: hold the reverb wash forever (no new sound goes in) - great under a break");
        fxDuckSc.setClickingTogglesState(true); fxBtnAtt.push_back(std::make_unique<BA2>(proc.apvts, "fxduck_sc", fxDuckSc)); addChildComponent(fxDuckSc);
        fxDuckSc.setTooltip("SIDECHAIN: DUCK follows the real kick. In Ableton: open the plugin's Sidechain section and pick the kick track. Nothing arriving there = back to the beat");
        riseGo.getProperties().set("primary", true); riseGo.setColour(TextButton::textColourOffId, Colour(0xff1a0d02)); addChildComponent(riseGo);
        // 2.15.2: the RISE button moves the "FX Rise Go" parameter itself, so Ableton lists it for automation
        // (plug-ins with more than 64 parameters only show the ones that were touched) and can record the press.
        riseGo.onClick = [this] {
            auto* prm = proc.apvts.getParameter("fxrise_on");
            if (prm == nullptr) { proc.riseClick = 1; return; }
            auto setGo = [prm](bool on) { prm->beginChangeGesture(); prm->setValueNotifyingHost(on ? 1.0f : 0.0f); prm->endChangeGesture(); };
            const bool running = proc.riseView.load() > -0.9f, on = prm->getValue() > 0.5f;
            if (running) { proc.riseClick = 1; if (on) setGo(false); return; }      // STOP (a recording gets OFF)
            if (! on) { setGo(true); return; }                                        // GO through the parameter
            setGo(false);                                                             // left ON by an earlier rise: OFF now, ON a moment
            Component::SafePointer<Panel> sp(this);                                   // later, so the audio thread sees a fresh start
            Timer::callAfterDelay(120, [sp, setGo] { if (sp != nullptr) setGo(true); }); };
        riseGo.setTooltip("RISE: the playing sound builds into the drop - filter sweep, level, noise, space and a stutter that speeds up and climbs - "
                          "ending on the bar line (click again = stop). Starts on the next bar. Automate 'FX Rise Go' in Ableton: ON = go");
        fxRiseGap.setClickingTogglesState(true); fxBtnAtt.push_back(std::make_unique<BA2>(proc.apvts, "fxrise_gap", fxRiseGap)); addChildComponent(fxRiseGap);
        fxRiseGap.setTooltip("GAP: the last half beat before the drop goes silent, so the drop hits clean");
        fxMods = { { "RISE", "", { &riseGo, &fxRiseGap, &fxRiseLen, knob("fxrise_pitch", "PITCH"), knob("fxrise_build", "BUILD"), knob("fxrise_stut", "STUTTER") } },
                   { "DRIVE", "fxdrv_on", { &fxDrvType, knob("fxdrv_amt", "AMOUNT"), knob("fxdrv_tone", "TONE"), knob("fxdrv_mix", "MIX") } },
                   { "PHASER", "fxpha_on", { &fxPhaRate, knob("fxpha_center", "CENTER"), knob("fxpha_depth", "DEPTH"), knob("fxpha_fb", "FEEDBACK"), knob("fxpha_mix", "MIX") } },
                   { "DELAY", "fxdly_on", { &fxDlyTime, knob("fxdly_fb", "FEEDBACK"), knob("fxdly_tone", "TONE"), knob("fxdly_duck", "DUCK"), knob("fxdly_mix", "MIX") } },
                   { "REVERB", "fxrev_on", { &fxFreeze, knob("fxrev_size", "SIZE"), knob("fxrev_pre", "PRE-DELAY"), knob("fxrev_lowcut", "LOW CUT"), knob("fxrev_damp", "DAMP"), knob("fxrev_mix", "MIX") } },
                   { "DUCK", "fxduck_on", { &fxDuckSc, knob("fxduck_depth", "DEPTH"), knob("fxduck_rel", "RELEASE") } },
                   { "OUTPUT", "", { &width } } };   // 2.12.1: VOLUME lives in the header now (always in reach)
        for (int m = 0; m < numFx; ++m) { auto& r = fxRow[(size_t) m]; r.setButtonText(fxMods[(size_t) m].name); r.getProperties().set("row", true); addAndMakeVisible(r);
            r.onClick = [this, m] { selectFx(m); };
            auto& pw = fxPower[(size_t) m]; if (fxMods[(size_t) m].onId.isEmpty()) continue;
            pw.setClickingTogglesState(true); pw.getProperties().set("power", true); addAndMakeVisible(pw);
            fxBtnAtt.push_back(std::make_unique<BA2>(proc.apvts, fxMods[(size_t) m].onId, pw)); pw.setTooltip("on / off");
            pw.onClick = [this] { repaint(874, 260, 294, 290); }; }
        fxRow[0].setTooltip("RISE: turn the playing sound into a build-up before a drop (BUILD = sweep / level / noise / space, STUTTER = the glitch)");
        fxRow[4].setTooltip("REVERB with PRE-DELAY, LOW CUT and FREEZE"); fxRow[3].setTooltip("ping-pong DELAY synced to the tempo - turn FEEDBACK up for a throw, DUCK keeps it clear");
        fxRow[5].setTooltip("DUCK: the sound dips on every beat to make room for the kick");
        selectFx(3);
    }
    // v3.0 labels in the C layout
    setTab(shamanfx::presets()[(size_t) p.currentPreset()].category);
    shownPreset = p.currentPreset();
    startTimerHz(30);
}
Panel::~Panel() { setLookAndFeel(nullptr); categoryList.setModel(nullptr); familyList.setModel(nullptr); presetList.setModel(nullptr); }

// v3.0 layout "C2" (Serum-style sections side by side, the ape behind):
// header 0-64 | BROWSER 12-312 x 76-782 | SOURCE / FILTER / ENVELOPES 322-864 | MOTION / VOICE / OUTPUT / EXPORT 874-1168 | pads + play 12-1168 x 792-856
void Panel::setMacrosShown(bool on) {   // 2.13: the macro knobs take the pads' row
    showMacros = on; for (auto& k : macroKnobs) k->setVisible(on); for (auto& pd : pads) pd->setVisible(!on); padKeysBtn.setVisible(!on); repaint(0, 780, 920, 88); }

void Panel::selectFx(int m) {
    fxSel = m; for (int k = 0; k < (int) fxMods.size(); ++k) { for (auto* c : fxMods[(size_t) k].controls) c->setVisible(k == m); fxRow[(size_t) k].setToggleState(k == m, dontSendNotification); }
    // lay out the selected module's controls: a selector (if any) on the right of the title, knobs in a row (2.12: up to 5)
    auto& mod = fxMods[(size_t) m]; int x = 882; const int y = 458; bool sel = false;
    for (auto* c : mod.controls) {
        if (c == &riseGo) { c->setBounds(884, 460, 92, 44); x = 980; continue; }          // 2.14: GO, GAP under it, then PITCH BUILD STUTTER
        if (c == &fxRiseGap) { c->setBounds(884, 510, 92, 24); continue; }
        if (!sel && (dynamic_cast<ComboBox*>(c) != nullptr || dynamic_cast<TextButton*>(c) != nullptr)) { c->setBounds(1052, 432, 106, 22); sel = true; continue; }
        c->setBounds(x, y, 56, 86); x += 56; }
    repaint(874, 260, 294, 290);
}
String Panel::fxSummary(int m) const {
    auto v = [this](const char* id) { return proc.apvts.getRawParameterValue(id)->load(); }; auto pc = [](float f) { return String(roundToInt(f * 100)) + "%"; };
    switch (m) {
        case 0: { const float rv = proc.riseView.load(); if (rv > -0.9f) return rv < 0 ? String("waiting for the bar") : "RISING " + String(roundToInt(rv * 100)) + "%";
                  return fxRiseLen.getText() + "  +" + String(roundToInt(v("fxrise_pitch"))) + " st  build " + pc(v("fxrise_build")); }
        case 1: return String(shamanfx::drvTypeName((int) v("fxdrv_type"))) + " " + pc(v("fxdrv_amt"));
        case 2: return String(shamanfx::syncName((int) v("fxpha_rate"))) + " " + pc(v("fxpha_mix"));
        case 3: return String(shamanfx::syncName((int) v("fxdly_time"))) + " fb " + pc(v("fxdly_fb"));
        case 4: return (v("fxrev_freeze") > 0.5f ? String("FROZEN ") : String()) + "size " + pc(v("fxrev_size"));
        case 5: return String(roundToInt(-24 * v("fxduck_depth"))) + " dB";
        default: return "width " + pc(v("width"));
    }
}
void Panel::resized() {
    volume.setBounds(708, 2, 76, 70); volume.setVisible(true);   // 2.12.1: master VOLUME in the header, next to the preset
    prev.setBounds(790, 11, 32, 42); next.setBounds(1136, 11, 32, 42);
    // BROWSER
    search.setBounds(24, 106, 276, 30);
    categoryList.setBounds(22, 160, 128, 552); familyList.setBounds(156, 160, 146, 238); presetList.setBounds(156, 420, 146, 292);
    random.setBounds(24, 722, 64, 26); showHidden.setBounds(92, 722, 100, 26); hide.setBounds(196, 722, 50, 26); sendRatings.setBounds(250, 722, 52, 26);
    sendRatings.setButtonText("SEND"); 
    // SOURCE 322..864 x 76..316
    int kx = 330; for (auto* k : { &psych, &tone, &space }) { k->setBounds(kx, 206, 76, 100); kx += 78; }
    keyBox.setBounds(572, 216, 62, 24); octBox.setBounds(640, 216, 74, 24); lengthBox.setBounds(720, 216, 70, 24); oneshot.setBounds(796, 216, 58, 24);
    scaleBox.setBounds(572, 252, 110, 24); sub.setBounds(686, 252, 40, 24); loopBtn.setBounds(730, 252, 56, 24); reverse.setBounds(790, 252, 64, 24);
    newNotes.setBounds(572, 282, 92, 26); newSound.setBounds(668, 282, 92, 26); hitBox.setBounds(764, 282, 90, 26);   // 2.15 HIT
    oneShots.setBounds(150, 80, 92, 20);
    // FILTER 322..864 x 326..540
    for (int t = 0; t < 6; ++t) ftBtn[(size_t) t].setBounds(334 + t * 87, 354, t == 5 ? 83 : 82, 24);
    int fx = 334; for (auto* k : { &cutoff, &res, &drive, &fKey, &fVel }) { k->setBounds(fx, 456, 100, 84); fx += 104; }
    // ENVELOPES 322..864 x 550..782
    { int x = 334; for (auto* k : { &kAtk, &kDec, &kSus, &kRel }) { k->setBounds(x, 664, 62, 84); x += 63; }
      x = 598; for (auto* k : { &envAmt, &fAtk, &envDecay, &fSus, &fRel }) { k->setBounds(x, 664, 52, 84); x += 51; } }
    // MOTION 874..1168 x 76..190
    // 2.12 MOTION 874..1168 x 76..250: graph, RATE / FEEL, SHAPE / TRIG, DEST, knobs DEPTH SMOOTH RISE
    lfoRateBox.setBounds(886, 152, 74, 22); lfoFeelBox.setBounds(964, 152, 76, 22);
    lfoShapeBox.setBounds(886, 178, 74, 22); lfoTrigBox.setBounds(964, 178, 76, 22); lfoDestBox.setBounds(886, 204, 154, 22);
    lfoDepth.setBounds(1046, 98, 116, 76); lfoSmoothK.setBounds(1046, 176, 58, 72); lfoRiseK.setBounds(1104, 176, 58, 72);
    // FX RACK 874..1168 x 200..512
    for (int m = 0; m < numFx; ++m) { fxPower[(size_t) m].setBounds(882, 288 + m * 20, 22, 19); fxRow[(size_t) m].setBounds(906, 288 + m * 20, 252, 19); }   // FX 874..1168 x 260..548
    selectFx(fxSel);
    // VOICE 874..1168 x 522..672
    playKeys.setBounds(886, 586, 132, 26); keyModeBox.setBounds(1024, 586, 132, 26);   // VOICE 874..1168 x 558..708
    { int x = 886; for (auto* k : { &glide, &bendK, &velAmp }) { k->setBounds(x, 618, 90, 84); x += 90; } }
    // OUTPUT 874..1168 x 492..632


    // EXPORT 874..1168 x 682..782
    drag.setBounds(884, 744, 92, 32); dragMidi.setBounds(980, 744, 92, 32); assign.setBounds(1076, 744, 84, 32); assign.setButtonText("TO PAD");   // EXPORT 874..1168 x 718..782
    fav.setVisible(false); nope.setVisible(false);   // rating = the heart / X in the browser rows
    macrosBtn.setBounds(608, 24, 92, 26); saveBtn.setBounds(508, 24, 92, 26);   // 2.14
    for (int i = 0; i < (int) macroKnobs.size(); ++i) macroKnobs[(size_t) i]->setBounds(20 + i * 112, 790, 108, 72);   // 2.13: in place of the pads
    // pads + play 12..1168 x 792..856
    for (int i = 0; i < (int) pads.size(); ++i) pads[(size_t) i]->setBounds(20 + i * 104, 798, 100, 52);   // 2.16: narrower, room for PAD KEYS
    padKeysBtn.setBounds(854, 802, 68, 44);
    play.setBounds(928, 802, 128, 44); stop.setBounds(1062, 802, 98, 44);
}

void Panel::drawBackground(Graphics& g) {
    // the night: a violet glow from the centre, the ape behind everything, and a slow sacred-geometry mandala
    g.setGradientFill(ColourGradient(Colour(0xff2a1150), W * 0.5f, H * 0.5f, bg, 0, 0, true)); g.fillAll();
    g.setOpacity(0.30f); g.drawImage(emblem, Rectangle<float>(W * 0.5f - 330, H * 0.5f - 330, 660, 660), RectanglePlacement::centred);
    g.setOpacity(1.0f);
    const float cx = W * 0.5f, cy = H * 0.5f, R = 420, rot = 0.0f;   // still (an animated, audio-reactive version can come later, with a calm switch)
    for (int k = 0; k < 6; ++k) { const float a = rot + k * MathConstants<float>::pi / 3;
        Path e; e.addEllipse(-R * 0.22f, -R, R * 0.44f, R); e.applyTransform(AffineTransform::rotation(a).translated(cx, cy));
        g.setColour(violet.withAlpha(0.16f)); g.strokePath(e, PathStrokeType(1.0f));
        Path e2; e2.addEllipse(-R * 0.08f, -R * 0.98f, R * 0.16f, R * 0.4f); e2.applyTransform(AffineTransform::rotation(a + MathConstants<float>::pi / 6).translated(cx, cy));
        g.setColour(gold.withAlpha(0.13f)); g.strokePath(e2, PathStrokeType(1.0f)); }
    for (float rr : { R * 0.25f, R * 0.6f, R * 0.98f }) { g.setColour(violet.withAlpha(0.14f)); g.drawEllipse(cx - rr, cy - rr, 2 * rr, 2 * rr, 0.8f); }
    for (int tri = 0; tri < 2; ++tri) { Path p; for (int k = 0; k < 3; ++k) { const float a = rot + tri * MathConstants<float>::pi / 3 + k * MathConstants<float>::twoPi / 3 - MathConstants<float>::halfPi;
            Point<float> q(cx + R * 0.98f * std::cos(a), cy + R * 0.98f * std::sin(a)); if (k == 0) p.startNewSubPath(q); else p.lineTo(q); } p.closeSubPath();
        g.setColour(gold.withAlpha(0.12f)); g.strokePath(p, PathStrokeType(0.8f)); }
}

void Panel::paint(Graphics& g) {
    drawBackground(g);
    // header
    g.setColour(Colour(0xd910081f)); g.fillRect(0, 0, W, 64); g.setColour(line); g.fillRect(0, 64, W, 1);
    g.drawImage(emblem, Rectangle<float>(14, 9, 46, 46), RectanglePlacement::centred);
    g.setFont(displayFont(20.0f).withExtraKerningFactor(0.08f)); g.setColour(text); g.drawText("SHAMAN APE", 70, 12, 260, 24, Justification::centredLeft);
    g.setFont(displayFont(12.0f).withExtraKerningFactor(0.18f)); g.setColour(gold); g.drawText("SHAMAN FX", 70, 36, 110, 16, Justification::centredLeft);
    g.setFont(caps(9.5f)); g.setColour(dim); g.drawText(String("v") + JucePlugin_VersionString, 166, 37, 60, 16, Justification::centredLeft);
    // preset display
    Rectangle<float> d(826, 11, 306, 42);
    g.setColour(well); g.fillRoundedRectangle(d, 8); g.setColour(line); g.drawRoundedRectangle(d, 8, 1);
    auto sp = proc.currentSound(); const auto& pr = shamanfx::presets()[(size_t) proc.currentPreset()];
    g.setFont(caps(9.0f)); g.setColour(dim);
    if (proc.mySoundName.isNotEmpty()) {   // 2.14: a MY SOUND - its name, and the preset it grew from
        g.drawText(String(CharPointer_UTF8("\xe2\x98\x85 MY SOUNDS \xe2\x80\xba FROM ")) + String(pr.name).toUpperCase(), d.reduced(12, 4).withHeight(12).toNearestInt(), Justification::centredLeft);
        g.setFont(sansFont(15.0f)); g.setColour(gold); g.drawFittedText(proc.mySoundName, d.reduced(12, 4).withTrimmedTop(13).withTrimmedRight(96).toNearestInt(), Justification::centredLeft, 1); }
    else {
    g.drawText(String(shamanfx::categoryName(pr.category)).toUpperCase() + String(CharPointer_UTF8(" \xe2\x80\xba ")) + String(shamanfx::familyName(pr.sp.family)).toUpperCase(),
               d.reduced(12, 4).withHeight(12).toNearestInt(), Justification::centredLeft);
    g.setFont(sansFont(15.0f)); g.setColour(gold);
    g.drawFittedText(String(pr.name) + (proc.favourites.count(proc.currentPreset()) ? String(CharPointer_UTF8("  \xe2\x99\xa5")) : String()),
                     d.reduced(12, 4).withTrimmedTop(13).withTrimmedRight(96).toNearestInt(), Justification::centredLeft, 1); }
    g.setFont(monoFont(10.5f)); g.setColour(lav);
    g.drawText(ShamanFXProcessor::keyName(sp.key) + " " + String(roundToInt(sp.bpm)) + " BPM", d.reduced(12, 4).withTrimmedTop(13).toNearestInt(), Justification::centredRight);
    if (proc.rendering) { g.setColour(violet); g.fillEllipse(d.getRight() - 12, d.getY() + 6, 6, 6); }
    // sections
    auto section = [&](Rectangle<float> r, const String& t, const String& right = {}) {
        g.setColour(panelC); g.fillRoundedRectangle(r, 12); g.setColour(line); g.drawRoundedRectangle(r, 12, 1);
        g.setFont(caps(10.5f)); g.setColour(lav); g.drawText(t, r.toNearestInt().withHeight(28).withTrimmedLeft(12), Justification::centredLeft);
        if (right.isNotEmpty()) { g.setFont(sansFont(10.0f)); g.setColour(dim); g.drawText(right, r.toNearestInt().withHeight(28).withTrimmedRight(12), Justification::centredRight); }
    };
    auto well2 = [&](Rectangle<float> r) { g.setColour(well); g.fillRoundedRectangle(r, 8); };
    String count = String((int) visiblePresets.size()) + (searching() ? " found" : "") + String(CharPointer_UTF8(" \xc2\xb7 ")) + String(shamanfx::numPresets());
    section({ 12, 76, 300, 706 }, "BROWSER", count);
    g.setFont(caps(9.0f)); g.setColour(dim);
    g.drawText("CATEGORY", 32, 142, 110, 14, Justification::centredLeft); g.drawText("FAMILY", 166, 142, 130, 14, Justification::centredLeft);
    g.drawText(searching() ? "RESULTS" : tab == kFav ? "LIKED" : "SOUND", 166, 402, 130, 14, Justification::centredLeft);
    g.setColour(line); g.fillRect(153.0f, 160.0f, 1.0f, 552.0f); g.fillRect(160.0f, 398.0f, 140.0f, 1.0f);

    // SOURCE: the rendered sound, drawn as a waveform
    const bool keysOn = proc.apvts.getRawParameterValue("playkeys")->load() > 0.5f;
    { int nn = (int) proc.apvts.getRawParameterValue("patternvar")->load(), ns = (int) proc.apvts.getRawParameterValue("soundvar")->load();
      section({ 322, 76, 542, 240 }, String(CharPointer_UTF8("SOURCE \xc2\xb7 THE SOUND")), (nn ? "NOTES " + String(nn) + "  " : String()) + (ns ? "SOUND " + String(ns) + "  " : String())
              + shamanfx::scaleName(sp.scale) + String(CharPointer_UTF8(" \xc2\xb7 ")) + String(sp.lengthBars) + (sp.lengthBars == 1 ? " bar" : " bars")); }
    {   Rectangle<float> wr(334, 104, 518, 92); well2(wr);
        auto m = proc.viewCopy();
        if (m && m->size() > 0) {
            if (waveFor != m.get()) { waveFor = m.get(); const int cols = 258; waveMin.assign(cols, 0); waveMax.assign(cols, 0); const size_t n = m->size();
                for (int c = 0; c < cols; ++c) { size_t a = n * c / cols, b = n * (c + 1) / cols; float lo = 0, hi = 0;
                    for (size_t i = a; i < b; i += 4) { float v = 0.5f * (m->L[i] + m->R[i]); lo = jmin(lo, v); hi = jmax(hi, v); } waveMin[(size_t) c] = lo; waveMax[(size_t) c] = hi; } }
            float pk = 1e-6f; for (size_t c = 0; c < waveMax.size(); ++c) pk = jmax(pk, waveMax[c], -waveMin[c]);
            const float mid = wr.getCentreY(), hh = wr.getHeight() * 0.44f;
            auto bars = [&](const std::vector<float>& mn, const std::vector<float>& mx) { Path p;
                for (size_t c = 0; c < mx.size(); ++c) { float x = wr.getX() + 4 + (wr.getWidth() - 8) * c / (float) mx.size(); p.addRectangle(x, mid - mx[c] / pk * hh, 1.4f, jmax(1.0f, (mx[c] - mn[c]) / pk * hh)); }
                return p; };
            const bool shaped = shapedMax.size() == waveMax.size();
            g.setColour(violet.withAlpha(shaped ? 0.22f : 1.0f)); g.fillPath(bars(waveMin, waveMax));                 // the sound as rendered (faint)
            if (shaped) { g.setGradientFill(ColourGradient(goldLight, 0, wr.getY(), violet, 0, wr.getBottom(), false)); g.fillPath(bars(shapedMin, shapedMax)); }   // what you hear now
            const float pp = proc.playPosView.load();                                                                   // where the sound is right now
            const float cst = keysOn ? 0.0f : (float) proc.cropMarks().first;                                        // 2.14: the playing part starts at START
            if (pp >= 0 && cst + pp <= 1.0f) { const float x = wr.getX() + 4 + (wr.getWidth() - 8) * jlimit(0.0f, 1.0f, cst + pp);
                g.setColour(gold.withAlpha(0.25f)); g.fillRect(x - 3, wr.getY() + 2, 7.0f, wr.getHeight() - 4); g.setColour(goldLight); g.fillRect(x - 0.75f, wr.getY() + 2, 1.5f, wr.getHeight() - 4); } }
        g.setFont(caps(9.0f)); g.setColour(dim); g.drawText(keysOn ? "PLAY BY KEYS ON" : "KEYS PLAY THE WHOLE SOUND", wr.reduced(8, 4).toNearestInt(), Justification::topRight); }
    g.setFont(caps(9.0f)); g.setColour(dim);
    g.drawText("KEY", 572, 202, 60, 12, Justification::centredLeft); g.drawText("OCTAVE", 640, 202, 74, 12, Justification::centredLeft);
    g.drawText("LENGTH", 720, 202, 70, 12, Justification::centredLeft); g.drawText("SCALE", 572, 240, 140, 12, Justification::centredLeft);
    g.setColour(dim.withAlpha(0.8f)); g.setFont(sansFont(9.5f)); g.drawText(String(CharPointer_UTF8("PSYCH + SPACE \xe2\x86\xbb re-render  \xc2\xb7  TONE live")), 330, 196, 236, 12, Justification::centredLeft);

    // FILTER: type buttons, live response, knobs
    section({ 322, 326, 542, 214 }, String(CharPointer_UTF8("FILTER \xc2\xb7 EVERY NOTE ITS OWN")));
    {   const int type = (int) proc.apvts.getRawParameterValue("ftype")->load(); for (int t = 0; t < 6; ++t) if (ftBtn[(size_t) t].getToggleState() != (t == type)) ftBtn[(size_t) t].setToggleState(t == type, dontSendNotification);
        Rectangle<float> gr(334, 384, 518, 70); well2(gr);
        g.setColour(line.withAlpha(0.7f)); for (double f : { 100.0, 1000.0, 10000.0 }) { float x = gr.getX() + (float) (std::log(f / 30) / std::log(20000.0 / 30)) * gr.getWidth(); g.fillRect(x, gr.getY() + 4, 1.0f, gr.getHeight() - 8); }
        float rs = proc.apvts.getRawParameterValue("res")->load();
        double knobFc = proc.apvts.getRawParameterValue("cutoff")->load(), liveFc = proc.cutoffView.load();
        bool open = (((type <= 1 || type == 5) && knobFc >= 15900) || (type == 3 && knobFc <= 41)) && rs < 1e-4f && proc.apvts.getRawParameterValue("lfodepth")->load() < 1e-4f && std::abs(proc.apvts.getRawParameterValue("envamt")->load()) < 1e-4f;
        double fc = open ? 20000.0 : (liveFc > 20 ? liveFc : knobFc);
        Path c; for (int i = 0; i <= 160; ++i) { double f = 30 * std::pow(20000.0 / 30, i / 160.0), m = open ? 1.0 : shamanfx::VoiceChain::magnitude(type, fc, rs, f);
            double db = jlimit(-36.0, 30.0, 20 * std::log10(m + 1e-9)); float x = gr.getX() + gr.getWidth() * i / 160.0f, y = gr.getY() + gr.getHeight() * (float) (0.62 - db / 66.0 * 0.95);
            y = jlimit(gr.getY() + 3, gr.getBottom() - 3, y); if (i == 0) c.startNewSubPath(x, y); else c.lineTo(x, y); }
        Path fill = c; fill.lineTo(gr.getRight(), gr.getBottom()); fill.lineTo(gr.getX(), gr.getBottom()); fill.closeSubPath();
        g.setGradientFill(ColourGradient(gold.withAlpha(0.30f), 0, gr.getY(), gold.withAlpha(0.02f), 0, gr.getBottom(), false)); g.fillPath(fill);
        g.setColour(gold); g.strokePath(c, PathStrokeType(2.0f));
        if (!open) { float x = gr.getX() + (float) (std::log(fc / 30) / std::log(20000.0 / 30)) * gr.getWidth();
            double m = shamanfx::VoiceChain::magnitude(type, fc, rs, fc); float y = jlimit(gr.getY() + 6, gr.getBottom() - 6, gr.getY() + gr.getHeight() * (float) (0.62 - jlimit(-36.0, 30.0, 20 * std::log10(m + 1e-9)) / 66.0 * 0.95));
            g.setColour(gold.withAlpha(0.35f)); g.fillEllipse(x - 8, y - 8, 16, 16); g.setColour(goldLight); g.fillEllipse(x - 4.5f, y - 4.5f, 9, 9); }
        g.setFont(monoFont(10.5f)); g.setColour(gold); g.drawText(open ? String("OPEN") : (fc >= 1000 ? String(fc / 1000, 2) + " kHz" : String(roundToInt(fc)) + " Hz"), gr.reduced(8, 4).toNearestInt(), Justification::topRight); }

    // ENVELOPES: amp (gold) and filter (teal), drawn from the knobs
    section({ 322, 550, 542, 232 }, "ENVELOPES", "every note its own");
    {   auto v = [this](const char* id) { return (double) proc.apvts.getRawParameterValue(id)->load(); };
        ignoreUnused(v);   // 2.18: the graphs are EnvGraph components (drag the points, bend the curves, live dots)
        g.setFont(caps(9.5f)); g.setColour(gold); g.drawText("AMP", 334, 580, 100, 12, Justification::centredLeft);
        g.setColour(teal); g.drawText("FILTER", 598, 580, 100, 12, Justification::centredLeft); }

    // MOTION: LFO shape with a moving dot
    section({ 874, 76, 294, 174 }, String(CharPointer_UTF8("MOTION \xc2\xb7 LFO")));
    {   Rectangle<float> lr(886, 102, 154, 44); well2(lr);
        int shp = (int) proc.apvts.getRawParameterValue("lfoshape")->load(); float depth = proc.apvts.getRawParameterValue("lfodepth")->load();
        auto val = [shp](double f) { switch (shp) { case 1: return f < 0.5 ? 4 * f - 1 : 3 - 4 * f; case 2: return 2 * f - 1; case 3: return 1 - 2 * f; case 4: return f < 0.5 ? 1.0 : -1.0;
                                                     case 5: { static const double vv[] = { 0.3, -0.7, 0.9, -0.2, 0.5, -0.9, 0.1, 0.7 }; return vv[(int) (f * 8) % 8]; } default: return std::sin(2 * MathConstants<double>::pi * f); } };
        Path c; for (int i = 0; i <= 100; ++i) { double f = std::fmod(i / 50.0, 1.0); float x = lr.getX() + 6 + (lr.getWidth() - 12) * i / 100.0f, y = lr.getCentreY() - (float) val(f) * (lr.getHeight() * 0.38f);
            if (i == 0) c.startNewSubPath(x, y); else c.lineTo(x, y); }
        g.setColour(violet.withAlpha(depth > 0.001f ? 1.0f : 0.35f)); g.strokePath(c, PathStrokeType(2.0f));
        float lvv = proc.lfoView.load(); g.fillEllipse(lr.getRight() - 16, lr.getCentreY() - lvv * lr.getHeight() * 0.38f - 4, 8, 8);
        g.setFont(sansFont(9.5f)); g.setColour(depth > 0.001f ? lav : dim); const int dst = (int) proc.apvts.getRawParameterValue("lfodest")->load();
        g.drawText(depth > 0.001f ? String(CharPointer_UTF8("\xe2\x86\x92 ")) + shamanfx::lfoDestName(dst) + (dst == 0 ? " of every note" : "") : String("DEPTH 0 = off"), 886, 80, 272, 18, Justification::centredRight); }
    section({ 874, 260, 294, 288 }, String(CharPointer_UTF8("FX \xc2\xb7 LIVE")), "automate anything");
    {   for (int m = 0; m < numFx; ++m) { const String sm = fxSummary(m); if (fxRow[(size_t) m].getProperties()["summary"].toString() != sm) { fxRow[(size_t) m].getProperties().set("summary", sm); fxRow[(size_t) m].repaint(); } }
        g.setColour(line); g.fillRect(886.0f, 428.0f, 270.0f, 1.0f);
        g.setFont(caps(10.0f)); g.setColour(gold); g.drawText(fxMods[(size_t) fxSel].name, 886, 434, 160, 18, Justification::centredLeft);
        const auto& oid = fxMods[(size_t) fxSel].onId; const bool on = oid.isEmpty() || proc.apvts.getRawParameterValue(oid)->load() > 0.5f;
        String st = on ? String("ON") : String("OFF - click the lamp");
        if (fxSel == 0) { const float rv = proc.riseView.load(); st = rv > -0.9f ? (rv < 0 ? String("starts on the next bar") : String("rising")) : String("press RISE"); }
        if (oid.isEmpty() && fxSel != 0) st = {};
        g.setFont(sansFont(9.5f)); g.setColour(on ? lav : dim); g.drawText(st, 952, 434, 96, 18, Justification::centredLeft);
        if (fxSel == 0) { const float rv = proc.riseView.load();                       // RISE: progress bar under the button
            Rectangle<float> pr(884, 538, 274, 5); g.setColour(well); g.fillRoundedRectangle(pr, 3);
            if (rv >= 0) { g.setColour(gold); g.fillRoundedRectangle(pr.withWidth(pr.getWidth() * jlimit(0.0f, 1.0f, rv)), 3); } } }
    section({ 874, 558, 294, 150 }, "VOICE", keysOn ? "keys = real notes" : "");
    section({ 874, 718, 294, 64 }, "EXPORT", "drag into Ableton");
    // pads bar
    g.setColour(panelC); g.fillRoundedRectangle(12, 792, 1156, 64, 12); g.setColour(line); g.drawRoundedRectangle(12, 792, 1156, 64, 12, 1);
}

void Panel::updateShapedWave() {   // run the rendered sound through this note's chain (amp A/D/S, drive, filter + envelope, TONE) - what the knobs do, drawn
    auto m = proc.viewCopy(); if (!m || m->size() < 64 || waveMax.empty()) { shapedMax.clear(); shapedMin.clear(); return; }
    auto v = [this](const char* id) { return (double) proc.apvts.getRawParameterValue(id)->load(); };
    const auto cp = proc.chainParams();
    String key; key << String::toHexString((pointer_sized_int) m.get());
    for (const char* id : { "ftype", "cutoff", "res", "drive", "envamt", "fatk", "envdecay", "fsus", "frel", "fkey", "fvel", "katk", "kdec", "ksus", "tone" }) key << " " << String(v(id), 4);
    const double now = Time::getMillisecondCounterHiRes();
    if (key == shapedKey || now - shapedAt < 120) return;
    shapedKey = key; shapedAt = now;
    const size_t n = m->size(); const size_t k = std::max<size_t>(1, n / 220000);            // long sounds: every k-th sample (a picture, not audio)
    const double sr = (proc.getSampleRate() > 8000 ? proc.getSampleRate() : 44100.0) / (double) k;
    shamanfx::VoiceChain ch; ch.prepare(sr); ch.noteOn(proc.rootMidi(), 1.0, cp);
    const double atk = 1.0 / (std::max(0.001, v("katk")) * sr), dec = std::exp(-4.6 / (std::max(0.01, v("kdec")) * sr)), sus = v("ksus");
    shamanfx::LiveTone lt; lt.prepare(sr); const double toneK = v("tone"), toneB = proc.bakedTone();
    double adsr = 0; int st = 0; const int cols = (int) waveMax.size(); shapedMin.assign((size_t) cols, 0); shapedMax.assign((size_t) cols, 0);
    for (size_t i = 0; i < n; i += k) {
        float l = m->L[i], r = m->R[i];
        if (st == 0) { adsr += atk; if (adsr >= 1) { adsr = 1; st = 1; } } else adsr = sus + (adsr - sus) * dec;
        ch.process(l, r, cp, 0.0);
        lt.process(l, r, toneK, toneB);                                                           // 2.12: TONE relative to the rendered tone
        const float y = (float) (0.5 * (l + r) * adsr); const size_t c = std::min<size_t>((size_t) cols - 1, i * (size_t) cols / n);
        shapedMin[c] = jmin(shapedMin[c], y); shapedMax[c] = jmax(shapedMax[c], y); }
    repaint(334, 104, 518, 92);
}
void Panel::timerCallback() {
    updateShapedWave(); ampGraph.tick(); filtGraph.tick();
    {   const float rv = proc.riseView.load(); const String t = rv > -0.9f ? String(CharPointer_UTF8("STOP \xe2\x96\xa0")) : String(CharPointer_UTF8("RISE \xe2\x96\xb2"));
        if (riseGo.getButtonText() != t) riseGo.setButtonText(t);
        if (std::abs(rv - lastRiseView) > 0.004f || (rv < -0.9f) != (lastRiseView < -0.9f)) { lastRiseView = rv; repaint(874, 260, 294, 290); } }   // 2.13: per window (was static: two SHAMAN FX windows shared it)
    bool padsChanged = false;
    for (auto& f : proc.padFlash) if (f.load() > 0) { f--; padsChanged = true; }
    if (proc.mainFlash.load() > 0) proc.mainFlash--;
    if (padsChanged) for (auto& pd : pads) pd->repaint();
    play.setToggleState(proc.mainFlash.load() > 0, dontSendNotification);
    newNotes.setEnabled(proc.hasPattern.load()); newNotes.setAlpha(proc.hasPattern.load() ? 1.0f : 0.35f);
    { bool hn = proc.hasNotes.load(); if (hn != lastHasNotes) { lastHasNotes = hn; dragMidi.repaint(); } }   // 2.13: per window
    if (proc.currentPreset() != shownPreset) {        // preset changed from Ableton (automation / mapped MiniLab knob)
        shownPreset = proc.currentPreset(); if (!searching()) setTab(tab == kFav ? kFav : shamanfx::presets()[(size_t) shownPreset].category); else rebuildPresetList();
    }
    repaint(822, 8, 346, 50); repaint(334, 104, 518, 92); repaint(334, 384, 518, 70); repaint(886, 104, 270, 58);
}
} // namespace fxui

ShamanFXEditor::ShamanFXEditor(ShamanFXProcessor& p) : AudioProcessorEditor(p), panel(p) {
    addAndMakeVisible(panel);
    setResizable(true, true); setResizeLimits(fxui::W * 2 / 3, fxui::H * 2 / 3, fxui::W * 3 / 2, fxui::H * 3 / 2);
    getConstrainer()->setFixedAspectRatio((double) fxui::W / fxui::H); setSize(fxui::W, fxui::H);
}
void ShamanFXEditor::resized() { panel.setBounds(0, 0, fxui::W, fxui::H); panel.setTransform(AffineTransform::scale((float) getWidth() / fxui::W)); }
