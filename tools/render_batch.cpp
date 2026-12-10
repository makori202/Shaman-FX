// Renders a batch of SHAMAN FX sounds to WAV for ear approval.
#include "../core/PsyGen.h"
#include <cstdio>
#include <cstdint>
#include <string>
using namespace shamanfx;
static void writeWav(const std::string& path, const Stereo& s, int sr) {
    FILE* f = fopen(path.c_str(), "wb"); uint32_t n = (uint32_t)s.size(), data = n * 4, riff = 36 + data; uint16_t ch = 2, bits = 16, fmt = 1, ba = 4; uint32_t br = sr * 4, sz = 16, srr = sr;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&sz, 4, 1, f); fwrite(&fmt, 2, 1, f); fwrite(&ch, 2, 1, f);
    fwrite(&srr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
    for (uint32_t i = 0; i < n; ++i) { int16_t l = (int16_t)std::lround(std::clamp(s.L[i], -1.f, 1.f) * 32767), r = (int16_t)std::lround(std::clamp(s.R[i], -1.f, 1.f) * 32767); fwrite(&l, 2, 1, f); fwrite(&r, 2, 1, f); }
    fclose(f);
}
int main(int argc, char** argv) {
    std::string dir = argc > 1 ? argv[1] : "."; Gen g(44100); int idx = 1;
    for (int fam = 0; fam < NumFamilies; ++fam) for (int lvl = 0; lvl < 2; ++lvl) {
        SoundParams p; p.family = fam; p.psych = lvl ? 0.85 : 0.2; p.scale = (fam % 2) ? Phrygian : Minor; p.seed = 3 + fam; p.lengthBars = 2;
        Stereo s = g.render(p);
        double pk = 0; bool bad = false; for (size_t i = 0; i < s.size(); ++i) { if (!std::isfinite(s.L[i]) || !std::isfinite(s.R[i])) bad = true; pk = std::max(pk, (double)std::max(std::fabs(s.L[i]), std::fabs(s.R[i]))); }
        char name[160]; snprintf(name, sizeof name, "%s/FX%02d_%s_%s.wav", dir.c_str(), idx++, familyName(fam), lvl ? "MorePsych" : "LessPsych");
        std::string nm = name; for (auto& c : nm) if (c == ' ') c = '_';
        writeWav(nm, s, 44100); printf("%-55s peak %.2f %s\n", nm.c_str() + dir.size() + 1, pk, bad ? "NaN!" : "");
    }
}
