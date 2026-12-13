#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "PresetBank.h"
#include "Shape.h"
#include <array>
#include <set>
#include <memory>
#include <mutex>

class ShamanFXProcessor : public juce::AudioProcessor,
                          private juce::AudioProcessorValueTreeState::Listener,
                          private juce::AsyncUpdater,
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
    void selectPreset(int index);                     // loads the preset's sound settings into the knobs
    shamanfx::SoundParams currentSound() const;       // what the knobs say right now
    void preview() { if (previewWant.load() <= mainVersion.load()) previewWant = mainVersion.load(); previewRequest = true; }
    void stopAll() { stopRequest = true; }
    void previewPad(int p) { padPreviewMask |= (1 << p); }
    void releasePad(int p) { padReleaseMask |= (1 << p); }
    std::atomic<int> padReleaseMask { 0 };
    std::atomic<int> padPreviewMask { 0 };
    std::atomic<float> lfoView { 0 }, cutoffView { -1 };                 // for the GUI's LFO lamp
    juce::File renderToWavFile();                     // for drag & drop into Ableton
    std::array<int, numPads> pads;                    // preset index on each pad
    void assignPad(int pad, int preset) { pads[(size_t)pad] = preset; requestRender(); }
    std::set<int> favourites, hidden, disliked;      // favourites = ♥ (liked), disliked = ✕
    void toggleFavourite(int p); void toggleHidden(int p); void toggleDisliked(int p); void toggleLiked(int p);
    juce::File exportRatings();
    juce::File exportMidi();                          // the current pattern as a .mid clip (nullptr file if none)
    std::atomic<bool> hasNotes { false };
    int rootMidi() const;
    std::pair<int, int> activeCounts() const { int a = 0, b = 0; for (auto& v : voices) a += v.active; for (auto& h : hitVoices) b += h.active; return { a, b }; }   // tools
    std::shared_ptr<const shamanfx::Stereo> hitCopy() { std::lock_guard<std::mutex> l(bufLock); return hitBuf; }   // tools / tests                             // the key's root in octave 3 (Ableton C3 = 60): F# -> 66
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
    void requestRender() { renderVersion++; notify(); }
    void saveGlobalLists(); void loadGlobalLists();
    shamanfx::SoundParams padSound(int pad) const;

    static constexpr int kXfade = 1024, kLoopXf = 1536;
    struct Voice { Buffer buf, old; size_t pos = 0, oldPos = 0, played = 0, minLen = 0; int xf = 0, xfLen = 1024; float gain = 0, env = 1, relStep = 0, relSoft = 0; bool active = false, release = false, pendingRelease = false, loop = false, equalPower = false, isB = false; int source = -1, note = -1; };
    std::array<Voice, 16> voices;
    Buffer hitBuf;                                    // PLAY BY KEYS: one hit/note of the current sound (root)
    std::vector<shamanfx::Gen::NoteOut> patternNotes; // DRAG MIDI: the current pattern as notes
    struct HitVoice { Buffer buf; double pos = 0, rate = 1; float gain = 0, env = 1, rel = 0; int note = -1; bool active = false; };
    std::array<HitVoice, 24> hitVoices;
    Buffer mainBuf, mainBufB; std::array<Buffer, numPads> padBuf, padBufB;   // B = a second take (other seed): held sounds alternate A/B so the loop never repeats itself
    std::mutex bufLock;                               // guards swapping the shared_ptrs (never held while rendering)
    std::atomic<int> renderVersion { 1 }; int renderedVersion = 0;
    std::atomic<double> hostBpm { 145.0 }, sampleRateA { 44100.0 };
    std::atomic<bool> previewRequest { false }, stopRequest { false }; std::atomic<int> previewWant { 0 }, mainVersion { 0 };
    std::array<int, numPads> padVersion {}; std::array<bool, numPads> padHeldByMouse {}; bool wasPlaying = false;
    float toneS = 1.0f, toneG = 1.0f, zl[2] = { 0, 0 }, zr[2] = { 0, 0 };
    int appliedPreset = -1; bool loadingState = false;
    float volGain = 1.0f;
    shamanfx::Shape shape; bool shapeReady = false;
    shamanfx::ShapeParams shapeParams() const;
    std::unique_ptr<juce::PropertiesFile> globalProps;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShamanFXProcessor)
};
