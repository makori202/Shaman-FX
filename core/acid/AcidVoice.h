// SHAMAN ACID - core voice. Port of the approved Python prototype "v1_smooth".
// Do NOT change the sound here without a new A/B approved by Yaniv.
#pragma once
#include <cmath>
#include <vector>
#include <algorithm>

namespace shaman {

class HalfbandDown2 {   // matches scipy.signal.resample_poly(x,1,2): 41-tap Kaiser(5) firwin
public:
    static constexpr int kHalf = 20, kTaps = 2 * kHalf + 1;
    HalfbandDown2() {
        auto i0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 50; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
        const double beta = 5.0, M = kTaps - 1; double sum = 0;
        for (int n = 0; n < kTaps; ++n) {
            double m = n - M / 2.0, x = 0.5 * m;
            double sinc = (x == 0) ? 1.0 : std::sin(M_PI * x) / (M_PI * x);
            double r = 2.0 * n / M - 1.0;
            double w = i0(beta * std::sqrt(std::max(0.0, 1 - r * r))) / i0(beta);
            h[n] = 0.5 * sinc * w; sum += h[n];
        }
        for (double& v : h) v /= sum;
        reset();
    }
    void reset() { std::fill(buf, buf + 2 * kTaps, 0.0); pos = 0; }
    // push two oversampled samples, get one output (latency kHalf/2 = 10 base samples)
    double process(double a, double b) { push(a); double y = 0;   // output phase aligned to even input index
        for (int j = 0; j < kTaps; ++j) y += h[j] * buf[pos + kTaps - 1 - j]; push(b); return y; }
    static constexpr int latency() { return kHalf / 2; }
private:
    void push(double v) { buf[pos] = buf[pos + kTaps] = v; pos = (pos + 1) % kTaps; }
    double h[kTaps]{}; double buf[2 * kTaps]{}; int pos = 0;
};

struct AcidParams {            // knob values; defaults = approved v1_smooth
    double cutoff = 0.5;       // 0..1
    double resonance = 0.7;    // 0..1
    double envMod = 1.0;       // 1.0 = v1_smooth
    double decaySec = 0.25;    // filter env decay
    double accent = 1.0;       // 1.0 = v1_smooth
    double drive = 1.6;        // 1.6 = v1_smooth
};

// History: v1_smooth (approved 2026-12-10) = {2,false,0,0}. v1.1 "soft top" = AB option 2, approved by Yaniv 2026-12-10
// ("2 is best, precise in the middle; 1 a bit harsh; 3 muffled"). Never change defaults without a new ear approval.
struct EngineOptions {
    int oversample = 4;          // 2 or 4
    bool driveInOversampled = true; // apply drive before downsampling (less aliasing)
    double resoTame = 0.3;       // 0..1: lower resonance only when cutoff is high (>1.5 kHz)
    double cutoffCeilingHz = 9000; // 0 = off; soft ceiling on the filter frequency (fc = C*tanh(fc/C))
};

class AcidVoice {
public:
    void prepare(double sampleRate, EngineOptions o = {}) { opt = o; sr = sampleRate; fs = sr * opt.oversample;
        atk = c(3); rel = c(8); fatk = c(1.5); psm = c(20); accsm = c(5);
        ad = std::exp(-1 / (1.2 * fs)); cd = std::exp(-1 / (0.25 * fs));
        glideFast = c(1.0); glideSlide = c(60); wsm = c(5); reset(); }
    void reset() { for (double& v : s) v = 0; phase = 0; freq = tgt = 46.25; fenv = fenvT = amp = ampT = accCap = accS = accT = 0; waveS = waveT;
        snap = true; gate = false; pendingTrig = false; down.reset(); down2.reset(); dcX = dcY = 0; }
    void setParams(const AcidParams& np) { p = np;
        if (snap) { cutS = p.cutoff; resS = p.resonance; snap = false; }   // no sweep from defaults on first block
        fd = std::exp(-1 / (std::max(0.01, p.decaySec) * fs)); }
    // legato = new note pressed while previous held -> 303 slide (no retrigger)
    void noteOn(double hz, bool accent, bool legato) {
        tgt = hz; accT = accent ? 1.0 : 0.0; gate = true;
        if (legato) { glide = glideSlide; return; }
        glide = glideFast; fenvT = 1.0; pendingTrig = true;
        if (accent) accCap = std::min(1.0, accCap * 0.6 + 0.55);
    }
    void noteOff() { gate = false; }
    // 0 = SAW (approved golden sound), 1 = SQUARE. Switching crossfades over ~5 ms (no click).
    void setWaveform(int w) { waveT = w ? 1.0 : 0.0; }
    bool isGateOn() const { return gate; }
    bool isSliding() const { return glide == glideSlide && gate; }
    bool isAccent() const { return gate && accT > 0.5; }
    // Test hook only: reproduces the Python prototype's behaviour on rest steps (pitch/accent retarget while silent).
    void restStep(double hz) { tgt = hz; accT = 0.0; glide = glideFast; }
    // one base-rate sample, AFTER drive
    double renderSample() {
        auto t = [this] { double v = tick(); return opt.driveInOversampled ? drive(v) : v; };
        double y;
        if (opt.oversample == 4) { double a = t(), b = t(), c2 = t(), d = t();
            double u = down2.process(a, b), w = down2.process(c2, d); y = down.process(u, w); }
        else { double a = t(), b = t(); y = down.process(a, b); }
        return opt.driveInOversampled ? y : drive(y);
    }
    int latencySamples() const { return opt.oversample == 4 ? HalfbandDown2::latency() + HalfbandDown2::latency() / 2 : HalfbandDown2::latency(); }
    double drive(double y) const { return std::tanh(p.drive * y + 0.08) - std::tanh(0.08); }
    double dcBlock(double x) { double y = x - dcX + 0.9995 * dcY; dcX = x; dcY = y; return y; }
private:
    double c(double ms) const { return std::exp(-1 / (ms * 0.001 * fs)); }
    static double blep(double t, double dt) {
        if (t < dt) { t /= dt; return t + t - t * t - 1; }
        if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
        return 0; }
    double tick() {
        cutS = p.cutoff + (cutS - p.cutoff) * psm; resS = p.resonance + (resS - p.resonance) * psm;
        waveS = waveT + (waveS - waveT) * wsm;
        accS = accT + (accS - accT) * accsm;
        freq = tgt + (freq - tgt) * glide; double dt = freq / fs; phase += dt; if (phase >= 1) phase -= 1;
        double x = 2 * phase - 1, t = phase;
        if (t < dt) { t /= dt; x -= t + t - t * t - 1; } else if (t > 1 - dt) { t = (t - 1) / dt; x -= t * t + t + t + 1; }
        if (waveS > 1e-9) {                       // polyBLEP square, crossfaded with the saw
            double q = phase < 0.5 ? 1.0 : -1.0; q += blep(phase, dt); q -= blep(std::fmod(phase + 0.5, 1.0), dt);
            q *= 0.56;                            // level-match to the saw (measured RMS on the demo line)
            x = x + (q - x) * waveS;
        }
        if (pendingTrig) { ampT = 1.0; pendingTrig = false; }
        ampT = gate ? ampT * ad : 0.0;
        amp = ampT + (amp - ampT) * (ampT > amp ? atk : rel);
        fenv = fenvT + (fenv - fenvT) * fatk; fenvT *= fd; accCap *= cd;
        double env = (fenv * (0.6 + 0.25 * (1 - cutS)) + accCap * 0.9 * accS * p.accent) * p.envMod;
        double fc = std::min(60 * std::pow(2.0, cutS * 7.5 + env * 3.2), fs * 0.45);
        if (opt.cutoffCeilingHz > 0) fc = opt.cutoffCeilingHz * std::tanh(fc / opt.cutoffCeilingHz);
        double g = 1 - std::exp(-2 * M_PI * fc / fs), k = 4.2 * resS;
        if (opt.resoTame > 0 && fc > 1500) k *= 1 - opt.resoTame * std::min(1.0, std::log2(fc / 1500) / 2.5);
        double in = std::tanh(x * 0.9 - k * (s[3] - 0.3 * x * resS));
        double t0 = std::tanh(s[0]), t1 = std::tanh(s[1]), t2 = std::tanh(s[2]), t3 = std::tanh(s[3]);
        s[0] += g * (in - t0); t0 = std::tanh(s[0]);
        s[1] += g * (t0 - t1); t1 = std::tanh(s[1]);
        s[2] += g * (t1 - t2); t2 = std::tanh(s[2]);
        s[3] += g * (t2 - t3);
        return s[3] * (1 + 0.8 * resS) * amp * (1.0 + 0.6 * accS * accCap * p.accent);
    }
    EngineOptions opt; double sr = 44100, fs = 88200; AcidParams p;
    double wsm{}, waveS{}, waveT{};
    double atk{}, rel{}, fatk{}, psm{}, accsm{}, ad{}, cd{}, fd{}, glideFast{}, glideSlide{}, glide{};
    double s[4]{}, phase{}, freq{}, tgt{}, fenv{}, fenvT{}, amp{}, ampT{}, accCap{}, accS{}, accT{}, cutS{}, resS{};
    bool gate{}, pendingTrig{}, snap{true}; HalfbandDown2 down, down2; double dcX{}, dcY{};
};

} // namespace shaman
