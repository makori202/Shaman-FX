# SHAMAN FX

Psychedelic sound generator by SHAMAN APE (Yaniv). VST3 for Windows, built by GitHub Actions.
Every sound is synthesised (no samples), in the key of your track and synced to Ableton's tempo.

- **EAR CANDY**: 12 families x 8 characters = 96 presets for the moments when only kick & bass play
  (Bubbles, Lasers, Alien Talk, Acid Squiggle, Phaser Drone, Glitch, UFO, Sonar, Chirps, Metal Pings, Yoy, Shimmer).
  Everything below 250 Hz is filtered out so it never touches kick and bass.
- **DARK** (v1.1): 5 families x 8 = 40 low, heavy presets (Growl, Abyss, Machine, Ghosts, Ritual Gong), filtered below 90 Hz.
- **v1.2**: JUNGLE, TRIBAL, SCI-FI, ARPS & STABS, ATMOS, PSY PERC: 6 categories x 4 families x 8 = 192 presets. Total 373.
- **RISERS & IMPACTS**: 9 families x 5 = 45 presets (Noise / Saw / Siren risers, Snare Roll, Reverse Swell,
  Downlifter, Boom Impact, Sub Drop, Crash Impact). Risers end exactly at the end of their length.
- **VOICES** (v1.6): 10 families x 8 = 80 sung presets, formant-synthesised (glottal pulse + 4 vowel formants): Choir Aah, Choir Phrygian (i - bII - i),
  Dark Ooh, Dark Cluster, Tribe Chant, Monk Om, Call & Response, Overtone Drone, Overtone Melody, Reverse Ghost. Filtered below 110 Hz.
- **v2.0 sounds**: ZAPS (Zap Shot, Zap Snare, Zap Roll fill, Zap Rhythm) and PSY CLASSICS (Goa Sync Sweep, Distorted Squelch, S&H Crawler,
  Vowel Talker, Psy Growl FX, Delay Throw, Ring Crystals, Reverse Tonal Hit), Voices + Overtone Riser and Gated Choir: 14 families x 8 = 112 presets.
  Overtone singing retuned to the acoustics research (focus 1-2 kHz, ~20 Hz bandwidth, second focus ~3 kHz). Total 1342 presets.
- **SHAPE** (v2.0, live): Cytomic-style TPT state-variable filter (LP12/LP24/BP/HP/Notch), cutoff, resonance, drive, tempo-synced LFO
  (6 shapes) and per-note envelope on cutoff, width, reverse. Defaults are a bit-exact bypass. DRAG TO ABLETON exports with SHAPE applied.
- **Browser** (v2.0): search, random, counts. **UI screenshots** are rendered on every CI build (artifact SHAMAN-FX-Screenshots).
- **Controls** (all live while a sound plays): Psych, Tone (instant filter), Space, Volume, Key, Octave (-2..+2), Scale (Minor, Phrygian, Phrygian Dominant, Harmonic Minor,
  Dorian, Locrian, Hungarian Minor, Minor Pentatonic), Length (1-16 bars), Sub, Vary.
- **Play it**: MIDI notes 36-43 = the 8 pads (MiniLab mkII pads 1-8); any other note = the current sound;
  or press DRAG TO ABLETON and drop the WAV on an audio track.
- **Stop / loop**: HOLD mode (default) loops a sound seamlessly while a key or pad is held and stops it on release; ONE SHOT plays it to the end; STOP silences everything; transport stop silences too.
- **Favourites / Hidden** are remembered across all projects.

v2.8: PLAY BY KEYS renders every key as a real note (engine `transpose`), KEYS panel (ADSR, POLY/MONO/LEGATO, glide), LOOP (seamless N-bar loops, `core/Loop.h`), cleaner SHAPE filter, NEW SOUND colour layer for every family, exports never overwrite (Documents/SHAMAN FX/Exports).

Preset order and parameter IDs are permanent. Tests (`tests/test_fx.cpp`) render every preset at 44.1/48/96 kHz on Linux and Windows.
See `INSTALL.he.md`.

## Field recordings (v2.2)
`resources/samples/*.s16` are trimmed mono excerpts of recordings Yaniv supplied from Pixabay (Pixabay Content License: free use in
projects; not to be redistributed as stand-alone files). SHAMAN FX never plays them raw: every family processes them (tuned to the
key, stutters, granular clouds, filters, reverse, tempo gating, space). DRAG TO ABLETON exports the processed result only.
Families: Wolf Howl Shaman, Wolf Pack, Raven Calls, Loon Spirit, Loon Lake, Monkey Laugh Stutter, Monkey Troop (Animals);
Insect Grains, Jungle Laugh Stutter (Jungle); Buried Secrets, Okiku Well, Paranormal, Creepy Depths, Door Knocks, Raven Night (HORROR);
Rotor Sync, Moto Doppler, Heli Rise (MACHINES); Dark Impact Field, Wood Crack Hit, Metal Sheath Hit (Impacts); Swoosh Rise,
Slow Swoosh Rise (Risers); Boing Perc, Page Flip Perc, Ice Steps Groove (Psy Perc); Field Ambience (Atmos). 1558 presets total.

## 2.12
- Live = WAV: sounds render with the preset's own TONE; the TONE knob acts relative to it (it used to low-pass the bright render at ~3.5 kHz). PLAY measured equal to the render in every band, all 22 categories.
- Fix: RES / DRIVE / LFO reset on preset change again (2.11 regression).
- FX rack: RISE (accelerating, rising glitch riser that ends on the bar line, 2-16 bars), 4x-oversampled DRIVE, PHASER CENTER, DELAY DUCK, REVERB PRE-DELAY / LOW CUT / diffusion / modulated FDN, click-free switching with spill-over tails.
- MOTION LFO: destinations (cutoff / volume / pan), straight / dotted / triplet, SYNC / NOTE trigger, SMOOTH, RISE, swing kept inside the audible range.

## 2.12.1
- DRAG WAV keeps DELAY / REVERB tails (extends by whole bars until -60 dB, max +8 bars).
- DRAG MIDI: the single long note is exactly N bars (was 98 %).
- Playback starting in the middle of a long note (Ableton note chase) starts at the matching point of the sound (assumes the note sits on its own length grid).
- Transitions (risers / impacts / downs / zaps) on one note end with the note and never restart by themselves.
- VOLUME moved to the header. CI: tools/comment_guard.py fails the build if code slips into the end of a // comment.

## 2.18.0
- ENVELOPES rebuilt. RELEASE now works on the main sound and the pads too (it was a fixed 0.25-1.5 s unless PLAY BY KEYS was on). Six new automatable curve parameters (v13: kcatk kcdec kcrel fcatk fcdec fcrel; 0 = the old exact shapes, core/Env.h is shared by the engine and the GUI). The graphs are EnvGraph components: drag ATTACK, DECAY + SUSTAIN and RELEASE points, drag the diamonds to bend a segment, double-click = reset, a real time grid, live dots for up to 8 sounding notes, and the filter graph says when it is silent (AMOUNT 0, or the filter fully open). Checked with padsim `envelopes` (RELEASE 100 ms fades in 0.06 s, 1.5 s in 0.97 s; curves order as drawn; dots attack -> decay -> release -> gone; filter decay curve), all other padsim modes and test_fx.

## 2.17.0
- 84 new families x 8 characters = 672 presets (3,942 in all): new categories Hi-Hats (10), Shakers (9), Claps & Snares (10), Psy Perc 2 (15), Pads (14), Background Atmos (14), plus 4 risers, 4 zaps and 4 ear candy. Engine: core/V217.inc; notes in docs/v217-sounds.md. Perc character "Hit" renders one hit (ONE SHOT); pads High / Low / Sub by character. All 672 checked at 22.05 / 44.1 / 96 kHz: no NaN, none silent. Golden extended; the first 3,270 lines unchanged.

## 2.16.1
- PLAY from the middle of a note whose start the plugin never heard (e.g. right after opening the project): the note is taken to sit on the grid of the sound's own length (16 bars: bars 1, 17, 33...) and the sound carries on from there instead of starting from the top. A start the plugin has heard still wins. Limit: a note OFF that grid, with PLAY pressed exactly on its first beat before it was ever heard, starts mid-sound. padsim `dragfix` checks both.

## 2.16.0
- PAD KEYS (new parameter v12 "padkeys", default ON = as before): notes 36-43 (C1-G1, the MiniLab pads) fire the 8 pads. OFF = those notes play the sound like every other key (also with PLAY BY KEYS); the pads still play by mouse. Pads are 8 px narrower to make room. Checked with padsim `padkeys` (12 checks), `risebtn`, `holdall`.

## 2.15.2
- The RISE button now moves the "FX Rise Go" parameter itself (with a host gesture). Ableton only lists the parameters of a plug-in with more than 64 parameters once they are touched, and the button used to bypass the parameter, so RISE could not be automated. Now one press adds it to Ableton's automation list and can be recorded. A riser that finished on its own leaves Go ON; the next press sets it OFF and ON again 120 ms later, so one press always starts it. Checked with padsim `risebtn` (and `rise` unchanged).

## 2.15.1
- Crash fix: with ONE-SHOTS on, picking a category that has no one-shots (Live Instruments, Voices, Sci-Fi, Atmos, Risers, Downlifters) read the first entry of an empty family list and crashed the host (found from Ableton's crash dump: null read in Panel::setTab). Those categories are now dimmed and show an empty list. Snapshot tool runs ONE-SHOTS through every category (2.15.0 segfaults there, 2.15.1 passes).

## 2.15.0
- Animals 2 (new category, 67 families x 8 = 536 presets): every animal of Animals rebuilt with a real vocal model (larynx source with jitter / shimmer / subharmonics / chaos through formants set by vocal-tract length; two-voice syrinx for birds; pulse trains for insects and frogs) plus 40 new animals (big cats, bear, deer, elk, farm animals, dog, coyote, fox, cat, gorilla, hippo, sea lion, camel, owls, rooster, goose, duck, crane, cockatoo, toucan, kingfisher, potoo, bittern, nightjar, peepers, tokay, alligator, katydid, bees, humpback, orca, meerkat). The old Animals stay as they are. Research: docs/animals2-research.md.
- HIT (SOURCE, parameter version 11): any sound as a short one-shot - its first event, 1/16 to 2 beats, with its own tail, -1 dB peak. PLAY, keys, DRAG WAV (short file) and DRAG MIDI (one note) all use it.
- ONE-SHOTS (browser): shows only natural one-shots (tagged by tools/tagpresets.cpp into core/PresetTags.h). Duplicate families (the second Wolf Pack and Monkey Troop in Animals) are hidden unless SHOW HIDDEN.
- Golden fingerprints extended to 3,270 presets; the first 2,734 are unchanged.

## 2.14.3
- DRAG MIDI of an acid / arp line. PLAY BY KEYS off: the clip is one note for the whole sound (the pattern notes each restarted the whole pattern). PLAY BY KEYS on: the MIDI carries the 303's own articulation (short gates, slides that overlap the next note, accents); acid / arp sounds select LEGATO, where each note cuts the one before and only an overlapping note slides - into the new note's own sound, past its attack, so the line keeps its level (POLY let every note ring under the next one).
- padsim acidmidi.

## 2.14.2
- DRAG MIDI of a riser / downlifter / transition: the key no longer cuts the quiet opening of the sound (only hits are trimmed so they speak at once). A 16-bar riser played from MIDI used to slide ~2.5 bars early and end around bar 13; now it follows the DRAG WAV bar for bar.

## 2.14.1
- START / END markers on the SOURCE waveform (like Simpler): drag the gold S / E flags, double-click = whole sound. The marked part is what PLAY, the keys, DRAG WAV (still whole bars, silence after the part) and DRAG MIDI use. New parameters (version 10, appended): sstart, send.
- ONE SHOT + PLAY BY KEYS: a 2-bar note on a 2-bar sound plays it once. A sound longer than a bar no longer restarts by itself when the note is as long as the sound (it repeats only when a key is held past the whole length); a hit no longer plays on into the engine's echo tail past the sound's length; a looping (long) key ends at the sound's length after the note-off instead of looping on.
- ONE SHOT ignores "all notes off" (sent by Ableton e.g. while you edit notes in a playing clip): the sound plays out. STOP / transport stop still stop everything.
- padsim: oneshotclip, markers.

## 2.14.0
- MY SOUNDS: SAVE (header) keeps the sound as you hear it - preset, NEW NOTES / NEW SOUND seeds and every parameter - as a file in Documents/SHAMAN FX/My Sounds. "MY SOUNDS" is the first row of the CATEGORY list (newest first, click = load + preview, X = recycle bin, arrows / RANDOM step through them). Loading never re-selects the preset, so nothing is reset.
- RISE rebuilt as a real build-up: grid-locked stutter of the strongest 1/16 of the bar before (no blind grab, no restarts inside a slot), smooth pitch climb read through band-limited copies (no aliasing grit), BUILD = resonant HP sweep + level +8 dB + noise layer following the sound + swelling wash, STUTTER mix, GAP = silent last half beat before the drop. New parameters (version 9, appended): fxrise_build, fxrise_stut, fxrise_gap.
- DRIVE TAPE / FOLD reports its 48-sample oversampling latency to the host (Ableton delay compensation).
- Tests: test_fxrack RISE grid / build / gap / aliasing; padsim mysound and staterecall (a saved Live set reopens with the same sound).

## 2.13.0
- New sound engine (PsyGen upgrade: category-aware PSYCH layer without pitch wobble on organic sounds, PolyBLEP pulses, cleaner internal reverb, softer plucks/pads). Golden fingerprints regenerated on purpose; all 2,734 presets swept (no NaN, silence, clipping, DC, cut edges).
- 8 MACROS (MiniLab mkII knobs 2-8 + 10, CC 74 71 76 77 93 73 75 18); a macro at 0 changes nothing.
- DUCK SIDECHAIN (optional stereo sidechain input; falls back to the beat after 2 s of silence).
- Mid-note playback remembers each note's real start (survives stop / jump) instead of guessing from the grid.
- DRAG WAV acid metadata includes tail bars; Catmull-Rom key interpolation; TONE high shelf at 6.5 kHz; buffers retired off the audio thread; per-window editor state.

