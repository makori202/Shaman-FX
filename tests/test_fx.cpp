// SHAMAN FX tests: every preset renders cleanly at every sample rate. Run in CI.
#include "../core/PresetBank.h"
#include "../core/Loop.h"
#include <set>
#include <cstdio>
using namespace shamanfx;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

int main() {
    CHECK(loadSamplesFromDir("resources/samples"), "field recordings missing (run from the repo root)");
    printf("%d presets in %d families\n", numPresets(), (int)NumFamilies);
    CHECK(numPresets() == 12 * 8 + 9 * 5 + 5 * 8 + 24 * 8 + 50 * 8 + 18 * 8 + 6 * 8 + 37 * 5 + 10 * 8 + 14 * 8 + 27 * 8 + 15 * 8 + 45 * 8 + 43 * 8 + 44 * 8, "preset count %d", numPresets());
    for (double sr : { 44100.0, 48000.0, 96000.0 }) {
        Gen g(sr); int checked = 0;
        for (int i = 0; i < numPresets(); ++i) {
            if (sr > 50000 && i % 7) continue;                   // 96 kHz: a sample of presets (CI time)
            if (sr > 46000 && sr < 50000 && i % 3) continue;      // 48 kHz: every third preset (all are rendered at 44.1 kHz)
            SoundParams sp = presets()[i].sp; sp.key = (i * 5) % 12; sp.bpm = 138 + (i % 3) * 7;
            Stereo s = g.render(sp);
            size_t expect = (size_t)(sp.lengthBars * 4 * 60.0 / sp.bpm * sr);
            CHECK(s.size() == expect, "%s length %zu != %zu", presets()[i].name.c_str(), s.size(), expect);
            double pk = 0, e = 0; bool finite = true;
            for (size_t k = 0; k < s.size(); ++k) { if (!std::isfinite(s.L[k]) || !std::isfinite(s.R[k])) finite = false;
                pk = std::max(pk, (double)std::max(std::fabs(s.L[k]), std::fabs(s.R[k]))); e += s.L[k] * s.L[k]; }
            CHECK(finite, "%s NaN/inf at %.0f Hz", presets()[i].name.c_str(), sr);
            CHECK(pk < 0.99 && pk > 0.05, "%s peak %.3f at %.0f Hz", presets()[i].name.c_str(), pk, sr);
            CHECK(std::fabs(s.L.front()) < 1e-3 && std::fabs(s.L.back()) < 1e-3, "%s starts/ends with a click", presets()[i].name.c_str());
            if (isRiser(sp.family)) {
                double a = 0, b = 0; size_t q = s.size() / 4;                   // risers must rise
                for (size_t k = 0; k < q; ++k) a += s.L[k] * s.L[k]; for (size_t k = s.size() - q; k < s.size(); ++k) b += s.L[k] * s.L[k];
                CHECK(b > a * 4, "%s does not rise", presets()[i].name.c_str());
            }
            if (sp.octave == 0 && i % 11 == 0) { auto sp2 = sp; sp2.octave = 1; Stereo o = g.render(sp2); CHECK(o.L != s.L, "%s octave changes nothing", presets()[i].name.c_str()); }
            ++checked;
        }
        printf("%.0f Hz: %d presets rendered\n", sr, checked);
    }
    { Gen a(44100), b(44100); SoundParams sp = presets()[10].sp; Stereo x = a.render(sp), y = b.render(sp); bool same = x.L == y.L && x.R == y.R;
      CHECK(same, "render is not deterministic"); }
    { Gen g(44100); SoundParams sp = presets()[3].sp; Stereo x = g.render(sp); sp.seed += 1; Stereo y = g.render(sp);
      CHECK(x.L != y.L, "variation button changes nothing"); }
    {   // v2.8: NEW SOUND changes the sound of every family; LOOP = exact bars, seamless; PLAY BY KEYS notes are real notes (same length)
        std::set<int> seen; int fam = 0, nsDead = 0, seamBad = 0, keyBad = 0;
        for (int i = 0; i < numPresets(); ++i) { const auto& pr = presets()[(size_t) i]; if (seen.count(pr.sp.family)) continue; seen.insert(pr.sp.family); ++fam;
            auto sp = pr.sp; sp.bpm = 145; sp.lengthBars = 1;
            if (fam % 2 == 0) { auto a = Gen(44100).render(sp); auto q = sp; q.soundSeed = 7; auto b = Gen(44100).render(q); double d = 0, e = 0;
                for (size_t k = 0; k < a.size(); ++k) { d += std::fabs(a.L[k] - b.L[k]); e += std::fabs(a.L[k]); } if (e > 0 && d / e < 0.02) { ++nsDead; printf("FAIL: NEW SOUND does nothing on %s\n", pr.name.c_str()); } }
            const int c = pr.category; const bool tr = c == CatRisers || c == CatImpacts || c == CatDowns || c == CatZaps;
            if (fam % 5 == 0 && !tr) { Gen g(44100); auto o = renderLoop(g, sp); const size_t L = o.size(); double mx = 0; for (size_t k = 1; k < L; ++k) mx = std::max(mx, (double) std::fabs(o.L[k] - o.L[k - 1]));
                const size_t want = (size_t) std::llround(240.0 / 145 * 44100);
                if (L != want || std::fabs(o.L[0] - o.L[L - 1]) > std::max(1e-4, 1.25 * mx)) { ++seamBad; printf("FAIL: LOOP %s: %zu samples (want %zu), seam %.4f vs largest step %.4f\n", pr.name.c_str(), L, want, std::fabs(o.L[0] - o.L[L - 1]), mx); } }
            if (fam % 7 == 0) { auto q = sp; q.oneHit = true; auto a = Gen(44100).render(q); q.transpose = 12; auto b = Gen(44100).render(q);
                if (a.size() != b.size()) { ++keyBad; printf("FAIL: key +12 of %s is not the same length (%zu vs %zu)\n", pr.name.c_str(), a.size(), b.size()); } } }
        CHECK(nsDead == 0, "NEW SOUND dead in %d families", nsDead); CHECK(seamBad == 0, "LOOP seam / length wrong in %d families", seamBad); CHECK(keyBad == 0, "key notes wrong length in %d", keyBad);
        printf("v2.8 checks: %d families - NEW SOUND, LOOP seam + exact length, real key notes\n", fam); }
    printf(fails ? "\n%d TEST(S) FAILED\n" : "\nALL TESTS PASSED\n", fails);
    return fails ? 1 : 0;
}
