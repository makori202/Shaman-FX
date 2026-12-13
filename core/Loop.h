// SHAMAN FX v2.8 - LOOP: render a sound as a seamless loop of exactly N bars.
// A normal render swells in at the start and fades out at the end (that is the design of a one-shot). For a loop we render longer,
// take N bars from the steady middle (starting on a bar line, so patterns stay on the grid), and fold what rings past the loop end
// (reverb, delay, the next notes) back over the start with an equal-power crossfade. The last sample flows straight into the first.
#pragma once
#include "PsyGen.h"
#include <algorithm>

namespace shamanfx {

inline Stereo renderLoop(Gen& g, SoundParams sp, double* startSec = nullptr) {   // startSec: where in the long render the loop begins
    const int bars = std::max(1, sp.lengthBars);
    const int pre = std::max(1, bars / 2);                     // skip the intro: start 1 bar (or half the loop) into the sound
    const double barSec = 240.0 / sp.bpm;
    sp.lengthBars = pre + bars + 1;                            // + 1 bar: what rings past the loop end, to fold back over the start
    Stereo r = g.render(sp);
    const double sr = (double) r.size() / (sp.lengthBars * barSec);
    const size_t S = (size_t) std::llround(pre * barSec * sr), L = (size_t) std::llround(bars * barSec * sr);
    const size_t X = std::min<size_t>(L / 4, (size_t) (std::min(1.0, 0.5 * bars) * barSec * sr));   // crossfade: up to 1 bar
    if (startSec) *startSec = (double) S / sr;
    Stereo o; o.L.resize(L); o.R.resize(L);
    for (size_t i = 0; i < L; ++i) {
        float l = r.L[S + i], rr = r.R[S + i];
        if (i < X) {                                           // the start = itself fading in + the loop's own tail fading out
            const double w = (double) i / (double) X, gi = std::sin(0.5 * M_PI * w), go = std::cos(0.5 * M_PI * w);
            const size_t t = S + L + i; const float tl = t < r.size() ? r.L[t] : 0.0f, tr = t < r.size() ? r.R[t] : 0.0f;
            l = (float) (l * gi + tl * go); rr = (float) (rr * gi + tr * go); }
        o.L[i] = l; o.R[i] = rr; }
    // continuous sounds (pads, beds, drones) that swell and fade inside the loop: ride the level slowly toward their median, so the loop
    // sits evenly in a track. Per-beat windows, interpolated around the circle (the gain at the end = the gain at the start: the seam stays
    // seamless). Sparse / rhythmic sounds (gaps between events) are left alone - their gaps are the groove.
    {   const size_t Wn = std::max<size_t>(1, (size_t) std::llround(barSec / 4 * sr)), nw = std::max<size_t>(1, L / Wn);
        std::vector<double> env(nw, 0.0);
        for (size_t w = 0; w < nw; ++w) { double e = 0; size_t a = w * L / nw, b = (w + 1) * L / nw; for (size_t i = a; i < b; ++i) e += o.L[i] * o.L[i] + o.R[i] * o.R[i]; env[w] = std::sqrt(e / std::max<size_t>(1, b - a)); }
        std::vector<double> srt = env; std::sort(srt.begin(), srt.end()); const double med = srt[srt.size() / 2];
        if (nw >= 4 && med > 1e-5 && srt.front() > 0.1 * med) {
            std::vector<double> gn(nw); for (size_t w = 0; w < nw; ++w) gn[w] = std::pow(std::clamp(med / std::max(1e-9, env[w]), 0.35, 2.8), 0.8);
            for (size_t i = 0; i < L; ++i) { const double pos = (double) i / (double) L * (double) nw - 0.5, fl = std::floor(pos), fr = pos - fl;
                const size_t a = (size_t) (((long long) fl % (long long) nw + (long long) nw) % (long long) nw), b = (a + 1) % nw;
                const double k = gn[a] * (1 - fr) + gn[b] * fr; o.L[i] = (float) (o.L[i] * k); o.R[i] = (float) (o.R[i] * k); } } }
    float pk = 1e-9f; for (size_t i = 0; i < L; ++i) pk = std::max(pk, std::max(std::abs(o.L[i]), std::abs(o.R[i])));
    if (pk > 0.98f) { const float k = 0.98f / pk; for (size_t i = 0; i < L; ++i) { o.L[i] *= k; o.R[i] *= k; } }
    return o;
}

} // namespace shamanfx
