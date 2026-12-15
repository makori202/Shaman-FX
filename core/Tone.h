// SHAMAN FX - live TONE, relative to the tone the sound was rendered with.
// Below baked tone: 2-pole Butterworth low-pass closing smoothly from 20 kHz to 300 Hz.
// Above baked tone: 2-pole Butterworth high-shelf at 6.5 kHz for silky air without 3 kHz harshness.
// At baked tone: bit-exact bypass.
// JUCE-free (unit-tested in tests/test_voice.cpp).
#pragma once
#include <algorithm>
#include <cmath>

namespace shamanfx {

class LiveTone {
public:
    void prepare(double sampleRate) {
        sr = sampleRate;
        reset();
    }

    void reset() {
        zl[0] = zl[1] = zr[0] = zr[1] = 0.0;
        shL[0] = shL[1] = shR[0] = shR[1] = 0.0;
        cur = 0.0;
        lastCur = 9.0;
        n = 0;
        first = true;
    }

    void process(float& l, float& r, double tone, double baked) {
        const double target = std::clamp(tone, 0.0, 1.0) - std::clamp(baked, 0.0, 1.0);
        if (first) {
            cur = target;
            first = false;
        }
        cur += (target - cur) * smoothA();
        if (std::fabs(cur) < 1e-5 && std::fabs(target) < 1e-5) {
            cur = 0.0;
            idle(l, r);
            return;
        }
        if ((n++ & 15) == 0 || std::fabs(cur - lastCur) > 0.01) {
            update(baked);
        }
        double L = l;
        double R = r;

        const double xl = lp(L, zl);
        const double xr = lp(R, zr);
        const double wl = std::clamp(-cur * 50.0, 0.0, 1.0);
        L += (xl - L) * wl;
        R += (xr - R) * wl;

        const double slOut = shelf(L, shL);
        const double srOut = shelf(R, shR);
        const double wh = std::clamp(cur * 50.0, 0.0, 1.0);
        L += (slOut - L) * wh;
        R += (srOut - R) * wh;

        l = (float) L;
        r = (float) R;
    }

private:
    static constexpr double kPi = 3.14159265358979323846;
    double sr = 44100.0;
    double cur = 0.0;
    double lastCur = 9.0;
    double g = 1.0;
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    double zl[2] {}, zr[2] {};
    double shL[2] {}, shR[2] {};
    unsigned n = 0;
    bool first = true;

    double smoothA() const {
        return 1.0 - std::exp(-1.0 / (0.03 * sr));
    }

    void idle(float l, float r) {
        zl[0] = zr[0] = 0.0;
        zl[1] = l;
        zr[1] = r;
        shL[0] = shL[1] = 0.0;
        shR[0] = shR[1] = 0.0;
    }

    void update(double baked) {
        lastCur = cur;
        const double d = std::clamp(-cur, 0.0, 1.0);
        const double fc = 20000.0 * std::pow(300.0 / 20000.0, std::clamp(d / std::max(0.05, baked), 0.0, 1.0));
        g = std::tan(kPi * std::min(fc, sr * 0.45) / sr);

        const double boostDb = cur > 0.0 ? 8.5 * std::clamp(cur / std::max(0.05, 1.0 - baked), 0.0, 1.0) : 0.0;
        const double A = std::pow(10.0, boostDb / 40.0);
        const double w0 = 2.0 * kPi * std::min(6500.0, sr * 0.42) / sr;
        const double cw = std::cos(w0);
        const double sw = std::sin(w0);
        const double alpha = sw * 0.5 * std::sqrt(2.0);
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;

        const double a0 = (A + 1.0) - (A - 1.0) * cw + twoSqrtAAlpha;
        b0 = (A * ((A + 1.0) + (A - 1.0) * cw + twoSqrtAAlpha)) / a0;
        b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * cw)) / a0;
        b2 = (A * ((A + 1.0) + (A - 1.0) * cw - twoSqrtAAlpha)) / a0;
        a1 = (2.0 * ((A - 1.0) - (A + 1.0) * cw)) / a0;
        a2 = ((A + 1.0) - (A - 1.0) * cw - twoSqrtAAlpha) / a0;
    }

    double lp(double x, double* z) const {
        const double k = 1.41421356237;
        const double a1l = 1.0 / (1.0 + g * (g + k));
        const double v3 = x - z[1];
        const double v1 = a1l * z[0] + g * a1l * v3;
        const double v2 = z[1] + g * v1;
        z[0] = 2.0 * v1 - z[0];
        z[1] = 2.0 * v2 - z[1];
        return v2;
    }

    double shelf(double x, double* z) const {
        const double y = b0 * x + z[0];
        z[0] = b1 * x - a1 * y + z[1];
        z[1] = b2 * x - a2 * y;
        return y;
    }
};

} // namespace shamanfx
