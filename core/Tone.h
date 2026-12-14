// SHAMAN FX 2.12 - live TONE, relative to the tone the sound was rendered with.
// 1.5 - 2.11 rendered every sound fully bright and then ran a 2-pole low-pass at the TONE value on top: at a preset's own TONE (~0.6)
// that cut everything above ~3.5 kHz (-10 dB at 4-8 kHz, -23 dB above 8 kHz, measured on all 22 categories) - the live sound was
// duller and muddier than the dragged WAV. Now the sound is rendered with the preset's TONE (= the WAV) and this stage only acts
// when the knob moves away from it:
//   knob below the rendered tone -> 2-pole low-pass that closes from 20 kHz towards 300 Hz (knob at 0 = 300 Hz)
//   knob above                   -> high shelf (one-pole split at 3 kHz), up to +9 dB
//   knob at the rendered tone    -> the input untouched (bit-exact)
// JUCE-free (unit-tested in tests/test_voice.cpp).
#pragma once
#include <algorithm>
#include <cmath>

namespace shamanfx {

class LiveTone {
public:
    void prepare(double sampleRate) { sr = sampleRate; reset(); }
    void reset() { zl[0] = zl[1] = zr[0] = zr[1] = 0; sl = sr2 = 0; first = true; }
    // tone, baked: 0..1 (knob value and the value the sound was rendered with)
    void process(float& l, float& r, double tone, double baked) {
        const double target = std::clamp(tone, 0.0, 1.0) - std::clamp(baked, 0.0, 1.0);
        if (first) { cur = target; first = false; }
        cur += (target - cur) * smoothA();
        if (std::fabs(cur) < 1e-5 && std::fabs(target) < 1e-5) { cur = 0; idle(l, r); return; }   // neutral: untouched
        if ((n++ & 15) == 0 || std::fabs(cur - lastCur) > 0.02) update(baked);
        double L = l, R = r;
        // darker: low-pass (its state always follows, so moving the knob never clicks); blend in over the first 2 % of travel
        const double xl = lp(L, zl), xr = lp(R, zr), wl = std::clamp(-cur * 50.0, 0.0, 1.0);
        L += (xl - L) * wl; R += (xr - R) * wl;
        // brighter: high shelf
        const double cs = 1 - std::exp(-2 * M_PI * 3000.0 / sr); sl += (l - sl) * cs; sr2 += (r - sr2) * cs;
        if (cur > 0) { const double k = std::pow(10.0, 9.0 * cur / std::max(0.05, 1 - baked) / 20.0) - 1.0; L += k * (l - sl); R += k * (r - sr2); }
        l = (float) L; r = (float) R;
    }
private:
    double sr = 44100, cur = 0, lastCur = 9, g = 1, sl = 0, sr2 = 0; double zl[2] {}, zr[2] {}; unsigned n = 0; bool first = true;
    double smoothA() const { return 1 - std::exp(-1 / (0.03 * sr)); }
    void idle(float l, float r) { zl[0] = zr[0] = 0; zl[1] = l; zr[1] = r; sl = l; sr2 = r; }   // filter states track the signal: no click when it engages
    void update(double baked) { lastCur = cur;
        const double d = std::clamp(-cur, 0.0, 1.0);                                  // how far below the rendered tone (0..1 of the knob)
        const double fc = 20000.0 * std::pow(300.0 / 20000.0, std::clamp(d / std::max(0.05, baked), 0.0, 1.0));
        g = std::tan(M_PI * std::min(fc, sr * 0.45) / sr); }
    double lp(double x, double* z) const { const double k = 1.414, a1 = 1 / (1 + g * (g + k));
        const double v3 = x - z[1], v1 = a1 * z[0] + g * a1 * v3, v2 = z[1] + g * v1; z[0] = 2 * v1 - z[0]; z[1] = 2 * v2 - z[1]; return v2; }
};

} // namespace shamanfx
