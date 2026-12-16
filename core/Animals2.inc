    // ================= v2.15: Animals 2 =================
    // Included inside class Gen. Every call is built the way the animal makes it (research notes: docs/animals2-research.md):
    //   mammals, some birds and reptiles  -> vox():   a larynx source (jitter, shimmer, vibrato, subharmonics, bursts of chaos, breath)
    //                                                through 5 formants set by the length of the vocal tract (bigger animal = longer
    //                                                tract = lower, closer formants), a mouth that opens and closes, and radiation
    //   most birds                        -> syr():   the syrinx: one or two independent near-pure voices, trills (FM), flutter (AM),
    //                                                a tracheal resonance and some rasp
    //   insects and frogs                 -> pulses(): a carrier tone gated into pulses, pulses grouped into chirps
    // The first call of every preset starts right at the top, so HIT mode and ONE SHOT get it at once.
    struct Vx {
        double dur = 1;
        std::function<double(double)> f0, amp, mouth, tractAt, chaosAt;
        double tract = 17, bright = 0.5, jit = 0.15, jitMs = 30, shim = 0.1, vibHz = 0, vibSt = 0, sub = 0, chaos = 0, noise = 0.05, drive = 1.3;
        double f2 = 1, f3 = 1;                                     // fine tune of formants 2 and 3
    };
    std::vector<double> vox(const Vx& v) {
        std::vector<double> s(atR(v.dur)); const size_t n = s.size(); if (n < 16) return s;
        SVF fm[5], tilt, air; double ph = 0, ph2 = 0, jit = 0, jitT = 0, shim = 0, shimT = 0, rad = 0, pk = 0;
        const double jc = 1 - std::exp(-1 / (std::max(0.5, v.jitMs) * 0.001 * sr)), fast = 1 - std::exp(-1 / (0.0008 * sr));
        int cnt = 0; const int upd = std::max(1, (int)(sr * 0.001));
        for (size_t i = 0; i < n; ++i) {
            const double x = (double)i / n, t = i / sr, ch = std::clamp(v.chaos * (v.chaosAt ? v.chaosAt(x) : 1.0), 0.0, 1.0);
            if (--cnt <= 0) { cnt = upd; jitT = noise(); shimT = noise(); }
            jit += (jitT - jit) * (jc + (fast - jc) * ch); shim += (shimT - shim) * jc;
            const double st = v.jit * (1 + 5 * ch) * jit + v.vibSt * std::sin(2 * M_PI * v.vibHz * t);
            const double f = std::max(8.0, v.f0(x) * std::pow(2.0, st / 12.0));
            double src = tilt.low(blepSaw(ph, f, sr), std::min(sr * 0.12, f * (1.5 + 14 * v.bright)), 0.707, sr);   // (low-Q filters kept under sr/8: stable at any rate)
            ph2 += f * 0.5 / sr; if (ph2 >= 1) ph2 -= 1;
            src *= 1 + v.sub * std::sin(2 * M_PI * ph2);           // period doubling: subharmonics between the harmonics
            pk += 0.25 * (noise() - pk);
            src = src * (1 - 0.6 * ch) + pk * (v.noise + 1.2 * ch) * (0.7 + 0.3 * src);   // breath, and the noisy part of chaos
            const double m = v.mouth ? std::clamp(v.mouth(x), 0.0, 1.0) : 0.5, L = v.tractAt ? v.tractAt(x) : v.tract;
            const double base = 35000.0 / (4 * std::max(2.0, L)); double out = 0;
            for (int k = 0; k < 5; ++k) {
                double F = base * (2 * k + 1) * (k == 0 ? 0.6 + 0.8 * m : k == 1 ? (0.85 + 0.3 * m) * v.f2 : k == 2 ? v.f3 : 1.0);
                if (F > sr * 0.16) break;
                out += fm[k].band(src, F, F / (50 + 0.07 * F), sr) * (k == 0 ? 1.0 : 0.75 / k) * (0.35 + 0.65 * m);
            }
            const double y = out - 0.85 * rad; rad = out;              // radiation from the mouth
            const double sat = std::tanh(v.drive * y * 1.1) / std::tanh(std::max(0.3, v.drive * 1.1));   // gentle - real throats are rough, not fuzzed
            s[i] = air.low(sat, std::min(sr * 0.12, 5500.0), 0.707, sr) * v.amp(x) * (1 + 0.6 * v.shim * shim);   // air and distance take the fizz off the top
        }
        fade(s, at(0.002), at(0.015)); normPeak(s, 0.8); return s;
    }
    struct Sy {
        double dur = 0.3;
        std::function<double(double)> f0, amp, f0b;
        double ampB = 0, harm = 0.1, trillHz = 0, trillSt = 0, amHz = 0, amDep = 0, breath = 0.03, rasp = 0;
    };
    std::vector<double> syr(const Sy& v) {
        std::vector<double> s(atR(v.dur)); const size_t n = s.size(); if (n < 16) return s;
        double ph = 0, phb = 0, r = 0; SVF tr;
        for (size_t i = 0; i < n; ++i) {
            const double x = (double)i / n, t = i / sr;
            const double f = v.f0(x) * std::pow(2.0, v.trillSt * std::sin(2 * M_PI * v.trillHz * t) / 12.0);
            ph += 2 * M_PI * f / sr; if (ph > 2 * M_PI * 64) ph -= 2 * M_PI * 64;
            double y = std::sin(ph) + v.harm * std::sin(2 * ph) + 0.6 * v.harm * v.harm * std::sin(3 * ph);
            if (v.f0b) { phb += 2 * M_PI * v.f0b(x) / sr; if (phb > 2 * M_PI * 64) phb -= 2 * M_PI * 64; y += v.ampB * std::sin(phb); }
            r += 0.3 * (noise() - r);
            y *= 1 - v.amDep * (0.5 + 0.5 * std::sin(2 * M_PI * v.amHz * t)) + v.rasp * r;
            y += v.breath * tr.band(noise(), std::min(sr * 0.16, f), 4, sr);
            s[i] = y * v.amp(x);
        }
        fade(s, at(0.0015), at(0.008)); normPeak(s, 0.8); return s;
    }
    // carrier tone gated into pulses (pulseMs long, every periodMs), `count` pulses
    std::vector<double> pulses(double carrier, double pulseMs, double periodMs, int count, double harm, double noiseMix, double glide = 0) {
        const double dur = (count - 1) * periodMs * 0.001 + pulseMs * 0.001 + 0.01; std::vector<double> s(atR(dur)); double ph = 0; SVF bp;
        for (size_t i = 0; i < s.size(); ++i) {
            const double t = i / sr, ms = t * 1000.0; const int k = (int)(ms / periodMs); const double inP = ms - k * periodMs;
            const double f = carrier * (1 + glide * (inP / pulseMs - 0.5)); ph += 2 * M_PI * f / sr;
            const double g = k < count && inP < pulseMs ? std::pow(std::sin(M_PI * inP / pulseMs), 0.6) : 0.0;
            const double tone = std::sin(ph) + harm * std::sin(2 * ph) + 0.5 * harm * std::sin(3 * ph);
            s[i] = g * (tone * (1 - noiseMix) + noiseMix * 3 * bp.band(noise(), std::min(sr * 0.16, carrier), 2, sr));
        }
        normPeak(s, 0.8); return s;
    }
    // a buffer length rounded (not truncated): a duration like 0.3 - 0.12 x 0.5 must give the same number of samples - and so draw the same
    // random numbers - on every compiler and CPU (one sample more shifted the noise of everything after it)
    size_t atR(double sec) const { return (size_t) std::max(0LL, std::llround(sec * sr)); }
    static void normPeak(std::vector<double>& s, double to) { double pk = 0; for (double v : s) pk = std::max(pk, std::abs(v)); if (pk > 1e-9) for (double& v : s) v *= to / pk; }
    double rp(double a, double b) { return a + (b - a) * rnd(); }
    static double env(double x, double a, double r) { return x < a ? x / a : x > 1 - r ? std::max(0.0, (1 - x) / r) : 1.0; }
    // calls spread over the length: the first right at the top, the rest anywhere (not past the end)
    template <class F> void spread(double perBar, double callSec, F make) {
        const int n = std::max(1, (int)(p.lengthBars * (perBar + 0.5 * perBar * ps())));
        for (int c = 0; c < n; ++c) { const double t = c == 0 ? 0.005 : startIn(callSec); make(t, c == 0 ? 0.5 : 0.15 + 0.7 * rnd(), c); } }
    void a2done(double rev, double fb) { stereoDone = true; reverbAmt = rev; delayFb = fb; }

    // ---------- big cats, bears, deer ----------
    void a2LionRoar() {     // moaning roars that swell, then a falling row of grunts (the classic lion roaring bout)
        spread(0.35, 5.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 2), 2) * 1.2;
            for (int k = 0; k < 2; ++k) { Vx v; v.dur = 1.3 + 0.4 * rnd(); v.tract = 32; v.bright = 0.45; v.sub = 0.45; v.chaos = 0.55; v.noise = 0.12; v.drive = 2.2;
                v.f0 = [=](double x) { return f0 * (0.75 + 0.55 * bell(x * 1.1)); }; v.amp = [](double x) { return std::pow(bell(x), 0.7); };
                v.mouth = [](double x) { return 0.2 + 0.8 * bell(x); }; v.chaosAt = [](double x) { return bell(x); };
                panAdd(vox(v), t, pan, 1.0); t += v.dur + 0.25; }
            const int g = 4 + rndi(0, 4); for (int j = 0; j < g; ++j) { Vx v; v.dur = 0.3; v.tract = 32; v.bright = 0.4; v.sub = 0.4; v.chaos = 0.4; v.noise = 0.15; v.drive = 2;
                v.f0 = [=](double x) { return f0 * (0.85 - 0.2 * x); }; v.amp = [](double x) { return env(x, 0.08, 0.6); };
                panAdd(vox(v), t, pan, 0.8 * std::pow(0.88, j)); t += 0.55 + 0.25 * j / g; } });
        a2done(0.45, 0.12); }
    void a2TigerRoar() {    // a single explosive "aaaoom" roar with a rough throat, and a soft chuff (prusten)
        spread(0.4, 2.5, [&](double t, double pan, int) { Vx v; const double f0 = note(rndi(0, 2), 2) * 1.6; v.dur = 1.1 + 0.3 * rnd(); v.tract = 30; v.bright = 0.5; v.sub = 0.35; v.chaos = 0.75; v.noise = 0.15; v.drive = 2.5;
            v.f0 = [=](double x) { return f0 * (1.3 - 0.6 * x); }; v.amp = [](double x) { return env(x, 0.06, 0.55); }; v.mouth = [](double x) { return 1.0 - 0.7 * x; }; v.chaosAt = [](double x) { return 1.0 - 0.5 * x; };
            panAdd(vox(v), t, pan, 1.0);
            if (rnd() < 0.6) { Vx c; c.dur = 0.35; c.tract = 26; c.f0 = [](double) { return 40.0; }; c.noise = 1.2; c.bright = 0.1; c.amp = [](double x) { return std::sin(M_PI * x) * (0.7 + 0.3 * std::sin(2 * M_PI * 3 * x)); };
                panAdd(vox(c), t + v.dur + 0.4, pan, 0.45); } });
        a2done(0.4, 0.1); }
    void a2LeopardSaw() {   // "sawing": a row of rasping grunts, breathing in and out like a saw through wood
        spread(0.35, 5.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 2), 2) * 1.1; const int k = 8 + rndi(0, 6);
            for (int j = 0; j < k; ++j) { const bool in = j % 2 == 1; Vx v; v.dur = in ? 0.16 : 0.22; v.tract = 24; v.bright = 0.55; v.sub = 0.5; v.chaos = 0.8; v.noise = in ? 0.6 : 0.25; v.drive = 2.2;
                v.f0 = [=](double x) { return f0 * (in ? 1.25 : 1.0) * (1 - 0.15 * x); }; v.amp = [](double x) { return env(x, 0.15, 0.5); };
                panAdd(vox(v), t, pan, in ? 0.55 : 0.9); t += in ? 0.24 : 0.3; } });
        a2done(0.35, 0.1); }
    void a2JaguarGrunt() {  // deep, hoarse coughing grunts in a short series
        spread(0.45, 3.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 2), 2) * 0.95; const int k = 5 + rndi(0, 3);
            for (int j = 0; j < k; ++j) { Vx v; v.dur = 0.28; v.tract = 28; v.bright = 0.4; v.sub = 0.6; v.chaos = 0.7; v.noise = 0.3; v.drive = 2.4;
                v.f0 = [=](double x) { return f0 * (1.1 - 0.25 * x); }; v.amp = [](double x) { return env(x, 0.05, 0.6); }; v.mouth = [](double x) { return 0.8 - 0.5 * x; };
                panAdd(vox(v), t, pan, 0.9); t += 0.42 + 0.05 * rnd(); } });
        a2done(0.35, 0.1); }
    void a2BearGrowl() {    // a long, low, shaking growl with a huff at the end
        spread(0.3, 3.0, [&](double t, double pan, int) { Vx v; const double f0 = note(rndi(0, 2), 1) * 1.2; v.dur = 1.6 + 0.6 * rnd(); v.tract = 30; v.bright = 0.35; v.sub = 0.7; v.chaos = 0.65; v.noise = 0.25; v.drive = 2.6; v.jitMs = 60; v.jit = 0.6;
            v.f0 = [=](double x) { return f0 * (0.9 + 0.25 * bell(x)); }; v.amp = [](double x) { return std::pow(bell(x), 0.4) * (0.8 + 0.2 * std::sin(2 * M_PI * 9 * x)); };
            v.mouth = [](double x) { return 0.3 + 0.4 * bell(x); }; v.chaosAt = [](double x) { return 0.6 + 0.4 * std::sin(2 * M_PI * 2.5 * x); };
            panAdd(vox(v), t, pan, 1.0);
            Vx h; h.dur = 0.4; h.tract = 30; h.f0 = [](double) { return 60.0; }; h.noise = 1.5; h.bright = 0.1; h.amp = [](double x) { return env(x, 0.05, 0.7); }; panAdd(vox(h), t + v.dur + 0.1, pan, 0.4); });
        a2done(0.35, 0.08); }
    void a2RedDeerRoar() {  // a rutting stag: the larynx drops, so the formants fall during each roar; roars in a bout
        spread(0.35, 5.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 2), 2) * 1.2; const int k = 2 + rndi(0, 3);
            for (int j = 0; j < k; ++j) { Vx v; v.dur = 1.0 + 0.4 * rnd(); v.bright = 0.45; v.sub = 0.4; v.chaos = 0.5; v.noise = 0.15; v.drive = 2.4;
                v.tractAt = [](double x) { return 45 + 30 * std::min(1.0, x * 2.5); }; v.f0 = [=](double x) { return f0 * (1.05 - 0.2 * x); };
                v.amp = [](double x) { return env(x, 0.1, 0.35); }; v.mouth = [](double x) { return 0.4 + 0.5 * bell(x); };
                panAdd(vox(v), t, pan, 1.0); t += v.dur + 0.35 + 0.2 * rnd(); } });
        a2done(0.55, 0.15); }
    void a2ElkBugle() {     // a bull elk bugle: a low grunt sliding up to a whistled scream and back down, then chuckles
        spread(0.3, 4.0, [&](double t, double pan, int) { Vx v; const double f0 = note(rndi(0, 3), 4) * 1.4; v.dur = 1.7 + 0.4 * rnd(); v.tract = 55; v.bright = 0.08; v.noise = 0.06; v.jit = 0.08; v.vibHz = 6; v.vibSt = 0.25; v.drive = 1.2;
            v.f0 = [=](double x) { return f0 * (x < 0.2 ? 0.35 + 3.0 * x : x < 0.7 ? 0.95 + 0.9 * (x - 0.2) : 1.4 - 1.6 * (x - 0.7)); };
            v.amp = [](double x) { return env(x, 0.08, 0.25); }; v.mouth = [](double x) { return 0.3 + 0.7 * bell(x); };
            panAdd(vox(v), t, pan, 1.0); double tc = t + v.dur + 0.1;
            for (int j = 0, k = 3 + rndi(0, 3); j < k; ++j) { Vx g; g.dur = 0.15; g.tract = 50; g.bright = 0.4; g.chaos = 0.5; g.noise = 0.3; g.f0 = [=](double) { return f0 * 0.3; }; g.amp = [](double x) { return env(x, 0.1, 0.6); };
                panAdd(vox(g), tc, pan, 0.6); tc += 0.22; } });
        a2done(0.6, 0.2); }
    // ---------- farm & domestic ----------
    void a2HorseWhinny() {  // a whinny: a high fluttering call that falls, with a second, lower voice under it (horses use two)
        spread(0.35, 2.5, [&](double t, double pan, int) { const double f0 = note(rndi(0, 3), 5) * 1.3; Vx v; v.dur = 1.3 + 0.3 * rnd(); v.tract = 38; v.bright = 0.5; v.noise = 0.08; v.drive = 1.6; v.vibHz = 14; v.vibSt = 1.2; v.jit = 0.3;
            v.f0 = [=](double x) { return f0 * (1.15 - 0.55 * x); }; v.amp = [](double x) { return env(x, 0.06, 0.4); }; v.mouth = [](double x) { return 0.9 - 0.5 * x; };
            Vx b = v; b.f0 = [=](double x) { return f0 * 0.42 * (1.1 - 0.4 * x); }; b.vibSt = 0.2; b.bright = 0.3;
            panAdd(vox(v), t, pan, 0.85); panAdd(vox(b), t, pan, 0.4);
            Vx s; s.dur = 0.45; s.tract = 38; s.f0 = [](double) { return 50.0; }; s.noise = 1.4; s.bright = 0.05; s.amp = [](double x) { return env(x, 0.05, 0.6) * (0.6 + 0.4 * std::sin(2 * M_PI * 14 * x)); }; panAdd(vox(s), t + v.dur + 0.15, pan, 0.35); });
        a2done(0.4, 0.12); }
    void a2DonkeyBray() {   // "hee-haw": a squealing in-breath and a honking out-breath, back and forth
        spread(0.3, 4.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 2), 3) * 1.1; const int k = 4 + rndi(0, 3);
            for (int j = 0; j < k; ++j) { const bool hee = j % 2 == 0; Vx v; v.dur = hee ? 0.42 : 0.5; v.tract = 30; v.bright = hee ? 0.7 : 0.55; v.noise = hee ? 0.35 : 0.1; v.chaos = hee ? 0.3 : 0.5; v.sub = 0.3; v.drive = 2.2;
                v.f0 = [=](double x) { return hee ? f0 * 4.5 * (0.9 + 0.2 * x) : f0 * (1.1 - 0.2 * x); }; v.amp = [](double x) { return env(x, 0.08, 0.3); }; v.mouth = [=](double) { return hee ? 0.4 : 0.9; };
                panAdd(vox(v), t, pan, hee ? 0.7 : 1.0); t += v.dur + 0.04; } });
        a2done(0.35, 0.1); }
    void a2CowMoo() {       // "mmmOOOOoo": starts with the mouth shut, opens, closes again
        spread(0.35, 2.5, [&](double t, double pan, int) { Vx v; const double f0 = note(rndi(0, 2), 2) * 1.25; v.dur = 1.4 + 0.6 * rnd(); v.tract = 34; v.bright = 0.4; v.noise = 0.07; v.sub = 0.15; v.drive = 1.6; v.jit = 0.2;
            v.f0 = [=](double x) { return f0 * (0.95 + 0.25 * bell(x * 0.8) - 0.1 * x); }; v.amp = [](double x) { return env(x, 0.12, 0.3); }; v.mouth = [](double x) { return x < 0.15 ? 0.05 : 0.05 + 0.9 * bell((x - 0.15) / 0.85); };
            panAdd(vox(v), t, pan, 1.0); });
        a2done(0.4, 0.1); }
    void a2GoatBleat() {    // a quavering "meh-eh-eh-eh": the voice shakes fast
        spread(0.5, 1.5, [&](double t, double pan, int) { Vx v; const double f0 = note(rndi(0, 4), 4); v.dur = 0.7 + 0.3 * rnd(); v.tract = 18; v.bright = 0.6; v.noise = 0.1; v.vibHz = 9; v.vibSt = 1.4; v.drive = 1.6;
            v.f0 = [=](double x) { return f0 * (1.05 - 0.15 * x); }; v.amp = [](double x) { return env(x, 0.08, 0.3) * (0.75 + 0.25 * std::sin(2 * M_PI * 9 * x * 0.8)); }; v.mouth = [](double x) { return 0.5 + 0.4 * bell(x); };
            panAdd(vox(v), t, pan, 0.9); });
        a2done(0.35, 0.12); }
    void a2SheepBaa() {     // "baa": a lower, rounder bleat with a slow wobble
        spread(0.5, 1.5, [&](double t, double pan, int) { Vx v; const double f0 = note(rndi(0, 3), 3) * 1.3; v.dur = 0.8 + 0.3 * rnd(); v.tract = 22; v.bright = 0.5; v.noise = 0.08; v.vibHz = 6; v.vibSt = 0.7; v.drive = 1.5;
            v.f0 = [=](double x) { return f0 * (1 + 0.1 * bell(x) - 0.1 * x); }; v.amp = [](double x) { return env(x, 0.06, 0.35); }; v.mouth = [](double x) { return x < 0.08 ? 0.1 : 0.85; };
            panAdd(vox(v), t, pan, 0.9); });
        a2done(0.35, 0.12); }
    void a2PigGrunt() {     // nasal grunts in a row, sometimes a squeal
        spread(0.6, 2.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 2), 2) * 1.0; const int k = 3 + rndi(0, 4);
            for (int j = 0; j < k; ++j) { Vx v; v.dur = 0.18 + 0.08 * rnd(); v.tract = 20; v.bright = 0.45; v.sub = 0.4; v.chaos = 0.6; v.noise = 0.35; v.drive = 2; v.f2 = 0.7;
                v.f0 = [=](double x) { return f0 * (1.1 - 0.3 * x); }; v.amp = [](double x) { return env(x, 0.1, 0.5); }; v.mouth = [](double) { return 0.2; };
                panAdd(vox(v), t, pan, 0.85); t += v.dur + 0.08 + 0.1 * rnd(); }
            if (rnd() < 0.35) { Vx q; q.dur = 0.5; q.tract = 16; q.bright = 0.7; q.chaos = 0.5; q.noise = 0.2; q.drive = 2.2; q.f0 = [=](double x) { return f0 * 9 * (1 + 0.3 * bell(x)); }; q.amp = [](double x) { return env(x, 0.05, 0.3); };
                panAdd(vox(q), t + 0.1, pan, 0.7); } });
        a2done(0.3, 0.1); }
    void a2DogBark() {      // barks in twos and threes: a short harsh call with subharmonics, mouth snapping open and shut
        spread(0.6, 1.5, [&](double t, double pan, int) { const double f0 = note(rndi(0, 3), 4) * 1.4; const int k = 2 + rndi(0, 2);
            for (int j = 0; j < k; ++j) { Vx v; v.dur = 0.14 + 0.03 * rnd(); v.tract = 14; v.bright = 0.6; v.sub = 0.6; v.chaos = 0.35; v.noise = 0.15; v.drive = 2.2; v.jit = 1.0; v.jitMs = 6;
                v.f0 = [=](double x) { return f0 * (0.75 + 0.5 * bell(x)); }; v.amp = [](double x) { return env(x, 0.08, 0.5); }; v.mouth = [](double x) { return bell(x); };
                panAdd(vox(v), t, pan, 1.0); t += v.dur + 0.1 + 0.05 * rnd(); } });
        a2done(0.3, 0.12); }
    void a2CoyoteYips() {   // yips and short broken howls tumbling over each other
        spread(0.4, 3.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 4), 5) * 1.1; const int k = 6 + rndi(0, 6);
            for (int j = 0; j < k; ++j) { const bool howl = rnd() < 0.25; Vx v; v.dur = howl ? 0.6 : 0.08 + 0.05 * rnd(); v.tract = 15; v.bright = howl ? 0.2 : 0.5; v.noise = 0.06; v.drive = 1.5; v.vibHz = 7; v.vibSt = howl ? 0.6 : 0;
                const double fj = f0 * (0.8 + 0.5 * rnd()); v.f0 = [=](double x) { return howl ? fj * (0.8 + 0.4 * bell(x)) : fj * (1 + 0.3 * x); }; v.amp = [=](double x) { return howl ? env(x, 0.15, 0.4) : bell(x); };
                panAdd(vox(v), t, std::clamp(pan + 0.2 * (rnd() - 0.5), 0.0, 1.0), 0.7); t += v.dur * 0.8 + 0.03; } });
        a2done(0.5, 0.25); }
    void a2FoxScream() {    // the red fox's night scream: a harsh, rising-falling shriek
        spread(0.4, 2.0, [&](double t, double pan, int) { Vx v; const double f0 = note(rndi(0, 3), 5) * 1.1; v.dur = 0.5 + 0.3 * rnd(); v.tract = 13; v.bright = 0.7; v.chaos = 0.8; v.noise = 0.2; v.sub = 0.3; v.drive = 2.4;
            v.f0 = [=](double x) { return f0 * (0.8 + 0.4 * bell(x)); }; v.amp = [](double x) { return env(x, 0.1, 0.35); }; v.mouth = [](double x) { return 0.4 + 0.6 * bell(x); };
            panAdd(vox(v), t, pan, 1.0); if (rnd() < 0.5) panAdd(vox(v), t + v.dur + 0.4, pan, 0.8); });
        a2done(0.55, 0.2); }
    void a2CatMeow() {      // "m-e-o-w": the mouth opens and closes during one rising-falling call
        spread(0.5, 1.5, [&](double t, double pan, int) { Vx v; const double f0 = note(rndi(0, 4), 4) * 1.4; v.dur = 0.6 + 0.4 * rnd(); v.tract = 8; v.bright = 0.5; v.noise = 0.06; v.drive = 1.4; v.vibHz = 5; v.vibSt = 0.2;
            v.f0 = [=](double x) { return f0 * (0.85 + 0.3 * bell(x * 0.9)); }; v.amp = [](double x) { return env(x, 0.08, 0.35); }; v.mouth = [](double x) { return x < 0.1 ? 0.05 : x > 0.75 ? 0.1 + 3.0 * (1 - x) : 0.95; };
            panAdd(vox(v), t, pan, 0.9); });
        a2done(0.3, 0.1); }
    // ---------- wild mammals ----------
    void a2ElephantTrumpet() {   // a blast through the trunk: a brassy, buzzing call that rises and breaks, over a low rumble
        spread(0.3, 3.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 3), 4) * 1.2; Vx v; v.dur = 1.1 + 0.4 * rnd(); v.tract = 70; v.bright = 1.0; v.noise = 0.15; v.chaos = 0.35; v.drive = 3.0; v.jit = 0.4;
            v.f0 = [=](double x) { return f0 * (0.8 + 0.4 * std::sqrt(std::max(0.0, x)) - 0.25 * x * x); }; v.amp = [](double x) { return env(x, 0.04, 0.3); }; v.chaosAt = [](double x) { return x > 0.6 ? 1.0 : 0.3; };
            panAdd(vox(v), t, pan, 1.0);
            Vx r; r.dur = 1.6; r.tract = 70; r.bright = 0.3; r.sub = 0.3; r.f0 = [=](double) { return f0 * 0.12; }; r.amp = [](double x) { return env(x, 0.3, 0.4); }; panAdd(vox(r), t + 0.2, pan, 0.5); });
        a2done(0.5, 0.15); }
    void a2HyenaLaugh() {   // the "giggle" (fast stuttering notes jumping in pitch) and the long rising "whoo-oop"
        spread(0.45, 2.5, [&](double t, double pan, int c) { const double f0 = note(rndi(0, 3), 4) * 1.3;
            if (c % 2 == 0) { const int k = 9 + rndi(0, 8); for (int j = 0; j < k; ++j) { Vx v; v.dur = 0.07 + 0.03 * rnd(); v.tract = 18; v.bright = 0.4; v.noise = 0.12; v.chaos = 0.25; v.drive = 1.6;
                    const double fj = f0 * (1.4 + 0.6 * rnd()); v.f0 = [=](double x) { return fj * (1 + 0.15 * x); }; v.amp = [](double x) { return bell(x); }; panAdd(vox(v), t, pan, 0.75); t += 0.1 + 0.02 * rnd(); } }
            else { Vx v; v.dur = 0.9; v.tract = 18; v.bright = 0.25; v.noise = 0.05; v.drive = 1.3; v.f0 = [=](double x) { return f0 * (0.5 + 1.2 * x * x); }; v.amp = [](double x) { return env(x, 0.15, 0.25); }; panAdd(vox(v), t, pan, 0.9); } });
        a2done(0.45, 0.25); }
    void a2WolfHowl() {     // a long howl (f0 about 270-720 Hz): a smooth rise, a held, slightly wavering top, a slow fall
        spread(0.25, 5.0, [&](double t, double pan, int) { Vx v; const double f0 = note(rndi(0, 4), 4) * 1.05; v.dur = std::min(total() * 0.9, 2.5 + 2.0 * rnd()); v.tract = 20; v.bright = 0.18; v.noise = 0.04; v.jit = 0.08; v.vibHz = 4.5; v.vibSt = 0.25; v.drive = 1.2;
            v.f0 = [=](double x) { return f0 * (x < 0.18 ? 0.7 + 1.67 * x : x < 0.8 ? 1.0 + 0.04 * std::sin(x * 9) : 1.0 - 0.9 * (x - 0.8)); }; v.amp = [](double x) { return env(x, 0.12, 0.3); }; v.mouth = [](double x) { return 0.4 + 0.5 * bell(x); };
            panAdd(vox(v), t, pan, 0.9); });
        a2done(0.65, 0.35); }
    void a2WolfPack() {     // a chorus: wolves join one after another at different pitches, with yips under it
        const int w = 3 + (int)(3 * ps()); const double base = note(rndi(0, 2), 4);
        for (int k = 0; k < w; ++k) { Vx v; const double f0 = base * std::pow(2.0, (rndi(0, 9) - 3) / 12.0); v.dur = std::min(total() * 0.85, 2.0 + 2.0 * rnd()); v.tract = 18 + 4 * rnd(); v.bright = 0.2; v.noise = 0.05; v.vibHz = 4 + 2 * rnd(); v.vibSt = 0.3; v.drive = 1.2;
            const double brk = 0.3 + 0.4 * rnd(); v.f0 = [=](double x) { return f0 * (x < 0.15 ? 0.75 + 1.67 * x : 1.0 + (x > brk && x < brk + 0.05 ? 0.25 : 0.0) - 0.4 * std::max(0.0, x - 0.8)); };
            v.amp = [](double x) { return env(x, 0.12, 0.3); }; panAdd(vox(v), k == 0 ? 0.005 : rnd() * total() * 0.4, (k + 0.5) / w, 0.6); }
        for (int j = 0, n = (int)(6 * p.lengthBars * (0.3 + ps())); j < n; ++j) { Vx y; y.dur = 0.08; y.tract = 15; y.bright = 0.5; const double f = base * 1.6 * (0.8 + 0.5 * rnd()); y.f0 = [=](double x) { return f * (1 + 0.3 * x); }; y.amp = [](double x) { return bell(x); };
            panAdd(vox(y), rnd() * total() * 0.9, rnd(), 0.3); }
        a2done(0.65, 0.35); }
    void a2Gibbons() {      // the great call: clear whoops that climb faster and faster into a peak
        spread(0.3, 4.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 3), 4) * 1.3; const int k = 7 + rndi(0, 5);
            for (int j = 0; j < k; ++j) { const double x0 = (double)j / k; Vx v; v.dur = 0.36 - 0.22 * x0; v.tract = 16; v.bright = 0.12; v.noise = 0.03; v.drive = 1.2; const double top = 1.4 + 1.0 * x0;
                v.f0 = [=](double y) { return f0 * (1 + (top - 1) * std::sin(M_PI * 0.5 * y)); }; v.amp = [](double y) { return env(y, 0.2, 0.3); }; panAdd(vox(v), t, pan, 0.55 + 0.4 * x0); t += v.dur + 0.035; } });
        a2done(0.55, 0.35); }
    void a2ChimpScreams() { // a pant-hoot: soft hoos, panting that speeds up, a screaming climax, then it falls away
        spread(0.25, 5.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 2), 4);
            for (int j = 0; j < 3; ++j) { Vx v; v.dur = 0.3; v.tract = 16; v.bright = 0.2; v.f0 = [=](double) { return f0 * 0.6; }; v.amp = [](double x) { return bell(x); }; panAdd(vox(v), t, pan, 0.5); t += 0.45; }
            for (int j = 0; j < 10; ++j) { const bool in = j % 2; Vx v; v.dur = 0.11; v.tract = 16; v.bright = 0.4; v.noise = in ? 0.8 : 0.3; v.f0 = [=](double) { return f0 * (in ? 1.2 : 0.9) * (1 + 0.05 * j); }; v.amp = [](double x) { return bell(x); };
                panAdd(vox(v), t, pan, 0.5 + 0.04 * j); t += 0.16 - 0.006 * j; }
            for (int j = 0; j < 3; ++j) { Vx v; v.dur = 0.5; v.tract = 15; v.bright = 0.8; v.chaos = 0.6; v.noise = 0.2; v.drive = 2.5; v.f0 = [=](double x) { return f0 * 2.8 * (0.9 + 0.2 * bell(x)); }; v.amp = [](double x) { return env(x, 0.05, 0.3); };
                panAdd(vox(v), t, pan, 1.0); t += 0.55; } });
        a2done(0.5, 0.2); }
    void a2BaboonBarks() {  // the two-part "wa-HOO" bark
        spread(0.5, 1.5, [&](double t, double pan, int) { const double f0 = note(rndi(0, 2), 3) * 1.6;
            Vx a; a.dur = 0.12; a.tract = 20; a.bright = 0.6; a.chaos = 0.4; a.noise = 0.2; a.drive = 2; a.f0 = [=](double) { return f0 * 0.8; }; a.amp = [](double x) { return bell(x); }; a.mouth = [](double x) { return x; };
            Vx b; b.dur = 0.35; b.tract = 20; b.bright = 0.55; b.chaos = 0.5; b.noise = 0.15; b.drive = 2.2; b.sub = 0.3; b.f0 = [=](double x) { return f0 * (1.25 - 0.3 * x); }; b.amp = [](double x) { return env(x, 0.05, 0.5); }; b.mouth = [](double x) { return 1 - 0.6 * x; };
            panAdd(vox(a), t, pan, 0.7); panAdd(vox(b), t + 0.13, pan, 1.0); });
        a2done(0.4, 0.15); }
    void a2MacaqueChatter() {    // coos and squeals, many short calls from small throats
        spread(1.2, 0.8, [&](double t, double pan, int) { const double f0 = note(rndi(0, 6), 5); const int k = 2 + rndi(0, 4);
            for (int j = 0; j < k; ++j) { const bool coo = rnd() < 0.5; Vx v; v.dur = coo ? 0.25 : 0.1; v.tract = 9; v.bright = coo ? 0.25 : 0.7; v.chaos = coo ? 0 : 0.4; v.noise = 0.1; v.drive = 1.6;
                const double fj = f0 * (0.7 + 0.8 * rnd()); v.f0 = [=](double x) { return coo ? fj * (0.9 + 0.2 * bell(x)) : fj * 1.5 * (1 + 0.2 * x); }; v.amp = [](double x) { return bell(x); };
                panAdd(vox(v), t, pan, 0.6); t += v.dur + 0.05; } });
        a2done(0.4, 0.2); }
    void a2CapuchinSqueaks() {   // high twittering squeaks and trills
        spread(1.5, 0.6, [&](double t, double pan, int) { const int k = 3 + rndi(0, 5); const double f0 = note(rndi(0, 6), 6);
            for (int j = 0; j < k; ++j) { Sy s; s.dur = 0.06 + 0.06 * rnd(); s.harm = 0.25; s.rasp = 0.15; const double fj = f0 * (0.8 + 0.5 * rnd()); s.f0 = [=](double x) { return fj * (1 + 0.4 * std::sin(M_PI * x)); }; s.amp = [](double x) { return bell(x); };
                panAdd(syr(s), t, pan, 0.45); t += s.dur + 0.03; } });
        a2done(0.35, 0.2); }
    void a2OrangutanCall() {     // the long call: pulses that grow into bellowing roars from the throat sac, then bubbling sighs
        spread(0.2, 6.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 2), 2) * 1.4; const int k = 6 + rndi(0, 4);
            for (int j = 0; j < k; ++j) { const double x0 = (double)j / k; Vx v; v.dur = 0.35 + 0.5 * bell(x0); v.tract = 40; v.bright = 0.35 + 0.3 * bell(x0); v.sub = 0.4; v.chaos = 0.5 * bell(x0); v.noise = 0.15; v.drive = 2.2;
                v.f0 = [=](double x) { return f0 * (0.9 + 0.5 * bell(x0)) * (1 + 0.2 * bell(x)); }; v.amp = [](double x) { return env(x, 0.1, 0.4); }; v.mouth = [](double x) { return 0.3 + 0.6 * bell(x); };
                panAdd(vox(v), t, pan, 0.4 + 0.6 * bell(x0)); t += v.dur + 0.15; } });
        a2done(0.55, 0.2); }
    void a2MonkeyTroop() {  // a whole troop around you: coos, squeals, barks and twitters from all sides
        const int n = (int)(p.lengthBars * (4 + 4 * ps()));
        for (int c = 0; c < n; ++c) { const double t = c == 0 ? 0.005 : rnd() * total() * 0.95, pan = rnd(), f0 = note(rndi(0, 6), 5) * (0.6 + 0.6 * rnd()); const int type = rndi(0, 2);
            Vx v; v.dur = type == 0 ? 0.25 : type == 1 ? 0.12 : 0.3; v.tract = 9 + 8 * rnd(); v.bright = type == 1 ? 0.7 : 0.4; v.chaos = type == 2 ? 0.6 : 0.1; v.noise = 0.15; v.drive = 1.8;
            v.f0 = [=](double x) { return type == 1 ? f0 * 1.6 * (1 + 0.3 * x) : f0 * (0.9 + 0.25 * bell(x)); }; v.amp = [](double x) { return bell(x); }; panAdd(vox(v), t, pan, 0.55); }
        a2done(0.45, 0.2); }
    void a2SpiderMonkey() {      // whinnies: a clear call that flutters down, like a small horse
        spread(0.6, 1.5, [&](double t, double pan, int) { Vx v; const double f0 = note(rndi(0, 4), 5) * 1.5; v.dur = 0.6 + 0.3 * rnd(); v.tract = 11; v.bright = 0.3; v.noise = 0.05; v.vibHz = 12; v.vibSt = 1.0; v.drive = 1.3;
            v.f0 = [=](double x) { return f0 * (1.2 - 0.5 * x); }; v.amp = [](double x) { return env(x, 0.08, 0.35); }; panAdd(vox(v), t, pan, 0.8); });
        a2done(0.45, 0.25); }
    void a2MonkeyLaugh() {  // a stuttering, laughing chatter
        spread(0.6, 1.5, [&](double t, double pan, int) { const double f0 = note(rndi(0, 4), 5); const int k = 6 + rndi(0, 6);
            for (int j = 0; j < k; ++j) { Vx v; v.dur = 0.07; v.tract = 12; v.bright = 0.6; v.noise = 0.25; v.chaos = 0.3; v.drive = 1.8; const double fj = f0 * (1 - 0.03 * j); v.f0 = [=](double) { return fj; }; v.amp = [](double x) { return bell(x); };
                panAdd(vox(v), t, pan, 0.75); t += 0.095; } });
        a2done(0.4, 0.2); }
    void a2GorillaHoots() { // hoots that speed up, then the chest beat: hollow "pok-pok-pok" from the chest
        spread(0.3, 4.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 2), 3) * 1.3; const int k = 5 + rndi(0, 4);
            for (int j = 0; j < k; ++j) { Vx v; v.dur = 0.22; v.tract = 24; v.bright = 0.15; v.noise = 0.08; v.f0 = [=](double x) { return f0 * (1 + 0.06 * j) * (1 + 0.1 * bell(x)); }; v.amp = [](double x) { return bell(x); };
                panAdd(vox(v), t, pan, 0.5 + 0.05 * j); t += 0.3 - 0.015 * j; }
            const double fc = note(rndi(0, 2), 2) * 1.2; for (int j = 0, b = 8 + rndi(0, 6); j < b; ++j) { panAdd(modalHit(fc * (0.95 + 0.1 * rnd()), { 1.0, 1.6, 2.3 }, 0.08, 0.15, 0.4, 0.15), t, pan, 0.9); t += 0.07 + 0.015 * rnd(); } });
        a2done(0.45, 0.1); }
    void a2HippoLaugh() {   // the hippo "laugh": wheezing honks that speed up and end in deep grunts
        spread(0.3, 4.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 2), 2) * 1.5; const int k = 6 + rndi(0, 4);
            for (int j = 0; j < k; ++j) { const double x0 = (double)j / k; Vx v; v.dur = 0.3 - 0.12 * x0; v.tract = 40; v.bright = 0.55; v.chaos = 0.45; v.noise = 0.3; v.sub = 0.4; v.drive = 2.2;
                v.f0 = [=](double x) { return f0 * (1.2 - 0.4 * x0) * (1 + 0.15 * bell(x)); }; v.amp = [](double x) { return env(x, 0.05, 0.5); }; panAdd(vox(v), t, pan, 0.8); t += v.dur + 0.08; } });
        a2done(0.45, 0.15); }
    void a2SeaLionBark() {  // barks in a steady rhythm, hoarse and wet
        spread(0.4, 3.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 3), 3) * 1.8; const int k = 4 + rndi(0, 5);
            for (int j = 0; j < k; ++j) { Vx v; v.dur = 0.2; v.tract = 22; v.bright = 0.6; v.chaos = 0.5; v.noise = 0.25; v.sub = 0.3; v.drive = 2.2; v.f0 = [=](double x) { return f0 * (1.1 - 0.2 * x); }; v.amp = [](double x) { return env(x, 0.06, 0.5); };
                v.mouth = [](double x) { return bell(x); }; panAdd(vox(v), t, pan, 0.9); t += 0.33; } });
        a2done(0.5, 0.15); }
    void a2CamelGroan() {   // a long gurgling groan, bubbling in the throat
        spread(0.25, 3.0, [&](double t, double pan, int) { Vx v; const double f0 = note(rndi(0, 2), 1) * 1.5; v.dur = 1.6 + 0.6 * rnd(); v.tract = 36; v.bright = 0.4; v.chaos = 0.6; v.noise = 0.3; v.sub = 0.5; v.drive = 2.4;
            const double gur = 18 + 10 * rnd(); v.f0 = [=](double x) { return f0 * (1 + 0.2 * bell(x)); }; v.amp = [=](double x) { return env(x, 0.1, 0.3) * (0.6 + 0.4 * std::abs(std::sin(M_PI * gur * x))); };
            panAdd(vox(v), t, pan, 1.0); });
        a2done(0.4, 0.1); }
    void a2Meerkat() {      // sentinel chirps, and the harsh alarm bark
        spread(1.2, 0.8, [&](double t, double pan, int c) { const double f0 = note(rndi(0, 6), 6);
            if (c % 3 == 2) { Vx v; v.dur = 0.15; v.tract = 7; v.bright = 0.7; v.chaos = 0.7; v.noise = 0.4; v.drive = 2; v.f0 = [=](double) { return f0 * 0.4; }; v.amp = [](double x) { return env(x, 0.05, 0.5); }; panAdd(vox(v), t, pan, 0.8); }
            else for (int j = 0, k = 2 + rndi(0, 3); j < k; ++j) { Sy s; s.dur = 0.05; s.harm = 0.3; s.f0 = [=](double x) { return f0 * (1 + 0.2 * x); }; s.amp = [](double x) { return bell(x); }; panAdd(syr(s), t, pan, 0.5); t += 0.12; } });
        a2done(0.3, 0.2); }
    // ---------- birds ----------
    void a2Seagulls() {     // the long call: a sharp "kyow" then laughing "ha-ha-ha" notes, each a little lower
        spread(0.5, 3.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 4), 6) * 0.9; const int k = 4 + rndi(0, 5);
            for (int j = 0; j < k; ++j) { Sy s; s.dur = j == 0 ? 0.4 : 0.18; s.harm = 0.75; s.rasp = 0.35; s.breath = 0.05; const double fj = f0 * std::pow(0.96, j);
                s.f0 = [=](double x) { return fj * (1 + (j == 0 ? 0.3 : 0.15) * bell(x * 1.2) - 0.15 * x); }; s.amp = [](double x) { return std::pow(bell(x), 0.6); }; panAdd(syr(s), t, pan, 0.8); t += s.dur + 0.06; } });
        a2done(0.45, 0.3); }
    void a2EagleCry() {     // piping, chattering whistles that tumble down
        spread(0.5, 2.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 4), 7) * 0.8; const int k = 5 + rndi(0, 5);
            for (int j = 0; j < k; ++j) { Sy s; s.dur = 0.07; s.harm = 0.3; s.rasp = 0.1; const double fj = f0 * (1 - 0.02 * j); s.f0 = [=](double x) { return fj * (1 + 0.1 * x); }; s.amp = [](double x) { return bell(x); }; panAdd(syr(s), t, pan, 0.6); t += 0.09; }
            Sy c; c.dur = 0.5; c.harm = 0.35; c.rasp = 0.2; c.f0 = [=](double x) { return f0 * (1.1 - 0.35 * x); }; c.amp = [](double x) { return std::pow(bell(x), 0.5); }; panAdd(syr(c), t + 0.03, pan, 0.8); });
        a2done(0.5, 0.35); }
    void a2HawkScreech() {  // the red-tail "keeee-errr": a long, hoarse, falling scream
        spread(0.4, 2.0, [&](double t, double pan, int) { Sy s; const double f0 = note(rndi(0, 4), 7) * 0.85; s.dur = 1.2 + 0.5 * rnd(); s.harm = 0.6; s.rasp = 0.8; s.breath = 0.25;
            s.f0 = [=](double x) { return f0 * (1.15 - 0.45 * x * x); }; s.amp = [](double x) { return std::pow(bell(x), 0.35) * (x < 0.85 ? 1.0 : (1 - x) / 0.15); }; panAdd(syr(s), t, pan, 0.9); });
        a2done(0.55, 0.3); }
    void a2Raven() {        // deep "krruk" croaks, and the hollow "tok" knock
        spread(0.8, 1.5, [&](double t, double pan, int) { const double f0 = note(rndi(0, 3), 4) * 1.3; const int k = 1 + rndi(0, 2);
            for (int j = 0; j < k; ++j) { Vx v; v.dur = 0.28 + 0.1 * rnd(); v.tract = 7; v.bright = 0.6; v.chaos = 0.6; v.noise = 0.25; v.sub = 0.5; v.drive = 2.2; v.f0 = [=](double x) { return f0 * (1 - 0.15 * x); }; v.amp = [](double x) { return env(x, 0.06, 0.5); };
                panAdd(vox(v), t, pan, 0.9); t += v.dur + 0.12; }
            if (rnd() < 0.4) panAdd(modalHit(note(rndi(0, 3), 5), { 1.0, 2.4 }, 0.04, 0.08, 0.5, 0.2), t + 0.15, pan, 0.6); });
        a2done(0.5, 0.25); }
    void a2Songbird() {     // a songbird phrase: whistles, buzzes, fast trills and two-voice notes (each side of the syrinx sings its own)
        spread(1.0, 1.5, [&](double t, double pan, int) { const int parts = 4 + rndi(0, 4);
            for (int j = 0; j < parts; ++j) { const int type = rndi(0, 3); Sy s; const double f = note(rndi(0, 9), 7); s.harm = 0.05; s.breath = 0.02;
                if (type == 0) { s.dur = 0.08 + 0.05 * rnd(); const double dir = rnd() < 0.5 ? 1 : -1; s.f0 = [=](double x) { return f * (1 + 0.35 * dir * x); }; }
                else if (type == 1) { s.dur = 0.3; s.trillHz = 22 + 15 * rnd(); s.trillSt = 3; s.f0 = [=](double) { return f; }; }
                else if (type == 2) { s.dur = 0.12; s.f0 = [=](double x) { return f * (1 + 0.2 * std::sin(M_PI * x)); }; s.f0b = [=](double x) { return f * 1.37 * (1 - 0.15 * x); }; s.ampB = 0.7; }
                else { s.dur = 0.18; s.amHz = 60; s.amDep = 0.8; s.f0 = [=](double) { return f * 0.8; }; }
                s.amp = [](double x) { return bell(x); }; panAdd(syr(s), t, pan, 0.45); t += s.dur + 0.02 + 0.04 * rnd(); } });
        a2done(0.35, 0.3); }
    void a2Cuckoo() {       // "cu-ckoo": two pure, soft notes falling about a third
        spread(0.8, 1.2, [&](double t, double pan, int) { const int d0 = rndi(2, 6); const double f1 = note(d0, 5) * 1.1, f2 = note(d0 - 2, 5) * 1.1;
            Sy a; a.dur = 0.2; a.harm = 0.12; a.breath = 0.06; a.f0 = [=](double) { return f1; }; a.amp = [](double x) { return std::pow(bell(x), 0.7); };
            Sy b = a; b.dur = 0.34; b.f0 = [=](double x) { return f2 * (1 - 0.02 * x); }; panAdd(syr(a), t, pan, 0.7); panAdd(syr(b), t + 0.28, pan, 0.7); });
        a2done(0.55, 0.35); }
    void a2DoveCoo() {      // "hoo-HOO-hoo-hoo": low, soft, breathy coos with a little flutter
        spread(0.6, 2.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 3), 4) * 1.2; const double len[] = { 0.3, 0.5, 0.25, 0.28 }, up[] = { 1.0, 1.1, 0.96, 0.93 };
            for (int j = 0; j < 4; ++j) { Sy s; s.dur = len[j]; s.harm = 0.25; s.breath = 0.25; s.amHz = 18; s.amDep = 0.2; const double fj = f0 * up[j]; s.f0 = [=](double x) { return fj * (1 + 0.05 * bell(x)); };
                s.amp = [](double x) { return std::pow(bell(x), 1.2); }; panAdd(syr(s), t, pan, 0.8); t += len[j] + 0.09; } });
        a2done(0.4, 0.2); }
    void a2Peacock() {      // the loud nasal "may-AWE!" that breaks at the top
        spread(0.4, 2.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 3), 5) * 1.1;
            Vx a; a.dur = 0.2; a.tract = 6; a.bright = 0.7; a.noise = 0.1; a.drive = 2.2; a.f0 = [=](double x) { return f0 * (0.9 + 0.2 * x); }; a.amp = [](double x) { return bell(x); };
            Vx b; b.dur = 0.55; b.tract = 6; b.bright = 0.8; b.chaos = 0.35; b.chaosAt = [](double x) { return x > 0.3 ? 1.0 : 0.0; }; b.noise = 0.1; b.drive = 2.6; b.f0 = [=](double x) { return f0 * (1.3 - 0.35 * x * x); }; b.amp = [](double x) { return std::pow(bell(x), 0.5); };
            panAdd(vox(a), t, pan, 0.8); panAdd(vox(b), t + 0.23, pan, 1.0); });
        a2done(0.5, 0.3); }
    void a2FlockTakeoff() { // a flock bursting up: wingbeats (8-15 a second) from many birds, a few alarm calls, moving across
        const int birds = 8 + (int)(12 * ps());
        for (int b = 0; b < birds; ++b) { const double rate = 8 + 7 * rnd(), t0 = b == 0 ? 0.005 : rnd() * total() * 0.35, dur = std::min(total() - t0, 0.8 + 1.4 * rnd()), p0 = rnd(), p1 = rnd(), fc = (500 + 1200 * rnd()) * om_();
            std::vector<double> s(atR(dur)); SVF f, g;
            for (size_t i = 0; i < s.size(); ++i) { const double t = i / sr, x = t / dur, ph = std::fmod(t * rate, 1.0), flap = std::pow(std::sin(M_PI * ph), 8);
                s[i] = (f.band(noise(), fc * (1 + 0.6 * flap), 1.2, sr) + 0.4 * g.band(noise(), fc * 3, 2, sr)) * flap * std::pow(1 - x, 0.8) * std::min(1.0, x * 20); }
            normPeak(s, 0.8); panAdd(s, t0, p0 + (p1 - p0) * 0.5, 0.5); }
        for (int j = 0, k = 2 + rndi(0, 4); j < k; ++j) { Sy s; s.dur = 0.12; s.harm = 0.4; s.rasp = 0.3; const double f = note(rndi(0, 6), 7); s.f0 = [=](double x) { return f * (1 - 0.2 * x); }; s.amp = [](double x) { return bell(x); }; panAdd(syr(s), rnd() * total() * 0.4, rnd(), 0.35); }
        a2done(0.35, 0.15); }
    void a2Kookaburra() {   // the laugh: chuckles that build into a rolling "koo-koo-ka-ka-KA-KA" and die away
        spread(0.3, 4.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 3), 6) * 0.8; const int k = 14 + rndi(0, 8);
            for (int j = 0; j < k; ++j) { const double x0 = (double)j / k; Sy s; s.dur = 0.09 + 0.04 * bell(x0); s.harm = 0.7; s.rasp = 0.5; s.breath = 0.08; const double fj = f0 * (0.85 + 0.35 * bell(x0)) * (j % 2 ? 1.12 : 1.0);
                s.f0 = [=](double x) { return fj * (1 + 0.1 * x); }; s.amp = [](double x) { return bell(x); }; panAdd(syr(s), t, pan, 0.3 + 0.7 * bell(x0)); t += 0.13 - 0.04 * bell(x0); } });
        a2done(0.5, 0.25); }
    void a2Loon() {         // the loon's wail (a long, haunting rise and fall) and its tremolo (a fast yodel)
        spread(0.3, 5.0, [&](double t, double pan, int c) { const double f0 = note(rndi(0, 4), 5) * 1.05;
            if (c % 2 == 0) { Sy s; s.dur = 2.0 + 1.0 * rnd(); s.harm = 0.2; s.breath = 0.04; s.trillHz = 5; s.trillSt = 0.15; s.f0 = [=](double x) { return f0 * (x < 0.3 ? 0.8 + 0.67 * x : x < 0.7 ? 1.0 : (x < 0.75 ? 1.33 : 1.2 - 0.3 * (x - 0.75))); };
                s.amp = [](double x) { return env(x, 0.15, 0.3); }; panAdd(syr(s), t, pan, 0.8); }
            else { Sy s; s.dur = 1.6; s.harm = 0.3; s.amHz = 9; s.amDep = 0.9; s.trillHz = 9; s.trillSt = 1.2; s.f0 = [=](double) { return f0 * 1.1; }; s.amp = [](double x) { return env(x, 0.1, 0.3); }; panAdd(syr(s), t, pan, 0.8); } });
        a2done(0.7, 0.4); }
    void a2HornedOwl() {    // the great horned owl: "hoo, h'HOO, hoo, hoo" - deep, soft, breathy
        spread(0.4, 2.5, [&](double t, double pan, int) { const double f0 = note(rndi(0, 2), 3) * 1.3; const double len[] = { 0.3, 0.12, 0.45, 0.35, 0.35 }, gap[] = { 0.25, 0.05, 0.3, 0.25, 0 }, up[] = { 1.0, 1.05, 1.08, 1.0, 0.97 };
            for (int j = 0; j < 5; ++j) { Sy s; s.dur = len[j]; s.harm = 0.15; s.breath = 0.35; const double fj = f0 * up[j]; s.f0 = [=](double x) { return fj * (1 + 0.04 * bell(x)); }; s.amp = [](double x) { return std::pow(bell(x), 1.3); };
                panAdd(syr(s), t, pan, 0.8); t += len[j] + gap[j]; } });
        a2done(0.55, 0.25); }
    void a2BarnOwl() {      // the barn owl's long hissing screech
        spread(0.35, 2.5, [&](double t, double pan, int) { Vx v; v.dur = 1.2 + 0.6 * rnd(); v.tract = 5; v.bright = 0.9; v.noise = 1.6; v.chaos = 0.4; v.drive = 1.8; const double f0 = note(rndi(0, 3), 5);
            v.f0 = [=](double x) { return f0 * (1 - 0.1 * x); }; v.amp = [](double x) { return env(x, 0.08, 0.35); }; panAdd(vox(v), t, pan, 0.9); });
        a2done(0.6, 0.3); }
    void a2Rooster() {      // "cock-a-doodle-doo": short harsh notes then a long, wavering last one
        spread(0.3, 3.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 3), 5) * 0.9; const double len[] = { 0.12, 0.12, 0.2, 0.9 }, up[] = { 1.0, 1.15, 1.25, 1.1 };
            for (int j = 0; j < 4; ++j) { Vx v; v.dur = len[j]; v.tract = 7; v.bright = 0.75; v.chaos = 0.4; v.noise = 0.12; v.drive = 2.4; v.vibHz = j == 3 ? 8 : 0; v.vibSt = 0.6; const double fj = f0 * up[j];
                v.f0 = [=](double x) { return fj * (j == 3 ? 1.05 - 0.2 * x : 1.0); }; v.amp = [](double x) { return env(x, 0.08, 0.3); }; panAdd(vox(v), t, pan, 0.9); t += len[j] + 0.04; } });
        a2done(0.45, 0.25); }
    void a2GooseHonk() {    // a gaggle honking: short nasal honks from several birds
        spread(0.8, 2.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 3), 4) * 1.2; const int k = 2 + rndi(0, 4);
            for (int j = 0; j < k; ++j) { Vx v; v.dur = 0.2 + 0.08 * rnd(); v.tract = 9; v.bright = 0.75; v.chaos = 0.35; v.noise = 0.1; v.drive = 2.4; v.f2 = 0.75; const double fj = f0 * (0.9 + 0.25 * rnd());
                v.f0 = [=](double x) { return fj * (1.1 - 0.15 * x); }; v.amp = [](double x) { return env(x, 0.06, 0.4); }; panAdd(vox(v), t, std::clamp(pan + 0.3 * (rnd() - 0.5), 0.0, 1.0), 0.8); t += v.dur + 0.1; } });
        a2done(0.45, 0.25); }
    void a2DuckQuack() {    // the mallard's "QUACK quack quack quack": a falling, fading series
        spread(0.6, 2.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 3), 4) * 0.9; const int k = 4 + rndi(0, 4);
            for (int j = 0; j < k; ++j) { Vx v; v.dur = 0.16; v.tract = 8; v.bright = 0.7; v.chaos = 0.45; v.noise = 0.15; v.drive = 2.3; v.f2 = 0.7; const double fj = f0 * std::pow(0.97, j);
                v.f0 = [=](double x) { return fj * (1.05 - 0.15 * x); }; v.amp = [](double x) { return env(x, 0.06, 0.5); }; v.mouth = [](double x) { return 0.3 + 0.5 * bell(x); };
                panAdd(vox(v), t, pan, std::pow(0.85, j)); t += 0.2; } });
        a2done(0.35, 0.2); }
    void a2CraneBugle() {   // cranes calling in unison: rolling, trumpeting notes from a long windpipe
        spread(0.4, 3.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 4), 5) * 1.1; const int k = 3 + rndi(0, 4);
            for (int j = 0; j < k; ++j) { Sy s; s.dur = 0.35 + 0.2 * rnd(); s.harm = 0.7; s.rasp = 0.4; s.amHz = 28; s.amDep = 0.5; const double fj = f0 * (j % 2 ? 1.2 : 1.0);
                s.f0 = [=](double x) { return fj * (1 + 0.08 * bell(x)); }; s.amp = [](double x) { return env(x, 0.1, 0.3); }; panAdd(syr(s), t, pan, 0.75); t += s.dur + 0.1; } });
        a2done(0.6, 0.3); }
    void a2Cockatoo() {     // a cockatoo's ear-splitting screech
        spread(0.5, 1.5, [&](double t, double pan, int) { Vx v; v.dur = 0.5 + 0.3 * rnd(); v.tract = 5; v.bright = 0.9; v.chaos = 0.7; v.noise = 0.3; v.drive = 3; const double f0 = note(rndi(0, 4), 6);
            v.f0 = [=](double x) { return f0 * (0.9 + 0.2 * bell(x)); }; v.amp = [](double x) { return env(x, 0.05, 0.35); }; panAdd(vox(v), t, pan, 1.0); });
        a2done(0.4, 0.2); }
    void a2Toucan() {       // the toucan's croaking, frog-like "grrk-grrk"
        spread(0.8, 1.5, [&](double t, double pan, int) { const double f0 = note(rndi(0, 3), 4); const int k = 3 + rndi(0, 4);
            for (int j = 0; j < k; ++j) { Vx v; v.dur = 0.2; v.tract = 8; v.bright = 0.6; v.chaos = 0.3; v.noise = 0.15; v.drive = 2; v.f0 = [=](double) { return f0; }; v.amp = [](double x) { return env(x, 0.05, 0.4) * (0.4 + 0.6 * std::abs(std::sin(M_PI * 6 * x))); };
                panAdd(vox(v), t, pan, 0.8); t += 0.3; } });
        a2done(0.45, 0.25); }
    void a2Kingfisher() {   // a loud dry rattle flying past
        spread(0.5, 2.0, [&](double t, double pan, int) { const auto s = pulses(note(rndi(0, 4), 7) * 0.9, 18, 45, 18 + rndi(0, 12), 0.6, 0.35, 0.1); panAdd(s, t, pan, 0.8); });
        a2done(0.35, 0.2); }
    void a2Potoo() {        // the common potoo: a mournful falling "POO-oo-oo-oo-oo", almost human
        spread(0.3, 4.0, [&](double t, double pan, int) { const double f0 = note(rndi(2, 5), 5) * 1.1; const int k = 5 + rndi(0, 3);
            for (int j = 0; j < k; ++j) { Sy s; s.dur = j == 0 ? 0.7 : 0.45; s.harm = 0.25; s.breath = 0.08; s.trillHz = 5; s.trillSt = 0.2; const double fj = f0 * std::pow(0.9, j);
                s.f0 = [=](double x) { return fj * (1 - 0.06 * x); }; s.amp = [](double x) { return env(x, 0.15, 0.4); }; panAdd(syr(s), t, pan, 0.8 * std::pow(0.9, j)); t += s.dur + 0.18; } });
        a2done(0.7, 0.35); }
    void a2Bittern() {      // the bittern's "boom": gulps of air, then deep foghorn booms
        spread(0.3, 4.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 2), 2) * 1.6;
            for (int j = 0; j < 3; ++j) { Vx g; g.dur = 0.15; g.tract = 25; g.noise = 0.6; g.f0 = [=](double) { return f0 * 2; }; g.amp = [](double x) { return bell(x); }; panAdd(vox(g), t, pan, 0.3); t += 0.25; }
            for (int j = 0, k = 3 + rndi(0, 2); j < k; ++j) { Sy s; s.dur = 0.8; s.harm = 0.15; s.breath = 0.15; s.f0 = [=](double x) { return f0 * (1 - 0.05 * x); }; s.amp = [](double x) { return env(x, 0.2, 0.4); }; panAdd(syr(s), t, pan, 1.0); t += 1.4; } });
        a2done(0.6, 0.2); }
    void a2Nightjar() {     // a nightjar's "churr": a long mechanical trill that switches pitch
        spread(0.25, 4.0, [&](double t, double pan, int) { const double f = note(rndi(0, 3), 6) * 0.9; const double d = std::min(total() * 0.8, 2.5 + 2.0 * rnd());
            Sy s; s.dur = d; s.harm = 0.4; s.amHz = 30; s.amDep = 0.95; s.rasp = 0.2; s.f0 = [=](double x) { return f * (std::fmod(x * 4, 1.0) < 0.6 ? 1.0 : 1.12); }; s.amp = [](double x) { return env(x, 0.05, 0.1); }; panAdd(syr(s), t, pan, 0.6); });
        a2done(0.5, 0.2); }
    // ---------- frogs, reptiles, insects ----------
    void a2SpringPeepers() {     // a chorus of tiny frogs: clear rising "peep"s, each about 3 kHz
        const int n = (int)(p.lengthBars * (10 + 10 * ps()));
        for (int c = 0; c < n; ++c) { Sy s; s.dur = 0.13 + 0.05 * rnd(); s.harm = 0.1; s.breath = 0.04; const double f = note(rndi(0, 4), 7) * (0.9 + 0.1 * rnd());
            s.f0 = [=](double x) { return f * (0.88 + 0.15 * x); }; s.amp = [](double x) { return env(x, 0.2, 0.3); }; panAdd(syr(s), c == 0 ? 0.005 : rnd() * total() * 0.97, rnd(), 0.35 + 0.3 * rnd()); }
        a2done(0.45, 0.2); }
    void a2TokayGecko() {   // the tokay: a rattle, then loud "to-KAY, to-KAY" calls
        spread(0.4, 4.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 3), 4) * 1.4;
            panAdd(pulses(f0 * 2, 8, 25, 12, 0.5, 0.4), t, pan, 0.4); t += 0.4;
            for (int j = 0, k = 4 + rndi(0, 4); j < k; ++j) { Vx a; a.dur = 0.12; a.tract = 6; a.bright = 0.7; a.chaos = 0.3; a.noise = 0.1; a.drive = 2.2; a.f0 = [=](double) { return f0; }; a.amp = [](double x) { return bell(x); };
                Vx b = a; b.dur = 0.3; b.f0 = [=](double x) { return f0 * (1.2 - 0.25 * x); }; b.amp = [](double x) { return env(x, 0.05, 0.5); };
                panAdd(vox(a), t, pan, 0.7); panAdd(vox(b), t + 0.15, pan, 0.9); t += 0.75; } });
        a2done(0.4, 0.2); }
    void a2AlligatorBellow() {   // a bull alligator: very low, rumbling bellows (the water dances above the infrasound)
        spread(0.25, 4.0, [&](double t, double pan, int) { const double f0 = note(rndi(0, 2), 1) * 0.6;
            for (int j = 0, k = 2 + rndi(0, 2); j < k; ++j) { Vx v; v.dur = 1.3 + 0.5 * rnd(); v.tract = 45; v.bright = 0.5; v.sub = 0.8; v.chaos = 0.6; v.noise = 0.2; v.drive = 2.8; v.jit = 0.8; v.jitMs = 40;
                v.f0 = [=](double x) { return f0 * (1 + 0.2 * bell(x)); }; v.amp = [](double x) { return env(x, 0.12, 0.3) * (0.7 + 0.3 * std::sin(2 * M_PI * 7 * x)); }; panAdd(vox(v), t, pan, 1.0); t += v.dur + 0.6; } });
        a2done(0.4, 0.1); }
    void a2SnakeRattle() {  // a rattlesnake: segments clicking 50-90 times a second, swelling and fading, with a hiss
        spread(0.35, 3.0, [&](double t, double pan, int) { const double d = 1.5 + 1.5 * rnd(), rate = (50 + 40 * rnd()) * std::sqrt(om_()); std::vector<double> s(atR(d)); SVF hp; double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { const double x = (double)i / s.size(); ph += rate * (0.9 + 0.2 * x) / sr; const double fr = ph - std::floor(ph), click = std::exp(-fr * 40);
                s[i] = (noise() - hp.low(noise(), 2500, 0.7, sr)) * click * env(x, 0.15, 0.2) + 0.08 * noise() * env(x, 0.3, 0.3); }
            normPeak(s, 0.8); panAdd(s, t, pan, 0.8); });
        a2done(0.25, 0.1); }
    void a2Katydid() {      // "katy-did, katy-didn't": two or three raspy wing pulses, repeated
        spread(1.0, 1.0, [&](double t, double pan, int) { const double f = note(rndi(0, 3), 7) * 1.4; const int k = 2 + rndi(0, 1);
            panAdd(pulses(f, 40, 110, k, 0.3, 0.6), t, pan, 0.6); });
        a2done(0.3, 0.2); }
    void a2BeeSwarm() {     // a swarm of bees buzzing around you: each a wingbeat buzz near 220 Hz, drifting in and out
        const int bees = 6 + (int)(10 * ps());
        for (int b = 0; b < bees; ++b) { Vx v; v.dur = std::min(total(), 1.5 + 2.5 * rnd()); v.tract = 3; v.bright = 0.8; v.jit = 0.4; v.jitMs = 120; v.noise = 0.2; v.drive = 1.6; const double f0 = (200 + 50 * rnd()) * om_();
            const double w = 0.3 + 0.5 * rnd(); v.f0 = [=](double x) { return f0 * (1 + 0.08 * std::sin(2 * M_PI * w * x * 3)); }; v.amp = [=](double x) { return env(x, 0.2, 0.3) * (0.5 + 0.5 * std::sin(2 * M_PI * (w * 2 * x + 0.3))); };
            panAdd(vox(v), b == 0 ? 0.005 : rnd() * std::max(0.0, total() - v.dur), rnd(), 0.4); }
        a2done(0.25, 0.1); }
    void a2BatSwarm() {     // bats: echolocation sweeps slowed down into hearing (falling chirps), squeaks and wing flutter
        const int n = (int)(p.lengthBars * (8 + 10 * ps()));
        for (int c = 0; c < n; ++c) { const double t = c == 0 ? 0.005 : rnd() * total() * 0.97, pan = rnd(); const double f = note(rndi(0, 6), 8) * (0.7 + 0.4 * rnd());
            Sy s; s.dur = 0.02 + 0.03 * rnd(); s.harm = 0.2; s.f0 = [=](double x) { return f * (1.4 - 0.9 * x); }; s.amp = [](double x) { return bell(x); }; panAdd(syr(s), t, pan, 0.35);
            if (rnd() < 0.2) { Sy q; q.dur = 0.07; q.harm = 0.4; q.rasp = 0.4; q.f0 = [=](double x) { return f * 0.6 * (1 + 0.3 * x); }; q.amp = [](double x) { return bell(x); }; panAdd(syr(q), t + 0.05, pan, 0.3); } }
        a2done(0.4, 0.25); }
    // ---------- water ----------
    void a2Humpback() {     // humpback song units: low moans that slide, whoops that rise, groans
        spread(0.3, 4.0, [&](double t, double pan, int c) { const double f0 = note(rndi(0, 4), 3) * 1.1; const int type = c % 3; Vx v; v.dur = 1.6 + 1.2 * rnd(); v.tract = 80; v.bright = type == 2 ? 0.5 : 0.2; v.chaos = type == 2 ? 0.4 : 0; v.noise = 0.05; v.jit = 0.1; v.drive = 1.2;
            v.f0 = [=](double x) { return type == 0 ? f0 * (1.2 - 0.5 * x) : type == 1 ? f0 * (0.7 + 1.1 * x * x) : f0 * 0.5 * (1 + 0.1 * bell(x)); }; v.amp = [](double x) { return env(x, 0.2, 0.3); }; v.mouth = [](double x) { return 0.3 + 0.6 * bell(x); };
            panAdd(vox(v), t, pan, 1.0); });
        a2done(0.75, 0.45); }
    void a2OrcaWhistles() { // orcas: swooping whistles and buzzy pulsed calls
        spread(0.7, 2.0, [&](double t, double pan, int c) { const double f = note(rndi(0, 6), 6) * 1.2;
            if (c % 2 == 0) { Sy s; s.dur = 0.6 + 0.6 * rnd(); s.harm = 0.15; const double dir = rnd() < 0.5 ? 1 : -1; s.f0 = [=](double x) { return f * (1 + 0.4 * dir * std::sin(M_PI * x * 1.3)); }; s.amp = [](double x) { return env(x, 0.1, 0.3); }; panAdd(syr(s), t, pan, 0.6); }
            else { Sy s; s.dur = 0.7; s.harm = 0.8; s.amHz = 300; s.amDep = 0.9; s.f0 = [=](double x) { return f * 0.45 * (1 + 0.5 * x * (1 - x) * 4) ; }; s.amp = [](double x) { return env(x, 0.1, 0.3); }; panAdd(syr(s), t, pan, 0.6); } });
        a2done(0.7, 0.35); }

    void animals2(int f) {
        switch (f) {
            case A2Seagulls: a2Seagulls(); break; case A2EagleCry: a2EagleCry(); break; case A2HawkScreech: a2HawkScreech(); break; case A2Raven: a2Raven(); break;
            case A2Songbird: a2Songbird(); break; case A2Cuckoo: a2Cuckoo(); break; case A2DoveCoo: a2DoveCoo(); break; case A2Peacock: a2Peacock(); break;
            case A2FlockTakeoff: a2FlockTakeoff(); break; case A2Kookaburra: a2Kookaburra(); break; case A2ElephantTrumpet: a2ElephantTrumpet(); break; case A2LionRoar: a2LionRoar(); break;
            case A2HyenaLaugh: a2HyenaLaugh(); break; case A2WolfHowl: a2WolfHowl(); break; case A2WolfPack: a2WolfPack(); break; case A2Gibbons: a2Gibbons(); break;
            case A2ChimpScreams: a2ChimpScreams(); break; case A2SnakeRattle: a2SnakeRattle(); break; case A2BatSwarm: a2BatSwarm(); break; case A2BaboonBarks: a2BaboonBarks(); break;
            case A2MacaqueChatter: a2MacaqueChatter(); break; case A2CapuchinSqueaks: a2CapuchinSqueaks(); break; case A2OrangutanCall: a2OrangutanCall(); break; case A2MonkeyTroop: a2MonkeyTroop(); break;
            case A2SpiderMonkey: a2SpiderMonkey(); break; case A2Loon: a2Loon(); break; case A2MonkeyLaugh: a2MonkeyLaugh(); break;
            case A2TigerRoar: a2TigerRoar(); break; case A2LeopardSaw: a2LeopardSaw(); break; case A2JaguarGrunt: a2JaguarGrunt(); break; case A2BearGrowl: a2BearGrowl(); break;
            case A2RedDeerRoar: a2RedDeerRoar(); break; case A2ElkBugle: a2ElkBugle(); break; case A2HorseWhinny: a2HorseWhinny(); break; case A2DonkeyBray: a2DonkeyBray(); break;
            case A2CowMoo: a2CowMoo(); break; case A2GoatBleat: a2GoatBleat(); break; case A2SheepBaa: a2SheepBaa(); break; case A2PigGrunt: a2PigGrunt(); break;
            case A2DogBark: a2DogBark(); break; case A2CoyoteYips: a2CoyoteYips(); break; case A2FoxScream: a2FoxScream(); break; case A2CatMeow: a2CatMeow(); break;
            case A2GorillaHoots: a2GorillaHoots(); break; case A2HippoLaugh: a2HippoLaugh(); break; case A2SeaLionBark: a2SeaLionBark(); break; case A2CamelGroan: a2CamelGroan(); break;
            case A2HornedOwl: a2HornedOwl(); break; case A2BarnOwl: a2BarnOwl(); break; case A2Rooster: a2Rooster(); break; case A2GooseHonk: a2GooseHonk(); break;
            case A2DuckQuack: a2DuckQuack(); break; case A2CraneBugle: a2CraneBugle(); break; case A2Cockatoo: a2Cockatoo(); break; case A2Toucan: a2Toucan(); break;
            case A2Kingfisher: a2Kingfisher(); break; case A2Potoo: a2Potoo(); break; case A2Bittern: a2Bittern(); break; case A2Nightjar: a2Nightjar(); break;
            case A2SpringPeepers: a2SpringPeepers(); break; case A2TokayGecko: a2TokayGecko(); break; case A2AlligatorBellow: a2AlligatorBellow(); break; case A2Katydid: a2Katydid(); break;
            case A2BeeSwarm: a2BeeSwarm(); break; case A2Humpback: a2Humpback(); break; case A2OrcaWhistles: a2OrcaWhistles(); break; case A2Meerkat: a2Meerkat(); break;
            default: break;
        }
    }
