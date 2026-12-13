// SHAMAN FX - live SHAPE chain (no JUCE, unit-tested): DRIVE -> FILTER (+ LFO / ENV on cutoff) -> WIDTH.
// Runs on playback (instant), and offline on DRAG TO ABLETON so the exported WAV sounds like what you hear.
// Filter: Andrew Simper (Cytomic) trapezoidal SVF - the same family of filters as Ableton's Auto Filter; stays stable
// under fast cutoff modulation and at high resonance.
#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace shamanfx {

enum FilterType { FiltLP12, FiltLP24, FiltBP, FiltHP, FiltNotch, FiltLadder, NumFilterTypes };
enum LfoShape { LfoSine, LfoTri, LfoSawUp, LfoSawDown, LfoSquare, LfoSH, NumLfoShapes };
inline const char* filterTypeName(int t) { static const char* n[] = { "LP 12", "LP 24", "BP", "HP", "NOTCH", "LADDER 303" }; return n[std::clamp(t, 0, 5)]; }
inline const char* lfoShapeName(int s) { static const char* n[] = { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "S&H" }; return n[std::clamp(s, 0, 5)]; }
inline double lfoBeats(int i) { static const double b[] = { 0.25, 0.5, 1, 2, 4, 8, 16 }; return b[std::clamp(i, 0, 6)]; }   // 1/16 .. 4 bars
inline const char* lfoRateName(int i) { static const char* n[] = { "1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars", "4 bars" }; return n[std::clamp(i, 0, 6)]; }

struct ShapeParams {
    int type = FiltLP12;
    double cutoff = 16000;   // Hz, 40 .. 16000 (v2.1: the knob covers where FX live; middle of the knob ~ 800 Hz)
    double res = 0;          // 0..1  (v2.1: Q 0.707 .. 40 on a squared curve; LADDER: feedback 0 .. 4.3 = self-oscillation)
    double drive = 0;        // dB 0..24
    double lfoDepth = 0;     // 0..1 = +-4 octaves on cutoff
    int lfoShape = LfoSine, lfoRate = 4;
    double envAmt = 0;       // -1..1 = +-5 octaves, retriggered by every note
    double envDecay = 0.4;   // seconds
    double width = 1;        // 0 mono .. 2 extra wide
    bool voiceMode = false;  // v2.9: drive + filter + envelope run per voice (VoiceChain); the master Shape only runs the LFO and WIDTH
    // the filter is "open" (bit-exact bypass) when it cannot change the sound
    bool filterOpen() const { return (type == FiltLP12 || type == FiltLP24 || type == FiltLadder) && cutoff >= 15900 && lfoDepth < 1e-4 && std::fabs(envAmt) < 1e-4 && res < 1e-4; }
};

class Shape {
public:
    void prepare(double sampleRate) { sr = sampleRate; reset(); }
    void reset() { for (auto& s : st) s = Svf(); lad[0] = Lad(); lad[1] = Lad(); env = 0; wet = target(); smCut = smCut1 = std::log2(p.cutoff); smRes = smRes1 = p.res; freePhase = 0; shVal = 0; lastCycle = -1; }
    void set(const ShapeParams& np) { bool first = !inited; p = np; if (first) { inited = true; reset(); } }
    void trigger() { env = 1; }
    double lfoValue() const { return lastLfo; }
    double currentCutoff() const { return curFc; }
    // v2.8: musical resonance curve, Q 0.707 .. 18 on an exponential path (was 0.707 .. 40 squared - far too sharp and harsh)
    static double qOf(double r) { r = std::clamp(r, 0.0, 1.0); return 0.707 * std::pow(18.0 / 0.707, std::pow(r, 1.5)); }
    // passband loss as resonance rises (like an analog filter): keeps the peak from jumping out and keeps the level steady
    static double resComp(double q) { return std::pow(0.707 / q, 0.35); }
    // analog-prototype magnitude (for the GUI curve) of the current filter at frequency f
    static double magnitude(int type, double fc, double res, double f) {
        double w = f / std::max(1.0, fc), q = qOf(res), k = 1 / q, w2 = w * w;
        auto lp2 = [&](double kk) { return 1 / std::sqrt((1 - w2) * (1 - w2) + kk * kk * w2); };
        switch (type) {
            case FiltLP24: { double q1 = 0.707 + (q - 0.707) * 0.1; return lp2(1 / q1) * lp2(k) / std::sqrt(q1 / 0.707); }
            case FiltBP: return k * w * lp2(k);
            case FiltHP: return w2 * lp2(k);
            case FiltNotch: return std::fabs(1 - w2) * lp2(k);
            case FiltLadder: { double kk = 4.3 * res; // 1 / |(1+jw)^4 + kk|
                double re = 1 - 6 * w2 + w2 * w2 + kk, im = 4 * w - 4 * w * w2; return (1 + 0.6 * kk) / std::sqrt(re * re + im * im); }
            default: return lp2(k);
        }
    }
    static double magnitudeShown(int type, double fc, double res, double f) { return magnitude(type, fc, res, f) * ((type == FiltLP12 || type == FiltLP24 || type == FiltHP) ? resComp(qOf(res)) : 1.0); }
    // beatPos = host position in quarter notes (or < 0 when the transport is stopped: the LFO then runs free at bpm)
    void process(float& l, float& r, double beatPos, double bpm) {
        if (p.voiceMode) { double ph;                                       // v2.9: LFO (read by the voices) + WIDTH only
            if (beatPos >= 0) ph = beatPos / lfoBeats(p.lfoRate); else { freePhase += bpm / 60.0 / lfoBeats(p.lfoRate) / sr; ph = freePhase; }
            lastLfo = lfoAt(ph);
            if (std::fabs(p.width - 1) > 1e-4) { double m = 0.5 * (l + r), s2 = 0.5 * (l - r) * p.width; l = (float) (m + s2); r = (float) (m - s2); }
            return; }
        // drive
        if (p.drive > 0.05) { double g = std::pow(10.0, p.drive / 20), comp = 1 / std::sqrt(g);
            l = (float) (std::tanh(l * g) * comp); r = (float) (std::tanh(r * g) * comp); }
        // smooth parameters (log-cutoff)
        // v2.8: 2-stage 35 ms glide on the knobs: a 128-step MIDI knob turns into one smooth sweep (no zipper / steps)
        const double a = 1 - std::exp(-1 / (0.0175 * sr)), aw = 1 - std::exp(-1 / (0.02 * sr));
        smCut1 += (std::log2(std::max(20.0, p.cutoff)) - smCut1) * a; smCut += (smCut1 - smCut) * a;
        smRes1 += (p.res - smRes1) * a; smRes += (smRes1 - smRes) * a;
        wet += (target() - wet) * aw;
        // modulation
        double ph;
        if (beatPos >= 0) ph = beatPos / lfoBeats(p.lfoRate);
        else { freePhase += bpm / 60.0 / lfoBeats(p.lfoRate) / sr; ph = freePhase; }
        double lfo = lfoAt(ph); lastLfo = lfo;
        env *= std::exp(-1 / (std::max(0.005, p.envDecay) * sr / 4.6));   // ~-40 dB at envDecay
        double oct = smCut + 4 * p.lfoDepth * lfo + 5 * p.envAmt * env;
        double fc = std::clamp(std::pow(2.0, oct), 20.0, sr * 0.45);
        double q = qOf(smRes);
        curFc = fc; curQ = q; curRes = smRes;
        if (wet > 1e-5) {
            float dl = l, dr = r;
            // v2.8: clean - linear below 1.0, a gentle knee only on loud resonant peaks (was a hard 2.5*tanh on everything)
            auto knee = [](double v) { double a = std::fabs(v); return a < 1.0 ? v : std::copysign(1.0 + 0.5 * std::tanh((a - 1.0) / 0.5), v); };
            const double rc = (p.type == FiltLP12 || p.type == FiltLP24 || p.type == FiltHP) ? resComp(q) : 1.0;
            float fl = (float) knee(filt(l, 0, fc, q) * rc), fr = (float) knee(filt(r, 1, fc, q) * rc);
            l = (float) (dl + (fl - dl) * wet); r = (float) (dr + (fr - dr) * wet);
        }
        if (std::fabs(p.width - 1) > 1e-4) { double m = 0.5 * (l + r), s = 0.5 * (l - r) * p.width; l = (float) (m + s); r = (float) (m - s); }
    }
private:
    struct Svf { double ic1 = 0, ic2 = 0;
        // returns v1 (band) and v2 (low); input v0
        void tick(double v0, double g, double k, double& v1, double& v2) {
            double a1 = 1 / (1 + g * (g + k)), a2 = g * a1, a3 = g * a2, v3 = v0 - ic2;
            v1 = a1 * ic1 + a2 * v3; v2 = ic2 + a2 * ic1 + a3 * v3; ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; } };
    double target() const { return p.filterOpen() ? 0.0 : 1.0; }
    double filt(double x, int ch, double fc, double q) {
        double g = std::tan(M_PI * fc / sr), k = 1 / q, v1, v2;
        Svf& s = st[ch * 2];
        switch (p.type) {
            case FiltLP24: { double q1 = 0.707 + (q - 0.707) * 0.1; s.tick(x, g, 1 / q1, v1, v2); double y = v2; st[ch * 2 + 1].tick(y, g, k, v1, v2); return v2 / std::sqrt(q1 / 0.707); }
            case FiltLadder: return ladder(x, ch, fc);
            case FiltBP: s.tick(x, g, k, v1, v2); return k * v1;                                    // unity gain at the peak
            case FiltHP: s.tick(x, g, k, v1, v2); return x - k * v1 - v2;
            case FiltNotch: s.tick(x, g, k, v1, v2); return x - k * v1;
            default: s.tick(x, g, k, v1, v2); return v2;
        }
    }
    // 4-pole transistor-ladder style low-pass (2x oversampled, tanh at the input and in every stage):
    // resonance squelches and growls like a 303 / Moog, and self-oscillates at the top.
    double ladder(double x, int ch, double fc) {
        auto& L = lad[ch]; double kk = 4.3 * curRes, out = 0;
        double g = std::tan(M_PI * std::min(fc, sr * 0.45) / (2 * sr)), G = g / (1 + g);
        for (int o = 0; o < 2; ++o) {
            double in = o == 0 ? 0.5 * (L.prevIn + x) : x;
            double u = std::tanh(in - kk * L.y[3]);
            for (int i = 0; i < 4; ++i) { double v = (u - L.s[i]) * G, y = v + L.s[i]; L.s[i] = y + v; L.y[i] = y; u = i < 3 ? std::tanh(y) : y; }
            out += L.y[3];
        }
        L.prevIn = x; return 0.5 * out * (1 + 0.6 * kk);
    }
    double lfoAt(double ph) {
        double f = ph - std::floor(ph); int64_t cyc = (int64_t) std::floor(ph);
        switch (p.lfoShape) {
            case LfoTri: return f < 0.5 ? 4 * f - 1 : 3 - 4 * f;
            case LfoSawUp: return 2 * f - 1;
            case LfoSawDown: return 1 - 2 * f;
            case LfoSquare: return f < 0.5 ? 1 : -1;
            case LfoSH: if (cyc != lastCycle) { lastCycle = cyc; uint32_t h = (uint32_t) (cyc * 2654435761u) ^ 0x9e3779b9u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
                            shVal = (h & 0xffff) / 32767.5 - 1; } return shVal;
            default: return std::sin(2 * M_PI * f);
        }
    }
    double sr = 44100; ShapeParams p; bool inited = false; Svf st[4]; struct Lad { double s[4] = {}, y[4] = {}, prevIn = 0; } lad[2]; double curFc = 16000, curQ = 0.707, curRes = 0;
    double env = 0, wet = 0, smCut = 14.3, smRes = 0, smCut1 = 14.3, smRes1 = 0, freePhase = 0, shVal = 0, lastLfo = 0; int64_t lastCycle = -1;
};
} // namespace shamanfx
