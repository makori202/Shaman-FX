#pragma once
// 2.18 envelope curves, shared by the engine (amp + filter envelopes) and the GUI graphs, so what you see is what you hear.
// c = -1..1. Attack: 0 = linear, + = fast start (punchy), - = slow swell. Decay / release: 0 = the classic exponential,
// + = a sharper, faster drop (snappy psy bass), - = holds high, then falls (round, soft). |c| < 0.001 keeps the old exact math.
#include <cmath>
#include <algorithm>
namespace shamanfx {
struct EnvCurve {
    static bool flat(double c) { return std::fabs(c) < 1e-3; }
    static double rise(double x, double c) { x = std::clamp(x, 0.0, 1.0); if (flat(c)) return x; return c > 0 ? 1 - std::pow(1 - x, 1 + 4 * c) : std::pow(x, 1 - 4 * c); }
    static double kOf(double c, double k0) { return c >= 0 ? k0 * (1 + 3 * c) : k0 + (k0 + 6) * c; }
    // 1 -> 0 over x = 0..1 (k0: 4.6 decay, 6.9 release - the classic curves)
    static double fall(double x, double c, double k0) { x = std::clamp(x, 0.0, 1.0); const double k = kOf(c, k0);
        if (std::fabs(k) < 1e-4) return 1 - x; return (std::exp(-k * x) - std::exp(-k)) / (1 - std::exp(-k)); }
    // the classic (c = 0) shapes, as the engine always ran them: exponential towards the target, 1% left after "decay", 0.1% after "release"
    static double classicDecay(double x) { return std::exp(-4.6 * std::max(0.0, x)); }
    static double classicRelease(double x) { return std::exp(-6.9 * std::max(0.0, x)); }
};
}
