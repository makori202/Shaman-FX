// SHAMAN FX - psychedelic ear-candy generator. No JUCE: unit-tested and rendered offline for ear approval.
// Every sound is rendered (deterministically from its parameters + seed) into a stereo buffer at the host
// tempo; the plugin plays that buffer when triggered, and can export it as a WAV for drag-and-drop.
#pragma once
#include <vector>
#include <random>
#include <cmath>
#include <algorithm>
#include <functional>
#include "acid/EventRender.h"   // SHAMAN ACID core (copy) for the Acid Squiggle family

namespace shamanfx {

enum Family { Bubbles, Lasers, AlienTalk, AcidSquiggle, PhaserDrone, Glitch, UFO, Sonar, Chirps, MetalPings, Yoy, Shimmer,
              // --- Risers & Impacts
              NoiseRiser, SawRiser, SirenRiser, SnareRoll, ReverseSwell, Downlifter, BoomImpact, SubDrop, CrashImpact,
              // --- Dark (added v1.1)
              Growl, Abyss, Machine, Ghosts, RitualGong, NumFamilies };
constexpr int FirstTransition = NoiseRiser, FirstDark = Growl;
inline bool isTransition(int f) { return f >= FirstTransition && f < FirstDark; }
inline bool isDark(int f) { return f >= FirstDark; }
inline int categoryOf(int f) { return isDark(f) ? 2 : isTransition(f) ? 1 : 0; }   // 0 Ear Candy, 1 Risers & Impacts, 2 Dark
inline bool keepsLowEnd(int f) { return f == BoomImpact || f == SubDrop; }
inline const char* familyName(int f) {
    static const char* n[] = { "Bubbles", "Lasers", "Alien Talk", "Acid Squiggle", "Phaser Drone", "Glitch", "UFO", "Sonar",
                               "Chirps", "Metal Pings", "Yoy", "Shimmer",
                               "Noise Riser", "Saw Riser", "Siren Riser", "Snare Roll", "Reverse Swell", "Downlifter", "Boom Impact", "Sub Drop", "Crash Impact",
                               "Growl", "Abyss", "Machine", "Ghosts", "Ritual Gong" };
    return n[f];
}
enum Scale { Minor, Phrygian, PhrygianDominant, HarmonicMinor, Dorian, Locrian, HungarianMinor, MinorPentatonic, NumScales };
inline const char* scaleName(int s) {
    static const char* n[] = { "Minor", "Phrygian", "Phrygian Dom", "Harmonic Minor", "Dorian", "Locrian", "Hungarian Minor", "Minor Penta" };
    return n[s];
}
inline const std::vector<int>& scaleSteps(int s) {
    static const std::vector<int> t[] = { {0,2,3,5,7,8,10}, {0,1,3,5,7,8,10}, {0,1,4,5,7,8,10}, {0,2,3,5,7,8,11},
                                          {0,2,3,5,7,9,10}, {0,1,3,5,6,8,10}, {0,2,3,6,7,8,11}, {0,3,5,7,10} };
    return t[s];
}

struct SoundParams {
    int family = Bubbles;
    int key = 6;            // 0 = C ... 6 = F#
    int scale = Minor;
    double psych = 0.5;     // 0 = gentle, 1 = very psychedelic
    bool sub = false;       // add a sub-octave sine on the root (off = sits above kick & bass)
    int lengthBars = 2;     // 1, 2, 4, 8 or 16
    unsigned seed = 1;
    double tone = 0.6;      // brightness
    double space = 0.5;     // delay / reverb amount
    double bpm = 145;
};

struct Stereo { std::vector<float> L, R; size_t size() const { return L.size(); } };

// ------------------------------------------------------------------ DSP helpers
struct SVF { double lo = 0, bp = 0;
    double band(double x, double fc, double q, double sr) { double f = 2 * std::sin(M_PI * std::min(fc, sr / 6) / sr); double h = x - lo - bp / q; bp += f * h; lo += f * bp; return bp; }
    double low(double x, double fc, double q, double sr) { band(x, fc, q, sr); return lo; } };
struct Biquad { double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
    static Biquad hp(double fc, double sr) { Biquad q; double w=2*M_PI*fc/sr, c=std::cos(w), s=std::sin(w)/(2*0.7071), a0=1+s;
        q.b0=(1+c)/2/a0; q.b1=-(1+c)/a0; q.b2=(1+c)/2/a0; q.a1=-2*c/a0; q.a2=(1-s)/a0; return q; }
    static Biquad lp(double fc, double sr) { Biquad q; double w=2*M_PI*std::min(fc,sr*0.45)/sr, c=std::cos(w), s=std::sin(w)/(2*0.7071), a0=1+s;
        q.b0=(1-c)/2/a0; q.b1=(1-c)/a0; q.b2=(1-c)/2/a0; q.a1=-2*c/a0; q.a2=(1-s)/a0; return q; }
    double operator()(double x) { double y=b0*x+z1; z1=b1*x-a1*y+z2; z2=b2*x-a2*y; return y; } };
inline double blepSaw(double& ph, double f, double sr) { double dt = f / sr; ph += dt; if (ph >= 1) ph -= 1;
    double x = 2 * ph - 1, t = ph; if (t < dt) { t /= dt; x -= t + t - t * t - 1; } else if (t > 1 - dt) { t = (t - 1) / dt; x -= t * t + t + t + 1; } return x; }

class Gen {
public:
    explicit Gen(double sampleRate) : sr(sampleRate) {}
    Stereo render(const SoundParams& sp) {
        p = sp; rng.seed(sp.seed * 7919u + sp.family * 104729u + 17u);
        beat = 60.0 / p.bpm; bar = 4 * beat; s16 = beat / 4;
        N = (size_t)(p.lengthBars * bar * sr);
        mono.assign(N, 0.0); L.assign(N, 0.0); R.assign(N, 0.0); stereoDone = false;
        switch (p.family) {
            case Bubbles: bubbles(); break;       case Lasers: lasers(); break;
            case AlienTalk: alienTalk(); break;   case AcidSquiggle: acid(); break;
            case PhaserDrone: phaser(); break;    case Glitch: glitch(); break;
            case UFO: ufo(); break;               case Sonar: sonar(); break;
            case Chirps: chirps(); break;         case MetalPings: metal(); break;
            case Yoy: yoy(); break;               case Shimmer: shimmer(); break;
            case NoiseRiser: noiseRiser(); break; case SawRiser: sawRiser(); break;
            case SirenRiser: sirenRiser(); break; case SnareRoll: snareRoll(); break;
            case ReverseSwell: reverseSwell(); break; case Downlifter: downlifter(); break;
            case BoomImpact: boom(); break;       case SubDrop: subDrop(); break;
            case CrashImpact: crash(); break;
            case Growl: growl(); break;           case Abyss: abyss(); break;
            case Machine: machine(); break;       case Ghosts: ghosts(); break;
            case RitualGong: gong(); break;
            default: break;
        }
        if (!stereoDone) { L = mono; R = mono; }
        psychLayer();
        delayAndSpace();
        return finish();
    }
private:
    // ---- music helpers
    double note(int degree, int octave) const {   // degree in the chosen scale, octave 1 = sub range
        const auto& st = scaleSteps(p.scale); int n = (int)st.size();
        int o = octave + (int)std::floor((double)degree / n); int d = ((degree % n) + n) % n;
        int midi = 12 * (o + 1) + p.key + st[d];
        return 440.0 * std::pow(2.0, (midi - 69) / 12.0); }
    double rnd() { return std::uniform_real_distribution<double>(0, 1)(rng); }
    int rndi(int a, int b) { return std::uniform_int_distribution<int>(a, b)(rng); }
    size_t at(double sec) const { return (size_t)std::max(0.0, sec * sr); }
    void add(std::vector<double>& dst, size_t start, const std::vector<double>& s, double g = 1) {
        for (size_t i = 0; i < s.size() && start + i < dst.size(); ++i) dst[start + i] += g * s[i]; }
    static void fade(std::vector<double>& s, size_t a, size_t b) {
        for (size_t i = 0; i < a && i < s.size(); ++i) s[i] *= (double)i / a;
        for (size_t i = 0; i < b && i < s.size(); ++i) s[s.size() - 1 - i] *= (double)i / b; }
    double ps() const { return p.psych; }

    // ---- families (each writes `mono`, or L/R directly and sets stereoDone)
    void bubbles() {
        int slots = (int)(p.lengthBars * 32);
        for (int k = 0; k < slots; ++k) { if (rnd() > 0.28 + 0.35 * ps()) continue;
            double dur = 0.05 + 0.04 * rnd(), f0 = note(rndi(0, 9), 5), up = 1.4 + 2.2 * ps() * rnd();
            std::vector<double> s(at(dur)); double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f0 * (1 + (up - 1) * t / dur) / sr; s[i] = std::sin(ph) * std::exp(-t / 0.02); }
            fade(s, at(0.001), at(0.01)); add(mono, at(k * s16 / 2), s, 0.8 + 0.2 * rnd()); }
        delayFb = 0.35 + 0.25 * ps();
    }
    void lasers() {
        int steps = p.lengthBars * 16; std::vector<int> pat(16); for (auto& v : pat) v = rnd() < 0.4 + 0.25 * ps();
        for (int k = 0; k < steps; ++k) { if (!pat[k % 16]) continue;
            double dur = 0.07 + 0.05 * ps(), f0 = note(rndi(3, 10), 5), idx = 0.3 + 1.3 * ps(), tc = 0.025 + 0.02 * rnd();
            std::vector<double> s(at(dur)); double a = 0, b = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, f = f0 * std::exp(-t / tc) + 180; a += 2 * M_PI * f / sr; b += 2 * M_PI * 2 * f / sr;
                s[i] = std::sin(a + idx * std::sin(b)) * std::exp(-t / 0.03); }
            fade(s, at(0.001), at(0.01)); add(mono, at(k * s16), s); }
        lowpassAll(9000); delayFb = 0.3 + 0.25 * ps();
    }
    void alienTalk() {
        double f0 = note(rndi(0, 2), 3), ph = 0, vib = 0.01 + 0.04 * ps(), rate = (1 + 3 * ps()) / bar, gs = 1, gk = std::exp(-1 / (0.004 * sr)); SVF a, b;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            double f = f0 * (1 + vib * std::sin(2 * M_PI * 5.5 * t)) * std::pow(2.0, ps() * 0.8 * std::sin(2 * M_PI * 0.6 * t) / 12);
            double src = blepSaw(ph, f, sr), v = 0.5 + 0.5 * std::sin(2 * M_PI * rate * t);
            double y = a.band(src, 300 + 500 * v, 8, sr) + 0.7 * b.band(src, 700 + 1500 * std::pow(1 - v, 1.5), 10, sr);
            double gate = ps() > 0.4 ? (std::sin(2 * M_PI * t / (s16 * 2)) > -0.2 ? 1.0 : 0.15) : 1.0; gs = gate + (gs - gate) * gk;
            mono[i] = y * gs * std::pow(std::sin(M_PI * pos), 0.5); }
        smoothGate(); delayFb = 0.2 + 0.2 * ps();
    }
    void acid() {
        shaman::AcidEngine e; e.prepare(sr); int s32 = (int)(s16 / 2 * sr);
        int steps = p.lengthBars * 32; std::vector<shaman::MidiEv> ev;
        double gapChance = 0.45 - 0.25 * ps();
        for (int k = 0; k < steps; ++k) { if (rnd() < gapChance) continue;
            int deg = rndi(0, 9); double f = note(deg, 4); int midi = (int)std::lround(69 + 12 * std::log2(f / 440.0));
            bool slide = rnd() < 0.25 + 0.4 * ps(); int t = k * s32;
            ev.push_back({ t, 0, midi, rnd() < 0.25 ? 120 : 80 }); ev.push_back({ t + (slide ? s32 + s32 / 6 : s32 * 2 / 3), 1, midi, 0 }); }
        std::sort(ev.begin(), ev.end(), [](auto& a, auto& b) { return a.offset < b.offset || (a.offset == b.offset && a.type > b.type); });
        std::vector<float> y(N); size_t k = 0;
        for (size_t s0 = 0; s0 < N; s0 += 64) { double pos = (double)s0 / N; shaman::EngineParams q;
            q.cutoff = 0.4 + (0.2 + 0.2 * ps()) * std::sin(M_PI * pos); q.resonance = 0.72 + 0.22 * ps(); q.decaySec = 0.09; q.envMod = 1.1 + 0.4 * ps(); q.drive = 1.4;
            e.setParams(q); int len = (int)std::min<size_t>(64, N - s0); std::vector<shaman::MidiEv> loc;
            while (k < ev.size() && ev[k].offset < (int)(s0 + len)) { auto m = ev[k++]; m.offset -= (int)s0; loc.push_back(m); }
            shaman::renderBlock(e, y.data() + s0, len, loc.data(), (int)loc.size()); }
        for (size_t i = 0; i < N; ++i) mono[i] = y[i];
        delayFb = 0.25 + 0.2 * ps();
    }
    void phaser() {
        double f0 = note(0, 4), ph[4] = { 0, .3, .6, .1 }; double rate = (2 + 6 * ps()) / bar;
        Biquad lp = Biquad::lp(2500, sr); double z[4] = { 0 }, zr[4] = { 0 };
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            double d = (blepSaw(ph[0], f0 * 0.992, sr) + blepSaw(ph[1], f0, sr) + blepSaw(ph[2], f0 * 1.009, sr)) / 3;
            if (ps() > 0.5) d += 0.5 * blepSaw(ph[3], note(4, 4), sr);
            d = lp(d);
            auto stage = [&](double x, double* zz, double lfo) { double fc = 300 + (1500 + 2500 * ps()) * lfo, tn = std::tan(M_PI * fc / sr), g = (tn - 1) / (tn + 1);
                for (int s = 0; s < 4; ++s) { double o = g * x + zz[s]; zz[s] = x - g * o; x = o; } return x; };
            double l1 = 0.5 + 0.5 * std::sin(2 * M_PI * rate * t), l2 = 0.5 + 0.5 * std::sin(2 * M_PI * rate * t + 1.3);
            double env = std::pow(std::sin(M_PI * pos), 1.2);
            L[i] = (d + stage(d, z, l1)) * env; R[i] = (d + stage(d, zr, l2)) * env; }
        stereoDone = true; delayFb = 0.15;
    }
    void glitch() {
        int steps = p.lengthBars * 32; std::vector<int> motif(8); for (auto& m : motif) m = rndi(0, 9);
        for (int k = 0; k < steps; ++k) { if (rnd() < 0.2 - 0.1 * ps()) continue;
            int rep = (ps() > 0.5 && rnd() < ps() * 0.5) ? 2 : 1;
            for (int r = 0; r < rep; ++r) { double dur = s16 / 2 * 0.7 / rep, f = note(motif[k % 8] + (rnd() < 0.2 * ps() ? 7 : 0), 5);
                std::vector<double> s(at(dur));
                for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; s[i] = (std::sin(2 * M_PI * f * t) + 0.4 * std::sin(2 * M_PI * f * 2.76 * t)) * std::exp(-t / 0.02); }
                fade(s, at(0.0005), at(0.004)); add(mono, at(k * s16 / 2 + r * s16 / 2 / rep), s); } }
        delayFb = 0.25 + 0.2 * ps();
    }
    void ufo() {
        double f0 = note(rndi(2, 6), 5), a = 0, b = 0, depth = 0.3 + 0.9 * ps(), ring = 0.3 + 0.15 * rnd();
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            double f = f0 * std::pow(2.0, std::sin(2 * M_PI * 0.3 * t * (1 + ps())) * depth) * (1 + 0.02 * std::sin(2 * M_PI * 6 * t));
            a += 2 * M_PI * f / sr; b += 2 * M_PI * f * ring / sr;
            double s = std::sin(a) * (ps() > 0.2 ? std::sin(b) : 1.0) * std::pow(std::sin(M_PI * pos), 0.7);
            double pan = 0.5 + 0.4 * std::sin(2 * M_PI * t / bar);
            L[i] = s * std::cos(pan * M_PI / 2); R[i] = s * std::sin(pan * M_PI / 2); }
        stereoDone = true; delayFb = 0.2;
    }
    void sonar() {
        int count = 2 + (int)(2 * ps());
        for (int c = 0; c < count; ++c) { double f = note(rndi(0, 7), 5), dur = 0.4; std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; s[i] = std::sin(2 * M_PI * f * t * (1 + 0.01 * ps() * t)) * std::exp(-t / 0.12); }
            fade(s, at(0.002), at(0.02)); add(mono, at(rndi(0, p.lengthBars * 16 - 4) * s16), s); }
        reverbAmt = 0.25; delayFb = 0.5 + 0.2 * ps();
    }
    void chirps() {
        int steps = p.lengthBars * 16;
        for (int k = 0; k < steps; ++k) { if (rnd() > 0.35 + 0.3 * ps()) continue;
            double f1 = note(rndi(5, 12), 5), f2 = note(rndi(5, 12), 5); int trill = 2 + rndi(0, (int)(4 * ps()) + 1);
            for (int r = 0; r < trill; ++r) { double dur = s16 / trill * 0.9; std::vector<double> s(at(dur)); double ph = 0;
                for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, f = (r % 2 ? f2 : f1) * (1 + 0.3 * ps() * std::sin(M_PI * t / dur)); ph += 2 * M_PI * f / sr; s[i] = std::sin(ph) * std::sin(M_PI * t / dur); }
                add(mono, at(k * s16 + r * s16 / trill), s, 0.8); } }
        lowpassAll(10000); delayFb = 0.3 + 0.2 * ps();
    }
    void metal() {
        static const double part[] = { 1, 2.76, 5.40, 8.93, 13.34 }; int steps = p.lengthBars * 16;
        for (int k = 0; k < steps; ++k) { if (rnd() > 0.22 + 0.25 * ps()) continue;
            double f = note(rndi(0, 7), 4), dur = 0.6; std::vector<double> s(at(dur)); int np = 3 + (int)(2 * ps());
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, v = 0;
                for (int q = 0; q < np; ++q) v += std::sin(2 * M_PI * f * part[q] * t) * std::exp(-t / (0.25 / (1 + q))) / (1 + q);
                if (ps() > 0.6) v *= 0.6 + 0.4 * std::sin(2 * M_PI * f * 1.414 * t);   // ring-mod above the root: no low-end mud
                s[i] = v; }
            fade(s, at(0.001), at(0.03)); add(mono, at(k * s16), s, 0.7); }
        lowpassAll(11000); delayFb = 0.3 + 0.2 * ps(); reverbAmt = 0.2;
    }
    void yoy() {
        int steps = p.lengthBars * 8; double ph = 0; SVF f;
        for (int k = 0; k < steps; ++k) { if (rnd() > 0.5 + 0.3 * ps()) continue;
            double fr = note(rndi(0, 5), 3), dur = s16 * 2 * 0.95; std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, e = std::sin(M_PI * t / dur);
                double fc = 250 + (1200 + 2500 * ps()) * std::pow(e, 1.5);
                s[i] = f.band(blepSaw(ph, fr, sr), fc, 4 + 10 * ps(), sr) * e; }
            add(mono, at(k * s16 * 2), s); }
        delayFb = 0.3 + 0.2 * ps();
    }
    void shimmer() {
        int grains = (int)(p.lengthBars * (40 + 120 * ps()));
        for (int g = 0; g < grains; ++g) { double pos = rnd(); double dens = std::sin(M_PI * pos); if (rnd() > dens) continue;
            double f = note(rndi(0, 9) + (rnd() < ps() * 0.5 ? 7 : 0), 6), dur = 0.03 + 0.06 * rnd(); std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; s[i] = std::sin(2 * M_PI * f * t) * std::sin(M_PI * t / dur); }
            size_t st = at(pos * p.lengthBars * bar); double pan = rnd();
            for (size_t i = 0; i < s.size() && st + i < N; ++i) { L[st + i] += s[i] * std::cos(pan * M_PI / 2) * 0.5; R[st + i] += s[i] * std::sin(pan * M_PI / 2) * 0.5; } }
        stereoDone = true; reverbAmt = 0.35; delayFb = 0.3;
    }

    // ---- shared processing
    // ---------------- Risers & Impacts (risers end exactly at the end of their length = the drop)
    void noiseRiser() {
        SVF fl, fr; std::normal_distribution<double> g(0, 1); double top = 5000 + 5000 * p.tone, ph = 0;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = (double)i / N, c = std::pow(x, 1.6);
            double fc = 300 * std::pow(top / 300, c), q = 2 + (5 + 8 * ps()) * x;
            double a = std::pow(x, 2.2) * 0.9 + 0.02, rate = 0.5 * std::pow(2.0, (3 + 3 * ps()) * x); ph += 2 * M_PI * rate / sr;
            double pan = 0.5 + 0.45 * x * std::sin(ph);
            double l = fl.band(g(rng), fc, q, sr), r = fr.band(g(rng), fc * (1 + 0.02 * ps()), q, sr);
            L[i] = l * a * std::cos(pan * M_PI / 2) * 1.4; R[i] = r * a * std::sin(pan * M_PI / 2) * 1.4; }
        stereoDone = true; delayFb = 0.1;
    }
    void sawRiser() {
        int voices = 3 + (int)(4 * ps()); std::vector<double> phl(voices, 0), phr(voices, 0); double octs = 1 + 2 * ps(), f0 = note(0, 3);
        Biquad lpl, lpr; SVF sl, sr2;
        for (size_t i = 0; i < N; ++i) { double x = (double)i / N, f = f0 * std::pow(2.0, octs * std::pow(x, 1.8)), l = 0, r = 0;
            for (int v = 0; v < voices; ++v) { double d = (v - voices / 2.0) * 0.006; l += blepSaw(phl[v], f * (1 + d), sr); r += blepSaw(phr[v], f * (1 - d), sr); }
            double fc = 300 * std::pow(9000.0 / 300, x);
            double a = (0.03 + 0.97 * std::pow(x, 2.0)) / voices;
            L[i] = sl.low(l, fc, 1.2 + 2 * ps(), sr) * a * 1.5; R[i] = sr2.low(r, fc, 1.2 + 2 * ps(), sr) * a * 1.5; }
        stereoDone = true; delayFb = 0.1;
    }
    void sirenRiser() {
        double f0 = note(0, 4), a = 0, b = 0;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = (double)i / N;
            double rate = 2 + (6 + 14 * ps()) * x * x; b += 2 * M_PI * rate / sr;
            double f = f0 * std::pow(2.0, (1 + ps()) * x) * (1 + (0.04 + 0.08 * ps()) * std::sin(b));
            a += 2 * M_PI * f / sr; double idx = 0.3 + 2.5 * ps() * x;
            double s = std::sin(a + idx * std::sin(2 * a)) * (0.05 + 0.95 * std::pow(x, 1.8));
            double pan = 0.5 + 0.35 * std::sin(b * 0.5);
            L[i] = s * std::cos(pan * M_PI / 2); R[i] = s * std::sin(pan * M_PI / 2); (void)t; }
        stereoDone = true; delayFb = 0.15;
    }
    void snareRoll() {   // 8ths -> 16ths -> 32nds -> 64ths, opening up and rising in pitch
        std::normal_distribution<double> g(0, 1); double total = p.lengthBars * bar, t = 0; int hit = 0;
        while (t < total - 0.01) { double x = t / total; double step = x < 0.25 ? s16 * 2 : x < 0.5 ? s16 : x < 0.75 ? s16 / 2 : s16 / 4;
            double dur = std::min(0.12, step * 1.5), body = note(0, 4) * std::pow(2.0, 1.5 * x); std::vector<double> s(at(dur)); Biquad hp = Biquad::hp(400 + 3000 * x, sr);
            for (size_t i = 0; i < s.size(); ++i) { double tt = i / sr; s[i] = (hp(g(rng)) * 0.8 + 0.5 * std::sin(2 * M_PI * body * tt)) * std::exp(-tt / (0.03 + 0.02 * ps())); }
            fade(s, at(0.0005), at(0.005)); add(mono, at(t), s, 0.15 + 0.85 * std::pow(x, 1.5) * (hit % 4 == 0 ? 1.0 : 0.85)); t += step; ++hit; }
        delayFb = 0.15 + 0.2 * ps(); reverbAmt = 0.15;
    }
    void reverseSwell() {   // a reverb-washed chord played backwards, swelling into the drop
        std::vector<double> chord(N, 0.0); double fs_[3] = { note(0, 4), note(4, 4), note(7, 4) }, ph[3] = { 0, 0, 0 };
        size_t hitLen = std::min(N, at(0.4));
        for (size_t i = 0; i < hitLen; ++i) { double t = i / sr, v = 0; for (int k = 0; k < 3; ++k) v += blepSaw(ph[k], fs_[k], sr); chord[i] = v / 3 * std::exp(-t / 0.15); }
        Biquad lp = Biquad::lp(2500 + 4000 * p.tone, sr); for (auto& v : chord) v = lp(v);
        reverb(chord, 0.85, 1.6 + 0.6 * ps()); reverb(chord, 0.6, 1.25);
        for (size_t i = 0; i < N; ++i) mono[i] = chord[N - 1 - i];
        delayFb = 0.05;
    }
    void downlifter() {
        SVF f; std::normal_distribution<double> g(0, 1); double ph = 0;
        for (size_t i = 0; i < N; ++i) { double x = (double)i / N; double fc = 8000 * std::pow(150.0 / 8000, x);
            double n = f.low(g(rng), fc, 1.5 + 4 * ps(), sr); ph += 2 * M_PI * (880 * std::pow(55.0 / 880, std::pow(x, 0.7))) / sr;
            mono[i] = (0.7 * n + 0.45 * std::sin(ph)) * std::pow(1 - x, 1.4); }
        reverbAmt = 0.35; delayFb = 0.15;
    }
    void boom() {
        std::normal_distribution<double> g(0, 1); double f = note(0, 1), ph = 0; Biquad bp = Biquad::hp(800, sr);
        for (size_t i = 0; i < N; ++i) { double t = i / sr; ph += 2 * M_PI * (f + 120 * std::exp(-t / 0.05)) / sr;
            double b = std::sin(ph) * std::exp(-t / (0.6 + 0.6 * ps())), c = bp(g(rng)) * std::exp(-t / 0.04) * 0.6;
            mono[i] = std::tanh((1.2 + ps()) * b) + c; }
        reverbAmt = 0.5 + 0.3 * ps(); delayFb = 0.05;
    }
    void subDrop() {
        double f1 = note(0, 3), f2 = note(0, 1), ph = 0, len = std::min((double)N / sr, 1.5 * bar);
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = std::min(1.0, t / len);
            ph += 2 * M_PI * f1 * std::pow(f2 / f1, std::pow(x, 0.5)) / sr;
            mono[i] = std::tanh((1 + 1.5 * ps()) * std::sin(ph)) * (t < len ? std::pow(1 - x, 0.6) : 0.0); }
        delayFb = 0.0;
    }
    void crash() {
        std::normal_distribution<double> g(0, 1); static const double part[] = { 1, 1.47, 2.09, 2.56, 3.21 }; double f = note(0, 5);
        Biquad hp = Biquad::hp(2500, sr);
        for (size_t i = 0; i < N; ++i) { double t = i / sr, m = 0; for (int q = 0; q < 5; ++q) m += std::sin(2 * M_PI * f * part[q] * t);
            mono[i] = (hp(g(rng)) * 0.9 + 0.15 * m * (0.3 + ps())) * std::exp(-t / (0.5 + 0.8 * ps())); }
        reverbAmt = 0.4 + 0.2 * ps(); delayFb = 0.1;
    }

    // ---------------- Dark: low and heavy, living between the bass and the mids
    void growl() {          // distorted low saw+square through morphing vowel formants, 8th-note rhythm
        double ph1 = 0, ph2 = 0.3, f0 = note(rndi(0, 2), 2), gs = 0, gk = std::exp(-1 / (0.006 * sr)); SVF a, b;
        std::vector<int> pat(16); for (auto& v : pat) v = rnd() < 0.55 + 0.3 * ps();
        double rate = (1 + 5 * ps()) / bar;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N; int step = (int)(t / (s16 * 2)) % 16;
            double f = f0 * (1 + 0.15 * ps() * std::sin(2 * M_PI * rate * 0.5 * t));
            double x = blepSaw(ph1, f, sr) + 0.6 * blepSaw(ph2, f * 1.005, sr);
            x = std::tanh((1.5 + 3 * ps()) * x);
            double v = 0.5 + 0.5 * std::sin(2 * M_PI * rate * t);
            double y = a.band(x, 220 + 380 * v, 5 + 6 * ps(), sr) + 0.8 * b.band(x, 650 + 700 * (1 - v), 7, sr);
            double gate = pat[step] ? 1.0 : 0.08; gs = gate + (gs - gate) * gk;
            mono[i] = y * gs * std::pow(std::sin(M_PI * pos), 0.3); }
        delayFb = 0.2;
    }
    void abyss() {          // detuned low saws + fifth, slow resonant filter breathing, swells over the length
        double ph[6] = { 0, .2, .4, .6, .1, .5 }, f0 = note(0, 2), f5 = note(4, 2); SVF fl, fr;
        double rate = (0.5 + 2 * ps()) / bar;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            double drift = 1 + 0.004 * ps() * std::sin(2 * M_PI * 0.13 * t);
            double l = blepSaw(ph[0], f0 * 0.997 * drift, sr) + blepSaw(ph[1], f0 * 1.003, sr) + 0.7 * blepSaw(ph[2], f5 * drift, sr);
            double r = blepSaw(ph[3], f0 * 1.002, sr) + blepSaw(ph[4], f0 * 0.996 * drift, sr) + 0.7 * blepSaw(ph[5], f5 * 1.004, sr);
            double fc = 150 + (500 + 600 * ps()) * (0.5 - 0.5 * std::cos(2 * M_PI * rate * t));
            double env = std::pow(std::sin(M_PI * pos), 1.1) / 3;
            L[i] = fl.low(l, fc, 2 + 4 * ps(), sr) * env; R[i] = fr.low(r, fc * 1.03, 2 + 4 * ps(), sr) * env; }
        stereoDone = true; delayFb = 0.1; reverbAmt = 0.2;
    }
    void machine() {        // noise through tuned comb filters (metal), gated in a 16th groove with accents
        std::normal_distribution<double> g(0, 1); double f = note(rndi(0, 4), 3); size_t D = std::max<size_t>(2, (size_t)(sr / f));
        std::vector<double> comb(D, 0.0), comb2(D * 3 / 2 + 1, 0.0); size_t w = 0, w2 = 0; double fb = 0.86 + 0.1 * ps(), lp = 0;
        std::vector<int> pat(16); for (int k = 0; k < 16; ++k) pat[k] = (k % 4 == 2) ? 2 : (rnd() < 0.35 + 0.35 * ps() ? 1 : 0);
        int hold = 1 + (int)(ps() * 6); double held = 0; int cnt = 0;
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int step = (int)(t / s16) % 16; double ts = std::fmod(t, s16);
            double env = pat[step] ? std::exp(-ts / (pat[step] == 2 ? 0.09 : 0.04)) : 0.0;
            double x = g(rng) * env;
            if (cnt++ % hold == 0) held = x; x = held;                    // sample-rate crush grows with PSYCH
            lp += 0.35 * (x - lp);
            double y = lp + fb * comb[w]; comb[w] = y; w = (w + 1) % D;
            double y2 = lp + (fb - 0.05) * comb2[w2]; comb2[w2] = y2; w2 = (w2 + 1) % comb2.size();
            mono[i] = std::tanh(0.25 * (y + 0.7 * y2)); }
        delayFb = 0.25; reverbAmt = 0.1;
    }
    void ghosts() {         // dark whispered vowels and a low moan gliding between scale notes
        std::normal_distribution<double> g(0, 1); SVF a, b, c; double ph = 0, f = note(0, 3), ft = f;
        double rate = (0.5 + 2 * ps()) / bar; double next = 0;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            if (t >= next) { ft = note(rndi(0, 5), 3); next = t + bar * (0.5 + rnd()); }
            f += (ft - f) * 0.00008; ph += 2 * M_PI * f / sr;
            double v = 0.5 + 0.5 * std::sin(2 * M_PI * rate * t), n = g(rng);
            double whisper = a.band(n, 350 + 350 * v, 9, sr) + 0.8 * b.band(n, 900 + 600 * (1 - v), 11, sr);
            double moan = c.low(std::sin(ph) + 0.3 * std::sin(2 * ph), 900, 1, sr) * (0.4 + 0.4 * ps());
            double swell = 0.35 + 0.65 * std::pow(0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * 1.5) - 1.5), 2.0);
            mono[i] = (whisper * 0.6 + moan) * swell * std::pow(std::sin(M_PI * pos), 0.4); }
        delayFb = 0.3; reverbAmt = 0.35;
    }
    void gong() {           // low inharmonic gongs with slow beating
        static const double part[] = { 1, 1.51, 2.0, 2.76, 3.58, 4.4 }; int hits = 1 + (int)(ps() * 2.5);
        for (int h = 0; h < hits; ++h) { double f = note(rndi(0, 4), 2) * (h ? 2 : 1), dur = std::min((double)N / sr, 2.5 * bar);
            std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, v = 0;
                for (int q = 0; q < 6; ++q) v += std::sin(2 * M_PI * f * part[q] * t * (1 + 0.0015 * q * std::sin(2 * M_PI * 0.7 * t))) * std::exp(-t / (1.6 / (1 + 0.5 * q))) / (1 + 0.6 * q);
                s[i] = v * (1 - std::exp(-t / 0.004)); }
            fade(s, at(0.002), at(0.05)); add(mono, at(h * p.lengthBars * bar / std::max(1, hits)), s, h ? 0.6 : 1.0); }
        reverbAmt = 0.4; delayFb = 0.1;
    }

    void lowpassAll(double fc) { Biquad b = Biquad::lp(fc, sr); for (auto& v : mono) v = b(v); }
    void smoothGate() { Biquad b = Biquad::lp(8000, sr); for (auto& v : mono) v = b(v); }
    void delayAndSpace() {
        double amount = p.space;                                   // SPACE 0 = dry and close, 1 = long ping-pong + big reverb
        size_t D = at(beat * 0.75); double fb = std::min(0.82, (0.15 + delayFb) * 1.5 * amount); double mix = 0.75 * amount;
        std::vector<double> dl(D, 0.0), dr(D, 0.0); size_t w = 0;
        Biquad lpL = Biquad::lp(5000, sr), lpR = Biquad::lp(5000, sr);
        for (size_t i = 0; i < N; ++i) { double ol = dl[w], orr = dr[w];
            dl[w] = (L[i] + R[i]) * 0.5 + lpR(orr) * fb; dr[w] = lpL(ol) * fb; w = (w + 1) % D;
            L[i] += mix * ol; R[i] += mix * orr; }
        double m = std::min(0.6, (0.2 + reverbAmt) * amount * amount * 1.2);
        if (m > 0.01) { reverb(L, m, 1.0 + 0.4 * amount); reverb(R, m, 1.07 + 0.4 * amount); }
    }
    // PSYCH layer on every sound: a tempo-synced stereo phaser and a pitch wobble that grow with PSYCH.
    void psychLayer() {
        double amt = std::clamp((ps() - 0.15) / 0.85, 0.0, 1.0); if (amt <= 0) return;
        double rate = (1.0 + 7.0 * amt) / bar;                     // one sweep per bar ... 8 per bar
        double zl[6] = { 0 }, zr[6] = { 0 }; size_t D = at(0.012); std::vector<double> bl(D + 2, 0.0), br(D + 2, 0.0); size_t w = 0;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, l1 = 0.5 + 0.5 * std::sin(2 * M_PI * rate * t), l2 = 0.5 + 0.5 * std::sin(2 * M_PI * rate * t + 1.6);
            auto ph = [&](double x, double* z, double lfo) { double fc = 250 + 4000 * lfo * lfo, tn = std::tan(M_PI * fc / sr), g = (tn - 1) / (tn + 1);
                for (int s = 0; s < 6; ++s) { double o = g * x + z[s]; z[s] = x - g * o; x = o; } return x; };
            double pl = ph(L[i], zl, l1), pr = ph(R[i], zr, l2);
            // vibrato: a short modulated delay = pitch wobble
            bl[w] = L[i]; br[w] = R[i];
            double d = (0.5 + 0.45 * std::sin(2 * M_PI * rate * 0.5 * t)) * D * amt; double rp = (double) w - d; while (rp < 0) rp += bl.size();
            size_t i0 = (size_t) rp % bl.size(), i1 = (i0 + 1) % bl.size(); double fr = rp - std::floor(rp);
            double vl = bl[i0] * (1 - fr) + bl[i1] * fr, vr = br[i0] * (1 - fr) + br[i1] * fr; w = (w + 1) % bl.size();
            double mix = 0.7 * amt;
            L[i] = (1 - mix) * vl + mix * (vl + pl) * 0.7; R[i] = (1 - mix) * vr + mix * (vr + pr) * 0.7; }
    }
    void reverb(std::vector<double>& x, double mix, double size) {
        static const int cd[] = { 1557, 1617, 1491, 1422, 1277, 1356 }; static const double cg[] = { .84, .83, .85, .86, .87, .86 };
        std::vector<double> out(x.size(), 0.0);
        for (int c = 0; c < 6; ++c) { size_t D = (size_t)(cd[c] * size * sr / 44100); std::vector<double> buf(D, 0.0); size_t w = 0;
            for (size_t i = 0; i < x.size(); ++i) { double y = x[i] + cg[c] * buf[w]; buf[w] = y; w = (w + 1) % D; out[i] += y / 6; } }
        for (int d : { 225, 556, 441 }) { size_t D = (size_t)(d * sr / 44100); std::vector<double> buf(D, 0.0); size_t w = 0;
            for (size_t i = 0; i < out.size(); ++i) { double b = buf[w], y = -0.5 * out[i] + b; buf[w] = out[i] + 0.5 * y; w = (w + 1) % D; out[i] = y; } }
        for (size_t i = 0; i < x.size(); ++i) x[i] = (1 - mix) * x[i] + mix * out[i];
    }
    Stereo finish() {
        // ear candy sits above kick & bass (250 Hz); risers 150 Hz; booms and sub drops keep their low end
        double hpf = keepsLowEnd(p.family) ? 25 : isTransition(p.family) ? 150 : isDark(p.family) ? 90 : 250;
        Biquad hl = Biquad::hp(hpf, sr), hr = Biquad::hp(hpf, sr), hl2 = Biquad::hp(hpf, sr), hr2 = Biquad::hp(hpf, sr);
        double tc = 3000 * std::pow(16000.0 / 3000.0, p.tone); Biquad tl = Biquad::lp(tc, sr), tr = Biquad::lp(tc, sr);
        for (size_t i = 0; i < N; ++i) { L[i] = tl(hl2(hl(L[i]))); R[i] = tr(hr2(hr(R[i]))); }
        double pk = 1e-9; for (size_t i = 0; i < N; ++i) pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i])));
        double g = 0.7 / pk;                                         // FX layer peak -3 dBFS before optional sub
        if (p.sub) {                                                 // sub follows the sound's own level envelope
            double f = note(0, 1), env = 0, ph = 0, rel = std::exp(-1 / (0.05 * sr));
            for (size_t i = 0; i < N; ++i) { double a = std::max(std::fabs(L[i]), std::fabs(R[i])) * g; env = std::max(a, env * rel);
                ph += 2 * M_PI * f / sr; double s = 0.35 * std::sin(ph) * std::min(1.0, env * 1.5); L[i] = L[i] * g + s; R[i] = R[i] * g + s; }
            g = 1;
        }
        Stereo o; o.L.resize(N); o.R.resize(N); size_t fa = at(0.002), fb = at(0.02);
        for (size_t i = 0; i < N; ++i) { double w = 1; if (i < fa) w = (double)i / fa; if (N - 1 - i < fb) w = (double)(N - 1 - i) / fb;
            double l = L[i] * g * w, r = R[i] * g * w; auto sc = [](double v) { return std::fabs(v) < 0.85 ? v : std::copysign(0.85 + 0.14 * std::tanh((std::fabs(v) - 0.85) / 0.14), v); };
            o.L[i] = (float) sc(l); o.R[i] = (float) sc(r); }
        return o;
    }
    double sr; SoundParams p; std::mt19937 rng; double beat = 0.41, bar = 1.65, s16 = 0.1; size_t N = 0;
    std::vector<double> mono, L, R; bool stereoDone = false; double delayFb = 0.3, reverbAmt = 0.0;
};
} // namespace shamanfx
