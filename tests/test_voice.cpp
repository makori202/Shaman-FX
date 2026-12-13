// v2.9 per-voice synth chain tests (run in CI). What "the filter bites, the envelope breathes" means, in numbers.
#include "../core/VoiceChain.h"
#include <cstdio>
#include <vector>
#include <random>
using namespace shamanfx;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); fails++; } else { printf("ok:   "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static const double SR = 48000;
static double gainAt(VoiceChainParams p, double f, double amp = 0.01) {      // steady-state sine gain
    VoiceChain v; v.prepare(SR); v.noteOn(60, 1, p); double e = 0, ei = 0; const int N = 48000;
    for (int i = 0; i < N; ++i) { float x = (float) (amp * std::sin(2 * M_PI * f * i / SR)), l = x, r = x; v.process(l, r, p, 0); if (i > N / 2) { e += l * l; ei += x * x; } }
    return std::sqrt(e / ei); }
int main() {
    { VoiceChainParams p; VoiceChain v; v.prepare(SR); v.noteOn(60, 1, p); bool same = true; std::mt19937 rng(1); std::uniform_real_distribution<float> u(-0.5f, 0.5f);
      for (int i = 0; i < 20000; ++i) { float a = u(rng), b = u(rng), l = a, r = b; v.process(l, r, p, 0); if (l != a || r != b) same = false; }
      CHECK(same, "filter open + no drive = the sound exactly as rendered (bit-exact)"); }
    for (int t : { 0, 1, 3 }) for (double fc : { 200.0, 1000.0, 5000.0 }) { VoiceChainParams p; p.type = t; p.cutoff = fc; p.fS = 0;
        double g = 20 * std::log10(gainAt(p, fc)), want = t == 1 ? -3.0 : -3.0;
        CHECK(std::fabs(g - want) < 0.6, "%s cutoff %.0f Hz: %.2f dB at the cutoff (want -3)", t == 0 ? "LP12" : t == 1 ? "LP24" : "HP", fc, g); }
    for (double fc : { 300.0, 2000.0 }) { VoiceChainParams p; p.cutoff = fc; p.res = 1; double pk = 20 * std::log10(gainAt(p, fc) / gainAt(p, fc / 8));
        CHECK(pk >= 12, "LP12 full resonance at %.0f Hz: peak %.1f dB above the passband (want >= 12)", fc, pk); }
    for (double fc : { 200.0, 1000.0, 4000.0, 10000.0 }) { VoiceChainParams p; p.type = 5; p.cutoff = fc; p.res = 0.92; double best = 0, bf = 0;
        for (double c = -24; c <= 24; c += 0.5) { double f = fc * std::pow(2.0, c / 12); if (f > SR * 0.45) break; double gg = gainAt(p, f, 0.002); if (gg > best) { best = gg; bf = f; } }
        double st = 12 * std::log2(bf / fc); CHECK(std::fabs(st) <= 1.0, "LADDER 303 resonance at cutoff %.0f Hz peaks at %.0f Hz (%+.1f semitones; want within 1)", fc, bf, st); }
    { VoiceChainParams a; a.cutoff = 15000; a.type = 0; VoiceChainParams b = a; b.drive = 24; std::mt19937 rng(2); std::normal_distribution<double> n(0, 0.15);
      double e0 = 0, e1 = 0; VoiceChain va, vb; va.prepare(SR); vb.prepare(SR); va.noteOn(60, 1, a); vb.noteOn(60, 1, b);
      for (int i = 0; i < 96000; ++i) { float x = (float) n(rng), l = x, r = x, l2 = x, r2 = x; va.process(l, r, a, 0); vb.process(l2, r2, b, 0); if (i > 24000) { e0 += l * l; e1 += l2 * l2; } }
      double db = 10 * std::log10(e1 / e0); CHECK(std::fabs(db) <= 3, "DRIVE 0 -> 24 dB changes the level by %+.1f dB (want within 3: dirtier, not quieter)", db); }
    { VoiceChainParams p; p.cutoff = 300; p.envAmt = 0.8; p.fA = 0.002; p.fD = 0.3; p.fS = 0; VoiceChain a, b; a.prepare(SR); b.prepare(SR); a.noteOn(60, 1, p);
      double ca = 0, cb = 0; for (int i = 0; i < (int) (0.15 * SR); ++i) { if (i == (int) (0.1 * SR)) b.noteOn(60, 1, p); float l = 0, r = 0, l2 = 0, r2 = 0; a.process(l, r, p, 0); b.process(l2, r2, p, 0); }
      ca = a.cutoffNow(); cb = b.cutoffNow(); CHECK(cb > ca * 1.5, "each note has its own filter envelope: 150 ms vs 50 ms after their notes, cutoff %.0f vs %.0f Hz", ca, cb); }
    { VoiceChainParams p; p.cutoff = 200; p.envAmt = 1; p.fA = 0.5; p.fD = 1; p.fS = 1; VoiceChain v; v.prepare(SR); v.noteOn(60, 1, p); double at50 = 0, at600 = 0;
      for (int i = 0; i < (int) (0.7 * SR); ++i) { float l = 0, r = 0; v.process(l, r, p, 0); if (i == (int) (0.05 * SR)) at50 = v.cutoffNow(); if (i == (int) (0.6 * SR)) at600 = v.cutoffNow(); }
      CHECK(at50 < 400 && at600 > 8000, "filter ATTACK 500 ms: cutoff %.0f Hz at 50 ms, %.0f Hz at 600 ms (it opens slowly)", at50, at600); }
    { VoiceChainParams p; p.cutoff = 300; p.keytrack = 1; VoiceChain a, b; a.prepare(SR); b.prepare(SR); a.noteOn(48, 1, p); b.noteOn(72, 1, p);
      for (int i = 0; i < 4800; ++i) { float l = 0, r = 0; a.process(l, r, p, 0); float l2 = 0, r2 = 0; b.process(l2, r2, p, 0); }
      CHECK(std::fabs(std::log2(b.cutoffNow() / a.cutoffNow()) - 2) < 0.05, "KEYTRACK 100%%: 2 octaves up the keyboard = cutoff x %.2f (want 4)", b.cutoffNow() / a.cutoffNow()); }
    { VoiceChainParams p; p.cutoff = 300; p.envAmt = 1; p.velFilt = 1; p.fS = 1; p.fA = 0.001; VoiceChain a, b; a.prepare(SR); b.prepare(SR); a.noteOn(60, 1.0, p); b.noteOn(60, 0.3, p);
      for (int i = 0; i < 9600; ++i) { float l = 0, r = 0; a.process(l, r, p, 0); float l2 = 0, r2 = 0; b.process(l2, r2, p, 0); }
      CHECK(a.cutoffNow() > b.cutoffNow() * 4, "VELOCITY -> FILTER: hard hit opens to %.0f Hz, soft hit %.0f Hz", a.cutoffNow(), b.cutoffNow()); }
    { // zipper: a MiniLab knob (128 steps) sweeping cutoff 40 Hz -> 16 kHz in 1 s on a sine must be as smooth as a continuous sweep
      auto sweep = [&](bool stepped) { VoiceChainParams p; p.res = 0.5; VoiceChain v; v.prepare(SR); v.noteOn(60, 1, p); double worst = 0, y1 = 0, y2 = 0;
        for (int i = 0; i < 48000; ++i) { double x = i / 48000.0; if (stepped) x = std::floor(x * 127) / 127; p.cutoff = 40 * std::pow(400.0, x);
          float in = (float) (0.3 * std::sin(2 * M_PI * 220 * i / SR)), l = in, r = in; v.process(l, r, p, 0); double d2 = l - 2 * y1 + y2; y2 = y1; y1 = l; if (i > 4800) worst = std::max(worst, std::fabs(d2)); }
        return worst; };
      double c = sweep(false), s = sweep(true); CHECK(s < c * 1.3, "CUTOFF swept with 128 MIDI steps is as smooth as continuous (%.5f vs %.5f)", s, c); }
    { VoiceChainParams p; p.type = 5; p.cutoff = 1000; p.res = 1; p.drive = 24; VoiceChain v; v.prepare(SR); v.noteOn(60, 1, p); bool ok = true; double pk = 0;
      for (int i = 0; i < 96000; ++i) { float x = (float) (0.9 * ((i / 100) % 2 ? 1 : -1)), l = x, r = x; v.process(l, r, p, 0); if (!std::isfinite(l)) ok = false; pk = std::max(pk, (double) std::fabs(l)); }
      CHECK(ok && pk < 3.1, "LADDER at full resonance + full drive on a loud square stays finite and bounded (peak %.2f)", pk); }
    printf(fails ? "\n%d VOICE TEST(S) FAILED\n" : "\nALL VOICE TESTS PASSED\n", fails); return fails ? 1 : 0;
}
