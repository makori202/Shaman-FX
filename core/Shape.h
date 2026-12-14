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
inline const char* lfoDestName(int i) { static const char* n[] = { "CUTOFF", "VOLUME", "PAN", "CUTOFF + PAN" }; return n[std::clamp(i, 0, 3)]; }
inline const char* lfoFeelName(int i) { static const char* n[] = { "STRAIGHT", "DOTTED", "TRIPLET" }; return n[std::clamp(i, 0, 2)]; }
inline const char* lfoTrigName(int i) { static const char* n[] = { "SYNC", "NOTE" }; return n[std::clamp(i, 0, 1)]; }
inline double lfoPeriodBeats(int rate, int feel) { return lfoBeats(rate) * (feel == 1 ? 1.5 : feel == 2 ? 2.0 / 3.0 : 1.0); }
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
    // 2.12 MOTION: where the LFO goes, how it moves
    int lfoDest = 0;         // 0 CUTOFF, 1 VOLUME, 2 PAN, 3 CUTOFF + PAN
    double lfoSmooth = 0;    // 0..1: rounds the steps of SQUARE / S&H / SAW (no clicks), softens the others
    int lfoFeel = 0;         // 0 straight, 1 dotted (x1.5), 2 triplet (x2/3)
    int lfoTrig = 0;         // 0 SYNC (locked to the song), 1 NOTE (restarts with every note)
    double lfoRise = 0;      // 0..1 = fade-in over 0 .. 4 bars after a note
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
    void noteOn() { pendingNote = true; }   // 2.12: NOTE trigger + RISE start from here
    // 2.12: the LFO's move on cutoff, in octaves. Depth on a 1.5 curve (fine control low down, 4 octaves at the top) and the swing
    // moved inside 20 Hz .. 20 kHz: with the cutoff open at 16 kHz the old +-4 octaves spent half of every cycle above the top
    // of the filter, where it did nothing - now the whole swing is heard.
    static double lfoCutoffOct(const ShapeParams& sp, double cutoffHz, double lfo) {
        if (!(sp.lfoDest == 0 || sp.lfoDest == 3) || sp.lfoDepth < 1e-6) return 0;
        const double d = 4.0 * std::pow(std::clamp(sp.lfoDepth, 0.0, 1.0), 1.5), c = std::max(20.0, cutoffHz);
        const double up = std::log2(20000.0 / c), down = std::log2(c / 20.0);
        const double lo = d - down, hi = up - d;                               // the swing [off-d, off+d] must stay inside [-down, up]
        const double off = lo <= hi ? std::clamp(0.0, lo, hi) : 0.5 * (up - down);
        return off + d * lfo; }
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
        if (p.voiceMode) {                                                    // v2.9: LFO (read by the voices) + WIDTH only
            // 2.12: one clock in beats (the song's, or our own when stopped), STRAIGHT / DOTTED / TRIPLET, SYNC or NOTE trigger,
            // SMOOTH (slew), RISE (fade in after a note), and the LFO can move VOLUME and PAN too
            if (beatPos >= 0) clock = beatPos; else clock += bpm / 60.0 / sr;
            if (pendingNote) { pendingNote = false; trigBeat = clock; riseBeat = clock; if (p.lfoTrig == 1) { lastCycle = -1; } }
            const double per = lfoPeriodBeats(p.lfoRate, p.lfoFeel);
            const double ph = p.lfoTrig == 1 ? (clock - trigBeat) / per + 0.25 * (p.lfoShape == LfoSine ? 1 : 0) : clock / per;   // NOTE: a sine starts at its top
            double raw = lfoAt(ph);
            if (p.lfoSmooth > 1e-4) { const double tau = p.lfoSmooth * p.lfoSmooth * per * 60.0 / std::max(20.0, bpm) * 0.35;
                smLfo += (raw - smLfo) * (1 - std::exp(-1 / (std::max(1e-4, tau) * sr))); raw = smLfo; } else smLfo = raw;
            double rise = 1; if (p.lfoRise > 1e-4) rise = std::clamp((clock - riseBeat) / (p.lfoRise * 16.0), 0.0, 1.0);
            lastLfo = raw * rise;
            const double dep = std::clamp(p.lfoDepth, 0.0, 1.0);
            if (p.lfoDest == 1 && dep > 1e-6) { const double gv = 1 - dep * 0.5 * (1 - lastLfo); l = (float) (l * gv); r = (float) (r * gv); }   // VOLUME: dips, never louder
            if ((p.lfoDest == 2 || p.lfoDest == 3) && dep > 1e-6) { const double pan = std::clamp(lastLfo * dep, -1.0, 1.0), a = (pan + 1) * M_PI / 4;
                l = (float) (l * std::cos(a) * 1.41421356); r = (float) (r * std::sin(a) * 1.41421356); }                                          // PAN: equal power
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
    double env = 0, wet = 0, smCut = 14.3, smRes = 0, smCut1 = 14.3, smRes1 = 0, freePhase = 0, shVal = 0, lastLfo = 0, clock = 0, trigBeat = 0, riseBeat = -1e9, smLfo = 0; bool pendingNote = false; int64_t lastCycle = -1;
};
} // namespace shamanfx
