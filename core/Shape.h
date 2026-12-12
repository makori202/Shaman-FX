// SHAMAN FX - live SHAPE chain (no JUCE, unit-tested): DRIVE -> FILTER (+ LFO / ENV on cutoff) -> WIDTH.
// Runs on playback (instant), and offline on DRAG TO ABLETON so the exported WAV sounds like what you hear.
// Filter: Andrew Simper (Cytomic) trapezoidal SVF - the same family of filters as Ableton's Auto Filter; stays stable
// under fast cutoff modulation and at high resonance.
#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace shamanfx {

enum FilterType { FiltLP12, FiltLP24, FiltBP, FiltHP, FiltNotch, NumFilterTypes };
enum LfoShape { LfoSine, LfoTri, LfoSawUp, LfoSawDown, LfoSquare, LfoSH, NumLfoShapes };
inline const char* filterTypeName(int t) { static const char* n[] = { "LP 12", "LP 24", "BP", "HP", "NOTCH" }; return n[std::clamp(t, 0, 4)]; }
inline const char* lfoShapeName(int s) { static const char* n[] = { "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "S&H" }; return n[std::clamp(s, 0, 5)]; }
inline double lfoBeats(int i) { static const double b[] = { 0.25, 0.5, 1, 2, 4, 8, 16 }; return b[std::clamp(i, 0, 6)]; }   // 1/16 .. 4 bars
inline const char* lfoRateName(int i) { static const char* n[] = { "1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars", "4 bars" }; return n[std::clamp(i, 0, 6)]; }

struct ShapeParams {
    int type = FiltLP12;
    double cutoff = 20000;   // Hz
    double res = 0;          // 0..1  (Q 0.5 .. 25)
    double drive = 0;        // dB 0..24
    double lfoDepth = 0;     // 0..1 = +-4 octaves on cutoff
    int lfoShape = LfoSine, lfoRate = 4;
    double envAmt = 0;       // -1..1 = +-5 octaves, retriggered by every note
    double envDecay = 0.4;   // seconds
    double width = 1;        // 0 mono .. 2 extra wide
    // the filter is "open" (bit-exact bypass) when it cannot change the sound
    bool filterOpen() const { return type == FiltLP12 && cutoff >= 19900 && lfoDepth < 1e-4 && std::fabs(envAmt) < 1e-4 && res < 1e-4; }
};

class Shape {
public:
    void prepare(double sampleRate) { sr = sampleRate; reset(); }
    void reset() { for (auto& s : st) s = Svf(); env = 0; wet = target(); smCut = std::log2(p.cutoff); smRes = p.res; freePhase = 0; shVal = 0; lastCycle = -1; }
    void set(const ShapeParams& np) { bool first = !inited; p = np; if (first) { inited = true; reset(); } }
    void trigger() { env = 1; }
    double lfoValue() const { return lastLfo; }
    // beatPos = host position in quarter notes (or < 0 when the transport is stopped: the LFO then runs free at bpm)
    void process(float& l, float& r, double beatPos, double bpm) {
        // drive
        if (p.drive > 0.05) { double g = std::pow(10.0, p.drive / 20), comp = 1 / std::sqrt(g);
            l = (float) (std::tanh(l * g) * comp); r = (float) (std::tanh(r * g) * comp); }
        // smooth parameters (log-cutoff, ~15 ms)
        const double a = 1 - std::exp(-1 / (0.015 * sr));
        smCut += (std::log2(std::max(20.0, p.cutoff)) - smCut) * a; smRes += (p.res - smRes) * a;
        wet += (target() - wet) * a;
        // modulation
        double ph;
        if (beatPos >= 0) ph = beatPos / lfoBeats(p.lfoRate);
        else { freePhase += bpm / 60.0 / lfoBeats(p.lfoRate) / sr; ph = freePhase; }
        double lfo = lfoAt(ph); lastLfo = lfo;
        env *= std::exp(-1 / (std::max(0.005, p.envDecay) * sr / 4.6));   // ~-40 dB at envDecay
        double oct = smCut + 4 * p.lfoDepth * lfo + 5 * p.envAmt * env;
        double fc = std::clamp(std::pow(2.0, oct), 20.0, sr * 0.45);
        double q = 0.5 * std::pow(50.0, smRes);                            // 0.5 .. 25
        if (wet > 1e-5) {
            float dl = l, dr = r;
            float fl = (float) filt(l, 0, fc, q), fr = (float) filt(r, 1, fc, q);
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
            case FiltLP24: { s.tick(x, g, 1 / 0.54, v1, v2); double y = v2; st[ch * 2 + 1].tick(y, g, k, v1, v2); return v2; }
            case FiltBP: s.tick(x, g, k, v1, v2); return k * v1;                                    // unity gain at the peak
            case FiltHP: s.tick(x, g, k, v1, v2); return x - k * v1 - v2;
            case FiltNotch: s.tick(x, g, k, v1, v2); return x - k * v1;
            default: s.tick(x, g, k, v1, v2); return v2;
        }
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
    double sr = 44100; ShapeParams p; bool inited = false; Svf st[4];
    double env = 0, wet = 0, smCut = 14.3, smRes = 0, freePhase = 0, shVal = 0, lastLfo = 0; int64_t lastCycle = -1;
};
} // namespace shamanfx
