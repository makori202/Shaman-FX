// SHAMAN FX 2.11 live FX rack tests (CI): every module measured.
#include "../core/FxRack.h"
#include <cstdio>
#include <random>
using namespace shamanfx;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); fails++; } else { printf("ok:   "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static const double SR = 48000;
int main() {
    { FxRack fx; fx.prepare(SR); FxParams p; std::mt19937 g(1); std::uniform_real_distribution<float> u(-1, 1); bool same = true;
      for (int i = 0; i < 20000; ++i) { float a = u(g), b = u(g), l = a, r = b; fx.process(l, r, p, i / SR * 2, 120); if (l != a || r != b) same = false; }
      CHECK(same, "all FX off = the sound untouched (bit-exact)"); }
    { FxRack fx; fx.prepare(SR); FxParams p; p.dlyOn = true; p.dlyTime = 3; p.dlyFb = 0.5; p.dlyMix = 1; p.dlyTone = 0.5; int peak = -1; double best = 0;
      for (int i = 0; i < (int) SR; ++i) { float l = i == 0 ? 1.0f : 0.0f, r = l; fx.process(l, r, p, -1, 120); if (i > 100 && std::fabs(l) > best) { best = std::fabs(l); peak = i; } }
      CHECK(std::abs(peak - 24000) < 60, "DELAY 1/4 at 120 BPM: first echo at %.1f ms (want 500)", peak / SR * 1000); }
    { FxRack fx; fx.prepare(SR); FxParams p; p.dlyOn = true; p.dlyTime = 1; p.dlyFb = 0.95; p.dlyMix = 1; double pk = 0; bool fin = true; std::mt19937 g(2); std::uniform_real_distribution<float> u(-1, 1);
      for (int i = 0; i < (int) (SR * 30); ++i) { float l = i < SR ? u(g) : 0.0f, r = l; fx.process(l, r, p, -1, 145); if (!std::isfinite(l)) fin = false; if (i > SR * 25) pk = std::max(pk, (double) std::fabs(l)); }
      CHECK(fin && pk < 1.5, "DELAY feedback 95%% for 30 s: no runaway (peak at the end %.3f)", pk); }
    { auto tail = [&](double size) { FxRack fx; fx.prepare(SR); FxParams p; p.revOn = true; p.revSize = size; p.revMix = 1; double e1 = 0, e2 = 0;
          for (int i = 0; i < (int) (SR * 3); ++i) { float l = i < 480 ? 0.5f : 0.0f, r = l; fx.process(l, r, p, -1, 120); if (i > SR * 0.2 && i < SR * 0.4) e1 += l * l; if (i > SR * 1.0 && i < SR * 1.2) e2 += l * l; }
          return 10 * std::log10((e2 + 1e-20) / (e1 + 1e-20)); };
      const double small = tail(0.1), big = tail(1.0);
      CHECK(big > small + 10 && small < -20, "REVERB size: 0.8 s after the hit small room %.1f dB, big hall %.1f dB", small, big); }
    { FxRack fx; fx.prepare(SR); FxParams p; p.revOn = true; p.revSize = 0.8; p.revMix = 1; double e1 = 0, e2 = 0; std::mt19937 g(3); std::uniform_real_distribution<float> u(-0.3f, 0.3f);
      for (int i = 0; i < (int) (SR * 6); ++i) { if (i == (int) SR) p.revFreeze = true; float l = i < SR ? u(g) : 0.0f, r = l; fx.process(l, r, p, -1, 120);
          if (i > SR * 1.5 && i < SR * 2) e1 += l * l; if (i > SR * 5.5) e2 += l * l; }
      CHECK(10 * std::log10(e2 / e1) > -3, "REVERB FREEZE holds the wash: 4 s later still %.1f dB", 10 * std::log10(e2 / e1)); }
    for (int t = 0; t < 3; ++t) { FxRack fx; fx.prepare(SR); FxParams p; p.drvOn = true; p.drvType = t; p.drvAmt = 0.9; std::mt19937 g(4); std::normal_distribution<double> n(0, 0.15); double ei = 0, eo = 0;
      for (int i = 0; i < (int) (SR * 2); ++i) { float x = (float) n(g), l = x, r = x; fx.process(l, r, p, -1, 120); if (i > SR / 2) { ei += x * x; eo += l * l; } }
      CHECK(std::fabs(10 * std::log10(eo / ei)) < 3, "DRIVE %s at 90%%: level changes %+.1f dB (dirtier, not louder or quieter)", drvTypeName(t), 10 * std::log10(eo / ei)); }
    { FxRack fx; fx.prepare(SR); FxParams p; p.duckOn = true; p.duckDepth = 1.0; p.duckRel = 0.5; double at0 = 0, atMid = 0;
      for (int i = 0; i < (int) (SR * 2); ++i) { float l = 0.5f, r = 0.5f; fx.process(l, r, p, i / SR * 2.0, 120); const double f = std::fmod(i / SR * 2.0, 1.0);
          if (i > SR && f > 0.02 && f < 0.03) at0 = l; if (i > SR && f > 0.74 && f < 0.75) atMid = l; }
      CHECK(20 * std::log10(at0 / 0.5) < -12 && 20 * std::log10(atMid / 0.5) > -1, "DUCK on the beat %.1f dB, three quarters later %.1f dB", 20 * std::log10(at0 / 0.5), 20 * std::log10(atMid / 0.5)); }
    { FxRack fx; fx.prepare(SR); FxParams p; p.phaOn = true; p.phaMix = 1; p.phaDepth = 0; std::mt19937 g(5); std::normal_distribution<double> n(0, 0.2);
      // a fixed phaser (depth 0) must cut notches into white noise: compare energy in narrow bands
      std::vector<float> y; for (int i = 0; i < (int) (SR * 2); ++i) { float x = (float) n(g), l = x, r = x; fx.process(l, r, p, 0.0, 120); y.push_back(l); }
      double mn = 1e9, mx = 0; for (double f = 100; f < 8000; f *= 1.05) { double w = 2 * std::cos(2 * M_PI * f / SR), s1 = 0, s2 = 0; for (size_t i = 24000; i < y.size(); ++i) { double s0 = y[i] + w * s1 - s2; s2 = s1; s1 = s0; }
          double m = s1 * s1 + s2 * s2 - w * s1 * s2; mn = std::min(mn, m); mx = std::max(mx, m); }
      CHECK(10 * std::log10(mx / mn) > 20, "PHASER cuts notches: %.0f dB between peaks and notches", 10 * std::log10(mx / mn)); }
    { FxRack fx; fx.prepare(SR); FxParams p; p.drvOn = p.phaOn = p.dlyOn = p.revOn = p.duckOn = true; bool ok = true;
      for (int i = 0; i < (int) (SR * 60); ++i) { float l = i < SR ? 0.5f * (float) std::sin(i * 0.05) : 0.0f, r = l; fx.process(l, r, p, -1, 145); if (!std::isfinite(l) || std::fabs(l) > 4) ok = false; }
      float l = 0, r = 0; fx.process(l, r, p, -1, 145); CHECK(ok && std::fabs(l) < 1e-3, "everything on, 60 s (59 of silence): stays finite, rings out (%.2e)", (double) std::fabs(l)); }
    printf(fails ? "\n%d FX TEST(S) FAILED\n" : "\nALL FX TESTS PASSED\n", fails); return fails ? 1 : 0;
}
