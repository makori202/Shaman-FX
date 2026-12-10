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
              Growl, Abyss, Machine, Ghosts, RitualGong,
              // --- v1.2 (append only)
              Crickets, Frogs, WaterDrops, WoodKnocks,          // Jungle
              Didgeridoo, OmChant, JawHarp, TribalToms,         // Tribal
              DataBleeps, RadioTuning, RobotVoice, Teleport,    // Sci-Fi
              AcidArp, GoaArp, PluckArp, Stabs,                 // Arps & Stabs
              SpacePad, Choir, GrainCloud, Wind,                // Atmos
              TablaPerc, Clangs, Shakers, StutterHits,          // Psy Perc
              NumFamilies };
constexpr int FirstTransition = NoiseRiser, FirstDark = Growl, FirstJungle = Crickets;
enum Category { CatEarCandy, CatRisers, CatDark, CatJungle, CatTribal, CatSciFi, CatArps, CatAtmos, CatPerc, NumCategories };
inline int categoryOf(int f) {
    if (f >= FirstJungle) return CatJungle + (f - FirstJungle) / 4;
    if (f >= FirstDark) return CatDark; if (f >= FirstTransition) return CatRisers; return CatEarCandy; }
inline const char* categoryName(int c) {
    static const char* n[] = { "Ear Candy", "Risers & Impacts", "Dark", "Jungle", "Tribal", "Sci-Fi", "Arps & Stabs", "Atmos", "Psy Perc" }; return n[c]; }
inline bool isTransition(int f) { return categoryOf(f) == CatRisers; }
inline bool isDark(int f) { return categoryOf(f) == CatDark; }
inline bool keepsLowEnd(int f) { return f == BoomImpact || f == SubDrop; }
inline const char* familyName(int f) {
    static const char* n[] = { "Bubbles", "Lasers", "Alien Talk", "Acid Squiggle", "Phaser Drone", "Glitch", "UFO", "Sonar",
                               "Chirps", "Metal Pings", "Yoy", "Shimmer",
                               "Noise Riser", "Saw Riser", "Siren Riser", "Snare Roll", "Reverse Swell", "Downlifter", "Boom Impact", "Sub Drop", "Crash Impact",
                               "Growl", "Abyss", "Machine", "Ghosts", "Ritual Gong",
                               "Crickets", "Frogs", "Water Drops", "Wood Knocks", "Didgeridoo", "Om Chant", "Jaw Harp", "Tribal Toms",
                               "Data Bleeps", "Radio Tuning", "Robot Voice", "Teleport", "Acid Arp", "Goa Arp", "Pluck Arp", "Stabs",
                               "Space Pad", "Choir", "Grain Cloud", "Wind", "Tabla Perc", "Clangs", "Shakers", "Stutter Hits" };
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
    int octave = 0;         // -2 .. +2: shifts every note of the sound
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
            case Crickets: crickets(); break;     case Frogs: frogs(); break;
            case WaterDrops: drops(); break;      case WoodKnocks: wood(); break;
            case Didgeridoo: didge(); break;      case OmChant: om(); break;
            case JawHarp: jawHarp(); break;       case TribalToms: toms(); break;
            case DataBleeps: bleeps(); break;     case RadioTuning: radio(); break;
            case RobotVoice: robot(); break;      case Teleport: teleport(); break;
            case AcidArp: acidArp(); break;       case GoaArp: goaArp(); break;
            case PluckArp: pluckArp(); break;     case Stabs: stabs(); break;
            case SpacePad: spacePad(); break;     case Choir: choir(); break;
            case GrainCloud: grainCloud(); break; case Wind: wind(); break;
            case TablaPerc: tabla(); break;       case Clangs: clangs(); break;
            case Shakers: shakers(); break;       case StutterHits: stutter(); break;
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
        int o = octave + p.octave + (int)std::floor((double)degree / n); int d = ((degree % n) + n) % n;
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
    double om_() const { return std::pow(2.0, p.octave); }   // octave multiplier for noise-based sounds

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
        SVF fl, fr; std::normal_distribution<double> g(0, 1); double top = (5000 + 5000 * p.tone) * om_(), ph = 0;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = (double)i / N, c = std::pow(x, 1.6);
            double fc = 300 * om_() * std::pow(top / (300 * om_()), c), q = 2 + (5 + 8 * ps()) * x;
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
        for (size_t i = 0; i < N; ++i) { double x = (double)i / N; double fc = 8000 * om_() * std::pow(150.0 / 8000, x);
            double n = f.low(g(rng), fc, 1.5 + 4 * ps(), sr); ph += 2 * M_PI * (880 * om_() * std::pow(55.0 / 880, std::pow(x, 0.7))) / sr;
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

    // ================= v1.2 families =================
    std::normal_distribution<double> nd { 0, 1 };
    double noise() { return nd(rng); }
    // ---- Jungle
    void crickets() {
        int bugs = 3 + (int)(4 * ps());
        for (int b = 0; b < bugs; ++b) { double f = note(rndi(0, 6), 7) * (0.9 + 0.2 * rnd()), pan = rnd(), rate = 20 + 25 * rnd(), start = rnd() * bar;
            for (double t0 = start; t0 < p.lengthBars * bar; t0 += bar * (0.5 + rnd())) { int pulses = 3 + rndi(0, 4);
                for (int k = 0; k < pulses; ++k) { std::vector<double> s(at(0.018)); for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; s[i] = std::sin(2 * M_PI * f * t * (1 + 0.04 * ps() * t / 0.018)) * std::sin(M_PI * t / 0.018); }
                    size_t st = at(t0 + k / rate); for (size_t i = 0; i < s.size() && st + i < N; ++i) { L[st + i] += s[i] * std::cos(pan * M_PI / 2) * 0.5; R[st + i] += s[i] * std::sin(pan * M_PI / 2) * 0.5; } } } }
        stereoDone = true; delayFb = 0.15; reverbAmt = 0.15;
    }
    void frogs() {
        int croaks = (int)(p.lengthBars * (2 + 3 * ps()));
        for (int c = 0; c < croaks; ++c) { double f0 = note(rndi(0, 4), 3), dur = 0.25 + 0.2 * rnd(), pr = 25 + 15 * rnd(); std::vector<double> s(at(dur)); SVF fa, fb; double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, e = std::sin(M_PI * t / dur); ph += 2 * M_PI * pr / sr; double pulse = std::pow(0.5 + 0.5 * std::sin(ph), 6);
                double src = std::sin(2 * M_PI * f0 * (1 + 0.2 * ps() * t) * t) * pulse; s[i] = (fa.band(src, 500 + 300 * e, 6, sr) + fb.band(src, 1100, 8, sr) * 0.6) * e; }
            add(mono, at(rnd() * (p.lengthBars * bar - dur)), s, 1.5); }
        delayFb = 0.2; reverbAmt = 0.2;
    }
    void drops() {
        int n = (int)(p.lengthBars * (6 + 10 * ps()));
        for (int c = 0; c < n; ++c) { double f0 = note(rndi(0, 7), 4), dur = 0.12; std::vector<double> s(at(dur)); double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f0 * (1 + (2 + 3 * ps()) * std::pow(t / dur, 0.6)) / sr; s[i] = std::sin(ph) * std::exp(-t / 0.03) * std::min(1.0, t / 0.002); }
            add(mono, at(rndi(0, p.lengthBars * 16 - 1) * s16 + rnd() * 0.02), s); }
        reverbAmt = 0.35; delayFb = 0.3;
    }
    void wood() {
        static const double r_[] = { 1, 2.32, 4.1 }; int steps = p.lengthBars * 16; std::vector<int> deg(16); for (auto& d : deg) d = rndi(0, 6);
        for (int k = 0; k < steps; ++k) { if (rnd() > 0.35 + 0.35 * ps()) continue; double f = note(deg[k % 16], 4), dur = 0.15; std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, v = 0; for (int q = 0; q < 3; ++q) v += std::sin(2 * M_PI * f * r_[q] * t) * std::exp(-t / (0.04 / (1 + q))) / (1 + q); s[i] = v; }
            fade(s, at(0.0005), at(0.01)); add(mono, at(k * s16), s, k % 4 == 0 ? 1.0 : 0.7); }
        delayFb = 0.25;
    }
    // ---- Tribal
    void didge() {
        double ph = 0, f = note(0, 2); SVF a, b; std::vector<int> acc(16); for (auto& v : acc) v = rnd() < 0.3 + 0.3 * ps();
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N; int st = (int)(t / s16) % 16;
            double mouth = 0.5 + 0.5 * std::sin(2 * M_PI * t / (s16 * (2 + 2 * (1 - ps()))));
            double x = std::tanh(2.5 * blepSaw(ph, f * (1 + 0.003 * std::sin(2 * M_PI * 5 * t)), sr));
            double y = a.band(x, 300 + 900 * mouth, 4, sr) + 0.6 * b.band(x, 1500 + 800 * mouth, 6, sr) + 0.5 * x;
            double accent = acc[st] ? 1.0 + 0.6 * std::exp(-std::fmod(t, s16) / 0.05) : 1.0;
            mono[i] = y * accent * std::pow(std::sin(M_PI * pos), 0.2) * 0.5; }
        delayFb = 0.1; reverbAmt = 0.1;
    }
    void om() {
        double ph[4] = { 0, .25, .5, .75 }; double fs_[4] = { note(0, 2), note(0, 2) * 1.004, note(4, 2), note(0, 3) * 0.997 };
        SVF f1[4], f2[4];
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, v = std::min(1.0, pos * 1.6);    // "o" -> "m"
            double F1 = 450 - 200 * v, F2 = 850 - 250 * v, y = 0;
            for (int k = 0; k < 4; ++k) { double src = blepSaw(ph[k], fs_[k] * (1 + 0.004 * std::sin(2 * M_PI * (4.5 + k * 0.3) * t)), sr);
                y += f1[k].band(src, F1, 6, sr) + 0.5 * f2[k].band(src, F2, 8, sr); }
            mono[i] = y * std::pow(std::sin(M_PI * pos), 0.6) * 0.35; }
        reverbAmt = 0.35; delayFb = 0.1;
    }
    void jawHarp() {
        double ph = 0, f = note(0, 3); SVF a; int steps = p.lengthBars * 8; std::vector<int> on(8); for (auto& v : on) v = rnd() < 0.6 + 0.3 * ps();
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int st = (int)(t / (s16 * 2)) % 8; double ts = std::fmod(t, s16 * 2);
            double x = blepSaw(ph, f, sr); x = x > 0.6 ? 1 : -0.3;                      // buzzy reed
            double sweep = on[st] ? std::exp(-ts / (0.06 + 0.1 * ps())) : 0.0;
            double y = a.band(x, 350 + 2600 * sweep, 10 + 10 * ps(), sr);
            mono[i] = y * (on[st] ? std::min(1.0, ts / 0.003) * std::exp(-ts / 0.35) : 0.0); }
        (void) steps; delayFb = 0.2;
    }
    void toms() {
        int steps = p.lengthBars * 16; std::vector<int> pat(16); for (auto& v : pat) v = rnd() < 0.35 + 0.3 * ps() ? rndi(0, 3) : -1;
        for (int k = 0; k < steps; ++k) { int d = pat[k % 16]; bool roll = ps() > 0.6 && (k % 16) >= 12 && rnd() < 0.5;
            if (d < 0 && !roll) continue; int hits = roll ? 2 : 1;
            for (int h = 0; h < hits; ++h) { double f = note(std::max(0, d) * 2, 2) * 1.5, dur = 0.35; std::vector<double> s(at(dur)); double ph = 0;
                for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f * (1 + 0.8 * std::exp(-t / 0.03)) / sr; s[i] = (std::sin(ph) + 0.15 * noise() * std::exp(-t / 0.01)) * std::exp(-t / 0.18); }
                fade(s, at(0.0005), at(0.02)); add(mono, at(k * s16 + h * s16 / 2), s, k % 4 == 0 ? 1.0 : 0.75); } }
        delayFb = 0.15; reverbAmt = 0.15;
    }
    // ---- Sci-Fi
    void bleeps() {
        int steps = p.lengthBars * 32; double ph = 0;
        for (int k = 0; k < steps; ++k) { if (rnd() > 0.35 + 0.4 * ps()) continue; double f = note(rndi(0, 9), 5), dur = s16 / 2 * 0.8; std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { ph += f / sr; s[i] = (std::fmod(ph, 1.0) < 0.5 ? 1 : -1) * 0.5; }
            fade(s, at(0.001), at(0.004)); add(mono, at(k * s16 / 2), s); }
        int hold = 1 + (int)(3 * ps()); double held = 0; for (size_t i = 0; i < N; ++i) { if (i % hold == 0) held = std::round(mono[i] * 6) / 6; mono[i] = held; }
        lowpassAll(9000); delayFb = 0.3;
    }
    void radio() {
        SVF a; double ph = 0, wf = note(4, 6), target = wf;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            double dial = 0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * (1.5 - ps())) + 3 * std::sin(2 * M_PI * t / (bar * 3.7)));
            if (i % at(0.25) == 0) target = note(rndi(0, 9), 5 + rndi(0, 1)); wf += (target - wf) * 0.0004;
            ph += 2 * M_PI * wf / sr;
            double hiss = a.band(noise(), 400 + 3500 * dial, 2 + 6 * ps(), sr) * 0.5, whistle = std::sin(ph) * (0.2 + 0.3 * std::pow(std::sin(M_PI * dial), 8));
            double am = 0.6 + 0.4 * std::sin(2 * M_PI * 50 * t * ps());
            mono[i] = (hiss + whistle) * am * std::pow(std::sin(M_PI * pos), 0.3); }
        delayFb = 0.15;
    }
    void robot() {
        double ph = 0, f = note(rndi(0, 2), 3); SVF a, b; static const double v1[] = { 730, 270, 300, 530, 660 }, v2[] = { 1090, 2290, 870, 1840, 1720 };
        std::vector<int> syl(8); for (auto& x : syl) x = rndi(0, 4);
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int st = (int)(t / (s16 * 2)) % 8; double ts = std::fmod(t, s16 * 2);
            double fr = f * (1 + (rnd() < 0.0005 * ps() ? 0.5 : 0)); double x = blepSaw(ph, fr, sr) * std::sin(2 * M_PI * f * 1.5 * t * ps() + 1);
            double y = a.band(x, v1[syl[st]], 10, sr) + 0.7 * b.band(x, v2[syl[st]], 12, sr);
            double gate = std::min(1.0, ts / 0.005) * (ts < s16 * 1.6 ? 1.0 : std::exp(-(ts - s16 * 1.6) / 0.01));
            mono[i] = y * gate; }
        delayFb = 0.2;
    }
    void teleport() {
        int per = std::max(1, p.lengthBars); double ph = 0;
        for (int b = 0; b < per; ++b) { double dur = bar * 0.75; std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = t / dur; double f = note(0, 4) * std::pow(2.0, (2 + 2 * ps()) * x);
                ph += 2 * M_PI * f / sr; s[i] = std::sin(ph + (1 + 3 * ps()) * std::sin(ph * 2.01)) * std::sin(M_PI * x) * (0.6 + 0.4 * std::sin(2 * M_PI * 30 * t)); }
            add(mono, at(b * bar), s); }
        for (int g = 0; g < 60 * p.lengthBars; ++g) { double f = note(rndi(5, 12), 6), d = 0.04; std::vector<double> s(at(d)); for (size_t i = 0; i < s.size(); ++i) s[i] = std::sin(2 * M_PI * f * i / sr) * std::sin(M_PI * i / s.size()) * 0.3;
            add(mono, at(rnd() * p.lengthBars * bar), s); }
        reverbAmt = 0.3; delayFb = 0.3;
    }
    // ---- Arps & Stabs
    std::vector<int> arpDegrees() { std::vector<int> base = { 0, 2, 4, 7 }; if (ps() > 0.5) base.push_back(9); if (ps() > 0.8) base.push_back(11);
        int mode = rndi(0, 2); std::vector<int> o = base; if (mode == 1) std::reverse(o.begin(), o.end()); if (mode == 2) { auto r = base; std::reverse(r.begin(), r.end()); o.insert(o.end(), r.begin() + 1, r.end() - 1); } return o; }
    void acidArp() {
        shaman::AcidEngine e; e.prepare(sr); int s16i = (int)(s16 * sr); auto deg = arpDegrees(); std::vector<shaman::MidiEv> ev;
        for (int k = 0; k < p.lengthBars * 16; ++k) { double f = note(deg[k % deg.size()], 3); int midi = (int)std::lround(69 + 12 * std::log2(f / 440.0)); bool sl = rnd() < 0.2 + 0.3 * ps();
            ev.push_back({ k * s16i, 0, midi, k % 4 == 0 ? 120 : 80 }); ev.push_back({ k * s16i + (sl ? s16i + s16i / 6 : s16i / 2), 1, midi, 0 }); }
        std::sort(ev.begin(), ev.end(), [](auto& a, auto& b) { return a.offset < b.offset || (a.offset == b.offset && a.type > b.type); });
        std::vector<float> y(N); size_t k = 0;
        for (size_t s0 = 0; s0 < N; s0 += 64) { double pos = (double)s0 / N; shaman::EngineParams q; q.cutoff = 0.3 + 0.35 * std::sin(M_PI * pos); q.resonance = 0.65 + 0.3 * ps(); q.decaySec = 0.15;
            e.setParams(q); int len = (int)std::min<size_t>(64, N - s0); std::vector<shaman::MidiEv> loc;
            while (k < ev.size() && ev[k].offset < (int)(s0 + len)) { auto m = ev[k++]; m.offset -= (int)s0; loc.push_back(m); }
            shaman::renderBlock(e, y.data() + s0, len, loc.data(), (int)loc.size()); }
        for (size_t i = 0; i < N; ++i) mono[i] = y[i]; delayFb = 0.3;
    }
    void goaArp() {
        auto deg = arpDegrees(); double ph[2] = { 0, 0.5 }; SVF f;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N; int k = (int)(t / s16); double ts = std::fmod(t, s16);
            double fr = note(deg[k % deg.size()], 4); double x = blepSaw(ph[0], fr, sr) + blepSaw(ph[1], fr * 1.007, sr);
            double env = std::exp(-ts / (0.04 + 0.06 * ps())); double fc = 300 + (1500 + 3000 * std::sin(M_PI * pos)) * env;
            mono[i] = f.low(x, fc, 2 + 4 * ps(), sr) * std::min(1.0, ts / 0.002) * (ts < s16 * 0.85 ? 1.0 : 0.3) * 0.5; }
        delayFb = 0.35;
    }
    void pluckArp() {
        auto deg = arpDegrees();
        for (int k = 0; k < p.lengthBars * 16; ++k) { if (rnd() < 0.15 * (1 - ps())) continue; double f = note(deg[k % deg.size()], 4); size_t D = std::max<size_t>(2, (size_t)(sr / f));
            std::vector<double> buf(D); for (auto& v : buf) v = noise() * 0.5; std::vector<double> s(at(0.6)); size_t w = 0; double damp = 0.996 - 0.006 * (1 - ps());
            for (size_t i = 0; i < s.size(); ++i) { double a = buf[w], b = buf[(w + 1) % D]; double v = damp * 0.5 * (a + b); buf[w] = v; w = (w + 1) % D; s[i] = a; }
            fade(s, at(0.0005), at(0.02)); add(mono, at(k * s16), s, k % 4 == 0 ? 0.9 : 0.65); }
        delayFb = 0.35; reverbAmt = 0.15;
    }
    void stabs() {
        std::vector<int> chord = { 0, 2, 4 }; if (ps() > 0.5) chord.push_back(6); if (ps() > 0.75) chord[1] = 3;
        std::vector<int> when; for (int k = 0; k < p.lengthBars * 16; ++k) if ((k % 16 == 2 || k % 16 == 10 || (ps() > 0.6 && k % 16 == 7)) && rnd() < 0.85) when.push_back(k);
        for (int k : when) { int root = rndi(0, 3); double dur = s16 * (1.5 + ps()); std::vector<double> s(at(dur)); std::vector<double> ph(chord.size() * 2, 0.0); SVF f;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = 0; for (size_t c = 0; c < chord.size(); ++c) { double fr = note(root + chord[c], 4); x += blepSaw(ph[c * 2], fr * 0.996, sr) + blepSaw(ph[c * 2 + 1], fr * 1.004, sr); }
                s[i] = f.low(x / chord.size(), 400 + 5000 * std::exp(-t / 0.08), 1.5, sr) * std::exp(-t / (dur * 0.5)); }
            fade(s, at(0.001), at(0.01)); add(mono, at(k * s16), s, 0.6); }
        delayFb = 0.35; reverbAmt = 0.2;
    }
    // ---- Atmos
    void spacePad() {
        int voices = 6; std::vector<double> phl(voices, 0), phr(voices, 0); int degs[] = { 0, 2, 4, 7, 9, 11 }; SVF fl, fr;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, l = 0, r = 0;
            for (int v = 0; v < voices; ++v) { double f = note(degs[v] + (v > 3 && ps() < 0.4 ? -7 : 0), 3); l += blepSaw(phl[v], f * (1 - 0.003 * v), sr); r += blepSaw(phr[v], f * (1 + 0.003 * v), sr); }
            double fc = 400 + (800 + 1500 * ps()) * (0.5 - 0.5 * std::cos(2 * M_PI * t / (bar * 2)));
            double env = std::pow(std::sin(M_PI * pos), 0.8) / voices;
            L[i] = fl.low(l, fc, 1.5, sr) * env; R[i] = fr.low(r, fc, 1.5, sr) * env; }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.1;
    }
    void choir() {
        const int V = 5; double ph[V] = { 0 }; int degs[V] = { 0, 2, 4, 7, 9 }; SVF a[V], b[V];
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, y = 0;
            double vow = 0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * (2 - ps())));
            for (int v = 0; v < V; ++v) { double f = note(degs[v], 3) * (1 + 0.006 * std::sin(2 * M_PI * (5 + v * 0.4) * t + v));
                double src = blepSaw(ph[v], f, sr); y += a[v].band(src, 650 + 150 * vow, 7, sr) + 0.6 * b[v].band(src, 1100 - 300 * vow, 9, sr); }
            mono[i] = y * std::pow(std::sin(M_PI * pos), 0.7) * 0.25; }
        reverbAmt = 0.45; delayFb = 0.1;
    }
    void grainCloud() {
        int grains = (int)(p.lengthBars * (80 + 200 * ps()));
        for (int g = 0; g < grains; ++g) { double pos = rnd(); if (rnd() > std::sin(M_PI * pos)) continue;
            double f = note(rndi(0, 9), 4 + rndi(0, 1)), dur = 0.06 + 0.12 * rnd(); std::vector<double> s(at(dur)); double ph = rnd();
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; s[i] = (std::sin(2 * M_PI * f * t + ph) + 0.3 * std::sin(4 * M_PI * f * t)) * std::pow(std::sin(M_PI * t / dur), 2); }
            size_t st = at(pos * p.lengthBars * bar); double pan = rnd();
            for (size_t i = 0; i < s.size() && st + i < N; ++i) { L[st + i] += s[i] * std::cos(pan * M_PI / 2) * 0.35; R[st + i] += s[i] * std::sin(pan * M_PI / 2) * 0.35; } }
        stereoDone = true; reverbAmt = 0.35; delayFb = 0.2;
    }
    void wind() {
        SVF fl, fr; double whistleF = note(rndi(0, 5), 5);
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            double gust = 0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * 1.3)) * std::sin(2 * M_PI * t / (bar * 0.7) + 1);
            double fc = 300 + 2000 * gust, q = 2 + 10 * ps();
            double l = fl.band(noise(), fc, q, sr), r = fr.band(noise(), fc * 1.1, q, sr), w = ps() > 0.4 ? 0.15 * ps() * std::sin(2 * M_PI * whistleF * (1 + 0.02 * gust) * t) * gust : 0;
            double env = std::pow(std::sin(M_PI * pos), 0.5) * (0.3 + 0.7 * gust);
            L[i] = (l + w) * env; R[i] = (r + w) * env; }
        stereoDone = true; reverbAmt = 0.2; delayFb = 0.05;
    }
    // ---- Psy Perc
    void tabla() {
        int steps = p.lengthBars * 16; std::vector<int> pat(16); for (auto& v : pat) v = rnd() < 0.5 + 0.3 * ps() ? rndi(0, 2) : -1;
        for (int k = 0; k < steps; ++k) { int type = pat[k % 16]; if (type < 0) continue; double dur = type == 0 ? 0.5 : 0.18; std::vector<double> s(at(dur)); double ph = 0;
            double f = type == 0 ? note(0, 2) * 1.2 : note(rndi(2, 6), 4);
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; double bend = type == 0 ? 1 + 0.6 * (1 - std::exp(-t / 0.08)) : 1;
                ph += 2 * M_PI * f * bend / sr; s[i] = (std::sin(ph) + (type ? 0.5 * std::sin(2.76 * ph) : 0)) * std::exp(-t / (type == 0 ? 0.2 : 0.05)) + 0.2 * noise() * std::exp(-t / 0.004); }
            fade(s, at(0.0005), at(0.01)); add(mono, at(k * s16 + (k % 2 ? s16 * 0.08 * ps() : 0)), s, k % 4 == 0 ? 1.0 : 0.7); }
        delayFb = 0.15;
    }
    void clangs() {
        static const double part[] = { 1, 1.59, 2.14, 2.83, 3.71 }; int steps = p.lengthBars * 8;
        for (int k = 0; k < steps; ++k) { if (rnd() > 0.45 + 0.3 * ps()) continue; double f = note(rndi(0, 5), 3), dur = 0.4; std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, v = 0; for (int q = 0; q < 5; ++q) v += std::sin(2 * M_PI * f * part[q] * t) * std::exp(-t / (0.12 / (1 + 0.4 * q)));
                s[i] = std::tanh((1 + 2 * ps()) * v * 0.6) + 0.3 * noise() * std::exp(-t / 0.006); }
            fade(s, at(0.0005), at(0.02)); add(mono, at(k * s16 * 2 + (rnd() < 0.3 ? s16 : 0)), s, 0.7); }
        delayFb = 0.25; reverbAmt = 0.15;
    }
    void shakers() {
        Biquad hl = Biquad::hp(std::clamp(4000 * om_(), 800.0, 12000.0), sr), hr = Biquad::hp(std::clamp(4000 * om_(), 800.0, 12000.0), sr); double sw = 0.1 + 0.15 * ps();
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int k = (int)(t / s16); double ts = std::fmod(t, s16) - (k % 2 ? sw * s16 : 0); if (ts < 0) { L[i] = R[i] = 0; continue; }
            double accent = (k % 4 == 2) ? 1.0 : 0.6, env = accent * std::min(1.0, ts / 0.004) * std::exp(-ts / (0.025 + 0.03 * ps()));
            double pan = 0.5 + 0.3 * std::sin(2 * M_PI * t / bar);
            L[i] = hl(noise()) * env * std::cos(pan * M_PI / 2); R[i] = hr(noise()) * env * std::sin(pan * M_PI / 2); }
        stereoDone = true; delayFb = 0.1;
    }
    void stutter() {
        for (int b = 0; b < p.lengthBars * 4; ++b) { if (rnd() > 0.55 + 0.35 * ps()) continue; int reps = 2 + rndi(0, 2 + (int)(4 * ps())); double f = note(rndi(0, 6), 4);
            for (int r = 0; r < reps; ++r) { double step = s16 / (1 << std::min(3, r / 2)), dur = step * 0.7; std::vector<double> s(at(dur)); double ph = 0;
                for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f * (1 + 0.1 * r * ps()) / sr; s[i] = (std::tanh(3 * std::sin(ph)) * 0.6 + 0.4 * noise()) * std::exp(-t / (dur * 0.5)); }
                fade(s, at(0.0005), at(0.004)); double t0 = b * 4 * s16; for (int q = 0; q < r; ++q) t0 += s16 / (1 << std::min(3, q / 2)); add(mono, at(t0), s, 0.8); } }
        lowpassAll(12000); delayFb = 0.2;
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
        static const double catHp[] = { 250, 150, 90, 250, 80, 200, 150, 110, 150 };   // per category: keep clear of kick & bass
        double hpf = keepsLowEnd(p.family) ? 25 : catHp[categoryOf(p.family)];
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
