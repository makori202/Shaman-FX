// SHAMAN FX 2.11 - live FX rack (real time, every control smooth to automate in Ableton, nothing re-renders).
// Order: DRIVE -> PHASER -> DELAY -> REVERB -> DUCK. Each module has an ON switch; OFF = the sound passes untouched (bit-exact).
//  - DRIVE: TAPE (tanh), FOLD (wave folder), CRUSH (bit depth + sample-rate reduction); level-matched, with a TONE low-pass and MIX.
//  - PHASER: 6 all-pass stages swept by a tempo-synced LFO, FEEDBACK, MIX; left/right LFOs 90 degrees apart (stereo swirl).
//  - DELAY: tempo-synced ping-pong (1/16 .. 1/2, dotted), FEEDBACK, a band-pass TONE inside the feedback loop (echoes get darker or thinner
//           as they repeat - the psy "throw"), MIX.
//  - REVERB: 8-line feedback delay network (Hadamard mix, lightly modulated), SIZE, DAMP, MIX, FREEZE (infinite wash, no new input).
//  - DUCK: kick-synced volume dip on every beat (DEPTH, RELEASE as a part of the beat) - FX make room for the kick.
// JUCE-free so it is unit-tested in CI (tests/test_fxrack.cpp).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace shamanfx {

struct FxParams {
    bool drvOn = false; int drvType = 0; double drvAmt = 0.3, drvTone = 1.0, drvMix = 1.0;              // amt 0..1, tone 0..1 (1 = open)
    bool phaOn = false; int phaRate = 3; double phaDepth = 0.7, phaFb = 0.4, phaMix = 0.5;              // rate index into syncBeats
    bool dlyOn = false; int dlyTime = 3; double dlyFb = 0.45, dlyTone = 0.5, dlyMix = 0.3;               // tone 0 dark .. 0.5 neutral .. 1 thin
    bool revOn = false; double revSize = 0.6, revDamp = 0.4, revMix = 0.25; bool revFreeze = false;
    bool duckOn = false; double duckDepth = 0.6, duckRel = 0.5;                                          // depth 0..1 (-0..-24 dB), release 0..1 of a beat
    bool anyOn() const { return drvOn || phaOn || dlyOn || revOn || duckOn; }
};
inline const char* drvTypeName(int t) { static const char* n[] = { "TAPE", "FOLD", "CRUSH" }; return n[std::clamp(t, 0, 2)]; }
inline double syncBeats(int i) { static const double b[] = { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0, 4.0, 8.0 }; return b[std::clamp(i, 0, 7)]; }   // in beats
inline const char* syncName(int i) { static const char* n[] = { "1/16", "1/8", "1/8 D", "1/4", "1/4 D", "1/2", "1 bar", "2 bars" }; return n[std::clamp(i, 0, 7)]; }

class FxRack {
public:
    void prepare(double sampleRate) {
        sr = sampleRate; const size_t maxD = (size_t) (sr * 2.2) + 8; dl[0].assign(maxD, 0.0f); dl[1].assign(maxD, 0.0f); dw = 0;
        static const double base[8] = { 0.0297, 0.0371, 0.0411, 0.0437, 0.0491, 0.0533, 0.0577, 0.0617 };
        for (int k = 0; k < 8; ++k) { fdnLen[k] = (size_t) (base[k] * sr * 1.6); fdn[k].assign(fdnLen[k] + 8, 0.0f); fdnPos[k] = 0; fdnLp[k] = 0; }
        reset();
    }
    void reset() { for (auto& c : dl) std::fill(c.begin(), c.end(), 0.0f); for (auto& f : fdn) std::fill(f.begin(), f.end(), 0.0f);
                   for (auto& a : ap) a = {}; phaFbL = phaFbR = 0; holdL = holdR = 0; holdN = 0; dlyLpL = dlyLpR = dlyHpL = dlyHpR = 0; drvLpL = drvLpR = 0; rIn = rOut = 1e-4; duckG = 1; }

    // beatPos: position in beats (host transport) or < 0 when stopped (the rack then runs its own clock at bpm)
    void process(float& l, float& r, const FxParams& p, double beatPos, double bpm) {
        if (!p.anyOn()) return;
        if (beatPos < 0) { freeBeat += bpm / 60.0 / sr; beatPos = freeBeat; } else freeBeat = beatPos;
        smooth(p, bpm);
        double L = l, R = r;
        if (p.drvOn) drive(L, R, p);
        if (p.phaOn) phaser(L, R, p, beatPos);
        if (p.dlyOn) delay(L, R, p);
        if (p.revOn) reverb(L, R, p);
        if (p.duckOn) duck(L, R, p, beatPos);
        l = (float) L; r = (float) R;
    }

private:
    double sr = 44100, freeBeat = 0;
    // smoothed values (no zipper when automated)
    double sDrv = 0.3, sDlyT = 0, sDlyFb = 0.45, sDlyMix = 0.3, sRevMix = 0.25, sRevSize = 0.6, sPhaMix = 0.5, sDuck = 0.6, sDrvMix = 1;
    void smooth(const FxParams& p, double bpm) {
        const double a = 1 - std::exp(-1 / (0.03 * sr)), at = 1 - std::exp(-1 / (0.12 * sr));
        sDrv += (p.drvAmt - sDrv) * a; sDrvMix += (p.drvMix - sDrvMix) * a; sDlyFb += (p.dlyFb - sDlyFb) * a; sDlyMix += (p.dlyMix - sDlyMix) * a;
        sRevMix += (p.revMix - sRevMix) * a; sRevSize += (p.revSize - sRevSize) * a; sPhaMix += (p.phaMix - sPhaMix) * a; sDuck += (p.duckDepth - sDuck) * a;
        const double want = std::min(syncBeats(p.dlyTime) * 60.0 / std::max(40.0, bpm) * sr, (double) dl[0].size() - 4);
        if (sDlyT <= 0) sDlyT = want; sDlyT += (want - sDlyT) * at;      // delay time glides (tape-like) instead of clicking
    }
    // ---- DRIVE
    double drvLpL = 0, drvLpR = 0, holdL = 0, holdR = 0, rIn = 1e-4, rOut = 1e-4; int holdN = 0;
    void drive(double& L, double& R, const FxParams& p) {
        const double g = std::pow(10.0, sDrv * 30 / 20), dryL = L, dryR = R;   // up to +30 dB
        double yl, yr;
        switch (p.drvType) {
            case 1: { auto fold = [](double x) { return std::sin(x * 1.5707963); }; yl = fold(L * g * 0.6); yr = fold(R * g * 0.6); break; }
            case 2: { const int hold = 1 + (int) (sDrv * 15); const double q = std::pow(2.0, 12 - 9 * sDrv);   // 12 bit -> 3 bit, sr / 1 .. / 16
                      if (holdN++ % hold == 0) { holdL = std::round(L * q) / q; holdR = std::round(R * q) / q; } yl = holdL; yr = holdR; break; }
            default: yl = std::tanh(L * g); yr = std::tanh(R * g);
        }
        const double a = 1 - std::exp(-1 / (0.08 * sr));                              // level matching: dirtier, not louder / quieter
        rIn += (dryL * dryL + dryR * dryR - rIn) * a; rOut += (yl * yl + yr * yr - rOut) * a;
        const double comp = std::clamp(std::sqrt((rIn + 1e-9) / (rOut + 1e-9)), 0.05, 2.0); yl *= comp; yr *= comp;
        if (p.drvTone < 0.999) { const double fc = 500 * std::pow(36.0, p.drvTone), c = 1 - std::exp(-2 * M_PI * fc / sr);
            drvLpL += (yl - drvLpL) * c; drvLpR += (yr - drvLpR) * c; yl = drvLpL; yr = drvLpR; }
        L = dryL + (yl - dryL) * sDrvMix; R = dryR + (yr - dryR) * sDrvMix;
    }
    // ---- PHASER
    struct Ap { double z = 0; double tick(double x, double a) { const double y = -a * x + z; z = x + a * y; return y; } };
    std::array<Ap, 12> ap {}; double phaFbL = 0, phaFbR = 0;
    void phaser(double& L, double& R, const FxParams& p, double beat) {
        const double ph = beat / syncBeats(p.phaRate) * 2 * M_PI;
        auto coef = [&](double lfo) { const double f = 200 * std::pow(30.0, 0.5 + 0.5 * lfo * p.phaDepth), t = std::tan(M_PI * std::min(f, sr * 0.45) / sr); return (t - 1) / (t + 1); };
        const double aL = coef(std::sin(ph)), aR = coef(std::cos(ph));
        double xl = L + phaFbL * p.phaFb * 0.9, xr = R + phaFbR * p.phaFb * 0.9;
        for (int k = 0; k < 6; ++k) { xl = ap[(size_t) k].tick(xl, aL); xr = ap[(size_t) k + 6].tick(xr, aR); }
        phaFbL = xl; phaFbR = xr;
        L = L * (1 - 0.5 * sPhaMix) + xl * 0.5 * sPhaMix; R = R * (1 - 0.5 * sPhaMix) + xr * 0.5 * sPhaMix;   // mix 100% = half dry + half shifted = deep notches
    }
    // ---- DELAY (ping-pong)
    std::array<std::vector<float>, 2> dl; size_t dw = 0; double dlyLpL = 0, dlyLpR = 0, dlyHpL = 0, dlyHpR = 0;
    double readDl(int ch, double d) const { const size_t n = dl[(size_t) ch].size(); double rp = (double) dw - d; while (rp < 0) rp += (double) n;
        const size_t i0 = (size_t) rp % n, i1 = (i0 + 1) % n; const double f = rp - std::floor(rp); return dl[(size_t) ch][i0] * (1 - f) + dl[(size_t) ch][i1] * f; }
    void delay(double& L, double& R, const FxParams& p) {
        const double eL = readDl(0, sDlyT), eR = readDl(1, sDlyT);
        // tone inside the loop: below 0.5 darker (low-pass), above 0.5 thinner (high-pass)
        const double lpF = p.dlyTone < 0.5 ? 700 * std::pow(20.0, p.dlyTone * 2) : 16000, hpF = p.dlyTone > 0.5 ? 60 * std::pow(25.0, (p.dlyTone - 0.5) * 2) : 30;
        const double cl = 1 - std::exp(-2 * M_PI * lpF / sr), ch = 1 - std::exp(-2 * M_PI * hpF / sr);
        dlyLpL += (eL - dlyLpL) * cl; dlyLpR += (eR - dlyLpR) * cl; dlyHpL += (dlyLpL - dlyHpL) * ch; dlyHpR += (dlyLpR - dlyHpR) * ch;
        const double fL = dlyLpL - dlyHpL, fR = dlyLpR - dlyHpR, fb = std::min(0.95, sDlyFb);
        const double mono = 0.5 * (L + R);
        dl[0][dw] = (float) std::tanh(mono + fR * fb);      // ping-pong: the left line is fed by the right echoes and vice versa
        dl[1][dw] = (float) std::tanh(fL * fb);
        dw = (dw + 1) % dl[0].size();
        L += eL * sDlyMix; R += eR * sDlyMix;
    }
    // ---- REVERB (FDN 8)
    std::array<std::vector<float>, 8> fdn; std::array<size_t, 8> fdnLen {}, fdnPos {}; std::array<double, 8> fdnLp {};
    void reverb(double& L, double& R, const FxParams& p) {
        std::array<double, 8> o {};
        for (int k = 0; k < 8; ++k) { const size_t len = std::max<size_t>(16, (size_t) (fdnLen[(size_t) k] * (0.45 + 0.55 * sRevSize)));
            o[(size_t) k] = fdn[(size_t) k][(fdnPos[(size_t) k] + fdn[(size_t) k].size() - len) % fdn[(size_t) k].size()]; }
        // Hadamard 8x8 (fast), normalised
        auto had = [](std::array<double, 8>& v) { for (int h = 1; h < 8; h <<= 1) for (int i = 0; i < 8; i += h << 1) for (int j = i; j < i + h; ++j) { const double a = v[(size_t) j], b = v[(size_t) j + h]; v[(size_t) j] = a + b; v[(size_t) j + h] = a - b; }
            for (auto& x : v) x *= 0.35355339; };
        std::array<double, 8> m = o; had(m);
        const double t60 = 0.6 + 7.0 * sRevSize * sRevSize, damp = 0.15 + 0.8 * p.revDamp;
        const double in = p.revFreeze ? 0.0 : 0.5 * (L + R), side = p.revFreeze ? 0.0 : 0.5 * (L - R);
        for (int k = 0; k < 8; ++k) { const double len = (double) fdnLen[(size_t) k] * (0.45 + 0.55 * sRevSize);
            const double g = p.revFreeze ? 0.9999 : std::pow(10.0, -3.0 * len / sr / t60);
            const double c = p.revFreeze ? 1.0 : 1 - std::exp(-2 * M_PI * (18000 * (1 - damp) + 800) / sr);
            fdnLp[(size_t) k] += (m[(size_t) k] - fdnLp[(size_t) k]) * c;
            fdn[(size_t) k][fdnPos[(size_t) k]] = (float) (fdnLp[(size_t) k] * g + (k & 1 ? in - side : in + side) * 0.35);
            fdnPos[(size_t) k] = (fdnPos[(size_t) k] + 1) % fdn[(size_t) k].size(); }
        const double wl = (o[0] + o[2] + o[4] + o[6]) * 0.5, wr = (o[1] + o[3] + o[5] + o[7]) * 0.5;
        const double dry = p.revFreeze ? 1.0 - sRevMix : 1.0 - 0.5 * sRevMix;
        L = L * dry + wl * sRevMix; R = R * dry + wr * sRevMix;
    }
    // ---- DUCK (kick-synced)
    double duckG = 1;
    void duck(double& L, double& R, const FxParams& p, double beat) {
        const double f = beat - std::floor(beat), rel = std::max(0.05, p.duckRel);   // 0 at every beat (the kick)
        const double depth = std::pow(10.0, -24.0 * sDuck / 20);
        const double target = f < rel ? depth + (1 - depth) * std::pow(f / rel, 1.6) : 1.0;
        duckG += (target - duckG) * (target < duckG ? 0.25 : 0.02);                  // 2-3 ms dip, smooth recovery
        L *= duckG; R *= duckG;
    }
};

} // namespace shamanfx
