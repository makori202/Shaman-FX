    // ================= v2.17: Hi-Hats, Shakers, Claps & Snares, Psy Perc 2, Pads, Background Atmos (+ risers, zaps, ear candy) =================
    // Included inside class Gen. How each kind is built (Alejandro's notes, docs/v217-sounds.md):
    //   hats      -> six square oscillators at the TR-808 metal ratios through two band-passes and a high-pass, or filtered white noise
    //   shakers   -> PhISEM (Perry Cook): beads hit at random while the hand moves, the energy rings through the shell's resonances
    //   claps     -> 3-5 noise bursts a few ms apart (many hands), then a short room tail; snares = a pitched head + wire noise
    //   perc      -> modal resonators and drum heads (cajon, bongos, congas, toms, bells, wood, metal)
    //   pads      -> chords from the key and scale, one oscillator kind per family, a filter that breathes, slow attack and release
    //   atmos     -> noise, far tones and grains, quiet and wide - something to sit behind the track
    // Every preset's character is seed % 8 (seeds 20000 + family * 8 + character). Perc character 0 ("Hit") renders one hit only.
    struct TS { double ic1 = 0, ic2 = 0;   // TPT state-variable filter (Cytomic): stable at any cutoff below Nyquist, unlike SVF
        void run(double x, double fc, double q, double sr, double& lo, double& bp, double& hi) {
            const double g = std::tan(M_PI * std::clamp(fc, 10.0, sr * 0.45) / sr), k = 1.0 / std::max(0.2, q);
            const double a1 = 1 / (1 + g * (g + k)), a2 = g * a1, a3 = g * a2, v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; lo = v2; bp = v1; hi = x - k * v1 - v2; }
        double lp(double x, double fc, double q, double sr) { double l, b, h; run(x, fc, q, sr, l, b, h); return l; }
        double bp(double x, double fc, double q, double sr) { double l, b, h; run(x, fc, q, sr, l, b, h); return b; }
        double hp(double x, double fc, double q, double sr) { double l, b, h; run(x, fc, q, sr, l, b, h); return h; } };
    int chr() const { return (int) (p.seed % 8); }
    bool single() const { return p.seed >= 20000 && chr() == 0; }   // perc "Hit": one hit, then silence (ONE SHOT, HIT, the pads)
    // ---- hits
    std::vector<double> metal(double dur, double decay, double bpF, double hpF, double sc, double noiseMix = 0.12) {
        static const double fr[6] = { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };
        std::vector<double> s(atR(dur)); double ph[6]; for (auto& v : ph) v = rnd(); TS b1, b2, h;
        for (size_t i = 0; i < s.size(); ++i) { const double t = i / sr; double x = 0; for (int k = 0; k < 6; ++k) x += blepPulse(ph[k], fr[k] * sc, sr, 0.5);
            x = x / 6 + noiseMix * noise() * 0.4;
            const double y = h.hp(b2.bp(b1.bp(x, bpF, 1.1, sr), bpF * 1.35, 0.9, sr), hpF, 0.707, sr);
            s[i] = y * std::min(1.0, t / 0.0004) * std::exp(-t / decay); }
        fade(s, 0, at(std::min(0.01, dur * 0.2))); normPeak(s, 0.9); return s; }
    std::vector<double> nhit(double dur, double decay, double hpF, double bpF, double q, double atk = 0.0003) {
        std::vector<double> s(atR(dur)); TS h, b;
        for (size_t i = 0; i < s.size(); ++i) { const double t = i / sr; double y = h.hp(noise() * 0.5, hpF, 0.707, sr); if (bpF > 0) y = 0.45 * y + 1.4 * b.bp(y, bpF, q, sr);
            s[i] = y * std::min(1.0, t / atk) * std::exp(-t / decay); }
        fade(s, 0, at(std::min(0.01, dur * 0.2))); normPeak(s, 0.9); return s; }
    std::vector<double> shake(double strokeLen, double density, double grainDecay, const std::vector<std::array<double, 2>>& res, double air) {   // PhISEM
        std::vector<double> s(atR(strokeLen + 0.08)); double energy = 0; const double gd = std::exp(-1 / (grainDecay * sr)); std::vector<TS> fl(res.size()); TS hh;
        for (size_t i = 0; i < s.size(); ++i) { const double t = i / sr, ph = std::min(1.0, t / strokeLen), hand = std::pow(std::sin(M_PI * ph), 1.5);
            if (t < strokeLen && rnd() < density * hand / sr) energy += 0.4 + 0.6 * rnd();
            energy *= gd; const double x = noise() * energy; double y = 0; for (size_t k = 0; k < res.size(); ++k) y += fl[k].bp(x, res[k][0], res[k][1], sr);
            s[i] = y + air * hh.hp(x, 9000, 0.7, sr); }
        fade(s, at(0.0005), at(0.02)); normPeak(s, 0.9); return s; }
    std::vector<double> clap(double fc, double q, int bursts, double gap, double tail, double room = 0) {
        std::vector<double> t0((size_t) bursts); double tt = 0; for (int k = 0; k < bursts; ++k) { t0[(size_t) k] = tt; tt += gap * (0.75 + 0.5 * rnd()); }
        std::vector<double> s(atR(tt + tail * 6 + room * 0.4)); TS b, h, r;
        for (size_t i = 0; i < s.size(); ++i) { const double t = i / sr; double e = 0;
            for (int k = 0; k < bursts; ++k) { const double d = t - t0[(size_t) k]; if (d >= 0) e += (k == bursts - 1 ? std::exp(-d / tail) : std::exp(-d / 0.0045)) * (k == bursts - 1 ? 1.0 : 0.85); }
            const double x = noise() * 0.5, y = h.hp(b.bp(x, fc, q, sr), 380, 0.707, sr);
            const double rm = room > 0 && t > tt ? r.bp(noise() * 0.3, fc * 0.8, 0.8, sr) * room * std::exp(-(t - tt) / (0.08 + 0.25 * room)) : 0.0;
            s[i] = y * std::min(1.5, e) + rm; }
        fade(s, 0, at(0.02)); normPeak(s, 0.9); return s; }
    std::vector<double> snare(double f, double bodyDec, double wireDec, double wireHp, double bodyMix, double snap) {
        std::vector<double> s(atR(std::max(bodyDec, wireDec) * 6 + 0.01)); double p1 = 0, p2 = 0; TS h, b;
        for (size_t i = 0; i < s.size(); ++i) { const double t = i / sr, fd = f * (1 + 0.5 * std::exp(-t / 0.008));
            p1 += fd / sr; p2 += fd * 1.71 / sr; p1 -= std::floor(p1); p2 -= std::floor(p2);
            const double body = (std::sin(2 * M_PI * p1) + 0.45 * std::sin(2 * M_PI * p2)) * std::exp(-t / bodyDec);
            double w = h.hp(noise() * 0.5, wireHp, 0.707, sr); w = 0.6 * w + 0.8 * b.bp(w, 5200, 0.7, sr);
            s[i] = bodyMix * body + (1 - bodyMix) * w * std::exp(-t / wireDec) + snap * noise() * std::exp(-t / 0.0012); }
        fade(s, 0, at(0.01)); normPeak(s, 0.9); return s; }
    std::vector<double> bell808(double sc, double dec) {   // TR-808 cowbell: two squares 540 / 800 Hz, band-passed, a fast and a slow decay
        std::vector<double> s(atR(dec * 5)); double a = rnd(), b2 = rnd(); TS bp1, h;
        for (size_t i = 0; i < s.size(); ++i) { const double t = i / sr, x = 0.5 * (blepPulse(a, 540 * sc, sr, 0.5) + blepPulse(b2, 800 * sc, sr, 0.5));
            s[i] = h.hp(bp1.bp(x, 2600 * sc, 1.2, sr) + 0.35 * x, 300, 0.707, sr) * (0.65 * std::exp(-t / 0.012) + 0.35 * std::exp(-t / dec)); }
        fade(s, 0, at(0.01)); normPeak(s, 0.9); return s; }
    std::vector<double> fmHit(double f, double ratio, double index, double dec, double idxDec) {
        std::vector<double> s(atR(dec * 6)); double pc = 0, pm = 0;
        for (size_t i = 0; i < s.size(); ++i) { const double t = i / sr; pm += 2 * M_PI * f * ratio / sr; pc += 2 * M_PI * f / sr;
            s[i] = std::sin(pc + index * std::exp(-t / idxDec) * std::sin(pm)) * std::exp(-t / dec); if (pc > 2 * M_PI * 64) pc -= 2 * M_PI * 64; if (pm > 2 * M_PI * 64) pm -= 2 * M_PI * 64; }
        fade(s, at(0.0003), at(0.01)); normPeak(s, 0.9); return s; }
    std::vector<double> chirp(double f0, double f1, double dur, double dec) {   // a sine sliding f0 -> f1 (drops, zap perc, water)
        std::vector<double> s(atR(dur)); double ph = 0;
        for (size_t i = 0; i < s.size(); ++i) { const double t = i / sr, f = f0 * std::pow(f1 / f0, std::min(1.0, t / dur)); ph += 2 * M_PI * f / sr; s[i] = std::sin(ph) * std::exp(-t / dec); }
        fade(s, at(0.0005), at(std::min(0.01, dur * 0.3))); return s; }
    // ---- a 16-step part: 'X' accent, 'x' normal, 'g' ghost, '.' rest. NEW NOTES moves ghosts around; "Hit" and PLAY BY KEYS = the first hit only
    template <class F> void perc16(const char* pat, double swing, F hit) {
        std::vector<char> pt(pat, pat + 16);
        for (auto& c : pt) { const double r = prnd(); if (c == '.' && r < 0.06 + 0.12 * ps()) c = 'g'; else if (c == 'g' && r < 0.25) c = '.'; }
        if (p.oneHit || single()) { hit(0, 'X', 0.0); notesOut.push_back({ 0.0, 0.0, s16 * 0.9, 1.0f }); return; }
        const int steps = (int) std::round(total() / s16);
        for (int k = 0; k < steps; ++k) { const char c = pt[(size_t) (k % 16)]; if (c == '.') continue; const double t = k * s16 + (k % 2 ? swing * s16 : 0.0);
            hit(k, c, t); notesOut.push_back({ t, 0.0, s16 * 0.9, c == 'X' ? 1.0f : c == 'x' ? 0.8f : 0.55f }); } }
    static double acc(char c) { return c == 'X' ? 1.0 : c == 'x' ? 0.72 : 0.42; }
    const char* pick(std::initializer_list<const char*> l) { std::vector<const char*> v(l); return v[(size_t) rndi(0, (int) v.size() - 1)]; }

    // --- Hi-Hats
    void hhClosed808() { stereoInit(); const double sc = (0.9 + 0.25 * rnd()) * std::sqrt(om_()), dec = 0.025 + 0.025 * rnd();
        perc16(pick({ "..X...X...X...X.", "x.X.x.X.x.X.x.X.", "gxXxgxXxgxXxgxXx" }), 0.0, [&](int, char c, double t) { panAdd(metal(0.15, dec * (c == 'X' ? 1.2 : 1.0), 8500, 7000, sc), t, 0.55, acc(c)); });
        reverbAmt = 0.08; delayFb = 0.1; }
    void hhClosedTight() { stereoInit(); const double dec = 0.012 + 0.012 * rnd(), hpF = 7500 + 2500 * rnd();
        perc16(pick({ "gxXxgxXxgxXxgxXx", "..X...X...X...X.", "x.Xgx.Xgx.Xgx.Xg" }), 0.0, [&](int, char c, double t) { panAdd(nhit(0.08, dec, hpF, 11000, 1.5), t, 0.5, acc(c)); });
        reverbAmt = 0.05; delayFb = 0.1; }
    void hhClosedPsy() { stereoInit(); const double sc = (1.0 + 0.4 * rnd()) * std::sqrt(om_());   // full-on rolling 16ths: metal + noise, accents on the off-beats
        perc16("gxXxgxXxgxXxgxXx", 0.0, [&](int k, char c, double t) { auto m = metal(0.1, 0.018 + 0.01 * (c == 'X'), 9500, 8000, sc, 0.3); auto n = nhit(0.06, 0.012, 9000, 0, 1);
            for (size_t i = 0; i < m.size() && i < n.size(); ++i) m[i] = 0.7 * m[i] + 0.4 * n[i]; panAdd(m, t, k % 2 ? 0.62 : 0.42, acc(c)); });
        reverbAmt = 0.06; delayFb = 0.12; }
    void hhOpen808() { stereoInit(); const double sc = (0.9 + 0.25 * rnd()) * std::sqrt(om_()), dec = 0.12 + 0.18 * rnd();
        perc16(pick({ "..X...X...X...X.", "..X...X...X...Xx", "..X...X.g.X...X." }), 0.0, [&](int, char c, double t) { panAdd(metal(dec * 5, dec * (c == 'X' ? 1.0 : 0.5), 8000, 6500, sc), t, 0.58, acc(c)); });
        reverbAmt = 0.1; delayFb = 0.1; }
    void hhOpenNoise() { stereoInit(); const double dec = 0.1 + 0.15 * rnd(), bpF = 8000 + 3000 * rnd();   // the classic trance off-beat open hat
        perc16("..X...X...X...X.", 0.0, [&](int, char c, double t) { panAdd(nhit(dec * 5, dec, 6500, bpF, 0.9, 0.002), t, 0.5, acc(c)); });
        reverbAmt = 0.1; delayFb = 0.1; }
    void hhOpenSizzle() { stereoInit(); const double sc = (1.0 + 0.3 * rnd()) * std::sqrt(om_()), dec = 0.3 + 0.25 * rnd();
        perc16(pick({ "..X...X...X...X.", "..X.......X....." }), 0.0, [&](int, char c, double t) { auto m = metal(dec * 4, dec, 9000, 7000, sc, 0.4); auto n = nhit(dec * 4, dec * 0.8, 9000, 12000, 1.2, 0.004);
            for (size_t i = 0; i < m.size() && i < n.size(); ++i) m[i] = (0.6 * m[i] + 0.5 * n[i]) * (1 + 0.25 * std::sin(2 * M_PI * 23 * i / sr)); panAdd(m, t, 0.45, acc(c)); });
        reverbAmt = 0.15; delayFb = 0.1; }
    void hhRolls() { stereoInit(); const double sc = (1.0 + 0.3 * rnd()) * std::sqrt(om_());   // 16ths, and a 32nd / triplet roll into every second bar
        if (p.oneHit || single()) { panAdd(metal(0.1, 0.02, 9000, 7500, sc), 0, 0.5, 1); notesOut.push_back({ 0, 0, s16 * 0.9, 1 }); reverbAmt = 0.05; delayFb = 0.1; return; }
        const int bars = std::max(1, p.lengthBars); const bool trip = rnd() < 0.5;
        for (int b = 0; b < bars; ++b) for (int k = 0; k < 16; ++k) { const double t0 = b * bar + k * s16; const bool roll = (b % 2 == 1 || bars == 1) && k >= 12;
            const int n = roll ? (trip ? 3 : 2) : 1; for (int r = 0; r < n; ++r) { const double t = t0 + r * s16 / n, g = roll ? 0.45 + 0.5 * (k - 12 + r / (double) n) / 4 : (k % 4 == 2 ? 0.9 : 0.5);
                panAdd(metal(0.08, 0.015, 9000, 7500, sc * (roll ? 1 + 0.03 * (k - 12) : 1)), t, roll ? 0.3 + 0.1 * (k - 12) : 0.5, g); notesOut.push_back({ t, 0, s16 / n * 0.9, (float) g }); } }
        reverbAmt = 0.06; delayFb = 0.12; }
    void hhPedal() { stereoInit(); const double sc = (0.7 + 0.2 * rnd()) * std::sqrt(om_());   // the foot "chick": darker, short, with a little thud
        perc16(pick({ "x...x...x...x...", "..x...x...x...x.", "x.g.x.g.x.g.x.g." }), 0.0, [&](int, char c, double t) { auto m = metal(0.08, 0.02, 5500, 3500, sc, 0.3);
            for (size_t i = 0; i < m.size(); ++i) m[i] += 0.25 * std::sin(2 * M_PI * 900 * i / sr) * std::exp(-(double) i / sr / 0.006); panAdd(m, t, 0.5, acc(c)); });
        reverbAmt = 0.05; delayFb = 0.1; }
    void hhRide() { stereoInit(); const double f = (380 + 120 * rnd()) * om_();   // a ride: many inharmonic partials, a long wash and a bell ping
        std::vector<std::array<double, 3>> md; for (int k = 0; k < 10; ++k) md.push_back({ 1.0 + k * (0.53 + 0.1 * rnd()) + 0.3 * rnd(), 0.5 + 0.9 * rnd(), 0.4 + 0.6 * rnd() });
        auto ride = modal(f, 2.2, md, 0.0003); auto wash = nhit(2.2, 0.6, 5000, 9000, 0.8, 0.001); for (size_t i = 0; i < ride.size() && i < wash.size(); ++i) ride[i] = 0.7 * ride[i] + 0.35 * wash[i];
        normPeak(ride, 0.9); perc16(pick({ "X.x.X.x.X.x.X.x.", "X...X...X...X...", "X.xgX.xgX.xgX.xg" }), 0.0, [&](int, char c, double t) { panAdd(ride, t, 0.62, acc(c) * 0.8); });
        reverbAmt = 0.18; delayFb = 0.1; }
    void hhGroove() { stereoInit(); const double sc = (1.0 + 0.3 * rnd()) * std::sqrt(om_());   // closed 16ths + the open on the off-beat, as one groove
        perc16("gxOxgxOxgxOxgxOx", 0.0, [&](int k, char c, double t) { const bool open = c == 'O';
            panAdd(open ? metal(0.6, 0.14, 8000, 6500, sc) : metal(0.08, 0.016, 9500, 8000, sc), t, open ? 0.6 : (k % 2 ? 0.45 : 0.55), open ? 0.85 : acc(c)); });
        reverbAmt = 0.08; delayFb = 0.12; }
    // --- Shakers
    std::vector<std::array<double, 2>> shell(double f, double spreadR) { return { { f, 1.6 }, { f * (1.45 + 0.1 * spreadR), 2.2 }, { f * 2.1, 2.5 } }; }
    void shShaker16() { stereoInit(); const double f = (5200 + 2200 * rnd()) * std::sqrt(om_()), len = 0.045 + 0.03 * rnd();
        perc16("gxXxgxXxgxXxgxXx", 0.0, [&](int k, char c, double t) { panAdd(shake(len, 2600, 0.002, shell(f * (k % 2 ? 1.06 : 1.0), rnd()), 0.25), t - 0.008, k % 2 ? 0.58 : 0.46, acc(c)); });
        reverbAmt = 0.08; delayFb = 0.1; }
    void shEgg() { stereoInit(); const double f = (3600 + 1500 * rnd()) * std::sqrt(om_()), len = 0.08 + 0.05 * rnd();   // softer, rounder, slower hand
        perc16(pick({ "x.X.x.X.x.X.x.X.", "gxXxgxXxgxXxgxXx" }), 0.0, [&](int k, char c, double t) { panAdd(shake(len, 1700, 0.003, shell(f, rnd()), 0.08), t - 0.02, k % 2 ? 0.55 : 0.48, acc(c)); });
        reverbAmt = 0.1; delayFb = 0.1; }
    void shSwing() { stereoInit(); const double f = (4800 + 2000 * rnd()) * std::sqrt(om_()), sw = 0.14 + 0.14 * rnd();
        perc16("xgXgxgXgxgXgxgXg", sw, [&](int k, char c, double t) { panAdd(shake(0.05, 2400, 0.002, shell(f, rnd()), 0.2), t - 0.008, k % 2 ? 0.6 : 0.44, acc(c)); });
        reverbAmt = 0.08; delayFb = 0.12; }
    void shMaraca() { stereoInit(); const double f = (3000 + 900 * rnd()) * std::sqrt(om_());   // a gourd: fewer, harder seeds, one strong resonance
        perc16(pick({ "x.X.x.X.x.X.x.X.", "X.xxX.xxX.xxX.xx" }), 0.0, [&](int k, char c, double t) { panAdd(shake(0.06, 900, 0.004, { { f, 2.5 }, { f * 2.2, 3 } }, 0.1), t - 0.01, k % 4 < 2 ? 0.4 : 0.6, acc(c)); });
        reverbAmt = 0.1; delayFb = 0.1; }
    void shCabasa() { stereoInit(); const double f = (6000 + 2500 * rnd()) * std::sqrt(om_());   // steel beads on a cylinder: dense and bright
        perc16("xgXgxgXgxgXgxgXg", 0.0, [&](int, char c, double t) { panAdd(shake(0.07, 6000, 0.0012, { { f, 1.2 }, { f * 1.6, 1.5 } }, 0.5), t - 0.01, 0.52, acc(c)); });
        reverbAmt = 0.08; delayFb = 0.1; }
    void shTambourine() { stereoInit(); const double f = (2300 + 500 * rnd()) * std::sqrt(om_());   // jingles: metal discs ringing at 2.3 / 5.6 / 8.1 kHz
        perc16(pick({ "..X...X...X...X.", "x.X.x.X.x.X.x.X.", "..X.g.X...X.g.Xg" }), 0.0, [&](int, char c, double t) {
            auto j = shake(0.05, 1500, 0.02, { { f, 18 }, { f * 2.43, 22 }, { f * 3.5, 25 } }, 0.15); panAdd(j, t - 0.005, 0.55, acc(c)); });
        reverbAmt = 0.12; delayFb = 0.1; }
    void shCaxixi() { stereoInit(); const double f = (1500 + 600 * rnd()) * std::sqrt(om_());   // seeds in a woven basket with a gourd bottom: woody body + seeds
        perc16("X.xgX.xgX.xgX.xg", 0.0, [&](int k, char c, double t) { auto s = shake(0.06, 1400, 0.003, { { f, 3 }, { f * 2.7, 2 }, { 5200, 1.5 } }, 0.1);
            if (c == 'X') for (size_t i = 0; i < s.size(); ++i) s[i] += 0.35 * std::sin(2 * M_PI * f * 0.5 * i / sr) * std::exp(-(double) i / sr / 0.01);
            panAdd(s, t - 0.01, k % 2 ? 0.6 : 0.42, acc(c)); });
        reverbAmt = 0.1; delayFb = 0.1; }
    void shTriplets() { stereoInit(); const double f = (4500 + 2000 * rnd()) * std::sqrt(om_()), step = beat / 3;   // a 12/8 shuffle over the straight kick
        if (p.oneHit || single()) { panAdd(shake(0.05, 2400, 0.002, shell(f, rnd()), 0.2), 0, 0.5, 1); notesOut.push_back({ 0, 0, step * 0.9, 1 }); reverbAmt = 0.08; delayFb = 0.1; return; }
        const int n = (int) std::round(total() / step);
        for (int k = 0; k < n; ++k) { const int m = k % 3; if (m == 1 && prnd() < 0.3) continue; const double g = m == 2 ? 1.0 : m == 0 ? 0.55 : 0.4, t = k * step;
            panAdd(shake(0.045, 2400, 0.002, shell(f, rnd()), 0.2), t, m == 2 ? 0.6 : 0.45, g); notesOut.push_back({ t, 0, step * 0.9, (float) g }); }
        reverbAmt = 0.08; delayFb = 0.1; }
    void shPingPong() { stereoInit(); const double f = (5000 + 2500 * rnd()) * std::sqrt(om_());
        perc16("gxXxgxXxgxXxgxXx", 0.0, [&](int k, char c, double t) { panAdd(shake(0.05, 2600, 0.002, shell(f, rnd()), 0.3), t - 0.008, k % 2 ? 0.9 : 0.1, acc(c)); });
        reverbAmt = 0.1; delayFb = 0.2; }
    // --- Claps & Snares (on 2 and 4)
    void clClap808() { stereoInit(); const double fc = (1000 + 500 * rnd()) * std::sqrt(om_()), tail = 0.07 + 0.08 * rnd();
        perc16(pick({ "....X.......X...", "....X.......X..g" }), 0.0, [&](int, char c, double t) { panAdd(clap(fc, 1.6, 4, 0.0085, tail, 0.3), t, 0.5, acc(c)); });
        reverbAmt = 0.15; delayFb = 0.1; }
    void clClapTight() { stereoInit(); const double fc = (1400 + 700 * rnd()) * std::sqrt(om_());
        perc16("....X.......X...", 0.0, [&](int, char c, double t) { panAdd(clap(fc, 2.0, 3, 0.006, 0.035 + 0.02 * rnd()), t, 0.5, acc(c)); });
        reverbAmt = 0.06; delayFb = 0.1; }
    void clClapBig() { stereoInit(); const double fc = (900 + 400 * rnd()) * std::sqrt(om_());   // two claps, a little apart, and a room
        perc16("....X.......X...", 0.0, [&](int, char c, double t) { auto a = clap(fc, 1.4, 5, 0.01, 0.14, 0.8), b = clap(fc * 1.5, 1.8, 4, 0.008, 0.1, 0.6);
            panAdd(a, t, 0.35, acc(c)); panAdd(b, t + 0.004, 0.65, acc(c) * 0.8); });
        reverbAmt = 0.35; delayFb = 0.1; }
    void clSnap() { stereoInit(); const double fc = (2300 + 900 * rnd()) * std::sqrt(om_());   // a finger snap: one short burst and a click
        perc16(pick({ "....X.......X...", "..g.X.....g.X..." }), 0.0, [&](int, char c, double t) { auto s = clap(fc, 2.8, 1, 0.003, 0.018);
            for (size_t i = 0; i < s.size(); ++i) s[i] += 0.5 * std::sin(2 * M_PI * fc * 1.4 * i / sr) * std::exp(-(double) i / sr / 0.0025); panAdd(s, t, 0.5, acc(c)); });
        reverbAmt = 0.2; delayFb = 0.15; }
    void clSnarePsy() { stereoInit(); const double f = (175 + 45 * rnd()) * om_();
        perc16(pick({ "....X.......X...", "....X.......X.g." }), 0.0, [&](int, char c, double t) { panAdd(snare(f, 0.05, 0.11 + 0.05 * rnd(), 1800, 0.4, 0.3), t, 0.5, acc(c)); });
        reverbAmt = 0.18; delayFb = 0.1; }
    void clSnareTight() { stereoInit(); const double f = (210 + 60 * rnd()) * om_();
        perc16("....X.......X...", 0.0, [&](int, char c, double t) { panAdd(snare(f, 0.03, 0.055, 2500, 0.35, 0.5), t, 0.5, acc(c)); });
        reverbAmt = 0.08; delayFb = 0.1; }
    void clRimshot() { stereoInit(); const double f = (1600 + 500 * rnd()) * om_();   // stick on rim and head at once
        perc16(pick({ "....X.......X...", "..x.X..g..x.X..." }), 0.0, [&](int, char c, double t) { auto m = modal(f, 0.25, { { 1, 0.03, 1 }, { 2.7, 0.015, 0.6 }, { 0.25, 0.05, 0.7 } }, 0.0003);
            panAdd(m, t, 0.5, acc(c)); });
        reverbAmt = 0.15; delayFb = 0.12; }
    void clClapStack() { stereoInit(); const double fc = (1100 + 400 * rnd()) * std::sqrt(om_());   // three claps tuned apart, a few ms apart: wide and thick
        perc16("....X.......X...", 0.0, [&](int, char c, double t) { for (int k = 0; k < 3; ++k) panAdd(clap(fc * (1 + 0.35 * k), 1.6 + 0.3 * k, 4, 0.008, 0.08), t + 0.006 * k, 0.2 + 0.3 * k, acc(c) * (1 - 0.2 * k)); });
        reverbAmt = 0.25; delayFb = 0.1; }
    void clSnareFill() { stereoInit(); const double f = (190 + 50 * rnd()) * om_();   // a snare on 2 and 4, and a 16th fill into every second bar
        if (p.oneHit || single()) { panAdd(snare(f, 0.04, 0.1, 2000, 0.4, 0.3), 0, 0.5, 1); notesOut.push_back({ 0, 0, s16 * 0.9, 1 }); reverbAmt = 0.15; delayFb = 0.1; return; }
        const int bars = std::max(1, p.lengthBars);
        for (int b = 0; b < bars; ++b) for (int k = 0; k < 16; ++k) { const bool fill = (b % 2 == 1 || bars == 1) && k >= 12, on = k == 4 || k == 12 || fill; if (!on) continue;
            const double t = b * bar + k * s16, g = fill ? 0.5 + 0.12 * (k - 12) : 1.0; panAdd(snare(f * (fill ? 1 + 0.04 * (k - 12) : 1), 0.04, 0.1, 2000, 0.4, 0.3), t, fill ? 0.35 + 0.1 * (k - 12) : 0.5, g);
            notesOut.push_back({ t, 0, s16 * 0.9, (float) g }); }
        reverbAmt = 0.15; delayFb = 0.1; }
    void clClapFlam() { stereoInit(); const double fc = (1200 + 600 * rnd()) * std::sqrt(om_()), fl = 0.018 + 0.015 * rnd();   // a grace clap just before
        perc16("....X.......X...", 0.0, [&](int, char c, double t) { panAdd(clap(fc * 1.2, 1.8, 3, 0.006, 0.03), std::max(0.0, t - fl), 0.3, acc(c) * 0.45); panAdd(clap(fc, 1.6, 4, 0.008, 0.09, 0.4), t, 0.6, acc(c)); });
        reverbAmt = 0.2; delayFb = 0.25; }
    // --- Psy Perc 2
    void p2Cajon() { stereoInit(); const double f = (80 + 25 * rnd()) * om_();   // bass in the middle of the box, slaps at the edge with the snare wires
        perc16(pick({ "B..gS.g.B.B.S..g", "B...S.gBB...S.g.", "B.g.S..gB.g.S.gS" }), 0.0, [&](int, char c, double t) {
            if (c == 'B') { auto s = drumHit(f, 0.4, 1.6, 0.05, 0.2); panAdd(s, t, 0.5, 1.0); }
            else { const double g = c == 'S' ? 1.0 : 0.4; auto s = drumHit(f * 3.2, 0.2, 0.4, 0.6, 0); auto w = nhit(0.2, 0.05, 2500, 4200, 0.9, 0.002);
                for (size_t i = 0; i < s.size(); ++i) s[i] = 0.6 * s[i] + (i >= at(0.003) && i - at(0.003) < w.size() ? 0.7 * w[i - at(0.003)] : 0.0); panAdd(s, t, 0.55, g * 0.85); } });
        reverbAmt = 0.15; delayFb = 0.1; }
    void p2Bongos() { stereoInit(); const double f = (360 + 80 * rnd()) * om_();   // macho (high) and hembra (low), the martillo pattern
        perc16("HhLhHhLhHhLhHLLh", 0.0, [&](int, char c, double t) { const bool hi = c == 'H' || c == 'h'; auto s = drumHit(hi ? f : f * 0.68, 0.25, 0.35, hi ? 0.35 : 0.2, 0.05);
            panAdd(s, t, hi ? 0.62 : 0.4, c == 'H' || c == 'L' ? 1.0 : 0.5); });
        reverbAmt = 0.15; delayFb = 0.1; }
    void p2Congas() { stereoInit(); const double f = (200 + 40 * rnd()) * om_();   // tumbao: heel-toe, slap, open tones
        perc16(pick({ "h.tSh.OOh.tSh.OO", "h.tSh.tOh.tSh.OO" }), 0.0, [&](int, char c, double t) {
            if (c == 'O') panAdd(drumHit(f, 0.45, 0.8, 0.15, 0.05), t, 0.4, 0.95);
            else if (c == 'S') { auto s = drumHit(f * 1.3, 0.15, 0.2, 0.9, 0); panAdd(s, t, 0.55, 0.9); }
            else panAdd(drumHit(f * (c == 't' ? 1.1 : 0.9), 0.08, 0.1, 0.2, 0), t, 0.5, 0.35); });
        reverbAmt = 0.15; delayFb = 0.1; }
    void p2TomsPsy() { stereoInit(); static const int dg[16] = { 7, 0, 4, 0, 5, 0, 2, 0, 4, 0, 0, 2, 0, 0, 0, 0 };   // pitched toms on the scale, falling
        perc16(pick({ "X.x.x.x.X..x....", "X..xX..xX.x.x.x.", "x.x.X...x.x.X..." }), 0.0, [&](int k, char c, double t) { const double f = note(dg[k % 16] - 7, 3) * 0.9;
            panAdd(drumHit(f, 0.5, 1.0, 0.15, -0.15), t, 0.25 + 0.5 * (k % 16) / 15.0, acc(c)); });
        reverbAmt = 0.2; delayFb = 0.15; }
    void p2Cowbell() { stereoInit(); const double sc = (0.9 + 0.3 * rnd()) * std::sqrt(om_());
        perc16(pick({ "..x...X...x.X...", "X..x..X...X..x..", "..X...X...X...X." }), 0.0, [&](int, char c, double t) { panAdd(bell808(sc, 0.12 + 0.08 * rnd()), t, 0.62, acc(c) * 0.8); });
        reverbAmt = 0.15; delayFb = 0.2; }
    void p2Claves() { stereoInit(); const double f = (2200 + 700 * rnd()) * om_();   // son clave 3-2 over two bars
        perc16(pick({ "X..X..X...X.X...", "X..X...X..X.X..." }), 0.0, [&](int, char c, double t) { panAdd(modal(f, 0.25, { { 1, 0.07, 1 }, { 2.75, 0.02, 0.2 } }, 0.0002), t, 0.6, acc(c)); });
        reverbAmt = 0.2; delayFb = 0.15; }
    void p2WoodTuned() { stereoInit();
        perc16(pick({ "x.xgx.Xgx.xgX.x.", "X.x.gxX.x.gxX.xg" }), 0.0, [&](int k, char c, double t) { static const int d[8] = { 0, 4, 2, 7, 4, 0, 5, 2 };
            panAdd(modal(note(d[k % 8], 5), 0.2, { { 1, 0.06, 1 }, { 2.9, 0.02, 0.35 }, { 5.6, 0.008, 0.15 } }, 0.0004), t, 0.3 + 0.4 * ((k * 5) % 7) / 6.0, acc(c)); });
        reverbAmt = 0.15; delayFb = 0.25; }
    void p2StickClicks() { stereoInit(); const double f = (3500 + 1500 * rnd()) * om_();
        perc16(pick({ "gxgXgxgXgxgXgxgX", "..xg..xg..xg..xX" }), 0.0, [&](int k, char c, double t) { auto s = modal(f * (k % 2 ? 1.12 : 1), 0.06, { { 1, 0.012, 1 }, { 2.3, 0.006, 0.5 } }, 0.0002);
            panAdd(s, t, k % 2 ? 0.7 : 0.3, acc(c) * 0.8); });
        reverbAmt = 0.1; delayFb = 0.25; }
    void p2Timbale() { stereoInit(); const double f = (330 + 80 * rnd()) * om_();   // metal shell: the ring, a cascara on the side, a roll at the end
        perc16(pick({ "X.cXc.Xcc.XcX.RR", "c.Xcc.Xcc.Xcc.RR" }), 0.0, [&](int, char c, double t) {
            if (c == 'c') panAdd(modal(f * 6, 0.08, { { 1, 0.015, 1 }, { 1.9, 0.01, 0.6 } }, 0.0002), t, 0.7, 0.45);
            else { auto s = modal(f, 0.6, { { 1, 0.25, 1 }, { 1.58, 0.15, 0.6 }, { 2.33, 0.1, 0.5 }, { 3.9, 0.08, 0.3 } }, 0.0005); panAdd(s, t, 0.4, c == 'R' ? 0.6 : 0.9); } });
        reverbAmt = 0.18; delayFb = 0.12; }
    void p2MetalFM() { stereoInit(); const double ratio = 1.41 + 2.2 * rnd();   // inharmonic FM pings, tuned to the scale
        perc16(pick({ "x.xgx.Xgx.xgX.x.", "X..x.x.X..x.x.x.", "gxXxgxXxgxXxgxXx" }), 0.0, [&](int k, char c, double t) { static const int d[8] = { 0, 4, 7, 2, 5, 0, 9, 4 };
            panAdd(fmHit(note(d[k % 8], 5), ratio, 2.5 + 3 * ps(), 0.12, 0.03), t, 0.2 + 0.6 * ((k * 3) % 5) / 4.0, acc(c) * 0.8); });
        reverbAmt = 0.15; delayFb = 0.3; }
    void p2ZapPerc() { stereoInit();   // tiny pitch-drop zaps used as percussion (very full-on)
        perc16(pick({ "..x...X...x.g.X.", "g.x.g.X.g.x.g.Xx" }), 0.0, [&](int k, char c, double t) { const double f0 = (1800 + 2400 * rnd()) * om_();
            panAdd(chirp(f0, 140 * om_(), 0.05 + 0.03 * rnd(), 0.03), t, k % 2 ? 0.65 : 0.35, acc(c) * 0.8); });
        reverbAmt = 0.1; delayFb = 0.35; }
    void p2FloorToms() { stereoInit(); const double f = (70 + 30 * rnd()) * om_();   // tribal low toms
        perc16(pick({ "X..x..X...x.X...", "X.x...X.x.x.X..." }), 0.0, [&](int k, char c, double t) { panAdd(drumHit(f * (k % 3 == 1 ? 1.25 : 1), 0.8, 1.8, 0.08, -0.08), t, k % 3 == 1 ? 0.35 : 0.55, acc(c)); });
        reverbAmt = 0.2; delayFb = 0.1; }
    void p2Clicks() { stereoInit();   // digital clicks and ratchets: tiny resonant impulses
        perc16(pick({ "xgxXgxgxXgxgxXgx", "X.gxX.gxX.gxX.gx" }), 0.0, [&](int k, char c, double t) { const double f = (2500 + 6000 * rnd()) * std::sqrt(om_()); const int n = c == 'X' && rnd() < 0.3 ? 3 : 1;
            for (int r = 0; r < n; ++r) panAdd(modal(f, 0.06, { { 1, 0.012, 1 }, { 1.5, 0.006, 0.4 } }, 0.00008), t + r * s16 / 4, k % 2 ? 0.8 : 0.2, acc(c) * 0.7); });
        reverbAmt = 0.08; delayFb = 0.3; }
    void p2Triangle() { stereoInit(); const double f = (1100 + 400 * rnd()) * om_();   // a triangle: near-harmonic partials, open and muted strokes
        std::vector<std::array<double, 3>> md = { { 1, 1.2, 1 }, { 2.02, 0.9, 0.6 }, { 3.03, 0.7, 0.45 }, { 4.07, 0.6, 0.3 }, { 5.1, 0.5, 0.25 }, { 6.13, 0.4, 0.18 } };
        auto open = modal(f, 2.0, md, 0.0002); auto muted = modal(f, 0.12, { { 1, 0.05, 1 }, { 2.02, 0.04, 0.6 }, { 3.03, 0.03, 0.4 } }, 0.0002);
        perc16(pick({ "m.m.X.m.m.m.X.m.", "X...X...X...X...", "m.mmX.mmm.mmX.mm" }), 0.0, [&](int, char c, double t) { panAdd(c == 'X' ? open : muted, t, 0.65, c == 'X' ? 0.7 : 0.4); });
        reverbAmt = 0.2; delayFb = 0.1; }
    void p2Agogo() { stereoInit(); const double f = (850 + 250 * rnd()) * om_();   // two bells, high and low
        perc16(pick({ "H.L.H.HLH.L.H.HL", "H.H.L.L.H.H.L.L." }), 0.0, [&](int, char c, double t) { const double ff = c == 'H' ? f : f * 0.75;
            panAdd(modal(ff, 0.8, { { 1, 0.35, 1 }, { 2.0, 0.2, 0.4 }, { 2.76, 0.15, 0.35 }, { 5.4, 0.08, 0.15 } }, 0.0003), t, c == 'H' ? 0.6 : 0.42, 0.75); });
        reverbAmt = 0.2; delayFb = 0.15; }

    // --- Pads: a chord from the key and scale. Character: 0 Clean 1 Warm 2 High 3 Low 4 Sub (SUB on) 5 Dark 6 Psy 7 Long
    std::vector<double> chordHz() { const int c = chr(); const int oct = c == 2 ? 5 : c == 3 ? 3 : 4;
        std::vector<int> d = c == 3 ? std::vector<int> { 0, 4, 7 } : c == 2 ? std::vector<int> { 0, 2, 4, 7, 9 } : std::vector<int> { 0, 2, 4, 7 };
        if (c == 6) d.push_back(3);   // Psy: an extra, tenser degree
        std::vector<double> f; for (int x : d) f.push_back(note(x, oct)); return f; }
    void padBuild(int wave, double cut, double move, double atk) {
        stereoInit(); const int c = chr(); const auto fr = chordHz(); const double clean = c == 0 ? 0.4 : 1.0, dark = c == 5 ? 0.45 : c == 3 ? 0.7 : c == 2 ? 1.6 : 1.0;
        const double det = (c == 0 ? 0.004 : 0.009) * (1 + 0.5 * ps()), lfoHz = (0.5 + 1.5 * ps()) / bar, T = total();
        const int uni = wave == 0 || wave == 3 || wave == 11 || wave == 12 || wave == 13 ? 5 : wave == 10 ? 3 : 2;
        if (wave == 8) {   // breath: noise through resonators at the chord
            for (int ch = 0; ch < 2; ++ch) { std::vector<TS> rs(fr.size()); auto& out = ch ? R : L;
                for (size_t i = 0; i < N; ++i) { const double x = (double) i / N, n = noise(); double y = 0; for (size_t v = 0; v < fr.size(); ++v) y += rs[v].bp(n, fr[v] * (1 + 0.002 * ch), 40, sr);
                    out[i] = y * swell(x, atk, 0.15); } }
            monoSafe(); reverbAmt = 0.35 + 0.2 * (c == 7); delayFb = 0.15 + 0.15 * ps(); return; }
        std::vector<double> l(N, 0.0), r(N, 0.0);
        for (size_t v = 0; v < fr.size(); ++v) for (int u = 0; u < uni; ++u) {
            const double spreadU = uni > 1 ? (u - (uni - 1) / 2.0) / ((uni - 1) / 2.0) : 0.0, f = fr[v] * (1 + det * spreadU * clean), pan = 0.5 + 0.45 * spreadU * (v % 2 ? 1 : -1);
            double ph = rnd(), ph2 = rnd(), pm = 0, pc = 0; const double vib = 4.5 + rnd(), dr = rnd() * 6.28;
            for (size_t i = 0; i < N; ++i) { const double t = i / sr, x = t / T; double y;
                switch (wave) {
                    case 1: y = blepPulse(ph, f, sr, 0.5 + 0.38 * std::sin(2 * M_PI * lfoHz * 1.7 * t + dr)); break;                              // PWM
                    case 2: ph2 += 2 * M_PI * f / sr; y = std::sin(ph2) + 0.12 * std::sin(3 * ph2); break;                                         // clean
                    case 3: y = blepSaw(ph, f * (1 + 0.0035 * std::sin(2 * M_PI * vib * t + dr)), sr); break;                                    // strings
                    case 5: { pm += 2 * M_PI * f * 3.0 / sr; pc += 2 * M_PI * f / sr; y = std::sin(pc + (0.6 + 1.6 * std::exp(-t / 0.6)) * std::sin(pm));   // glass FM
                        if (pc > 2 * M_PI * 64) pc -= 2 * M_PI * 64; if (pm > 2 * M_PI * 64) pm -= 2 * M_PI * 64; break; }
                    case 6: y = blepPulse(ph, f, sr, 0.5); break;                                                                                    // hollow
                    case 7: { ph2 += 2 * M_PI * f / sr; if (ph2 > 2 * M_PI * 64) ph2 -= 2 * M_PI * 64; y = std::sin(ph2) + 0.7 * std::sin(2 * ph2) + 0.45 * std::sin(3 * ph2) + 0.3 * std::sin(4 * ph2) + 0.15 * std::sin(6 * ph2); break; }   // organ
                    case 9: { const double m = 0.5 - 0.5 * std::cos(2 * M_PI * x * 1.5 + dr); double a = ph; const double sw = blepSaw(a, f, sr); ph = a; ph2 += 2 * M_PI * f / sr; if (ph2 > 2 * M_PI * 64) ph2 -= 2 * M_PI * 64;
                        y = (1 - m) * sw + m * std::sin(ph2); break; }                                                                                   // morph saw <-> sine
                    case 10: ph2 += 2 * M_PI * f * (1 + 0.004 * std::sin(2 * M_PI * 0.13 * t + dr)) / sr; if (ph2 > 2 * M_PI * 64) ph2 -= 2 * M_PI * 64; y = std::sin(ph2); break;   // dream
                    default: y = blepSaw(ph, f, sr); break; }
                l[i] += y * (1 - pan); r[i] += y * pan; } }
        TS fl, fr2, vl[3], vr[3]; double nz = 0;
        for (size_t i = 0; i < N; ++i) { const double t = i / sr, x = t / T, lf = std::sin(2 * M_PI * lfoHz * t), sw = std::clamp(x / std::max(1e-4, atk), 0.0, 1.0);
            double fc = cut * dark * (1 + move * lf) * (0.5 + 0.5 * sw) * (wave == 11 ? 0.35 + 0.65 * (0.5 - 0.5 * std::cos(2 * M_PI * t / (bar * 2))) : 1.0);
            double a = l[i], b = r[i];
            if (wave == 4) { static const double F[3][2] = { { 700, 1150 }, { 450, 800 }, { 2600, 2900 } }; const double m = 0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * 1.5));   // choir: a -> o
                double oa = 0, ob = 0; for (int k = 0; k < 3; ++k) { const double ff = F[k][0] + (F[k][1] - F[k][0]) * m; oa += vl[k].bp(a, ff, 8, sr) / (k + 1); ob += vr[k].bp(b, ff * 1.01, 8, sr) / (k + 1); } a = oa * 2.5; b = ob * 2.5; }
            if (wave == 6) { a = vl[0].bp(a, fc * 0.5, 1.2, sr) * 1.8; b = vr[0].bp(b, fc * 0.5, 1.2, sr) * 1.8; }
            const double q = wave == 11 ? 2.8 : 0.8;
            a = fl.lp(a, fc, q, sr); b = fr2.lp(b, fc * 1.02, q, sr);
            if (wave == 12) { nz += 0.3 * (noise() - nz); const double sp = std::sin(2 * M_PI * fr.back() * 2 * t) * 0.08 * (0.5 + 0.5 * std::sin(2 * M_PI * 0.9 * t)); a += sp; b += sp * 0.9; }   // shimmer an octave up
            const double e = (0.5 - 0.5 * std::cos(M_PI * sw)) * std::clamp((1 - x) / 0.15, 0.0, 1.0);
            L[i] = a * e; R[i] = b * e; }
        monoSafe(); reverbAmt = 0.35 + 0.2 * (c == 7); delayFb = 0.15 + 0.15 * ps(); }
    void pdSaw() { padBuild(0, 2200, 0.25, 0.25); }
    void pdPwm() { padBuild(1, 2600, 0.2, 0.2); }
    void pdClean() { padBuild(2, 6000, 0.1, 0.3); }
    void pdString() { padBuild(3, 3500, 0.15, 0.35); }
    void pdChoir() { padBuild(4, 5000, 0.1, 0.35); }
    void pdGlass() { padBuild(5, 7000, 0.1, 0.05); }
    void pdHollow() { padBuild(6, 3000, 0.25, 0.2); }
    void pdOrgan() { padBuild(7, 4500, 0.05, 0.08); }
    void pdBreath() { padBuild(8, 8000, 0.1, 0.3); }
    void pdMorph() { padBuild(9, 3000, 0.2, 0.25); }
    void pdDream() { padBuild(10, 5000, 0.1, 0.4); }
    void pdGoaSweep() { padBuild(11, 3200, 0.15, 0.15); }
    void pdShimmer() { padBuild(12, 5200, 0.2, 0.3); }
    void pdDark() { padBuild(13, 700, 0.3, 0.3); }

    // --- Background Atmos: quiet, wide, slow
    std::vector<double> airN(double fc, double q, double gustHz, double depth, double ph0) { std::vector<double> s(N); TS f; double pk = 0;
        for (size_t i = 0; i < N; ++i) { const double t = i / sr, g = 1 - depth * (0.5 + 0.5 * std::sin(2 * M_PI * gustHz * t + ph0)); pk += 0.2 * (noise() - pk);
            s[i] = f.bp(pk, fc * (0.7 + 0.6 * g), q, sr) * g * swell((double) i / N, 0.12, 0.12); } return s; }
    void abSpaceDrift() { stereoInit(); L = airN(900 * om_(), 0.7, 0.07, 0.6, 0); R = airN(1100 * om_(), 0.7, 0.06, 0.6, 2);
        for (int k = 0; k < howMany(0.6, 0.6); ++k) panAdd(fmHit(note(rndi(0, 9), 5), 2.0, 1.2, 0.6, 0.3), startIn(2.0), rnd(), 0.08); reverbAmt = 0.55; delayFb = 0.45; }
    void abMountainWind() { stereoInit(); L = airN(700 * om_(), 1.5, 0.11, 0.8, 0); R = airN(760 * om_(), 1.5, 0.09, 0.8, 1.3);
        TS w; for (size_t i = 0; i < N; ++i) { const double t = i / sr, wh = w.bp(noise(), note(4, 5) * (1 + 0.04 * std::sin(2 * M_PI * 0.2 * t)), 60, sr) * 0.4 * (0.5 + 0.5 * std::sin(2 * M_PI * 0.07 * t)); L[i] += wh; R[i] += wh * 0.8; }   // a whistle in the wind
        reverbAmt = 0.45; delayFb = 0.1; }
    void abDeepHum() { stereoInit(); const double f = note(0, 2);   // a low drone - no sub sine, it sits on top of your bass
        for (int ch = 0; ch < 2; ++ch) { auto& o = ch ? R : L; double a = rnd(), b = rnd(); TS lp; for (size_t i = 0; i < N; ++i) { const double t = i / sr;
                const double y = blepSaw(a, f * (1 + 0.003 * ch), sr) + blepSaw(b, f * 2.003 * (1 - 0.002 * ch), sr) * 0.6;
                o[i] = lp.lp(y, 280 + 180 * (0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * 3) + ch)), 0.9, sr) * swell((double) i / N, 0.2, 0.2); } }
        reverbAmt = 0.4; delayFb = 0.1; }
    void abCosmicDust() { stereoInit(); for (int k = 0; k < (int) (total() * (14 + 16 * ps())); ++k) { auto g = chirp(note(rndi(5, 14), 5), note(rndi(5, 14), 5), 0.08 + 0.12 * rnd(), 0.05);
            panAdd(g, startIn(0.3), rnd(), 0.06 + 0.06 * rnd()); }
        auto bed = airN(6000, 0.6, 0.05, 0.5, 0); for (size_t i = 0; i < N; ++i) { L[i] += 0.15 * bed[i]; R[i] += 0.15 * bed[i]; } reverbAmt = 0.6; delayFb = 0.4; }
    void abCaveAir() { stereoInit(); L = airN(250 * om_(), 1.2, 0.05, 0.5, 0); R = airN(270 * om_(), 1.2, 0.04, 0.5, 2);
        for (int k = 0; k < howMany(2, 2); ++k) { const double f = 900 + 1400 * rnd(); panAdd(chirp(f, f * 1.8, 0.05, 0.03), startIn(0.2), rnd(), 0.25); }   // drips
        reverbAmt = 0.6; delayFb = 0.3; }
    void abChoirHaze() { padBuild(4, 1500, 0.1, 0.4); for (size_t i = 0; i < N; ++i) { L[i] *= 0.6; R[i] *= 0.6; } reverbAmt = 0.6; delayFb = 0.3; }
    void abRadioGhosts() { stereoInit(); L = airN(2500 * std::sqrt(om_()), 0.5, 0.3, 0.7, 0); R = airN(2200 * std::sqrt(om_()), 0.5, 0.27, 0.7, 1);
        for (size_t i = 0; i < N; ++i) { L[i] *= 0.35; R[i] *= 0.35; }
        for (int k = 0; k < howMany(0.5, 0.5); ++k) { const double f0 = (600 + 2000 * rnd()) * om_(); panAdd(chirp(f0, f0 * (0.5 + rnd()), 1.2, 0.8), startIn(1.2), rnd(), 0.15); }   // tuning whistles
        reverbAmt = 0.45; delayFb = 0.35; }
    void abAlienPlanet() { stereoInit(); for (int ch = 0; ch < 2; ++ch) { auto& o = ch ? R : L; double pc = 0, pm = 0, w = 0; for (size_t i = 0; i < N; ++i) { const double t = i / sr;
                w += 0.00002 * (noise() - w * 0.01); const double f = note(0, 4) * (1 + 0.3 * std::sin(2 * M_PI * 0.05 * t + ch + w));
                pm += 2 * M_PI * f * 1.5 / sr; pc += 2 * M_PI * f / sr; if (pc > 2 * M_PI * 64) pc -= 2 * M_PI * 64; if (pm > 2 * M_PI * 64) pm -= 2 * M_PI * 64;
                o[i] = std::sin(pc + (1 + 2 * (0.5 + 0.5 * std::sin(2 * M_PI * 0.11 * t))) * std::sin(pm)) * 0.3 * swell((double) i / N, 0.2, 0.2); } }
        reverbAmt = 0.55; delayFb = 0.45; }
    void abFarOcean() { stereoInit(); const double per = bar * (1.5 + rnd()); for (int ch = 0; ch < 2; ++ch) { auto& o = ch ? R : L; TS f; double pk = 0;
            for (size_t i = 0; i < N; ++i) { const double t = i / sr, w = std::pow(0.5 - 0.5 * std::cos(2 * M_PI * t / per + ch * 0.8), 2); pk += 0.1 * (noise() - pk);
                o[i] = f.lp(pk, 300 + 900 * w, 0.7, sr) * (0.15 + w) * swell((double) i / N, 0.1, 0.1); } }
        reverbAmt = 0.5; delayFb = 0.1; }
    void abTempleAir() { stereoInit(); auto bed = airN(500, 0.8, 0.05, 0.4, 0); for (size_t i = 0; i < N; ++i) { L[i] = 0.4 * bed[i]; R[i] = 0.4 * bed[i]; }
        for (int k = 0; k < howMany(0.7, 0.5); ++k) panAdd(modal(note(rndi(0, 7), 4), 4.0, { { 1, 2.5, 1 }, { 2.76, 1.2, 0.4 }, { 5.4, 0.6, 0.2 } }, 0.001), startIn(3), rnd(), 0.2);   // far bells
        reverbAmt = 0.6; delayFb = 0.35; }
    void abDesertNight() { stereoInit(); L = airN(600, 1.0, 0.08, 0.6, 0); R = airN(650, 1.0, 0.07, 0.6, 1.5); for (size_t i = 0; i < N; ++i) { L[i] *= 0.6; R[i] *= 0.6; }
        const double cf = 4200 + 800 * rnd(); for (double t = 0; t < total() - 0.3; t += 0.45 + 0.4 * rnd()) { std::vector<double> c(at(0.12)); for (size_t i = 0; i < c.size(); ++i) { const double tt = i / sr;   // far crickets
                c[i] = std::sin(2 * M_PI * cf * tt) * (std::fmod(tt, 0.02) < 0.01 ? 1.0 : 0.0) * std::sin(M_PI * tt / 0.12); } panAdd(c, t, rnd(), 0.05); }
        reverbAmt = 0.45; delayFb = 0.2; }
    void abTensionBed() { stereoInit(); const double f = note(0, 3); for (int ch = 0; ch < 2; ++ch) { auto& o = ch ? R : L; double ph[4]; for (auto& v : ph) v = rnd(); TS lp;
            for (size_t i = 0; i < N; ++i) { const double x = (double) i / N; double y = 0; for (int k = 0; k < 4; ++k) y += blepSaw(ph[k], f * std::pow(2.0, (k * 1.0 + 0.07 * ch) / 12.0), sr);   // a close cluster
                o[i] = lp.lp(y * 0.3, 200 + 2200 * x * x, 1.2, sr) * swell(x, 0.5, 0.1); } }
        reverbAmt = 0.5; delayFb = 0.2; }
    void abGrainCloud() { stereoInit(); const int n = (int) (total() * (30 + 30 * ps())); const auto fr = chordHz();
        for (int k = 0; k < n; ++k) { const double d = 0.06 + 0.25 * rnd(), f = fr[(size_t) rndi(0, (int) fr.size() - 1)] * (rnd() < 0.3 ? 2 : 1); std::vector<double> g(at(d)); double ph = 0;
            for (size_t i = 0; i < g.size(); ++i) { ph += 2 * M_PI * f / sr; g[i] = std::sin(ph) * std::pow(std::sin(M_PI * i / g.size()), 2); } panAdd(g, startIn(d), rnd(), 0.06); }
        for (size_t i = 0; i < N; ++i) { const double w = swell((double) i / N, 0.15, 0.15); L[i] *= w; R[i] *= w; } reverbAmt = 0.55; delayFb = 0.35; }
    void abPsySwirl() { stereoInit(); for (int ch = 0; ch < 2; ++ch) { auto& o = ch ? R : L; std::vector<double> d(4096, 0.0); size_t w = 0; double pk = 0;   // noise through a slow flanger
            for (size_t i = 0; i < N; ++i) { const double t = i / sr; pk += 0.15 * (noise() - pk); const double lag = (0.0015 + 0.004 * (0.5 + 0.5 * std::sin(2 * M_PI * 0.12 * t + ch * 1.6))) * sr;
                d[w] = pk; const double rdp = (double) w - lag + 4096; const size_t a = (size_t) rdp % 4096; const double fr2 = rdp - std::floor(rdp), y = d[a] * (1 - fr2) + d[(a + 1) % 4096] * fr2;
                w = (w + 1) % 4096; o[i] = (pk + 0.9 * y) * 0.4 * swell((double) i / N, 0.15, 0.15); } }
        reverbAmt = 0.45; delayFb = 0.3; }

    // --- more of what the engine does best: risers, zaps, ear candy
    void xrWashRiser() { stereoInit(); TS a, b, c2, d; for (size_t i = 0; i < N; ++i) { const double x = rx(i), fc = 300 * std::pow(30.0, x) * std::sqrt(om_()), nl = noise(), nr = noise(), g = 0.03 + std::pow(x, 2.0), w = 0.2 + 0.8 * x;
            const double l = a.hp(b.bp(nl, fc, 1.2, sr), fc * 0.3, 0.7, sr), r = c2.hp(d.bp(nr, fc * 1.03, 1.2, sr), fc * 0.3, 0.7, sr);
            L[i] = (l * (1 + w) + r * (1 - w)) * 0.5 * g; R[i] = (r * (1 + w) + l * (1 - w)) * 0.5 * g; } reverbAmt = 0.3; delayFb = 0.2; }
    void xrSupersawRiser() { stereoInit(); const auto fr = std::vector<double> { note(0, 4), note(4, 4), note(7, 4) }; std::vector<double> ph(15); for (auto& v : ph) v = rnd(); TS fl, frr;
        for (size_t i = 0; i < N; ++i) { const double x = rx(i), up = std::pow(2.0, 12 * std::pow(x, 1.6) / 12.0); double l = 0, r = 0;
            for (int k = 0; k < 15; ++k) { const double y = blepSaw(ph[(size_t) k], fr[(size_t) (k % 3)] * up * (1 + 0.012 * (k / 3 - 2)), sr); (k % 2 ? r : l) += y; }
            const double fc = 400 + 9000 * x * x; L[i] = fl.lp(l, fc, 1.0, sr) * 0.25 * (0.05 + x * x); R[i] = frr.lp(r, fc, 1.0, sr) * 0.25 * (0.05 + x * x); }
        reverbAmt = 0.3; delayFb = 0.2; }
    void xrShepardRiser() { stereoInit(); const double base = note(0, 2), cyc = std::max(bar * 2, total() / 2); std::vector<double> ph(7, 0.0);   // Shepard: octaves that rise forever
        for (size_t i = 0; i < N; ++i) { const double t = i / sr, x = rx(i), sh = std::fmod(t / cyc, 1.0); double y = 0;
            for (int k = 0; k < 7; ++k) { const double pos = (k + sh) / 7.0, f = base * std::pow(2.0, k + sh), a = std::exp(-std::pow((pos - 0.5) / 0.2, 2)); ph[(size_t) k] += 2 * M_PI * f / sr; if (ph[(size_t) k] > 2 * M_PI * 64) ph[(size_t) k] -= 2 * M_PI * 64; y += a * std::sin(ph[(size_t) k]); }
            const double g = 0.15 + 0.85 * x; L[i] = y * g * 0.4; R[i] = y * g * 0.4; } reverbAmt = 0.35; delayFb = 0.25; }
    void xrSnareBuild() { stereoInit(); const double f = (190 + 40 * rnd()) * om_(), T = total(); double t = 0;   // quarters, eighths, sixteenths, 32nds - up to the drop
        while (t < T - 0.01) { const double x = t / T, step = x < 0.5 ? beat : x < 0.75 ? beat / 2 : x < 0.875 ? s16 : s16 / 2; auto s = snare(f * (1 + 0.25 * x), 0.04, 0.09, 1800 + 3000 * x, 0.4, 0.3);
            panAdd(s, t, 0.5 + 0.3 * std::sin(t * 5), 0.25 + 0.75 * x); t += step; }
        reverbAmt = 0.25; delayFb = 0.15; }
    void xzFmZap() { const double f0 = note(rndi(9, 13), 6), f1 = note(0, 2); std::vector<double> s(at(0.25)); double pc = 0, pm = 0;
        for (size_t i = 0; i < s.size(); ++i) { const double t = i / sr, f = f0 * std::pow(f1 / f0, std::min(1.0, t / 0.12)); pc += 2 * M_PI * f / sr; pm += 2 * M_PI * f * 1.5 / sr;
            s[i] = std::sin(pc + 4 * std::exp(-t / 0.05) * std::sin(pm)) * std::exp(-t / 0.08); }
        fade(s, at(0.0005), at(0.02)); add(mono, 0, s); delayFb = 0.35 + 0.3 * ps(); reverbAmt = 0.15; }
    void xzLaserDown() { std::vector<double> s(at(0.4)); double ph = 0; TS rz; const double f0 = note(rndi(10, 14), 6) * 1.5, f1 = note(0, 2) * 0.7;
        for (size_t i = 0; i < s.size(); ++i) { const double t = i / sr, f = f0 * std::pow(f1 / f0, std::min(1.0, t / 0.3)); const double y = blepPulse(ph, f, sr, 0.3);
            s[i] = rz.lp(y, f * 3, 4, sr) * std::exp(-t / 0.15); }
        fade(s, at(0.0005), at(0.02)); add(mono, 0, s, 0.8); delayFb = 0.3 + 0.3 * ps(); reverbAmt = 0.15; }
    void xzStereoPew() { stereoInit(); const double f0 = note(rndi(9, 12), 6);
        panAdd(chirp(f0, f0 * 0.12, 0.12, 0.06), 0, 0.1, 0.9); panAdd(chirp(f0 * 1.19, f0 * 0.15, 0.12, 0.06), s16, 0.9, 0.7); panAdd(chirp(f0 * 1.5, f0 * 0.2, 0.1, 0.05), s16 * 2, 0.4, 0.5);
        delayFb = 0.25; reverbAmt = 0.15; }
    void xzBitZap() { std::vector<double> s(at(0.3)); double ph = 0, hold = 0; int cnt = 0; const double f0 = note(rndi(9, 12), 6), f1 = note(0, 2);   // crushed: few bits, low sample rate
        for (size_t i = 0; i < s.size(); ++i) { const double t = i / sr, f = f0 * std::pow(f1 / f0, std::min(1.0, t / 0.2)); ph += f / sr; ph -= std::floor(ph);
            if (--cnt <= 0) { cnt = 6 + (int) (10 * t / 0.3); hold = std::round((ph < 0.5 ? 1.0 : -1.0) * std::exp(-t / 0.12) * 4) / 4; } s[i] = hold; }
        fade(s, at(0.0005), at(0.02)); add(mono, 0, s, 0.6); delayFb = 0.35 + 0.3 * ps(); reverbAmt = 0.1; }
    void xeRubberBlips() { stereoInit(); grid(s16, 0.35 + 0.2 * ps(), [&](int k, double t) { (void) k; const double f = note(rndi(0, 7), 4); auto s = chirp(f * 0.5, f * 1.3, 0.09, 0.05);
            for (size_t i = 0; i < s.size(); ++i) s[i] = std::tanh(2.5 * s[i]); panAdd(s, t, rnd(), 0.55); }); reverbAmt = 0.2; delayFb = 0.35; }
    void xeGlitchChirps() { stereoInit(); grid(s16 / 2, 0.3 + 0.2 * ps(), [&](int k, double t) { (void) k; panAdd(fmHit(note(rndi(5, 12), 5), 0.5 + 3 * rnd(), 3 + 3 * rnd(), 0.04, 0.02), t, rnd(), 0.5); });
        reverbAmt = 0.12; delayFb = 0.35; }
    void xeDroplets() { stereoInit(); grid(s16, 0.3 + 0.2 * ps(), [&](int k, double t) { (void) k; const double f = note(rndi(3, 11), 5); panAdd(chirp(f * 0.7, f * 1.6, 0.06, 0.04), t, rnd(), 0.5); });
        reverbAmt = 0.35; delayFb = 0.3; }
    void xeBloops2() { stereoInit(); grid(s16, 0.45, [&](int k, double t) { (void) k; const double f = note(rndi(0, 7), 3); std::vector<double> s(at(0.14)); double ph = rnd(); TS lp;
            for (size_t i = 0; i < s.size(); ++i) { const double tt = i / sr; s[i] = lp.lp(blepPulse(ph, f, sr, 0.5), f * (2 + 18 * std::exp(-tt / 0.03)), 5, sr) * std::exp(-tt / 0.06); }
            fade(s, at(0.0005), at(0.01)); panAdd(s, t, 0.3 + 0.4 * rnd(), 0.6); }); reverbAmt = 0.15; delayFb = 0.35; }

    void v217(int f) {
        switch (f) {
            case HhClosed808: hhClosed808(); break; case HhClosedTight: hhClosedTight(); break; case HhClosedPsy: hhClosedPsy(); break; case HhOpen808: hhOpen808(); break;
            case HhOpenNoise: hhOpenNoise(); break; case HhOpenSizzle: hhOpenSizzle(); break; case HhRolls: hhRolls(); break; case HhPedal: hhPedal(); break;
            case HhRide: hhRide(); break; case HhGroove: hhGroove(); break;
            case ShShaker16: shShaker16(); break; case ShEgg: shEgg(); break; case ShSwing: shSwing(); break; case ShMaraca: shMaraca(); break; case ShCabasa: shCabasa(); break;
            case ShTambourine: shTambourine(); break; case ShCaxixi: shCaxixi(); break; case ShTriplets: shTriplets(); break; case ShPingPong: shPingPong(); break;
            case ClClap808: clClap808(); break; case ClClapTight: clClapTight(); break; case ClClapBig: clClapBig(); break; case ClSnap: clSnap(); break; case ClSnarePsy: clSnarePsy(); break;
            case ClSnareTight: clSnareTight(); break; case ClRimshot: clRimshot(); break; case ClClapStack: clClapStack(); break; case ClSnareFill: clSnareFill(); break; case ClClapFlam: clClapFlam(); break;
            case P2Cajon: p2Cajon(); break; case P2Bongos: p2Bongos(); break; case P2Congas: p2Congas(); break; case P2TomsPsy: p2TomsPsy(); break; case P2Cowbell: p2Cowbell(); break;
            case P2Claves: p2Claves(); break; case P2WoodTuned: p2WoodTuned(); break; case P2StickClicks: p2StickClicks(); break; case P2Timbale: p2Timbale(); break; case P2MetalFM: p2MetalFM(); break;
            case P2ZapPerc: p2ZapPerc(); break; case P2FloorToms: p2FloorToms(); break; case P2Clicks: p2Clicks(); break; case P2Triangle: p2Triangle(); break; case P2Agogo: p2Agogo(); break;
            case PdSaw: pdSaw(); break; case PdPwm: pdPwm(); break; case PdClean: pdClean(); break; case PdString: pdString(); break; case PdChoir: pdChoir(); break; case PdGlass: pdGlass(); break;
            case PdHollow: pdHollow(); break; case PdOrgan: pdOrgan(); break; case PdBreath: pdBreath(); break; case PdMorph: pdMorph(); break; case PdDream: pdDream(); break;
            case PdGoaSweep: pdGoaSweep(); break; case PdShimmer: pdShimmer(); break; case PdDark: pdDark(); break;
            case AbSpaceDrift: abSpaceDrift(); break; case AbMountainWind: abMountainWind(); break; case AbDeepHum: abDeepHum(); break; case AbCosmicDust: abCosmicDust(); break;
            case AbCaveAir: abCaveAir(); break; case AbChoirHaze: abChoirHaze(); break; case AbRadioGhosts: abRadioGhosts(); break; case AbAlienPlanet: abAlienPlanet(); break;
            case AbFarOcean: abFarOcean(); break; case AbTempleAir: abTempleAir(); break; case AbDesertNight: abDesertNight(); break; case AbTensionBed: abTensionBed(); break;
            case AbGrainCloud: abGrainCloud(); break; case AbPsySwirl: abPsySwirl(); break;
            case XrWashRiser: xrWashRiser(); break; case XrSupersawRiser: xrSupersawRiser(); break; case XrShepardRiser: xrShepardRiser(); break; case XrSnareBuild: xrSnareBuild(); break;
            case XzFmZap: xzFmZap(); break; case XzLaserDown: xzLaserDown(); break; case XzStereoPew: xzStereoPew(); break; case XzBitZap: xzBitZap(); break;
            case XeRubberBlips: xeRubberBlips(); break; case XeGlitchChirps: xeGlitchChirps(); break; case XeDroplets: xeDroplets(); break; case XeBloops2: xeBloops2(); break;
            default: break; } }
