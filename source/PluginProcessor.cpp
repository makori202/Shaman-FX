#include "PluginProcessor.h"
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
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "volume", 1 }, "Volume", NormalisableRange<float>(-24, 6), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String(v, 1) + " dB"; })));
    return { p.begin(), p.end() };
}

ShamanFXProcessor::ShamanFXProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createLayout()), Thread("SHAMAN FX render") {
    auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t)i].name == n) return i; return 0; };
    pads = { find("Bubbles Goa"), find("Lasers Deep"), find("Alien Talk Twisted"), find("Acid Squiggle Goa"),
             find("UFO Floating"), find("Chirps Oriental"), find("Noise Riser 8 Bars"), find("Boom Impact Big") };
    for (auto* id : { "preset", "key", "scale", "psych", "tone", "space", "length", "sub", "variation" }) apvts.addParameterListener(id, this);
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
void ShamanFXProcessor::prepareToPlay(double sr, int) { if (sr != sampleRateA.load()) { sampleRateA = sr; requestRender(); } }

int ShamanFXProcessor::currentPreset() const { return (int) apvts.getRawParameterValue("preset")->load(); }

shamanfx::SoundParams ShamanFXProcessor::currentSound() const {
    auto v = [this](const char* id) { return apvts.getRawParameterValue(id)->load(); };
    shamanfx::SoundParams sp = shamanfx::presets()[(size_t) jlimit(0, shamanfx::numPresets() - 1, currentPreset())].sp;
    sp.key = (int) v("key"); sp.scale = (int) v("scale"); sp.psych = v("psych"); sp.tone = v("tone"); sp.space = v("space");
    sp.lengthBars = kLengths[jlimit(0, 4, (int) v("length"))]; sp.sub = v("sub") > 0.5f; sp.seed += (unsigned) v("variation") * 7919u;
    sp.bpm = hostBpm.load(); return sp;
}
shamanfx::SoundParams ShamanFXProcessor::padSound(int pad) const {   // pads play their preset as saved, in the current key
    shamanfx::SoundParams sp = shamanfx::presets()[(size_t) jlimit(0, shamanfx::numPresets() - 1, pads[(size_t) pad])].sp;
    sp.key = (int) apvts.getRawParameterValue("key")->load(); sp.bpm = hostBpm.load(); return sp;
}

void ShamanFXProcessor::selectPreset(int index) {        // message thread
    index = jlimit(0, shamanfx::numPresets() - 1, index);
    const auto& sp = shamanfx::presets()[(size_t) index].sp;
    appliedPreset = index;
    auto set = [this](const char* id, float plain) { if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(plain)); };
    set("preset", (float) index); set("scale", (float) sp.scale); set("psych", (float) sp.psych); set("tone", (float) sp.tone);
    set("space", (float) sp.space); set("sub", sp.sub ? 1.0f : 0.0f); set("variation", 0);
    int li = 0; for (int i = 0; i < 5; ++i) if (kLengths[i] == sp.lengthBars) li = i; set("length", (float) li);
    requestRender();
}
void ShamanFXProcessor::parameterChanged(const String& id, float) {
    if (id == "preset" && !loadingState) triggerAsyncUpdate();   // host automation / MIDI-mapped knob browses presets
    requestRender();
}
void ShamanFXProcessor::handleAsyncUpdate() { if (currentPreset() != appliedPreset) selectPreset(currentPreset()); }

void ShamanFXProcessor::run() {
    while (!threadShouldExit()) {
        wait(200);
        int want = renderVersion.load(); if (want == renderedVersion) continue;
        renderedVersion = want; rendering = true;
        shamanfx::Gen g(sampleRateA.load());
        auto main = std::make_shared<shamanfx::Stereo>(g.render(currentSound()));
        { std::lock_guard<std::mutex> l(bufLock); mainBuf = main; }
        for (int p = 0; p < numPads && !threadShouldExit(); ++p) {
            if (renderVersion.load() != want) break;                 // settings changed again: start over
            auto b = std::make_shared<shamanfx::Stereo>(g.render(padSound(p)));
            std::lock_guard<std::mutex> l(bufLock); padBuf[(size_t) p] = b;
        }
        rendering = false;
    }
}

void ShamanFXProcessor::processBlock(AudioBuffer<float>& buffer, MidiBuffer& midi) {
    ScopedNoDenormals nd;
    buffer.clear();
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto b = pos->getBpm())
        if (std::abs(*b - hostBpm.load()) > 0.01 && *b > 20 && *b < 400) { hostBpm = *b; requestRender(); }

    auto startVoice = [this](Buffer b, float gain) {
        if (!b) return;
        for (auto& v : voices) if (!v.active) { v.buf = std::move(b); v.pos = 0; v.gain = gain; v.active = true; return; }
        voices[0].buf = std::move(b); voices[0].pos = 0; voices[0].gain = gain; voices[0].active = true;   // steal
    };
    std::unique_lock<std::mutex> lk(bufLock, std::try_to_lock);   // never block the audio thread
    const int n = buffer.getNumSamples();
    struct Ev { int t; Buffer b; float g; };
    std::array<Ev, 64> evs; size_t ne = 0;                         // fixed size: no allocation on the audio thread
    auto push = [&](int t, const Buffer& b, float g) { if (ne < evs.size()) evs[ne++] = { t, b, g }; };
    if (lk.owns_lock()) {
        if (previewRequest.exchange(false)) { push(0, mainBuf, 1.0f); mainFlash = 6; }
        int mask = padPreviewMask.exchange(0);
        for (int p = 0; p < numPads; ++p) if (mask & (1 << p)) { push(0, padBuf[(size_t) p], 1.0f); padFlash[(size_t) p] = 6; }
        for (const auto m : midi) {
            auto msg = m.getMessage(); if (!msg.isNoteOn()) continue;
            int note = msg.getNoteNumber(); float g = 0.5f + 0.5f * msg.getVelocity() / 127.0f;
            if (note >= firstPadNote && note < firstPadNote + numPads) { int p = note - firstPadNote; push(m.samplePosition, padBuf[(size_t) p], g); padFlash[(size_t) p] = 6; }
            else { push(m.samplePosition, mainBuf, g); mainFlash = 6; }
        }
        lk.unlock();
    }
    const float target = Decibels::decibelsToGain(apvts.getRawParameterValue("volume")->load());
    float* L = buffer.getWritePointer(0); float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    size_t e = 0;
    for (int i = 0; i < n; ++i) {
        while (e < ne && evs[e].t <= i) { startVoice(evs[e].b, evs[e].g); ++e; }
        volGain += (target - volGain) * 0.001f;
        float l = 0, r = 0;
        for (auto& v : voices) { if (!v.active) continue;
            if (v.pos >= v.buf->size()) { v.active = false; continue; }
            l += v.buf->L[v.pos] * v.gain; r += v.buf->R[v.pos] * v.gain; ++v.pos; }
        l *= volGain; r *= volGain;
        auto sc = [](float x) { float a = std::abs(x); return a < 0.9f ? x : std::copysign(0.9f + 0.099f * std::tanh((a - 0.9f) / 0.099f), x); };
        L[i] = sc(l); if (R) R[i] = sc(r); else L[i] = sc(0.5f * (l + r));
    }
}

File ShamanFXProcessor::renderToWavFile() {
    auto sp = currentSound();
    shamanfx::Gen g(48000); auto s = g.render(sp);
    String name = String(shamanfx::presets()[(size_t) currentPreset()].name) + " " + keyName(sp.key) + " " + String(roundToInt(sp.bpm)) + "bpm";
    name = File::createLegalFileName("SHAMAN FX - " + name + ".wav");
    auto dir = File::getSpecialLocation(File::tempDirectory).getChildFile("SHAMAN FX"); dir.createDirectory();
    auto f = dir.getChildFile(name); f.deleteFile();
    AudioBuffer<float> b(2, (int) s.size()); b.copyFrom(0, 0, s.L.data(), (int) s.size()); b.copyFrom(1, 0, s.R.data(), (int) s.size());
    WavAudioFormat wav;
    if (auto out = std::unique_ptr<FileOutputStream>(f.createOutputStream()))
        if (auto w = std::unique_ptr<AudioFormatWriter>(wav.createWriterFor(out.get(), 48000, 2, 24, {}, 0))) { out.release(); w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples()); }
    return f;
}

void ShamanFXProcessor::toggleFavourite(int p) { if (!favourites.erase(p)) favourites.insert(p); saveGlobalLists(); }
void ShamanFXProcessor::toggleHidden(int p) { if (!hidden.erase(p)) hidden.insert(p); saveGlobalLists(); }
static String setToString(const std::set<int>& s) { StringArray a; for (int i : s) a.add(String(i)); return a.joinIntoString(","); }
static std::set<int> stringToSet(const String& t) { std::set<int> s; for (auto& x : StringArray::fromTokens(t, ",", "")) if (x.isNotEmpty()) s.insert(x.getIntValue()); return s; }
void ShamanFXProcessor::saveGlobalLists() {   // favourites and hidden follow you into every project
    globalProps->setValue("favourites", setToString(favourites)); globalProps->setValue("hidden", setToString(hidden)); globalProps->saveIfNeeded();
}
void ShamanFXProcessor::loadGlobalLists() { favourites = stringToSet(globalProps->getValue("favourites")); hidden = stringToSet(globalProps->getValue("hidden")); }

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
