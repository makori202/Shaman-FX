#include "PluginProcessor.h"
#include "BinaryData.h"
#include "PluginEditor.h"
using namespace juce;
using APVTS = AudioProcessorValueTreeState;

static const StringArray kKeys { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static const int kLengths[] = { 1, 2, 4, 8, 16 };
String ShamanFXProcessor::keyName(int k) { return kKeys[jlimit(0, 11, k)]; }

// Parameter IDs are PERMANENT (saved sets and automation refer to them).
APVTS::ParameterLayout ShamanFXProcessor::createLayout() {
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back(std::make_unique<AudioParameterInt>(ParameterID { "preset", 1 }, "Preset", 0, shamanfx::numPresets() - 1, 0,
        AudioParameterIntAttributes().withStringFromValueFunction([](int v, int) { return String(shamanfx::presets()[(size_t)v].name); })));
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "key", 1 }, "Key", kKeys, 6));
    StringArray scales; for (int s = 0; s < shamanfx::NumScales; ++s) scales.add(shamanfx::scaleName(s));
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "scale", 1 }, "Scale", scales, 0));
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String(roundToInt(v * 100)) + "%"; });
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "psych", 1 }, "Psych", NormalisableRange<float>(0, 1), 0.5f, pct));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "tone", 1 }, "Tone", NormalisableRange<float>(0, 1), 0.6f, pct));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "space", 1 }, "Space", NormalisableRange<float>(0, 1), 0.5f, pct));
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "length", 1 }, "Length", StringArray { "1 bar", "2 bars", "4 bars", "8 bars", "16 bars" }, 1));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "sub", 1 }, "Sub", false));
    p.push_back(std::make_unique<AudioParameterInt>(ParameterID { "variation", 1 }, "Variation", 0, 99, 0));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "oneshot", 1 }, "One Shot", false));
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "octave", 1 }, "Octave", StringArray { "-2", "-1", "0", "+1", "+2" }, 2));   // off = HOLD: key up stops the sound
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "volume", 1 }, "Volume", NormalisableRange<float>(-24, 6), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String(v, 1) + " dB"; })));
    // ---- v2.0 live SHAPE (new IDs; defaults = filter fully open, so every saved sound stays exactly the same)
    StringArray ftypes; for (int t = 0; t < shamanfx::NumFilterTypes; ++t) ftypes.add(shamanfx::filterTypeName(t));
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "ftype", 2 }, "Filter Type", ftypes, 0));
    NormalisableRange<float> cut(40.0f, 16000.0f, [](float a, float b, float v) { return a * std::pow(b / a, v); },
                                 [](float a, float b, float x) { return std::log(x / a) / std::log(b / a); });
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "cutoff", 2 }, "Cutoff", cut, 16000.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return v >= 1000 ? String(v / 1000, v >= 10000 ? 1 : 2) + " kHz" : String(roundToInt(v)) + " Hz"; })));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "res", 2 }, "Resonance", NormalisableRange<float>(0, 1), 0.0f, pct));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "drive", 2 }, "Drive", NormalisableRange<float>(0, 24), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String(v, 1) + " dB"; })));
    StringArray rates; for (int i = 0; i < 7; ++i) rates.add(shamanfx::lfoRateName(i));
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "lforate", 2 }, "LFO Rate", rates, 4));
    StringArray shapes; for (int i = 0; i < shamanfx::NumLfoShapes; ++i) shapes.add(shamanfx::lfoShapeName(i));
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "lfoshape", 2 }, "LFO Shape", shapes, 0));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "lfodepth", 2 }, "LFO Depth", NormalisableRange<float>(0, 1), 0.0f, pct));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "envamt", 2 }, "Env Amount", NormalisableRange<float>(-1, 1), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return (v > 0 ? "+" : "") + String(roundToInt(v * 100)) + "%"; })));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "envdecay", 2 }, "Env Decay", NormalisableRange<float>(0.01f, 4.0f, 0.0f, 0.35f), 0.4f,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return v < 1 ? String(roundToInt(v * 1000)) + " ms" : String(v, 2) + " s"; })));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "width", 2 }, "Width", NormalisableRange<float>(0, 2), 1.0f, pct));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "reverse", 2 }, "Reverse", false));
    // v2.6: NEW NOTES / NEW SOUND (0 = the preset as it is)
    p.push_back(std::make_unique<AudioParameterInt>(ParameterID { "patternvar", 3 }, "New Notes", 0, 999, 0));
    p.push_back(std::make_unique<AudioParameterInt>(ParameterID { "soundvar", 3 }, "New Sound", 0, 999, 0));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "playkeys", 3 }, "Play By Keys", false));
    return { p.begin(), p.end() };
}

shamanfx::ShapeParams ShamanFXProcessor::shapeParams() const {
    auto v = [this](const char* id) { return (double) apvts.getRawParameterValue(id)->load(); };
    shamanfx::ShapeParams s; s.type = (int) v("ftype"); s.cutoff = v("cutoff"); s.res = v("res"); s.drive = v("drive");
    s.lfoRate = (int) v("lforate"); s.lfoShape = (int) v("lfoshape"); s.lfoDepth = v("lfodepth"); s.envAmt = v("envamt"); s.envDecay = v("envdecay");
    s.width = v("width"); return s;
}

ShamanFXProcessor::ShamanFXProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createLayout()), Thread("SHAMAN FX render") {
    // v2.2: Yaniv's field recordings (embedded) -> the engine's sample registry
    for (int id = 0; id < shamanfx::NumSamples; ++id) { int size = 0;
        if (auto* d = BinaryData::getNamedResource((juce::String(shamanfx::sampleInfo(id).file) + "_s16").toRawUTF8(), size)) shamanfx::registerSample(id, d, (size_t) size); }
    auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t)i].name == n) return i; return 0; };
    pads = { find("Bubbles Goa"), find("Lasers Deep"), find("Alien Talk Twisted"), find("Acid Squiggle Goa"),
             find("UFO Floating"), find("Chirps Oriental"), find("Noise Riser 8 Bars"), find("Boom Impact Big") };
    for (auto* id : { "preset", "key", "scale", "psych", "tone", "space", "length", "sub", "variation", "octave", "patternvar", "soundvar" }) apvts.addParameterListener(id, this);
    PropertiesFile::Options o; o.applicationName = "SHAMAN FX"; o.filenameSuffix = ".settings"; o.folderName = "SHAMAN APE";
    o.osxLibrarySubFolder = "Application Support"; globalProps = std::make_unique<PropertiesFile>(o);
    loadGlobalLists();
    selectPreset(0);
    startThread(Thread::Priority::low);
}
ShamanFXProcessor::~ShamanFXProcessor() { stopThread(3000); }

bool ShamanFXProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    auto o = l.getMainOutputChannelSet(); return o == AudioChannelSet::stereo() || o == AudioChannelSet::mono();
}
void ShamanFXProcessor::prepareToPlay(double sr, int) { if (sr != sampleRateA.load()) { sampleRateA = sr; requestRender(); } shape.prepare(sr); shapeReady = true; }

int ShamanFXProcessor::currentPreset() const { return (int) apvts.getRawParameterValue("preset")->load(); }

shamanfx::SoundParams ShamanFXProcessor::currentSound() const {
    auto v = [this](const char* id) { return apvts.getRawParameterValue(id)->load(); };
    shamanfx::SoundParams sp = shamanfx::presets()[(size_t) jlimit(0, shamanfx::numPresets() - 1, currentPreset())].sp;
    sp.key = (int) v("key"); sp.scale = (int) v("scale"); sp.psych = v("psych"); sp.tone = v("tone"); sp.space = v("space");
    sp.lengthBars = kLengths[jlimit(0, 4, (int) v("length"))]; sp.sub = v("sub") > 0.5f; sp.seed += (unsigned) v("variation") * 7919u;
    sp.bpm = hostBpm.load(); sp.tone = 1.0;   // TONE is a live filter on the output (instant); the render stays bright
    sp.octave = (int) v("octave") - 2;
    sp.patternSeed = (unsigned) v("patternvar"); sp.soundSeed = (unsigned) v("soundvar");
    return sp;
}
shamanfx::SoundParams ShamanFXProcessor::padSound(int pad) const {   // pads play their preset as saved, in the current key
    shamanfx::SoundParams sp = shamanfx::presets()[(size_t) jlimit(0, shamanfx::numPresets() - 1, pads[(size_t) pad])].sp;
    sp.key = (int) apvts.getRawParameterValue("key")->load(); sp.octave = (int) apvts.getRawParameterValue("octave")->load() - 2;
    sp.bpm = hostBpm.load(); sp.tone = 1.0; return sp;
}

void ShamanFXProcessor::selectPreset(int index) {        // message thread
    index = jlimit(0, shamanfx::numPresets() - 1, index);
    const auto& sp = shamanfx::presets()[(size_t) index].sp;
    appliedPreset = index;
    auto set = [this](const char* id, float plain) { if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(plain)); };
    set("preset", (float) index); set("scale", (float) sp.scale); set("psych", (float) sp.psych); set("tone", (float) sp.tone);
    set("space", (float) sp.space); set("sub", sp.sub ? 1.0f : 0.0f); set("variation", 0); set("patternvar", 0); set("soundvar", 0);
    previewWant = renderVersion.load() + 1;                            // a preview waits for this preset's render
    // v2.5.1: LENGTH is yours - it stays when you browse. Only transitions (risers / impacts / downlifters / zaps) bring their own length,
    // because there the length IS the sound (e.g. "Noise Riser 8 Bars").
    const int cat = shamanfx::presets()[(size_t) index].category;
    if (cat == shamanfx::CatRisers || cat == shamanfx::CatImpacts || cat == shamanfx::CatDowns || cat == shamanfx::CatZaps) {
        int li = 0; for (int i = 0; i < 5; ++i) if (kLengths[i] == sp.lengthBars) li = i; set("length", (float) li); }
    requestRender();
}
void ShamanFXProcessor::parameterChanged(const String& id, float) {
    if (id == "preset" && !loadingState) triggerAsyncUpdate();   // host automation / MIDI-mapped knob browses presets
    if (id != "tone") requestRender();
}
void ShamanFXProcessor::handleAsyncUpdate() { if (currentPreset() != appliedPreset) selectPreset(currentPreset()); }

void ShamanFXProcessor::run() {
    while (!threadShouldExit()) {
        wait(100);
        int want = renderVersion.load(); if (want == renderedVersion) continue;
        wait(12);                                                      // let a knob turn settle for a moment
        want = renderVersion.load(); renderedVersion = want; rendering = true;
        shamanfx::Gen g(sampleRateA.load());
        auto main = std::make_shared<shamanfx::Stereo>(g.render(currentSound())); hasPattern = g.patternUsed();
        auto notes = g.notes();
        Buffer hit;
        {   // PLAY BY KEYS: one hit, trimmed (no leading silence, ends when it has died away), max 1 bar
            auto hp = currentSound(); hp.oneHit = true; hp.lengthBars = 1;
            auto h = g.render(hp); size_t a = 0, b = h.size(); const float th = 0.003f;
            while (a < b && std::abs(h.L[a]) < th && std::abs(h.R[a]) < th) ++a;
            while (b > a && std::abs(h.L[b - 1]) < th * 0.3f && std::abs(h.R[b - 1]) < th * 0.3f) --b;
            if (b > a + 64) { auto out = std::make_shared<shamanfx::Stereo>(); out->L.assign(h.L.begin() + (long) a, h.L.begin() + (long) b); out->R.assign(h.R.begin() + (long) a, h.R.begin() + (long) b);
                size_t f = std::min<size_t>(out->size() / 4, (size_t) (0.02 * sampleRateA.load()));
                for (size_t i = 0; i < f; ++i) { float w = (float) i / (float) f; out->L[out->size() - 1 - i] *= w; out->R[out->size() - 1 - i] *= w; }
                hit = out; } }
        { std::lock_guard<std::mutex> l(bufLock); mainBuf = main; hitBuf = hit; patternNotes = notes; hasNotes = !notes.empty(); mainVersion = want; }
        for (int p = 0; p < numPads && !threadShouldExit(); ++p) {
            if (renderVersion.load() != want) break;                 // settings changed again: start over
            auto b = std::make_shared<shamanfx::Stereo>(g.render(padSound(p)));
            std::lock_guard<std::mutex> l(bufLock); padBuf[(size_t) p] = b; padVersion[(size_t) p] = want;
        }
        // second takes (B) for smooth, non-repeating loops when a pad or key is held
        if (renderVersion.load() == want && !threadShouldExit()) {
            auto spB = currentSound(); spB.seed += 7919;
            auto mB = std::make_shared<shamanfx::Stereo>(g.render(spB));
            { std::lock_guard<std::mutex> l(bufLock); mainBufB = mB; }
            for (int p = 0; p < numPads && !threadShouldExit(); ++p) {
                if (renderVersion.load() != want) break;
                auto q = padSound(p); q.seed += 7919;
                auto b = std::make_shared<shamanfx::Stereo>(g.render(q));
                std::lock_guard<std::mutex> l(bufLock); padBufB[(size_t) p] = b;
            }
        }
        rendering = false;
    }
}

void ShamanFXProcessor::processBlock(AudioBuffer<float>& buffer, MidiBuffer& midi) {
    ScopedNoDenormals nd;
    buffer.clear();
    bool stopAll = stopRequest.exchange(false);
    double ppq0 = -1;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) {
        if (pos->getIsPlaying()) if (auto q = pos->getPpqPosition()) ppq0 = *q;
        if (auto b = pos->getBpm()) if (std::abs(*b - hostBpm.load()) > 0.01 && *b > 20 && *b < 400) { hostBpm = *b; requestRender(); }
        bool playing = pos->getIsPlaying(); if (wasPlaying && !playing) stopAll = true; wasPlaying = playing;   // transport stop = silence
    }
    const bool hold = apvts.getRawParameterValue("oneshot")->load() < 0.5f;   // HOLD: releasing the key stops the sound
    if (stopAll) { for (auto& v : voices) if (v.active) v.release = true; for (auto& h : hitVoices) if (h.active) h.rel = 1.0f / (0.04f * (float) sampleRateA.load()); }

    // Pick up freshly rendered sounds: playing voices switch to the new version with a short crossfade,
    // so turning a knob changes what you hear right now.
    std::unique_lock<std::mutex> lk(bufLock, std::try_to_lock);   // never block the audio thread
    if (lk.owns_lock()) {
        for (auto& v : voices) { if (!v.active || v.release) continue;
            const Buffer& now = v.source < 0 ? (v.isB ? mainBufB : mainBuf) : (v.isB ? padBufB[(size_t) v.source] : padBuf[(size_t) v.source]);
            if (now && now != v.buf && v.xf == 0) { v.old = v.buf; v.oldPos = v.pos; v.buf = now; v.xf = v.xfLen = kXfade; } }
    }
    auto startVoice = [this, hold](int t0, const Buffer& b, float gain, int source, int note) {
        if (!b) return;
        Voice* slot = nullptr; for (auto& v : voices) if (!v.active) { slot = &v; break; }
        if (!slot) { slot = &voices[0]; for (auto& v : voices) if (v.played > slot->played) slot = &v; }   // steal the oldest
        *slot = Voice(); slot->buf = b; slot->gain = gain; slot->active = true; slot->source = source; slot->note = note; (void) t0;
        // v2.1.1: a tap plays a minimum length that suits the sound type; holding longer keeps it going (A/B takes, long crossfades).
        //   transitions (risers / impacts / downlifters / zaps): the whole sound, once
        //   beds (atmos, rain & water, underwater, forest, voices, horror): at least 6 s / 2 bars, 1.5 s fade-out
        //   everything else: at least 3 s / 1 bar, 0.8 s fade-out
        int preset = source < 0 ? currentPreset() : pads[(size_t) source];
        int cat = shamanfx::presets()[(size_t) jlimit(0, shamanfx::numPresets() - 1, preset)].category;
        bool transition = cat == shamanfx::CatRisers || cat == shamanfx::CatImpacts || cat == shamanfx::CatDowns || cat == shamanfx::CatZaps;
        bool bed = cat == shamanfx::CatAtmos || cat == shamanfx::CatRain || cat == shamanfx::CatOcean || cat == shamanfx::CatForest || cat == shamanfx::CatVoices;
        const double srN = sampleRateA.load(), barSec = 240.0 / std::max(20.0, hostBpm.load());
        slot->minLen = transition ? b->size() : (size_t) (srN * (bed ? std::max(6.0, 2 * barSec) : std::max(3.0, barSec)));
        slot->relSoft = 1.0f / ((bed ? 1.5f : transition ? 0.25f : 0.8f) * (float) srN);
        slot->loop = hold && note >= 0 && !transition;                  // held key or pad = seamless loop until released
    };
    struct Ev { int t; int kind; int note; float g; };                // kind: 0 on main, 1 on pad, 2 off, 3 preview
    std::array<Ev, 64> evs; size_t ne = 0;
    auto push = [&](Ev e) { if (ne < evs.size()) evs[ne++] = e; };
    if (previewRequest.load() && lk.owns_lock() && mainVersion >= previewWant.load()) {   // wait until the NEW sound is ready
        previewRequest = false;
        for (auto& v : voices) if (v.active && v.note == -1 && v.source < 0) v.release = true;          // the old preview stops
        push({ 0, 3, -1, 1.0f }); mainFlash = 6;
    }
    int mask = padPreviewMask.exchange(0);
    for (int p = 0; p < numPads; ++p) if (mask & (1 << p)) { push({ 0, 1, firstPadNote + p, 1.0f }); padFlash[(size_t) p] = 6; padHeldByMouse[(size_t) p] = true; }
    int rel = padReleaseMask.exchange(0);
    for (int p = 0; p < numPads; ++p) if (rel & (1 << p)) push({ 0, 2, firstPadNote + p, 0 });   // mouse up on a GUI pad
    for (const auto m : midi) {
        auto msg = m.getMessage(); int note = msg.getNoteNumber();
        const bool keysMode = apvts.getRawParameterValue("playkeys")->load() > 0.5f;
        if (msg.isNoteOn()) { float g = 0.5f + 0.5f * msg.getVelocity() / 127.0f;
            bool pad = note >= firstPadNote && note < firstPadNote + numPads;
            if (keysMode && !pad) { push({ m.samplePosition, 4, note, g }); mainFlash = 6; }       // PLAY BY KEYS: one hit, tuned to the key
            else { push({ m.samplePosition, pad ? 1 : 0, note, g }); if (pad) padFlash[(size_t) (note - firstPadNote)] = 6; else mainFlash = 6; } }
        else if (msg.isNoteOff()) push({ m.samplePosition, keysMode && !(note >= firstPadNote && note < firstPadNote + numPads) ? 5 : 2, note, 0 });
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) { for (auto& v : voices) v.release = true; for (auto& h : hitVoices) if (h.active) h.rel = 1.0f / (0.04f * (float) sampleRateA.load()); }
    }
    Buffer mb, pb[numPads], mbB, pbB[numPads], hb;
    if (lk.owns_lock()) { mb = mainBuf; mbB = mainBufB; hb = hitBuf; for (int p = 0; p < numPads; ++p) { pb[p] = padBuf[(size_t) p]; pbB[p] = padBufB[(size_t) p]; } lk.unlock(); }

    const float target = Decibels::decibelsToGain(apvts.getRawParameterValue("volume")->load());
    const float toneT = apvts.getRawParameterValue("tone")->load();
    const bool rev = apvts.getRawParameterValue("reverse")->load() > 0.5f;
    if (!shapeReady) { shape.prepare(sampleRateA.load()); shapeReady = true; }
    shape.set(shapeParams());
    const double bpmNow = hostBpm.load(), beatsPerSample = bpmNow / 60.0 / sampleRateA.load();
    float* L = buffer.getWritePointer(0); float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    const float relStep = 1.0f / (0.04f * (float) sampleRateA.load());     // 40 ms: STOP / transport stop
    const float relSoft = 1.0f / (0.25f * (float) sampleRateA.load());     // 250 ms: letting go of a pad or key fades out musically
    const double srd = sampleRateA.load();
    size_t e = 0;
    for (int i = 0, nS = buffer.getNumSamples(); i < nS; ++i) {
        while (e < ne && evs[e].t <= i) { const Ev& ev = evs[e++];
            if (ev.kind == 4) { if (hb) { HitVoice* hv = &hitVoices[0];                     // PLAY BY KEYS note on
                    for (auto& h : hitVoices) if (!h.active) { hv = &h; break; }
                    hv->buf = hb; hv->pos = 0; hv->rate = std::pow(2.0, (ev.note - rootMidi()) / 12.0) * (srd > 0 ? 1.0 : 1.0); hv->gain = ev.g; hv->env = 1; hv->rel = 0; hv->note = ev.note; hv->active = true; shape.trigger(); }
                continue; }
            if (ev.kind == 5) { for (auto& h : hitVoices) if (h.active && h.note == ev.note && h.rel == 0) h.rel = 1.0f / (0.3f * (float) srd); continue; }
            if (ev.kind == 0 || ev.kind == 3) { startVoice(i, mb, ev.g, -1, ev.note); shape.trigger(); }
            else if (ev.kind == 1) { startVoice(i, pb[ev.note - firstPadNote], ev.g, ev.note - firstPadNote, ev.note); shape.trigger(); }
            else if (hold) for (auto& v : voices) if (v.active && v.note == ev.note && !v.release) {
                if (v.played < v.minLen) v.pendingRelease = true;           // short tap: finish the minimum length first
                else { v.release = true; v.relStep = v.relSoft > 0 ? v.relSoft : relSoft; } } }
        volGain += (target - volGain) * 0.001f;
        toneS += (toneT - toneS) * 0.0015f;
        if ((i & 31) == 0) {   // TONE: 300 Hz (dark) to 18 kHz (open)
            double fc = 300.0 * std::pow(18000.0 / 300.0, (double) toneS); toneG = (float) std::tan(M_PI * std::min(fc, srd * 0.45) / srd); }
        float l = 0, r = 0;
        for (auto& v : voices) { if (!v.active) continue;
            if (v.pendingRelease && v.played >= v.minLen) { v.pendingRelease = false; v.release = true; v.relStep = v.relSoft > 0 ? v.relSoft : relSoft; }
            // v2.1.1 loop: well before the end (skipping the sound's own fade-out) blend over 0.4-2 s into the OTHER take (A <-> B),
            // entering it after its intro swell. Equal-power curve = no dip, no bump, no audible "restart".
            const size_t sz = v.buf->size(), loopXf = (size_t) jlimit(0.4 * srd, 2.0 * srd, 0.2 * (double) sz);
            const size_t loopEnd = (size_t) (0.9 * (double) sz), loopIn = std::min((size_t) (0.5 * srd), sz / 8);
            if (v.loop && !v.release && v.xf == 0 && sz > (size_t) kLoopXf * 4 && loopEnd > loopXf && v.pos + loopXf >= loopEnd) {
                Buffer next = v.buf;
                { const Buffer& a = v.source < 0 ? mb : pb[v.source]; const Buffer& bb = v.source < 0 ? mbB : pbB[v.source];
                  if (bb && a && bb->size() == a->size()) { next = v.isB ? a : bb; v.isB = !v.isB; } }
                v.old = v.buf; v.oldPos = v.pos; v.buf = next; v.pos = std::min(loopIn, next->size() / 8); v.xf = v.xfLen = (int) loopXf; v.equalPower = true; }
            if (v.pos >= v.buf->size()) { if (v.loop && !v.release) v.pos = 0; else { v.active = false; continue; } }
            const size_t rp = rev ? v.buf->size() - 1 - v.pos : v.pos;      // REVERSE: read the sound backwards
            float vl = v.buf->L[rp], vr = v.buf->R[rp];
            if (v.xf > 0) {                                           // crossfade old render -> new render
                float w = (float) v.xf / (float) v.xfLen, ol = 0, orr = 0;
                float gNew = 1 - w, gOld = w;
                if (v.equalPower) { gNew = std::sin(0.5f * MathConstants<float>::pi * (1 - w)); gOld = std::cos(0.5f * MathConstants<float>::pi * (1 - w)); }
                if (v.old && v.oldPos < v.old->size()) { size_t op = rev ? v.old->size() - 1 - v.oldPos : v.oldPos; ol = v.old->L[op]; orr = v.old->R[op]; }
                vl = vl * gNew + ol * gOld; vr = vr * gNew + orr * gOld; ++v.oldPos; if (--v.xf == 0) { v.old.reset(); v.equalPower = false; } }
            if (v.release) { v.env -= v.relStep > 0 ? v.relStep : relStep; if (v.env <= 0) { v.active = false; v.buf.reset(); v.old.reset(); continue; } }
            l += vl * v.gain * v.env; r += vr * v.gain * v.env; ++v.pos; ++v.played; }
        for (auto& h : hitVoices) { if (!h.active) continue;                       // PLAY BY KEYS voices (resampled = tuned)
            size_t k = (size_t) h.pos; if (k + 1 >= h.buf->size()) { h.active = false; h.buf.reset(); continue; }
            float fr = (float) (h.pos - (double) k), hl = h.buf->L[k] + (h.buf->L[k + 1] - h.buf->L[k]) * fr, hr = h.buf->R[k] + (h.buf->R[k + 1] - h.buf->R[k]) * fr;
            if (h.rel > 0) { h.env -= h.rel; if (h.env <= 0) { h.active = false; h.buf.reset(); continue; } }
            l += hl * h.gain * h.env * 0.8f; r += hr * h.gain * h.env * 0.8f; h.pos += h.rate; }
        // live TONE: 2-pole TPT low-pass, smooth under modulation
        auto lp = [&](float x, float* z) { float g = toneG, k = 1.414f, a1 = 1 / (1 + g * (g + k));
            float v3 = x - z[1], v1 = a1 * z[0] + g * a1 * v3, v2 = z[1] + g * v1; z[0] = 2 * v1 - z[0]; z[1] = 2 * v2 - z[1]; return v2; };
        l = lp(l, zl); r = lp(r, zr);
        shape.process(l, r, ppq0 < 0 ? -1.0 : ppq0 + i * beatsPerSample, bpmNow);    // DRIVE -> FILTER (+LFO/ENV) -> WIDTH
        l *= volGain; r *= volGain;
        auto sc = [](float x) { float a = std::abs(x); return a < 0.9f ? x : std::copysign(0.9f + 0.099f * std::tanh((a - 0.9f) / 0.099f), x); };
        L[i] = sc(l); if (R) R[i] = sc(r); else L[i] = sc(0.5f * (l + r));
    }
    lfoView = (float) shape.lfoValue(); cutoffView = (float) shape.currentCutoff();
}

File ShamanFXProcessor::renderToWavFile() {
    auto sp = currentSound(); sp.tone = apvts.getRawParameterValue("tone")->load();   // the file sounds like what you hear
    shamanfx::Gen g(48000); auto s = g.render(sp);
    if (apvts.getRawParameterValue("reverse")->load() > 0.5f) { std::reverse(s.L.begin(), s.L.end()); std::reverse(s.R.begin(), s.R.end()); }
    { shamanfx::Shape sh; sh.prepare(48000); sh.set(shapeParams()); sh.reset(); sh.trigger();     // the file = what you hear (filter, LFO, env, drive, width)
      const double bps = sp.bpm / 60.0 / 48000.0; float pk = 0;
      for (size_t i = 0; i < s.size(); ++i) { sh.process(s.L[i], s.R[i], i * bps, sp.bpm); pk = std::max(pk, std::max(std::abs(s.L[i]), std::abs(s.R[i]))); }
      if (pk > 0.98f) { float g2 = 0.98f / pk; for (size_t i = 0; i < s.size(); ++i) { s.L[i] *= g2; s.R[i] *= g2; } } }
    String name = String(shamanfx::presets()[(size_t) currentPreset()].name) + " " + keyName(sp.key) + " " + String(roundToInt(sp.bpm)) + "bpm " + String(sp.lengthBars) + (sp.lengthBars == 1 ? " bar" : " bars");
    name = File::createLegalFileName("SHAMAN FX - " + name + ".wav");
    auto dir = File::getSpecialLocation(File::tempDirectory).getChildFile("SHAMAN FX"); dir.createDirectory();
    auto f = dir.getChildFile(name); f.deleteFile();
    AudioBuffer<float> b(2, (int) s.size()); b.copyFrom(0, 0, s.L.data(), (int) s.size()); b.copyFrom(1, 0, s.R.data(), (int) s.size());
    WavAudioFormat wav;
    if (auto out = std::unique_ptr<FileOutputStream>(f.createOutputStream()))
    {   // ACID chunk: tells Ableton the exact tempo and length in beats, so the clip lands as N bars at the song tempo
        StringPairArray meta;
        meta.set(WavAudioFormat::acidOneShot, "0"); meta.set(WavAudioFormat::acidRootSet, "0"); meta.set(WavAudioFormat::acidStretch, "1");
        meta.set(WavAudioFormat::acidDiskBased, "0"); meta.set(WavAudioFormat::acidizerFlag, "1");
        meta.set(WavAudioFormat::acidBeats, String(sp.lengthBars * 4)); meta.set(WavAudioFormat::acidNumerator, "4"); meta.set(WavAudioFormat::acidDenominator, "4");
        meta.set(WavAudioFormat::acidTempo, String(sp.bpm, 3));
        if (auto w = std::unique_ptr<AudioFormatWriter>(wav.createWriterFor(out.get(), 48000, 2, 24, meta, 0))) { out.release(); w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples()); }
    }
    return f;
}

int ShamanFXProcessor::rootMidi() const {
    return 60 + (int) apvts.getRawParameterValue("key")->load();
}
File ShamanFXProcessor::exportMidi() {       // the current pattern as a MIDI clip: tempo, notes in the key, N bars
    std::vector<shamanfx::Gen::NoteOut> notes; { std::lock_guard<std::mutex> l(bufLock); notes = patternNotes; }
    if (notes.empty()) return {};
    auto sp = currentSound(); const double bpm = sp.bpm, ppq = 960;
    MidiMessageSequence seq;
    seq.addEvent(MidiMessage::tempoMetaEvent((int) std::lround(60000000.0 / bpm)), 0);
    seq.addEvent(MidiMessage::timeSignatureMetaEvent(4, 4), 0);
    seq.addEvent(MidiMessage::textMetaEvent(3, shamanfx::presets()[(size_t) currentPreset()].name), 0);
    for (auto& n : notes) { int nn = jlimit(0, 127, rootMidi() + (int) std::lround(n.semis)); double t0 = n.t * bpm / 60.0 * ppq, t1 = (n.t + std::max(0.03, n.len)) * bpm / 60.0 * ppq;
        seq.addEvent(MidiMessage::noteOn(1, nn, jlimit(1.0f, 127.0f, n.vel * 110.0f) / 127.0f), t0); seq.addEvent(MidiMessage::noteOff(1, nn), t1); }
    seq.addEvent(MidiMessage::endOfTrack(), sp.lengthBars * 4 * ppq);
    seq.updateMatchedPairs(); seq.sort();
    MidiFile mf; mf.setTicksPerQuarterNote((int) ppq); mf.addTrack(seq);
    String name = File::createLegalFileName("SHAMAN FX - " + String(shamanfx::presets()[(size_t) currentPreset()].name) + " " + keyName(sp.key) + " " + String(sp.lengthBars) + " bars.mid");
    auto dir = File::getSpecialLocation(File::tempDirectory).getChildFile("SHAMAN FX"); dir.createDirectory();
    auto f = dir.getChildFile(name); f.deleteFile();
    if (auto out = std::unique_ptr<FileOutputStream>(f.createOutputStream())) { mf.writeTo(*out); out->flush(); }
    return f;
}
void ShamanFXProcessor::toggleFavourite(int p) { if (!favourites.erase(p)) favourites.insert(p); saveGlobalLists(); }
void ShamanFXProcessor::toggleHidden(int p) { if (!hidden.erase(p)) hidden.insert(p); saveGlobalLists(); }
void ShamanFXProcessor::toggleDisliked(int p) { if (!disliked.erase(p)) { disliked.insert(p); favourites.erase(p); } saveGlobalLists(); }
void ShamanFXProcessor::toggleLiked(int p) { if (!favourites.erase(p)) { favourites.insert(p); disliked.erase(p); } saveGlobalLists(); }
juce::File ShamanFXProcessor::exportRatings() {   // a plain text file on the Desktop that Yaniv sends to Boni
    juce::File f = juce::File::getSpecialLocation(juce::File::userDesktopDirectory).getChildFile("SHAMAN FX ratings.txt");
    juce::String t; t << "SHAMAN FX " << JucePlugin_VersionString << " ratings  " << juce::Time::getCurrentTime().toString(true, true) << "\n";
    auto line = [&](const char* tag, int i) { const auto& pr = shamanfx::presets()[(size_t) i];
        t << tag << "\t" << i << "\t" << shamanfx::categoryName(pr.category) << "\t" << pr.name << "\n"; };
    for (int i : favourites) line("LIKE", i);
    for (int i : disliked) line("DISLIKE", i);
    for (int i : hidden) line("HIDDEN", i);
    f.replaceWithText(t); return f;
}
static String setToString(const std::set<int>& s) { StringArray a; for (int i : s) a.add(String(i)); return a.joinIntoString(","); }
static std::set<int> stringToSet(const String& t) { std::set<int> s; for (auto& x : StringArray::fromTokens(t, ",", "")) if (x.isNotEmpty()) s.insert(x.getIntValue()); return s; }
void ShamanFXProcessor::saveGlobalLists() {   // favourites and hidden follow you into every project
    globalProps->setValue("favourites", setToString(favourites)); globalProps->setValue("hidden", setToString(hidden));
    globalProps->setValue("disliked", setToString(disliked)); globalProps->saveIfNeeded();
}
void ShamanFXProcessor::loadGlobalLists() { favourites = stringToSet(globalProps->getValue("favourites")); hidden = stringToSet(globalProps->getValue("hidden")); disliked = stringToSet(globalProps->getValue("disliked")); }

void ShamanFXProcessor::getStateInformation(MemoryBlock& dest) {
    auto st = apvts.copyState(); StringArray pd; for (int p : pads) pd.add(String(p));
    st.setProperty("pads", pd.joinIntoString(","), nullptr); st.setProperty("version", JucePlugin_VersionString, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary(*xml, dest);
}
void ShamanFXProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size)) if (xml->hasTagName(apvts.state.getType())) {
        loadingState = true;
        auto st = ValueTree::fromXml(*xml); apvts.replaceState(st);
        auto pd = StringArray::fromTokens(st.getProperty("pads").toString(), ",", "");
        for (int p = 0; p < numPads && p < pd.size(); ++p) pads[(size_t) p] = jlimit(0, shamanfx::numPresets() - 1, pd[p].getIntValue());
        appliedPreset = currentPreset();   // keep the user's tweaks: don't reload the preset over them
        loadingState = false; requestRender();
    }
}
AudioProcessorEditor* ShamanFXProcessor::createEditor() { return new ShamanFXEditor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ShamanFXProcessor(); }
