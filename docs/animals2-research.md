# Animals 2 - how the calls are built (research notes, 2.15)

Sources read:
- Source-filter theory for mammal calls: the larynx makes the source (f0 and harmonics), the vocal tract filters it (formants); formant spacing follows vocal-tract length, so bigger animals have lower, closer formants (Reby & McComb, red deer; Charlton & Reby; formant-analysis review, PMC11974057).
- Nonlinear phenomena (subharmonics, biphonation, deterministic chaos, frequency jumps) are everywhere in mammal calls and make roars and screams harsh (Fitch et al. 2002 "Calls out of chaos"; Massenet et al. 2022).
- soundgen (Anikin) parametric synthesis: harmonic source with rolloff, jitter (slow ~50 ms = shaky, ~1 ms = harsh/chaos), shimmer, vibrato, subharmonics (subRatio/subDep), formants from vocal-tract length, breathing noise through the same formants, mouth opening; examples: dog bark (140 ms syllables, sub 60, vocalTract 8 cm), elk bugle (500 -> 1800 Hz, tract 55 cm, very tonal), crocodile-like fry.
- Birdsong: the syrinx has two independent sources ("two-voice" notes), strong AM and FM, trills, near-pure tones filtered by the trachea (Suthers; Greenewalt; Beckers et al.).
- Wolves: howls 1-13 s, f0 roughly 150-900 Hz (Palacios et al. 2007; Passilongo et al.).
- Crickets: 15-20 ms pulses, 3-5 pulses per chirp, ~3-4 chirps/s, carrier ~4.8 kHz (G. bimaculatus). Insects/frogs: pulse rate and grouping carry the identity (SynSing; LN-model papers).
- Elephants: rumbles 12-35 Hz fundamental; trumpets through the trunk.

How it maps to code (core/Animals2.inc): vox() = larynx + 5 formants from tract length + mouth + radiation + gentle saturation and air loss;
syr() = one or two syrinx voices with trill/flutter/rasp; pulses() = gated carrier for insects and frogs. Every animal = its call structure
(syllables, series, rhythm) built from these, pitched in the preset's key/scale, with the first call at the top of the sound.
