// SHAMAN FX - field recordings supplied by Yaniv (Pixabay, Pixabay Content License).
// They are never played back raw: every family processes them (pitch to the key, stutter, granular, filters, reverse, space).
// Data: resources/samples/<name>.s16 = mono 16-bit little-endian PCM. The plugin embeds them (BinaryData);
// tests and tools load them from disk with loadSamplesFromDir().
#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <fstream>

namespace shamanfx {
enum SampleId { SmpSwooshBoom, SmpSlowSwoosh, SmpHelicopter, SmpFootsteps, SmpInsect, SmpMonkeyLaugh, SmpGoofyLaugh, SmpWolves, SmpLoons,
                SmpWoodCrack, SmpBuried, SmpOkiku, SmpParanormal, SmpRaven, SmpMotorcycle, SmpDoorKnock, SmpDarkImpact, SmpAmbience,
                SmpCreepy, SmpBoing, SmpPage, SmpSheath, SmpLoon, SmpWolfHowl, SmpMonkeys, NumSamples };
struct SampleInfo { const char* file; double sr; double f0; };   // f0 = measured pitch (0 = unpitched)
inline const SampleInfo& sampleInfo(int id) {
    static const SampleInfo t[NumSamples] = {
        { "swoosh_boom", 32000, 0 }, { "slow_swoosh", 32000, 0 }, { "helicopter", 24000, 0 }, { "footsteps", 24000, 0 }, { "insect", 32000, 0 },
        { "monkey_laugh", 32000, 0 }, { "goofy_laugh", 32000, 0 }, { "wolves", 32000, 351.6 }, { "loons", 32000, 864.9 }, { "wood_crack", 32000, 0 },
        { "buried", 24000, 0 }, { "okiku", 24000, 0 }, { "paranormal", 24000, 0 }, { "raven", 32000, 0 }, { "motorcycle", 32000, 0 },
        { "door_knock", 32000, 0 }, { "dark_impact", 32000, 0 }, { "ambience", 24000, 0 }, { "creepy", 24000, 0 }, { "boing", 32000, 0 },
        { "page", 32000, 0 }, { "sheath", 32000, 0 }, { "loon", 32000, 820.5 }, { "wolf_howl", 32000, 500.0 }, { "monkeys", 32000, 0 } };
    return t[id];
}
struct SampleData { const int16_t* d = nullptr; size_t n = 0; };
inline SampleData& sampleSlot(int id) { static SampleData s[NumSamples]; return s[id]; }
inline void registerSample(int id, const void* bytes, size_t numBytes) { sampleSlot(id) = { static_cast<const int16_t*>(bytes), numBytes / 2 }; }
inline bool loadSamplesFromDir(const std::string& dir) {     // tests / tools (little-endian hosts)
    static std::vector<int16_t> store[NumSamples]; bool ok = true;
    for (int i = 0; i < NumSamples; ++i) {
        std::ifstream f(dir + "/" + sampleInfo(i).file + ".s16", std::ios::binary | std::ios::ate);
        if (!f) { ok = false; continue; }
        size_t bytes = (size_t) f.tellg(); f.seekg(0); store[i].resize(bytes / 2); f.read(reinterpret_cast<char*>(store[i].data()), (std::streamsize) bytes);
        registerSample(i, store[i].data(), bytes);
    }
    return ok;
}
} // namespace shamanfx
