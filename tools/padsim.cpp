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
    if (argc > 1 && String(argv[1]) == "export") {          // LENGTH stays when browsing + exported WAV length / ACID chunk
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        p.selectPreset(find("Bubbles Gentle")); set("length", 4); p.selectPreset(find("Sitar Deep"));
        auto f = p.renderToWavFile(); WavAudioFormat wav; std::unique_ptr<AudioFormatReader> r(wav.createReaderFor(f.createInputStream().release(), true));
        double bpm = p.currentSound().bpm, bars = r->lengthInSamples / r->sampleRate * bpm / 240.0;
        printf("file %s\n  %.2f s = %.2f bars at %.1f BPM; ACID beats=%s tempo=%s\n", f.getFileName().toRawUTF8(), r->lengthInSamples / r->sampleRate, bars, bpm,
               r->metadataValues[WavAudioFormat::acidBeats].toRawUTF8(), r->metadataValues[WavAudioFormat::acidTempo].toRawUTF8());
        p.selectPreset(find("Noise Riser 8 Bars"));
        printf("after selecting a riser (%s): length = %d bars\n", "Noise Riser 8 Bars", p.currentSound().lengthBars);
        return 0; }
    if (argc > 1 && String(argv[1]) == "keyraw") { for (int k : { 0, 5, 6, 7, 11 }) { if (auto* q = p.apvts.getParameter("key")) q->setValueNotifyingHost(q->convertTo0to1((float) k));
            printf("set %d -> raw %.9f -> (int) %d, sound key %d (%s)\n", k, p.apvts.getRawParameterValue("key")->load(), (int) p.apvts.getRawParameterValue("key")->load(), p.currentSound().key, ShamanFXProcessor::keyName(p.currentSound().key).toRawUTF8()); }
        printf("default raw before any set: see first line\n"); return 0; }
    if (argc > 1 && String(argv[1]) == "keys") {            // DRAG MIDI + PLAY BY KEYS
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        printf("default key raw %.6f\n", p.apvts.getRawParameterValue("key")->load()); p.selectPreset(find(argc > 2 ? argv[2] : "Kalimba Deep")); set("key", 6); printf("after set: sound key %d root midi %d\n", p.currentSound().key, p.rootMidi());
        for (int t = 0; t < 200; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(50)); if (!p.rendering.load() && p.hasNotes.load()) break; }
        auto f = p.exportMidi(); MidiFile mf; FileInputStream in(f); mf.readFrom(in); mf.convertTimestampTicksToSeconds();
        int on = 0; double last = 0; for (int tr = 0; tr < mf.getNumTracks(); ++tr) for (auto* ev : *mf.getTrack(tr)) if (ev->message.isNoteOn()) { ++on; last = ev->message.getTimeStamp(); }
        printf("MIDI %s: %d notes, last note at %.2f s, hasPattern=%d\n", f.getFileName().toRawUTF8(), on, last, (int) p.hasPattern.load());
        set("playkeys", 1); p.stopAll(); runFor(1.0, nullptr);
        auto pitchOf = [&](int note) { std::vector<float> rec; auto c0 = p.activeCounts(); midi.addEvent(MidiMessage::noteOn(1, note, (uint8) 100), 0); runFor(bs / sr, &rec); midi.clear(); runFor(0.9, &rec); auto c1 = p.activeCounts(); printf("  voices before %d/%d after %d/%d (main/hit)\n", c0.first, c0.second, c1.first, c1.second); midi.clear();
            midi.addEvent(MidiMessage::noteOff(1, note), 0); runFor(bs / sr, nullptr); midi.clear(); runFor(0.5, nullptr);
            { File f("/tmp/keys_" + String(note) + ".raw"); f.deleteFile(); FileOutputStream o(f); o.write(rec.data(), rec.size() * sizeof(float)); }
            size_t a = 1500, n = 16384; double best = 0, bf = 0;                // strongest spectral peak 60 Hz - 2.5 kHz (Goertzel scan, 0.5 Hz steps)
            for (double fq = 60; fq < 2500; fq += 0.5) { double w = 2 * std::cos(2 * MathConstants<double>::pi * fq / sr), s1 = 0, s2 = 0;
                for (size_t i = 0; i < n && a + i < rec.size(); ++i) { double s0 = rec[a + i] * (0.5 - 0.5 * std::cos(2 * MathConstants<double>::pi * i / n)) + w * s1 - s2; s2 = s1; s1 = s0; }
                double m = s1 * s1 + s2 * s2 - w * s1 * s2; if (m > best) { best = m; bf = fq; } }
            double pk = 0; for (auto v : rec) pk = std::max(pk, (double) std::abs(v)); return std::make_pair(bf, pk); };
        { auto hb = p.hitCopy(); std::vector<float> x(hb->L.begin(), hb->L.end()); x.resize(std::max<size_t>(x.size(), 20000)); size_t n = std::min<size_t>(16384, hb->size()); double best = 0, bf = 0;
          for (double fq = 60; fq < 2500; fq += 0.25) { double w = 2 * std::cos(2 * MathConstants<double>::pi * fq / sr), s1 = 0, s2 = 0; for (size_t i = 0; i < n; ++i) { double s0 = x[i] * (0.5 - 0.5 * std::cos(2 * MathConstants<double>::pi * i / n)) + w * s1 - s2; s2 = s1; s1 = s0; }
            double m = s1 * s1 + s2 * s2 - w * s1 * s2; if (m > best) { best = m; bf = fq; } }
          { File f("/tmp/hitbuf.raw"); f.deleteFile(); FileOutputStream o(f); o.write(hb->L.data(), hb->size() * sizeof(float)); }
          printf("hitBuf: %zu samples (%.2f s) at sampleRateA %.0f, peak %.2f Hz\n", hb->size(), hb->size() / sr, sr, bf); }
        auto a = pitchOf(p.rootMidi()), b = pitchOf(p.rootMidi() + 7);
        printf("PLAY BY KEYS: root %.1f Hz (peak %.2f), +7 semitones %.1f Hz -> interval %.2f semitones (root vs F#: %.2f)\n", a.first, a.second, b.first, 12 * std::log2(b.first / a.first), 12 * std::log2(a.first / (440.0 * std::pow(2.0, (p.rootMidi() - 69) / 12.0))));
        return 0; }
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
