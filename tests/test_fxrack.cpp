// SHAMAN FX live FX rack tests (CI): every module measured (2.11), 2.12 upgrades + RISE.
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

    // ---------------- 2.12
    auto goertzel = [](const std::vector<float>& y, size_t from, double f) { double w = 2 * std::cos(2 * M_PI * f / SR), s1 = 0, s2 = 0;
        for (size_t i = from; i < y.size(); ++i) { const double s0 = y[i] + w * s1 - s2; s2 = s1; s1 = s0; } return s1 * s1 + s2 * s2 - w * s1 * s2; };
    {   // switching modules on and off never clicks: a steady sine, modules toggled every 0.25 s, compared with the same modules left on
        auto run = [&](bool toggle) { FxRack fx; fx.prepare(SR); FxParams p; double worst = 0, prev = 0; const double w = 2 * M_PI * 440 / SR;
            for (int i = 0; i < (int) (SR * 4); ++i) { const int ph = (int) (i / (SR * 0.25));
                p.drvOn = toggle ? ph % 2 : true; p.phaOn = toggle ? (ph / 2) % 2 : true; p.dlyOn = toggle ? (ph / 4) % 2 : true; p.revOn = toggle ? (ph / 3) % 2 : true;
                p.drvType = 0; p.drvAmt = 0.4; p.dlyMix = 0.3;
                float l = (float) (0.5 * std::sin(w * i)), r = l; fx.process(l, r, p, i / SR * 2, 120); const double d2 = l - prev; if (i > (int) (SR * 0.3)) worst = std::max(worst, std::fabs(d2)); prev = l; }
            return worst; };
        const double tog = run(true), steady = std::max(run(false), 0.5 * 2 * M_PI * 440 / SR);
        CHECK(tog < steady * 1.3, "switching DRIVE / PHASER / DELAY / REVERB on and off: no click (largest step %.3f, with everything simply on %.3f)", tog, steady); }
    {   // DELAY switched off: the echoes ring out (like a send), then the rack is bit-exact again
        FxRack fx; fx.prepare(SR); FxParams p; p.dlyOn = true; p.dlyTime = 3; p.dlyFb = 0.4; p.dlyMix = 1; double echo = 0; bool same = true;
        for (int i = 0; i < (int) (SR * 12); ++i) { if (i == 2000 + (int) (SR * 0.1)) p.dlyOn = false; float a = i == 2000 ? 1.0f : 0.0f, l = a, r = a; fx.process(l, r, p, -1, 120);
            if (i > 25000 && i < 27000) echo = std::max(echo, (double) std::fabs(l)); if (i > SR * 11 && (l != a || r != a)) same = false; }
        float a = 0.3f, l = a, r = a; fx.process(l, r, p, -1, 120);
        CHECK(echo > 0.2 && same && l == a, "DELAY off after 100 ms: the 500 ms echo still rings (%.2f), later the rack is bit-exact again", echo); }
    {   // DELAY DUCK: echoes step back while the sound plays, bloom when it stops
        auto run = [&](double duck, double& under, double& gap) { FxRack fx; fx.prepare(SR); FxParams p; p.dlyOn = true; p.dlyTime = 1; p.dlyFb = 0.5; p.dlyMix = 1; p.dlyDuck = duck;
            std::mt19937 g(7); std::normal_distribution<double> n(0, 0.2); under = gap = 0;
            for (int i = 0; i < (int) (SR * 3); ++i) { const float x = i < SR * 2 ? (float) n(g) : 0.0f; float l = x, r = x; fx.process(l, r, p, -1, 120);
                const double wet = l - x; if (i > SR && i < SR * 2) under += wet * wet; if (i > SR * 2.25 && i < SR * 2.6) gap += wet * wet; } };
        double u0, g0, u1, g1; run(0, u0, g0); run(1, u1, g1);
        CHECK(10 * std::log10(u1 / u0) < -9 && 10 * std::log10(g1 / g0) > -3, "DELAY DUCK: echoes under the sound %.1f dB, once it stops they come back (%.1f dB)",
              10 * std::log10(u1 / u0), 10 * std::log10(g1 / g0)); }
    {   // REVERB LOW CUT keeps the low end out of the wash
        auto wash = [&](double cut, double f) { FxRack fx; fx.prepare(SR); FxParams p; p.revOn = true; p.revMix = 1; p.revLowCut = cut; p.revSize = 0.6; std::vector<float> y;
            for (int i = 0; i < (int) (SR * 2); ++i) { float x = (float) (0.3 * std::sin(2 * M_PI * f * i / SR)), l = x, r = x; fx.process(l, r, p, -1, 120); y.push_back(l - 0.5f * x); }
            return goertzel(y, (size_t) SR, f); };
        const double low = 10 * std::log10(wash(250, 60) / wash(20, 60)), high = 10 * std::log10(wash(250, 2000) / wash(20, 2000));
        CHECK(low < -10 && std::fabs(high) < 2, "REVERB LOW CUT 250 Hz: 60 Hz in the wash %.1f dB, 2 kHz %.1f dB", low, high); }
    {   // REVERB PRE-DELAY moves the start of the wash
        auto onset = [&](double pre) { FxRack fx; fx.prepare(SR); FxParams p; p.revOn = true; p.revMix = 1; p.revPre = pre; p.revLowCut = 20;
            for (int i = 0; i < (int) SR; ++i) { float x = i < 48 ? 0.8f : 0.0f, l = x, r = x; fx.process(l, r, p, -1, 120); if (i > 60 && std::fabs(l) > 2e-3) return i / SR * 1000; } return -1.0; };
        const double a = onset(0), b = onset(100);
        CHECK(std::fabs((b - a) - 100) < 6, "REVERB PRE-DELAY 100 ms: the wash starts %.1f ms later", b - a); }
    {   // DRIVE TAPE is oversampled: a hard-driven 7 kHz sine leaves almost nothing at the frequencies its harmonics would fold to
        FxRack fx; fx.prepare(SR); FxParams p; p.drvOn = true; p.drvType = 0; p.drvAmt = 0.8; std::vector<float> y;
        for (int i = 0; i < (int) (SR * 1.5); ++i) { float x = (float) (0.4 * std::sin(2 * M_PI * 7000 * i / SR)), l = x, r = x; fx.process(l, r, p, -1, 120); y.push_back(l); }
        const double f0 = goertzel(y, (size_t) (SR / 2), 7000), a1 = goertzel(y, (size_t) (SR / 2), 13000), a2 = goertzel(y, (size_t) (SR / 2), 1000), a3 = goertzel(y, (size_t) (SR / 2), 15000);
        const double worst = 10 * std::log10(std::max({ a1, a2, a3 }) / f0);
        CHECK(worst < -45, "DRIVE TAPE 80%% on 7 kHz: folded-back grit at 1 / 13 / 15 kHz %.0f dB under the note", worst); }
    {   // a fresh rack with DELAY already on (DRAG WAV) takes the very first sample: the hit at sample 0 is echoed at full level
        FxRack fx; fx.prepare(SR); FxParams p; p.dlyOn = true; p.dlyTime = 3; p.dlyFb = 0.3; p.dlyMix = 1; double echo = 0;
        for (int i = 0; i < 26000; ++i) { float l = i == 0 ? 1.0f : 0.0f, r = l; fx.process(l, r, p, -1, 120); if (i > 23000) echo = std::max(echo, (double) std::fabs(l)); }
        CHECK(echo > 0.9, "a fresh rack with DELAY on (DRAG WAV) echoes the very first hit (%.2f)", echo); }
    {   // 2.13 DUCK SIDECHAIN: follows the real kick; nothing on the sidechain for 2 s -> back to the beat
        FxRack fx; fx.prepare(SR); FxParams p; p.duckOn = true; p.duckSc = true; p.duckDepth = 1; p.duckRel = 0.2;
        double onKick = 1, between = 0, fallback = 1;
        for (int i = 0; i < (int) (SR * 6); ++i) { const double t = i / SR;
            const double kick = t < 3 ? (std::fmod(t, 0.5) < 0.08 ? 0.8 : 0.0) : 0.0;          // a kick every 0.5 s (NOT on the 120 bpm beat grid used below: offset)
            float l = 0.5f, r = 0.5f; fx.process(l, r, p, i / SR * 2 + 0.25, 120, kick);
            if (t > 1 && t < 3) { const double ph = std::fmod(t, 0.5); if (ph > 0.02 && ph < 0.06) onKick = std::min(onKick, (double) l / 0.5); if (ph > 0.45) between = std::max(between, (double) l / 0.5); }
            if (t > 5.2) { const double f = std::fmod(i / SR * 2 + 0.25, 1.0); if (f > 0.005 && f < 0.02) fallback = std::min(fallback, (double) l / 0.5); } }
        CHECK(onKick < 0.1 && between > 0.85 && fallback < 0.3, "DUCK SIDECHAIN: on the kick %.0f dB, between kicks %.1f dB, sidechain silent 2 s -> ducks on the beat again (%.0f dB)",
              20 * std::log10(onKick + 1e-9), 20 * std::log10(between), 20 * std::log10(fallback + 1e-9)); }
    {   // RISE: waits for the bar, pitches every repeat higher, ends exactly on the bar line, then the sound is untouched again
        FxRack fx; fx.prepare(SR); FxParams p; p.riseBars = 2; p.risePitch = 12; p.riseBuild = 0; p.riseStut = 1; p.riseGap = false; const double bpm = 120, bps = bpm / 60 / SR;
        std::vector<float> y; std::vector<double> prog; bool before = true, after = true;
        for (int i = 0; i < (int) (SR * 7); ++i) { const double beat = i * bps; if (i == (int) (0.5 / bps)) fx.riseGo();
            float a = (float) (0.4 * std::sin(2 * M_PI * 220 * i / SR)), l = a, r = a; fx.process(l, r, p, beat, bpm); y.push_back(l); prog.push_back(fx.riseProgress());
            if (beat > 0.6 && beat < 3.99 && l != a) before = false; if (beat > 12.1 && l != a) after = false; }
        auto freqAt = [&](double b0, double b1) { const size_t i0 = (size_t) (b0 / bps), i1 = (size_t) (b1 / bps); int zc = 0;
            for (size_t i = i0 + 1; i < i1; ++i) if ((y[i - 1] < 0) != (y[i] < 0)) ++zc; return zc / 2.0 / ((i1 - i0) / SR); };
        const double fFirst = freqAt(4.05, 4.45), fRepeat = freqAt(5.02, 5.3), fLate = freqAt(8.02, 8.2), fEnd = freqAt(10.51, 10.57);
        CHECK(before, "RISE pressed mid-bar: the sound is untouched until the next bar line");
        CHECK(prog[(size_t) (11.99 / bps)] > 0.99 && prog[(size_t) (12.02 / bps)] < -0.9 && after, "RISE of 2 bars ends exactly on the bar line (beat 12) and the sound is untouched after it");
        CHECK(fFirst < 240 && fRepeat > fFirst * 1.05 && fLate > fRepeat && fEnd > fLate, "RISE: every repeat higher - %.0f Hz (first beat), %.0f, %.0f, %.0f Hz near the end",
              fFirst, fRepeat, fLate, fEnd); }
    {   // 2.14 RISE: grid-locked repeats of the strongest hit, a real build (louder), a clean gap before the drop, no aliasing
        const double bpm = 145, bps = bpm / 60 / SR; const int bars = 4; const double len = bars * 4.0;
        auto src = [&](size_t i) { const double b = i * bps, ph = b - std::floor(b), t = ph / bps / SR;     // a hit on every beat, quiet in between
            return (float) (0.5 * std::exp(-t * 30) * std::sin(2 * M_PI * 180 * t) + 0.01 * std::sin(2 * M_PI * 900 * i / SR)); };
        auto run = [&](FxParams p, std::vector<float>& y, std::vector<float>& dry) { FxRack fx; fx.prepare(SR); const size_t n = (size_t) ((len + 8) / bps); y.resize(n); dry.resize(n);
            for (size_t i = 0; i < n; ++i) { float a = src(i), l = a, r = a; dry[i] = a; if (i == (size_t) (2.0 / bps)) fx.riseGo(); fx.process(l, r, p, i * bps, bpm); y[i] = l; } };
        auto rms = [&](const std::vector<float>& y, double b0, double b1) { const size_t i0 = (size_t) (b0 / bps), i1 = (size_t) (b1 / bps); double e = 0; for (size_t i = i0; i < i1; ++i) e += (double) y[i] * y[i]; return std::sqrt(e / (double) (i1 - i0)); };
        std::vector<float> y, dry;
        {   FxParams p; p.riseBars = bars; p.riseBuild = 0; p.riseStut = 1; p.riseGap = false; run(p, y, dry);
            int slots = 0, onGrid = 0, quiet = 0;
            for (double t = 4; t < len - 1; ) { const double u = t / len, S = u < 0.5 ? 1.0 : u < 0.75 ? 0.5 : 0.25;   // 1/4 .. 1/16 slots
                const size_t i0 = (size_t) ((4 + t) / bps), i1 = (size_t) ((4 + t + S) / bps), ie = i0 + (size_t) (0.012 * SR); float mx = 0, head = 0;
                for (size_t i = i0; i < i1; ++i) { mx = std::max(mx, std::abs(y[i])); if (i < ie) head = std::max(head, std::abs(y[i])); }
                ++slots; if (head >= 0.7f * mx) ++onGrid; else if (getenv("DBG")) printf("  slot at beat %.2f (%.3f): head %.2f of max %.2f\n", t, S, head, mx); if (mx < 0.05) ++quiet; t += S; }
            CHECK(onGrid == slots && quiet == 0, "RISE 2.14: every repeat starts on its grid slot with the hit at full strength (%d of %d), none grabbed a quiet moment (%d quiet)", onGrid, slots, quiet); }
        {   FxParams p; p.riseBars = bars; run(p, y, dry);                                                  // defaults: BUILD 0.7, STUTTER 0.6, GAP on
            const double q1 = 20 * std::log10(rms(y, 4, 4 + len / 4) / rms(dry, 4, 4 + len / 4)), q4 = 20 * std::log10(rms(y, 4 + len * 0.75, 4 + len - 0.5) / rms(dry, 4 + len * 0.75, 4 + len - 0.5));
            const double gap = 20 * std::log10(rms(y, 4 + len - 0.45, 4 + len - 0.02) / rms(dry, 4, 4 + len) + 1e-9);
            bool after = true; for (size_t i = (size_t) ((4 + len + 0.25) / bps); i < y.size(); ++i) if (y[i] != dry[i]) { after = false; break; }
            float pk = 0; for (float v : y) pk = std::max(pk, std::abs(v));
            CHECK(q4 - q1 > 4 && gap < -40 && after && pk <= 1.0f, "RISE 2.14 builds: %+.1f dB first quarter -> %+.1f dB last quarter, gap before the drop %.0f dB, the drop is the dry sound, peak %.2f",
                  q1, q4, gap, pk); }
        {   FxParams p; p.riseBars = bars; p.risePitch = 24; p.riseBuild = 0; p.riseStut = 1; p.riseGap = false;   // an 8 kHz tone read 4x faster is above Nyquist: it must vanish, not fold back
            FxRack fx; fx.prepare(SR); const size_t n = (size_t) ((len + 6) / bps); std::vector<float> o(n);
            for (size_t i = 0; i < n; ++i) { float l = (float) (0.5 * std::sin(2 * M_PI * 8000 * i / SR)), r = l; if (i == (size_t) (2.0 / bps)) fx.riseGo(); fx.process(l, r, p, i * bps, bpm); o[i] = l; }
            const double end = 20 * std::log10(rms(o, 4 + len * 0.875, 4 + len) / (0.5 / std::sqrt(2.0)) + 1e-9);
            CHECK(end < -20, "RISE 2.14: no aliasing when it reads fast - an 8 kHz tone pitched +24 is gone (%.1f dB), not folded back as grit", end); }
    }
    {   // RISE with the transport stopped starts at once
        FxRack fx; fx.prepare(SR); FxParams p; p.riseBars = 2; fx.riseGo(); float l = 0.1f, r = 0.1f; fx.process(l, r, p, -1, 120);
        CHECK(fx.riseProgress() >= 0, "RISE with the transport stopped starts right away"); }
    printf(fails ? "\n%d FX TEST(S) FAILED\n" : "\nALL FX TESTS PASSED\n", fails); return fails ? 1 : 0;
}
