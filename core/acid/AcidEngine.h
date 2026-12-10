// SHAMAN ACID - engine: MIDI handling (mono, last-note priority, 303 slide/tie rules), tune, output stage.
// No JUCE here so it can be unit-tested in CI. The JUCE plugin only forwards parameters and MIDI events.
//
// Note rules (written down so PsyMidi can follow them):
//   * SLIDE  : a new note that starts while another note is still held (overlap in the piano roll) glides to it
//              without retriggering the envelopes.
//   * TIE    : the same pitch held longer = one long note (draw one long note).
//   * Repeated same-pitch notes that only touch (end == start) are separate notes, each with its own attack.
//   * ACCENT : velocity >= accentThreshold (default 100).
//   * Releasing a key while another is still held glides back to the held key (legato, no retrigger).
#pragma once
#include "AcidVoice.h"
#include <array>
#include <atomic>

namespace shaman {

struct EngineParams {          // plugin-level parameters (the 9 controls)
    double cutoff = 0.42, resonance = 0.72, envMod = 1.0, decaySec = 0.25, accent = 1.0, drive = 1.6;
    int waveform = 0;          // 0 SAW, 1 SQR
    double tuneSemis = 0.0;    // -12..+12
    double volumeDb = 0.0;     // -36..+6
};

class AcidEngine {
public:
    static constexpr double kOutputTrim = 0.5;     // core peaks ~1.05 -> default patch peaks about -6 dBFS
    static constexpr double kCeiling = 0.92;       // soft ceiling start: nothing reaches 0 dBFS
    int accentThreshold = 100;

    void prepare(double sampleRate) {
        sr = sampleRate; voice.prepare(sr); stack.fill(0); counts.fill(0); top = 0;
        dcR = std::exp(-2 * M_PI * 5.0 / sr); dcX = dcY = 0;
        volSm = std::exp(-1 / (0.02 * sr)); vol = target(); lastHz = 0;
        voice.setParams(toVoice(p)); voice.setWaveform(p.waveform);
    }
    int latencySamples() const { return voice.latencySamples(); }
    void setParams(const EngineParams& np) {
        bool tuneChanged = np.tuneSemis != p.tuneSemis; p = np;
        voice.setParams(toVoice(p)); voice.setWaveform(p.waveform);
        if (tuneChanged && top > 0) voice.noteOn(hz(stack[top - 1]), false, true);   // retune held note smoothly
    }
    void noteOn(int note, int velocity) {
        if (note < 0 || note > 127) return;
        bool accent = velocity >= accentThreshold;
        if (counts[note] > 0) {                       // same pitch pressed again: retrigger, no slide
            counts[note]++; remove(note); push(note);
            voice.noteOn(hz(note), accent, false); return;
        }
        bool legato = top > 0;
        counts[note] = 1; push(note);
        voice.noteOn(hz(note), accent, legato);
    }
    void noteOff(int note) {
        if (note < 0 || note > 127 || counts[note] == 0) return;
        if (--counts[note] > 0) return;
        bool wasCurrent = top > 0 && stack[top - 1] == note;
        remove(note);
        if (top == 0) { voice.noteOff(); return; }
        if (wasCurrent) voice.noteOn(hz(stack[top - 1]), false, true);   // glide back to the still-held key
    }
    void allNotesOff() { counts.fill(0); top = 0; voice.noteOff(); }

    // one output sample
    double renderSample() {
        double y = voice.renderSample();
        double d = y - dcX + dcR * dcY; dcX = y; dcY = d;                   // DC blocker (~5 Hz)
        vol = target() + (vol - target()) * volSm;
        double o = d * kOutputTrim * vol;
        double a = std::fabs(o);                                          // soft ceiling, identity below 0.92
        if (a > kCeiling) o = std::copysign(kCeiling + (0.999 - kCeiling) * std::tanh((a - kCeiling) / (0.999 - kCeiling)), o);
        meter = std::max(a, meter * 0.9995);
        return o;
    }
    // UI read-outs (audio thread writes, GUI reads)
    int currentNote() const { return top > 0 ? stack[top - 1] : -1; }
    bool gateOn() const { return voice.isGateOn(); }
    bool sliding() const { return voice.isSliding(); }
    bool accentOn() const { return voice.isAccent(); }
    double meterLevel() const { return meter; }
private:
    static AcidParams toVoice(const EngineParams& e) {
        AcidParams a; a.cutoff = e.cutoff; a.resonance = e.resonance; a.envMod = e.envMod;
        a.decaySec = e.decaySec; a.accent = e.accent; a.drive = e.drive; return a;
    }
    double hz(int note) const { return 440.0 * std::pow(2.0, (note - 69 + p.tuneSemis) / 12.0); }
    double target() const { return std::pow(10.0, p.volumeDb / 20.0); }
    void push(int n) { if (top < 128) stack[top++] = n; }
    void remove(int n) { int j = 0; for (int i = 0; i < top; ++i) if (stack[i] != n) stack[j++] = stack[i]; top = j; }
    AcidVoice voice; EngineParams p; double sr = 44100;
    std::array<int, 128> stack{}; std::array<int, 128> counts{}; int top = 0;
    double dcR = 0.9993, dcX = 0, dcY = 0, vol = 1, volSm = 0.999, lastHz = 0, meter = 0;
};
} // namespace shaman
