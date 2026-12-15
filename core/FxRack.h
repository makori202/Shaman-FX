// SHAMAN FX - live FX rack (real time, every control smooth to automate in Ableton, nothing re-renders).
// Order: RISE -> DRIVE -> PHASER -> DELAY -> REVERB -> DUCK. Each module has an ON switch; all OFF (and no tail left) = the sound passes
// untouched (bit-exact).
//  - RISE (2.12): press GO and the playing sound turns into an accelerating glitch riser over 2 / 4 / 8 / 16 bars, ending on the bar
//          line: it repeats slices of the sound - 1/4, then 1/8, 1/16, 1/32, 1/64 - and every repeat is pitched higher than the one before
//          (up to +PITCH semitones at the end). Starts on the next bar (or right away when pressed just after a bar line / transport
//          stopped). Fresh material is grabbed every bar, so the riser follows what is playing.
//  - DRIVE: TAPE (tanh), FOLD (wave folder), CRUSH (bit depth + sample-rate reduction); level-matched, TONE low-pass (12 dB), MIX.
//          2.12: TAPE and FOLD run 4x oversampled (Kaiser FIR), so the new harmonics no longer fold back as inharmonic grit.
//  - PHASER: 6 all-pass stages swept by a tempo-synced LFO, CENTER (2.12), FEEDBACK (now soft-limited), MIX; L/R LFOs 90 degrees apart.
//  - DELAY: tempo-synced ping-pong, FEEDBACK (2.12: clean until loud, then soft), band-pass TONE inside the loop, DUCK (2.12: the echoes
//          step back while the sound plays and bloom in the gaps), MIX.
//  - REVERB: 8-line FDN. 2.12: PRE-DELAY, LOW CUT on what goes in (no mud), 4 diffusion all-passes before the network (smooth attack,
//          no flutter) and slowly modulated lines (no metallic ring). SIZE, DAMP, MIX, FREEZE.
//  - DUCK: kick-synced volume dip on every beat (DEPTH, RELEASE as a part of the beat). 2.13: SIDECHAIN = follows the real kick
//          coming into the plugin's sidechain input instead (falls back to the beat when nothing arrives there for 2 seconds).
// 2.12: switching a module on / off never clicks (15 ms ramps), and DELAY / REVERB tails ring out when switched off - like a send.
// JUCE-free so it is unit-tested in CI (tests/test_fxrack.cpp).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace shamanfx {

struct FxParams {
    bool drvOn = false; int drvType = 0; double drvAmt = 0.3, drvTone = 1.0, drvMix = 1.0;              // amt 0..1, tone 0..1 (1 = open)
    bool phaOn = false; int phaRate = 3; double phaDepth = 0.7, phaFb = 0.4, phaMix = 0.5, phaCenter = 0.5;   // rate index into syncBeats
    bool dlyOn = false; int dlyTime = 3; double dlyFb = 0.45, dlyTone = 0.5, dlyMix = 0.3, dlyDuck = 0;  // tone 0 dark .. 0.5 neutral .. 1 thin
    bool revOn = false; double revSize = 0.6, revDamp = 0.4, revMix = 0.25, revPre = 20, revLowCut = 200; bool revFreeze = false;   // pre ms, low cut Hz
    bool duckOn = false; double duckDepth = 0.6, duckRel = 0.5;                                          // depth 0..1 (-0..-24 dB), release 0..1 of a beat
    bool duckSc = false;                                                                                 // 2.13: DUCK follows the sidechain (the real kick)
    int riseBars = 8; double risePitch = 12;                                                             // RISE: length, semitones at the end
    bool anyOn() const { return drvOn || phaOn || dlyOn || revOn || duckOn; }
};
inline const char* drvTypeName(int t) { static const char* n[] = { "TAPE", "FOLD", "CRUSH" }; return n[std::clamp(t, 0, 2)]; }
inline double syncBeats(int i) { static const double b[] = { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0, 4.0, 8.0 }; return b[std::clamp(i, 0, 7)]; }   // in beats
inline const char* syncName(int i) { static const char* n[] = { "1/16", "1/8", "1/8 D", "1/4", "1/4 D", "1/2", "1 bar", "2 bars" }; return n[std::clamp(i, 0, 7)]; }

// 4x oversampler: polyphase Kaiser-windowed sinc (192 taps, ~80 dB), one per channel
class Os4 {
public:
    void prepare() {
        h.assign(N, 0.0f); const double fc = 0.11, beta = 8.0; const int T = N - 3;   // 193 taps: delay 96 + 96 oversampled = 48 samples                        // cutoff in cycles / oversampled sample (base Nyquist = 0.125)
        auto i0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
        double sum = 0;
        for (int i = 0; i < T; ++i) { const double m = i - (T - 1) / 2.0, sinc = m == 0 ? 2 * fc : std::sin(2 * M_PI * fc * m) / (M_PI * m);
            const double w = i0(beta * std::sqrt(std::max(0.0, 1 - std::pow(2.0 * i / (T - 1) - 1, 2)))) / i0(beta); h[(size_t) i] = (float) (sinc * w); sum += sinc * w; }
        for (auto& v : h) v = (float) (v / sum);
        xin.assign(N / 4, 0.0f); up.assign(N, 0.0f); ui = 0; xi = 0;
    }
    void reset() { std::fill(xin.begin(), xin.end(), 0.0f); std::fill(up.begin(), up.end(), 0.0f); }
    template <typename F> double process(double x, F&& f) {
        xin[xi] = (float) x; xi = (xi + 1) % xin.size();
        for (int k = 0; k < 4; ++k) {                                                 // upsample: phase k of the zero-stuffed input
            double y = 0; size_t j = xi; for (int t = 0; t < N / 4; ++t) { j = j == 0 ? xin.size() - 1 : j - 1; y += h[(size_t) (4 * t + k)] * xin[j]; }
            up[ui] = (float) f(4.0 * y); ui = (ui + 1) % up.size(); }
        double o = 0; size_t j = ui; for (int t = 0; t < N; ++t) { j = j == 0 ? up.size() - 1 : j - 1; o += h[(size_t) t] * up[j]; }   // decimate
        return o;
    }
    static constexpr int latency() { return 48; }   // base-rate samples
private:
    static constexpr int N = 196; std::vector<float> h, xin, up; size_t ui = 0, xi = 0;
};

class FxRack {
public:
    void prepare(double sampleRate) {
        sr = sampleRate; const size_t maxD = (size_t) (sr * 2.2) + 8; dl[0].assign(maxD, 0.0f); dl[1].assign(maxD, 0.0f); dw = 0;
        static const double base[8] = { 0.0297, 0.0371, 0.0411, 0.0437, 0.0491, 0.0533, 0.0577, 0.0617 };
        for (int k = 0; k < 8; ++k) { fdnLen[k] = (size_t) (base[k] * sr * 1.6); fdn[k].assign(fdnLen[k] + 64, 0.0f); fdnPos[k] = 0; fdnLp[k] = 0; }
        static const double dif[4] = { 0.00322, 0.00243, 0.00859, 0.00628 };
        for (int k = 0; k < 4; ++k) { const size_t n = std::max<size_t>(8, (size_t) (dif[k] * sr)); apM[k].assign(n, 0.0f); apS[k].assign(n, 0.0f); apPos[k] = 0; }
        pre[0].assign((size_t) (0.26 * sr) + 4, 0.0f); pre[1].assign(pre[0].size(), 0.0f); preW = 0;
        ring[0].assign((size_t) (8.0 * sr), 0.0f); ring[1].assign(ring[0].size(), 0.0f);
        osL.prepare(); osR.prepare();
        reset();
    }
    void reset() { for (auto& c : dl) std::fill(c.begin(), c.end(), 0.0f); for (auto& f : fdn) std::fill(f.begin(), f.end(), 0.0f);
                   for (auto& a : apM) std::fill(a.begin(), a.end(), 0.0f); for (auto& a : apS) std::fill(a.begin(), a.end(), 0.0f);
                   for (auto& c : pre) std::fill(c.begin(), c.end(), 0.0f); for (auto& c : ring) std::fill(c.begin(), c.end(), 0.0f);
                   for (auto& a : ap) a = {}; phaFbL = phaFbR = 0; holdL = holdR = 0; holdN = 0; dlyLpL = dlyLpR = dlyHpL = dlyHpR = 0; drvLp = {}; rIn = rOut = 1e-4; duckG = 1;
                   eDrv = ePha = eDly = eRev = eDuck = 0; dlyTail = revTail = 0; dlyEnv = 0; hp = {}; osL.reset(); osR.reset();
                   riseState = 0; riseMix = 0; ringN = 0; fresh = true; dlyQuiet = 0; }

    // RISE control (audio thread): go = start (on the next bar), cancel = back to the dry sound
    void riseGo() { riseCmd = 1; }
    void riseCancel() { riseCmd = 2; }
    // -1 idle, -0.5 waiting for the bar line, 0..1 how far the riser is
    double riseProgress() const { return riseState == 0 ? -1.0 : riseState == 1 ? -0.5 : riseU; }

    // beatPos: position in beats (host transport) or < 0 when stopped (the rack then runs its own clock at bpm)
    // scLevel: the sidechain's level at this sample (|L| / |R| peak), or < 0 when the plugin has no sidechain input
    void process(float& l, float& r, const FxParams& p, double beatPos, double bpm, double scLevel = -1.0) {
        if (fresh) { eDrv = p.drvOn; ePha = p.phaOn; eDly = p.dlyOn; eRev = p.revOn; eDuck = p.duckOn; }   // a fresh rack (DRAG WAV, first block): what is on IS on - no fade-in eating the first hit
        const bool rising = riseState != 0 || riseMix > 0 || riseCmd == 1;
        const bool busy = p.anyOn() || eDrv + ePha + eDly + eRev + eDuck > 0 || dlyTail > 0 || revTail > 0;
        if (!busy && !rising) { riseCmd = 0; if (ringN) ringN = 0; freeBeat = beatPos >= 0 ? beatPos : freeBeat; return; }   // bit-exact bypass
        const bool stopped = beatPos < 0;
        if (stopped) { freeBeat += bpm / 60.0 / sr; beatPos = freeBeat; } else freeBeat = beatPos;
        smooth(p, bpm);
        double L = l, R = r;
        if (rising) rise(L, R, p, beatPos, bpm, stopped);
        const double ramp = 1.0 / (0.015 * sr);
        auto step = [&](double& e, bool on) { e = on ? std::min(1.0, e + ramp) : std::max(0.0, e - ramp); };
        step(eDrv, p.drvOn); step(ePha, p.phaOn); step(eDly, p.dlyOn); step(eRev, p.revOn); step(eDuck, p.duckOn);
        if (eDrv > 0) { double a = L, b = R; drive(a, b, p); L += (a - L) * eDrv; R += (b - R) * eDrv; }
        if (ePha > 0) { double a = L, b = R; phaser(a, b, p, beatPos); L += (a - L) * ePha; R += (b - R) * ePha; }
        if (eDly > 0 || dlyTail > 0) delay(L, R, p);
        if (eRev > 0 || revTail > 0) reverb(L, R, p);
        if (eDuck > 0) { double a = L, b = R; duck(a, b, p, beatPos, scLevel); L += (a - L) * eDuck; R += (b - R) * eDuck; }
        l = (float) L; r = (float) R;
    }

private:
    double sr = 44100, freeBeat = 0;
    double eDrv = 0, ePha = 0, eDly = 0, eRev = 0, eDuck = 0;   // on/off ramps
    // smoothed values (no zipper when automated)
    double sDrv = 0.3, sDlyT = 0, sDlyFb = 0.45, sDlyMix = 0.3, sRevMix = 0.25, sRevSize = 0.6, sPhaMix = 0.5, sDuck = 0.6, sDrvMix = 1, sPre = 0, sPhaC = 0.5, sDlyDuck = 0; bool fresh = true;
    void smooth(const FxParams& p, double bpm) {
        double a = 1 - std::exp(-1 / (0.03 * sr)), at = 1 - std::exp(-1 / (0.12 * sr));
        if (fresh) { a = at = 1; fresh = false; }                                    // the first sample starts at the settings (no glide in)
        sDrv += (p.drvAmt - sDrv) * a; sDrvMix += (p.drvMix - sDrvMix) * a; sDlyFb += (p.dlyFb - sDlyFb) * a; sDlyMix += (p.dlyMix - sDlyMix) * a;
        sRevMix += (p.revMix - sRevMix) * a; sRevSize += (p.revSize - sRevSize) * a; sPhaMix += (p.phaMix - sPhaMix) * a; sDuck += (p.duckDepth - sDuck) * a;
        sPhaC += (p.phaCenter - sPhaC) * a; sDlyDuck += (p.dlyDuck - sDlyDuck) * a;
        const double want = std::min(syncBeats(p.dlyTime) * 60.0 / std::max(40.0, bpm) * sr, (double) dl[0].size() - 4);
        sDlyT += (want - sDlyT) * at;      // delay time glides (tape-like) instead of clicking
        const double wp = std::clamp(p.revPre, 0.0, 250.0) * 0.001 * sr; sPre += (wp - sPre) * at;
    }
    // ---- RISE
    std::array<std::vector<float>, 2> ring; uint64_t ringN = 0;
    int riseState = 0, riseCmd = 0; double riseStart = 0, riseLen = 32, riseU = 0, riseMix = 0, riseRate = 1;
    int64_t riseSlice = -1, riseBar = -1; uint64_t capN = 0, capLen = 0, newCapN = 0, sliceN0 = 0; double sliceLenS = 0; bool capValid = false, dryNow = true, recording = false;
    double riseSliceBeats(double u) const { return u < 0.5 ? 1.0 : u < 0.75 ? 0.5 : u < 0.875 ? 0.25 : u < 0.9375 ? 0.125 : 0.0625; }
    void rise(double& L, double& R, const FxParams& p, double beat, double bpm, bool stopped) {
        const size_t rn = ring[0].size(); ring[0][ringN % rn] = (float) L; ring[1][ringN % rn] = (float) R;
        if (riseCmd == 1) { riseCmd = 0; riseLen = 4.0 * std::max(1, p.riseBars); const double f = beat - 4.0 * std::floor(beat / 4.0);
            riseStart = stopped ? beat : f < 0.125 ? beat - f : beat - f + 4.0;   // on the bar line (transport stopped: right now)
            riseState = 1; riseSlice = -1; riseBar = -1; capValid = false; recording = false; }
        if (riseCmd == 2) { riseCmd = 0; riseState = 0; }
        if (riseState == 1 && beat >= riseStart) riseState = 2;
        if (riseState == 2 && beat < riseStart - 0.05) riseState = 0;              // the song jumped back (loop / relocate): stop
        if (riseState == 2) {
            riseU = (beat - riseStart) / riseLen;
            if (riseU >= 1.0) riseState = 0;                                          // the drop: back to the dry sound
            else { const double S = riseSliceBeats(riseU), t = beat - riseStart;
                const int64_t k = (int64_t) std::floor(t / S + 1e-9), bar = (int64_t) std::floor(t / 4.0 + 1e-9);
                if (k != riseSlice) { riseSlice = k; sliceN0 = ringN; sliceLenS = S * 60.0 / std::max(20.0, bpm) * sr;
                    // a recording that is complete becomes the material (only on a slice edge - never a jump inside a slice)
                    if (recording && (double) (ringN - newCapN) >= sliceCapS - 2) { capN = newCapN; capLen = (uint64_t) std::max(1.0, sliceCapS); capValid = true; recording = false; }
                    if (bar != riseBar) { riseBar = bar; newCapN = ringN; sliceCapS = sliceLenS; recording = true; }   // every bar: grab fresh material
                    dryNow = !capValid;                                           // the very first slice plays the sound itself
                    const double semis = std::round(std::clamp(p.risePitch, 0.0, 36.0) * riseU);   // every repeat higher than the last
                    riseRate = std::pow(2.0, semis / 12.0); }
            }
        }
        const double tgt = riseState == 2 && !dryNow ? 1.0 : 0.0;
        riseMix += (tgt - riseMix) * (1 - std::exp(-1 / (0.004 * sr)));
        if (riseMix < 1e-5 && riseState != 2) riseMix = 0;
        if (riseMix > 0 && capValid) {
            const double pos = (double) (ringN - sliceN0) * riseRate, len = std::min((double) capLen, sliceLenS);
            const double ph = std::fmod(pos, std::max(1.0, len));
            const double fadeN = std::max(8.0, 0.0015 * sr), w = std::min({ 1.0, ph / fadeN, (len - ph) / fadeN, ((double) (ringN - sliceN0) + 1) / fadeN,
                                                                             (sliceLenS - (double) (ringN - sliceN0)) / fadeN });
            const double rp = (double) capN + ph; const uint64_t i0 = (uint64_t) rp; const double fr = rp - (double) i0;
            const double a = ring[0][i0 % rn] * (1 - fr) + ring[0][(i0 + 1) % rn] * fr, b = ring[1][i0 % rn] * (1 - fr) + ring[1][(i0 + 1) % rn] * fr;
            const double g = std::max(0.0, w);
            L += (a * g - L) * riseMix; R += (b * g - R) * riseMix; }
        ++ringN;
    }
    double sliceCapS = 0;
    // ---- DRIVE
    struct Lp2 { double a = 0, b = 0, c = 0, d = 0; } drvLp; double holdL = 0, holdR = 0, rIn = 1e-4, rOut = 1e-4; int holdN = 0; Os4 osL, osR; std::array<double, 64> ddL {}, ddR {}; size_t ddPos = 0;
    void drive(double& L, double& R, const FxParams& p) {
        const double g = std::pow(10.0, sDrv * 30 / 20);   // up to +30 dB
        ddL[ddPos] = L; ddR[ddPos] = R; const size_t dp = (ddPos + 64 - (size_t) Os4::latency()) % 64; ddPos = (ddPos + 1) % 64;
        const bool os = p.drvType != 2; const double dryL = os ? ddL[dp] : L, dryR = os ? ddR[dp] : R;   // the dry sound in time with the oversampled wet
        double yl, yr;
        switch (p.drvType) {
            case 1: { auto fold = [g](double x) { return std::sin(x * g * 0.6 * 1.5707963); }; yl = osL.process(L, fold); yr = osR.process(R, fold); break; }
            case 2: { const int hold = 1 + (int) (sDrv * 15); const double q = std::pow(2.0, 12 - 9 * sDrv);   // 12 bit -> 3 bit, sr / 1 .. / 16
                      if (holdN++ % hold == 0) { holdL = std::round(L * q) / q; holdR = std::round(R * q) / q; } yl = holdL; yr = holdR; break; }
            default: { auto tape = [g](double x) { return std::tanh(x * g); }; yl = osL.process(L, tape); yr = osR.process(R, tape); }
        }
        const double a = 1 - std::exp(-1 / (0.08 * sr));                              // level matching: dirtier, not louder / quieter
        rIn += (dryL * dryL + dryR * dryR - rIn) * a; rOut += (yl * yl + yr * yr - rOut) * a;
        const double comp = std::clamp(std::sqrt((rIn + 1e-9) / (rOut + 1e-9)), 0.05, 2.0); yl *= comp; yr *= comp;
        if (p.drvTone < 0.999) { const double fc = 500 * std::pow(36.0, p.drvTone), c = 1 - std::exp(-2 * M_PI * fc / sr);   // 12 dB / oct
            drvLp.a += (yl - drvLp.a) * c; drvLp.b += (drvLp.a - drvLp.b) * c; drvLp.c += (yr - drvLp.c) * c; drvLp.d += (drvLp.c - drvLp.d) * c; yl = drvLp.b; yr = drvLp.d; }
        else { drvLp.a = drvLp.b = yl; drvLp.c = drvLp.d = yr; }
        L = dryL + (yl - dryL) * sDrvMix; R = dryR + (yr - dryR) * sDrvMix;
    }
    // ---- PHASER
    struct Ap { double z = 0; double tick(double x, double a) { const double y = -a * x + z; z = x + a * y; return y; } };
    std::array<Ap, 12> ap {}; double phaFbL = 0, phaFbR = 0;
    void phaser(double& L, double& R, const FxParams& p, double beat) {
        const double ph = beat / syncBeats(p.phaRate) * 2 * M_PI;
        auto coef = [&](double lfo) { const double f = std::clamp(200 * std::pow(30.0, sPhaC + 0.5 * lfo * p.phaDepth), 40.0, 16000.0), t = std::tan(M_PI * std::min(f, sr * 0.45) / sr); return (t - 1) / (t + 1); };
        const double aL = coef(std::sin(ph)), aR = coef(std::cos(ph));
        double xl = L + std::tanh(phaFbL * p.phaFb * 0.9), xr = R + std::tanh(phaFbR * p.phaFb * 0.9);   // soft-limited feedback: never runs away
        for (int k = 0; k < 6; ++k) { xl = ap[(size_t) k].tick(xl, aL); xr = ap[(size_t) k + 6].tick(xr, aR); }
        phaFbL = xl; phaFbR = xr;
        L = L * (1 - 0.5 * sPhaMix) + xl * 0.5 * sPhaMix; R = R * (1 - 0.5 * sPhaMix) + xr * 0.5 * sPhaMix;   // mix 100% = half dry + half shifted = deep notches
    }
    // ---- DELAY (ping-pong)
    std::array<std::vector<float>, 2> dl; size_t dw = 0; double dlyLpL = 0, dlyLpR = 0, dlyHpL = 0, dlyHpR = 0, dlyTail = 0, dlyEnv = 0; uint64_t dlyQuiet = 0;
    static double soft(double x) { const double a = std::fabs(x); return a < 0.8 ? x : std::copysign(0.8 + 0.2 * std::tanh((a - 0.8) / 0.2), x); }
    double readDl(int ch, double d) const { const size_t n = dl[(size_t) ch].size(); double rp = (double) dw - d; while (rp < 0) rp += (double) n;
        const size_t i0 = (size_t) rp % n, i1 = (i0 + 1) % n; const double f = rp - std::floor(rp); return dl[(size_t) ch][i0] * (1 - f) + dl[(size_t) ch][i1] * f; }
    void delay(double& L, double& R, const FxParams& p) {
        const double eL = readDl(0, sDlyT), eR = readDl(1, sDlyT);
        // tone inside the loop: below 0.5 darker (low-pass), above 0.5 thinner (high-pass)
        const double lpF = p.dlyTone < 0.5 ? 700 * std::pow(20.0, p.dlyTone * 2) : 16000, hpF = p.dlyTone > 0.5 ? 60 * std::pow(25.0, (p.dlyTone - 0.5) * 2) : 30;
        const double cl = 1 - std::exp(-2 * M_PI * lpF / sr), ch = 1 - std::exp(-2 * M_PI * hpF / sr);
        dlyLpL += (eL - dlyLpL) * cl; dlyLpR += (eR - dlyLpR) * cl; dlyHpL += (dlyLpL - dlyHpL) * ch; dlyHpR += (dlyLpR - dlyHpR) * ch;
        const double fL = dlyLpL - dlyHpL, fR = dlyLpR - dlyHpR, fb = std::min(0.95, sDlyFb);
        const double mono = 0.5 * (L + R) * eDly;                                      // switched off: nothing new goes in, the echoes ring out
        dl[0][dw] = (float) soft(mono + fR * fb);      // ping-pong: the left line is fed by the right echoes and vice versa
        dl[1][dw] = (float) soft(fL * fb);
        dw = (dw + 1) % dl[0].size();
        // DUCK: follow the dry sound (5 ms up, 80 ms down) and pull the echoes back under it, up to -18 dB
        const double x = std::fabs(0.5 * (L + R)); dlyEnv += (x - dlyEnv) * (1 - std::exp(-1 / ((x > dlyEnv ? 0.005 : 0.08) * sr)));
        const double dk = std::pow(10.0, -18.0 * sDlyDuck * std::min(1.0, dlyEnv * 10.0) / 20);
        L += eL * sDlyMix * dk; R += eR * sDlyMix * dk;
        // tail: alive until nothing audible has gone into the line for longer than one echo
        if (std::fabs(dl[0][(dw + dl[0].size() - 1) % dl[0].size()]) + std::fabs(dl[1][(dw + dl[1].size() - 1) % dl[1].size()]) > 1e-6) dlyQuiet = 0; else ++dlyQuiet;
        dlyTail = eDly > 0 || (double) dlyQuiet < sDlyT + 0.05 * sr ? 1.0 : 0.0;
        if (eDly <= 0 && dlyTail <= 0) { for (auto& c : dl) std::fill(c.begin(), c.end(), 0.0f); }
    }
    // ---- REVERB (pre-delay, low cut, diffusion, FDN 8 with modulated lines)
    std::array<std::vector<float>, 8> fdn; std::array<size_t, 8> fdnLen {}, fdnPos {}; std::array<double, 8> fdnLp {};
    std::array<std::vector<float>, 4> apM, apS; std::array<size_t, 4> apPos {}; std::array<std::vector<float>, 2> pre; size_t preW = 0;
    struct Hp { double a = 0, b = 0, c = 0, d = 0; } hp; double revTail = 0, modPh = 0;
    void reverb(double& L, double& R, const FxParams& p) {
        // input: switched off / frozen = nothing new goes in
        const bool frz = p.revFreeze && eRev > 0;                                     // switched off: a frozen wash lets go and fades
        const double feed = frz ? 0.0 : eRev;
        double m = 0.5 * (L + R) * feed, s = 0.5 * (L - R) * feed;
        {   const double c = 1 - std::exp(-2 * M_PI * std::clamp(p.revLowCut, 20.0, 1000.0) / sr);      // LOW CUT 12 dB / oct
            hp.a += (m - hp.a) * c; m -= hp.a; hp.b += (m - hp.b) * c; m -= hp.b; hp.c += (s - hp.c) * c; s -= hp.c; hp.d += (s - hp.d) * c; s -= hp.d; }
        {   const size_t n = pre[0].size(); pre[0][preW] = (float) m; pre[1][preW] = (float) s;              // PRE-DELAY
            double rp = (double) preW - sPre; while (rp < 0) rp += (double) n; const size_t i0 = (size_t) rp % n, i1 = (i0 + 1) % n; const double f = rp - std::floor(rp);
            m = pre[0][i0] * (1 - f) + pre[0][i1] * f; s = pre[1][i0] * (1 - f) + pre[1][i1] * f; preW = (preW + 1) % n; }
        for (int k = 0; k < 4; ++k) {                                                                         // diffusion: 4 all-passes
            auto& bm = apM[(size_t) k]; auto& bs = apS[(size_t) k]; const size_t i = apPos[(size_t) k] % bm.size(); const double g = 0.62;
            const double dm = bm[i], ds = bs[i], vm = m + g * dm, vs = s + g * ds; bm[i] = (float) vm; bs[i] = (float) vs; m = dm - g * vm; s = ds - g * vs;
            apPos[(size_t) k] = (apPos[(size_t) k] + 1) % bm.size(); }
        modPh += 2 * M_PI / sr; if (modPh > 2 * M_PI * 1000) modPh -= 2 * M_PI * 1000;
        std::array<double, 8> o {};
        for (int k = 0; k < 8; ++k) { const double base = std::round((double) fdnLen[(size_t) k] * (0.45 + 0.55 * sRevSize));
            const double len = base - (frz ? 0.0 : (1 + std::sin(modPh * (0.31 + 0.11 * k) + k)) * 0.00012 * sr);   // modulated lines: no metallic ring (frozen: exact)
            const size_t n = fdn[(size_t) k].size(); double rp = (double) fdnPos[(size_t) k] - std::max(16.0, len); while (rp < 0) rp += (double) n;
            const size_t i0 = (size_t) rp % n, i1 = (i0 + 1) % n; const double f = rp - std::floor(rp);
            o[(size_t) k] = fdn[(size_t) k][i0] * (1 - f) + fdn[(size_t) k][i1] * f; }
        // Hadamard 8x8 (fast), normalised
        auto had = [](std::array<double, 8>& v) { for (int h = 1; h < 8; h <<= 1) for (int i = 0; i < 8; i += h << 1) for (int j = i; j < i + h; ++j) { const double a = v[(size_t) j], b = v[(size_t) j + h]; v[(size_t) j] = a + b; v[(size_t) j + h] = a - b; }
            for (auto& x : v) x *= 0.35355339; };
        std::array<double, 8> mm = o; had(mm);
        const double t60 = 0.6 + 7.0 * sRevSize * sRevSize, damp = 0.15 + 0.8 * p.revDamp;
        for (int k = 0; k < 8; ++k) { const double len = std::round((double) fdnLen[(size_t) k] * (0.45 + 0.55 * sRevSize));
            const double g = frz ? 0.9999 : std::pow(10.0, -3.0 * len / sr / t60);
            const double c = frz ? 1.0 : 1 - std::exp(-2 * M_PI * (18000 * (1 - damp) + 800) / sr);
            fdnLp[(size_t) k] += (mm[(size_t) k] - fdnLp[(size_t) k]) * c;
            fdn[(size_t) k][fdnPos[(size_t) k]] = (float) (fdnLp[(size_t) k] * g + (k & 1 ? m - s : m + s) * 0.35);
            fdnPos[(size_t) k] = (fdnPos[(size_t) k] + 1) % fdn[(size_t) k].size(); }
        const double wl = (o[0] + o[2] + o[4] + o[6]) * 0.5, wr = (o[1] + o[3] + o[5] + o[7]) * 0.5;
        const double dry = frz ? 1.0 - sRevMix * eRev : 1.0 - 0.5 * sRevMix * eRev;
        L = L * dry + wl * sRevMix; R = R * dry + wr * sRevMix;
        const double e2 = wl * wl + wr * wr; revTail = eRev > 0 ? 1.0 : (e2 > 1e-12 ? 1.0 : std::max(0.0, revTail - 1.0 / (0.5 * sr)));
        if (eRev <= 0 && revTail <= 0) { for (auto& f : fdn) std::fill(f.begin(), f.end(), 0.0f); for (auto& a : apM) std::fill(a.begin(), a.end(), 0.0f);
                                         for (auto& a : apS) std::fill(a.begin(), a.end(), 0.0f); for (auto& c : pre) std::fill(c.begin(), c.end(), 0.0f); hp = {}; }
    }
    // ---- DUCK (kick-synced)
    double duckG = 1, scEnv = 0; uint64_t scQuiet = ~0ull >> 1;
    void duck(double& L, double& R, const FxParams& p, double beat, double scLevel) {
        const double depth = std::pow(10.0, -24.0 * sDuck / 20);
        if (scLevel > 1e-4) scQuiet = 0; else if (scQuiet < (1ull << 62)) ++scQuiet;
        double target;
        if (p.duckSc && scLevel >= 0 && (double) scQuiet < 2.0 * sr) {               // SIDECHAIN: the real kick (0.5 ms in, RELEASE 30-430 ms out)
            const double rel = 0.03 + 0.4 * std::clamp(p.duckRel, 0.0, 1.0);
            scEnv += (scLevel - scEnv) * (scLevel > scEnv ? 1 - std::exp(-1 / (0.0005 * sr)) : 1 - std::exp(-1 / (rel * sr)));
            const double trig = std::clamp((scEnv - 0.05) / 0.25, 0.0, 1.0);       // under -26 dBFS: nothing; a kick at -10 dBFS or more = full depth
            target = std::pow(depth, trig);
        } else {
            const double f = beat - std::floor(beat), rel = std::max(0.05, p.duckRel);   // 0 at every beat (the kick)
            target = f < rel ? depth + (1 - depth) * std::pow(f / rel, 1.6) : 1.0; }
        duckG += (target - duckG) * (target < duckG ? 0.25 : 0.02);                  // 2-3 ms dip, smooth recovery
        L *= duckG; R *= duckG;
    }
};

} // namespace shamanfx
