// SHAMAN FX v2.9 - the per-voice synth chain: DRIVE -> FILTER (with its own ADSR envelope, keytracking, velocity) per note.
// Every note gets its own filter and its own filter envelope (a chord blooms note by note; a new key never re-snaps the others).
//
// Filters (zero-delay-feedback / TPT, the method used by modern synths, after Zavalishin "The Art of VA Filter Design" and Simper/Cytomic):
//  - LP12 / BP / HP / NOTCH: Cytomic state-variable filter.
//  - LP24: two cascaded SVFs (Butterworth when resonance is 0, resonance on the second stage).
//  - LADDER 303: 4-pole TPT ladder, feedback solved instantaneously (resonance stays in tune with cutoff), tanh on the feedback sum.
// DRIVE: tanh saturation with automatic level matching (turning drive up makes it dirtier, not quieter).
// Coefficients are recomputed every 16 samples from a log-domain cutoff (no zipper noise), JUCE-free so it is unit-tested here.
#pragma once
#include "Env.h"
#include <algorithm>
#include <cmath>

namespace shamanfx {

struct VoiceChainParams {
    int type = 0;              // FilterType (Shape.h order): LP12, LP24, BP, HP, NOTCH, LADDER
    double cutoff = 16000;     // Hz (knob)
    double res = 0;            // 0..1
    double drive = 0;          // dB 0..24
    double envAmt = 0;         // -1..1 = +-6 octaves at full velocity
    double fA = 0.005, fD = 0.4, fS = 0.0, fR = 0.4;   // filter envelope (s, s, level, s)
    double cA = 0, cD = 0, cR = 0;                     // 2.18 curves (Env.h), 0 = the classic shapes
    double keytrack = 0.0;     // 0..1 (1 = cutoff follows the keys exactly)
    double velFilt = 0.0;      // 0..1: how much a soft hit shrinks the envelope
    // open = the sound exactly as rendered: a low-pass all the way up, or (2.10.1) a high-pass all the way down
    bool open() const { return (((type == 0 || type == 1 || type == 5) && cutoff >= 15900) || (type == 3 && cutoff <= 41)) && res < 1e-4 && std::fabs(envAmt) < 1e-4 && drive < 0.05; }
};

class VoiceChain {
public:
    void prepare(double sampleRate) { sr = sampleRate; reset(); }
    void reset() { for (auto& s : st) s = {}; lad[0] = lad[1] = {}; env = 0; stage = 0; et = 0; lvl0 = 0; wet = 0; cnt = 0; rIn = rOut = 1e-4; lastOct = 14; started = false; }
    // note: MIDI note (keytracking around middle C); vel 0..1
    void noteOn(int note, double vel, const VoiceChainParams& p) { key = note; velo = vel; stage = 1; env = std::min(env, 1.0); et = 0; lvl0 = env;
        if (!started) { smCut = std::log2(std::max(20.0, p.cutoff)); started = true; }
        if (wet == 0 && !p.open()) wet = 1;      // a fresh voice starts fully filtered (no fade-in of the filter)
        cnt = 0; }
    void noteOff() { if (stage > 0 && stage < 3) { stage = 3; et = 0; lvl0 = env; } }
    int stageNow() const { return stage; }                     // 2.18 for the live dots: 1 attack, 2 decay / sustain, 3 release
    double stageSec() const { return et / sr; }
    double envValue() const { return env; }
    double cutoffNow() const { return std::exp2(lastOct); }

    // lfoOct: modulation in octaves from the global LFO (already scaled by depth)
    void process(float& l, float& r, const VoiceChainParams& p, double lfoOct) {
        // envelope (linear attack, exponential decay / release) - always runs so it is ready if the filter opens later
        switch (stage) {   // 2.18: a curve other than 0 runs the shape from Env.h by time; 0 = the exact classic math
            case 1: et += 1; if (EnvCurve::flat(p.cA)) env += 1.0 / (std::max(0.0005, p.fA) * sr);
                    else env = lvl0 + (1 - lvl0) * EnvCurve::rise(et / (std::max(0.0005, p.fA) * sr), p.cA);
                    if (env >= 1 || et >= std::max(0.0005, p.fA) * sr) { env = 1; stage = 2; et = 0; lvl0 = 1; } break;
            case 2: et += 1; if (EnvCurve::flat(p.cD)) env = p.fS + (env - p.fS) * std::exp(-4.6 / (std::max(0.005, p.fD) * sr));
                    else env = p.fS + (lvl0 - p.fS) * EnvCurve::fall(et / (std::max(0.005, p.fD) * sr), p.cD, 4.6); break;
            case 3: et += 1; if (EnvCurve::flat(p.cR)) { env *= std::exp(-6.9 / (std::max(0.005, p.fR) * sr)); if (env < 1e-6) { env = 0; stage = 0; } }
                    else { const double x = et / (std::max(0.005, p.fR) * sr); env = lvl0 * EnvCurve::fall(x, p.cR, 6.9); if (x >= 1) { env = 0; stage = 0; } } break;
            default: break; }
        const bool isOpen = p.open() && std::fabs(lfoOct) < 1e-6;
        wet += ((isOpen ? 0.0 : 1.0) - wet) * (1 - std::exp(-1 / (0.02 * sr)));
        if (wet < 1e-6 && isOpen) { wet = 0; return; }                      // bit-exact bypass: the sound exactly as rendered
        if ((cnt++ & 15) == 0) update(p, lfoOct);
        float dl = l, dr = r;
        double xl = l, xr = r;
        if (p.drive > 0.05) {                                                // drive with automatic level matching
            const double g = std::pow(10.0, p.drive / 20);
            const double yl = std::tanh(xl * g), yr = std::tanh(xr * g);
            const double a = 1 - std::exp(-1 / (0.08 * sr));
            rIn += (xl * xl + xr * xr - rIn) * a; rOut += (yl * yl + yr * yr - rOut) * a;
            const double comp = std::clamp(std::sqrt((rIn + 1e-9) / (rOut + 1e-9)), 0.05, 1.5);
            xl = yl * comp; xr = yr * comp; }
        double yl2, yr2;
        if (p.type == 5) { yl2 = ladder(xl, 0); yr2 = ladder(xr, 1); }
        else { yl2 = svfOut(p.type, xl, 0); yr2 = svfOut(p.type, xr, 1); }
        // safety only: a soft ceiling far above normal levels (resonance peaks stay audible; this just stops runaway at max Q)
        auto safe = [](double v) { const double a = std::fabs(v); return a < 2.0 ? v : std::copysign(2.0 + std::tanh(a - 2.0), v); };
        l = (float) (dl + (safe(yl2) - dl) * wet); r = (float) (dr + (safe(yr2) - dr) * wet);
    }

    static double qOf(double r) { r = std::clamp(r, 0.0, 1.0); return 0.707 * std::pow(25.0 / 0.707, std::pow(r, 1.4)); }   // Q 0.707 .. 25
    static double kOf(double r) { r = std::clamp(r, 0.0, 1.0); return 4.1 * std::pow(r, 1.2); }                          // ladder: 4 = self-oscillation
    // what the GUI draws (analog prototype magnitude at f for cutoff fc)
    static double magnitude(int type, double fc, double res, double f) {
        const double w = f / fc, q = qOf(res);
        auto lp2 = [&](double qq) { return 1 / std::sqrt(std::pow(1 - w * w, 2) + std::pow(w / qq, 2)); };
        switch (type) {
            case 1: return lp2(0.541) * lp2(std::max(1.307, q));
            case 2: return (w / q) / std::sqrt(std::pow(1 - w * w, 2) + std::pow(w / q, 2));
            case 3: return w * w * lp2(q);
            case 4: return std::fabs(1 - w * w) * lp2(q);
            case 5: { const double k = kOf(res); double re = 1, im = 0;   // (1+jw)^-4 with feedback k
                      double a = 1, b = w; double r2 = a * a - b * b, i2 = 2 * a * b; double r4 = r2 * r2 - i2 * i2, i4 = 2 * r2 * i2; re = r4 + k; im = i4;
                      return (1 + 0.6 * k) / std::sqrt(re * re + im * im); }
            default: return lp2(q);
        }
    }

private:
    struct Svf { double ic1 = 0, ic2 = 0; };
    struct Lad { double s[4] = { 0, 0, 0, 0 }; };
    Svf st[4]; Lad lad[2];
    double et = 0, lvl0 = 0;   // 2.18 samples in this stage, level when it began
    double sr = 44100, env = 0, velo = 1, wet = 0, rIn = 1e-4, rOut = 1e-4, lastOct = 14, smCut = 14; bool started = false;
    int stage = 0, key = 60; unsigned cnt = 0;
    // coefficients
    double g = 0.5, k1 = 1.4, k2 = 1.4, a1a = 0, a2a = 0, a3a = 0, a1b = 0, a2b = 0, a3b = 0, G = 0.3, kl = 0, comp = 1;

    void update(const VoiceChainParams& p, double lfoOct) {
        const double depth = p.envAmt * (1.0 - p.velFilt * (1.0 - velo));
        if (!started) { smCut = std::log2(std::max(20.0, p.cutoff)); started = true; }
        smCut += (std::log2(std::max(20.0, p.cutoff)) - smCut) * (1 - std::exp(-16.0 / (0.03 * sr)));   // 30 ms knob glide (MIDI steps -> one sweep)
        double oct = smCut + p.keytrack * (key - 60) / 12.0 + 6.0 * depth * env + lfoOct;
        oct = std::clamp(oct, std::log2(20.0), std::log2(std::min(20000.0, sr * 0.45)));
        lastOct = oct;
        const double fc = std::exp2(oct);
        g = std::tan(M_PI * fc / sr);
        const double q = qOf(p.res);
        if (p.type == 1) { k1 = 1 / 0.541; k2 = 1 / std::max(1.307, q); } else { k1 = 1 / q; k2 = k1; }
        a1a = 1 / (1 + g * (g + k1)); a2a = g * a1a; a3a = g * a2a;
        a1b = 1 / (1 + g * (g + k2)); a2b = g * a1b; a3b = g * a2b;
        G = g / (1 + g); kl = kOf(p.res); comp = 1 + 0.6 * kl;            // ladder: keep the bass when resonance rises (like a real 303-ish ladder)
    }
    // one Cytomic SVF tick: returns lp, bp, hp
    static void tick(Svf& s, double v0, double k, double a1, double a2, double a3, double& lp, double& bp, double& hp) {
        const double v3 = v0 - s.ic2, v1 = a1 * s.ic1 + a2 * v3, v2 = s.ic2 + a2 * s.ic1 + a3 * v3;
        s.ic1 = 2 * v1 - s.ic1; s.ic2 = 2 * v2 - s.ic2; lp = v2; bp = v1; hp = v0 - k * v1 - v2; }
    double svfOut(int type, double x, int ch) {
        double lp, bp, hp; tick(st[ch], x, k1, a1a, a2a, a3a, lp, bp, hp);
        switch (type) {
            case 1: { double lp2, bp2, hp2; tick(st[2 + ch], lp, k2, a1b, a2b, a3b, lp2, bp2, hp2); return lp2; }
            case 2: return bp * k1;            // band-pass, unity at the peak
            case 3: return hp;
            case 4: return lp + hp;
            default: return lp;
        }
    }
    // 4-pole TPT ladder, zero-delay feedback solved per sample: y4 = (G^4 u + S) with u = x - k*y4  ->  closed form; tanh on u
    double ladder(double x, int ch) {
        Lad& L = lad[ch]; const double G2 = G * G, G4 = G2 * G2, h = 1 - G;          // one TPT pole: y = G*x + (1-G)*s
        const double S1 = L.s[0] * h, S2 = L.s[1] * h, S3 = L.s[2] * h, S4 = L.s[3] * h;
        const double Sig = G * G2 * S1 + G2 * S2 + G * S3 + S4;
        double u = (x * comp - kl * Sig) / (1 + kl * G4);
        u = std::tanh(u);                                                  // the ladder's growl - and it can never blow up
        double in = u;
        for (int i = 0; i < 4; ++i) { const double v = (in - L.s[i]) * G, y = v + L.s[i]; L.s[i] = y + v; in = y; }
        return in;
    }
};

} // namespace shamanfx
