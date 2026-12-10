// Sample-accurate event rendering shared by the plugin and the tests.
#pragma once
#include "AcidEngine.h"
namespace shaman {
struct MidiEv { int offset; int type; int note; int vel; };   // type: 0 note on, 1 note off, 2 all notes off
inline void renderBlock(AcidEngine& e, float* out, int n, const MidiEv* ev, int nev) {
    int k = 0;
    for (int i = 0; i < n; ++i) {
        while (k < nev && ev[k].offset <= i) {
            const MidiEv& m = ev[k++];
            if (m.type == 0) e.noteOn(m.note, m.vel); else if (m.type == 1) e.noteOff(m.note); else e.allNotesOff();
        }
        out[i] = (float) e.renderSample();
    }
}
}
