#include "PluginProcessor.h"
#include "../core/Loop.h"
#include "../core/VoiceChain.h"
#include "../core/FxRack.h"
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
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "playkeys", 3 }, "Play By Keys", true));   // v2.9: on by default (the KEYS / filter envelope work right away)
    // v2.8: PLAY BY KEYS is a real instrument - amp envelope, voice mode, glide
    auto secs = AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return v < 1 ? String(roundToInt(v * 1000)) + " ms" : String(v, 2) + " s"; });
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "katk", 4 }, "Keys Attack", NormalisableRange<float>(0.001f, 2.0f, 0.0f, 0.3f), 0.01f, secs));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "kdec", 4 }, "Keys Decay", NormalisableRange<float>(0.01f, 4.0f, 0.0f, 0.35f), 0.4f, secs));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "ksus", 4 }, "Keys Sustain", NormalisableRange<float>(0, 1), 1.0f, pct));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "krel", 4 }, "Keys Release", NormalisableRange<float>(0.01f, 4.0f, 0.0f, 0.35f), 0.4f, secs));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "loop", 4 }, "Loop", false));      // v2.8: seamless loops (hold + DRAG WAV)
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "keymode", 4 }, "Keys Mode", StringArray { "POLY", "MONO", "LEGATO" }, 0));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "glide", 4 }, "Glide", NormalisableRange<float>(0.0f, 1.0f, 0.0f, 0.5f), 0.08f, secs));
    // v2.9: filter envelope (with ATTACK), keytracking, velocity (the filter and envelope now run per note)
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "fatk", 5 }, "Filter Env Attack", NormalisableRange<float>(0.0005f, 4.0f, 0.0f, 0.3f), 0.005f, secs));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "fsus", 5 }, "Filter Env Sustain", NormalisableRange<float>(0, 1), 0.0f, pct));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "frel", 5 }, "Filter Env Release", NormalisableRange<float>(0.01f, 4.0f, 0.0f, 0.35f), 0.4f, secs));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "fkey", 5 }, "Filter Keytrack", NormalisableRange<float>(0, 1), 0.5f, pct));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "fvel", 5 }, "Velocity To Filter", NormalisableRange<float>(0, 1), 0.5f, pct));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "velamp", 5 }, "Velocity To Volume", NormalisableRange<float>(0, 24), 6.02f,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String(v, 1) + " dB"; })));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "bend", 5 }, "Pitch Bend Range", NormalisableRange<float>(0, 24, 1), 2.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String(roundToInt(v)) + " st"; })));

    // 2.11 live FX rack - all real time, smooth to automate (nothing re-renders). All OFF by default = the sound as before.
    StringArray syncs; for (int k = 0; k < 8; ++k) syncs.add(shamanfx::syncName(k));
    auto fxPct = [&](const char* id, const char* name, float def) { p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { id, 6 }, name, NormalisableRange<float>(0, 1), def, pct)); };
    auto fxOn = [&](const char* id, const char* name) { p.push_back(std::make_unique<AudioParameterBool>(ParameterID { id, 6 }, name, false)); };
    fxOn("fxdrv_on", "FX Drive On"); p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "fxdrv_type", 6 }, "FX Drive Type", StringArray { "TAPE", "FOLD", "CRUSH" }, 0));
    fxPct("fxdrv_amt", "FX Drive Amount", 0.35f); fxPct("fxdrv_tone", "FX Drive Tone", 1.0f); fxPct("fxdrv_mix", "FX Drive Mix", 1.0f);
    fxOn("fxpha_on", "FX Phaser On"); p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "fxpha_rate", 6 }, "FX Phaser Rate", syncs, 6));
    fxPct("fxpha_depth", "FX Phaser Depth", 0.7f); fxPct("fxpha_fb", "FX Phaser Feedback", 0.4f); fxPct("fxpha_mix", "FX Phaser Mix", 0.6f);
    fxOn("fxdly_on", "FX Delay On"); p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "fxdly_time", 6 }, "FX Delay Time", syncs, 2));
    fxPct("fxdly_fb", "FX Delay Feedback", 0.45f); fxPct("fxdly_tone", "FX Delay Tone", 0.35f); fxPct("fxdly_mix", "FX Delay Mix", 0.3f);
    fxOn("fxrev_on", "FX Reverb On"); fxPct("fxrev_size", "FX Reverb Size", 0.6f); fxPct("fxrev_damp", "FX Reverb Damp", 0.4f); fxPct("fxrev_mix", "FX Reverb Mix", 0.25f);
    fxOn("fxrev_freeze", "FX Reverb Freeze");
    fxOn("fxduck_on", "FX Duck On"); fxPct("fxduck_depth", "FX Duck Depth", 0.6f); fxPct("fxduck_rel", "FX Duck Release", 0.5f);
    // 2.12 (version 7, appended): MOTION LFO destinations / feel / trigger / smooth / rise, FX upgrades, RISE (accelerating glitch riser)
    auto v7pct = [&](const char* id, const char* name, float def) { p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { id, 7 }, name, NormalisableRange<float>(0, 1), def, pct)); };
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "lfodest", 7 }, "LFO Destination", StringArray { "CUTOFF", "VOLUME", "PAN", "CUTOFF + PAN" }, 0));
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "lfofeel", 7 }, "LFO Feel", StringArray { "STRAIGHT", "DOTTED", "TRIPLET" }, 0));
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "lfotrig", 7 }, "LFO Trigger", StringArray { "SYNC", "NOTE" }, 0));
    v7pct("lfosmooth", "LFO Smooth", 0.0f);
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "lforise", 7 }, "LFO Rise", NormalisableRange<float>(0, 1), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return v < 0.005f ? String("off") : String(v * 16.0f, 1) + " beats"; })));
    v7pct("fxdly_duck", "FX Delay Duck", 0.0f);
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "fxrev_pre", 7 }, "FX Reverb Pre-Delay", NormalisableRange<float>(0, 250, 0, 0.6f), 20.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String(roundToInt(v)) + " ms"; })));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "fxrev_lowcut", 7 }, "FX Reverb Low Cut", NormalisableRange<float>(20, 1000, 0, 0.4f), 200.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String(roundToInt(v)) + " Hz"; })));
    v7pct("fxpha_center", "FX Phaser Center", 0.5f);
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "fxrise_on", 7 }, "FX Rise Go", false));
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "fxrise_len", 7 }, "FX Rise Length", StringArray { "2 bars", "4 bars", "8 bars", "16 bars" }, 2));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "fxrise_pitch", 7 }, "FX Rise Pitch", NormalisableRange<float>(0, 24, 1), 12.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return "+" + String(roundToInt(v)) + " st"; })));
    // 2.13 (version 8, appended): DUCK from the sidechain, 8 MACROS (MiniLab mkII knobs 2-8 and 10). A macro at 0 changes nothing.
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "fxduck_sc", 8 }, "FX Duck Sidechain", false));
    static const char* macroNames[8] = { "Macro 1 Filter", "Macro 2 Resonance", "Macro 3 Motion", "Macro 4 Drive", "Macro 5 Space", "Macro 6 Delay Throw", "Macro 7 Width", "Macro 8 Phaser" };
    for (int m = 0; m < 8; ++m) p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "macro" + String(m + 1), 8 }, macroNames[m], NormalisableRange<float>(0, 1), 0.0f, pct));
    // 2.14 (version 9, appended): the rebuilt RISE - BUILD (filter sweep, level, noise, space), STUTTER (how much of the glitch), GAP before the drop
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "fxrise_build", 9 }, "FX Rise Build", NormalisableRange<float>(0, 1), 0.7f, pct));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "fxrise_stut", 9 }, "FX Rise Stutter", NormalisableRange<float>(0, 1), 0.6f, pct));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "fxrise_gap", 9 }, "FX Rise Gap", true));
    // 2.14 (version 10, appended): START / END markers on the waveform, like a sampler - the part of the sound that plays (0..1 of its length)
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "sstart", 10 }, "Sound Start", NormalisableRange<float>(0, 1), 0.0f, pct));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "send", 10 }, "Sound End", NormalisableRange<float>(0, 1), 1.0f, pct));
    // 2.15 (version 11, appended): HIT - any sound as a short one-shot: its first event, this long, with its own natural tail
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "hit", 11 }, "Hit", StringArray { "HIT OFF", "HIT 1/16", "HIT 1/8", "HIT 1/4", "HIT 1/2 beat", "HIT 1 beat", "HIT 2 beats" }, 0));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "padkeys", 12 }, "Pads On Keys C1-G1", true));
    // 2.18 (version 13, appended): envelope curves - drag the middle of a segment on the graph. 0 = the classic shapes
    for (auto [id, nm] : { std::pair<const char*, const char*> { "kcatk", "Amp Attack Curve" }, { "kcdec", "Amp Decay Curve" }, { "kcrel", "Amp Release Curve" },
                          { "fcatk", "Filter Attack Curve" }, { "fcdec", "Filter Decay Curve" }, { "fcrel", "Filter Release Curve" } })
        p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { id, 13 }, nm, NormalisableRange<float>(-1, 1), 0.0f, pct));   // 2.16: off = notes 36-43 play the sound like every other key
    return { p.begin(), p.end() };
}

shamanfx::ShapeParams ShamanFXProcessor::shapeParams() const {
    auto v = [this](const char* id) { return (double) apvts.getRawParameterValue(id)->load(); };
    shamanfx::ShapeParams s; s.type = (int) v("ftype"); s.cutoff = v("cutoff"); s.res = v("res"); s.drive = v("drive");
    s.lfoRate = (int) v("lforate"); s.lfoShape = (int) v("lfoshape"); s.lfoDepth = v("lfodepth"); s.envAmt = v("envamt"); s.envDecay = v("envdecay");
    s.width = v("width"); s.voiceMode = true;
    s.lfoDest = (int) v("lfodest"); s.lfoFeel = (int) v("lfofeel"); s.lfoTrig = (int) v("lfotrig"); s.lfoSmooth = v("lfosmooth"); s.lfoRise = v("lforise");   // 2.12
    // 2.13 MACROS (each adds on top of its knobs; 0 = nothing changes)
    const double m3 = v("macro3"), m7 = v("macro7");
    if (m3 > 0) s.lfoDepth = std::min(1.0, s.lfoDepth + 0.7 * m3);                                  // MOTION
    if (m7 > 0) s.width = std::min(2.0, s.width + m7);                                              // WIDTH
    return s;
}
shamanfx::VoiceChainParams ShamanFXProcessor::chainParams() const {   // v2.9: the per-voice synth chain (same knobs as SHAPE + filter envelope)
    auto v = [this](const char* id) { return (double) apvts.getRawParameterValue(id)->load(); };
    shamanfx::VoiceChainParams c; c.type = (int) v("ftype"); c.cutoff = v("cutoff"); c.res = v("res"); c.drive = v("drive"); c.envAmt = v("envamt");
    c.fA = v("fatk"); c.fD = v("envdecay"); c.fS = v("fsus"); c.fR = v("frel"); c.keytrack = v("fkey"); c.velFilt = v("fvel");
    c.cA = v("fcatk"); c.cD = v("fcdec"); c.cR = v("fcrel");   // 2.18
    // 2.13 MACROS: 1 FILTER opens the filter up to 4.5 octaves, 2 RESONANCE adds resonance and filter-envelope amount
    const double m1 = v("macro1"), m2 = v("macro2");
    if (m1 > 0) c.cutoff = std::clamp(c.cutoff * std::pow(2.0, 4.5 * m1), 20.0, 20000.0);
    if (m2 > 0) { c.res = std::min(1.0, c.res + 0.6 * m2); c.envAmt = std::clamp(c.envAmt + 0.5 * m2, -1.0, 1.0); }
    return c;
}

ShamanFXProcessor::ShamanFXProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", AudioChannelSet::stereo(), true)
                                      .withInput("Sidechain", AudioChannelSet::stereo(), false)),   // 2.13: the kick for DUCK (off until routed)
      apvts(*this, nullptr, "PARAMS", createLayout()), Thread("SHAMAN FX render") {
    noteStartPpq.fill(-1.0); for (auto& m : macroCc) m.store(-1.0f); scLevel.assign(8192, 0.0f); startTimerHz(30);
    // v2.2: Yaniv's field recordings (embedded) -> the engine's sample registry
    for (int id = 0; id < shamanfx::NumSamples; ++id) { int size = 0;
        if (auto* d = BinaryData::getNamedResource((juce::String(shamanfx::sampleInfo(id).file) + "_s16").toRawUTF8(), size)) shamanfx::registerSample(id, d, (size_t) size); }
    auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t)i].name == n) return i; return 0; };
    pads = { find("Bubbles Goa"), find("Lasers Deep"), find("Alien Talk Twisted"), find("Acid Squiggle Goa"),
             find("UFO Floating"), find("Chirps Oriental"), find("Noise Riser 8 Bars"), find("Boom Impact Big") };
    for (auto* id : { "preset", "key", "scale", "psych", "tone", "space", "length", "sub", "variation", "octave", "patternvar", "soundvar", "playkeys", "loop", "sstart", "send", "hit" }) apvts.addParameterListener(id, this);
    PropertiesFile::Options o; o.applicationName = "SHAMAN FX"; o.filenameSuffix = ".settings"; o.folderName = "SHAMAN APE";
    o.osxLibrarySubFolder = "Application Support"; globalProps = std::make_unique<PropertiesFile>(o);
    loadGlobalLists();
    selectPreset(0);
    startThread(Thread::Priority::low);
}
ShamanFXProcessor::~ShamanFXProcessor() { stopTimer(); signalThreadShouldExit(); keyPool->removeAllJobs(true, 4000); stopThread(3000); drainRetired(); }

bool ShamanFXProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    auto o = l.getMainOutputChannelSet(); if (!(o == AudioChannelSet::stereo() || o == AudioChannelSet::mono())) return false;
    if (l.inputBuses.size() > 0) { const auto in = l.getChannelSet(true, 0); if (!(in.isDisabled() || in == AudioChannelSet::stereo() || in == AudioChannelSet::mono())) return false; }   // 2.13 sidechain
    return true;
}
void ShamanFXProcessor::prepareToPlay(double sr, int block) { if ((size_t) block * 2 > scLevel.size()) scLevel.assign((size_t) block * 2, 0.0f); if (sr != sampleRateA.load()) { sampleRateA = sr; requestRender(); } shape.prepare(sr); shapeReady = true; fx.prepare(sr); fxReady = true; liveTone.prepare(sr); }
shamanfx::FxParams ShamanFXProcessor::fxParams() const {
    auto v = [this](const char* id) { return (double) apvts.getRawParameterValue(id)->load(); }; auto on = [&](const char* id) { return v(id) > 0.5; };
    shamanfx::FxParams f; f.drvOn = on("fxdrv_on"); f.drvType = (int) v("fxdrv_type"); f.drvAmt = v("fxdrv_amt"); f.drvTone = v("fxdrv_tone"); f.drvMix = v("fxdrv_mix");
    f.phaOn = on("fxpha_on"); f.phaRate = (int) v("fxpha_rate"); f.phaDepth = v("fxpha_depth"); f.phaFb = v("fxpha_fb"); f.phaMix = v("fxpha_mix");
    f.dlyOn = on("fxdly_on"); f.dlyTime = (int) v("fxdly_time"); f.dlyFb = v("fxdly_fb"); f.dlyTone = v("fxdly_tone"); f.dlyMix = v("fxdly_mix");
    f.revOn = on("fxrev_on"); f.revSize = v("fxrev_size"); f.revDamp = v("fxrev_damp"); f.revMix = v("fxrev_mix"); f.revFreeze = on("fxrev_freeze");
    f.duckOn = on("fxduck_on"); f.duckDepth = v("fxduck_depth"); f.duckRel = v("fxduck_rel");
    f.dlyDuck = v("fxdly_duck"); f.revPre = v("fxrev_pre"); f.revLowCut = v("fxrev_lowcut"); f.phaCenter = v("fxpha_center");   // 2.12
    static const int riseBars[] = { 2, 4, 8, 16 }; f.riseBars = riseBars[jlimit(0, 3, (int) v("fxrise_len"))]; f.risePitch = v("fxrise_pitch");
    f.riseBuild = v("fxrise_build"); f.riseStut = v("fxrise_stut"); f.riseGap = on("fxrise_gap");                               // 2.14
    f.duckSc = on("fxduck_sc");                                                                                                  // 2.13
    // 2.13 MACROS: a macro turned up switches its effect on if it was off (from its own knobs' settings) and pushes it further
    const double m4 = v("macro4"), m5 = v("macro5"), m6 = v("macro6"), m8 = v("macro8");
    if (m4 > 0) { if (!f.drvOn) { f.drvOn = true; f.drvAmt = 0.6 * m4; f.drvMix = std::min(1.0, 2.0 * m4); } else f.drvAmt = std::min(1.0, f.drvAmt + 0.5 * m4); }   // DRIVE
    if (m5 > 0) { if (!f.revOn) { f.revOn = true; f.revMix = 0.6 * m5; } else f.revMix = std::min(1.0, f.revMix + 0.5 * m5); f.revSize = std::min(1.0, f.revSize + 0.3 * m5); }   // SPACE
    if (m6 > 0) { if (!f.dlyOn) { f.dlyOn = true; f.dlyMix = 0.6 * m6; } else f.dlyMix = std::min(1.0, f.dlyMix + 0.5 * m6); f.dlyFb = std::min(0.9, f.dlyFb + 0.35 * m6); }   // DELAY THROW
    if (m8 > 0) { if (!f.phaOn) { f.phaOn = true; f.phaMix = 0.7 * m8; } else f.phaMix = std::min(1.0, f.phaMix + 0.5 * m8); f.phaDepth = std::min(1.0, f.phaDepth + 0.3 * m8); }   // PHASER
    return f;
}

int ShamanFXProcessor::currentPreset() const { return (int) apvts.getRawParameterValue("preset")->load(); }

shamanfx::SoundParams ShamanFXProcessor::currentSound() const {
    auto v = [this](const char* id) { return apvts.getRawParameterValue(id)->load(); };
    shamanfx::SoundParams sp = shamanfx::presets()[(size_t) jlimit(0, shamanfx::numPresets() - 1, currentPreset())].sp;
    sp.key = (int) v("key"); sp.scale = (int) v("scale"); sp.psych = v("psych"); sp.space = v("space");   // sp.tone = the preset's own (2.12)
    sp.lengthBars = kLengths[jlimit(0, 4, (int) v("length"))]; sp.sub = v("sub") > 0.5f; sp.seed += (unsigned) v("variation") * 7919u;
    sp.bpm = hostBpm.load();   // 2.12: rendered with the preset's TONE (= the dragged WAV); the TONE knob acts live, relative to it (core/Tone.h)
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
    index = jlimit(0, shamanfx::numPresets() - 1, index); mySoundName.clear();
    const auto& sp = shamanfx::presets()[(size_t) index].sp;
    appliedPreset = index;
    auto set = [this](const char* id, float plain) { if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(plain)); };
    set("preset", (float) index); set("scale", (float) sp.scale); set("psych", (float) sp.psych); set("tone", (float) sp.tone);
    set("space", (float) sp.space); set("sub", sp.sub ? 1.0f : 0.0f); set("variation", 0); set("patternvar", 0); set("soundvar", 0);
    // v2.8: every preset starts clean - SHAPE back to the sound as it was designed (filter open, no drive / LFO / envelope, normal width,
    // not reversed), OCTAVE back to 0. The filter TYPE waits ready for what suits the sound: LADDER 303 for acid lines, LP 24 for
    // basses, pads and drones, HP for risers, LP 12 for everything else.
    {   const int fam = sp.family, c = shamanfx::presets()[(size_t) index].category;
        int ft = shamanfx::FiltLP12;
        if (fam == shamanfx::AcidSquiggle || fam == shamanfx::AcidArp || fam == shamanfx::PcAcidRun || fam == shamanfx::AcidRiser) ft = shamanfx::FiltLadder;
        else if (c == shamanfx::CatRisers) ft = shamanfx::FiltHP;
        else if (c == shamanfx::CatAtmos || c == shamanfx::CatDark || c == shamanfx::CatPads || c == shamanfx::CatAtmosBG) ft = shamanfx::FiltLP24;
        set("ftype", (float) ft); set("cutoff", ft == shamanfx::FiltHP ? 40.0f : 16000.0f);   // 2.10.1: a high-pass starts all the way DOWN (= open). It sat at 16 kHz and cut the risers to a whisper
        // 2.12: these resets had slipped into the comment above in 2.11 - RES / DRIVE / LFO stayed from the previous preset (measured: resonance whistle, drive grit)
        set("res", 0); set("drive", 0); set("lforate", 4); set("lfoshape", 0); set("lfodepth", 0);
        set("envamt", 0); set("envdecay", 0.4f); set("width", 1); set("reverse", 0); set("octave", 2);
        set("lfodest", 0); set("lfofeel", 0); set("lfotrig", 0); set("lfosmooth", 0); set("lforise", 0);   // 2.12
        set("fatk", 0.005f); set("fsus", 0); set("frel", 0.4f);
        // 2.9.1: the VOICE panel fits the sound (Yaniv: "it stays the same between presets - I have to change it by hand").
        // One template per kind of sound: amp envelope, voice mode + glide, filter-envelope shape (its AMOUNT stays 0 = the sound as designed;
        // turn AMOUNT up and the shape is already right), keytrack.
        struct V { float a, d, s, r; int mode; float glide, fa, fd, fs, fr, key; };
        V t { 0.005f, 0.5f, 1.0f, 0.5f, 0, 0.08f, 0.005f, 0.4f, 0.0f, 0.4f, 0.5f };                          // default: clean, quick
        const bool acid = ft == shamanfx::FiltLadder;
        if (acid) t = { 0.003f, 0.3f, 1.0f, 0.2f, 2, 0.07f, 0.002f, 0.22f, 0.1f, 0.15f, 0.3f };                    // acid: LEGATO 303 slides, snappy filter
        else switch (c) {
            case shamanfx::CatAtmos: case shamanfx::CatRain: case shamanfx::CatOcean: case shamanfx::CatForest: case shamanfx::CatVoices:
            case shamanfx::CatDark: case shamanfx::CatHorror: case shamanfx::CatPads: case shamanfx::CatAtmosBG:
                t = { 0.35f, 1.5f, 1.0f, 1.8f, 0, 0.15f, 0.6f, 2.0f, 0.5f, 1.8f, 0.4f }; break;                     // beds & pads: soft in, long tail
            case shamanfx::CatInstruments: case shamanfx::CatIndia: case shamanfx::CatTribal: case shamanfx::CatPerc:
            case shamanfx::CatHats: case shamanfx::CatShakers: case shamanfx::CatClaps: case shamanfx::CatPerc2:
                t = { 0.002f, 0.6f, 1.0f, 0.6f, 0, 0.05f, 0.002f, 0.35f, 0.0f, 0.4f, 0.6f }; break;                    // played instruments / perc: sharp hit
            case shamanfx::CatArps: case shamanfx::CatClassics:
                t = { 0.003f, 0.4f, 1.0f, 0.35f, 0, 0.06f, 0.003f, 0.3f, 0.05f, 0.3f, 0.5f }; break;                   // arps & stabs: tight
            case shamanfx::CatRisers: case shamanfx::CatDowns: case shamanfx::CatImpacts: case shamanfx::CatZaps:
                t = { 0.001f, 1.0f, 1.0f, 0.3f, 0, 0.08f, 0.01f, 1.5f, 0.0f, 0.5f, 0.3f }; break;                      // transitions: as rendered
            case shamanfx::CatJungle: case shamanfx::CatAnimals: case shamanfx::CatAnimals2:
                t = { 0.008f, 0.8f, 1.0f, 0.8f, 0, 0.1f, 0.01f, 0.6f, 0.2f, 0.6f, 0.4f }; break;
            case shamanfx::CatSciFi: case shamanfx::CatMachines: case shamanfx::CatEarCandy:
                t = { 0.01f, 0.6f, 1.0f, 0.7f, 0, 0.12f, 0.01f, 0.8f, 0.2f, 0.7f, 0.5f }; break;
            default: break; }
        // 2.14.3: an acid / arp line is one voice, like a 303 - each note cuts the one before and overlapping notes slide (LEGATO).
        // In POLY every note rang on under the next one and the roll fell apart when it came from DRAG MIDI.
        if (shamanfx::presets()[(size_t) index].category == shamanfx::CatArps || String(shamanfx::presets()[(size_t) index].name).containsIgnoreCase("acid")) t.mode = 2;
        set("katk", t.a); set("kdec", t.d); set("ksus", t.s); set("krel", t.r); set("keymode", (float) t.mode); set("glide", t.glide);
        set("fatk", t.fa); set("envdecay", t.fd); set("fsus", t.fs); set("frel", t.fr); set("fkey", t.key); }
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

// 2.14 START / END: keep [start, end) of a buffer - a short fade on each cut edge. pad = keep the length (silence after the part), so a
// sound stays N bars long and a LOOP stays on the grid. Untouched (bit-exact) when the markers are at 0 and 1.
void ShamanFXProcessor::cropSound(shamanfx::Stereo& s, size_t lenN, double st, double en, bool pad, double sr) {
    const size_t n = s.size(); if (n == 0 || (st <= 0.0 && en >= 1.0)) return;
    const size_t i0 = std::min(n, (size_t) std::llround(std::clamp(st, 0.0, 1.0) * (double) lenN));
    const size_t i1 = en >= 1.0 ? n : std::min(n, (size_t) std::llround(std::clamp(en, 0.0, 1.0) * (double) lenN));
    shamanfx::Stereo o; if (i1 > i0) { o.L.assign(s.L.begin() + (long) i0, s.L.begin() + (long) i1); o.R.assign(s.R.begin() + (long) i0, s.R.begin() + (long) i1); }
    const size_t m = o.size(), fi = i0 > 0 ? std::min(m / 2, (size_t) (0.003 * sr)) : 0, fo = en < 1.0 ? std::min(m / 2, (size_t) (0.012 * sr)) : 0;
    for (size_t i = 0; i < fi; ++i) { const float w = (float) i / (float) fi; o.L[i] *= w; o.R[i] *= w; }
    for (size_t i = 0; i < fo; ++i) { const float w = (float) i / (float) fo; o.L[m - 1 - i] *= w; o.R[m - 1 - i] *= w; }
    if (pad) { o.L.resize(n, 0.0f); o.R.resize(n, 0.0f); }
    s = std::move(o); }
std::pair<double, double> ShamanFXProcessor::cropMarks() const {
    const double a = apvts.getRawParameterValue("sstart")->load(), b = apvts.getRawParameterValue("send")->load();
    return { std::min(a, b - 0.01), std::max(b, a + 0.01) }; }

void ShamanFXProcessor::run() {
    while (!threadShouldExit()) {
        wait(100);
        int want = renderVersion.load(); if (want == renderedVersion) continue;
        wait(12);                                                      // let a knob turn settle for a moment
        want = renderVersion.load(); renderedVersion = want; rendering = true;
        shamanfx::Gen g(sampleRateA.load());
        const auto cs = currentSound(); const bool lp = loopWanted(currentPreset()); double loopStart = 0;
        auto main = std::make_shared<shamanfx::Stereo>(lp ? shamanfx::renderLoop(g, cs, &loopStart) : g.render(cs)); hasPattern = g.patternUsed();
        auto notes = g.notes();
        if (const double hs = hitSec(); hs > 0) { auto h = std::make_shared<shamanfx::Stereo>(*main); makeHit(*h, hs, sampleRateA.load()); main = h; notes.clear(); }   // 2.15 HIT
        auto view = main;                                                           // 2.14: the waveform shows the whole sound; START / END mark the part that plays
        { const auto [st, en] = cropMarks(); if (st > 0.0 || en < 1.0) { const size_t n0 = main->size(); auto c = std::make_shared<shamanfx::Stereo>(*main); cropSound(*c, n0, st, en, true, sampleRateA.load()); main = c; } }
        if (lp) { std::vector<shamanfx::Gen::NoteOut> in; const double len = cs.lengthBars * 240.0 / cs.bpm;   // the loop's own notes, from bar 0
            for (auto n : notes) if (n.t >= loopStart - 1e-6 && n.t < loopStart + len - 1e-6) { n.t -= loopStart; n.len = std::min(n.len, len - n.t); in.push_back(n); }
            notes = in; }
        { const auto [st, en] = cropMarks(); if (st > 0.0 || en < 1.0) { const double len = cs.lengthBars * 240.0 / cs.bpm; std::vector<shamanfx::Gen::NoteOut> in;   // DRAG MIDI: the notes inside the part
            for (auto n : notes) if (n.t >= st * len - 1e-6 && n.t < en * len - 1e-6) { n.t -= st * len; n.len = std::min(n.len, en * len - st * len - n.t); in.push_back(n); } notes = in; } }
        { std::lock_guard<std::mutex> l(bufLock); mainBuf = main; mainView = view; patternNotes = notes; hasNotes = !notes.empty(); mainVersion = want; }
        if (apvts.getRawParameterValue("playkeys")->load() > 0.5f) renderKeyBank(g, want);
        for (int p = 0; p < numPads && !threadShouldExit(); ++p) {
            if (renderVersion.load() != want) break;                 // settings changed again: start over
            auto b = std::make_shared<shamanfx::Stereo>(loopWanted(pads[(size_t) p]) ? shamanfx::renderLoop(g, padSound(p)) : g.render(padSound(p)));
            std::lock_guard<std::mutex> l(bufLock); padBuf[(size_t) p] = b; padVersion[(size_t) p] = want;
        }
        // second takes (B) for smooth, non-repeating loops when a pad or key is held
        if (renderVersion.load() == want && !threadShouldExit() && apvts.getRawParameterValue("loop")->load() < 0.5f) {   // (LOOP on: the buffers loop by themselves)
            auto spB = currentSound(); spB.seed += 7919;
            auto mB = std::make_shared<shamanfx::Stereo>(g.render(spB));
            if (const double hs = hitSec(); hs > 0) makeHit(*mB, hs, sampleRateA.load());
            { const auto [st, en] = cropMarks(); cropSound(*mB, mB->size(), st, en, true, sampleRateA.load()); }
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

// v2.8 PLAY BY KEYS: every key is rendered by the engine at its real pitch (the same length and character - not the root sped up or
// slowed down). Root first, then outwards +-1, +-2 ... +-24 semitones (~30 ms each), so nearby keys are ready almost at once; until a
// key is ready the nearest rendered one stands in.
ShamanFXProcessor::KeyBuf ShamanFXProcessor::makeKeyNote(shamanfx::Stereo&& h, int note, double sr, double barSec, bool oneShot, bool whole, size_t soundLen) {
    size_t a = 0, b = h.size(); const float th = 0.003f;
    // the quiet start is cut only for hits (so they speak at once); a whole transition (riser / downlifter) keeps it - its quiet opening IS
    // the sound, and cutting it shifted the whole riser earlier, so a 16-bar riser from DRAG MIDI ended ~2.5 bars before the clip (2.14.2)
    if (!whole) while (a < b && std::abs(h.L[a]) < th && std::abs(h.R[a]) < th) ++a;
    while (b > a && std::abs(h.L[b - 1]) < th * 0.3f && std::abs(h.R[b - 1]) < th * 0.3f) --b;
    if (b <= a + 64) return nullptr;
    auto k = std::make_shared<KeyNote>(); k->note = note; k->oneShot = oneShot; k->whole = whole; k->soundLen = soundLen;
    k->a.L.assign(h.L.begin() + (long) a, h.L.begin() + (long) b); k->a.R.assign(h.R.begin() + (long) a, h.R.begin() + (long) b);
    const size_t n = k->a.size(), f = std::min<size_t>(n / 4, (size_t) (0.02 * sr));
    for (size_t i = 0; i < f; ++i) { float w = (float) i / (float) f; k->a.L[n - 1 - i] *= w; k->a.R[n - 1 - i] *= w; }
    // 2.8.1 sustain loop: the note is rendered 3 bars long; while the key is held it loops bar 1 -> bar 2 (the steady middle, past the
    // attack, before any ending), with an equal-power seam baked in. Only a sound that dies away by itself (a pluck, a hit) is left to ring out.
    if (barSec > 0) {   const long A = (long) std::llround(barSec * sr) - (long) a, B = (long) std::llround(2 * barSec * sr) - (long) a, W = (long) (0.05 * sr);
        if (A > 2 * W && B > A + 4 * W && B + W < (long) n) {
            auto rms = [&](long c) { double e = 0; for (long i = c - W / 2; i < c + W / 2; ++i) e += k->a.L[(size_t) i] * k->a.L[(size_t) i] + k->a.R[(size_t) i] * k->a.R[(size_t) i]; return std::sqrt(e / (double) W); };
            double pk = 1e-9; for (size_t i = 0; i < n; ++i) pk = std::max(pk, (double) std::abs(k->a.L[i]));
            const double rA = rms(A), rB = rms(B);
            if (rA > 0.01 * pk && rB > 0.01 * pk && 20 * std::log10(rB / rA) > -15.0) {      // still going at bar 2 (not a pluck dying away)
                const double gEnd = std::clamp(rA / rB, 0.5, 5.6);                             // level-match the loop: bar 2 brought to bar 1's level
                for (long i = A; i < B; ++i) { const double k2 = std::pow(gEnd, (double) (i - A) / (double) (B - A)); k->a.L[(size_t) i] = (float) (k->a.L[(size_t) i] * k2); k->a.R[(size_t) i] = (float) (k->a.R[(size_t) i] * k2); }
                const long X = std::min<long>({ (long) (0.25 * barSec * sr), (B - A) / 3, A - 1 });   // never reaches before the buffer start
                for (long i = 0; i < X; ++i) { double w = (double) i / (double) X, gO = std::cos(0.5 * M_PI * w), gI = std::sin(0.5 * M_PI * w);
                    k->a.L[(size_t) (B - X + i)] = (float) (k->a.L[(size_t) (B - X + i)] * gO + k->a.L[(size_t) (A - X + i)] * gI);
                    k->a.R[(size_t) (B - X + i)] = (float) (k->a.R[(size_t) (B - X + i)] * gO + k->a.R[(size_t) (A - X + i)] * gI); }
                k->a.L.resize((size_t) B + 2); k->a.R.resize((size_t) B + 2);           // past B is never played (keeps memory small)
                k->loopA = (size_t) A; k->loopB = (size_t) B; k->loop = true; } }
    }
    return k;
}
// 2.9.1: every key should sound like the dragged WAV.
//  - a sound WITH a pattern (acid, arps, instruments, perc): each key = one note exactly like the pattern's notes (same length), with its
//    own echo / reverb tail; letting go does NOT cut it - it rings out like in the WAV (the old version faded every note out after 0.4 s).
//  - a long sound (pad, bed, drone): the key starts like the WAV (same intro, same development) and loops seamlessly in its steady part.
//  - a one-shot hit: plays out fully.
// The root key is rendered first (right here); the others in parallel on the computer's other cores, nearest keys first.
ShamanFXProcessor::KeyBuf ShamanFXProcessor::makeLongKey(shamanfx::Stereo&& r, int note, double sr, size_t soundLen) {
    auto k = std::make_shared<KeyNote>(); k->note = note; k->a = std::move(r); const size_t n = k->a.size(); k->soundLen = soundLen;
    if (n < (size_t) (0.5 * sr)) return k;
    const long A = (long) (0.35 * (double) n), B = (long) (0.85 * (double) n), W = (long) (0.05 * sr);
    auto rms = [&](long c) { double e = 0; for (long i = c - W / 2; i < c + W / 2; ++i) e += k->a.L[(size_t) i] * k->a.L[(size_t) i] + k->a.R[(size_t) i] * k->a.R[(size_t) i]; return std::sqrt(e / (double) W); };
    const double rA = rms(A), rB = rms(B), gEnd = std::clamp(rA / std::max(1e-9, rB), 0.5, 5.6);
    for (long i = A; i < B; ++i) { const double k2 = std::pow(gEnd, (double) (i - A) / (double) (B - A)); k->a.L[(size_t) i] = (float) (k->a.L[(size_t) i] * k2); k->a.R[(size_t) i] = (float) (k->a.R[(size_t) i] * k2); }
    const long X = std::min<long>({ (long) (1.0 * sr), (B - A) / 3, A - 1 });
    for (long i = 0; i < X; ++i) { const double w = (double) i / (double) X, gO = std::cos(0.5 * M_PI * w), gI = std::sin(0.5 * M_PI * w);
        k->a.L[(size_t) (B - X + i)] = (float) (k->a.L[(size_t) (B - X + i)] * gO + k->a.L[(size_t) (A - X + i)] * gI);
        k->a.R[(size_t) (B - X + i)] = (float) (k->a.R[(size_t) (B - X + i)] * gO + k->a.R[(size_t) (A - X + i)] * gI); }
    k->a.L.resize((size_t) B + 2); k->a.R.resize((size_t) B + 2); k->loopA = (size_t) A; k->loopB = (size_t) B; k->loop = true;
    return k;
}
void ShamanFXProcessor::renderKeyBank(shamanfx::Gen& g, int want) {
    const int root = rootMidi(); const auto cs = currentSound(); const double sr = sampleRateA.load(), bar = 240.0 / cs.bpm;
    { std::lock_guard<std::mutex> l(bufLock); for (auto& k : keyBank) k.reset(); }
    std::vector<shamanfx::Gen::NoteOut> notes; { std::lock_guard<std::mutex> l(bufLock); notes = patternNotes; }
    const bool pattern = hasPattern.load() && !notes.empty();
    // 2.12.1: a riser / impact / downlifter / zap on one note is the WHOLE transition: it ends with the note and never restarts by itself
    // (a held drum roll or a held stab still repeats like before)
    const int catK = shamanfx::presets()[(size_t) jlimit(0, shamanfx::numPresets() - 1, currentPreset())].category;
    const bool transitionKeys = catK == shamanfx::CatRisers || catK == shamanfx::CatImpacts || catK == shamanfx::CatDowns || catK == shamanfx::CatZaps;
    auto base = cs; base.oneHit = true; int range = 24, mode = 0;              // mode 0 pattern note, 1 long sound, 2 one-shot hit
    if (pattern) { std::vector<double> lens; for (auto& n : notes) lens.push_back(n.len); std::nth_element(lens.begin(), lens.begin() + (long) lens.size() / 2, lens.end());
        base.oneHitLen = std::clamp(lens[lens.size() / 2], 0.03, 2 * bar); base.lengthBars = std::max(1, (int) std::ceil(base.oneHitLen / bar) + 1); }
    // root first, on this thread
    KeyBuf rootK;
    const auto [cst, cen] = cropMarks(); const size_t lenN = (size_t) std::llround(cs.lengthBars * bar * sr), playN = (size_t) ((std::min(cen, 1.0) - cst) * (double) lenN);
    // 2.14: a key plays the same part of the sound as START / END; a hit that dies away ends with the sound's own length (ONE SHOT used to
    // play on into the engine's echo tail past the clip, so it sounded like it repeated)
    const double hs = hitSec();                                                        // 2.15: in HIT mode every key plays the hit
    auto prep = [lenN, cst, cen, sr, hs](shamanfx::Stereo&& r, int md, bool trans) { if (hs > 0) { makeHit(r, hs, sr); return std::move(r); }
                                                                                     if (md == 2 && !trans) { const double e = std::min(cen, 1.0 - 1e-9); cropSound(r, lenN, cst, e, false, sr); }
                                                                                     else cropSound(r, lenN, cst, cen, false, sr); return std::move(r); };
    if (pattern) { auto r = g.render(base); if (hs > 0) makeHit(r, hs, sr); rootK = makeKeyNote(std::move(r), root, sr, 0, true); }
    else { auto r = g.render(base); const size_t n = r.size(); double pk = 1e-9, eA = 0, eB = 0; const size_t W = (size_t) (0.05 * sr);
        for (size_t i = 0; i < n; ++i) pk = std::max(pk, (double) std::abs(r.L[i]));
        for (size_t i = (size_t) (0.35 * n); i < (size_t) (0.35 * n) + W && i < n; ++i) eA += r.L[i] * r.L[i];
        for (size_t i = (size_t) (0.85 * n); i < (size_t) (0.85 * n) + W && i < n; ++i) eB += r.L[i] * r.L[i];
        const double rA = std::sqrt(eA / W), rB = std::sqrt(eB / W);
        if (rA > 0.01 * pk && rB > 0.01 * pk && 20 * std::log10(rB / rA) > -15.0) { mode = 1; rootK = makeLongKey(prep(std::move(r), 1, transitionKeys), root, sr, playN); }   // keeps going: like the WAV, then loops
        else { mode = 2; rootK = makeKeyNote(prep(std::move(r), 2, transitionKeys), root, sr, 0, true, transitionKeys, playN); } }
    { std::lock_guard<std::mutex> l(bufLock); keyBank[(size_t) root] = rootK; }
    if (mode == 1) { base.lengthBars = std::min(cs.lengthBars, 4); range = 12; }  // long sounds: other keys 4 bars max, +-1 octave (memory); further keys borrow
    // the other keys: parallel jobs (each with its own engine), nearest first; a newer render makes them stop
    for (int d = 1; d <= range; ++d) for (int sg : { 1, -1 }) { const int n = root + sg * d; if (n < 0 || n > 127) continue;
        keyPool->addJob([this, base, n, root, want, mode, sr, transitionKeys, prep, playN, hs] {
            if (renderVersion.load() != want || threadShouldExit()) return;
            shamanfx::Gen gg(sr); auto hp = base; hp.transpose = n - root;
            KeyBuf k = mode == 1 ? makeLongKey(prep(gg.render(hp), 1, transitionKeys), n, sr, playN) : mode == 2 ? makeKeyNote(prep(gg.render(hp), 2, transitionKeys), n, sr, 0, true, transitionKeys, playN)
                                 : [&] { auto r = gg.render(hp); if (hs > 0) makeHit(r, hs, sr); return makeKeyNote(std::move(r), n, sr, 0, true, false); }();
            if (renderVersion.load() != want) return;
            std::lock_guard<std::mutex> l(bufLock); keyBank[(size_t) n] = k; }); }
}
std::shared_ptr<const shamanfx::Stereo> ShamanFXProcessor::hitCopy(int note) {
    std::lock_guard<std::mutex> l(bufLock); auto k = keyBank[(size_t) jlimit(0, 127, note < 0 ? rootMidi() : note)];
    return k ? std::shared_ptr<const shamanfx::Stereo>(k, &k->a) : nullptr; }

void ShamanFXProcessor::processBlock(AudioBuffer<float>& buffer, MidiBuffer& midi) {
    ScopedNoDenormals nd;
    // 2.13: the sidechain input shares the buffer with the output - take its level per sample before the buffer is cleared
    bool scHave = false;
    if (auto* scb = getBus(true, 0)) if (scb->isEnabled() && scb->getNumberOfChannels() > 0 && (size_t) buffer.getNumSamples() <= scLevel.size()) {
        auto sc = getBusBuffer(buffer, true, 0); const int nc = sc.getNumChannels();
        for (int i = 0; i < buffer.getNumSamples(); ++i) { float m = 0; for (int c = 0; c < nc; ++c) m = std::max(m, std::abs(sc.getSample(c, i))); scLevel[(size_t) i] = m; }
        scHave = true; }
    buffer.clear();
    bool stopAll = stopRequest.exchange(false);
    double ppq0 = -1;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) {
        if (pos->getIsPlaying()) if (auto q = pos->getPpqPosition()) ppq0 = *q;
        if (auto b = pos->getBpm()) if (std::abs(*b - hostBpm.load()) > 0.01 && *b > 20 && *b < 400) { hostBpm = *b; requestRender(); }
        bool playing = pos->getIsPlaying(); if (wasPlaying && !playing) stopAll = true; wasPlaying = playing;   // transport stop = silence
    }
    // 2.13: a note that Ableton sends when playback starts (or jumps) in the MIDDLE of a long note starts at the matching point of the
    // sound. The plugin remembers where each note really started (every time the song plays across a note's start) - that memory
    // survives stop / jump. 2.12.1 guessed from the bar grid instead, which was wrong whenever the clip sat off that grid.
    bool jumpedBlock = false; double spbC = 0, bpmC = 120, soundBeats = 16;
    {   bpmC = std::max(20.0, hostBpm.load()); spbC = bpmC / 60.0 / std::max(8000.0, sampleRateA.load());
        jumpedBlock = ppq0 >= 0 && (!rollPrev || std::abs(ppq0 - expectPpq) > 0.02);
        soundBeats = 4.0 * kLengths[jlimit(0, 4, (int) apvts.getRawParameterValue("length")->load())];
        rollPrev = ppq0 >= 0; expectPpq = ppq0 >= 0 ? ppq0 + buffer.getNumSamples() * spbC : -1e9; }
    const bool hold = apvts.getRawParameterValue("oneshot")->load() < 0.5f;   // HOLD: releasing the key stops the sound
    if (stopAll) { for (auto& v : voices) if (v.active) { v.release = true; v.musRel = false; } keysStopAll(); }

    // Pick up freshly rendered sounds: playing voices switch to the new version with a short crossfade,
    // so turning a knob changes what you hear right now.
    std::unique_lock<std::mutex> lk(bufLock, std::try_to_lock);   // never block the audio thread
    if (lk.owns_lock()) {
        for (auto& v : voices) { if (!v.active || v.release) continue;
            const Buffer& now = v.source < 0 ? (v.isB ? mainBufB : mainBuf) : (v.isB ? padBufB[(size_t) v.source] : padBuf[(size_t) v.source]);
            if (now && now != v.buf && v.xf == 0) { retire(v.old); v.old = v.buf; v.oldPos = v.pos; v.buf = now; v.xf = v.xfLen = kXfade; } }
    }
    auto startVoice = [this, hold](int t0, const Buffer& b, float gain, int source, int note, float vel, double off = 0.0) {
        shape.noteOn();   // 2.12: LFO NOTE trigger / RISE
        if (!b) return;
        Voice* slot = nullptr; for (auto& v : voices) if (!v.active) { slot = &v; break; }
        if (!slot) { slot = &voices[0]; for (auto& v : voices) if (v.played > slot->played) slot = &v; }   // steal the oldest
        retire(slot->buf); retire(slot->old); *slot = Voice(); slot->buf = b; slot->gain = gain; slot->active = true; slot->source = source; slot->note = note; (void) t0;
        slot->ch.prepare(sampleRateA.load()); slot->ch.noteOn(note >= 0 && source < 0 ? note : rootMidi(), vel, vcpNow);   // v2.9: own filter + envelope
        // v2.1.1: a tap plays a minimum length that suits the sound type; holding longer keeps it going (A/B takes, long crossfades).
        //   transitions (risers / impacts / downlifters / zaps): the whole sound, once
        //   beds (atmos, rain & water, underwater, forest, voices, horror): at least 6 s / 2 bars, 1.5 s fade-out
        //   everything else: at least 3 s / 1 bar, 0.8 s fade-out
        int preset = source < 0 ? currentPreset() : pads[(size_t) source];
        int cat = shamanfx::presets()[(size_t) jlimit(0, shamanfx::numPresets() - 1, preset)].category;
        bool transition = cat == shamanfx::CatRisers || cat == shamanfx::CatImpacts || cat == shamanfx::CatDowns || cat == shamanfx::CatZaps;
        bool bed = cat == shamanfx::CatAtmos || cat == shamanfx::CatRain || cat == shamanfx::CatOcean || cat == shamanfx::CatForest || cat == shamanfx::CatVoices;
        const double srN = sampleRateA.load(), barSec = 240.0 / std::max(20.0, hostBpm.load());
        // 2.12.1: a MIDI note on the main sound ends where the note ends (a riser no longer plays on after the clip); PLAY / pads keep the whole sound
        slot->minLen = transition ? (note >= 0 && source < 0 ? 0 : b->size()) : (size_t) (srN * (bed ? std::max(6.0, 2 * barSec) : std::max(3.0, barSec)));
        slot->loop = hold && note >= 0 && !transition;                  // held key or pad = seamless loop until released
        slot->seamless = loopWanted(preset) && b->size() > 0;               // v2.8 LOOP: the buffer itself is a seamless loop - just wrap around
        if (slot->seamless && note < 0) slot->loop = true;                 // PLAY with LOOP on: keeps looping until STOP
        if (off > 0) { const size_t at = (size_t) (off * sampleRateA.load());     // 2.12.1: started in the middle of a long note
            if (at < b->size()) slot->pos = at; else if (slot->seamless || slot->loop) slot->pos = at % b->size(); else slot->active = false; }
    };
    struct Ev { int t; int kind; int note; float g; float vel = 1.0f; double off = 0; };   // off: seconds into the sound (2.12.1 chase)                // kind: 0 on main, 1 on pad, 2 off, 3 preview
    std::array<Ev, 64> evs; size_t ne = 0;
    auto push = [&](Ev e) { if (ne < evs.size()) evs[ne++] = e; };
    if (previewRequest.load() && lk.owns_lock() && mainVersion >= previewWant.load()) {   // wait until the NEW sound is ready
        previewRequest = false;
        for (auto& v : voices) if (v.active && v.note == -1 && v.source < 0) { v.release = true; v.musRel = false; }   // the old preview stops
        push({ 0, 3, -1, 1.0f }); mainFlash = 6;
    }
    int mask = padPreviewMask.exchange(0);
    for (int p = 0; p < numPads; ++p) if (mask & (1 << p)) { push({ 0, 1, firstPadNote + p, 1.0f }); padFlash[(size_t) p] = 6; padHeldByMouse[(size_t) p] = true; }
    int rel = padReleaseMask.exchange(0);
    for (int p = 0; p < numPads; ++p) if (rel & (1 << p)) push({ 0, 2, firstPadNote + p, 0 });   // mouse up on a GUI pad
    for (const auto m : midi) {
        auto msg = m.getMessage(); int note = msg.getNoteNumber();
        const bool keysMode = apvts.getRawParameterValue("playkeys")->load() > 0.5f;
        const bool padKeys = apvts.getRawParameterValue("padkeys")->load() > 0.5f;   // 2.16 PAD KEYS off: C1-G1 are ordinary keys (GUI pads still work)
        if (msg.isController()) { static const int ccs[8] = { 74, 71, 76, 77, 93, 73, 75, 18 };   // 2.13: MiniLab mkII knobs 2-8 + 10 (1 and 9 are the MiniLab's own)
            for (int k = 0; k < 8; ++k) if (msg.getControllerNumber() == ccs[k]) macroCc[(size_t) k].store(msg.getControllerValue() / 127.0f);
            continue; }
        if (msg.isPitchWheel()) { bendSemis = (msg.getPitchWheelValue() - 8192) / 8192.0 * apvts.getRawParameterValue("bend")->load(); continue; }
        if (msg.isNoteOn()) { const float vel = msg.getVelocity() / 127.0f;
            const float g = 1.0f - (1.0f - Decibels::decibelsToGain(-apvts.getRawParameterValue("velamp")->load())) * (1.0f - vel);   // v2.9: 0-24 dB range (6 dB = as before)
            bool pad = padKeys && note >= firstPadNote && note < firstPadNote + numPads;
            double off = 0.0;
            if (ppq0 >= 0 && !pad && note >= 0 && note < 128) { const double evPpq = ppq0 + m.samplePosition * spbC; double& st = noteStartPpq[(size_t) note];
                const bool chased = jumpedBlock && m.samplePosition < 32;          // sent because playback started / jumped inside the note
                if (chased && st >= 0 && evPpq > st + 0.01 && evPpq < st + soundBeats) off = (evPpq - st) * 60.0 / bpmC;   // known start: carry on from there
                else if (chased) {   // 2.16.1: start never heard (PLAY from the middle right away): assume the note sits on the grid of its own length
                    const double into = std::fmod(evPpq, soundBeats);              // (16-bar sound: bars 1, 17, 33...) and carry on from there
                    if (into > 0.01 && soundBeats - into > 0.01) off = into * 60.0 / bpmC; st = evPpq - (off > 0 ? into : 0.0); }
                else st = evPpq; }                                                 // a real start: remember it, play from the top
            if (keysMode && !pad) { push({ m.samplePosition, 4, note, g, vel, off }); mainFlash = 6; }       // PLAY BY KEYS: one hit, tuned to the key
            else { push({ m.samplePosition, pad ? 1 : 0, note, g, vel, pad ? 0.0 : off }); if (pad) padFlash[(size_t) (note - firstPadNote)] = 6; else mainFlash = 6; } }
        else if (msg.isNoteOff()) push({ m.samplePosition, keysMode && !(padKeys && note >= firstPadNote && note < firstPadNote + numPads) ? 5 : 2, note, 0 });
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) {
            // 2.14: ONE SHOT ignores "all notes off" (Ableton sends it e.g. while you edit notes in a playing clip) - like a note-off, the
            // sound plays out. HOLD and ALL SOUND OFF stop as before; STOP and the transport stopping always stop everything.
            if (!hold && msg.isAllNotesOff()) { for (auto& kv : keyVoices) if (kv.active && kv.stage < 2) push({ m.samplePosition, 5, kv.note, 0 }); }
            else { for (auto& v : voices) { v.release = true; v.musRel = false; } keysStopAll(); } }
    }
    Buffer mb, pb[numPads], mbB, pbB[numPads];
    struct RetireLocals { ShamanFXProcessor& p; Buffer* a; Buffer* b; Buffer* c; Buffer* d;
        ~RetireLocals() { p.retire(*a); p.retire(*b); for (int k = 0; k < numPads; ++k) { p.retire(c[k]); p.retire(d[k]); } } } retireLocals { *this, &mb, &mbB, pb, pbB };   // 2.13
    const bool keysOn = apvts.getRawParameterValue("playkeys")->load() > 0.5f;
    if (lk.owns_lock() && keysOn) for (size_t k = 0; k < bankView.size(); ++k) if (bankView[k] != keyBank[k]) { retire(bankView[k]); bankView[k] = keyBank[k]; }   // the audio thread's copy of the key bank (2.13: old entries retired, never freed here)
    if (lk.owns_lock()) { mb = mainBuf; mbB = mainBufB; for (int p = 0; p < numPads; ++p) { pb[p] = padBuf[(size_t) p]; pbB[p] = padBufB[(size_t) p]; } lk.unlock(); }

    const float target = Decibels::decibelsToGain(apvts.getRawParameterValue("volume")->load());
    const double toneT = apvts.getRawParameterValue("tone")->load(), toneBaked = bakedTone();
    const bool rev = apvts.getRawParameterValue("reverse")->load() > 0.5f;
    if (!shapeReady) { shape.prepare(sampleRateA.load()); shapeReady = true; }
    if (!fxReady) { fx.prepare(sampleRateA.load()); fxReady = true; }
    const auto fxp = fxParams();
    {   // 2.12 RISE: GO from the button (toggle: go / stop) or from automation (ON = go, OFF before the end = stop)
        const bool rp = apvts.getRawParameterValue("fxrise_on")->load() > 0.5f;
        if (rp && !riseParamPrev) { fx.riseGo(); riseByParam = true; }
        if (!rp && riseParamPrev && riseByParam) { fx.riseCancel(); riseByParam = false; }
        riseParamPrev = rp;
        if (riseClick.exchange(0) != 0) { if (riseView.load() < -0.9f) fx.riseGo(); else fx.riseCancel(); riseByParam = false; } }
    const auto shp = shapeParams(); shape.set(shp); vcpNow = chainParams();
    const double bpmNow = hostBpm.load(), beatsPerSample = bpmNow / 60.0 / sampleRateA.load();
    float* L = buffer.getWritePointer(0); float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    const float relStep = 1.0f / (0.04f * (float) sampleRateA.load());     // 40 ms: STOP / transport stop
    const double srd = sampleRateA.load();
    {   // v2.8 keys envelope / mode / glide, read once per block
        auto v = [this](const char* id) { return (double) apvts.getRawParameterValue(id)->load(); };
        kAtkStep = 1.0 / (std::max(0.001, v("katk")) * srd); kDecCoef = std::exp(-4.6 / (std::max(0.01, v("kdec")) * srd)); kSus = v("ksus");
        kRelCoef = std::exp(-6.9 / (std::max(0.01, v("krel")) * srd)); kMode = (int) v("keymode");
        kA = std::max(0.001, v("katk")) * srd; kD = std::max(0.01, v("kdec")) * srd; kR = std::max(0.01, v("krel")) * srd;   // 2.18: lengths in samples
        kCa = v("kcatk"); kCd = v("kcdec"); kCr = v("kcrel"); kGlideSec = v("glide"); kSr = srd; kBeat = 60.0 / std::max(40.0, bpm()) * srd; }
    size_t e = 0;
    for (int i = 0, nS = buffer.getNumSamples(); i < nS; ++i) {
        while (e < ne && evs[e].t <= i) { const Ev& ev = evs[e++];
            if (ev.kind == 4) { keyNoteOn(ev.note, ev.g, ev.vel, ev.off); continue; }          // PLAY BY KEYS note on / off
            if (ev.kind == 5) { keyNoteOff(ev.note); continue; }
            if (ev.kind == 0 || ev.kind == 3) startVoice(i, mb, ev.g, -1, ev.note, ev.vel, ev.off);                 // v2.9: no global retrigger -
            else if (ev.kind == 1) startVoice(i, pb[ev.note - firstPadNote], ev.g, ev.note - firstPadNote, ev.note, ev.vel);   // every note its own envelope
            else if (hold) for (auto& v : voices) if (v.active && v.note == ev.note && !v.release) {
                if (v.played < v.minLen) v.pendingRelease = true;           // short tap: finish the minimum length first
                else { v.release = true; v.musRel = true; v.relT = 0; v.ch.noteOff(); } } }   // 2.18: the RELEASE knob, every time
        volGain += (target - volGain) * 0.001f;
        float l = 0, r = 0; lfoOctNow = shamanfx::Shape::lfoCutoffOct(shp, vcpNow.cutoff, shape.lfoValue());   // 2.12: whole swing inside the audible range
        bendMul = std::pow(2.0, bendSemis / 12.0);
        for (auto& v : voices) { if (!v.active) continue;
            if (v.pendingRelease && v.played >= v.minLen) { v.pendingRelease = false; v.release = true; v.musRel = true; v.relT = 0; v.ch.noteOff(); }
            // v2.1.1 loop: well before the end (skipping the sound's own fade-out) blend over 0.4-2 s into the OTHER take (A <-> B),
            // entering it after its intro swell. Equal-power curve = no dip, no bump, no audible "restart".
            const size_t sz = v.buf->size(), loopXf = (size_t) jlimit(0.4 * srd, 2.0 * srd, 0.2 * (double) sz);
            const size_t loopEnd = (size_t) (0.9 * (double) sz), loopIn = std::min((size_t) (0.5 * srd), sz / 8);
            if (v.loop && !v.seamless && !v.release && v.xf == 0 && sz > (size_t) kLoopXf * 4 && loopEnd > loopXf && v.pos + loopXf >= loopEnd) {
                Buffer next = v.buf;
                { const Buffer& a = v.source < 0 ? mb : pb[v.source]; const Buffer& bb = v.source < 0 ? mbB : pbB[v.source];
                  if (bb && a && bb->size() == a->size()) { next = v.isB ? a : bb; v.isB = !v.isB; } }
                retire(v.old); v.old = v.buf; v.oldPos = v.pos; v.buf = next; v.pos = std::min(loopIn, next->size() / 8); v.xf = v.xfLen = (int) loopXf; v.equalPower = true; }
            if (v.pos >= v.buf->size()) { if (v.loop && !v.release) v.pos = 0; else { v.active = false; continue; } }
            const size_t rp = rev ? v.buf->size() - 1 - v.pos : v.pos;      // REVERSE: read the sound backwards
            float vl = v.buf->L[rp], vr = v.buf->R[rp];
            if (v.xf > 0) {                                           // crossfade old render -> new render
                float w = (float) v.xf / (float) v.xfLen, ol = 0, orr = 0;
                float gNew = 1 - w, gOld = w;
                if (v.equalPower) { gNew = std::sin(0.5f * MathConstants<float>::pi * (1 - w)); gOld = std::cos(0.5f * MathConstants<float>::pi * (1 - w)); }
                if (v.old && v.oldPos < v.old->size()) { size_t op = rev ? v.old->size() - 1 - v.oldPos : v.oldPos; ol = v.old->L[op]; orr = v.old->R[op]; }
                vl = vl * gNew + ol * gOld; vr = vr * gNew + orr * gOld; ++v.oldPos; if (--v.xf == 0) { retire(v.old); v.equalPower = false; } }
            if (v.release) {   // 2.18: a musical release follows RELEASE + its curve (was a fixed 0.25-1.5 s); STOP / transport stop = 40 ms
                if (v.musRel) { v.relT += 1; if (shamanfx::EnvCurve::flat(kCr)) { v.env *= (float) kRelCoef; if (v.env < 1e-4f) v.env = 0; }
                                else { const double x = v.relT / kR; v.env = x >= 1 ? 0.0f : (float) shamanfx::EnvCurve::fall(x, kCr, 6.9); } }
                else v.env -= relStep;
                if (v.env <= 0) { v.active = false; retire(v.buf); retire(v.old); continue; } }
            // v2.9: amp ATTACK / DECAY / SUSTAIN for pads and the main sound too, then the voice's own DRIVE -> FILTER (+ its envelope)
            v.et += 1;
            if (v.astage == 0) { if (shamanfx::EnvCurve::flat(kCa)) v.adsr += kAtkStep; else v.adsr = v.lvl0 + (1 - v.lvl0) * shamanfx::EnvCurve::rise(v.et / kA, kCa);
                                 if (v.adsr >= 1 || v.et >= kA) { v.adsr = 1; v.astage = 1; v.et = 0; } }
            else if (shamanfx::EnvCurve::flat(kCd)) v.adsr = kSus + (v.adsr - kSus) * kDecCoef;
            else v.adsr = kSus + (1 - kSus) * shamanfx::EnvCurve::fall(v.et / kD, kCd, 4.6);
            v.ch.process(vl, vr, vcpNow, lfoOctNow);
            const float ga = v.gain * v.env * (float) v.adsr;
            l += vl * ga; r += vr * ga; ++v.pos; ++v.played; }
        { float kl = 0, kr = 0; renderKeySample(kl, kr); l += kl; r += kr; }
        liveTone.process(l, r, toneT, toneBaked);                         // 2.12: TONE relative to the rendered tone (neutral = the WAV)
        fx.process(l, r, fxp, ppq0 < 0 ? -1.0 : ppq0 + i * beatsPerSample, bpmNow, scHave ? (double) scLevel[(size_t) i] : -1.0);     // 2.11 live FX rack (DRIVE PHASER DELAY REVERB DUCK)
        shape.process(l, r, ppq0 < 0 ? -1.0 : ppq0 + i * beatsPerSample, bpmNow);    // LFO + WIDTH
        l *= volGain; r *= volGain;
        auto sc = [](float x) { float a = std::abs(x); return a < 0.9f ? x : std::copysign(0.9f + 0.099f * std::tanh((a - 0.9f) / 0.099f), x); };
        L[i] = sc(l); if (R) R[i] = sc(r); else L[i] = sc(0.5f * (l + r));
    }
    lfoView = (float) shape.lfoValue(); riseView = (float) fx.riseProgress();
    {   double fc = -1; uint64_t newest = 0; size_t mostPlayed = SIZE_MAX;                // the GUI shows the cutoff of the newest sounding voice
        for (auto& k : keyVoices) if (k.active && k.stage < 2 && k.age >= newest) { newest = k.age; fc = k.ch.cutoffNow(); }
        if (fc < 0) for (auto& v : voices) if (v.active && !v.release && v.played < mostPlayed) { mostPlayed = v.played; fc = v.ch.cutoffNow(); }
        cutoffView = (float) (fc > 0 ? fc : vcpNow.cutoff);
        // 2.10.1: the SOURCE playhead - the newest key note (its position in its own note) or the newest main-sound voice
        float pp = -1; uint64_t nk = 0;
        for (auto& k : keyVoices) if (k.active && k.kn && k.age >= nk) { nk = k.age; pp = (float) (k.pos / (double) std::max<size_t>(1, k.kn->a.size())); }
        if (pp < 0) { size_t least = SIZE_MAX; for (auto& v : voices) if (v.active && v.source < 0 && v.buf && v.played < least) { least = v.played; pp = (float) ((double) v.pos / (double) std::max<size_t>(1, v.buf->size())); } }
        playPosView = pp; }
    publishEnvDots();
}
// 2.18 the live dots on the envelope graphs: up to 8 sounding notes, newest first. st: 0 attack, 1 decay / sustain, 2 release; t = seconds in that stage
void ShamanFXProcessor::publishEnvDots() {
    const double sr = std::max(1.0, sampleRateA.load()); int na = 0, nf = 0;
    auto put = [](std::array<EnvDot, 8>& d, int& n, int st, double t, double lv) { if (n >= 8) return; d[(size_t) n].st.store(st); d[(size_t) n].t.store((float) t); d[(size_t) n].lv.store((float) lv); ++n; };
    auto filt = [&](const shamanfx::VoiceChain& ch) { const int s = ch.stageNow(); if (s >= 1) put(filtDot, nf, s - 1, ch.stageSec(), ch.envValue()); };
    std::array<const KeyVoice*, 24> ks {}; int nk = 0; for (auto& k : keyVoices) if (k.active) ks[(size_t) nk++] = &k;
    std::sort(ks.begin(), ks.begin() + nk, [](const KeyVoice* a, const KeyVoice* b) { return a->age > b->age; });
    for (int i = 0; i < nk; ++i) { const auto& k = *ks[(size_t) i]; if (k.stage == 2 && !k.musRel) continue;   // a fast cut (STOP, voice steal) is not the envelope
        put(ampDot, na, k.stage == 0 ? 0 : k.stage == 2 ? 2 : 1, k.et / sr, k.env); filt(k.ch); }
    for (auto& v : voices) { if (!v.active || (v.release && !v.musRel)) continue;
        put(ampDot, na, v.release ? 2 : v.astage, (v.release ? v.relT : v.et) / sr, v.adsr * v.env); filt(v.ch); }
    for (int i = na; i < 8; ++i) ampDot[(size_t) i].st.store(-1);
    for (int i = nf; i < 8; ++i) filtDot[(size_t) i].st.store(-1);
}

File ShamanFXProcessor::renderToWavFile() {
    auto sp = currentSound();   // 2.12: the preset's tone, + the live TONE stage below = exactly what you hear
    const double SR = sampleRateA.load() > 8000 ? sampleRateA.load() : 48000;   // 2.9.1: the project's own rate - the WAV = exactly what the plugin plays
    shamanfx::Gen g(SR); const bool lp = loopWanted(currentPreset());
    auto s = lp ? shamanfx::renderLoop(g, sp) : g.render(sp);
    const double hs = hitSec(); if (hs > 0) makeHit(s, hs, SR);                     // 2.15 HIT: a short one-shot file
    { const auto [st, en] = cropMarks(); cropSound(s, s.size(), st, en, true, SR); }   // 2.14 START / END: the part that plays, still N whole bars
    if (apvts.getRawParameterValue("reverse")->load() > 0.5f) { std::reverse(s.L.begin(), s.L.end()); std::reverse(s.R.begin(), s.R.end()); }
    auto v0 = [this](const char* id) { return (double) apvts.getRawParameterValue(id)->load(); };
    {   // v2.9: the file = what you hear when you press PLAY: the same voice chain (amp A/D/S, drive, filter + its envelope, keytrack at the
        // root, full velocity), the same LFO and WIDTH. LOOP: one silent pass first, so the filter / envelope state at the end = at the start.
        const auto shpE = shapeParams(); shamanfx::Shape sh; sh.prepare(SR); sh.set(shpE); sh.reset();
        shamanfx::VoiceChain ch; ch.prepare(SR); const auto cp = chainParams(); ch.noteOn(rootMidi(), 1.0, cp); sh.noteOn();
        shamanfx::LiveTone lt; lt.prepare(SR); const double toneK = v0("tone"), toneB = bakedTone();
        shamanfx::FxRack rack; rack.prepare(SR); const auto fxp = fxParams();   // 2.11: the live FX are in the file too (LOOP: their tails wrap around)
        auto v = [this](const char* id) { return (double) apvts.getRawParameterValue(id)->load(); };
        const double atk = 1.0 / (std::max(0.001, v("katk")) * SR), dec = std::exp(-4.6 / (std::max(0.01, v("kdec")) * SR)), sus = v("ksus");
        double adsr = lp ? sus : 0; int ast = lp ? 1 : 0; double et = 0;   // 2.18: the curves too, same math as the voices
        const double nA = std::max(0.001, v("katk")) * SR, nD = std::max(0.01, v("kdec")) * SR, cA = v("kcatk"), cD = v("kcdec");
        const double bps = sp.bpm / 60.0 / SR; float pk = 0;
        auto run = [&](float& a, float& b, size_t i) { if (!lp) { et += 1;
                if (ast == 0) { if (shamanfx::EnvCurve::flat(cA)) adsr += atk; else adsr = shamanfx::EnvCurve::rise(et / nA, cA); if (adsr >= 1 || et >= nA) { adsr = 1; ast = 1; et = 0; } }
                else if (shamanfx::EnvCurve::flat(cD)) adsr = sus + (adsr - sus) * dec; else adsr = sus + (1 - sus) * shamanfx::EnvCurve::fall(et / nD, cD, 4.6); }
            ch.process(a, b, cp, shamanfx::Shape::lfoCutoffOct(shpE, cp.cutoff, sh.lfoValue())); a = (float) (a * adsr); b = (float) (b * adsr); lt.process(a, b, toneK, toneB); rack.process(a, b, fxp, i * bps, sp.bpm); sh.process(a, b, i * bps, sp.bpm); };
        if (lp) for (size_t i = 0; i < s.size(); ++i) { float a = s.L[i], b = s.R[i]; run(a, b, i); }
        for (size_t i = 0; i < s.size(); ++i) { run(s.L[i], s.R[i], i); pk = std::max(pk, std::max(std::abs(s.L[i]), std::abs(s.R[i]))); }
        // 2.12.1: DELAY / REVERB tails are not cut off at the end of the sound - the file goes on, a bar at a time (stays on the grid),
        // until the tail is 60 dB down (at most 8 bars more). LOOP files already fold their tails back to the start.
        int tailBars = 0;
        if (hs > 0 && (fxp.dlyOn || fxp.revOn) && pk > 0) {                          // 2.15 HIT: the FX tail rings out (not whole bars), at most 2 s
            size_t i = s.size(); const size_t chunk = (size_t) (0.1 * SR);
            for (int c = 0; c < 20; ++c) { std::vector<float> tl(chunk), tr(chunk); float bp = 0;
                for (size_t k = 0; k < chunk; ++k, ++i) { float a = 0, d = 0; run(a, d, i); tl[k] = a; tr[k] = d; bp = std::max(bp, std::max(std::abs(a), std::abs(d))); }
                if (bp < pk * 1e-3f) break; s.L.insert(s.L.end(), tl.begin(), tl.end()); s.R.insert(s.R.end(), tr.begin(), tr.end()); } }
        if (!lp && hs <= 0 && (fxp.dlyOn || fxp.revOn) && pk > 0) { const size_t barN = (size_t) std::llround(240.0 / sp.bpm * SR); size_t i = s.size();
            for (int b = 0; b < 8; ++b) { std::vector<float> tl(barN), tr(barN); float bp = 0;
                for (size_t k = 0; k < barN; ++k, ++i) { float a = 0, c = 0; run(a, c, i); tl[k] = a; tr[k] = c; bp = std::max(bp, std::max(std::abs(a), std::abs(c))); }
                if (bp < pk * 1e-3f) break;                                       // this bar is already silence
                s.L.insert(s.L.end(), tl.begin(), tl.end()); s.R.insert(s.R.end(), tr.begin(), tr.end()); ++tailBars;
                pk = std::max(pk, bp); } }
        tailBarsLast = tailBars;
        if (pk > 0.98f) { float g2 = 0.98f / pk; for (size_t i = 0; i < s.size(); ++i) { s.L[i] *= g2; s.R[i] *= g2; } } }
    String name = String(shamanfx::presets()[(size_t) currentPreset()].name) + " " + keyName(sp.key).replace("#", "sharp") + " " + String(roundToInt(sp.bpm)) + "bpm " + (hs > 0 ? apvts.getParameter("hit")->getCurrentValueAsText().replace("/", "-") : String(sp.lengthBars + tailBarsLast) + (sp.lengthBars + tailBarsLast == 1 ? " bar" : " bars")) + (lp ? " loop" : "");
    name = File::createLegalFileName("SHAMAN FX - " + name + ".wav");
    auto f = exportFile(name);
    AudioBuffer<float> b(2, (int) s.size()); b.copyFrom(0, 0, s.L.data(), (int) s.size()); b.copyFrom(1, 0, s.R.data(), (int) s.size());
    WavAudioFormat wav;
    if (auto out = std::unique_ptr<FileOutputStream>(f.createOutputStream()))
    {   // ACID chunk: tells Ableton the exact tempo and length in beats, so the clip lands as N bars at the song tempo
        StringPairArray meta;
        meta.set(WavAudioFormat::acidOneShot, "0"); meta.set(WavAudioFormat::acidRootSet, "0"); meta.set(WavAudioFormat::acidStretch, "1");
        meta.set(WavAudioFormat::acidDiskBased, "0"); meta.set(WavAudioFormat::acidizerFlag, "1");
        meta.set(WavAudioFormat::acidBeats, String((sp.lengthBars + tailBarsLast) * 4));   // 2.13: the tail bars too, or Ableton squeezes the file back to the old length meta.set(WavAudioFormat::acidNumerator, "4"); meta.set(WavAudioFormat::acidDenominator, "4");
        meta.set(WavAudioFormat::acidTempo, String(sp.bpm, 3));
        if (auto w = std::unique_ptr<AudioFormatWriter>(wav.createWriterFor(out.get(), SR, 2, 24, meta, 0))) { out.release(); w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples()); }
    }
    return f;
}

// v2.8: every drag gets its own new file in Documents/SHAMAN FX/Exports. Never overwrites: Ableton keeps pointing at the files of
// clips you dragged before (overwriting one - or the temp folder being cleaned - used to break earlier clips, and a file Ableton
// still held open made the next drag fail).
File ShamanFXProcessor::exportFile(const String& legalName) {
    auto dir = File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("SHAMAN FX").getChildFile("Exports");
    if (!dir.createDirectory()) dir = File::getSpecialLocation(File::tempDirectory).getChildFile("SHAMAN FX");
    dir.createDirectory();
    auto base = File::createFileWithoutCheckingPath(legalName).getFileNameWithoutExtension(), ext = File::createFileWithoutCheckingPath(legalName).getFileExtension();
    auto f = dir.getChildFile(legalName);
    for (int n = 2; f.exists() && n < 10000; ++n) f = dir.getChildFile(base + " " + String(n) + ext);
    return f;
}
// 2.14 MY SOUNDS. A file holds the preset it came from and every parameter (so NEW NOTES / NEW SOUND, filter, envelopes, LFO, FX,
// macros - all of it). Loading puts them back without re-selecting the preset (which would reset NEW NOTES / NEW SOUND to 0).
File ShamanFXProcessor::mySoundsDir() {
    auto dir = File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("SHAMAN FX").getChildFile("My Sounds"); dir.createDirectory(); return dir; }
Array<File> ShamanFXProcessor::mySounds() const {
    auto a = mySoundsDir().findChildFiles(File::findFiles, false, "*.shamanfx");
    std::sort(a.begin(), a.end(), [](const File& x, const File& y) { return x.getLastModificationTime() > y.getLastModificationTime(); });
    return a; }
File ShamanFXProcessor::saveMySound(const String& wanted) {
    String name = wanted.trim(); if (name.isEmpty()) name = shamanfx::presets()[(size_t) currentPreset()].name;
    auto f = mySoundsDir().getChildFile(File::createLegalFileName(name) + ".shamanfx");
    for (int n = 2; f.exists() && n < 10000; ++n) f = mySoundsDir().getChildFile(File::createLegalFileName(name) + " " + String(n) + ".shamanfx");
    XmlElement root("SHAMANFX_SOUND"); root.setAttribute("name", f.getFileNameWithoutExtension()); root.setAttribute("version", JucePlugin_VersionString);
    root.setAttribute("preset", currentPreset()); root.setAttribute("presetName", shamanfx::presets()[(size_t) currentPreset()].name);
    for (auto* prm : getParameters()) if (auto* r = dynamic_cast<RangedAudioParameter*>(prm)) {
        if (r->getParameterID() == "fxrise_on") continue;                                     // a riser that is running is not part of the sound
        auto* e = root.createNewChildElement("PARAM"); e->setAttribute("id", r->getParameterID()); e->setAttribute("value", (double) r->convertFrom0to1(r->getValue())); }
    if (!root.writeTo(f)) return File();
    mySoundName = f.getFileNameWithoutExtension(); return f; }
bool ShamanFXProcessor::loadMySound(const File& f) {
    auto xml = XmlDocument::parse(f); if (xml == nullptr || !xml->hasTagName("SHAMANFX_SOUND")) return false;
    String presetName = xml->getStringAttribute("presetName"); int preset = xml->getIntAttribute("preset", 0);
    if (presetName.isNotEmpty() && (preset < 0 || preset >= shamanfx::numPresets() || presetName != String(shamanfx::presets()[(size_t) preset].name)))
        for (int i = 0; i < shamanfx::numPresets(); ++i) if (presetName == String(shamanfx::presets()[(size_t) i].name)) { preset = i; break; }   // found by name if the index moved
    preset = jlimit(0, shamanfx::numPresets() - 1, preset);
    loadingState = true;
    if (auto* q = apvts.getParameter("preset")) q->setValueNotifyingHost(q->convertTo0to1((float) preset));
    for (auto* e : xml->getChildWithTagNameIterator("PARAM")) {
        const String id = e->getStringAttribute("id"); if (id == "preset" || id == "fxrise_on") continue;
        if (auto* q = apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1((float) e->getDoubleAttribute("value"))); }
    appliedPreset = preset; loadingState = false;
    mySoundName = xml->getStringAttribute("name", f.getFileNameWithoutExtension());
    previewWant = renderVersion.load() + 1; requestRender(); return true; }
double ShamanFXProcessor::hitSec() const {                  // 2.15 HIT length in seconds (0 = off)
    static const double beats[] = { 0, 0.25, 0.5, 1, 2, 4, 8 };   // in 1/16 notes
    const int k = jlimit(0, 6, (int) apvts.getRawParameterValue("hit")->load()); return k == 0 ? 0.0 : beats[k] * 0.25 * 60.0 / std::max(40.0, hostBpm.load()); }
// 2.15 HIT: cut the first event out of a sound. It starts where the sound first gets going (a little before it reaches a quarter of its peak),
// keeps `hit` seconds as they are, then lets the sound's own tail ring out and fade to -60 dB (the tail lasts 2 x the hit, 0.3 - 1.5 s),
// stops early if the sound is already silent, and comes out at -1 dB peak.
void ShamanFXProcessor::makeHit(shamanfx::Stereo& s, double hit, double sr) {
    const size_t n = s.size(); if (n == 0 || hit <= 0) return; float pk = 0; for (size_t i = 0; i < n; ++i) pk = std::max(pk, std::max(std::abs(s.L[i]), std::abs(s.R[i])));
    if (pk <= 1e-6f) return;
    size_t on = 0; while (on < n && std::max(std::abs(s.L[on]), std::abs(s.R[on])) < 0.25f * pk) ++on;
    size_t a = on; const size_t back = (size_t) (0.05 * sr); while (a > 0 && on - a < back && std::max(std::abs(s.L[a - 1]), std::abs(s.R[a - 1])) > 0.03f * pk) --a;
    a = a > (size_t) (0.002 * sr) ? a - (size_t) (0.002 * sr) : 0;
    const size_t body = (size_t) (hit * sr), tail = (size_t) (std::clamp(hit * 2.0, 0.3, 1.5) * sr), e = std::min(n, a + body + tail);
    shamanfx::Stereo o; o.L.assign(s.L.begin() + (long) a, s.L.begin() + (long) e); o.R.assign(s.R.begin() + (long) a, s.R.begin() + (long) e);
    const size_t m = o.size(), fi = a > 0 ? std::min(m / 4, (size_t) (0.0015 * sr)) : 0;
    for (size_t i = 0; i < fi; ++i) { const float w = (float) i / (float) fi; o.L[i] *= w; o.R[i] *= w; }
    for (size_t i = std::min(m, body); i < m; ++i) { const float w = (float) std::pow(10.0, -3.0 * (double) (i - body) / (double) std::max<size_t>(1, m - body)); o.L[i] *= w; o.R[i] *= w; }
    size_t last = m; while (last > std::min(m, body) && std::max(std::abs(o.L[last - 1]), std::abs(o.R[last - 1])) < pk * 1e-3f) --last;   // trailing silence
    o.L.resize(last); o.R.resize(last); float q = 0; for (size_t i = 0; i < o.size(); ++i) q = std::max(q, std::max(std::abs(o.L[i]), std::abs(o.R[i])));
    if (q > 0) { const float g = 0.89f / q; for (size_t i = 0; i < o.size(); ++i) { o.L[i] *= g; o.R[i] *= g; } }
    s = std::move(o); }

bool ShamanFXProcessor::loopWanted(int preset) const {      // LOOP applies to everything except transitions (a riser / impact IS its shape)
    if (apvts.getRawParameterValue("loop")->load() < 0.5f) return false;
    if (hitSec() > 0) return false;                                                  // 2.15: a HIT is one event
    const int c = shamanfx::presets()[(size_t) jlimit(0, shamanfx::numPresets() - 1, preset)].category;
    return !(c == shamanfx::CatRisers || c == shamanfx::CatImpacts || c == shamanfx::CatDowns || c == shamanfx::CatZaps);
}
int ShamanFXProcessor::rootMidi() const {
    return 60 + (int) apvts.getRawParameterValue("key")->load();
}
File ShamanFXProcessor::exportMidi() {       // the current pattern as a MIDI clip: tempo, notes in the key, N bars
    std::vector<shamanfx::Gen::NoteOut> notes; { std::lock_guard<std::mutex> l(bufLock); notes = patternNotes; }
    auto sp = currentSound(); const double bpm = sp.bpm, ppq = 960;
    // 2.14.3: PLAY BY KEYS off = a MIDI note plays the whole sound (pattern and all), so the clip is ONE note of N bars - the pattern
    // notes on top of each other started the whole pattern again on every note
    if (apvts.getRawParameterValue("playkeys")->load() < 0.5f) notes.clear();
    if (hitSec() > 0) { notes.clear(); notes.push_back({ 0.0, 0.0, hitSec(), 1.0f }); }   // 2.15 HIT: one short note
    if (notes.empty()) notes.push_back({ 0.0, 0.0, sp.lengthBars * 240.0 / bpm, 1.0f });   // 2.12.1: exactly N bars (was 98 % - a 16-bar note came out a third of a bar short)   // v2.8: a sound without a pattern = one long root note (plays the whole sound with PLAY BY KEYS)
    MidiMessageSequence seq;
    seq.addEvent(MidiMessage::tempoMetaEvent((int) std::lround(60000000.0 / bpm)), 0);
    seq.addEvent(MidiMessage::timeSignatureMetaEvent(4, 4), 0);
    seq.addEvent(MidiMessage::textMetaEvent(3, shamanfx::presets()[(size_t) currentPreset()].name), 0);
    for (auto& n : notes) { int nn = jlimit(0, 127, rootMidi() + (int) std::lround(n.semis)); double t0 = n.t * bpm / 60.0 * ppq, t1 = (n.t + std::max(0.03, n.len)) * bpm / 60.0 * ppq;
        seq.addEvent(MidiMessage::noteOn(1, nn, jlimit(1.0f, 127.0f, n.vel * 110.0f) / 127.0f), t0); seq.addEvent(MidiMessage::noteOff(1, nn), t1); }
    seq.addEvent(MidiMessage::endOfTrack(), sp.lengthBars * 4 * ppq);
    seq.updateMatchedPairs(); seq.sort();
    MidiFile mf; mf.setTicksPerQuarterNote((int) ppq); mf.addTrack(seq);
    String name = File::createLegalFileName("SHAMAN FX - " + String(shamanfx::presets()[(size_t) currentPreset()].name) + " " + keyName(sp.key).replace("#", "sharp") + " " + String(sp.lengthBars) + " bars.mid");
    auto f = exportFile(name);
    if (auto out = std::unique_ptr<FileOutputStream>(f.createOutputStream())) { mf.writeTo(*out); out->flush(); }
    return f.getSize() > 0 ? f : File();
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

// ------------------------------------------------------------------ v2.8 PLAY BY KEYS voice engine
// POLY: every key its own voice. MONO: one voice, every note attacks again; with GLIDE it slides in from the last note.
// LEGATO: one voice, overlapping notes slide without a new attack (303 style); letting go of the top key goes back to the one still held.
// Each voice reads the REAL rendered note for its key; during a glide the current note is pitched (resampled) toward the target and
// lands on the target's own render with a 15 ms crossfade. Amp envelope: ATTACK -> DECAY -> SUSTAIN (held) -> RELEASE.
ShamanFXProcessor::KeyBuf ShamanFXProcessor::nearestKey(int note) const {
    for (int d = 0; d < 128; ++d) { if (note - d >= 0 && bankView[(size_t) (note - d)]) return bankView[(size_t) (note - d)];
                                    if (note + d < 128 && bankView[(size_t) (note + d)]) return bankView[(size_t) (note + d)]; }
    return nullptr;
}
void ShamanFXProcessor::keyXf(KeyVoice& v, const KeyBuf& nk, double newPos, double xfSec) {
    retire(v.old); v.old = v.kn; v.oldPos = v.pos; v.oldRate = v.rate; v.kn = nk;
    v.pos = std::min(newPos, (double) nk->a.size() - 2.0); if (nk->loop && v.pos >= (double) nk->loopB) v.pos = (double) nk->loopA;
    v.rate = std::pow(2.0, (v.pitch - nk->note) / 12.0); v.xf = v.xfLen = std::max(1, (int) (xfSec * kSr));
}
void ShamanFXProcessor::keysStopAll() {
    for (auto& k : keyVoices) if (k.active) { k.stage = 2; k.musRel = false; k.relCoef = std::exp(-6.9 / (0.04 * kSr)); k.ch.noteOff(); }
    heldCount = 0;
}
void ShamanFXProcessor::keyNoteOn(int note, float g, float vel, double off) {
    note = jlimit(0, 127, note);
    KeyBuf kn = nearestKey(note); if (!kn) return;                  // nothing rendered yet (first ~30 ms after a change)
    double startPos = 0;                                              // 2.12.1: started in the middle of a long note -> that point of the sound
    if (off > 0 && (kn->whole || kn->loop)) { startPos = off * kSr * std::pow(2.0, (note - kn->note) / 12.0);
        if (kn->loop && startPos >= (double) kn->loopB) startPos = (double) kn->loopA + std::fmod(startPos - (double) kn->loopA, (double) (kn->loopB - kn->loopA));
        else if (!kn->loop && startPos >= (double) kn->a.size() - 2) return; }   // that sound is already over at this point
    shape.noteOn();                                                   // 2.12: LFO NOTE trigger / RISE
    const double fast = std::exp(-6.9 / (0.03 * kSr));
    if (kMode == 0) {                                                 // POLY
        for (auto& v : keyVoices) if (v.active && v.note == note && v.stage < 2) { v.stage = 2; v.musRel = false; v.relCoef = fast; }
        KeyVoice* s = nullptr; for (auto& v : keyVoices) if (!v.active) { s = &v; break; }
        if (!s) { s = &keyVoices[0]; for (auto& v : keyVoices) if (v.age < s->age) s = &v; }
        retire(s->kn); retire(s->old); *s = KeyVoice(); s->kn = kn; s->note = note; s->pitch = s->target = note; s->rate = std::pow(2.0, (note - kn->note) / 12.0);
        s->gain = g; s->env = 0; s->stage = 0; s->et = 0; s->lvl0 = 0; s->musRel = false; s->active = true; s->age = ++keyAge; s->ch.prepare(kSr); s->ch.noteOn(note, vel, vcpNow); s->pos = startPos; s->srcPlayed = startPos; return; }
    // MONO / LEGATO: one voice (voice 0); anything left over from POLY fades out
    for (size_t i = 1; i < keyVoices.size(); ++i) if (keyVoices[i].active && keyVoices[i].stage < 2) { keyVoices[i].stage = 2; keyVoices[i].musRel = false; keyVoices[i].relCoef = fast; }
    for (int i = 0; i < heldCount; ++i) if (held[(size_t) i] == note) { for (int j = i; j + 1 < heldCount; ++j) held[(size_t) j] = held[(size_t) j + 1]; --heldCount; break; }
    if (heldCount < 128) held[(size_t) heldCount++] = note;
    KeyVoice& v = keyVoices[0]; const int glideN = (int) (kGlideSec * kSr);
    const bool legatoHit = kMode == 2 && v.active && v.stage < 2 && !kn->loop && v.kn && !v.kn->loop;   // 2.14.3: a 303-style slide between short notes (below)
    if (kMode == 2 && v.active && v.stage < 2 && !legatoHit) {        // LEGATO on a long sound: the same note continues, the pitch slides
        v.note = note; v.target = note; v.gain = std::max(v.gain, g);
        if (glideN > 0) v.glideStep = (v.target - v.pitch) / glideN; else { v.pitch = note; v.glideStep = 0; v.rate = std::pow(2.0, (v.pitch - v.kn->note) / 12.0); }
        return; }
    // MONO: portamento on every note. 2.14.3 LEGATO: like a 303 - only an overlapping note slides (the new note's sound, already past its
    // attack, glides up from the old pitch, so the line keeps its level); the others start on pitch
    const bool slide = v.active && glideN > 0 && (kMode == 1 || legatoHit);
    const double from = slide ? v.pitch : (double) note;
    if (legatoHit && startPos == 0) startPos = 0.003 * kSr;
    if (v.active && v.kn) { retire(v.old); v.old = v.kn; v.oldPos = v.pos; v.oldRate = v.rate; v.xf = v.xfLen = std::max(1, (int) (0.008 * kSr)); }   // 8 ms: no click on retrigger
    else { retire(v.old); retire(v.kn); v.xf = 0; v.env = 0; }
    v.kn = kn; v.pos = startPos; v.srcPlayed = startPos; v.note = note; v.target = note; v.pitch = from; v.glideStep = slide ? (note - from) / glideN : 0.0;
    if (!v.active) v.ch.prepare(kSr);
    v.rate = std::pow(2.0, (v.pitch - kn->note) / 12.0); v.gain = g; v.stage = 0; v.et = 0; v.lvl0 = v.env; v.musRel = false; v.active = true; v.age = ++keyAge; v.ch.noteOn(note, vel, vcpNow);
}
void ShamanFXProcessor::keyNoteOff(int note) {
    // 2.9.1: one-shot notes ring out (tails). 2.12.1: except a whole long sound (a riser on one long note): it ends with the note, like the WAV
    auto off = [this](KeyVoice& v) { v.ch.noteOff(); if (v.kn && v.kn->oneShot && !longWhole(*v.kn)) v.stage = 3; else { v.stage = 2; v.relCoef = kRelCoef; v.musRel = true; v.et = 0; v.lvl0 = v.env; } };
    if (kMode == 0) { for (auto& v : keyVoices) if (v.active && v.note == note && v.stage < 2) off(v); return; }
    const bool wasTop = heldCount > 0 && held[(size_t) heldCount - 1] == note;
    for (int i = 0; i < heldCount; ++i) if (held[(size_t) i] == note) { for (int j = i; j + 1 < heldCount; ++j) held[(size_t) j] = held[(size_t) j + 1]; --heldCount; break; }
    KeyVoice& v = keyVoices[0]; if (!v.active || v.stage == 2) return;
    if (heldCount > 0) { if (wasTop) { const int back = held[(size_t) heldCount - 1], glideN = (int) (kGlideSec * kSr);   // back to the key still held
            v.note = back; v.target = back; if (glideN > 0) v.glideStep = (back - v.pitch) / glideN; else { v.pitch = back; v.glideStep = 0; v.rate = std::pow(2.0, (v.pitch - v.kn->note) / 12.0); } }
        return; }
    off(v);
}
void ShamanFXProcessor::renderKeySample(float& l, float& r) {
    // 2.13: 4-point cubic (Catmull-Rom) instead of a straight line between two samples: a key played away from its own render (a
    // borrowed key, glide, pitch bend) keeps its highs and adds no grit. At the key's own pitch (rate 1, whole positions) it returns
    // the samples exactly, as before.
    auto rd = [](const KeyNote& k, double& pos, double rate, float& ol, float& orr) {
        const size_t n = k.a.size(), i = (size_t) pos;
        auto at = [&](size_t x, bool& ok) -> size_t { if (k.loop && x >= k.loopB) x = k.loopA + (x - k.loopB) % (k.loopB - k.loopA);   // across the loop seam
                                                      if (x >= n) { ok = false; return n - 1; } return x; };
        bool ok = true; const size_t i1 = at(i, ok), i2 = at(i + 1, ok);
        if (i >= n || !ok) { ol = orr = 0; return false; }
        bool ok3 = true; const size_t i0 = i > 0 ? i - 1 : i, i3 = at(i + 2, ok3);
        const float f = (float) (pos - (double) i);
        auto cr = [f](float p0, float p1, float p2, float p3) { return p1 + 0.5f * f * (p2 - p0 + f * (2.f * p0 - 5.f * p1 + 4.f * p2 - p3 + f * (3.f * (p1 - p2) + p3 - p0))); };
        ol = cr(k.a.L[i0], k.a.L[i1], k.a.L[i2], k.a.L[i3]); orr = cr(k.a.R[i0], k.a.R[i1], k.a.R[i2], k.a.R[i3]);
        pos += rate; if (k.loop && pos >= (double) k.loopB) pos -= (double) (k.loopB - k.loopA); return true; };
    for (auto& v : keyVoices) { if (!v.active) continue;
        if (v.glideStep != 0) { v.pitch += v.glideStep;
            if ((v.glideStep > 0 && v.pitch >= v.target) || (v.glideStep < 0 && v.pitch <= v.target)) { v.pitch = v.target; v.glideStep = 0; }
            v.rate = std::pow(2.0, (v.pitch - v.kn->note) / 12.0); }
        if (v.glideStep == 0 && v.xf == 0) { const KeyBuf& want = bankView[(size_t) v.note];   // land on the key's own render (or a newer render of the sound)
            if (want && want != v.kn) keyXf(v, want, v.pos, 0.015); }
        // 2.8.1: a short sound (hit, pluck, stab) repeats while its key is held - like the pads - at most once per beat
        ++v.since;
        const bool longHit = (double) v.kn->a.size() > 4.0 * kBeat && v.kn->soundLen > 0;   // 2.14: a sound longer than a bar repeats only once the key is held past its whole length
        if (!v.kn->loop && v.stage < 2 && v.xf == 0 && !longWhole(*v.kn) && !longHit) {   // 2.12.1: a whole long sound never restarts on its own
            const double endIn = ((double) v.kn->a.size() - 2 - v.pos) / std::max(1e-9, v.rate);
            if (v.since >= (long) kBeat && endIn <= 0.03 * kSr) { keyXf(v, v.kn, 0.0, 0.03); v.since = 0; } }
        // 2.14: ONE SHOT on a looping (long) key: after the note-off it plays to the end of the sound's own length, then fades - it no longer loops on forever
        v.srcPlayed += v.rate; if (v.stage == 3 && v.kn->loop && v.kn->soundLen > 0 && v.srcPlayed >= (double) v.kn->soundLen) { v.stage = 2; v.musRel = false; v.relCoef = std::exp(-6.9 / (0.06 * kSr)); }
        float vl, vr; const bool alive = rd(*v.kn, v.pos, v.rate * bendMul, vl, vr);
        if (v.xf > 0) { const float w = (float) v.xf / (float) v.xfLen, gN = std::sin(0.5f * MathConstants<float>::pi * (1 - w)), gO = std::cos(0.5f * MathConstants<float>::pi * (1 - w));
            float ol = 0, orr = 0; if (v.old) rd(*v.old, v.oldPos, v.oldRate * bendMul, ol, orr);
            vl = vl * gN + ol * gO; vr = vr * gN + orr * gO; if (--v.xf == 0) retire(v.old); }
        else if (!alive) { if (v.stage < 2 && !v.kn->loop && !longWhole(*v.kn)) { if (v.since >= (longHit ? (long) v.kn->soundLen + (long) (0.05 * kSr) : (long) kBeat)) { v.pos = 0; v.since = 0; } continue; }   // held: silent until the next beat
                           v.active = false; retire(v.kn); continue; }
        v.et += 1;   // 2.18: curves other than 0 run the Env.h shapes by time; 0 = the exact classic math
        switch (v.stage) {
            case 0: if (shamanfx::EnvCurve::flat(kCa)) v.env += kAtkStep; else v.env = v.lvl0 + (1 - v.lvl0) * shamanfx::EnvCurve::rise(v.et / kA, kCa);
                    if (v.env >= 1 || v.et >= kA) { v.env = 1; v.stage = 1; v.et = 0; v.lvl0 = 1; } break;
            case 1: case 3: if (shamanfx::EnvCurve::flat(kCd)) v.env = kSus + (v.env - kSus) * kDecCoef;      // 3 = let go of a one-shot note: it plays out
                            else v.env = kSus + (v.lvl0 - kSus) * shamanfx::EnvCurve::fall(v.et / kD, kCd, 4.6); break;
            default: if (v.musRel && !shamanfx::EnvCurve::flat(kCr)) { const double x = v.et / kR; v.env = v.lvl0 * shamanfx::EnvCurve::fall(x, kCr, 6.9); if (x >= 1) v.env = 0; }
                     else v.env *= v.relCoef;
                     if (v.env < 1e-4) { v.active = false; retire(v.kn); retire(v.old); continue; } }
        v.ch.process(vl, vr, vcpNow, lfoOctNow);                                   // v2.9: this note's own DRIVE -> FILTER + envelope
        const float gg = v.gain * (float) v.env; l += vl * gg; r += vr * gg; }   // 2.8.2: same level as the dragged WAV (was -2 dB less)
}
