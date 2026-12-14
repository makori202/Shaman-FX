// v2.9 per-voice synth chain tests (run in CI). What "the filter bites, the envelope breathes" means, in numbers.
#include "../core/VoiceChain.h"
#include "../core/Tone.h"
#include "../core/Shape.h"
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

    // ---------------- 2.12 live TONE (relative to the rendered tone) and MOTION LFO
    {   LiveTone t; t.prepare(SR); std::mt19937 g(9); std::uniform_real_distribution<float> u(-0.5f, 0.5f); bool same = true;
        for (int i = 0; i < 48000; ++i) { float a = u(g), b = u(g), l = a, r = b; t.process(l, r, 0.6, 0.6); if (l != a || r != b) same = false; }
        CHECK(same, "TONE at the preset's own value = the rendered sound untouched (bit-exact) - live = the WAV"); }
    {   auto band = [&](double tone, double f) { LiveTone t; t.prepare(SR); double e = 0, ei = 0;
            for (int i = 0; i < 48000; ++i) { float x = (float) (0.1 * std::sin(2 * M_PI * f * i / SR)), l = x, r = x; t.process(l, r, tone, 0.6); if (i > 24000) { e += l * l; ei += x * x; } }
            return 10 * std::log10(e / ei); };
        const double d10 = band(0.3, 10000), d100 = band(0.3, 100), b10 = band(1.0, 10000), b100 = band(1.0, 100), z = band(0.0, 1000);
        CHECK(d10 < -12 && std::fabs(d100) < 0.5, "TONE turned down (0.3): 10 kHz %.1f dB, 100 Hz %.1f dB", d10, d100);
        CHECK(b10 > 6 && std::fabs(b100) < 0.5, "TONE turned up (1.0): 10 kHz %+.1f dB, 100 Hz %+.1f dB", b10, b100);
        CHECK(z < -10, "TONE at 0: 1 kHz %.1f dB (closed to ~300 Hz)", z); }
    {   ShapeParams sp; sp.lfoDepth = 1; const double top = Shape::lfoCutoffOct(sp, 16000, 1), bot = Shape::lfoCutoffOct(sp, 16000, -1);
        const double fTop = 16000 * std::pow(2.0, top), fBot = 16000 * std::pow(2.0, bot);
        CHECK(fTop <= 20001 && fTop > 15000 && fBot < 400, "LFO on an open filter (16 kHz) swings %.0f Hz .. %.0f Hz - the whole cycle is heard (was half above the top)", fBot, fTop);
        ShapeParams hp; hp.lfoDepth = 1; const double hTop = 40 * std::pow(2.0, Shape::lfoCutoffOct(hp, 40, 1)), hBot = 40 * std::pow(2.0, Shape::lfoCutoffOct(hp, 40, -1));
        CHECK(hBot >= 19.9 && hTop > 2000, "LFO on a high-pass at 40 Hz swings %.0f .. %.0f Hz", hBot, hTop);
        ShapeParams sm; sm.lfoDepth = 0.25; CHECK(std::fabs(Shape::lfoCutoffOct(sm, 2000, 1)) < 0.6, "LFO depth 25%% = %.2f octaves (fine control low down)", Shape::lfoCutoffOct(sm, 2000, 1));
        ShapeParams vol; vol.lfoDest = 1; vol.lfoDepth = 1; CHECK(Shape::lfoCutoffOct(vol, 2000, 1) == 0, "LFO on VOLUME leaves the cutoff alone"); }
    {   // VOLUME / PAN / SMOOTH / NOTE trigger / RISE
        auto lfoRun = [&](ShapeParams sp, int n, std::vector<float>* L, std::vector<float>* R, int noteAt = -1, double beat0 = 0) { Shape s; s.prepare(SR); s.set(sp); s.reset();
            for (int i = 0; i < n; ++i) { if (i == noteAt) s.noteOn(); float l = 0.5f, r = 0.5f; s.process(l, r, beat0 + i / SR * 2.0, 120); if (L) L->push_back(l); if (R) R->push_back(r); } };
        ShapeParams v; v.voiceMode = true; v.lfoDest = 1; v.lfoDepth = 1; v.lfoRate = 2; std::vector<float> L, R; lfoRun(v, 48000, &L, &R);
        float mn = 1, mx = 0; for (float x : L) { mn = std::min(mn, x); mx = std::max(mx, x); }
        CHECK(mn < 0.01 && mx <= 0.5001f, "LFO VOLUME at full depth: %.3f .. %.3f (dips to silence, never louder)", mn, mx);
        ShapeParams pn; pn.voiceMode = true; pn.lfoDest = 2; pn.lfoDepth = 1; pn.lfoRate = 2; L.clear(); R.clear(); lfoRun(pn, 48000, &L, &R);
        double maxL = 0, minL = 1; for (float x : L) { maxL = std::max(maxL, (double) x); minL = std::min(minL, (double) x); }
        CHECK(maxL > 0.69 && minL < 0.01, "LFO PAN sweeps left-right (left %.2f .. %.2f)", minL, maxL);
        ShapeParams sq; sq.voiceMode = true; sq.lfoDest = 1; sq.lfoDepth = 1; sq.lfoShape = LfoSquare; sq.lfoRate = 2; auto jump = [&](double smooth) { sq.lfoSmooth = smooth; std::vector<float> a; lfoRun(sq, 48000, &a, nullptr);
            double j = 0; for (size_t i = 1; i < a.size(); ++i) j = std::max(j, (double) std::fabs(a[i] - a[i - 1])); return j; };
        const double hard = jump(0), soft = jump(0.5);
        CHECK(hard > 0.4 && soft < 0.01, "LFO SMOOTH on a square: biggest step %.3f -> %.4f (no clicks)", hard, soft);
        ShapeParams nt; nt.voiceMode = true; nt.lfoTrig = 1; nt.lfoDepth = 1; nt.lfoRate = 4; nt.lfoShape = LfoSawUp; Shape s; s.prepare(SR); s.set(nt); s.reset(); double atNote = 9, later = 0;
        for (int i = 0; i < 60000; ++i) { if (i == 30011) s.noteOn(); float l = 0, r = 0; s.process(l, r, 0.37 + i / SR * 2.0, 120); if (i == 30011) atNote = s.lfoValue(); if (i == 30011 + 24000) later = s.lfoValue(); }
        CHECK(atNote < -0.99 && later > atNote + 0.4, "LFO NOTE trigger (1 bar saw): restarts at the note (%.2f), a beat later %.2f", atNote, later);
        ShapeParams rs; rs.voiceMode = true; rs.lfoDepth = 1; rs.lfoRise = 0.25; rs.lfoShape = LfoSquare; Shape s2; s2.prepare(SR); s2.set(rs); s2.reset(); double early = 0, late = 0;
        for (int i = 0; i < 110000; ++i) { if (i == 10) s2.noteOn(); float l = 0, r = 0; s2.process(l, r, i / SR * 2.0, 120); if (i == 4800) early = std::fabs(s2.lfoValue()); if (i == 105000) late = std::fabs(s2.lfoValue()); }
        CHECK(early < 0.15 && late > 0.99, "LFO RISE (4 beats = 2 s): %.2f after 0.1 s, %.2f after 2.2 s", early, late);
        ShapeParams tr; tr.voiceMode = true; tr.lfoDepth = 1; tr.lfoRate = 2; tr.lfoFeel = 2; tr.lfoShape = LfoSawUp; Shape s3; s3.prepare(SR); s3.set(tr); s3.reset(); int wraps = 0; double prev = -1;
        for (int i = 0; i < 96000; ++i) { float l = 0, r = 0; s3.process(l, r, i / SR * 2.0, 120); if (s3.lfoValue() < prev - 1) ++wraps; prev = s3.lfoValue(); }
        CHECK(wraps == 5, "LFO 1/4 TRIPLET: a new cycle every 2/3 beat (%d restarts in 4 beats, want 5)", wraps); }
    printf(fails ? "\n%d VOICE TEST(S) FAILED\n" : "\nALL VOICE TESTS PASSED\n", fails); return fails ? 1 : 0;
}
