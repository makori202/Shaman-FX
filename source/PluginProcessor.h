#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "PresetBank.h"
#include "Shape.h"
#include "../core/VoiceChain.h"
#include "../core/FxRack.h"
#include "../core/Tone.h"
#include <array>
#include <set>
#include <memory>
#include <mutex>
#include <thread>

class ShamanFXProcessor : public juce::AudioProcessor,
                          private juce::AudioProcessorValueTreeState::Listener,
                          private juce::AsyncUpdater,
                          private juce::Timer,
                          private juce::Thread {
public:
    using Buffer = std::shared_ptr<const shamanfx::Stereo>;
    static constexpr int numPads = 8, firstPadNote = 36;   // MiniLab mkII pads 1-8 send notes 36-43

    ShamanFXProcessor();
    ~ShamanFXProcessor() override;
    void prepareToPlay(double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SHAMAN FX"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // ---- used by the GUI (message thread)
    int currentPreset() const;
    double bakedTone() const { return shamanfx::presets()[(size_t) juce::jlimit(0, shamanfx::numPresets() - 1, currentPreset())].sp.tone; }   // 2.12: the TONE the sound is rendered with
    void selectPreset(int index);                     // loads the preset's sound settings into the knobs
    shamanfx::SoundParams currentSound() const;       // what the knobs say right now
    std::shared_ptr<const shamanfx::Stereo> mainCopy() { std::lock_guard<std::mutex> l(bufLock); return mainBuf; }   // what plays
    std::shared_ptr<const shamanfx::Stereo> viewCopy() { std::lock_guard<std::mutex> l(bufLock); return mainView ? mainView : mainBuf; }   // 2.14 GUI waveform: the whole sound
    static void cropSound(shamanfx::Stereo& s, size_t lenN, double st, double en, bool pad, double sr);
    static void makeHit(shamanfx::Stereo& s, double hitSec, double sr);   // 2.15 HIT
    double hitSec() const;
    std::pair<double, double> cropMarks() const;
    shamanfx::VoiceChainParams chainParams() const;   // v2.9 per-voice chain (public: the GUI draws its effect)
    shamanfx::FxParams fxParams() const;               // 2.11 live FX rack
    bool mainReady() const { return mainVersion.load() >= renderVersion.load(); }   // tools
    void preview() { previewWant = std::max(previewWant.load(), renderVersion.load()); previewRequest = true; }   // v2.8: waits for the sound you just asked for (NEW SOUND / NEW NOTES used to play the old one first)
    void stopAll() { stopRequest = true; }
    void previewPad(int p) { padPreviewMask |= (1 << p); }
    void releasePad(int p) { padReleaseMask |= (1 << p); }
    std::atomic<int> padReleaseMask { 0 };
    std::atomic<int> padPreviewMask { 0 };
    std::atomic<float> riseView { -1 }; std::atomic<int> riseClick { 0 };   // 2.12 RISE: progress for the GUI (-1 idle, -0.5 waiting for the bar), GO / STOP clicks
    std::atomic<float> lfoView { 0 }, cutoffView { -1 }, playPosView { -1 };
    struct EnvDot { std::atomic<int> st { -1 }; std::atomic<float> t { 0 }, lv { 0 }; };   // 2.18 live dots on the envelope graphs
    std::array<EnvDot, 8> ampDot, filtDot;   // playPosView: where the newest playing note is in its sound (0..1), -1 = silent                 // for the GUI's LFO lamp
    juce::File renderToWavFile();                     // for drag & drop into Ableton
    std::array<int, numPads> pads;                    // preset index on each pad
    void assignPad(int pad, int preset) { pads[(size_t)pad] = preset; requestRender(); }
    std::set<int> favourites, hidden, disliked;      // favourites = ♥ (liked), disliked = ✕
    void toggleFavourite(int p); void toggleHidden(int p); void toggleDisliked(int p); void toggleLiked(int p);
    juce::File exportRatings();
    juce::File exportMidi();
    static juce::File exportFile(const juce::String& legalName);   // a new, never-overwritten file in Documents/SHAMAN FX/Exports                          // the current pattern as a .mid clip (nullptr file if none)
    std::atomic<bool> hasNotes { false };
    // 2.14 MY SOUNDS: your own sounds - the preset + NEW NOTES / NEW SOUND + every knob, saved as a file in Documents/SHAMAN FX/My Sounds
    static juce::File mySoundsDir();
    juce::Array<juce::File> mySounds() const;          // newest first
    juce::File saveMySound(const juce::String& name);  // returns the file (or File() if it failed)
    bool loadMySound(const juce::File& f);
    juce::String mySoundName;                          // the MY SOUND that is loaded right now ("" = a factory preset)
    int rootMidi() const;
    bool loopWanted(int preset) const;               // v2.8 LOOP on and the preset is not a transition
    std::pair<int, int> activeCounts() const { int a = 0, b = 0; for (auto& v : voices) a += v.active; for (auto& k : keyVoices) b += k.active; return { a, b }; }   // tools
    std::shared_ptr<const shamanfx::Stereo> hitCopy(int note = -1);   // tools / tests: the rendered key note (-1 = root)                             // the key's root in octave 3 (Ableton C3 = 60): F# -> 66
    std::array<std::atomic<int>, numPads> padFlash {};
    std::atomic<int> mainFlash { 0 };
    std::atomic<bool> rendering { false }, hasPattern { true };   // hasPattern: the current sound has notes NEW NOTES can change
    bool padReady() { std::lock_guard<std::mutex> l(bufLock); return padBuf[numPads - 1] != nullptr && padBufB[numPads - 1] != nullptr; }
    int activeVoiceCount() const { int c = 0; for (auto& v : voices) c += v.active; return c; }   // for tests
    double bpm() const { return hostBpm.load(); }
    static juce::String keyName(int k);
private:
    void parameterChanged(const juce::String& id, float) override;
    void handleAsyncUpdate() override;
    void run() override;                              // render thread
    // 2.13: buffers are never freed on the audio thread. The audio thread hands a buffer it lets go of to this queue (a move, no
    // freeing); a timer on the message thread frees them. A long riser is several MB - freeing it mid-block could click.
    struct Retire { std::array<std::shared_ptr<const void>, 1024> slot; std::atomic<uint32_t> w { 0 }, r { 0 }; } retireQ;
    template <class T> void retire(std::shared_ptr<T>& p) {
        if (!p) return;
        if (p.use_count() > 1) { p.reset(); return; }                                     // someone else still holds it: no free here
        const uint32_t w = retireQ.w.load(std::memory_order_relaxed);
        if (w - retireQ.r.load(std::memory_order_acquire) < retireQ.slot.size()) { retireQ.slot[w % retireQ.slot.size()] = std::shared_ptr<const void>(std::move(p)); retireQ.w.store(w + 1, std::memory_order_release); }
        else p.reset(); }
    void drainRetired() { uint32_t r = retireQ.r.load(std::memory_order_relaxed); const uint32_t w = retireQ.w.load(std::memory_order_acquire);
        while (r != w) { retireQ.slot[r % retireQ.slot.size()].reset(); ++r; } retireQ.r.store(r, std::memory_order_release); }
    void timerCallback() override { drainRetired();
        for (int k = 0; k < 8; ++k) { const float v = macroCc[(size_t) k].exchange(-1.0f);          // 2.13: a MiniLab knob moved -> the macro parameter (Ableton sees it)
            if (v >= 0) if (auto* q = apvts.getParameter("macro" + juce::String(k + 1))) { q->beginChangeGesture(); q->setValueNotifyingHost(v); q->endChangeGesture(); } }
        // 2.14: DRIVE TAPE / FOLD runs oversampled and delays the sound by 48 samples - tell Ableton, so its delay compensation lines it up with the kick
        const bool os = apvts.getRawParameterValue("fxdrv_on")->load() > 0.5f && (int) apvts.getRawParameterValue("fxdrv_type")->load() != 2;
        const int lat = os ? shamanfx::Os4::latency() : 0; if (lat != getLatencySamples()) setLatencySamples(lat); }
    std::array<std::atomic<float>, 8> macroCc;        // 2.13: latest MiniLab CC per macro (-1 = none), written by the audio thread
    std::vector<float> scLevel;                       // 2.13: sidechain level per sample of the current block
    std::array<double, 128> noteStartPpq {};          // 2.13: where each note really started (survives note-off / stop: Ableton sends note-off when you stop or jump)
    void requestRender() { renderVersion++; notify(); }
    void saveGlobalLists(); void loadGlobalLists();
    shamanfx::SoundParams padSound(int pad) const;

    static constexpr int kXfade = 1024, kLoopXf = 1536;
    struct Voice { Buffer buf, old; size_t pos = 0, oldPos = 0, played = 0, minLen = 0; int xf = 0, xfLen = 1024; float gain = 0, env = 1, relStep = 0, relSoft = 0; bool active = false, release = false, pendingRelease = false, loop = false, equalPower = false, isB = false, seamless = false; int source = -1, note = -1;
                   shamanfx::VoiceChain ch; double adsr = 0; int astage = 0; double et = 0, lvl0 = 0, relT = 0; bool musRel = false; };   // 2.18 et: samples in this stage   // v2.9: own filter chain + amp A/D/S
    std::array<Voice, 16> voices;
    std::vector<shamanfx::Gen::NoteOut> patternNotes; // DRAG MIDI: the current pattern as notes
    // v2.8 PLAY BY KEYS: a bank of real notes (each key rendered by the engine at its pitch) + an instrument-style voice engine
    struct KeyNote { shamanfx::Stereo a; size_t loopA = 0, loopB = 0, soundLen = 0; bool loop = false, oneShot = false, whole = false; int note = 60; };   // whole: the entire sound on one note (no pattern); 2.14 soundLen: a looping key in ONE SHOT ends there
    using KeyBuf = std::shared_ptr<const KeyNote>;
    static KeyBuf makeKeyNote(shamanfx::Stereo&& h, int note, double sr, double barSec, bool oneShot = false, bool whole = false, size_t soundLen = 0);
    bool longWhole(const KeyNote& k) const { return k.whole && (double) k.a.size() > 6.0 * kBeat; }   // 2.12.1: a whole transition longer than 1.5 bars
    static KeyBuf makeLongKey(shamanfx::Stereo&& r, int note, double sr, size_t soundLen = 0);
    std::unique_ptr<juce::ThreadPool> keyPool { std::make_unique<juce::ThreadPool>(juce::jlimit(1, 4, (int) std::thread::hardware_concurrency() - 2)) };
    void renderKeyBank(shamanfx::Gen& g, int want);
    std::array<KeyBuf, 128> keyBank, bankView;        // keyBank: written by the render thread (bufLock); bankView: the audio thread's copy
    struct KeyVoice { KeyBuf kn, old; double pos = 0, oldPos = 0, rate = 1, oldRate = 1, pitch = 60, target = 60, glideStep = 0, env = 0, relCoef = 0.999;
                      int xf = 0, xfLen = 1, stage = 0, note = -1; long since = 0; double srcPlayed = 0; float gain = 0; bool active = false; uint64_t age = 0; shamanfx::VoiceChain ch;
                      double et = 0, lvl0 = 0; bool musRel = false; };   // 2.18
    std::array<KeyVoice, 24> keyVoices; std::array<int, 128> held {}; int heldCount = 0; uint64_t keyAge = 0;
    double kA = 441, kD = 17640, kR = 17640, kCa = 0, kCd = 0, kCr = 0;   // 2.18
    double kAtkStep = 0.01, kDecCoef = 0.999, kSus = 1, kRelCoef = 0.999, kGlideSec = 0.08, kSr = 44100, kBeat = 18000; int kMode = 0;
    KeyBuf nearestKey(int note) const;
    void keyNoteOn(int note, float g, float vel, double off = 0); void keyNoteOff(int note); void renderKeySample(float& l, float& r); void keysStopAll();
    void keyXf(KeyVoice& v, const KeyBuf& nk, double newPos, double xfSec);
    void publishEnvDots();
    Buffer mainBuf, mainBufB, mainView; std::array<Buffer, numPads> padBuf, padBufB;   // B = a second take (other seed): held sounds alternate A/B so the loop never repeats itself
    std::mutex bufLock;                               // guards swapping the shared_ptrs (never held while rendering)
    std::atomic<int> renderVersion { 1 }; int renderedVersion = 0;
    std::atomic<double> hostBpm { 145.0 }, sampleRateA { 44100.0 };
    std::atomic<bool> previewRequest { false }, stopRequest { false }; std::atomic<int> previewWant { 0 }, mainVersion { 0 };
    std::array<int, numPads> padVersion {}; std::array<bool, numPads> padHeldByMouse {}; bool wasPlaying = false;
    shamanfx::LiveTone liveTone;   // 2.12
    bool riseParamPrev = false, riseByParam = false, rollPrev = false; double expectPpq = -1e9; int tailBarsLast = 0;
    int appliedPreset = -1; bool loadingState = false;
    float volGain = 1.0f;
    shamanfx::Shape shape; bool shapeReady = false;
    shamanfx::ShapeParams shapeParams() const;
    shamanfx::FxRack fx; bool fxReady = false;
    shamanfx::VoiceChainParams vcpNow; double lfoOctNow = 0, bendSemis = 0, bendMul = 1;
    std::unique_ptr<juce::PropertiesFile> globalProps;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShamanFXProcessor)
};
