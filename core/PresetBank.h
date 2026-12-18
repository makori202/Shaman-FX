// SHAMAN FX factory presets. The ORDER is permanent: the plugin saves presets by index.
// Add new presets only at the END of each list.
#pragma once
#include "PsyGen.h"
#include <string>

namespace shamanfx {

struct Preset { std::string name; std::string shortName; int category; SoundParams sp; };   // category: see shamanfx::Category

inline const std::vector<Preset>& presets() {
    static const std::vector<Preset> bank = [] {
        std::vector<Preset> v;
        // Ear candy: 8 characters per family, from gentle to twisted, across the scales of each style.
        struct C { const char* n; double psych; int scale; bool sub; double tone, space; int len; };
        const C chars[] = {
            { "Gentle",   0.20, Minor,            false, 0.55, 0.40, 2 },
            { "Floating", 0.40, Dorian,           false, 0.60, 0.65, 2 },   // progressive
            { "Deep",     0.60, Phrygian,         false, 0.50, 0.55, 2 },   // full-on
            { "Goa",      0.70, PhrygianDominant, false, 0.65, 0.50, 2 },   // goa
            { "Oriental", 0.60, HarmonicMinor,    false, 0.60, 0.50, 2 },   // goa
            { "Dark",     0.75, Locrian,          false, 0.40, 0.60, 2 },   // dark / forest
            { "Twisted",  0.92, HungarianMinor,   false, 0.70, 0.70, 2 },   // dark / forest
            { "Sub",      0.50, Phrygian,         true,  0.50, 0.45, 2 },
        };
        for (int f = 0; f < FirstTransition; ++f)
            for (int c = 0; c < 8; ++c) {
                SoundParams sp; sp.family = f; sp.psych = chars[c].psych; sp.scale = chars[c].scale; sp.sub = chars[c].sub;
                sp.tone = chars[c].tone; sp.space = chars[c].space; sp.lengthBars = chars[c].len; sp.seed = 100 + f * 8 + c;
                v.push_back({ std::string(familyName(f)) + " " + chars[c].n, chars[c].n, 0, sp });
            }
        // Risers & impacts: 5 each.
        struct T { const char* n; double psych; int len; double tone, space; };
        const T risers[] = { { "4 Bars", 0.3, 4, 0.6, 0.4 }, { "8 Bars", 0.4, 8, 0.6, 0.4 }, { "16 Bars", 0.4, 16, 0.6, 0.4 },
                             { "8 Bars Psych", 0.85, 8, 0.7, 0.55 }, { "8 Bars Dark", 0.6, 8, 0.3, 0.5 } };
        const T hits[]   = { { "Short", 0.2, 1, 0.5, 0.3 }, { "Long", 0.4, 2, 0.5, 0.5 }, { "Big", 0.7, 2, 0.6, 0.6 },
                             { "Psych", 0.9, 2, 0.7, 0.7 }, { "Dark", 0.5, 2, 0.25, 0.5 } };
        for (int f = FirstTransition; f < FirstDark; ++f) {
            bool hit = (f == BoomImpact || f == SubDrop || f == CrashImpact || f == Downlifter);
            for (int c = 0; c < 5; ++c) { const T& t = hit ? hits[c] : risers[c];
                SoundParams sp; sp.family = f; sp.psych = t.psych; sp.lengthBars = t.len; sp.tone = t.tone; sp.space = t.space;
                sp.scale = Phrygian; sp.seed = 500 + f * 5 + c;
                v.push_back({ std::string(familyName(f)) + " " + t.n, t.n, categoryOf(f), sp }); }
        }
        // Dark (v1.1): 8 characters per family. Appended at the end so saved preset numbers never change.
        const C dark[] = {
            { "Shadow",  0.25, Minor,            false, 0.45, 0.45, 2 },
            { "Deep",    0.45, Phrygian,         false, 0.40, 0.55, 2 },
            { "Ritual",  0.55, PhrygianDominant, false, 0.50, 0.60, 2 },
            { "Forest",  0.65, Locrian,          false, 0.35, 0.60, 2 },
            { "Abyss",   0.70, HungarianMinor,   false, 0.30, 0.70, 4 },
            { "Evil",    0.85, Locrian,          false, 0.45, 0.50, 2 },
            { "Twisted", 0.95, HungarianMinor,   false, 0.55, 0.65, 2 },
            { "Sub",     0.50, Phrygian,         true,  0.40, 0.45, 2 },
        };
        for (int f = FirstDark; f < FirstJungle; ++f)
            for (int c = 0; c < 8; ++c) {
                SoundParams sp; sp.family = f; sp.psych = dark[c].psych; sp.scale = dark[c].scale; sp.sub = dark[c].sub;
                sp.tone = dark[c].tone; sp.space = dark[c].space; sp.lengthBars = dark[c].len; sp.seed = 900 + f * 8 + c;
                v.push_back({ std::string(familyName(f)) + " " + dark[c].n, dark[c].n, 2, sp });
            }
        // v1.2 categories (Jungle, Tribal, Sci-Fi, Arps & Stabs, Atmos, Psy Perc): 8 characters per family. Appended at the end.
        const C more[] = {
            { "Soft",     0.20, Minor,            false, 0.55, 0.40, 2 },
            { "Flow",     0.40, Dorian,           false, 0.60, 0.60, 2 },
            { "Deep",     0.55, Phrygian,         false, 0.45, 0.55, 2 },
            { "Goa",      0.65, PhrygianDominant, false, 0.65, 0.50, 2 },
            { "Oriental", 0.60, HarmonicMinor,    false, 0.60, 0.50, 2 },
            { "Dark",     0.75, Locrian,          false, 0.40, 0.60, 2 },
            { "Wild",     0.95, HungarianMinor,   false, 0.70, 0.65, 2 },
            { "Long",     0.50, Phrygian,         false, 0.50, 0.55, 4 },
        };
        for (int f = FirstJungle; f < FirstV13; ++f)
            for (int c = 0; c < 8; ++c) {
                SoundParams sp; sp.family = f; sp.psych = more[c].psych; sp.scale = more[c].scale; sp.sub = more[c].sub;
                sp.tone = more[c].tone; sp.space = more[c].space; sp.lengthBars = more[c].len; sp.seed = 1300 + f * 8 + c;
                v.push_back({ std::string(familyName(f)) + " " + more[c].n, more[c].n, categoryOf(f), sp });
            }
        // v1.3 (Jungle+, Forest, Rain & Water, Dark+, Underwater, Mystic India): 8 characters per family. Appended at the end.
        for (int f = FirstV13; f < FirstV14; ++f) {
            const C* ch = categoryOf(f) == CatDark ? dark : more;
            for (int c = 0; c < 8; ++c) {
                SoundParams sp; sp.family = f; sp.psych = ch[c].psych; sp.scale = ch[c].scale; sp.sub = ch[c].sub;
                sp.tone = ch[c].tone; sp.space = ch[c].space; sp.lengthBars = ch[c].len; sp.seed = 2000 + f * 8 + c;
                v.push_back({ std::string(familyName(f)) + " " + ch[c].n, ch[c].n, categoryOf(f), sp });
            }
        }
        // v1.4 Animals: 8 characters per family. Appended at the end.
        for (int f = FirstV14; f < FirstV15; ++f)
            for (int c = 0; c < 8; ++c) {
                SoundParams sp; sp.family = f; sp.psych = more[c].psych; sp.scale = more[c].scale; sp.sub = more[c].sub;
                sp.tone = more[c].tone; sp.space = more[c].space; sp.lengthBars = more[c].len; sp.seed = 3000 + f * 8 + c;
                v.push_back({ std::string(familyName(f)) + " " + more[c].n, more[c].n, categoryOf(f), sp });
            }
        // v1.5: more monkeys (8 characters), and risers / impacts / downlifters (5 versions each). Appended at the end.
        for (int f = FirstV15; f < HighpassWash; ++f)
            for (int c = 0; c < 8; ++c) {
                SoundParams sp; sp.family = f; sp.psych = more[c].psych; sp.scale = more[c].scale; sp.sub = more[c].sub;
                sp.tone = more[c].tone; sp.space = more[c].space; sp.lengthBars = more[c].len; sp.seed = 4000 + f * 8 + c;
                v.push_back({ std::string(familyName(f)) + " " + more[c].n, more[c].n, categoryOf(f), sp });
            }
        for (int f = HighpassWash; f < FirstV16; ++f)
            for (int c = 0; c < 5; ++c) { const T& t = isRiser(f) ? risers[c] : hits[c];
                SoundParams sp; sp.family = f; sp.psych = t.psych; sp.lengthBars = t.len; sp.tone = t.tone; sp.space = t.space;
                sp.scale = Phrygian; sp.seed = 4500 + f * 5 + c;
                v.push_back({ std::string(familyName(f)) + " " + t.n, t.n, categoryOf(f), sp }); }
        // v1.6 Voices: 8 characters per family. Appended at the end.
        for (int f = FirstV16; f < FirstV20; ++f)
            for (int c = 0; c < 8; ++c) {
                SoundParams sp; sp.family = f; sp.psych = more[c].psych; sp.scale = more[c].scale; sp.sub = more[c].sub;
                sp.tone = more[c].tone; sp.space = more[c].space; sp.lengthBars = more[c].len; sp.seed = 5000 + f * 8 + c;
                v.push_back({ std::string(familyName(f)) + " " + more[c].n, more[c].n, categoryOf(f), sp });
            }
        // v2.0: Voices+, Zaps, Psy Classics. 8 characters per family. Appended at the end.
        for (int f = FirstV20; f < FirstV22; ++f)
            for (int c = 0; c < 8; ++c) {
                SoundParams sp; sp.family = f; sp.psych = more[c].psych; sp.scale = more[c].scale; sp.sub = more[c].sub;
                sp.tone = more[c].tone; sp.space = more[c].space; sp.lengthBars = more[c].len; sp.seed = 6000 + f * 8 + c;
                v.push_back({ std::string(familyName(f)) + " " + more[c].n, more[c].n, categoryOf(f), sp });
            }
        // v2.2: field-recording families. 8 characters each. Appended at the end.
        for (int f = FirstV22; f < FirstV23; ++f)
            for (int c = 0; c < 8; ++c) {
                SoundParams sp; sp.family = f; sp.psych = more[c].psych; sp.scale = more[c].scale; sp.sub = more[c].sub;
                sp.tone = more[c].tone; sp.space = more[c].space; sp.lengthBars = more[c].len; sp.seed = 7000 + f * 8 + c;
                v.push_back({ std::string(familyName(f)) + " " + more[c].n, more[c].n, categoryOf(f), sp });
            }
        // v2.3: live instruments. 8 characters each. Appended at the end.
        for (int f = FirstV23; f < FirstV24A; ++f)
            for (int c = 0; c < 8; ++c) {
                SoundParams sp; sp.family = f; sp.psych = more[c].psych; sp.scale = more[c].scale; sp.sub = false;
                sp.tone = more[c].tone; sp.space = more[c].space; sp.lengthBars = more[c].len; sp.seed = 8000 + f * 8 + c;
                v.push_back({ std::string(familyName(f)) + " " + more[c].n, more[c].n, categoryOf(f), sp });
            }
        // v2.4 batch A: Tribal, Sci-Fi, Zaps, Machines: 8 characters each. Appended at the end.
        for (int f = FirstV24A; f <= McJetFlyby; ++f)
            for (int c = 0; c < 8; ++c) {
                SoundParams sp; sp.family = f; sp.psych = more[c].psych; sp.scale = more[c].scale; sp.sub = more[c].sub;
                sp.tone = more[c].tone; sp.space = more[c].space; sp.lengthBars = more[c].len; sp.seed = 9000 + f * 8 + c;
                v.push_back({ std::string(familyName(f)) + " " + more[c].n, more[c].n, categoryOf(f), sp });
            }
        // v2.4 batch B: 8 characters each. Appended at the end.
        for (int f = ArTrancePluck; f <= RwFountain; ++f)
            for (int c = 0; c < 8; ++c) {
                SoundParams sp; sp.family = f; sp.psych = more[c].psych; sp.scale = more[c].scale; sp.sub = more[c].sub;
                sp.tone = more[c].tone; sp.space = more[c].space; sp.lengthBars = more[c].len; sp.seed = 9500 + f * 8 + c;
                v.push_back({ std::string(familyName(f)) + " " + more[c].n, more[c].n, categoryOf(f), sp });
            }
        // v2.4 batch C: 8 characters each. Appended at the end.
        for (int f = UwSonarDeep; f <= EcSparkles; ++f)
            for (int c = 0; c < 8; ++c) {
                SoundParams sp; sp.family = f; sp.psych = more[c].psych; sp.scale = more[c].scale; sp.sub = more[c].sub;
                sp.tone = more[c].tone; sp.space = more[c].space; sp.lengthBars = more[c].len; sp.seed = 10500 + f * 8 + c;
                v.push_back({ std::string(familyName(f)) + " " + more[c].n, more[c].n, categoryOf(f), sp });
            }
        // v2.15 Animals 2: 8 characters each. Appended at the end.
        for (int f = A2Seagulls; f <= A2Meerkat; ++f)
            for (int c = 0; c < 8; ++c) {
                SoundParams sp; sp.family = f; sp.psych = more[c].psych; sp.scale = more[c].scale; sp.sub = more[c].sub;
                sp.tone = more[c].tone; sp.space = more[c].space; sp.lengthBars = more[c].len; sp.seed = 12000 + f * 8 + c;
                v.push_back({ std::string(familyName(f)) + " " + more[c].n, more[c].n, categoryOf(f), sp });
            }
        // v2.17: Hi-Hats, Shakers, Claps & Snares, Psy Perc 2, Pads, Background Atmos and more risers / zaps / ear candy. 8 characters each, appended.
        // The character is seed % 8 (the engine reads it): perc 0 = one hit; pads 2 High, 3 Low, 4 with SUB.
        {   const C perc[] = { { "Hit", 0.05, Minor, false, 0.95, 0.08, 1 }, { "Tight", 0.05, Minor, false, 0.95, 0.05, 2 }, { "Crisp", 0.05, Minor, false, 1.0, 0.12, 2 },
                               { "Dusty", 0.10, Dorian, false, 0.60, 0.10, 2 }, { "Goa", 0.20, PhrygianDominant, false, 0.85, 0.20, 2 }, { "Dark", 0.10, Phrygian, false, 0.50, 0.15, 2 },
                               { "Psy", 0.55, HungarianMinor, false, 0.90, 0.30, 2 }, { "Long", 0.10, Phrygian, false, 0.85, 0.15, 4 } };
            const C pads[] = { { "Clean", 0.10, Minor, false, 0.75, 0.45, 4 }, { "Warm", 0.20, Dorian, false, 0.55, 0.50, 4 }, { "High", 0.20, Minor, false, 0.85, 0.55, 4 },
                               { "Low", 0.20, Phrygian, false, 0.45, 0.45, 4 }, { "Sub", 0.15, Minor, true, 0.55, 0.45, 4 }, { "Dark", 0.30, Phrygian, false, 0.35, 0.55, 4 },
                               { "Psy", 0.70, PhrygianDominant, false, 0.65, 0.60, 4 }, { "Long", 0.25, HarmonicMinor, false, 0.60, 0.55, 8 } };
            const C atmos[] = { { "Far", 0.20, Minor, false, 0.50, 0.60, 4 }, { "Deep", 0.30, Phrygian, false, 0.40, 0.55, 4 }, { "Airy", 0.20, Dorian, false, 0.80, 0.60, 4 },
                                { "Dark", 0.40, Locrian, false, 0.35, 0.60, 4 }, { "Goa", 0.50, PhrygianDominant, false, 0.60, 0.50, 4 }, { "Wide", 0.30, Minor, false, 0.70, 0.75, 4 },
                                { "Psy", 0.75, HungarianMinor, false, 0.60, 0.60, 4 }, { "Long", 0.30, Phrygian, false, 0.55, 0.60, 8 } };
            const C rise[] = { { "4 Bars", 0.3, Phrygian, false, 0.6, 0.4, 4 }, { "8 Bars", 0.4, Phrygian, false, 0.6, 0.4, 8 }, { "16 Bars", 0.4, Phrygian, false, 0.6, 0.4, 16 },
                               { "8 Bars Psych", 0.85, PhrygianDominant, false, 0.7, 0.55, 8 }, { "8 Bars Dark", 0.6, Phrygian, false, 0.3, 0.5, 8 }, { "4 Bars Bright", 0.3, Minor, false, 0.9, 0.4, 4 },
                               { "16 Bars Psych", 0.85, HungarianMinor, false, 0.7, 0.55, 16 }, { "2 Bars", 0.3, Phrygian, false, 0.6, 0.4, 2 } };
            const C zap[] = { { "Short", 0.2, Phrygian, false, 0.6, 0.3, 1 }, { "Echo", 0.5, Phrygian, false, 0.6, 0.6, 2 }, { "Big", 0.6, PhrygianDominant, false, 0.7, 0.6, 2 },
                              { "Psych", 0.9, HungarianMinor, false, 0.75, 0.7, 2 }, { "Dark", 0.4, Locrian, false, 0.3, 0.5, 2 }, { "Bright", 0.3, Minor, false, 0.95, 0.4, 1 },
                              { "Goa", 0.6, PhrygianDominant, false, 0.65, 0.55, 2 }, { "Dry", 0.2, Minor, false, 0.7, 0.1, 1 } };
            for (int f = HhClosed808; f < NumFamilies; ++f) { const int cat = categoryOf(f);
                const C* t = cat == CatPads ? pads : cat == CatAtmosBG ? atmos : cat == CatRisers ? rise : cat == CatZaps ? zap : cat == CatEarCandy ? more : perc;
                for (int c = 0; c < 8; ++c) { SoundParams sp; sp.family = f; sp.psych = t[c].psych; sp.scale = t[c].scale; sp.sub = t[c].sub;
                    sp.tone = t[c].tone; sp.space = t[c].space; sp.lengthBars = t[c].len; sp.seed = 20000 + f * 8 + c;
                    v.push_back({ std::string(familyName(f)) + " " + t[c].n, t[c].n, cat, sp }); } } }
        return v;
    }();
    return bank;
}
inline int numPresets() { return (int)presets().size(); }
} // namespace shamanfx
