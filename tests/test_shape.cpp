// SHAMAN FX tests: the live SHAPE chain (filter, LFO, envelope, drive, width). Run in CI.
#include "../core/Shape.h"
#include <cstdio>
#include <vector>
#include <random>
using namespace shamanfx;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); fails++; } else { printf("ok: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static const double SR = 48000;
static double run(ShapeParams p, std::vector<float> in, std::vector<float>* outL = nullptr, std::vector<float>* outR = nullptr, double beat0 = -1) {
    Shape s; s.prepare(SR); s.set(p); s.reset(); double e = 0;
    for (size_t i = 0; i < in.size(); ++i) { float l = in[i], r = in[i] * 0.5f; s.process(l, r, beat0 < 0 ? -1 : beat0 + i / SR * 145 / 60, 145);
        if (outL) outL->push_back(l); if (outR) outR->push_back(r); if (i > in.size() / 4) e += (double) l * l; }
    return e;
}
static std::vector<float> noise(size_t n) { std::mt19937 g(1); std::normal_distribution<float> d(0, 0.3f); std::vector<float> v(n); for (auto& x : v) x = d(g); return v; }
static std::vector<float> sine(double f, size_t n) { std::vector<float> v(n); for (size_t i = 0; i < n; ++i) v[i] = 0.3f * (float) std::sin(2 * M_PI * f * i / SR); return v; }
static double hiEnergy(const std::vector<float>& x) { double e = 0, prev = 0; for (size_t i = x.size() / 4; i < x.size(); ++i) { double d = x[i] - prev; prev = x[i]; e += d * d; } return e; }   // crude: differentiator ~ highs

int main() {
    auto n = noise(96000);
    { ShapeParams p; std::vector<float> L; run(p, n, &L); bool same = true; for (size_t i = 0; i < n.size(); ++i) if (L[i] != n[i]) same = false;
      CHECK(same, "default settings = bit-exact bypass (old presets sound unchanged)"); }
    { ShapeParams p; p.cutoff = 800; std::vector<float> L, D; run(p, n, &L); ShapeParams o; run(o, n, &D);
      double r = hiEnergy(L) / hiEnergy(D); CHECK(r < 0.02, "LP 800 Hz removes highs (hi-energy ratio %.4f)", r); }
    { ShapeParams p; p.type = FiltHP; p.cutoff = 2000; auto s = sine(60, 96000); double e0 = 0; for (size_t i = 24000; i < s.size(); ++i) e0 += s[i] * s[i];
      double e = run(p, s); CHECK(e < e0 * 1e-3, "HP 2 kHz kills a 60 Hz sine (%.1f dB)", 10 * std::log10(e / e0 + 1e-30)); }
    { ShapeParams a; a.cutoff = 1000; a.res = 0; ShapeParams b = a; b.res = 1; auto s = sine(1000, 96000);
      double ea = run(a, s), eb = run(b, s); CHECK(eb > ea * 30, "RESONANCE boosts the cutoff region (+%.1f dB)", 10 * std::log10(eb / ea)); }
    { ShapeParams p; p.type = FiltLP24; p.res = 1; p.drive = 24; p.lfoDepth = 1; p.lfoShape = LfoSH; p.lfoRate = 0; p.envAmt = 1; p.envDecay = 0.05; p.cutoff = 300;
      for (int t = 0; t < NumFilterTypes; ++t) { p.type = t; std::vector<float> L; Shape s; s.prepare(SR); s.set(p); s.reset(); bool fin = true; double pk = 0;
        for (size_t i = 0; i < n.size(); ++i) { if (i % 4800 == 0) s.trigger(); float l = n[i] * 3, r = -n[i]; s.process(l, r, -1, 145); if (!std::isfinite(l) || !std::isfinite(r)) fin = false; pk = std::max(pk, (double) std::fabs(l)); }
        CHECK(fin && pk < 40, "%s at max resonance + drive + fast S&H LFO + envelope stays stable (peak %.2f)", filterTypeName(t), pk); } }
    { ShapeParams p; p.res = 1; p.cutoff = 500; std::vector<float> imp(SR * 2, 0.0f); imp[10] = 1; std::vector<float> L; run(p, imp, &L);
      double tail = 0; for (size_t i = L.size() - 4800; i < L.size(); ++i) tail = std::max(tail, (double) std::fabs(L[i]));
      CHECK(tail < 1e-3, "impulse at max resonance rings out (tail %.6f)", tail); }
    { ShapeParams p; p.width = 0; std::vector<float> L, R; run(p, n, &L, &R); bool mono = true; for (size_t i = 0; i < L.size(); ++i) if (std::fabs(L[i] - R[i]) > 1e-6) mono = false;
      CHECK(mono, "WIDTH 0 = mono"); }
    { ShapeParams p; p.cutoff = 1000; p.lfoDepth = 1; p.lfoRate = 2; Shape s; s.prepare(SR); s.set(p); s.reset(); double mn = 9, mx = -9; float l = 0, r = 0;
      for (int i = 0; i < 48000; ++i) { s.process(l, r, i / SR * 145 / 60, 145); mn = std::min(mn, s.lfoValue()); mx = std::max(mx, s.lfoValue()); }
      CHECK(mx > 0.99 && mn < -0.99, "tempo-synced LFO sweeps full range (%.2f .. %.2f)", mn, mx); }
    { // v2.1: the knob must be "alive": across 25%..75% of its travel the level at 1 kHz must change a lot
      auto cutAt = [](double v) { return 40 * std::pow(400.0, v); };
      double lo = Shape::magnitude(FiltLP24, cutAt(0.25), 0.3, 1000), hi = Shape::magnitude(FiltLP24, cutAt(0.75), 0.3, 1000);
      CHECK(20 * std::log10(hi / lo) > 24, "CUTOFF knob 25%%->75%% moves 1 kHz by %.1f dB", 20 * std::log10(hi / lo));
      double r0 = Shape::magnitude(FiltLP12, 1000, 0, 1000), r5 = Shape::magnitude(FiltLP12, 1000, 0.5, 1000), r1 = Shape::magnitude(FiltLP12, 1000, 1, 1000);
      CHECK(20 * std::log10(r5 / r0) > 8 && 20 * std::log10(r1 / r0) > 24 && 20 * std::log10(r1 / r0) < 30, "RESONANCE peak (v2.8 musical curve): half %.1f dB, full %.1f dB", 20 * std::log10(r5 / r0), 20 * std::log10(r1 / r0)); }
    { // v2.8 CLEAN: a sine at the cutoff with resonance at half stays undistorted (old version: hard tanh = harsh)
      for (double rv : { 0.5, 0.8 }) { ShapeParams p; p.cutoff = 1000; p.res = rv; auto s = sine(1000, 96000); std::vector<float> L; run(p, s, &L);
        auto goertzel = [&](double f) { double w = 2 * M_PI * f / SR, c = 2 * std::cos(w), s1 = 0, s2 = 0; for (size_t i = 48000; i < L.size(); ++i) { double s0 = L[i] + c * s1 - s2; s2 = s1; s1 = s0; } return std::sqrt(s1 * s1 + s2 * s2 - c * s1 * s2); };
        double h1 = goertzel(1000), h3 = goertzel(3000); CHECK(h3 / h1 < 0.01, "RESONANCE %.0f%% on a loud sine stays clean (3rd harmonic %.2f%%)", rv * 100, 100 * h3 / h1); } }
    { // v2.8 SMOOTH: a MiniLab knob sends 128 steps; turning it must sound like one sweep, not a staircase of clicks
      auto sweep = [&](bool stepped) { ShapeParams p; p.res = 0.6; Shape s; s.prepare(SR); s.set(p); s.reset(); auto in = sine(220, 96000); double worst = 0, y1 = 0, y2 = 0;
        for (size_t i = 0; i < in.size(); ++i) { double x = (double) i / in.size(); if (stepped) x = std::floor(x * 127) / 127; p.cutoff = 200 * std::pow(20.0, x); s.set(p);
          float l = in[i], r = in[i]; s.process(l, r, -1, 145); double d2 = l - 2 * y1 + y2; y2 = y1; y1 = l; if (i > 4800) worst = std::max(worst, std::fabs(d2)); } return worst; };
      double cont = sweep(false), step = sweep(true); CHECK(step < cont * 1.25, "CUTOFF turned in 128 MIDI steps is as smooth as a continuous sweep (%.5f vs %.5f)", step, cont); }
    { // v2.8 LEVEL: turning resonance up does not make the sound jump in level (broadband, LP 1 kHz)
      ShapeParams a; a.cutoff = 1000; ShapeParams b = a; b.res = 1; double ea = run(a, n), eb = run(b, n), db = 10 * std::log10(eb / ea);
      CHECK(std::fabs(db) < 6, "RESONANCE 0 -> 100%% changes the overall level by %.1f dB only", db); }
    { ShapeParams a; a.type = FiltLadder; a.cutoff = 1000; ShapeParams b = a; b.res = 0.9; auto s = sine(1000, 96000);
      double ea = run(a, s), eb = run(b, s); CHECK(eb > ea * 4, "LADDER resonance boosts the cutoff (+%.1f dB)", 10 * std::log10(eb / ea)); }
    { ShapeParams p; p.type = FiltLadder; p.cutoff = 800; std::vector<float> L, D; run(p, n, &L); ShapeParams o; run(o, n, &D);
      double r = hiEnergy(L) / hiEnergy(D); CHECK(r < 0.01, "LADDER 800 Hz removes highs (%.4f)", r); }
    printf(fails ? "\n%d SHAPE TEST(S) FAILED\n" : "\nALL SHAPE TESTS PASSED\n", fails);
    return fails ? 1 : 0;
}
