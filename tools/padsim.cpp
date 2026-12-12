// Simulates pad playback through the real processor: a tap and a long hold. Prints how long the tap sounds and how smooth the loop is.
#include "../source/PluginProcessor.h"
#include <thread>
using namespace juce;
int main(int argc, char** argv) {
    ScopedJuceInitialiser_GUI gui; ShamanFXProcessor p; const double sr = 44100; const int bs = 512;
    p.setPlayConfigDetails(0, 2, sr, bs); p.prepareToPlay(sr, bs);
    AudioBuffer<float> buf(2, bs); MidiBuffer midi;
    auto runFor = [&](double sec, std::vector<float>* rec) { int n = (int) (sec * sr / bs); for (int i = 0; i < n; ++i) { buf.clear(); p.processBlock(buf, midi); if (rec) for (int k = 0; k < bs; ++k) rec->push_back(0.5f * (buf.getSample(0, k) + buf.getSample(1, k))); } };
    for (int t = 0; t < 400 && (p.rendering.load() || !p.padReady()); ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(50)); }
    int padIdx = argc > 1 ? atoi(argv[1]) : 0;
    auto report = [&](const char* what, const std::vector<float>& x) {
        int w = (int) (0.25 * sr); std::vector<double> r; for (size_t i = 0; i + w <= x.size(); i += w) { double e = 0; for (int k = 0; k < w; ++k) e += x[i + k] * x[i + k]; r.push_back(std::sqrt(e / w)); }
        double last = 0; for (size_t i = 0; i < r.size(); ++i) if (r[i] > 1e-3) last = (i + 1) * 0.25;
        double worst = 0; for (size_t i = 4; i + 1 < r.size() && (i + 1) * 0.25 < last - 1.6; ++i) { double a = std::max(r[i], 1e-4), b = std::max(r[i + 1], 1e-4); worst = std::max(worst, std::abs(20 * std::log10(b / a))); }
        printf("%s: sounds for %.2f s, worst 250 ms level jump while sounding %.1f dB\n", what, last, worst); };
    { std::vector<float> rec; p.previewPad(padIdx); runFor(0.1, &rec); p.releasePad(padIdx); runFor(12, &rec); report("TAP ", rec); }
    runFor(2, nullptr);
    { std::vector<float> rec; p.previewPad(padIdx); runFor(20, &rec); p.releasePad(padIdx); runFor(4, &rec); report("HOLD 20 s", rec); }
    printf("pad %d = %s\n", padIdx, shamanfx::presets()[(size_t) p.pads[(size_t) padIdx]].name.c_str());
    return 0;
}
