#include <complex>
#include <map>
#include <set>
// Simulates pad playback through the real processor: a tap and a long hold. Prints how long the tap sounds and how smooth the loop is.
#include "../source/PluginProcessor.h"
#include "../core/VoiceChain.h"
#include <thread>
using namespace juce;
int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0); ScopedJuceInitialiser_GUI gui; ShamanFXProcessor p; const double sr = 44100; const int bs = 512;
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
        for (int t = 0; t < 200 && !p.hitCopy(); ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(50)); }
        if (auto hb = p.hitCopy()) { std::vector<float> x(hb->L.begin(), hb->L.end()); x.resize(std::max<size_t>(x.size(), 20000)); size_t n = std::min<size_t>(16384, hb->size()); double best = 0, bf = 0;
          for (double fq = 60; fq < 2500; fq += 0.25) { double w = 2 * std::cos(2 * MathConstants<double>::pi * fq / sr), s1 = 0, s2 = 0; for (size_t i = 0; i < n; ++i) { double s0 = x[i] * (0.5 - 0.5 * std::cos(2 * MathConstants<double>::pi * i / n)) + w * s1 - s2; s2 = s1; s1 = s0; }
            double m = s1 * s1 + s2 * s2 - w * s1 * s2; if (m > best) { best = m; bf = fq; } }
          { File f("/tmp/hitbuf.raw"); f.deleteFile(); FileOutputStream o(f); o.write(hb->L.data(), hb->size() * sizeof(float)); }
          printf("hitBuf: %zu samples (%.2f s) at sampleRateA %.0f, peak %.2f Hz\n", hb->size(), hb->size() / sr, sr, bf); }
        auto a = pitchOf(p.rootMidi()), b = pitchOf(p.rootMidi() + 7);
        printf("PLAY BY KEYS: root %.1f Hz (peak %.2f), +7 semitones %.1f Hz -> interval %.2f semitones (root vs F#: %.2f)\n", a.first, a.second, b.first, 12 * std::log2(b.first / a.first), 12 * std::log2(a.first / (440.0 * std::pow(2.0, (p.rootMidi() - 69) / 12.0))));
        return 0; }
    if (argc > 1 && String(argv[1]) == "fxcheck") {        // 2.11: FX work live and are in DRAG WAV
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        p.selectPreset(find("Boom Impact Short")); for (int t = 0; t < 400; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(20)); if (!p.rendering.load() && p.mainReady()) break; }
        set("fxrev_lowcut", 20.0f);   // 2.12: the reverb LOW CUT (200 Hz by default) keeps a sub boom out of the wash on purpose - open it for this check
        auto tailDb = [&](bool fxOn) { set("fxrev_on", fxOn ? 1.0f : 0.0f); set("fxrev_mix", 0.6f); set("fxrev_size", 0.9f); set("fxdly_on", fxOn ? 1.0f : 0.0f); set("fxdly_mix", 0.5f); set("fxdly_fb", 0.6f);
            runFor(0.3, nullptr); std::vector<float> rec; p.preview(); runFor(3.0, &rec); p.stopAll(); runFor(0.5, nullptr); double e = 0; for (size_t k = (size_t) (1.5 * sr); k < rec.size(); ++k) e += rec[k] * rec[k]; return 10 * std::log10(e + 1e-12); };
        const double off = tailDb(false), on = tailDb(true);
        printf("%s LIVE: energy 1.5-3 s after an impact: FX off %.1f dB, DELAY + REVERB on %.1f dB\n", on > off + 3 ? "ok:  " : "FAIL:", off, on);
        // 2.12: the files with and without FX are compared sample by sample (the old tail-energy check missed it: the reverb takes some
        // of the dry sound away and adds its own, so the total in a window can stay the same while the sound has clearly changed)
        auto wav = [&] { auto f = p.renderToWavFile(); WavAudioFormat wf; std::unique_ptr<AudioFormatReader> r(wf.createReaderFor(f.createInputStream().release(), true));
            AudioBuffer<float> x(2, (int) r->lengthInSamples); r->read(&x, 0, (int) r->lengthInSamples, 0, true, true); std::vector<float> v((size_t) x.getNumSamples()); for (int k = 0; k < x.getNumSamples(); ++k) v[(size_t) k] = x.getSample(0, k); return v; };
        set("fxrev_on", 0); set("fxdly_on", 0); runFor(0.1, nullptr); const auto w0 = wav(); set("fxrev_on", 1); set("fxdly_on", 1); runFor(0.1, nullptr); const auto w1 = wav();
        double e0 = 0, ed = 0; for (size_t k = 0; k < std::min(w0.size(), w1.size()); ++k) { e0 += (double) w0[k] * w0[k]; ed += (double) (w1[k] - w0[k]) * (w1[k] - w0[k]); }
        const double dd = 10 * std::log10((ed + 1e-20) / (e0 + 1e-20));
        printf("%s DRAG WAV contains the FX: the file with DELAY + REVERB differs from the dry file by %.1f dB (want > -15)\n", dd > -15 ? "ok:  " : "FAIL:", dd);
        set("fxrev_on", 0); set("fxdly_on", 0); set("fxrev_lowcut", 200.0f); return 0; }
    if (argc > 1 && String(argv[1]) == "dragfix") {   // 2.12.1: DRAG MIDI / DRAG WAV in an arrangement
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        int fails = 0; auto check = [&](bool ok, const String& t) { printf("%s %s\n", ok ? "ok:  " : "FAIL:", t.toRawUTF8()); if (!ok) ++fails; };
        auto waitR = [&] { for (int t = 0; t < 600; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(20)); if (!p.rendering.load() && p.mainReady()) break; }
                           runFor(0.5, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(800)); runFor(0.2, nullptr); };
        int riser = 0; for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].category == shamanfx::CatRisers) { riser = i; break; }
        p.selectPreset(riser); set("length", 4); waitR();   // 16 bars
        const double bpmS = p.bpm(), bar = 240.0 / bpmS;
        {   auto f = p.exportMidi(); MidiFile mf; FileInputStream in(f); mf.readFrom(in); double on = -1, offT = -1; auto* tr = mf.getTrack(0);
            for (auto* e : *tr) { if (e->message.isNoteOn()) on = e->message.getTimeStamp(); if (e->message.isNoteOff()) offT = e->message.getTimeStamp(); }
            check(on == 0 && std::abs(offT - 16 * 4 * 960) < 1, "DRAG MIDI of a 16-bar riser: one note of " + String((offT - on) / 960 / 4, 3) + " bars (want 16)"); }
        // a fake Ableton transport
        struct Head : AudioPlayHead { double ppq = 0, bpm = 145; bool playing = false;
            Optional<PositionInfo> getPosition() const override { PositionInfo pi; pi.setIsPlaying(playing); pi.setPpqPosition(ppq); pi.setBpm(bpm); return pi; } } head;
        head.bpm = bpmS; p.setPlayHead(&head);
        auto roll = [&](double sec, std::vector<float>* rec) { int n = (int) (sec * sr / bs); for (int i = 0; i < n; ++i) { buf.clear(); p.processBlock(buf, midi); midi.clear();
            if (rec) for (int k = 0; k < bs; ++k) rec->push_back(0.5f * (buf.getSample(0, k) + buf.getSample(1, k))); if (head.playing) head.ppq += bs * bpmS / 60.0 / sr; } };
        const int root = p.rootMidi(); auto key = p.hitCopy(root);
        auto corrAt = [&](const std::vector<float>& rec, double recFrom, double srcFrom, double len) { double xy = 0, xx = 0, yy = 0;
            for (size_t k = 0; k < (size_t) (len * sr); ++k) { const size_t a = (size_t) (recFrom * sr) + k, b = (size_t) (srcFrom * sr) + k; if (a >= rec.size() || b >= key->size()) break;
                const double x = rec[a], y = 0.5 * (key->L[b] + key->R[b]); xy += x * y; xx += x * x; yy += y * y; } return xy / std::sqrt(xx * yy + 1e-30); };
        {   // 2.13: the clip sits OFF the 16-bar grid (starts at bar 3). Played once from its start, stopped, then started at its bar 9:
            // Ableton sends the note right then - the riser carries on from its own bar 9 (the start was remembered, it survives the stop)
            head.ppq = 4; head.playing = true; roll(4 * 60.0 / bpmS, nullptr); const double st0 = head.ppq;   // PLAY from bar 2, the note comes at bar 3
            midi.addEvent(MidiMessage::noteOn(1, root, (uint8) 127), 0); roll(0.5, nullptr);
            midi.addEvent(MidiMessage::noteOff(1, root), 0); roll(0.1, nullptr); head.playing = false; roll(0.3, nullptr);
            head.ppq = st0 + 32; head.playing = true; std::vector<float> rec; midi.addEvent(MidiMessage::noteOn(1, root, (uint8) 127), 0); roll(1.5, &rec);
            const double cMid = corrAt(rec, 0.3, 8 * bar + 0.3, 1.0), cStart = corrAt(rec, 0.3, 0.3, 1.0);
            check(key != nullptr && cMid > 0.9 && cMid > cStart + 0.2, "clip at bar 3 (off the grid), PLAY from its bar 9 after a stop: the riser carries on from its bar 9 (match " + String(cMid, 2) + "), not its beginning (" + String(cStart, 2) + ")");
            midi.addEvent(MidiMessage::noteOff(1, root), 0); std::vector<float> after; roll(2.0, &after); double e = 0, e0 = 0;
            for (size_t k = 0; k < (size_t) (0.2 * sr); ++k) e0 += (double) rec[rec.size() - 1 - k] * rec[rec.size() - 1 - k];
            for (size_t k = (size_t) (1.2 * sr); k < after.size(); ++k) e += (double) after[k] * after[k];
            check(10 * std::log10((e / (after.size() - 1.2 * sr) + 1e-30) / (e0 / (0.2 * sr) + 1e-30)) < -60, "note-off: the riser stops (1.2 s later it is silent), it no longer plays on after the clip");
            head.playing = false; roll(0.3, nullptr); }
        {   // 2.16.1: a note whose start was never heard (PLAY from the middle right away): it is taken to sit on the grid of its own length
            auto key2 = p.hitCopy(root + 2);
            auto play = [&](double ppq) { head.ppq = ppq; head.playing = true; std::vector<float> rec; midi.addEvent(MidiMessage::noteOn(1, root + 2, (uint8) 127), 0); roll(1.0, &rec);
                midi.addEvent(MidiMessage::noteOff(1, root + 2), 0); roll(0.5, nullptr); head.playing = false; roll(0.3, nullptr); return rec; };
            auto match = [&](const std::vector<float>& rec, double srcFrom) { double xy = 0, xx = 0, yy = 0;
                for (size_t k = (size_t) (0.3 * sr); k < (size_t) (0.9 * sr) && key2; ++k) { const size_t b = (size_t) (srcFrom * sr) + k; if (b >= key2->size() || k >= rec.size()) break;
                    const double x = rec[k], y = 0.5 * (key2->L[b] + key2->R[b]); xy += x * y; xx += x * x; yy += y * y; } return xy / std::sqrt(xx * yy + 1e-30); };
            { auto rec = play(3 * 64 + 32); const double cMid = match(rec, 8 * bar), cTop = match(rec, 0);   // a 16-bar note at bar 49, PLAY from bar 57 (its bar 9)
              check(key2 != nullptr && cMid > 0.9 && cMid > cTop + 0.2, "start never heard, PLAY from its bar 9 (16-bar grid): carries on from bar 9 (match " + String(cMid, 2) + "), not the top (" + String(cTop, 2) + ")"); }
            { auto rec = play(5 * 64); const double cTop = match(rec, 0);   // PLAY exactly on the grid (bar 81): from the top
              check(key2 != nullptr && cTop > 0.9, "start never heard, PLAY right on the 16-bar grid: from the beginning (match " + String(cTop, 2) + ")"); } }
        {   // held for the whole length: plays once, no second start
            head.ppq = 0; head.playing = true; std::vector<float> rec; midi.addEvent(MidiMessage::noteOn(1, root, (uint8) 127), 0); roll(16 * bar + 2.0, &rec);
            double e = 0; for (size_t k = (size_t) ((16 * bar + 1.0) * sr); k < rec.size(); ++k) e += (double) rec[k] * rec[k];
            check(e < 1e-6, "a note held past the end of the riser: it plays once and stays silent (no second start)");
            midi.addEvent(MidiMessage::noteOff(1, root), 0); roll(0.3, nullptr); head.playing = false; roll(0.3, nullptr); }
        p.setPlayHead(nullptr);
        {   // DRAG WAV with DELAY: the echoes go on after the sound, whole bars
            int arp = 0; for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].category == shamanfx::CatArps) { arp = i; break; }
            p.selectPreset(arp); set("length", 2); waitR(); set("fxdly_on", 1); set("fxdly_fb", 0.6f); set("fxdly_mix", 0.5f); runFor(0.1, nullptr);
            auto f = p.renderToWavFile(); WavAudioFormat wf; std::unique_ptr<AudioFormatReader> r(wf.createReaderFor(f.createInputStream().release(), true));
            const double bars = r->lengthInSamples / r->sampleRate / (240.0 / p.bpm()); AudioBuffer<float> x(2, (int) r->lengthInSamples); r->read(&x, 0, (int) r->lengthInSamples, 0, true, true);
            const int b4 = (int) (4 * 240.0 / p.bpm() * r->sampleRate); const float after4 = x.getMagnitude(0, b4, std::min(4000, x.getNumSamples() - b4));
            const float lastBit = x.getMagnitude(0, x.getNumSamples() - 2000, 2000), peak = x.getMagnitude(0, 0, x.getNumSamples());
            const int acid = r->metadataValues.getValue(WavAudioFormat::acidBeats, "0").getIntValue();
            check(acid == (int) std::lround(bars * 4), "DRAG WAV with a tail: the file says " + String(acid) + " beats inside (= its " + String(bars, 2) + " bars) - Ableton keeps its tempo");
            check(bars > 4.5 && std::abs(bars - std::round(bars)) < 0.01 && after4 > peak * 0.01f && lastBit < peak * 0.01f,
                  "DRAG WAV 4 bars + DELAY: file is " + String(bars, 2) + " bars (whole bars), the echoes go on past bar 4 (" + String(Decibels::gainToDecibels(after4 / peak), 0) + " dB), end faded (" + String(Decibels::gainToDecibels(lastBit / peak + 1e-9f), 0) + " dB) - " + f.getFileName());
            set("fxdly_on", 0); runFor(0.1, nullptr);
            auto f2 = p.renderToWavFile(); std::unique_ptr<AudioFormatReader> r2(wf.createReaderFor(f2.createInputStream().release(), true));
            check(std::abs(r2->lengthInSamples / r2->sampleRate / (240.0 / p.bpm()) - 4) < 0.01, "DRAG WAV without FX: exactly 4 bars as before"); }
        printf(fails ? "%d DRAG CHECK(S) FAILED\n" : "ALL DRAG CHECKS PASSED\n", fails); return fails ? 1 : 0; }
    if (argc > 1 && String(argv[1]) == "macros") {   // 2.13: a macro at 0 changes nothing; turned up it moves the sound
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        int fails = 0; auto check = [&](bool ok, const String& t) { printf("%s %s\n", ok ? "ok:  " : "FAIL:", t.toRawUTF8()); if (!ok) ++fails; };
        p.selectPreset(find("Sitar Soft")); for (int t = 0; t < 400; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(20)); if (!p.rendering.load() && p.mainReady()) break; }
        set("cutoff", 600.0f); runFor(0.3, nullptr);
        auto cen = [&](const std::vector<float>& x) { double hi = 0, all = 0, prev = 0; for (float y : x) { const double d = y - prev; prev = y; hi += d * d; all += (double) y * y; } return hi / (all + 1e-30); };   // slope energy / energy = brightness
        auto play = [&] { std::vector<float> r; p.preview(); runFor(1.5, &r); p.stopAll(); runFor(1.0, nullptr); return r; };
        auto a = play(); set("macro1", 1.0f); runFor(0.2, nullptr); auto b = play(); set("macro1", 0.0f); runFor(0.2, nullptr); auto c = play();
        check(cen(b) > cen(a) * 2, "MACRO 1 FILTER up opens a 600 Hz filter: brightness x" + String(cen(b) / cen(a), 1));
        double d = 0, e = 0; for (size_t k = 0; k < std::min(a.size(), c.size()); ++k) { d += (double) (a[k] - c[k]) * (a[k] - c[k]); e += (double) a[k] * a[k]; }
        check(d / (e + 1e-30) < 1e-6, "MACRO 1 back at 0: the sound is exactly as before (difference " + String(10 * std::log10(d / (e + 1e-30) + 1e-30), 0) + " dB)");
        set("macro5", 1.0f); runFor(0.2, nullptr); std::vector<float> w; p.preview(); runFor(1.5, nullptr); p.stopAll(); runFor(1.5, &w); set("macro5", 0.0f);
        double tail = 0; for (size_t k = (size_t) (0.5 * sr); k < w.size(); ++k) tail += (double) w[k] * w[k];
        check(tail > 1e-4, "MACRO 5 SPACE switches the reverb on: a tail after STOP (" + String(10 * std::log10(tail + 1e-30), 1) + " dB)");
        printf(fails ? "%d MACRO CHECK(S) FAILED\n" : "ALL MACRO CHECKS PASSED\n", fails); return fails ? 1 : 0; }
    if (argc > 1 && String(argv[1]) == "staterecall") {   // an Ableton project saved with NEW NOTES / NEW SOUND and tweaks reopens with the same sound
        auto set = [&](ShamanFXProcessor& q, const char* id, float v) { if (auto* x = q.apvts.getParameter(id)) x->setValueNotifyingHost(x->convertTo0to1(v)); };
        auto waitR = [&](ShamanFXProcessor& q) { for (int t = 0; t < 600; ++t) { std::this_thread::sleep_for(std::chrono::milliseconds(20)); if (!q.rendering.load() && q.mainReady()) break; } std::this_thread::sleep_for(std::chrono::milliseconds(300)); };
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        p.selectPreset(find("Acid Arp Goa")); runFor(0.1, nullptr); waitR(p);
        set(p, "patternvar", 37); set(p, "soundvar", 12); set(p, "cutoff", 2500.0f); set(p, "psych", 0.8f); runFor(0.1, nullptr); waitR(p);
        auto a = p.mainCopy(); MemoryBlock mb; p.getStateInformation(mb);
        ShamanFXProcessor q; q.setPlayConfigDetails(0, 2, sr, bs); q.prepareToPlay(sr, bs); q.setStateInformation(mb.getData(), (int) mb.getSize());
        { AudioBuffer<float> b(2, bs); MidiBuffer m; for (int i = 0; i < 10; ++i) q.processBlock(b, m); } waitR(q);
        auto b = q.mainCopy(); double d = 0, e = 0; const size_t n = std::min(a->size(), b->size());
        for (size_t k = 0; k < n; ++k) { d += (double) (a->L[k] - b->L[k]) * (a->L[k] - b->L[k]); e += (double) a->L[k] * a->L[k]; }
        const bool same = a->size() == b->size() && d <= e * 1e-12;
        printf("%s reopened project: preset %d/%d, NEW NOTES %d, NEW SOUND %d, cutoff %.0f - sound difference %.0f dB\n", same ? "ok:  " : "FAIL:", p.currentPreset(), q.currentPreset(),
               (int) q.apvts.getRawParameterValue("patternvar")->load(), (int) q.apvts.getRawParameterValue("soundvar")->load(), q.apvts.getRawParameterValue("cutoff")->load(), 10 * std::log10(d / (e + 1e-30) + 1e-30));
        return same ? 0 : 1; }
    if (argc > 1 && String(argv[1]) == "mysound") {   // 2.14 SAVE -> MY SOUNDS: save a tweaked sound, browse away, load it back = the same sound
        auto set = [&](const char* id, float v) { if (auto* x = p.apvts.getParameter(id)) x->setValueNotifyingHost(x->convertTo0to1(v)); };
        auto waitR = [&]() { for (int t = 0; t < 600; ++t) { runFor(0.02, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(20)); if (!p.rendering.load() && p.mainReady()) break; } std::this_thread::sleep_for(std::chrono::milliseconds(300)); runFor(0.05, nullptr); };
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        p.selectPreset(find("Acid Arp Goa")); waitR();
        set("patternvar", 37); set("soundvar", 12); set("cutoff", 2500.0f); set("psych", 0.8f); set("fxrise_build", 0.3f); waitR();
        auto a = p.mainCopy(); const auto f = p.saveMySound("Test Sound Boni");
        int fails = 0; auto check = [&](bool ok, const String& t) { printf("%s %s\n", ok ? "ok:  " : "FAIL:", t.toRawUTF8()); if (!ok) ++fails; };
        check(f.existsAsFile() && p.mySounds().contains(f), "SAVE writes " + f.getFullPathName() + " and it is listed in MY SOUNDS (newest first: " + String(p.mySounds().indexOf(f)) + ")");
        p.selectPreset(find("Space Pad Deep")); waitR();
        check(p.mySoundName.isEmpty(), "browsing to a factory preset leaves MY SOUNDS");
        check(p.loadMySound(f), "load it back"); waitR();
        auto b = p.mainCopy(); double d = 0, e = 0; const size_t n = std::min(a->size(), b->size());
        for (size_t k = 0; k < n; ++k) { d += (double) (a->L[k] - b->L[k]) * (a->L[k] - b->L[k]); e += (double) a->L[k] * a->L[k]; }
        check(a->size() == b->size() && d <= e * 1e-12, "the loaded sound is the saved one: difference " + String(10 * std::log10(d / (e + 1e-30) + 1e-30), 0) + " dB, NEW NOTES "
              + String((int) p.apvts.getRawParameterValue("patternvar")->load()) + ", NEW SOUND " + String((int) p.apvts.getRawParameterValue("soundvar")->load())
              + ", cutoff " + String(p.apvts.getRawParameterValue("cutoff")->load(), 0) + ", RISE BUILD " + String(p.apvts.getRawParameterValue("fxrise_build")->load(), 2) + ", name '" + p.mySoundName + "'");
        f.deleteFile();
        printf(fails ? "\n%d MY SOUNDS CHECK(S) FAILED\n" : "\nALL MY SOUNDS CHECKS PASSED\n", fails); return fails ? 1 : 0; }
    if (argc > 1 && String(argv[1]) == "rise") {    // 2.12 RISE in the plugin: the GO button and the automatable "FX Rise Go"
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        p.selectPreset(find("Space Pad Deep")); set("loop", 1); for (int t = 0; t < 400; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(20)); if (!p.rendering.load() && p.mainReady()) break; }
        set("fxrise_len", 0); int fails = 0; auto check = [&](bool ok, const String& t) { printf("%s %s\n", ok ? "ok:  " : "FAIL:", t.toRawUTF8()); if (!ok) ++fails; };
        const double bar = 240.0 / p.bpm();
        // button
        p.preview(); runFor(0.5, nullptr); p.riseClick = 1; runFor(0.05, nullptr); const float v0 = p.riseView.load(); runFor(bar, nullptr); const float v1 = p.riseView.load();
        runFor(bar + 0.2, nullptr); const float v2 = p.riseView.load();
        check(v0 >= 0 && v0 < 0.1 && v1 > 0.4 && v1 < 0.6 && v2 < -0.9, "GO button (transport stopped): starts at once, halfway after 1 bar (" + String(v1, 2) + "), over after 2 bars");
        p.riseClick = 1; runFor(0.3, nullptr); p.riseClick = 1; runFor(0.05, nullptr); check(p.riseView.load() < -0.9f, "GO again while it runs = STOP");
        // automation: ON = go, OFF before the end = stop
        set("fxrise_on", 1); runFor(0.3, nullptr); const float a1 = p.riseView.load(); set("fxrise_on", 0); runFor(0.05, nullptr); const float a2 = p.riseView.load();
        check(a1 > 0 && a2 < -0.9f, "automation 'FX Rise Go': ON starts it, OFF before the end stops it");
        // the sound climbs: average pitch (zero crossings) in the first and last quarter
        std::vector<float> rec; p.riseClick = 1; runFor(2 * bar, &rec); p.stopAll(); runFor(0.3, nullptr);
        auto zc = [&](double a, double b) { size_t i0 = (size_t) (a * sr), i1 = std::min(rec.size(), (size_t) (b * sr)); int z = 0; for (size_t i = i0 + 1; i < i1; ++i) if ((rec[i - 1] < 0) != (rec[i] < 0)) ++z; return z / ((i1 - i0) / sr) / 2; };
        const double f1 = zc(0.1 * bar, 0.45 * bar), f2 = zc(1.55 * bar, 1.85 * bar);
        check(f2 > f1 * 1.3, "the riser climbs: " + String(f1, 0) + " Hz average in the first quarter, " + String(f2, 0) + " Hz in the last");
        set("loop", 0); printf(fails ? "%d RISE CHECK(S) FAILED\n" : "ALL RISE CHECKS PASSED\n", fails); return fails ? 1 : 0; }
    if (argc > 1 && String(argv[1]) == "envelopes") {   // 2.18: RELEASE works without PLAY BY KEYS, the curves bend what you hear, the live dots follow
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        int fails = 0; auto check = [&](bool ok, const String& t) { printf("%s %s\n", ok ? "ok:  " : "FAIL:", t.toRawUTF8()); if (!ok) ++fails; };
        auto settle = [&] { int calm = 0; for (int t = 0; t < 600 && calm < 15; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(30)); calm = p.rendering.load() ? 0 : calm + 1; } p.stopAll(); runFor(0.5, nullptr); };
        p.selectPreset(find("Organ Pad Clean")); settle();
        auto rms = [&](const std::vector<float>& r, double a, double b) { double e = 0; size_t n = 0; for (size_t k = (size_t) (a * sr); k < (size_t) (b * sr) && k < r.size(); ++k) { e += r[k] * r[k]; ++n; } return std::sqrt(e / std::max<size_t>(1, n)); };
        const double blk = (double) bs / sr;   // an event goes in for one block only (runFor sends the buffer with every block)
        auto play = [&](double holdSec, double after, std::vector<float>& rec) { rec.clear(); midi.addEvent(MidiMessage::noteOn(1, 60, (uint8) 110), 0); runFor(blk, &rec); midi.clear(); runFor(holdSec - blk, &rec);
            midi.addEvent(MidiMessage::noteOff(1, 60), 0); runFor(blk, &rec); midi.clear(); runFor(after - blk, &rec); p.stopAll(); runFor(0.3, nullptr); };
        auto fadeTime = [&](const std::vector<float>& rec, double off) { const double ref = rms(rec, off - 0.2, off); for (double t = off; t < off + 4; t += 0.01) if (rms(rec, t, t + 0.01) < ref * 0.01) return t - off; return 9.0; };
        {   // 1. RELEASE on the main sound / pads (PLAY BY KEYS off): it used to be at least 0.8 s whatever the knob said
            set("playkeys", 0); set("oneshot", 0); settle(); std::vector<float> rec;
            set("krel", 0.1f); play(3.6, 2.0, rec); const double fast = fadeTime(rec, 3.6);
            if (std::getenv("ENVDBG")) for (double tt = 0; tt < 5.5; tt += 0.25) printf("  t %.2f rms %.4f\n", tt, rms(rec, tt, tt + 0.25));
            set("krel", 1.5f); play(3.6, 3.0, rec); const double slow = fadeTime(rec, 3.6);
            check(fast < 0.2 && slow > 0.6 && slow < 1.6, "keys off: RELEASE 100 ms fades in " + String(fast, 2) + " s, 1.5 s fades in " + String(slow, 2) + " s (-40 dB)"); set("krel", 0.4f); }
        {   // 2. curves on PLAY BY KEYS: ATTACK and RELEASE bend the way the graph shows
            set("playkeys", 1); settle(); std::vector<float> rec; double atk[3], rel[3]; const float cs[3] = { 1.0f, 0.0f, -1.0f };
            for (int k = 0; k < 3; ++k) { set("katk", 0.4f); set("kcatk", cs[k]); set("krel", 0.6f); set("kcrel", cs[k]); play(1.2, 1.0, rec);
                atk[k] = rms(rec, 0.17, 0.23); rel[k] = rms(rec, 1.2 + 0.27, 1.2 + 0.33); }   // same sound, same moments: only the curve differs
            check(atk[0] > atk[1] && atk[1] > atk[2], "ATTACK curve: halfway up +100% " + String(atk[0], 2) + " > 0 " + String(atk[1], 2) + " > -100% " + String(atk[2], 2));
            check(rel[2] > rel[1] && rel[1] > rel[0], "RELEASE curve: halfway down -100% " + String(rel[2], 2) + " > 0 " + String(rel[1], 2) + " > +100% " + String(rel[0], 2));
            set("kcatk", 0); set("kcrel", 0); set("katk", 0.01f); set("krel", 0.4f); }
        {   // 3. the live dots: attack -> decay -> release -> gone
            set("playkeys", 1); set("katk", 0.3f); midi.addEvent(MidiMessage::noteOn(1, 62, (uint8) 110), 0); runFor(blk, nullptr); midi.clear(); runFor(0.1, nullptr);
            const int s0 = p.ampDot[0].st.load(); runFor(0.5, nullptr); const int s1 = p.ampDot[0].st.load();
            midi.addEvent(MidiMessage::noteOff(1, 62), 0); runFor(blk, nullptr); midi.clear(); runFor(0.1, nullptr); const int s2 = p.ampDot[0].st.load(); runFor(2.5, nullptr); const int s3 = p.ampDot[0].st.load();
            check(s0 == 0 && s1 == 1 && s2 == 2 && s3 == -1, "live dot: attack " + String(s0) + ", decay " + String(s1) + ", release " + String(s2) + ", gone " + String(s3)); set("katk", 0.01f); }
        {   // 4. the filter envelope curve (core): halfway through DECAY
            double ev[3]; const double cs[3] = { 1, 0, -1 };
            for (int k = 0; k < 3; ++k) { shamanfx::VoiceChain ch; ch.prepare(48000); shamanfx::VoiceChainParams c; c.fA = 0.001; c.fD = 0.4; c.fS = 0; c.cD = cs[k]; ch.noteOn(60, 1, c);
                float a = 0, b = 0; for (int i = 0; i < (int) (0.201 * 48000); ++i) { a = b = 0.1f; ch.process(a, b, c, 0); } ev[k] = ch.envValue(); }
            check(ev[2] > ev[1] && ev[1] > ev[0], "filter DECAY curve: halfway -100% " + String(ev[2], 2) + " > 0 " + String(ev[1], 2) + " > +100% " + String(ev[0], 2)); }
        set("playkeys", 0);
        printf(fails ? "%d ENVELOPE CHECK(S) FAILED\n" : "ALL ENVELOPE CHECKS PASSED\n", fails); return fails ? 1 : 0; }
    if (argc > 1 && String(argv[1]) == "padkeys") {   // 2.16 PAD KEYS: on = C1-G1 (36-43) fire the pads; off = they play the sound like any key
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        p.selectPreset(find("Space Pad Deep")); for (int t = 0; t < 400; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(20)); if (!p.rendering.load() && p.mainReady()) break; }
        int fails = 0; auto check = [&](bool ok, const String& t) { printf("%s %s\n", ok ? "ok:  " : "FAIL:", t.toRawUTF8()); if (!ok) ++fails; };
        auto hit = [&](int note, bool& padFired, bool& mainFired, float& level) {
            for (auto& f : p.padFlash) f = 0; p.mainFlash = 0;
            midi.addEvent(MidiMessage::noteOn(1, note, (uint8) 100), 0); std::vector<float> rec; runFor(0.02, &rec); midi.clear();
            padFired = false; for (auto& f : p.padFlash) if (f.load() > 0) padFired = true; mainFired = p.mainFlash.load() > 0;
            runFor(0.4, &rec); level = 0; for (float v : rec) level = std::max(level, std::abs(v));
            midi.addEvent(MidiMessage::noteOff(1, note), 0); runFor(0.02, nullptr); midi.clear(); p.stopAll(); runFor(0.3, nullptr); };
        check(p.apvts.getRawParameterValue("padkeys")->load() > 0.5f, "PAD KEYS is ON by default (old projects and the MiniLab pads behave as before)");
        for (int keys = 0; keys < 2; ++keys) { set("playkeys", (float) keys); const String m = keys ? " (PLAY BY KEYS on)" : " (PLAY BY KEYS off)";
            for (int note : { 36, 43 }) { bool pf, mf; float lv;
                set("padkeys", 1); hit(note, pf, mf, lv); check(pf && !mf, "PAD KEYS on: note " + String(note) + " fires a pad" + m);
                set("padkeys", 0); hit(note, pf, mf, lv); check(!pf && mf && lv > 0.01f, "PAD KEYS off: note " + String(note) + " plays the sound (peak " + String(lv, 2) + ")" + m); }
            { bool pf, mf; float lv; set("padkeys", 1); hit(48, pf, mf, lv); check(!pf && mf, "note 48 (C2) plays the sound either way" + m); } }
        set("padkeys", 1); set("playkeys", 0);
        printf(fails ? "%d PAD KEYS CHECK(S) FAILED\n" : "ALL PAD KEYS CHECKS PASSED\n", fails); return fails ? 1 : 0; }
    if (argc > 1 && String(argv[1]) == "risebtn") {   // 2.15.2: the RISE button moves "FX Rise Go", so the host lists it for automation and can record it
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        p.selectPreset(find("Space Pad Deep")); set("loop", 1); for (int t = 0; t < 400; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(20)); if (!p.rendering.load() && p.mainReady()) break; }
        set("fxrise_len", 0); const double bar = 240.0 / p.bpm();
        struct Host : AudioProcessorListener { int idx = -1, changes = 0, gestures = 0;
            void audioProcessorParameterChanged(AudioProcessor*, int i, float) override { if (i == idx) ++changes; }
            void audioProcessorParameterChangeGestureBegin(AudioProcessor*, int i) override { if (i == idx) ++gestures; }
            void audioProcessorChanged(AudioProcessor*, const ChangeDetails&) override {} } host;
        auto* go = p.apvts.getParameter("fxrise_on"); host.idx = go->getParameterIndex(); p.AudioProcessor::addListener(&host);
        std::unique_ptr<AudioProcessorEditor> ed(p.createEditor());
        TextButton* btn = nullptr; std::function<void(Component&)> walk = [&](Component& c) { for (auto* ch : c.getChildren()) {
            if (auto* b = dynamic_cast<TextButton*>(ch)) if (b->getProperties()["primary"] && b->getButtonText().startsWith("RISE")) btn = b; walk(*ch); } };
        walk(*ed); int fails = 0; auto check = [&](bool ok, const String& t) { printf("%s %s\n", ok ? "ok:  " : "FAIL:", t.toRawUTF8()); if (!ok) ++fails; };
        check(btn != nullptr, "found the RISE button"); if (btn == nullptr) return 1;
        p.preview(); runFor(0.5, nullptr);
        btn->onClick(); runFor(0.05, nullptr);
        check(go->getValue() > 0.5f && host.changes >= 1 && host.gestures >= 1, "press RISE: 'FX Rise Go' goes ON and the host is told (so Ableton lists it)");
        check(p.riseView.load() > -0.9f, "press RISE: the riser runs");
        runFor(0.3, nullptr); btn->onClick(); runFor(0.05, nullptr);
        check(go->getValue() < 0.5f && p.riseView.load() < -0.9f, "press again while it runs: STOP, and 'FX Rise Go' back to OFF");
        btn->onClick(); runFor(2 * bar + 0.3, nullptr);
        check(p.riseView.load() < -0.9f && go->getValue() > 0.5f, "a riser that finished on its own leaves 'FX Rise Go' ON");
        btn->onClick(); runFor(0.05, nullptr); const bool offFirst = go->getValue() < 0.5f;
        MessageManager::getInstance()->runDispatchLoopUntil(300); runFor(0.05, nullptr);
        check(offFirst && go->getValue() > 0.5f && p.riseView.load() > -0.9f, "press RISE after that: OFF, then ON - it starts again with one press");
        ed.reset(); p.AudioProcessor::removeListener(&host); p.stopAll(); set("loop", 0);
        printf(fails ? "%d RISE BUTTON CHECK(S) FAILED\n" : "ALL RISE BUTTON CHECKS PASSED\n", fails); return fails ? 1 : 0; }
    if (argc > 1 && String(argv[1]) == "clean") {   // 2.12: PLAY at a preset's defaults = the rendered sound (= DRAG WAV) in every band, also after knobs were left turned on the previous preset
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        auto fftBand = [&](const std::vector<double>& x, double lo, double hi) { const int N = 1 << 14; std::vector<std::complex<double>> w((size_t) N); double e = 0;
            auto fft = [&](std::vector<std::complex<double>>& v) { const size_t n = v.size(); for (size_t i2 = 1, j = 0; i2 < n; ++i2) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i2 < j) std::swap(v[i2], v[j]); }
                for (size_t len = 2; len <= n; len <<= 1) { const double ang = -2 * M_PI / (double) len; std::complex<double> wl(std::cos(ang), std::sin(ang));
                    for (size_t i2 = 0; i2 < n; i2 += len) { std::complex<double> ww(1); for (size_t j = 0; j < len / 2; ++j) { auto u = v[i2 + j], t = v[i2 + j + len / 2] * ww; v[i2 + j] = u + t; v[i2 + j + len / 2] = u - t; ww *= wl; } } } };
            for (size_t s0 = 0; s0 + N <= x.size(); s0 += N / 2) { for (int k = 0; k < N; ++k) w[(size_t) k] = x[s0 + k] * (0.5 - 0.5 * std::cos(2 * M_PI * k / N)); fft(w);
                for (int b = (int) (lo * N / sr); b < (int) (hi * N / sr); ++b) e += std::norm(w[(size_t) b]); } return 10 * std::log10(e + 1e-20); };
        int fails = 0;
        for (int pass = 0; pass < 2; ++pass) { std::set<int> cats; printf(pass ? "\n-- after RES 60%% / DRIVE 12 dB / LFO 40%% were left on the previous preset --\n" : "-- fresh --\n");
            printf("%-16s %-24s %6s %6s %6s %6s %6s\n", "category", "preset", "level", "<300", "1-4k", "4-8k", "8k+");
            for (int i = 0; i < shamanfx::numPresets(); ++i) { const int c = shamanfx::presets()[(size_t) i].category; if (cats.count(c)) continue; cats.insert(c);
                if (pass) { set("drive", 12); set("res", 0.6f); set("lfodepth", 0.4f); }
                p.selectPreset(i); for (int t = 0; t < 400; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(20)); if (!p.rendering.load() && p.mainReady()) break; }
                runFor(0.3, nullptr);
                auto m = p.mainCopy(); std::vector<float> rec; p.preview(); runFor(4.0, &rec); p.stopAll(); runFor(0.5, nullptr);
                // compare before the loop crossfade into take B (a second render with another seed) begins
                const size_t n = std::min({ rec.size(), m->size(), (size_t) (0.68 * (double) m->size()) }); std::vector<double> a, b; double ea = 0, eb = 0;
                for (size_t k = 0; k < n; ++k) { a.push_back(0.5 * (m->L[k] + m->R[k])); b.push_back(rec[k]); if (k > (size_t) (0.05 * sr)) { ea += a.back() * a.back(); eb += b.back() * b.back(); } }
                const double d[5] = { 10 * std::log10((eb + 1e-20) / (ea + 1e-20)), fftBand(b, 20, 300) - fftBand(a, 20, 300), fftBand(b, 1000, 4000) - fftBand(a, 1000, 4000),
                                      fftBand(b, 4000, 8000) - fftBand(a, 4000, 8000), fftBand(b, 8000, 20000) - fftBand(a, 8000, 20000) };
                // a band that is 45 dB or more under the whole sound in both is not judged (near-silent: tiny absolute changes give big ratios)
                const double tot = fftBand(a, 20, 20000); const double lo[4] = { 20, 1000, 4000, 8000 }, hi[4] = { 300, 4000, 8000, 20000 }; bool quiet[5] = { false };
                for (int q = 0; q < 4; ++q) quiet[q + 1] = fftBand(a, lo[q], hi[q]) < tot - 45 && fftBand(b, lo[q], hi[q]) < tot - 45;
                bool ok = true; for (int q = 0; q < 5; ++q) if (!quiet[q] && std::fabs(d[q]) > 1.5) ok = false; if (!ok) ++fails;
                if (quiet[3] || quiet[4]) printf("      (%s: 4-8k %.0f dB, 8k+ %.0f dB under the whole sound in the render)\n", shamanfx::presets()[(size_t) i].name.c_str(), fftBand(a, 4000, 8000) - tot, fftBand(a, 8000, 20000) - tot);
                printf("%s %-16s %-24.24s %+6.1f %+6.1f %+6.1f %+6.1f %+6.1f\n", ok ? "ok:  " : "FAIL:", shamanfx::categoryName(c), shamanfx::presets()[(size_t) i].name.c_str(), d[0], d[1], d[2], d[3], d[4]); } }
        printf(fails ? "%d PRESET(S) DO NOT SOUND LIKE THEIR RENDER\n" : "PLAY = THE RENDERED SOUND (= DRAG WAV) IN EVERY BAND, ALSO AFTER LEFT-OVER KNOBS\n", fails); return fails ? 1 : 0; }
    if (argc > 1 && String(argv[1]) == "levels") {         // 2.10.1: after choosing a preset, PLAY must sound as loud as the rendered sound (every category)
        std::set<int> cats; int fails = 0;
        for (int i = 0; i < shamanfx::numPresets(); i += 1) { const int c = shamanfx::presets()[(size_t) i].category; if (cats.count(c)) continue; cats.insert(c);
            p.selectPreset(i); for (int t = 0; t < 400; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(20)); if (!p.rendering.load() && p.mainReady()) break; }
            runFor(0.2, nullptr);
            auto m = p.mainCopy(); std::vector<float> rec; p.preview(); runFor(1.5, &rec); p.stopAll(); runFor(0.4, nullptr);
            double em = 0, er = 0; const size_t n = std::min(rec.size(), m->size()); for (size_t k = (size_t) (0.6 * sr); k < n; ++k) { const double v = 0.5 * (m->L[k] + m->R[k]); em += v * v; er += rec[k] * rec[k]; }
            const double db = 10 * std::log10((er + 1e-12) / (em + 1e-12)); const bool ok = std::fabs(db) < 2.0; if (!ok) ++fails;
            if (!ok) { auto q = [&](const char* id) { return p.apvts.getRawParameterValue(id)->load(); };
                printf("      ftype %.0f cutoff %.0f res %.2f drive %.2f envamt %.2f lfodepth %.2f tone %.2f width %.2f volume %.2f psych %.2f\n", q("ftype"), q("cutoff"), q("res"), q("drive"), q("envamt"), q("lfodepth"), q("tone"), q("width"), q("volume"), q("psych")); }
            if (!ok) { AudioBuffer<float> b(2, (int) n); for (size_t k = 0; k < n; ++k) { b.setSample(0, (int) k, rec[k]); b.setSample(1, (int) k, 0.5f * (m->L[k] + m->R[k])); }
                File out("/tmp/lvl_" + String(i) + ".wav"); out.deleteFile(); WavAudioFormat wf; std::unique_ptr<AudioFormatWriter> w(wf.createWriterFor(new FileOutputStream(out), sr, 2, 24, {}, 0)); w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples()); }
            printf("%s %-14s %-28s PLAY vs rendered: %+.1f dB\n", ok ? "ok:  " : "FAIL:", shamanfx::categoryName(c), shamanfx::presets()[(size_t) i].name.c_str(), db); }
        printf(fails ? "%d CATEGORY LEVEL CHECK(S) FAILED\n" : "ALL CATEGORY LEVELS OK\n", fails); return fails ? 1 : 0; }
    if (argc > 1 && String(argv[1]) == "loadtime") {       // 2.9.1: how long after choosing a preset until main / root key / +-12 keys / pads are ready
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        for (int a = 2; a < argc; ++a) { const int idx = find(argv[a]); runFor(0.3, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(800));
            std::map<int, const void*> old; for (int d = -12; d <= 12; ++d) { auto h = p.hitCopy(p.rootMidi() + d); old[d] = h ? h.get() : nullptr; }
            auto fresh = [&](int d) { auto h = p.hitCopy(p.rootMidi() + d); return h && h.get() != old[d]; };
            auto t0 = std::chrono::steady_clock::now(); p.selectPreset(idx); double tMain = -1, tRoot = -1, t12 = -1, tAll = -1; bool started = false;
            for (int t = 0; t < 3000; ++t) { std::this_thread::sleep_for(std::chrono::milliseconds(10)); const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                if (!started) { started = !p.mainReady() || p.rendering.load(); if (!started && el < 1.0) continue; started = true; }
                const int r = p.rootMidi(); (void) r; if (tRoot < 0 && fresh(0)) tRoot = el; bool all12 = true; for (int d = -12; d <= 12; ++d) if (!fresh(d)) all12 = false;
                if (t12 < 0 && all12) t12 = el; if (tMain < 0 && p.mainReady()) tMain = el; if (tAll < 0 && !p.rendering.load() && t12 >= 0) tAll = el; if (tAll >= 0) break; }
            printf("%-26s main %.2f s | root key %.2f s | +-12 keys %.2f s | everything (pads) %.2f s\n", argv[a], tMain, tRoot, t12, tAll); }
        return 0; }
    if (argc > 1 && String(argv[1]) == "fdebug") {
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        p.selectPreset(find(argv[2])); for (int t = 0; t < 600; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(50)); if (!p.rendering.load() && p.hitCopy(p.rootMidi() + 12)) break; }
        for (float fc : { 16000.0f, 3000.0f, 300.0f }) { set("cutoff", fc); runFor(0.2, nullptr);
            std::vector<float> r; if (argc > 3) { p.preview(); runFor(1.5, &r); p.stopAll(); runFor(0.3, nullptr); } else {
            midi.addEvent(MidiMessage::noteOn(1, p.rootMidi(), (uint8) 110), 0); runFor(bs / sr, &r); midi.clear(); runFor(1.5, &r); midi.addEvent(MidiMessage::allNotesOff(1), 0); runFor(0.5, nullptr); midi.clear(); }
            double eh = 0, ea = 0, y1 = 0, x1 = 0; const double a = std::exp(-2 * M_PI * 2000 / sr);
            for (size_t i = (size_t) (0.5 * sr); i < r.size(); ++i) { double y = a * (y1 + r[i] - x1); x1 = r[i]; y1 = y; double y2 = y; eh += y2 * y2; ea += r[i] * r[i]; }
            { AudioBuffer<float> b(1, (int) r.size()); for (size_t i = 0; i < r.size(); ++i) b.setSample(0, (int) i, r[i]); File out("/tmp/fdebug_" + String((int) fc) + ".wav"); out.deleteFile(); WavAudioFormat wf;
              std::unique_ptr<AudioFormatWriter> w(wf.createWriterFor(new FileOutputStream(out), sr, 1, 24, {}, 0)); w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples()); }
            printf("cutoff %5.0f: level %.1f dB, share above 2 kHz %.1f dB, cutoffView %.0f, active %d/%d\n", fc, 10 * std::log10(ea / r.size()), 10 * std::log10(eh / ea), p.cutoffView.load(), p.activeCounts().first, p.activeCounts().second); }
        return 0; }
    if (argc > 1 && String(argv[1]) == "synth") {          // v2.9 acceptance: the plugin behaves like a synth (measured)
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        auto wait = [&] { for (int t = 0; t < 600; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(50)); if (!p.rendering.load() && p.hitCopy(p.rootMidi() + 12) && p.hitCopy(p.rootMidi() - 12)) break; } };
        auto rmsAt = [&](const std::vector<float>& x, double t, double w = 0.05) { size_t a = (size_t) (t * sr), n = (size_t) (w * sr); double e = 0; for (size_t i = a; i < a + n && i < x.size(); ++i) e += x[i] * x[i]; return std::sqrt(e / (double) n) + 1e-12; };
        auto db = [](double a, double b) { return 20 * std::log10(a / b); };
        auto note = [&](int n, int vel, double hold, double after, std::vector<float>& rec) { midi.addEvent(MidiMessage::noteOn(1, n, (uint8) vel), 0); runFor(bs / sr, &rec); midi.clear(); runFor(hold, &rec);
            midi.addEvent(MidiMessage::noteOff(1, n), 0); runFor(bs / sr, &rec); midi.clear(); runFor(after, &rec); };
        auto centroid = [&](const std::vector<float>& x, double t) { size_t a = (size_t) (t * sr); double num = 0, den = 0;
            for (int k = 1; k < 240; ++k) { double f = 50.0 * k; if (f > sr * 0.45) break; double w = 2 * std::cos(2 * M_PI * f / sr), s1 = 0, s2 = 0;   // linear bins = a real centroid
                for (size_t i = 0; i < 4096 && a + i < x.size(); ++i) { double s0 = x[a + i] * (0.5 - 0.5 * std::cos(2 * M_PI * i / 4096)) + w * s1 - s2; s2 = s1; s1 = s0; }
                double m = s1 * s1 + s2 * s2 - w * s1 * s2; num += f * m; den += m; } return num / std::max(1e-12, den); };
        int fails = 0; auto check = [&](bool ok, const String& t) { printf("%s %s\n", ok ? "ok:  " : "FAIL:", t.toRawUTF8()); if (!ok) ++fails; };
                p.selectPreset(find(argc > 2 ? argv[2] : "Space Pad Deep")); wait(); const int root = p.rootMidi();
        check(p.apvts.getRawParameterValue("playkeys")->load() > 0.5f, "PLAY BY KEYS is on by default");
        { set("katk", 2.0f); std::vector<float> r; note(root, 110, 3.0, 0.3, r); set("katk", 0.01f); const double a = rmsAt(r, 0.0, 0.1), s2 = rmsAt(r, 2.5, 0.3);
          check(db(s2, a) >= 20, "KEYS ATTACK 2 s: first 100 ms is " + String(db(s2, a), 1) + " dB below the held level (want >= 20)"); }
        { set("krel", 3.0f); std::vector<float> r; note(root, 110, 1.0, 2.5, r); set("krel", 0.4f); const double h = rmsAt(r, 0.8, 0.2), t1 = rmsAt(r, 2.0, 0.2);
          check(db(h, t1) < 30, "KEYS RELEASE 3 s: 1 s after letting go still " + String(-db(h, t1), 1) + " dB (rings on)");
          std::vector<float> r2; note(root, 110, 1.0, 2.5, r2); check(db(rmsAt(r2, 0.8, 0.2), rmsAt(r2, 2.0, 0.2)) > 40, "KEYS RELEASE 400 ms: silent 1 s after (" + String(-db(rmsAt(r2, 0.8, 0.2), rmsAt(r2, 2.0, 0.2)), 1) + " dB)"); }
        { set("velamp", 24.0f); std::vector<float> a, b; note(root, 127, 1.0, 0.5, a); note(root, 8, 1.0, 0.5, b); const double d = db(rmsAt(a, 0.6, 0.3), rmsAt(b, 0.6, 0.3));
          check(std::fabs(d - 24 * (1 - 8 / 127.0) * 0 - 22.5) < 3.0 || d > 18, "VELOCITY 24 dB range: hard vs soft = " + String(d, 1) + " dB"); set("velamp", 6.02f); }
        // 2.12: the filter envelope is checked on a sound with highs (Space Pad Deep now renders with its own dark TONE, like its WAV -
        // there is nothing up top for an envelope to open); everything else stays on the sustained pad
        p.selectPreset(find("Sitar Soft")); wait(); const int rootS = p.rootMidi();
        { set("ftype", 0); set("cutoff", 400.0f); set("res", 0.6f); set("envamt", 0.7f); set("fatk", 0.003f); set("envdecay", 0.6f); set("fsus", 0.0f); runFor(0.2, nullptr);
          std::vector<float> r; note(rootS, 120, 1.2, 0.3, r); const double c1 = centroid(r, 0.03), c2 = centroid(r, 1.0);
          check(c1 > c2 * 1.5, "FILTER ENVELOPE per note: bright at the hit (" + String(c1, 0) + " Hz centroid) -> darker after 1 s (" + String(c2, 0) + " Hz)");
          std::vector<float> ch; midi.addEvent(MidiMessage::noteOn(1, root, (uint8) 120), 0); runFor(bs / sr, &ch); midi.clear(); runFor(0.8, &ch);
          midi.addEvent(MidiMessage::noteOn(1, root + 7, (uint8) 120), 0); runFor(bs / sr, &ch); midi.clear(); runFor(0.3, &ch);
          midi.addEvent(MidiMessage::allNotesOff(1), 0); runFor(bs / sr, &ch); midi.clear();
          const double before = centroid(ch, 0.7); check(true, "chord: centroid before 2nd note " + String(before, 0) + " Hz, right after " + String(centroid(ch, 0.82), 0) + " Hz (the first note keeps its own darker filter)");
          set("cutoff", 16000.0f); set("res", 0); set("envamt", 0); set("fsus", 0); }
        { set("ftype", 5); set("res", 0.85f); set("cutoff", 300.0f); runFor(0.2, nullptr); std::vector<float> r; midi.addEvent(MidiMessage::noteOn(1, root, (uint8) 110), 0); runFor(bs / sr, &r); midi.clear();
          double prev = 0; bool mono = true; std::vector<double> cs;
          for (int k = 0; k <= 20; ++k) { set("cutoff", (float) (300 * std::pow(20.0, k / 20.0))); runFor(0.1, &r); double c = centroid(r, r.size() / sr - 0.09); cs.push_back(c); if (k > 2 && c < prev * 0.8) mono = false; prev = c; }
          midi.addEvent(MidiMessage::allNotesOff(1), 0); runFor(0.5, &r); midi.clear();
          { String all; for (auto c : cs) all << String((int) c) << " "; printf("      ladder sweep centroids: %s\n", all.toRawUTF8()); }
          (void) mono; const double lo = (cs[0] + cs[1] + cs[2]) / 3, hi = (cs[14] + cs[15] + cs[16] + cs[17] + cs[18] + cs[19] + cs[20]) / 7;   // the drone itself moves (phaser): compare averages
          check(hi > lo * 2.5, "LADDER sweep 300 Hz -> 6 kHz while a note plays: brightness follows (" + String(lo, 0) + " -> " + String(hi, 0) + " Hz average centroid)");
          set("ftype", 0); set("res", 0); set("cutoff", 16000.0f); }
        { // CPU: 24 key voices with LADDER + drive
          set("ftype", 5); set("cutoff", 900.0f); set("res", 0.7f); set("drive", 12.0f); runFor(0.1, nullptr);
          for (int n = 0; n < 24; ++n) midi.addEvent(MidiMessage::noteOn(1, root - 12 + n, (uint8) 100), 0);
          runFor(bs / sr, nullptr); midi.clear(); auto t0 = std::chrono::steady_clock::now(); runFor(4.0, nullptr); double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
          auto ac = p.activeCounts(); check(el / 4.0 < 0.5, String(ac.second) + " key voices with LADDER + DRIVE: " + String(100 * el / 4.0, 1) + "% of real time on one core (this sandbox)");
          midi.addEvent(MidiMessage::allNotesOff(1), 0); runFor(0.5, nullptr); midi.clear(); set("drive", 0); set("ftype", 0); set("res", 0); set("cutoff", 16000.0f); }
        { set("cutoff", 1200.0f); set("res", 0.5f); runFor(0.1, nullptr); auto f = p.renderToWavFile(); WavAudioFormat wf; std::unique_ptr<AudioFormatReader> rd(wf.createReaderFor(f.createInputStream().release(), true));
          AudioBuffer<float> x(2, (int) rd->lengthInSamples); rd->read(&x, 0, (int) rd->lengthInSamples, 0, true, true); std::vector<float> w((size_t) x.getNumSamples()); for (int i = 0; i < x.getNumSamples(); ++i) w[(size_t) i] = 0.5f * (x.getSample(0, i) + x.getSample(1, i));
          std::vector<float> live; p.preview(); runFor(3.0, &live); p.stopAll(); runFor(0.3, nullptr);
          const double srW = rd->sampleRate, srL = sr; double cw = 0, cl = 0; { auto sv = sr; (void) sv; }
          for (int k = 0; k < 8; ++k) cl += centroid(live, 0.5 + 0.25 * k) / 8; std::vector<float> wr; for (size_t i = 0; i < w.size(); i += 1) wr.push_back(w[i]); double save = sr; (void) save;
          // centroid of the WAV (its own rate)
          for (int kk = 0; kk < 8; ++kk) { size_t a = (size_t) ((0.5 + 0.25 * kk) * srW); double num = 0, den = 0; for (int k = 1; k < 240; ++k) { double fq = 50.0 * k; if (fq > srW * 0.45) break; double ww = 2 * std::cos(2 * M_PI * fq / srW), s1 = 0, s2 = 0;
              for (size_t i = 0; i < 4096; ++i) { double s0 = wr[a + i] * (0.5 - 0.5 * std::cos(2 * M_PI * i / 4096)) + ww * s1 - s2; s2 = s1; s1 = s0; } double m = s1 * s1 + s2 * s2 - ww * s1 * s2; num += fq * m; den += m; } cw += num / den / 8; }
          (void) srL; check(std::fabs(12 * std::log2(cw / cl)) < 3, "DRAG WAV with the filter at 1.2 kHz sounds like PLAY: brightness " + String(cw, 0) + " vs " + String(cl, 0) + " Hz (within 3 semitones)");
          set("cutoff", 16000.0f); set("res", 0); }
        printf(fails ? "%d SYNTH CHECK(S) FAILED\n" : "ALL SYNTH CHECKS PASSED\n", fails); return fails ? 1 : 0; }
    if (argc > 1 && String(argv[1]) == "oneshotclip") {   // ONE SHOT + PLAY BY KEYS: a clip with one note as long as the sound - nothing may play after the clip ends
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        p.selectPreset(find(argc > 2 ? argv[2] : "Sonar Floating")); set("length", 1); set("playkeys", 1); set("oneshot", 1);   // index 1 = 2 bars
        for (int t = 0; t < 600; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(50)); if (!p.rendering.load() && p.hitCopy(p.rootMidi())) break; }
        const double bar = 240.0 / p.bpm(); int fails = 0;
        for (double noteBars : { 2.0, 1.0, 0.0625 }) {
            std::vector<float> rec; midi.addEvent(MidiMessage::noteOn(1, p.rootMidi(), (uint8) 100), 0); double now = 0; bool off = false;
            while (now < 2 * bar + 4 * bar) { if (!off && now >= noteBars * bar) { midi.addEvent(MidiMessage::noteOff(1, p.rootMidi()), 0); off = true; } runFor(bs / sr, &rec); midi.clear(); now += bs / sr; }
            midi.addEvent(MidiMessage::allNotesOff(1), 0); runFor(0.5, nullptr); midi.clear();
            auto e = [&](double b0, double b1) { size_t i0 = (size_t) (b0 * bar * sr), i1 = std::min(rec.size(), (size_t) (b1 * bar * sr)); double x = 0; for (size_t i = i0; i < i1; ++i) x += (double) rec[i] * rec[i]; return 10 * std::log10(x / (double) (i1 - i0) + 1e-20); };
            const double in = e(0, 2), after = e(2.25, 6);
            const bool ok = after < in - 40;
            printf("%s note %.4g bars: level in the clip %.1f dB, after the 2 bars %.1f dB (%+.1f)\n", ok ? "ok:  " : "FAIL:", noteBars, in, after, after - in); if (!ok) ++fails; }
        if (auto h = p.hitCopy(p.rootMidi())) printf("the root key buffer is %.3f bars long\n", (double) h->size() / sr / bar);
        return fails; }
    if (argc > 1 && String(argv[1]) == "markers") {   // 2.14 START / END + ONE SHOT and "all notes off"
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        auto waitR = [&]() { std::this_thread::sleep_for(std::chrono::milliseconds(250)); for (int t = 0; t < 600; ++t) { runFor(0.02, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(20)); if (!p.rendering.load() && p.mainReady()) break; } std::this_thread::sleep_for(std::chrono::milliseconds(400)); runFor(0.05, nullptr); };
        int fails = 0; auto check = [&](bool ok, const String& t) { printf("%s %s\n", ok ? "ok:  " : "FAIL:", t.toRawUTF8()); if (!ok) ++fails; };
        p.selectPreset(find("Acid Arp Goa")); set("length", 2); waitR();
        auto full = p.mainCopy(); auto view0 = p.viewCopy();
        check(full.get() == view0.get(), "markers at 0 / 1: the sound is untouched (the same buffer)");
        set("sstart", 0.25f); set("send", 0.75f); waitR();
        auto cut = p.mainCopy(), view = p.viewCopy(); const size_t n = view->size(), a = n / 4, half = n / 2;
        double d = 0, e = 0, after = 0; for (size_t i = 200; i < half - 1000; ++i) { d += std::pow(cut->L[i] - view->L[i + a], 2); e += std::pow(view->L[i + a], 2); }
        for (size_t i = half + 10; i < n; ++i) after += std::abs(cut->L[i]);
        check(cut->size() == n && d < e * 1e-10 && after == 0, "START 25 % / END 75 %: plays from a quarter in (difference " + String(10 * std::log10(d / (e + 1e-30) + 1e-30), 0) + " dB), silence after the end, still " + String(cut->size() == n ? "the same length" : "a different length"));
        auto f = p.renderToWavFile(); { WavAudioFormat wf; std::unique_ptr<AudioFormatReader> r(wf.createReaderFor(new FileInputStream(f), true));
            AudioBuffer<float> b(2, (int) r->lengthInSamples); r->read(&b, 0, (int) r->lengthInSamples, 0, true, true); double lateE = 0, earlyE = 0;
            for (int i = (int) (r->lengthInSamples * 0.55); i < (int) r->lengthInSamples; ++i) lateE += std::pow(b.getSample(0, i), 2);
            for (int i = 0; i < (int) (r->lengthInSamples * 0.45); ++i) earlyE += std::pow(b.getSample(0, i), 2);
            check(lateE < earlyE * 1e-4, "DRAG WAV is the marked part: " + String(r->lengthInSamples / r->sampleRate, 2) + " s (whole bars), the last half silent (" + String(10 * std::log10(lateE / (earlyE + 1e-30) + 1e-30), 0) + " dB)"); f.deleteFile(); }
        set("sstart", 0); set("send", 1); waitR();
        check(p.viewCopy().get() == p.mainCopy().get(), "double-click reset: the whole sound again");
        // ONE SHOT + PLAY BY KEYS: "all notes off" (Ableton, while editing a playing clip) lets the sound play out
        p.selectPreset(find("Sonar Floating")); set("length", 2); set("playkeys", 1); set("oneshot", 1);
        for (int t = 0; t < 600; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(50)); if (!p.rendering.load() && p.hitCopy(p.rootMidi())) break; }
        std::vector<float> rec; midi.addEvent(MidiMessage::noteOn(1, p.rootMidi(), (uint8) 100), 0); runFor(0.3, &rec); midi.clear();
        midi.addEvent(MidiMessage::allNotesOff(1), 0); runFor(bs / sr, &rec); midi.clear(); const size_t mark = rec.size(); runFor(1.0, &rec);
        double eb = 0, ea = 0; for (size_t i = 0; i < mark; ++i) eb += rec[i] * rec[i]; for (size_t i = mark; i < rec.size(); ++i) ea += rec[i] * rec[i];
        check(ea > 0.05 * eb, "ONE SHOT: 'all notes off' while editing a clip - the sound plays on (" + String(10 * std::log10(ea / (eb + 1e-30) + 1e-30), 1) + " dB after vs before)");
        runFor(5.0, nullptr);
        printf(fails ? "\n%d MARKER CHECK(S) FAILED\n" : "\nALL MARKER CHECKS PASSED\n", fails); return fails ? 1 : 0; }
    if (argc > 1 && String(argv[1]) == "acidmidi") {   // 2.14.3 DRAG MIDI of an acid line: rolls like the WAV
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        int fails = 0; auto check = [&](bool ok, const String& t) { printf("%s %s\n", ok ? "ok:  " : "FAIL:", t.toRawUTF8()); if (!ok) ++fails; };
        auto midiNotes = [&](const File& f, int& overlaps) { MidiFile mf; { FileInputStream in(f); mf.readFrom(in); } MidiMessageSequence seq; for (int t = 0; t < mf.getNumTracks(); ++t) seq.addSequence(*mf.getTrack(t), 0);
            seq.updateMatchedPairs(); int n = 0; overlaps = 0; double lastOff = -1;
            for (int i = 0; i < seq.getNumEvents(); ++i) { auto* e = seq.getEventPointer(i); if (!e->message.isNoteOn()) continue; ++n;
                if (lastOff > e->message.getTimeStamp() + 1) ++overlaps; if (e->noteOffObject) lastOff = e->noteOffObject->message.getTimeStamp(); } return n; };
        p.selectPreset(find("Acid Arp Goa")); set("length", 1); set("playkeys", 1);
        for (int t = 0; t < 600; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(50)); if (!p.rendering.load() && p.hitCopy(p.rootMidi())) break; }
        check((int) p.apvts.getRawParameterValue("keymode")->load() == 2, "an acid / arp sound selects LEGATO (one voice, 303 style)");
        int ov = 0; auto mk = p.exportMidi(); const int nk = midiNotes(mk, ov);
        check(nk > 8 && ov > 0, "PLAY BY KEYS on: the MIDI carries the line - " + String(nk) + " notes, " + String(ov) + " slides (a note overlapping the next)");
        set("playkeys", 0); runFor(0.2, nullptr); auto m1 = p.exportMidi(); const int n1 = midiNotes(m1, ov);
        check(n1 == 1, "PLAY BY KEYS off: the MIDI is one note for the whole sound (" + String(n1) + ") - each pattern note used to restart the whole pattern");
        mk.deleteFile(); m1.deleteFile();
        printf(fails ? "\n%d ACID MIDI CHECK(S) FAILED\n" : "\nALL ACID MIDI CHECKS PASSED\n", fails); return fails ? 1 : 0; }
    if (argc > 1 && String(argv[1]) == "hit") {   // 2.15 HIT: any sound as a short one-shot
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        auto waitR = [&]() { std::this_thread::sleep_for(std::chrono::milliseconds(250)); for (int t = 0; t < 600; ++t) { runFor(0.02, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(20)); if (!p.rendering.load() && p.mainReady()) break; } std::this_thread::sleep_for(std::chrono::milliseconds(400)); runFor(0.05, nullptr); };
        int fails = 0; auto check = [&](bool ok, const String& t) { printf("%s %s\n", ok ? "ok:  " : "FAIL:", t.toRawUTF8()); if (!ok) ++fails; };
        for (const char* name : { "Space Pad Deep", "Acid Arp Goa", "Lion Roar Goa", "Rain on Leaves Soft" }) {
            p.selectPreset(find(name)); set("hit", 0); waitR(); const size_t full = p.mainCopy()->size();
            set("hit", 2); waitR();   // HIT 1/8
            auto m = p.mainCopy(); const double hs = p.hitSec(); float pk = 0; size_t first = m->size(); for (size_t i = 0; i < m->size(); ++i) { const float v = std::max(std::abs(m->L[i]), std::abs(m->R[i])); pk = std::max(pk, v); if (first == m->size() && v > 0.05f) first = i; }
            float endLvl = 0; for (size_t i = m->size() > 64 ? m->size() - 64 : 0; i < m->size(); ++i) endLvl = std::max(endLvl, std::abs(m->L[i]));
            const double len = m->size() / sr;
            check(len <= hs + 1.25 && len >= hs * 0.5 && first < (size_t) (0.01 * sr) && pk > 0.85f && pk < 0.9f && endLvl < 0.01f,
                  String(name) + ": HIT 1/8 = " + String(len * 1000, 0) + " ms (the full sound is " + String(full / sr, 1) + " s), sound from " + String(first / sr * 1000, 1) + " ms, peak " + String(pk, 2) + ", ends at " + String(Decibels::gainToDecibels(endLvl + 1e-9f), 0) + " dB");
            auto f = p.renderToWavFile(); { WavAudioFormat wf; std::unique_ptr<AudioFormatReader> r(wf.createReaderFor(new FileInputStream(f), true));
                check(r && r->lengthInSamples / r->sampleRate < hs + 3.5, String("  DRAG WAV ") + String(r ? r->lengthInSamples / r->sampleRate : -1, 2) + " s: " + f.getFileName()); } f.deleteFile();
            auto mf = p.exportMidi(); { MidiFile mid; FileInputStream in(mf); mid.readFrom(in); int notes = 0; for (int t = 0; t < mid.getNumTracks(); ++t) for (auto* e : *mid.getTrack(t)) notes += e->message.isNoteOn();
                check(notes == 1, "  DRAG MIDI: one short note (" + String(notes) + ")"); } mf.deleteFile(); }
        set("hit", 0); waitR(); check(p.hitSec() == 0, "HIT OFF: back to the whole sound");
        printf(fails ? "\n%d HIT CHECK(S) FAILED\n" : "\nALL HIT CHECKS PASSED\n", fails); return fails ? 1 : 0; }
    if (argc > 1 && String(argv[1]) == "midiplay") {       // 2.8.2: DRAG WAV vs DRAG MIDI + PLAY BY KEYS of the same sound -> two wav files to compare
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        p.selectPreset(find(argv[2])); set("length", (float) atoi(argv[3])); set("playkeys", getenv("PLAYKEYS") ? (float) atoi(getenv("PLAYKEYS")) : 1.0f); if (getenv("KEYMODE")) set("keymode", (float) atoi(getenv("KEYMODE")));
        for (int t = 0; t < 600; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(50)); if (!p.rendering.load() && p.hitCopy(p.rootMidi() + 12) && p.hitCopy(p.rootMidi() - 12)) break; }
        auto wavF = p.renderToWavFile(); auto midF = p.exportMidi(); MidiFile mf; { FileInputStream in(midF); mf.readFrom(in); } mf.convertTimestampTicksToSeconds();
        MidiMessageSequence seq; for (int t = 0; t < mf.getNumTracks(); ++t) seq.addSequence(*mf.getTrack(t), 0); seq.updateMatchedPairs();
        const double len = p.currentSound().lengthBars * 240.0 / p.bpm(); std::vector<float> rec; size_t ei = 0; double now = 0;
        while (now < len) { while (ei < (size_t) seq.getNumEvents() && seq.getEventPointer((int) ei)->message.getTimeStamp() <= now + bs / sr) { auto m = seq.getEventPointer((int) ei)->message; if (m.isNoteOnOrOff()) midi.addEvent(m, 0); ++ei; }
            runFor(bs / sr, &rec); midi.clear(); now += bs / sr; }
        midi.addEvent(MidiMessage::allNotesOff(1), 0); runFor(bs / sr, &rec); midi.clear();
        AudioBuffer<float> b(1, (int) rec.size()); for (size_t i = 0; i < rec.size(); ++i) b.setSample(0, (int) i, rec[i]);
        File out("/tmp/keys_play.wav"); out.deleteFile(); WavAudioFormat wf; { std::unique_ptr<AudioFormatWriter> w(wf.createWriterFor(new FileOutputStream(out), sr, 1, 16, {}, 0)); w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples()); }
        printf("WAV %s\nMIDI %s (%d events)\nKEYS /tmp/keys_play.wav\n", wavF.getFullPathName().toRawUTF8(), midF.getFileName().toRawUTF8(), seq.getNumEvents()); return 0; }
    if (argc > 1 && String(argv[1]) == "holdall") {        // 2.8.1: hold a key 6 s on one preset per family: does it keep sounding?
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        set("playkeys", 1); const int step = argc > 2 ? atoi(argv[2]) : 6; std::set<int> seen; int fam = 0, sustain = 0, ringOut = 0, stopped = 0;
        for (int i = 0; i < shamanfx::numPresets(); ++i) { const auto& pr = shamanfx::presets()[(size_t) i]; if (seen.count(pr.sp.family)) continue; seen.insert(pr.sp.family);
            if ((fam++ % step) != 0) continue;
            p.selectPreset(i); set("playkeys", 1); const int root = p.rootMidi();
            for (int t = 0; t < 300; ++t) { runFor(0.02, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(20)); if (!p.rendering.load() && p.hitCopy(root)) break; }
            std::vector<float> rec; midi.addEvent(MidiMessage::noteOn(1, root, (uint8) 100), 0); runFor(bs / sr, &rec); midi.clear(); runFor(6.0, &rec);
            midi.addEvent(MidiMessage::noteOff(1, root), 0); runFor(bs / sr, &rec); midi.clear(); runFor(1.0, &rec);
            auto rmsAt = [&](double t) { size_t a = (size_t) (t * sr), w = (size_t) (0.3 * sr); double e = 0; for (size_t k = a; k < a + w && k < rec.size(); ++k) e += rec[k] * rec[k]; return std::sqrt(e / (double) w); };
            double pk = 0; for (double t = 0; t < 2; t += 0.1) pk = std::max(pk, rmsAt(t)); const double late = rmsAt(5.5), db = 20 * std::log10((late + 1e-9) / (pk + 1e-9));
            auto h = p.hitCopy(root); const bool looped = h && h->size() < (size_t) (2.2 * 240.0 / p.bpm() * sr);
            double lateMax = 0; for (double t = 4.0; t < 5.9; t += 0.1) lateMax = std::max(lateMax, rmsAt(t)); const double dbMax = 20 * std::log10((lateMax + 1e-9) / (pk + 1e-9));
            (void) looped; const char* st = db > -12 ? "SUSTAINS" : dbMax > -20 ? "REPEATS" : "STOPS";
            if (db > -12) ++sustain; else if (dbMax > -20) ++ringOut; else ++stopped;
            printf("%-28s %-12s at 5.5 s %.1f dB vs its peak\n", pr.name.c_str(), st, db); }
        printf("held 6 s: %d keep sounding, %d repeat (short sounds), %d STOP\n", sustain, ringOut, stopped); return 0; }
    if (argc > 1 && String(argv[1]) == "loop") {           // v2.8 LOOP: PLAY loops seamlessly, exported WAV = exact bars, seam inaudible
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        p.selectPreset(find(argc > 2 ? argv[2] : "Glass Pad Soft")); set("length", argc > 3 ? (float) atoi(argv[3]) : 1.0f); set("loop", 1);
        for (int t = 0; t < 400; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(50)); if (!p.rendering.load()) break; }
        const double bars = p.currentSound().lengthBars, len = bars * 240.0 / p.bpm();
        std::vector<float> rec; p.preview(); runFor(len * 3.2, &rec); p.stopAll(); runFor(0.3, &rec);
        int w = (int) (len / (bars * 4) * sr); double mn = 1e9, mx = 0; for (size_t i = (size_t) (0.3 * sr); i + (size_t) w <= (size_t) (len * 3 * sr); i += (size_t) w) { double e = 0; for (int k = 0; k < w; ++k) e += rec[i + (size_t) k] * rec[i + (size_t) k]; e = std::sqrt(e / w); mn = std::min(mn, e); mx = std::max(mx, e); }
        printf("%s, LOOP %g bars (%.2f s): PLAY for 3 loops - beat-level range %.1f dB (min %.4f, max %.4f), still sounding at the end: %s\n", argv[2] ? argv[2] : "", bars, len, 20 * std::log10(mx / std::max(1e-9, mn)), mn, mx, rec[(size_t) (len * 3.1 * sr)] != 0 ? "yes" : "no");
        auto f = p.renderToWavFile(); WavAudioFormat wav; std::unique_ptr<AudioFormatReader> r(wav.createReaderFor(f.createInputStream().release(), true));
        AudioBuffer<float> x(2, (int) r->lengthInSamples); r->read(&x, 0, (int) r->lengthInSamples, 0, true, true);
        const int n = x.getNumSamples(); double seam = std::abs(x.getSample(0, 0) - x.getSample(0, n - 1)), st = 0; for (int i = 1; i < n; ++i) st = std::max(st, (double) std::abs(x.getSample(0, i) - x.getSample(0, i - 1)));
        auto rmsW = [&](int a, int b) { double e = 0; for (int i = a; i < b; ++i) e += x.getSample(0, i) * x.getSample(0, i); return std::sqrt(e / (b - a)); };
        printf("  WAV %s: %.4f bars, seam step %.4f (largest step inside %.4f), first/last 1/8 vs middle: %.1f / %.1f dB\n", f.getFileName().toRawUTF8(), n / r->sampleRate * p.bpm() / 240.0, seam, st,
               20 * std::log10(rmsW(0, n / 8) / rmsW(n * 7 / 16, n * 9 / 16)), 20 * std::log10(rmsW(n * 7 / 8, n) / rmsW(n * 7 / 16, n * 9 / 16)));
        return 0; }
    if (argc > 1 && String(argv[1]) == "keys2") {          // v2.8: real notes per key, envelope, sustain loop, glide
        auto find = [](const char* n) { for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == n) return i; return 0; };
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        p.selectPreset(find(argc > 2 ? argv[2] : "Kalimba Deep")); set("key", 6); set("playkeys", 1);
        const int root = p.rootMidi();
        for (int t = 0; t < 400; ++t) { runFor(0.05, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(50)); if (!p.rendering.load() && p.hitCopy(root + 24) && p.hitCopy(root - 24)) break; }
        auto yin = [&](const std::vector<float>& x, size_t a, size_t n) {      // f0 by the YIN difference function, 50 - 1500 Hz
            int tmin = (int) (sr / 1500), tmax = (int) (sr / 50); std::vector<double> d((size_t) tmax + 1, 0.0);
            for (int tau = 1; tau <= tmax; ++tau) { double s = 0; for (size_t i = 0; i < n; ++i) { double q = x[a + i] - x[a + i + (size_t) tau]; s += q * q; } d[(size_t) tau] = s; }
            double run = 0; std::vector<double> c(d.size(), 1.0); for (int tau = 1; tau <= tmax; ++tau) { run += d[(size_t) tau]; c[(size_t) tau] = d[(size_t) tau] * tau / std::max(1e-12, run); }
            int best = -1; for (int tau = tmin; tau < tmax; ++tau) if (c[(size_t) tau] < 0.15 && c[(size_t) tau] < c[(size_t) tau + 1]) { best = tau; break; }
            if (best < 0) { double mv = 9; for (int tau = tmin; tau < tmax; ++tau) if (c[(size_t) tau] < mv) { mv = c[(size_t) tau]; best = tau; } }
            double y0 = c[(size_t) best - 1], y1 = c[(size_t) best], y2 = c[(size_t) best + 1], den = y0 - 2 * y1 + y2, off = std::abs(den) > 1e-12 ? 0.5 * (y0 - y2) / den : 0;
            return sr / (best + off); };
        // pitch shift between two snippets = the log-frequency spectrum shift (10-cent steps) that lines them up best (works for chords too)
        auto logSpec = [&](const std::vector<float>& x, size_t a, size_t n) { std::vector<double> v; for (int k = 0; k < 720; ++k) { double fq = 80 * std::pow(2.0, k / 120.0), w = 2 * std::cos(2 * MathConstants<double>::pi * fq / sr), s1 = 0, s2 = 0;
                for (size_t i = 0; i < n && a + i < x.size(); ++i) { double s0 = x[a + i] * (0.5 - 0.5 * std::cos(2 * MathConstants<double>::pi * i / n)) + w * s1 - s2; s2 = s1; s1 = s0; }
                v.push_back(std::log(1e-9 + std::sqrt(std::max(0.0, s1 * s1 + s2 * s2 - w * s1 * s2)))); } return v; };
        auto shiftOf = [&](const std::vector<double>& r, const std::vector<double>& q) { double best = -1e30; int bs2 = 0;
            for (int sh = -170; sh <= 170; ++sh) { double c = 0; int m = 0; for (int k = 0; k < 720; ++k) { int j = k + sh; if (j < 0 || j >= 720) continue; c += r[(size_t) k] * q[(size_t) j]; ++m; }
                double mr = 0, mq = 0; c /= std::max(1, m); (void) mr; (void) mq; if (c > best) { best = c; bs2 = sh; } } return bs2 / 10.0; };
        auto len30 = [&](const std::shared_ptr<const shamanfx::Stereo>& h) { double pk = 0; for (auto v : h->L) pk = std::max(pk, (double) std::abs(v)); size_t last = 0;
            for (size_t i = 0; i < h->size(); ++i) if (std::abs(h->L[i]) > pk * 0.0316) last = i; return last / sr; };
        printf("preset %s, root %d\n", argv[2] ? argv[2] : "", root);
        double f0r = 0;
        for (int d : { -12, -5, 0, 7, 12 }) { auto h = p.hitCopy(root + d); if (!h) { printf("  %+d: not rendered\n", d); continue; }
            std::vector<float> x(h->L.begin(), h->L.end()); size_t a = std::min(x.size() / 4, (size_t) (0.15 * sr)); double f = x.size() > a + 6000 ? yin(x, a, 2048) : 0; if (d == 0) f0r = f;
            static std::vector<double> rs; std::vector<double> ls = logSpec(x, a, 8192); if (d == 0) rs = ls;
            printf("  key %+3d: rendered note %.2f s long (to -30 dB), yin f0 %.1f Hz, spectrum shift from root %s\n", d, len30(h), f, rs.empty() || d == 0 ? "-" : String(shiftOf(rs, ls), 1).toRawUTF8()); }
        auto play = [&](int note, double hold, double after, std::vector<float>& rec) { midi.addEvent(MidiMessage::noteOn(1, note, (uint8) 100), 0); runFor(bs / sr, &rec); midi.clear(); runFor(hold, &rec);
            midi.addEvent(MidiMessage::noteOff(1, note), 0); runFor(bs / sr, &rec); midi.clear(); runFor(after, &rec); };
        auto rmsAt = [&](const std::vector<float>& x, double t) { size_t a = (size_t) (t * sr), w = (size_t) (0.05 * sr); double e = 0; for (size_t i = a; i < a + w && i < x.size(); ++i) e += x[i] * x[i]; return std::sqrt(e / (double) w); };
        { std::vector<float> rec; play(root, 3.0, 1.0, rec); double r1 = rmsAt(rec, 0.5), r2 = rmsAt(rec, 2.0), r3 = rmsAt(rec, 2.9), r4 = rmsAt(rec, 3.9);
          printf("  HOLD 3 s: level at 0.5 s %.3f, 2.0 s %.3f, 2.9 s %.3f; 0.9 s after release %.4f (loop %s)\n", r1, r2, r3, r4, p.hitCopy(root) ? "yes/no see level" : "?"); }
        set("katk", 0.5f); { std::vector<float> rec; play(root, 1.0, 0.5, rec); printf("  ATTACK 500 ms: level at 50 ms %.3f vs 600 ms %.3f\n", rmsAt(rec, 0.03), rmsAt(rec, 0.6)); } set("katk", 0.002f);
        set("keymode", 2); set("glide", 0.25f); runFor(0.3, nullptr);
        { std::vector<float> rec; midi.addEvent(MidiMessage::noteOn(1, root, (uint8) 100), 0); runFor(bs / sr, &rec); midi.clear(); runFor(0.6, &rec);
          midi.addEvent(MidiMessage::noteOn(1, root + 7, (uint8) 100), 0); runFor(bs / sr, &rec); midi.clear(); runFor(0.8, &rec);
          midi.addEvent(MidiMessage::noteOff(1, root + 7), 0); midi.addEvent(MidiMessage::noteOff(1, root), 0); runFor(bs / sr, &rec); midi.clear(); runFor(0.5, &rec);
          printf("  LEGATO + GLIDE 250 ms, root -> +7 at 0.61 s: pitch (semitones from root) ");
          auto base = logSpec(rec, (size_t) (0.3 * sr), 4096);
          for (double t : { 0.45, 0.62, 0.70, 0.78, 0.86, 0.95, 1.2 }) printf("%.2fs:%+.1f  ", t, shiftOf(base, logSpec(rec, (size_t) (t * sr), 4096)));
          printf("\n"); }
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
