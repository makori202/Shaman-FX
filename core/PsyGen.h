// SHAMAN FX - psychedelic ear-candy generator. No JUCE: unit-tested and rendered offline for ear approval.
// Every sound is rendered (deterministically from its parameters + seed) into a stereo buffer at the host
// tempo; the plugin plays that buffer when triggered, and can export it as a WAV for drag-and-drop.
#pragma once
#include <vector>
#include <random>
#include <cmath>
#include <algorithm>
#include <functional>
#include <array>
#include "acid/EventRender.h"
#include "Samples.h"            // Yaniv's field recordings (v2.2)   // SHAMAN ACID core (copy) for the Acid Squiggle family

namespace shamanfx {

enum Family { Bubbles, Lasers, AlienTalk, AcidSquiggle, PhaserDrone, Glitch, UFO, Sonar, Chirps, MetalPings, Yoy, Shimmer,
              // --- Risers & Impacts
              NoiseRiser, SawRiser, SirenRiser, SnareRoll, ReverseSwell, Downlifter, BoomImpact, SubDrop, CrashImpact,
              // --- Dark (added v1.1)
              Growl, Abyss, Machine, Ghosts, RitualGong,
              // --- v1.2 (append only)
              Crickets, Frogs, WaterDrops, WoodKnocks,          // Jungle
              Didgeridoo, OmChant, JawHarp, TribalToms,         // Tribal
              DataBleeps, RadioTuning, RobotVoice, Teleport,    // Sci-Fi
              AcidArp, GoaArp, PluckArp, Stabs,                 // Arps & Stabs
              SpacePad, Choir, GrainCloud, Wind,                // Atmos
              TablaPerc, Clangs, Shakers, StutterHits,          // Psy Perc
              // --- v1.3 (append only)
              TreeFrogs, MonkeyCalls, HowlerRoar, TropicalBirds, ParrotSquawk, Cicadas, InsectSwarm, BambooMarimba, LianaCreak, SeedPodShaker, JungleDrumsFar, BullfrogBass,   // Jungle
              OwlHoot, WolfHowl, Woodpecker, BranchSnaps, LeafRustle, CrowCaw, FireCrackle, MushroomPulse,   // Forest
              LightDrizzle, HeavyDownpour, ThunderRoll, RoofDrips, CaveDrips, Stream, Waterfall, RainOnLeaves,   // Rain & Water
              DarkChoir, DemonWhisper, HeartbeatSub, DungeonDrone, ChainsMetal, VoidRumble, HauntedMusicBox, CryptBells, BreathRasp, CoffinCreak,   // Dark
              WhaleSong, DolphinClicks, DeepBubbles, HullGroans, Jellyfish, DeepCurrent,   // Underwater
              TanpuraDrone, SitarBends, TempleBells, ConchShell, Harmonium, Bansuri,   // Mystic India
              // --- v1.4 (append only)
              Seagulls, EagleCry, HawkScreech, RavenCroak, Songbird, Cuckoo, DoveCoo, Peacock, FlockTakeoff, Kookaburra, ElephantTrumpet, LionRoar, HyenaLaugh, WolfPack, Gibbons, ChimpScreams, SnakeRattle, BatSwarm,   // Animals
              // --- v1.5 (append only)
              BaboonBarks, MacaqueChatter, CapuchinSqueaks, OrangutanCall, MonkeyTroop, SpiderMonkey,   // Animals (monkeys)
              HighpassWash, OctaveStack, AcidRiser, TribalBuild, GateRiser, LaserRiser, ChoirRiser, ShepardRiser, PhaserRiser, GranularRiser, SubRiser, TensionDrone, HelicopterRiser, ClapBuild, ReverseHit,   // Risers
              PsyImpact, MetalSlam, ThunderImpact, GlitchHit, CinematicBoom, ZapImpact, BigGong, ClapExplosion, WaterSplash, KickHit, Whoosh, ShoutHit,   // Impacts
              NoiseDown, SawFall, SubBomb, LaserFall, ShepardFall, TapeStop, FilterClose, SpiralDown, WindDown, DropTail,   // Downlifters
              // --- v1.6 (append only)
              ChoirAah, ChoirPhrygian, DarkOoh, DarkCluster, TribeChant, MonkOm, CallResponse, OvertoneDrone, OvertoneMelody, ReverseGhost,   // Voices
              // --- v2.0 (append only)
              OvertoneRiser, GatedChoir,   // Voices
              ZapShot, ZapSnare, ZapRoll, ZapRhythm,   // Zaps
              GoaSyncSweep, DistortedSquelch, SHCrawler, VowelTalker, PsyGrowlFX, DelayThrow, RingCrystals, ReverseTonalHit,   // Psy Classics
              // --- v2.2 field recordings (append only)
              FldWolfHowl, FldWolfPack, FldRaven, FldLoonSpirit, FldLoonLake, FldMonkeyLaughs, FldMonkeyTroop, FldInsectGrains, FldLaughStutter, FldBuried, FldOkiku, FldParanormal, FldCreepy, FldDoorKnocks, FldRavenNight, FldRotorSync, FldMotoDoppler, FldHeliRise, FldDarkImpact, FldWoodCrack, FldMetalHit, FldSwooshRise, FldSlowSwooshRise, FldBoingPerc, FldPagePerc, FldIceSteps, FldAmbience,
              // --- v2.3 live instruments (append only)
              InstSitar, InstTanpura, InstOud, InstKalimba, InstMarimba, InstHandpan, InstSteelDrum, InstGong, InstSingingBowl, InstTabla, InstDarbuka, InstFrameDrum, InstDidgeridoo, InstBansuri, InstJawHarp,
              // --- v2.4 batch A: Tribal, Sci-Fi, Zaps, Machines (append only)
              TrDjembe, TrTalkingDrum, TrLogDrum, TrRitualRattle, TrBoneClacks, TrTaiko, TrSurdo, TrOceanDrum, TrBullroarer, TrRainstick, TrUdu, SfComputer, SfScanner, SfWarpEngine, SfLaserBattle, SfForceField, SfTractorBeam, SfMorse, SfSatellite, SfGlitchComms, SfHyperspace, SfAlarm, ZpFM, ZpNoise, ZpLaserStack, ZpPingPong, ZpEchoRise, ZpReverse, ZpBit, ZpSub, ZpChirp, ZpBurst, ZpMetal, McFactory, McServo, McDrill, McSteam, McConveyor, McEngineIdle, McTurbine, McTrain, McTypewriter, McHydraulic, McHum, McJetFlyby,
              // --- v2.4 batch B (append only)
              ArTrancePluck, ArSync, ArFMBell, ArSupersawStab, ArRaveOrgan, ArChordPluck, ArOctaveBounce, ArSquareLead, ArPumpStabs, ArEchoes, ArPhrygianRun, AtDarkDrone, AtShimmerPad, AtEvolvingPad, AtBreathPad, AtCosmicWash, AtDreamStrings, AtSubDrone, AtGlassPad, AtTidePad, AtNightAir, PcRimClicks, PcTomRolls, PcMetalTicks, PcWoodBlocks, PcSnapClaps, PcHatShuffle, PcConga, PcGlitchPerc, FoNightingale, FoCuckoo, FoTreeCreak, FoPineWind, FoFireflies, FoDeerSteps, FoForestDrone, RwTinRoof, RwPuddles, RwOceanWaves, RwRiverRocks, RwDripDelay, RwStormWind, RwFountain,
              // --- v2.4 batch C (append only)
              UwSonarDeep, UwSubmarine, UwBubbleStream, UwCoralClicks, UwAbyss, UwWhaleLow, UwPressure, UwKelp, UwDive, InKeherwa, InJhala, InShehnai, InSantoor, InGhungroo, InManjira, InMantraDrone, InAlaap, InVeena, DnSawDive, DnNoiseFall, DnBubbleDown, DnChoirFall, VoFemaleChoir, VoChantPulse, VoSoprano, PcDopplerFly, PcBufferStutter, PcTranceGatePad, PcAcidRun, PcHoover, PcReeseGrowl, PcGoaLeadRiff, HrHeartbeat, HrMusicBox, HrHauntedDrone, HrMetalScrape, HrGhostHowl, HrClockEcho, HrChains, HrHorrorStabs, HrTheremin, EcBloops, EcSpiralPings, EcSparkles,
              // --- v2.15 Animals 2 (append only): every animal of Animals rebuilt with a real vocal model, plus 40 new animals
              A2Seagulls, A2EagleCry, A2HawkScreech, A2Raven, A2Songbird, A2Cuckoo, A2DoveCoo, A2Peacock, A2FlockTakeoff, A2Kookaburra, A2ElephantTrumpet, A2LionRoar, A2HyenaLaugh, A2WolfHowl, A2WolfPack, A2Gibbons, A2ChimpScreams, A2SnakeRattle, A2BatSwarm, A2BaboonBarks, A2MacaqueChatter, A2CapuchinSqueaks, A2OrangutanCall, A2MonkeyTroop, A2SpiderMonkey, A2Loon, A2MonkeyLaugh, A2TigerRoar, A2LeopardSaw, A2JaguarGrunt, A2BearGrowl, A2RedDeerRoar, A2ElkBugle, A2HorseWhinny, A2DonkeyBray, A2CowMoo, A2GoatBleat, A2SheepBaa, A2PigGrunt, A2DogBark, A2CoyoteYips, A2FoxScream, A2CatMeow, A2GorillaHoots, A2HippoLaugh, A2SeaLionBark, A2CamelGroan, A2HornedOwl, A2BarnOwl, A2Rooster, A2GooseHonk, A2DuckQuack, A2CraneBugle, A2Cockatoo, A2Toucan, A2Kingfisher, A2Potoo, A2Bittern, A2Nightjar, A2SpringPeepers, A2TokayGecko, A2AlligatorBellow, A2Katydid, A2BeeSwarm, A2Humpback, A2OrcaWhistles, A2Meerkat,
              HhClosed808, HhClosedTight, HhClosedPsy, HhOpen808, HhOpenNoise, HhOpenSizzle, HhRolls, HhPedal, HhRide, HhGroove, ShShaker16, ShEgg, ShSwing, ShMaraca, ShCabasa, ShTambourine, ShCaxixi, ShTriplets, ShPingPong, ClClap808, ClClapTight, ClClapBig, ClSnap, ClSnarePsy, ClSnareTight, ClRimshot, ClClapStack, ClSnareFill, ClClapFlam, P2Cajon, P2Bongos, P2Congas, P2TomsPsy, P2Cowbell, P2Claves, P2WoodTuned, P2StickClicks, P2Timbale, P2MetalFM, P2ZapPerc, P2FloorToms, P2Clicks, P2Triangle, P2Agogo, PdSaw, PdPwm, PdClean, PdString, PdChoir, PdGlass, PdHollow, PdOrgan, PdBreath, PdMorph, PdDream, PdGoaSweep, PdShimmer, PdDark, AbSpaceDrift, AbMountainWind, AbDeepHum, AbCosmicDust, AbCaveAir, AbChoirHaze, AbRadioGhosts, AbAlienPlanet, AbFarOcean, AbTempleAir, AbDesertNight, AbTensionBed, AbGrainCloud, AbPsySwirl, XrWashRiser, XrSupersawRiser, XrShepardRiser, XrSnareBuild, XzFmZap, XzLaserDown, XzStereoPew, XzBitZap, XeRubberBlips, XeGlitchChirps, XeDroplets, XeBloops2,   // v2.17
              NumFamilies };
constexpr int FirstTransition = NoiseRiser, FirstDark = Growl, FirstJungle = Crickets, FirstV13 = TreeFrogs, FirstV14 = Seagulls, FirstV15 = BaboonBarks, FirstV16 = ChoirAah, FirstV20 = OvertoneRiser, FirstV22 = FldWolfHowl, FirstV23 = InstSitar, FirstV24A = TrDjembe;
enum Category { CatEarCandy, CatRisers, CatDark, CatJungle, CatTribal, CatSciFi, CatArps, CatAtmos, CatPerc, CatForest, CatRain, CatOcean, CatIndia, CatAnimals, CatImpacts, CatDowns, CatVoices, CatZaps, CatClassics, CatHorror, CatMachines, CatInstruments, CatAnimals2, CatHats, CatShakers, CatClaps, CatPerc2, CatPads, CatAtmosBG, NumCategories };
inline int categoryOf(int f) {
    if (f >= HhClosed808) { if (f < ShShaker16) return CatHats; if (f < ClClap808) return CatShakers; if (f < P2Cajon) return CatClaps; if (f < PdSaw) return CatPerc2;   // v2.17
        if (f < AbSpaceDrift) return CatPads; if (f < XrWashRiser) return CatAtmosBG; if (f < XzFmZap) return CatRisers; if (f < XeRubberBlips) return CatZaps; return CatEarCandy; }
    if (f >= A2Seagulls) return CatAnimals2;   // v2.15
    switch (f) {
        case UwSonarDeep: return CatOcean;
        case UwSubmarine: return CatOcean;
        case UwBubbleStream: return CatOcean;
        case UwCoralClicks: return CatOcean;
        case UwAbyss: return CatOcean;
        case UwWhaleLow: return CatOcean;
        case UwPressure: return CatOcean;
        case UwKelp: return CatOcean;
        case UwDive: return CatOcean;
        case InKeherwa: return CatIndia;
        case InJhala: return CatIndia;
        case InShehnai: return CatIndia;
        case InSantoor: return CatIndia;
        case InGhungroo: return CatIndia;
        case InManjira: return CatIndia;
        case InMantraDrone: return CatIndia;
        case InAlaap: return CatIndia;
        case InVeena: return CatIndia;
        case DnSawDive: return CatDowns;
        case DnNoiseFall: return CatDowns;
        case DnBubbleDown: return CatDowns;
        case DnChoirFall: return CatDowns;
        case VoFemaleChoir: return CatVoices;
        case VoChantPulse: return CatVoices;
        case VoSoprano: return CatVoices;
        case PcDopplerFly: return CatClassics;
        case PcBufferStutter: return CatClassics;
        case PcTranceGatePad: return CatClassics;
        case PcAcidRun: return CatClassics;
        case PcHoover: return CatClassics;
        case PcReeseGrowl: return CatClassics;
        case PcGoaLeadRiff: return CatClassics;
        case HrHeartbeat: return CatHorror;
        case HrMusicBox: return CatHorror;
        case HrHauntedDrone: return CatHorror;
        case HrMetalScrape: return CatHorror;
        case HrGhostHowl: return CatHorror;
        case HrClockEcho: return CatHorror;
        case HrChains: return CatHorror;
        case HrHorrorStabs: return CatHorror;
        case HrTheremin: return CatHorror;
        case EcBloops: return CatEarCandy;
        case EcSpiralPings: return CatEarCandy;
        case EcSparkles: return CatEarCandy;
        case ArTrancePluck: return CatArps;
        case ArSync: return CatArps;
        case ArFMBell: return CatArps;
        case ArSupersawStab: return CatArps;
        case ArRaveOrgan: return CatArps;
        case ArChordPluck: return CatArps;
        case ArOctaveBounce: return CatArps;
        case ArSquareLead: return CatArps;
        case ArPumpStabs: return CatArps;
        case ArEchoes: return CatArps;
        case ArPhrygianRun: return CatArps;
        case AtDarkDrone: return CatAtmos;
        case AtShimmerPad: return CatAtmos;
        case AtEvolvingPad: return CatAtmos;
        case AtBreathPad: return CatAtmos;
        case AtCosmicWash: return CatAtmos;
        case AtDreamStrings: return CatAtmos;
        case AtSubDrone: return CatAtmos;
        case AtGlassPad: return CatAtmos;
        case AtTidePad: return CatAtmos;
        case AtNightAir: return CatAtmos;
        case PcRimClicks: return CatPerc;
        case PcTomRolls: return CatPerc;
        case PcMetalTicks: return CatPerc;
        case PcWoodBlocks: return CatPerc;
        case PcSnapClaps: return CatPerc;
        case PcHatShuffle: return CatPerc;
        case PcConga: return CatPerc;
        case PcGlitchPerc: return CatPerc;
        case FoNightingale: return CatForest;
        case FoCuckoo: return CatForest;
        case FoTreeCreak: return CatForest;
        case FoPineWind: return CatForest;
        case FoFireflies: return CatForest;
        case FoDeerSteps: return CatForest;
        case FoForestDrone: return CatForest;
        case RwTinRoof: return CatRain;
        case RwPuddles: return CatRain;
        case RwOceanWaves: return CatRain;
        case RwRiverRocks: return CatRain;
        case RwDripDelay: return CatRain;
        case RwStormWind: return CatRain;
        case RwFountain: return CatRain;
        case TrDjembe: return CatTribal;
        case TrTalkingDrum: return CatTribal;
        case TrLogDrum: return CatTribal;
        case TrRitualRattle: return CatTribal;
        case TrBoneClacks: return CatTribal;
        case TrTaiko: return CatTribal;
        case TrSurdo: return CatTribal;
        case TrOceanDrum: return CatTribal;
        case TrBullroarer: return CatTribal;
        case TrRainstick: return CatTribal;
        case TrUdu: return CatTribal;
        case SfComputer: return CatSciFi;
        case SfScanner: return CatSciFi;
        case SfWarpEngine: return CatSciFi;
        case SfLaserBattle: return CatSciFi;
        case SfForceField: return CatSciFi;
        case SfTractorBeam: return CatSciFi;
        case SfMorse: return CatSciFi;
        case SfSatellite: return CatSciFi;
        case SfGlitchComms: return CatSciFi;
        case SfHyperspace: return CatSciFi;
        case SfAlarm: return CatSciFi;
        case ZpFM: return CatZaps;
        case ZpNoise: return CatZaps;
        case ZpLaserStack: return CatZaps;
        case ZpPingPong: return CatZaps;
        case ZpEchoRise: return CatZaps;
        case ZpReverse: return CatZaps;
        case ZpBit: return CatZaps;
        case ZpSub: return CatZaps;
        case ZpChirp: return CatZaps;
        case ZpBurst: return CatZaps;
        case ZpMetal: return CatZaps;
        case McFactory: return CatMachines;
        case McServo: return CatMachines;
        case McDrill: return CatMachines;
        case McSteam: return CatMachines;
        case McConveyor: return CatMachines;
        case McEngineIdle: return CatMachines;
        case McTurbine: return CatMachines;
        case McTrain: return CatMachines;
        case McTypewriter: return CatMachines;
        case McHydraulic: return CatMachines;
        case McHum: return CatMachines;
        case McJetFlyby: return CatMachines;
        default: break; }
    if (f >= FirstV23) return CatInstruments;
    if (f >= FirstV22) switch (f) {
        case FldWolfHowl: return CatAnimals;
        case FldWolfPack: return CatAnimals;
        case FldRaven: return CatAnimals;
        case FldLoonSpirit: return CatAnimals;
        case FldLoonLake: return CatAnimals;
        case FldMonkeyLaughs: return CatAnimals;
        case FldMonkeyTroop: return CatAnimals;
        case FldInsectGrains: return CatJungle;
        case FldLaughStutter: return CatJungle;
        case FldBuried: return CatHorror;
        case FldOkiku: return CatHorror;
        case FldParanormal: return CatHorror;
        case FldCreepy: return CatHorror;
        case FldDoorKnocks: return CatHorror;
        case FldRavenNight: return CatHorror;
        case FldRotorSync: return CatMachines;
        case FldMotoDoppler: return CatMachines;
        case FldHeliRise: return CatMachines;
        case FldDarkImpact: return CatImpacts;
        case FldWoodCrack: return CatImpacts;
        case FldMetalHit: return CatImpacts;
        case FldSwooshRise: return CatRisers;
        case FldSlowSwooshRise: return CatRisers;
        case FldBoingPerc: return CatPerc;
        case FldPagePerc: return CatPerc;
        case FldIceSteps: return CatPerc;
        case FldAmbience: return CatAtmos;
        default: return CatAtmos; }
    if (f >= FirstV20) { if (f < ZapShot) return CatVoices; if (f < GoaSyncSweep) return CatZaps; return CatClassics; }
    if (f >= FirstV16) return CatVoices;
    if (f >= FirstV15) { if (f < HighpassWash) return CatAnimals; if (f < PsyImpact) return CatRisers; if (f < NoiseDown) return CatImpacts; return CatDowns; }
    if (f >= FirstV14) return CatAnimals;
    if (f >= FirstV13) {
        if (f < OwlHoot) return CatJungle; if (f < LightDrizzle) return CatForest; if (f < DarkChoir) return CatRain;
        if (f < WhaleSong) return CatDark; if (f < TanpuraDrone) return CatOcean; return CatIndia; }
    if (f >= FirstJungle) return CatJungle + (f - FirstJungle) / 4;
    if (f >= FirstDark) return CatDark;
    if (f == BoomImpact || f == SubDrop || f == CrashImpact) return CatImpacts; if (f == Downlifter) return CatDowns;
    if (f >= FirstTransition) return CatRisers; return CatEarCandy; }
inline const char* categoryName(int c) {
    static const char* n[] = { "Ear Candy", "Risers", "Dark", "Jungle", "Tribal", "Sci-Fi", "Arps & Stabs", "Atmos", "Psy Perc",
                                  "Forest", "Rain & Water", "Underwater", "Mystic India", "Animals", "Impacts", "Downlifters", "Voices", "Zaps", "Psy Classics", "Horror", "Machines", "Live Instruments", "Animals 2", "Hi-Hats", "Shakers", "Claps & Snares", "Psy Perc 2", "Pads", "Background Atmos" }; return n[c]; }
inline bool isTransition(int f) { int c = categoryOf(f); return c == CatRisers || c == CatImpacts || c == CatDowns; }
inline bool isRiser(int f) { return categoryOf(f) == CatRisers; }
inline bool isDark(int f) { return categoryOf(f) == CatDark; }
inline bool keepsLowEnd(int f) { return f == BoomImpact || f == SubDrop || f == PsyImpact || f == ThunderImpact || f == CinematicBoom || f == KickHit || f == SubBomb || f == DropTail; }
inline const char* familyName(int f) {
    static const char* n[] = { "Bubbles", "Lasers", "Alien Talk", "Acid Squiggle", "Phaser Drone", "Glitch", "UFO", "Sonar",
                               "Chirps", "Metal Pings", "Yoy", "Shimmer",
                               "Noise Riser", "Saw Riser", "Siren Riser", "Snare Roll", "Reverse Swell", "Downlifter", "Boom Impact", "Sub Drop", "Crash Impact",
                               "Growl", "Abyss", "Machine", "Ghosts", "Ritual Gong",
                               "Crickets", "Frogs", "Water Drops", "Wood Knocks", "Didgeridoo", "Om Chant", "Jaw Harp", "Tribal Toms",
                               "Data Bleeps", "Radio Tuning", "Robot Voice", "Teleport", "Acid Arp", "Goa Arp", "Pluck Arp", "Stabs",
                               "Space Pad", "Choir", "Grain Cloud", "Wind", "Tabla Perc", "Clangs", "Shakers", "Stutter Hits",
                               "Tree Frogs", "Monkey Calls", "Howler Roar", "Tropical Birds", "Parrot Squawk", "Cicadas", "Insect Swarm", "Bamboo Marimba", "Liana Creak", "Seed Pod Shaker", "Jungle Drums Far", "Bullfrog Bass", "Owl Hoot", "Wolf Howl", "Woodpecker", "Branch Snaps", "Leaf Rustle", "Crow Caw", "Fire Crackle", "Mushroom Pulse", "Light Drizzle", "Heavy Downpour", "Thunder Roll", "Roof Drips", "Cave Drips", "Stream", "Waterfall", "Rain on Leaves", "Dark Choir", "Demon Whisper", "Heartbeat Sub", "Dungeon Drone", "Chains & Metal", "Void Rumble", "Haunted Music Box", "Crypt Bells", "Breath Rasp", "Coffin Creak", "Whale Song", "Dolphin Clicks", "Deep Bubbles", "Hull Groans", "Jellyfish", "Deep Current", "Tanpura Drone", "Sitar Bends", "Temple Bells", "Conch Shell", "Harmonium", "Bansuri",
                               "Seagulls", "Eagle Cry", "Hawk Screech", "Raven Croak", "Songbird", "Cuckoo", "Dove Coo", "Peacock", "Flock Takeoff", "Kookaburra", "Elephant Trumpet", "Lion Roar", "Hyena Laugh", "Wolf Pack", "Gibbons", "Chimp Screams", "Snake Rattle", "Bat Swarm",
                               "Baboon Barks", "Macaque Chatter", "Capuchin Squeaks", "Orangutan Call", "Monkey Troop", "Spider Monkey", "Highpass Wash", "Octave Stack", "Acid Riser", "Tribal Build", "Gate Riser", "Laser Riser", "Choir Riser", "Shepard Riser", "Phaser Riser", "Granular Riser", "Sub Riser", "Tension Drone", "Helicopter Riser", "Clap Build", "Reverse Hit", "Psy Impact", "Metal Slam", "Thunder Impact", "Glitch Hit", "Cinematic Boom", "Zap Impact", "Big Gong", "Clap Explosion", "Water Splash", "Kick Hit", "Whoosh", "Shout Hit", "Noise Down", "Saw Fall", "Sub Bomb", "Laser Fall", "Shepard Fall", "Tape Stop", "Filter Close", "Spiral Down", "Wind Down", "Drop Tail",
                               "Choir Aah", "Choir Phrygian", "Dark Ooh", "Dark Cluster", "Tribe Chant", "Monk Om", "Call & Response", "Overtone Drone", "Overtone Melody", "Reverse Ghost",
                               "Overtone Riser", "Gated Choir", "Zap Shot", "Zap Snare", "Zap Roll", "Zap Rhythm",
                               "Goa Sync Sweep", "Distorted Squelch", "S&H Crawler", "Vowel Talker", "Psy Growl FX", "Delay Throw", "Ring Crystals", "Reverse Tonal Hit",
                               "Wolf Howl Shaman", "Wolf Pack", "Raven Calls", "Loon Spirit", "Loon Lake", "Monkey Laugh Stutter", "Monkey Troop", "Insect Grains", "Jungle Laugh Stutter", "Buried Secrets", "Okiku Well", "Paranormal", "Creepy Depths", "Door Knocks", "Raven Night", "Rotor Sync", "Moto Doppler", "Heli Rise", "Dark Impact Field", "Wood Crack Hit", "Metal Sheath Hit", "Swoosh Rise", "Slow Swoosh Rise", "Boing Perc", "Page Flip Perc", "Ice Steps Groove", "Field Ambience",
                               "Sitar", "Tanpura Drone", "Oud", "Kalimba", "Marimba", "Handpan", "Steel Drum", "Gong", "Singing Bowl", "Tabla", "Darbuka", "Frame Drum", "Didgeridoo", "Bansuri Flute", "Jaw Harp" ,
                               "Djembe", "Talking Drum", "Log Drum", "Ritual Rattle", "Bone Clacks", "Taiko", "Surdo Pulse", "Ocean Drum", "Bullroarer", "Rainstick", "Udu", "Computer Chatter", "Scanner Sweep", "Warp Engine", "Laser Battle", "Force Field", "Tractor Beam", "Morse Signal", "Satellite Pings", "Glitch Comms", "Hyperspace", "Alarm Pulse", "FM Zap", "Noise Zap", "Laser Zap Stack", "Ping-Pong Zap", "Zap Echo Rise", "Reverse Zap", "Bit Zap", "Sub Zap", "Chirp Zap", "Zap Burst", "Metal Zap", "Factory Pulse", "Servo Motor", "Drill Spin", "Steam Valve", "Conveyor Clank", "Engine Idle", "Turbine Spool", "Train Pass", "Typewriter", "Hydraulic Press", "Electric Hum", "Jet Flyby" ,
                               "Trance Pluck Arp", "Sync Arp", "FM Bell Arp", "Supersaw Stabs", "Rave Organ Stabs", "Chord Pluck Arp", "Octave Bounce Arp", "Square Lead Arp", "Pump Stabs", "Arp Echoes", "Phrygian Run", "Dark Drone", "Shimmer Pad", "Evolving Vowel Pad", "Breath Pad", "Cosmic Wash", "Dream Strings", "Sub Drone", "Glass Pad", "Tide Pad", "Night Air", "Rim Clicks", "Tom Rolls", "Metal Ticks", "Wood Blocks", "Snap Claps", "Hat Shuffle", "Conga Groove", "Glitch Perc", "Nightingale", "Cuckoo Call", "Tree Creak", "Pine Wind", "Fireflies", "Deer Steps", "Forest Drone", "Rain on Tin Roof", "Puddle Bubbles", "Ocean Waves", "River Rocks", "Drip Delay", "Storm Wind", "Fountain" ,
                               "Deep Sonar", "Submarine Hum", "Bubble Stream", "Coral Clicks", "Abyss Drone", "Whale Moans", "Pressure Creaks", "Kelp Sway", "Dive Descent", "Tabla Keherwa", "Sitar Jhala", "Shehnai", "Santoor", "Ghungroo Bells", "Manjira", "Mantra Drone", "Raga Alaap", "Veena", "Saw Dive", "Noise Fall", "Bubble Down", "Choir Fall", "Female Choir", "Chant Pulse", "Soprano Vocalise", "Doppler Fly-By", "Buffer Stutter", "Trance Gate Pad", "Acid Run 303", "Hoover", "Reese Growl", "Goa Lead Riff", "Heartbeat", "Detuned Music Box", "Haunted Drone", "Metal Scrape", "Ghost Howl", "Clock Echo", "Chains", "Horror Stabs", "Theremin", "Bloops", "Spiral Pings", "Sparkles",
                               "Seagulls", "Eagle Cry", "Hawk Screech", "Raven", "Songbird", "Cuckoo", "Dove Coo", "Peacock", "Flock Takeoff", "Kookaburra", "Elephant Trumpet", "Lion Roar", "Hyena Laugh", "Wolf Howl", "Wolf Pack", "Gibbons", "Chimp Screams", "Snake Rattle", "Bat Swarm", "Baboon Barks", "Macaque Chatter", "Capuchin Squeaks", "Orangutan Call", "Monkey Troop", "Spider Monkey", "Loon", "Monkey Laugh", "Tiger Roar", "Leopard Saw", "Jaguar Grunt", "Bear Growl", "Red Deer Roar", "Elk Bugle", "Horse Whinny", "Donkey Bray", "Cow Moo", "Goat Bleat", "Sheep Baa", "Pig Grunt", "Dog Bark", "Coyote Yips", "Fox Scream", "Cat Meow", "Gorilla Hoots", "Hippo Laugh", "Sea Lion Bark", "Camel Groan", "Horned Owl", "Barn Owl", "Rooster", "Goose Honk", "Duck Quack", "Crane Bugle", "Cockatoo", "Toucan", "Kingfisher", "Potoo", "Bittern", "Nightjar", "Spring Peepers", "Tokay Gecko", "Alligator Bellow", "Katydid", "Bee Swarm", "Humpback Whale", "Orca Whistles", "Meerkat",
        "Closed Hat 808", "Closed Hat Tight", "Closed Hat Psy", "Open Hat 808", "Open Hat Noise", "Open Hat Sizzle", "Hat Rolls", "Pedal Hat", "Ride", "Hat Groove", "Shaker 16ths", "Egg Shaker", "Shaker Swing", "Maracas", "Cabasa", "Tambourine", "Caxixi", "Shaker Triplets", "Shaker Ping Pong", "Clap 808", "Clap Tight", "Clap Big", "Finger Snap", "Snare Psy", "Snare Tight", "Rimshot", "Clap Stack", "Snare Fill", "Clap Flam", "Cajon", "Bongos", "Congas 2", "Psy Toms", "Cowbell 808", "Claves", "Tuned Woodblock", "Stick Clicks", "Timbales", "FM Metal Perc", "Zap Perc", "Floor Toms", "Digital Clicks", "Triangle", "Agogo", "Saw Pad", "PWM Pad", "Clean Pad", "String Pad", "Choir Pad", "Glass Pad", "Hollow Pad", "Organ Pad", "Breath Pad", "Morph Pad", "Dream Pad", "Goa Sweep Pad", "Shimmer Pad", "Dark Pad", "Space Drift", "Mountain Wind", "Deep Hum", "Cosmic Dust", "Cave Air", "Choir Haze", "Radio Ghosts", "Alien Planet", "Far Ocean", "Temple Air", "Desert Night", "Tension Bed", "Grain Cloud", "Psy Swirl", "Wash Riser", "Supersaw Riser", "Shepard Climb", "Snare Build", "FM Laser Zap", "Laser Down", "Stereo Pew", "Crushed Zap", "Rubber Blips", "Glitch Chirps", "Droplets", "Psy Bloops" };   // v2.17
    return n[f];
}
enum Scale { Minor, Phrygian, PhrygianDominant, HarmonicMinor, Dorian, Locrian, HungarianMinor, MinorPentatonic, NumScales };
inline const char* scaleName(int s) {
    static const char* n[] = { "Minor", "Phrygian", "Phrygian Dom", "Harmonic Minor", "Dorian", "Locrian", "Hungarian Minor", "Minor Penta" };
    return n[s];
}
inline const std::vector<int>& scaleSteps(int s) {
    static const std::vector<int> t[] = { {0,2,3,5,7,8,10}, {0,1,3,5,7,8,10}, {0,1,4,5,7,8,10}, {0,2,3,5,7,8,11},
                                          {0,2,3,5,7,9,10}, {0,1,3,5,6,8,10}, {0,2,3,6,7,8,11}, {0,3,5,7,10} };
    return t[s];
}

struct SoundParams {
    int family = Bubbles;
    int key = 6;            // 0 = C ... 6 = F#
    int scale = Minor;
    double psych = 0.5;     // 0 = gentle, 1 = very psychedelic
    bool sub = false;       // add a sub-octave sine on the root (off = sits above kick & bass)
    int lengthBars = 2;     // 1, 2, 4, 8 or 16
    unsigned seed = 1;
    unsigned patternSeed = 0;   // v2.6: 0 = the preset's own pattern; otherwise NEW NOTES (the sound stays)
    unsigned soundSeed = 0;
    double oneHitLen = 0;       // v2.9.1: PLAY BY KEYS note length in seconds (0 = the whole render)
    bool oneHit = false;        // v2.6: render ONE hit/note of the family (PLAY BY KEYS)     // v2.6: 0 = the preset's own sound; otherwise NEW SOUND (the pattern stays)
    int octave = 0;         // -2 .. +2: shifts every note of the sound
    int transpose = 0;      // v2.8: semitones (PLAY BY KEYS renders every key as a real note; 0 = as before)
    double tone = 0.6;      // brightness
    double space = 0.5;     // delay / reverb amount
    double bpm = 145;
};

struct Stereo { std::vector<float> L, R; size_t size() const { return L.size(); } };

// ------------------------------------------------------------------ DSP helpers
struct SVF { double lo = 0, bp = 0;
    double band(double x, double fc, double q, double sr) { double f = 2 * std::sin(M_PI * std::min(fc, sr / 6) / sr); double h = x - lo - bp / q; bp += f * h; lo += f * bp; return bp; }
    double low(double x, double fc, double q, double sr) { band(x, fc, q, sr); return lo; } };
struct Biquad { double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
    static Biquad hp(double fc, double sr) { Biquad q; double w=2*M_PI*fc/sr, c=std::cos(w), s=std::sin(w)/(2*0.7071), a0=1+s;
        q.b0=(1+c)/2/a0; q.b1=-(1+c)/a0; q.b2=(1+c)/2/a0; q.a1=-2*c/a0; q.a2=(1-s)/a0; return q; }
    static Biquad lp(double fc, double sr) { Biquad q; double w=2*M_PI*std::min(fc,sr*0.45)/sr, c=std::cos(w), s=std::sin(w)/(2*0.7071), a0=1+s;
        q.b0=(1-c)/2/a0; q.b1=(1-c)/a0; q.b2=(1-c)/2/a0; q.a1=-2*c/a0; q.a2=(1-s)/a0; return q; }
    static Biquad peak(double fc, double q, double db, double sr) { Biquad r; double A=std::pow(10,db/40), w=2*M_PI*std::min(fc,sr*0.45)/sr, al=std::sin(w)/(2*q), c=std::cos(w), a0=1+al/A;
        r.b0=(1+al*A)/a0; r.b1=-2*c/a0; r.b2=(1-al*A)/a0; r.a1=-2*c/a0; r.a2=(1-al/A)/a0; return r; }
    static Biquad shelf(double fc, double db, bool high, double sr) { Biquad r; double A=std::pow(10,db/40), w=2*M_PI*std::min(fc,sr*0.45)/sr, c=std::cos(w), al=std::sin(w)/2*std::sqrt(2.0), sA=2*std::sqrt(A)*al;
        double b0,b1,b2,a0,a1,a2;
        if (high) { b0=A*((A+1)+(A-1)*c+sA); b1=-2*A*((A-1)+(A+1)*c); b2=A*((A+1)+(A-1)*c-sA); a0=(A+1)-(A-1)*c+sA; a1=2*((A-1)-(A+1)*c); a2=(A+1)-(A-1)*c-sA; }
        else { b0=A*((A+1)-(A-1)*c+sA); b1=2*A*((A-1)-(A+1)*c); b2=A*((A+1)-(A-1)*c-sA); a0=(A+1)+(A-1)*c+sA; a1=-2*((A-1)+(A+1)*c); a2=(A+1)+(A-1)*c-sA; }
        r.b0=b0/a0; r.b1=b1/a0; r.b2=b2/a0; r.a1=a1/a0; r.a2=a2/a0; return r; }
    double operator()(double x) { double y=b0*x+z1; z1=b1*x-a1*y+z2; z2=b2*x-a2*y; return y; } };
inline double blepSaw(double& ph, double f, double sr) {
    double dt = f / sr;
    ph += dt;
    if (ph >= 1.0) {
        ph -= 1.0;
    }
    double x = 2.0 * ph - 1.0;
    double t = ph;
    if (t < dt) {
        t /= dt;
        x -= t + t - t * t - 1.0;
    } else if (t > 1.0 - dt) {
        t = (t - 1.0) / dt;
        x -= t * t + t + t + 1.0;
    }
    return x;
}

inline double blepPulse(double& ph, double f, double sr, double pw = 0.5) {
    double dt = f / sr;
    ph += dt;
    if (ph >= 1.0) {
        ph -= 1.0;
    }
    double x = ph < pw ? 1.0 : -1.0;
    auto poly = [](double t, double d) {
        if (t < d) {
            t /= d;
            return t + t - t * t - 1.0;
        }
        if (t > 1.0 - d) {
            t = (t - 1.0) / d;
            return t * t + t + t + 1.0;
        }
        return 0.0;
    };
    x += poly(ph, dt);
    double ph2 = ph - pw;
    if (ph2 < 0.0) {
        ph2 += 1.0;
    }
    x -= poly(ph2, dt);
    return x;
}

class Gen {
public:
    explicit Gen(double sampleRate) : sr(sampleRate) {}
    bool patternUsed() const { return usedPattern; }
    struct NoteOut { double t, semis, len; float vel; };   // the pattern as notes (DRAG MIDI); semis relative to the key's root
    const std::vector<NoteOut>& notes() const { return notesOut; }   // true if the last render has a pattern NEW NOTES can change
    Stereo render(const SoundParams& sp) {
        p = sp; rng.seed(sp.seed * 7919u + sp.family * 104729u + 17u); usedPattern = false; notesOut.clear();
        prng.seed(sp.patternSeed * 2654435761u + sp.family * 40503u + 99u); srng.seed(sp.soundSeed * 2246822519u + sp.family * 3266489917u + 7u);
        beat = 60.0 / p.bpm; bar = 4 * beat; s16 = beat / 4;
        N = (size_t)(p.lengthBars * bar * sr);
        mono.assign(N, 0.0); L.assign(N, 0.0); R.assign(N, 0.0); stereoDone = false; delayBeats = 0.75;
        switch (p.family) {
            case Bubbles: bubbles(); break;       case Lasers: lasers(); break;
            case AlienTalk: alienTalk(); break;   case AcidSquiggle: acid(); break;
            case PhaserDrone: phaser(); break;    case Glitch: glitch(); break;
            case UFO: ufo(); break;               case Sonar: sonar(); break;
            case Chirps: chirps(); break;         case MetalPings: metal(); break;
            case Yoy: yoy(); break;               case Shimmer: shimmer(); break;
            case NoiseRiser: noiseRiser(); break; case SawRiser: sawRiser(); break;
            case SirenRiser: sirenRiser(); break; case SnareRoll: snareRoll(); break;
            case ReverseSwell: reverseSwell(); break; case Downlifter: downlifter(); break;
            case BoomImpact: boom(); break;       case SubDrop: subDrop(); break;
            case CrashImpact: crash(); break;
            case Growl: growl(); break;           case Abyss: abyss(); break;
            case Machine: machine(); break;       case Ghosts: ghosts(); break;
            case RitualGong: gong(); break;
            case Crickets: crickets(); break;     case Frogs: frogs(); break;
            case WaterDrops: drops(); break;      case WoodKnocks: wood(); break;
            case Didgeridoo: didge(); break;      case OmChant: om(); break;
            case JawHarp: jawHarp(); break;       case TribalToms: toms(); break;
            case DataBleeps: bleeps(); break;     case RadioTuning: radio(); break;
            case RobotVoice: robot(); break;      case Teleport: teleport(); break;
            case AcidArp: acidArp(); break;       case GoaArp: goaArp(); break;
            case PluckArp: pluckArp(); break;     case Stabs: stabs(); break;
            case SpacePad: spacePad(); break;     case Choir: choir(); break;
            case GrainCloud: grainCloud(); break; case Wind: wind(); break;
            case TablaPerc: tabla(); break;       case Clangs: clangs(); break;
            case Shakers: shakers(); break;       case StutterHits: stutter(); break;
            case TreeFrogs: treeFrogs(); break;
            case MonkeyCalls: monkeys(); break;
            case HowlerRoar: howler(); break;
            case TropicalBirds: tropicalBirds(); break;
            case ParrotSquawk: parrots(); break;
            case Cicadas: cicadas(); break;
            case InsectSwarm: swarm(); break;
            case BambooMarimba: bambooMarimba(); break;
            case LianaCreak: lianaCreak(); break;
            case SeedPodShaker: seedPods(); break;
            case JungleDrumsFar: farDrums(); break;
            case BullfrogBass: bullfrog(); break;
            case OwlHoot: owl(); break;
            case WolfHowl: wolf(); break;
            case Woodpecker: woodpecker(); break;
            case BranchSnaps: branchSnaps(); break;
            case LeafRustle: leafRustle(); break;
            case CrowCaw: crow(); break;
            case FireCrackle: fireCrackle(); break;
            case MushroomPulse: mushroomPulse(); break;
            case LightDrizzle: drizzle(); break;
            case HeavyDownpour: downpour(); break;
            case ThunderRoll: thunder(); break;
            case RoofDrips: roofDrips(); break;
            case CaveDrips: caveDrips(); break;
            case Stream: stream(); break;
            case Waterfall: waterfall(); break;
            case RainOnLeaves: rainOnLeaves(); break;
            case DarkChoir: darkChoir(); break;
            case DemonWhisper: demonWhisper(); break;
            case HeartbeatSub: heartbeat(); break;
            case DungeonDrone: dungeonDrone(); break;
            case ChainsMetal: chains(); break;
            case VoidRumble: voidRumble(); break;
            case HauntedMusicBox: musicBox(); break;
            case CryptBells: cryptBells(); break;
            case BreathRasp: breathRasp(); break;
            case CoffinCreak: coffinCreak(); break;
            case WhaleSong: whale(); break;
            case DolphinClicks: dolphins(); break;
            case DeepBubbles: deepBubbles(); break;
            case HullGroans: hullGroans(); break;
            case Jellyfish: jellyfish(); break;
            case DeepCurrent: deepCurrent(); break;
            case TanpuraDrone: tanpura(); break;
            case SitarBends: sitar(); break;
            case TempleBells: templeBells(); break;
            case ConchShell: conch(); break;
            case Harmonium: harmonium(); break;
            case Bansuri: bansuri(); break;
            case Seagulls: seagulls(); break;
            case EagleCry: eagleCry(); break;
            case HawkScreech: hawkScreech(); break;
            case RavenCroak: ravenCroak(); break;
            case Songbird: songbird(); break;
            case Cuckoo: cuckoo(); break;
            case DoveCoo: doveCoo(); break;
            case Peacock: peacock(); break;
            case FlockTakeoff: flockTakeoff(); break;
            case Kookaburra: kookaburra(); break;
            case ElephantTrumpet: elephant(); break;
            case LionRoar: lionRoar(); break;
            case HyenaLaugh: hyena(); break;
            case WolfPack: wolfPack(); break;
            case Gibbons: gibbons(); break;
            case ChimpScreams: chimps(); break;
            case SnakeRattle: snakeRattle(); break;
            case BatSwarm: batSwarm(); break;
            case BaboonBarks: baboon(); break;
            case MacaqueChatter: macaque(); break;
            case CapuchinSqueaks: capuchin(); break;
            case OrangutanCall: orangutan(); break;
            case MonkeyTroop: monkeyTroop(); break;
            case SpiderMonkey: spiderMonkey(); break;
            case HighpassWash: highpassWash(); break;
            case OctaveStack: octaveStack(); break;
            case AcidRiser: acidRiser(); break;
            case TribalBuild: tribalBuild(); break;
            case GateRiser: gateRiser(); break;
            case LaserRiser: laserRiser(); break;
            case ChoirRiser: choirRiser(); break;
            case ShepardRiser: shepardRiser(); break;
            case PhaserRiser: phaserRiser(); break;
            case GranularRiser: granularRiser(); break;
            case SubRiser: subRiser(); break;
            case TensionDrone: tensionDrone(); break;
            case HelicopterRiser: helicopterRiser(); break;
            case ClapBuild: clapBuild(); break;
            case ReverseHit: reverseHit(); break;
            case PsyImpact: psyImpact(); break;
            case MetalSlam: metalSlam(); break;
            case ThunderImpact: thunderImpact(); break;
            case GlitchHit: glitchHit(); break;
            case CinematicBoom: cinematicBoom(); break;
            case ZapImpact: zapImpact(); break;
            case BigGong: bigGong(); break;
            case ClapExplosion: clapExplosion(); break;
            case WaterSplash: waterSplash(); break;
            case KickHit: kickHit(); break;
            case Whoosh: whoosh(); break;
            case ShoutHit: shoutHit(); break;
            case NoiseDown: noiseDown(); break;
            case SawFall: sawFall(); break;
            case SubBomb: subBomb(); break;
            case LaserFall: laserFall(); break;
            case ShepardFall: shepardFall(); break;
            case TapeStop: tapeStop(); break;
            case FilterClose: filterClose(); break;
            case SpiralDown: spiralDown(); break;
            case WindDown: windDown(); break;
            case DropTail: dropTail(); break;
            case ChoirAah: voxChoir(false); break;
            case ChoirPhrygian: voxChoir(true); break;
            case DarkOoh: voxDark(false); break;
            case DarkCluster: voxDark(true); break;
            case TribeChant: tribeChant(); break;
            case MonkOm: monkOm(); break;
            case CallResponse: callResponse(); break;
            case OvertoneDrone: overtoneDrone(); break;
            case OvertoneMelody: overtoneMelody(); break;
            case ReverseGhost: reverseGhost(); break;
            case OvertoneRiser: overtoneRiser(); break;
            case GatedChoir: gatedChoir(); break;
            case ZapShot: zapShot(); break;
            case ZapSnare: zapSnare(); break;
            case ZapRoll: zapRoll(); break;
            case ZapRhythm: zapRhythm(); break;
            case GoaSyncSweep: goaSyncSweep(); break;
            case DistortedSquelch: distortedSquelch(); break;
            case SHCrawler: shCrawler(); break;
            case VowelTalker: vowelTalker(); break;
            case PsyGrowlFX: psyGrowlFX(); break;
            case DelayThrow: delayThrow(); break;
            case RingCrystals: ringCrystals(); break;
            case ReverseTonalHit: reverseTonalHit(); break;
            case FldWolfHowl: fldWolfHowl(); break;
            case FldWolfPack: fldWolfPack(); break;
            case FldRaven: fldRaven(); break;
            case FldLoonSpirit: fldLoonSpirit(); break;
            case FldLoonLake: fldLoonLake(); break;
            case FldMonkeyLaughs: fldMonkeyLaughs(); break;
            case FldMonkeyTroop: fldMonkeyTroop(); break;
            case FldInsectGrains: fldInsectGrains(); break;
            case FldLaughStutter: fldLaughStutter(); break;
            case FldBuried: fldHorrorBed(SmpBuried); break;
            case FldOkiku: fldHorrorBed(SmpOkiku); break;
            case FldParanormal: fldHorrorBed(SmpParanormal); break;
            case FldCreepy: fldHorrorBed(SmpCreepy); break;
            case FldDoorKnocks: fldDoorKnocks(); break;
            case FldRavenNight: fldRavenNight(); break;
            case FldRotorSync: fldRotorSync(); break;
            case FldMotoDoppler: fldMotoDoppler(); break;
            case FldHeliRise: fldHeliRise(); break;
            case FldDarkImpact: fldDarkImpact(); break;
            case FldWoodCrack: fldWoodCrack(); break;
            case FldMetalHit: fldMetalHit(); break;
            case FldSwooshRise: fldSwooshRise(); break;
            case FldSlowSwooshRise: fldSlowSwooshRise(); break;
            case FldBoingPerc: fldBoingPerc(); break;
            case FldPagePerc: fldPagePerc(); break;
            case FldIceSteps: fldIceSteps(); break;
            case FldAmbience: fldAmbience(); break;
            case InstSitar: instSitar(); break;
            case InstTanpura: instTanpura(); break;
            case InstOud: instOud(); break;
            case InstKalimba: instKalimba(); break;
            case InstMarimba: instMarimba(); break;
            case InstHandpan: instHandpan(); break;
            case InstSteelDrum: instSteelDrum(); break;
            case InstGong: instGong(); break;
            case InstSingingBowl: instSingingBowl(); break;
            case InstTabla: instTabla(); break;
            case InstDarbuka: instDarbuka(); break;
            case InstFrameDrum: instFrameDrum(); break;
            case InstDidgeridoo: instDidgeridoo(); break;
            case InstBansuri: instBansuri(); break;
            case InstJawHarp: instJawHarp(); break;
            case TrDjembe: trDjembe(); break;
            case TrTalkingDrum: trTalkingDrum(); break;
            case TrLogDrum: trLogDrum(); break;
            case TrRitualRattle: trRitualRattle(); break;
            case TrBoneClacks: trBoneClacks(); break;
            case TrTaiko: trTaiko(); break;
            case TrSurdo: trSurdo(); break;
            case TrOceanDrum: trOceanDrum(); break;
            case TrBullroarer: trBullroarer(); break;
            case TrRainstick: trRainstick(); break;
            case TrUdu: trUdu(); break;
            case SfComputer: sfComputer(); break;
            case SfScanner: sfScanner(); break;
            case SfWarpEngine: sfWarpEngine(); break;
            case SfLaserBattle: sfLaserBattle(); break;
            case SfForceField: sfForceField(); break;
            case SfTractorBeam: sfTractorBeam(); break;
            case SfMorse: sfMorse(); break;
            case SfSatellite: sfSatellite(); break;
            case SfGlitchComms: sfGlitchComms(); break;
            case SfHyperspace: sfHyperspace(); break;
            case SfAlarm: sfAlarm(); break;
            case ZpFM: zpFM(); break;
            case ZpNoise: zpNoise(); break;
            case ZpLaserStack: zpLaserStack(); break;
            case ZpPingPong: zpPingPong(); break;
            case ZpEchoRise: zpEchoRise(); break;
            case ZpReverse: zpReverse(); break;
            case ZpBit: zpBit(); break;
            case ZpSub: zpSub(); break;
            case ZpChirp: zpChirp(); break;
            case ZpBurst: zpBurst(); break;
            case ZpMetal: zpMetal(); break;
            case McFactory: mcFactory(); break;
            case McServo: mcServo(); break;
            case McDrill: mcDrill(); break;
            case McSteam: mcSteam(); break;
            case McConveyor: mcConveyor(); break;
            case McEngineIdle: mcEngineIdle(); break;
            case McTurbine: mcTurbine(); break;
            case McTrain: mcTrain(); break;
            case McTypewriter: mcTypewriter(); break;
            case McHydraulic: mcHydraulic(); break;
            case McHum: mcHum(); break;
            case McJetFlyby: mcJetFlyby(); break;
            case ArTrancePluck: arTrancePluck(); break;
            case ArSync: arSync(); break;
            case ArFMBell: arFMBell(); break;
            case ArSupersawStab: arSupersawStab(); break;
            case ArRaveOrgan: arRaveOrgan(); break;
            case ArChordPluck: arChordPluck(); break;
            case ArOctaveBounce: arOctaveBounce(); break;
            case ArSquareLead: arSquareLead(); break;
            case ArPumpStabs: arPumpStabs(); break;
            case ArEchoes: arEchoes(); break;
            case ArPhrygianRun: arPhrygianRun(); break;
            case AtDarkDrone: atDarkDrone(); break;
            case AtShimmerPad: atShimmerPad(); break;
            case AtEvolvingPad: atEvolvingPad(); break;
            case AtBreathPad: atBreathPad(); break;
            case AtCosmicWash: atCosmicWash(); break;
            case AtDreamStrings: atDreamStrings(); break;
            case AtSubDrone: atSubDrone(); break;
            case AtGlassPad: atGlassPad(); break;
            case AtTidePad: atTidePad(); break;
            case AtNightAir: atNightAir(); break;
            case PcRimClicks: pcRimClicks(); break;
            case PcTomRolls: pcTomRolls(); break;
            case PcMetalTicks: pcMetalTicks(); break;
            case PcWoodBlocks: pcWoodBlocks(); break;
            case PcSnapClaps: pcSnapClaps(); break;
            case PcHatShuffle: pcHatShuffle(); break;
            case PcConga: pcConga(); break;
            case PcGlitchPerc: pcGlitchPerc(); break;
            case FoNightingale: foNightingale(); break;
            case FoCuckoo: foCuckoo(); break;
            case FoTreeCreak: foTreeCreak(); break;
            case FoPineWind: foPineWind(); break;
            case FoFireflies: foFireflies(); break;
            case FoDeerSteps: foDeerSteps(); break;
            case FoForestDrone: foForestDrone(); break;
            case RwTinRoof: rwTinRoof(); break;
            case RwPuddles: rwPuddles(); break;
            case RwOceanWaves: rwOceanWaves(); break;
            case RwRiverRocks: rwRiverRocks(); break;
            case RwDripDelay: rwDripDelay(); break;
            case RwStormWind: rwStormWind(); break;
            case RwFountain: rwFountain(); break;
            case UwSonarDeep: uwSonarDeep(); break;
            case UwSubmarine: uwSubmarine(); break;
            case UwBubbleStream: uwBubbleStream(); break;
            case UwCoralClicks: uwCoralClicks(); break;
            case UwAbyss: uwAbyss(); break;
            case UwWhaleLow: uwWhaleLow(); break;
            case UwPressure: uwPressure(); break;
            case UwKelp: uwKelp(); break;
            case UwDive: uwDive(); break;
            case InKeherwa: inKeherwa(); break;
            case InJhala: inJhala(); break;
            case InShehnai: inShehnai(); break;
            case InSantoor: inSantoor(); break;
            case InGhungroo: inGhungroo(); break;
            case InManjira: inManjira(); break;
            case InMantraDrone: inMantraDrone(); break;
            case InAlaap: inAlaap(); break;
            case InVeena: inVeena(); break;
            case DnSawDive: dnSawDive(); break;
            case DnNoiseFall: dnNoiseFall(); break;
            case DnBubbleDown: dnBubbleDown(); break;
            case DnChoirFall: dnChoirFall(); break;
            case VoFemaleChoir: voFemaleChoir(); break;
            case VoChantPulse: voChantPulse(); break;
            case VoSoprano: voSopranoVocalise(); break;
            case PcDopplerFly: pcDopplerFly(); break;
            case PcBufferStutter: pcBufferStutter(); break;
            case PcTranceGatePad: pcTranceGatePad(); break;
            case PcAcidRun: pcAcidRun(); break;
            case PcHoover: pcHoover(); break;
            case PcReeseGrowl: pcReeseGrowl(); break;
            case PcGoaLeadRiff: pcGoaLeadRiff(); break;
            case HrHeartbeat: hrHeartbeat(); break;
            case HrMusicBox: hrMusicBox(); break;
            case HrHauntedDrone: hrHauntedDrone(); break;
            case HrMetalScrape: hrMetalScrape(); break;
            case HrGhostHowl: hrGhostHowl(); break;
            case HrClockEcho: hrClockEcho(); break;
            case HrChains: hrChains(); break;
            case HrHorrorStabs: hrHorrorStabs(); break;
            case HrTheremin: hrTheremin(); break;
            case EcBloops: ecBloops(); break;
            case EcSpiralPings: ecSpiralPings(); break;
            case EcSparkles: ecSparkles(); break;
            default: if (p.family >= HhClosed808) v217(p.family); else if (p.family >= A2Seagulls) animals2(p.family); break;   // v2.15, v2.17
        }
        if (!stereoDone) { L = mono; R = mono; }
        psychLayer();
        if (p.soundSeed) colourLayer();
        delayAndSpace();
        return finish();
    }
private:
    // ---- music helpers
    double note(int degree, int octave) const {   // degree in the chosen scale, octave 1 = sub range
        const auto& st = scaleSteps(p.scale); int n = (int)st.size();
        int o = octave + p.octave + (int)std::floor((double)degree / n); int d = ((degree % n) + n) % n;
        int midi = 12 * (o + 1) + p.key + p.transpose + st[d];
        return 440.0 * std::pow(2.0, (midi - 69) / 12.0); }
    // Randomness (v2.6). Every draw consumes the main stream exactly as before, so with patternSeed = soundSeed = 0 every preset
    // renders bit-for-bit as it always did. rnd/rndi = SOUND decisions, prnd/prndi = PATTERN decisions (which steps, which notes).
    double rnd() { double v = std::uniform_real_distribution<double>(0, 1)(rng); return p.soundSeed ? std::uniform_real_distribution<double>(0, 1)(srng) : v; }
    int rndi(int a, int b) { int v = std::uniform_int_distribution<int>(a, b)(rng); return p.soundSeed ? std::uniform_int_distribution<int>(a, b)(srng) : v; }
    double prnd() { usedPattern = true; double v = std::uniform_real_distribution<double>(0, 1)(rng); return p.patternSeed ? std::uniform_real_distribution<double>(0, 1)(prng) : v; }
    int prndi(int a, int b) { usedPattern = true; int v = std::uniform_int_distribution<int>(a, b)(rng); return p.patternSeed ? std::uniform_int_distribution<int>(a, b)(prng) : v; }
    bool usedPattern = false; std::vector<NoteOut> notesOut;
    double semisOf(int deg) { return 12 * std::log2(note(deg, 4) / note(0, 4)); }   // did this sound draw any pattern decisions? (NEW NOTES is only offered when it did)
    size_t at(double sec) const { return (size_t)std::max(0.0, sec * sr); }
    void add(std::vector<double>& dst, size_t start, const std::vector<double>& s, double g = 1) {
        for (size_t i = 0; i < s.size() && start + i < dst.size(); ++i) dst[start + i] += g * s[i]; }
    static void fade(std::vector<double>& s, size_t a, size_t b) {
        for (size_t i = 0; i < a && i < s.size(); ++i) s[i] *= (double)i / a;
        for (size_t i = 0; i < b && i < s.size(); ++i) s[s.size() - 1 - i] *= (double)i / b; }
    double ps() const { return p.psych; }
    double om_() const { return p.transpose ? std::pow(2.0, p.octave + p.transpose / 12.0) : std::pow(2.0, p.octave); }   // octave multiplier for noise-based sounds

    // ---- families (each writes `mono`, or L/R directly and sets stereoDone)
    void bubbles() {
        int slots = (int)(p.lengthBars * 32);
        for (int k = 0; k < slots; ++k) { if (prnd() > 0.28 + 0.35 * ps()) continue;
            double dur = 0.05 + 0.04 * rnd(), f0 = note(prndi(0, 9), 5), up = 1.4 + 2.2 * ps() * rnd();
            std::vector<double> s(at(dur)); double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f0 * (1 + (up - 1) * t / dur) / sr; s[i] = std::sin(ph) * std::exp(-t / 0.02); }
            fade(s, at(0.001), at(0.01)); add(mono, at(k * s16 / 2), s, 0.8 + 0.2 * rnd()); }
        delayFb = 0.35 + 0.25 * ps();
    }
    void lasers() {
        int steps = p.lengthBars * 16; std::vector<int> pat(16); for (auto& v : pat) v = prnd() < 0.4 + 0.25 * ps();
        for (int k = 0; k < steps; ++k) { if (!pat[k % 16]) continue;
            double dur = 0.07 + 0.05 * ps(), f0 = note(prndi(3, 10), 5), idx = 0.3 + 1.3 * ps(), tc = 0.025 + 0.02 * rnd();
            std::vector<double> s(at(dur)); double a = 0, b = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, f = f0 * std::exp(-t / tc) + 180; a += 2 * M_PI * f / sr; b += 2 * M_PI * 2 * f / sr;
                s[i] = std::sin(a + idx * std::sin(b)) * std::exp(-t / 0.03); }
            fade(s, at(0.001), at(0.01)); add(mono, at(k * s16), s); }
        lowpassAll(9000); delayFb = 0.3 + 0.25 * ps();
    }
    void alienTalk() {
        double f0 = note(rndi(0, 2), 3), ph = 0, vib = 0.01 + 0.04 * ps(), rate = (1 + 3 * ps()) / bar, gs = 1, gk = std::exp(-1 / (0.004 * sr)); SVF a, b;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            double f = f0 * (1 + vib * std::sin(2 * M_PI * 5.5 * t)) * std::pow(2.0, ps() * 0.8 * std::sin(2 * M_PI * 0.6 * t) / 12);
            double src = blepSaw(ph, f, sr), v = 0.5 + 0.5 * std::sin(2 * M_PI * rate * t);
            double y = a.band(src, 300 + 500 * v, 8, sr) + 0.7 * b.band(src, 700 + 1500 * std::pow(1 - v, 1.5), 10, sr);
            double gate = ps() > 0.4 ? (std::sin(2 * M_PI * t / (s16 * 2)) > -0.2 ? 1.0 : 0.15) : 1.0; gs = gate + (gs - gate) * gk;
            mono[i] = y * gs * std::pow(std::sin(M_PI * pos), 0.5); }
        smoothGate(); delayFb = 0.2 + 0.2 * ps();
    }
    void acid() {
        shaman::AcidEngine e; e.prepare(sr); int s32 = (int)(s16 / 2 * sr);
        int steps = p.lengthBars * 32; std::vector<shaman::MidiEv> ev;
        double gapChance = 0.45 - 0.25 * ps();
        for (int k = 0; k < steps; ++k) { if (p.oneHit && !ev.empty()) break; if (prnd() < gapChance) continue;
            int deg = prndi(0, 9); double f = note(deg, 4); int midi = (int)std::lround(69 + 12 * std::log2(f / 440.0));
            bool slide = prnd() < 0.25 + 0.4 * ps(); int t = k * s32; const int vel = prnd() < 0.25 ? 120 : 80;
            // 2.14.3 DRAG MIDI = the 303's own articulation: a slide note overlaps the next one (LEGATO slides it), an accent is louder
            notesOut.push_back({ k * s32 / sr, semisOf(deg), (slide ? s32 + s32 / 6 : s32 * 2 / 3) / sr, vel / 120.0f });
            ev.push_back({ t, 0, midi, vel }); ev.push_back({ t + (slide ? s32 + s32 / 6 : s32 * 2 / 3), 1, midi, 0 }); }
        std::sort(ev.begin(), ev.end(), [](auto& a, auto& b) { return a.offset < b.offset || (a.offset == b.offset && a.type > b.type); });
        std::vector<float> y(N); size_t k = 0;
        for (size_t s0 = 0; s0 < N; s0 += 64) { double pos = (double)s0 / N; shaman::EngineParams q;
            q.cutoff = 0.4 + (0.2 + 0.2 * ps()) * std::sin(M_PI * pos); q.resonance = 0.72 + 0.22 * ps(); q.decaySec = 0.09; q.envMod = 1.1 + 0.4 * ps(); q.drive = 1.4;
            e.setParams(q); int len = (int)std::min<size_t>(64, N - s0); std::vector<shaman::MidiEv> loc;
            while (k < ev.size() && ev[k].offset < (int)(s0 + len)) { auto m = ev[k++]; m.offset -= (int)s0; loc.push_back(m); }
            shaman::renderBlock(e, y.data() + s0, len, loc.data(), (int)loc.size()); }
        for (size_t i = 0; i < N; ++i) mono[i] = y[i];
        delayFb = 0.25 + 0.2 * ps();
    }
    void phaser() {
        double f0 = note(0, 4), ph[4] = { 0, .3, .6, .1 }; double rate = (2 + 6 * ps()) / bar;
        Biquad lp = Biquad::lp(2500, sr); double z[4] = { 0 }, zr[4] = { 0 };
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            double d = (blepSaw(ph[0], f0 * 0.992, sr) + blepSaw(ph[1], f0, sr) + blepSaw(ph[2], f0 * 1.009, sr)) / 3;
            if (ps() > 0.5) d += 0.5 * blepSaw(ph[3], note(4, 4), sr);
            d = lp(d);
            auto stage = [&](double x, double* zz, double lfo) { double fc = 300 + (1500 + 2500 * ps()) * lfo, tn = std::tan(M_PI * fc / sr), g = (tn - 1) / (tn + 1);
                for (int s = 0; s < 4; ++s) { double o = g * x + zz[s]; zz[s] = x - g * o; x = o; } return x; };
            double l1 = 0.5 + 0.5 * std::sin(2 * M_PI * rate * t), l2 = 0.5 + 0.5 * std::sin(2 * M_PI * rate * t + 1.3);
            double env = std::pow(std::sin(M_PI * pos), 1.2);
            L[i] = (d + stage(d, z, l1)) * env; R[i] = (d + stage(d, zr, l2)) * env; }
        stereoDone = true; delayFb = 0.15;
    }
    void glitch() {
        int steps = p.lengthBars * 32; std::vector<int> motif(8); for (auto& m : motif) m = rndi(0, 9);
        for (int k = 0; k < steps; ++k) { if (rnd() < 0.2 - 0.1 * ps()) continue;
            int rep = (ps() > 0.5 && rnd() < ps() * 0.5) ? 2 : 1;
            for (int r = 0; r < rep; ++r) { double dur = s16 / 2 * 0.7 / rep, f = note(motif[k % 8] + (rnd() < 0.2 * ps() ? 7 : 0), 5);
                std::vector<double> s(at(dur));
                for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; s[i] = (std::sin(2 * M_PI * f * t) + 0.4 * std::sin(2 * M_PI * f * 2.76 * t)) * std::exp(-t / 0.02); }
                fade(s, at(0.0005), at(0.004)); add(mono, at(k * s16 / 2 + r * s16 / 2 / rep), s); } }
        delayFb = 0.25 + 0.2 * ps();
    }
    void ufo() {
        double f0 = note(rndi(2, 6), 5), a = 0, b = 0, depth = 0.3 + 0.9 * ps(), ring = 0.3 + 0.15 * rnd();
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            double f = f0 * std::pow(2.0, std::sin(2 * M_PI * 0.3 * t * (1 + ps())) * depth) * (1 + 0.02 * std::sin(2 * M_PI * 6 * t));
            a += 2 * M_PI * f / sr; b += 2 * M_PI * f * ring / sr;
            double s = std::sin(a) * (ps() > 0.2 ? std::sin(b) : 1.0) * std::pow(std::sin(M_PI * pos), 0.7);
            double pan = 0.5 + 0.4 * std::sin(2 * M_PI * t / bar);
            L[i] = s * std::cos(pan * M_PI / 2); R[i] = s * std::sin(pan * M_PI / 2); }
        stereoDone = true; delayFb = 0.2;
    }
    void sonar() {
        int count = 2 + (int)(2 * ps());
        for (int c = 0; c < count; ++c) { double f = note(rndi(0, 7), 5), dur = 0.4; std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; s[i] = std::sin(2 * M_PI * f * t * (1 + 0.01 * ps() * t)) * std::exp(-t / 0.12); }
            fade(s, at(0.002), at(0.02)); add(mono, at(rndi(0, p.lengthBars * 16 - 4) * s16), s); }
        reverbAmt = 0.25; delayFb = 0.5 + 0.2 * ps();
    }
    void chirps() {
        int steps = p.lengthBars * 16;
        for (int k = 0; k < steps; ++k) { if (rnd() > 0.35 + 0.3 * ps()) continue;
            double f1 = note(rndi(5, 12), 5), f2 = note(rndi(5, 12), 5); int trill = 2 + rndi(0, (int)(4 * ps()) + 1);
            for (int r = 0; r < trill; ++r) { double dur = s16 / trill * 0.9; std::vector<double> s(at(dur)); double ph = 0;
                for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, f = (r % 2 ? f2 : f1) * (1 + 0.3 * ps() * std::sin(M_PI * t / dur)); ph += 2 * M_PI * f / sr; s[i] = std::sin(ph) * std::sin(M_PI * t / dur); }
                add(mono, at(k * s16 + r * s16 / trill), s, 0.8); } }
        lowpassAll(10000); delayFb = 0.3 + 0.2 * ps();
    }
    void metal() {
        static const double part[] = { 1, 2.76, 5.40, 8.93, 13.34 }; int steps = p.lengthBars * 16;
        for (int k = 0; k < steps; ++k) { if (prnd() > 0.22 + 0.25 * ps()) continue;
            double f = note(prndi(0, 7), 4), dur = 0.6; std::vector<double> s(at(dur)); int np = 3 + (int)(2 * ps());
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, v = 0;
                for (int q = 0; q < np; ++q) v += std::sin(2 * M_PI * f * part[q] * t) * std::exp(-t / (0.25 / (1 + q))) / (1 + q);
                if (ps() > 0.6) v *= 0.6 + 0.4 * std::sin(2 * M_PI * f * 1.414 * t);   // ring-mod above the root: no low-end mud
                s[i] = v; }
            fade(s, at(0.001), at(0.03)); add(mono, at(k * s16), s, 0.7); }
        lowpassAll(11000); delayFb = 0.3 + 0.2 * ps(); reverbAmt = 0.2;
    }
    void yoy() {
        int steps = p.lengthBars * 8; double ph = 0; SVF f;
        for (int k = 0; k < steps; ++k) { if (rnd() > 0.5 + 0.3 * ps()) continue;
            double fr = note(rndi(0, 5), 3), dur = s16 * 2 * 0.95; std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, e = std::sin(M_PI * t / dur);
                double fc = 250 + (1200 + 2500 * ps()) * std::pow(e, 1.5);
                s[i] = f.band(blepSaw(ph, fr, sr), fc, 4 + 10 * ps(), sr) * e; }
            add(mono, at(k * s16 * 2), s); }
        delayFb = 0.3 + 0.2 * ps();
    }
    void shimmer() {
        int grains = (int)(p.lengthBars * (40 + 120 * ps()));
        for (int g = 0; g < grains; ++g) { double pos = rnd(); double dens = std::sin(M_PI * pos); if (rnd() > dens) continue;
            double f = note(rndi(0, 9) + (rnd() < ps() * 0.5 ? 7 : 0), 6), dur = 0.03 + 0.06 * rnd(); std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; s[i] = std::sin(2 * M_PI * f * t) * std::sin(M_PI * t / dur); }
            size_t st = at(pos * p.lengthBars * bar); double pan = rnd();
            for (size_t i = 0; i < s.size() && st + i < N; ++i) { L[st + i] += s[i] * std::cos(pan * M_PI / 2) * 0.5; R[st + i] += s[i] * std::sin(pan * M_PI / 2) * 0.5; } }
        stereoDone = true; reverbAmt = 0.35; delayFb = 0.3;
    }

    // ---- shared processing
    // ---------------- Risers & Impacts (risers end exactly at the end of their length = the drop)
    void noiseRiser() {
        SVF fl, fr; std::normal_distribution<double> g(0, 1); double top = (5000 + 5000 * p.tone) * om_(), ph = 0;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = (double)i / N, c = std::pow(x, 1.6);
            double fc = 300 * om_() * std::pow(top / (300 * om_()), c), q = 2 + (5 + 8 * ps()) * x;
            double a = std::pow(x, 2.2) * 0.9 + 0.02, rate = 0.5 * std::pow(2.0, (3 + 3 * ps()) * x); ph += 2 * M_PI * rate / sr;
            double pan = 0.5 + 0.45 * x * std::sin(ph);
            double l = fl.band(g(rng), fc, q, sr), r = fr.band(g(rng), fc * (1 + 0.02 * ps()), q, sr);
            L[i] = l * a * std::cos(pan * M_PI / 2) * 1.4; R[i] = r * a * std::sin(pan * M_PI / 2) * 1.4; }
        stereoDone = true; delayFb = 0.1;
    }
    void sawRiser() {
        int voices = 3 + (int)(4 * ps()); std::vector<double> phl(voices, 0), phr(voices, 0); double octs = 1 + 2 * ps(), f0 = note(0, 3);
        Biquad lpl, lpr; SVF sl, sr2;
        for (size_t i = 0; i < N; ++i) { double x = (double)i / N, f = f0 * std::pow(2.0, octs * std::pow(x, 1.8)), l = 0, r = 0;
            for (int v = 0; v < voices; ++v) { double d = (v - voices / 2.0) * 0.006; l += blepSaw(phl[v], f * (1 + d), sr); r += blepSaw(phr[v], f * (1 - d), sr); }
            double fc = 300 * std::pow(9000.0 / 300, x);
            double a = (0.03 + 0.97 * std::pow(x, 2.0)) / voices;
            L[i] = sl.low(l, fc, 1.2 + 2 * ps(), sr) * a * 1.5; R[i] = sr2.low(r, fc, 1.2 + 2 * ps(), sr) * a * 1.5; }
        stereoDone = true; delayFb = 0.1;
    }
    void sirenRiser() {
        double f0 = note(0, 4), a = 0, b = 0;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = (double)i / N;
            double rate = 2 + (6 + 14 * ps()) * x * x; b += 2 * M_PI * rate / sr;
            double f = f0 * std::pow(2.0, (1 + ps()) * x) * (1 + (0.04 + 0.08 * ps()) * std::sin(b));
            a += 2 * M_PI * f / sr; double idx = 0.3 + 2.5 * ps() * x;
            double s = std::sin(a + idx * std::sin(2 * a)) * (0.05 + 0.95 * std::pow(x, 1.8));
            double pan = 0.5 + 0.35 * std::sin(b * 0.5);
            L[i] = s * std::cos(pan * M_PI / 2); R[i] = s * std::sin(pan * M_PI / 2); (void)t; }
        stereoDone = true; delayFb = 0.15;
    }
    void snareRoll() {   // 8ths -> 16ths -> 32nds -> 64ths, opening up and rising in pitch
        std::normal_distribution<double> g(0, 1); double total = p.lengthBars * bar, t = 0; int hit = 0;
        while (t < total - 0.01) { double x = t / total; double step = x < 0.25 ? s16 * 2 : x < 0.5 ? s16 : x < 0.75 ? s16 / 2 : s16 / 4;
            double dur = std::min(0.12, step * 1.5), body = note(0, 4) * std::pow(2.0, 1.5 * x); std::vector<double> s(at(dur)); Biquad hp = Biquad::hp(400 + 3000 * x, sr);
            for (size_t i = 0; i < s.size(); ++i) { double tt = i / sr; s[i] = (hp(g(rng)) * 0.8 + 0.5 * std::sin(2 * M_PI * body * tt)) * std::exp(-tt / (0.03 + 0.02 * ps())); }
            fade(s, at(0.0005), at(0.005)); add(mono, at(t), s, 0.15 + 0.85 * std::pow(x, 1.5) * (hit % 4 == 0 ? 1.0 : 0.85)); t += step; ++hit; }
        delayFb = 0.15 + 0.2 * ps(); reverbAmt = 0.15;
    }
    void reverseSwell() {   // a reverb-washed chord played backwards, swelling into the drop
        std::vector<double> chord(N, 0.0); double fs_[3] = { note(0, 4), note(4, 4), note(7, 4) }, ph[3] = { 0, 0, 0 };
        size_t hitLen = std::min(N, at(0.4));
        for (size_t i = 0; i < hitLen; ++i) { double t = i / sr, v = 0; for (int k = 0; k < 3; ++k) v += blepSaw(ph[k], fs_[k], sr); chord[i] = v / 3 * std::exp(-t / 0.15); }
        Biquad lp = Biquad::lp(2500 + 4000 * p.tone, sr); for (auto& v : chord) v = lp(v);
        reverb(chord, 0.85, 1.6 + 0.6 * ps()); reverb(chord, 0.6, 1.25);
        for (size_t i = 0; i < N; ++i) mono[i] = chord[N - 1 - i];
        delayFb = 0.05;
    }
    void downlifter() {
        SVF f; std::normal_distribution<double> g(0, 1); double ph = 0;
        for (size_t i = 0; i < N; ++i) { double x = (double)i / N; double fc = 8000 * om_() * std::pow(150.0 / 8000, x);
            double n = f.low(g(rng), fc, 1.5 + 4 * ps(), sr); ph += 2 * M_PI * (880 * om_() * std::pow(55.0 / 880, std::pow(x, 0.7))) / sr;
            mono[i] = (0.7 * n + 0.45 * std::sin(ph)) * std::pow(1 - x, 1.4); }
        reverbAmt = 0.35; delayFb = 0.15;
    }
    void boom() {
        std::normal_distribution<double> g(0, 1); double f = note(0, 1), ph = 0; Biquad bp = Biquad::hp(800, sr);
        for (size_t i = 0; i < N; ++i) { double t = i / sr; ph += 2 * M_PI * (f + 120 * std::exp(-t / 0.05)) / sr;
            double b = std::sin(ph) * std::exp(-t / (0.6 + 0.6 * ps())), c = bp(g(rng)) * std::exp(-t / 0.04) * 0.6;
            mono[i] = std::tanh((1.2 + ps()) * b) + c; }
        reverbAmt = 0.5 + 0.3 * ps(); delayFb = 0.05;
    }
    void subDrop() {
        double f1 = note(0, 3), f2 = note(0, 1), ph = 0, len = std::min((double)N / sr, 1.5 * bar);
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = std::min(1.0, t / len);
            ph += 2 * M_PI * f1 * std::pow(f2 / f1, std::pow(x, 0.5)) / sr;
            mono[i] = std::tanh((1 + 1.5 * ps()) * std::sin(ph)) * (t < len ? std::pow(1 - x, 0.6) : 0.0); }
        delayFb = 0.0;
    }
    void crash() {
        std::normal_distribution<double> g(0, 1); static const double part[] = { 1, 1.47, 2.09, 2.56, 3.21 }; double f = note(0, 5);
        Biquad hp = Biquad::hp(2500, sr);
        for (size_t i = 0; i < N; ++i) { double t = i / sr, m = 0; for (int q = 0; q < 5; ++q) m += std::sin(2 * M_PI * f * part[q] * t);
            mono[i] = (hp(g(rng)) * 0.9 + 0.15 * m * (0.3 + ps())) * std::exp(-t / (0.5 + 0.8 * ps())); }
        reverbAmt = 0.4 + 0.2 * ps(); delayFb = 0.1;
    }

    // ---------------- Dark: low and heavy, living between the bass and the mids
    void growl() {          // distorted low saw+square through morphing vowel formants, 8th-note rhythm
        double ph1 = 0, ph2 = 0.3, f0 = note(rndi(0, 2), 2), gs = 0, gk = std::exp(-1 / (0.006 * sr)); SVF a, b;
        std::vector<int> pat(16); for (auto& v : pat) v = rnd() < 0.55 + 0.3 * ps();
        double rate = (1 + 5 * ps()) / bar;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N; int step = (int)(t / (s16 * 2)) % 16;
            double f = f0 * (1 + 0.15 * ps() * std::sin(2 * M_PI * rate * 0.5 * t));
            double x = blepSaw(ph1, f, sr) + 0.6 * blepSaw(ph2, f * 1.005, sr);
            x = std::tanh((1.5 + 3 * ps()) * x);
            double v = 0.5 + 0.5 * std::sin(2 * M_PI * rate * t);
            double y = a.band(x, 220 + 380 * v, 5 + 6 * ps(), sr) + 0.8 * b.band(x, 650 + 700 * (1 - v), 7, sr);
            double gate = pat[step] ? 1.0 : 0.08; gs = gate + (gs - gate) * gk;
            mono[i] = y * gs * std::pow(std::sin(M_PI * pos), 0.3); }
        delayFb = 0.2;
    }
    void abyss() {          // detuned low saws + fifth, slow resonant filter breathing, swells over the length
        double ph[6] = { 0, .2, .4, .6, .1, .5 }, f0 = note(0, 2), f5 = note(4, 2); SVF fl, fr;
        double rate = (0.5 + 2 * ps()) / bar;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            double drift = 1 + 0.004 * ps() * std::sin(2 * M_PI * 0.13 * t);
            double l = blepSaw(ph[0], f0 * 0.997 * drift, sr) + blepSaw(ph[1], f0 * 1.003, sr) + 0.7 * blepSaw(ph[2], f5 * drift, sr);
            double r = blepSaw(ph[3], f0 * 1.002, sr) + blepSaw(ph[4], f0 * 0.996 * drift, sr) + 0.7 * blepSaw(ph[5], f5 * 1.004, sr);
            double fc = 150 + (500 + 600 * ps()) * (0.5 - 0.5 * std::cos(2 * M_PI * rate * t));
            double env = std::pow(std::sin(M_PI * pos), 1.1) / 3;
            L[i] = fl.low(l, fc, 2 + 4 * ps(), sr) * env; R[i] = fr.low(r, fc * 1.03, 2 + 4 * ps(), sr) * env; }
        stereoDone = true; delayFb = 0.1; reverbAmt = 0.2;
    }
    void machine() {        // noise through tuned comb filters (metal), gated in a 16th groove with accents
        std::normal_distribution<double> g(0, 1); double f = note(rndi(0, 4), 3); size_t D = std::max<size_t>(2, (size_t)(sr / f));
        std::vector<double> comb(D, 0.0), comb2(D * 3 / 2 + 1, 0.0); size_t w = 0, w2 = 0; double fb = 0.86 + 0.1 * ps(), lp = 0;
        std::vector<int> pat(16); for (int k = 0; k < 16; ++k) pat[k] = (k % 4 == 2) ? 2 : (rnd() < 0.35 + 0.35 * ps() ? 1 : 0);
        int hold = 1 + (int)(ps() * 6); double held = 0; int cnt = 0;
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int step = (int)(t / s16) % 16; double ts = std::fmod(t, s16);
            double env = pat[step] ? std::exp(-ts / (pat[step] == 2 ? 0.09 : 0.04)) : 0.0;
            double x = g(rng) * env;
            if (cnt++ % hold == 0) held = x; x = held;                    // sample-rate crush grows with PSYCH
            lp += 0.35 * (x - lp);
            double y = lp + fb * comb[w]; comb[w] = y; w = (w + 1) % D;
            double y2 = lp + (fb - 0.05) * comb2[w2]; comb2[w2] = y2; w2 = (w2 + 1) % comb2.size();
            mono[i] = std::tanh(0.25 * (y + 0.7 * y2)); }
        delayFb = 0.25; reverbAmt = 0.1;
    }
    void ghosts() {         // dark whispered vowels and a low moan gliding between scale notes
        std::normal_distribution<double> g(0, 1); SVF a, b, c; double ph = 0, f = note(0, 3), ft = f;
        double rate = (0.5 + 2 * ps()) / bar; double next = 0;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            if (t >= next) { ft = note(rndi(0, 5), 3); next = t + bar * (0.5 + rnd()); }
            f += (ft - f) * 0.00008; ph += 2 * M_PI * f / sr;
            double v = 0.5 + 0.5 * std::sin(2 * M_PI * rate * t), n = g(rng);
            double whisper = a.band(n, 350 + 350 * v, 9, sr) + 0.8 * b.band(n, 900 + 600 * (1 - v), 11, sr);
            double moan = c.low(std::sin(ph) + 0.3 * std::sin(2 * ph), 900, 1, sr) * (0.4 + 0.4 * ps());
            double swell = 0.35 + 0.65 * std::pow(0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * 1.5) - 1.5), 2.0);
            mono[i] = (whisper * 0.6 + moan) * swell * std::pow(std::sin(M_PI * pos), 0.4); }
        delayFb = 0.3; reverbAmt = 0.35;
    }
    void gong() {           // low inharmonic gongs with slow beating
        static const double part[] = { 1, 1.51, 2.0, 2.76, 3.58, 4.4 }; int hits = 1 + (int)(ps() * 2.5);
        for (int h = 0; h < hits; ++h) { double f = note(rndi(0, 4), 2) * (h ? 2 : 1), dur = std::min((double)N / sr, 2.5 * bar);
            std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, v = 0;
                for (int q = 0; q < 6; ++q) v += std::sin(2 * M_PI * f * part[q] * t * (1 + 0.0015 * q * std::sin(2 * M_PI * 0.7 * t))) * std::exp(-t / (1.6 / (1 + 0.5 * q))) / (1 + 0.6 * q);
                s[i] = v * (1 - std::exp(-t / 0.004)); }
            fade(s, at(0.002), at(0.05)); add(mono, at(h * p.lengthBars * bar / std::max(1, hits)), s, h ? 0.6 : 1.0); }
        reverbAmt = 0.4; delayFb = 0.1;
    }

    // ================= v1.2 families =================
    std::normal_distribution<double> nd { 0, 1 };
    double noise() { return nd(rng); }
    // ---- Jungle
    void crickets() {
        int bugs = 3 + (int)(4 * ps());
        for (int b = 0; b < bugs; ++b) { double f = note(rndi(0, 6), 7) * (0.9 + 0.2 * rnd()), pan = rnd(), rate = 20 + 25 * rnd(), start = rnd() * bar;
            for (double t0 = start; t0 < p.lengthBars * bar; t0 += bar * (0.5 + rnd())) { int pulses = 3 + rndi(0, 4);
                for (int k = 0; k < pulses; ++k) { std::vector<double> s(at(0.018)); for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; s[i] = std::sin(2 * M_PI * f * t * (1 + 0.04 * ps() * t / 0.018)) * std::sin(M_PI * t / 0.018); }
                    size_t st = at(t0 + k / rate); for (size_t i = 0; i < s.size() && st + i < N; ++i) { L[st + i] += s[i] * std::cos(pan * M_PI / 2) * 0.5; R[st + i] += s[i] * std::sin(pan * M_PI / 2) * 0.5; } } } }
        stereoDone = true; delayFb = 0.15; reverbAmt = 0.15;
    }
    void frogs() {
        int croaks = (int)(p.lengthBars * (2 + 3 * ps()));
        for (int c = 0; c < croaks; ++c) { double f0 = note(rndi(0, 4), 3), dur = 0.25 + 0.2 * rnd(), pr = 25 + 15 * rnd(); std::vector<double> s(at(dur)); SVF fa, fb; double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, e = std::sin(M_PI * t / dur); ph += 2 * M_PI * pr / sr; double pulse = std::pow(0.5 + 0.5 * std::sin(ph), 6);
                double src = std::sin(2 * M_PI * f0 * (1 + 0.2 * ps() * t) * t) * pulse; s[i] = (fa.band(src, 500 + 300 * e, 6, sr) + fb.band(src, 1100, 8, sr) * 0.6) * e; }
            add(mono, at(rnd() * (p.lengthBars * bar - dur)), s, 1.5); }
        delayFb = 0.2; reverbAmt = 0.2;
    }
    void drops() {
        int n = (int)(p.lengthBars * (6 + 10 * ps()));
        for (int c = 0; c < n; ++c) { double f0 = note(rndi(0, 7), 4), dur = 0.12; std::vector<double> s(at(dur)); double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f0 * (1 + (2 + 3 * ps()) * std::pow(t / dur, 0.6)) / sr; s[i] = std::sin(ph) * std::exp(-t / 0.03) * std::min(1.0, t / 0.002); }
            add(mono, at(rndi(0, p.lengthBars * 16 - 1) * s16 + rnd() * 0.02), s); }
        reverbAmt = 0.35; delayFb = 0.3;
    }
    void wood() {
        static const double r_[] = { 1, 2.32, 4.1 }; int steps = p.lengthBars * 16; std::vector<int> deg(16); for (auto& d : deg) d = prndi(0, 6);
        for (int k = 0; k < steps; ++k) { if (prnd() > 0.35 + 0.35 * ps()) continue; double f = note(deg[k % 16], 4), dur = 0.15; std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, v = 0; for (int q = 0; q < 3; ++q) v += std::sin(2 * M_PI * f * r_[q] * t) * std::exp(-t / (0.04 / (1 + q))) / (1 + q); s[i] = v; }
            fade(s, at(0.0005), at(0.01)); add(mono, at(k * s16), s, k % 4 == 0 ? 1.0 : 0.7); }
        delayFb = 0.25;
    }
    // ---- Tribal
    void didge() {
        double ph = 0, f = note(0, 2); SVF a, b; std::vector<int> acc(16); for (auto& v : acc) v = prnd() < 0.3 + 0.3 * ps();
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N; int st = (int)(t / s16) % 16;
            double mouth = 0.5 + 0.5 * std::sin(2 * M_PI * t / (s16 * (2 + 2 * (1 - ps()))));
            double x = std::tanh(2.5 * blepSaw(ph, f * (1 + 0.003 * std::sin(2 * M_PI * 5 * t)), sr));
            double y = a.band(x, 300 + 900 * mouth, 4, sr) + 0.6 * b.band(x, 1500 + 800 * mouth, 6, sr) + 0.5 * x;
            double accent = acc[st] ? 1.0 + 0.6 * std::exp(-std::fmod(t, s16) / 0.05) : 1.0;
            mono[i] = y * accent * std::pow(std::sin(M_PI * pos), 0.2) * 0.5; }
        delayFb = 0.1; reverbAmt = 0.1;
    }
    void om() {
        double ph[4] = { 0, .25, .5, .75 }; double fs_[4] = { note(0, 2), note(0, 2) * 1.004, note(4, 2), note(0, 3) * 0.997 };
        SVF f1[4], f2[4];
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, v = std::min(1.0, pos * 1.6);    // "o" -> "m"
            double F1 = 450 - 200 * v, F2 = 850 - 250 * v, y = 0;
            for (int k = 0; k < 4; ++k) { double src = blepSaw(ph[k], fs_[k] * (1 + 0.004 * std::sin(2 * M_PI * (4.5 + k * 0.3) * t)), sr);
                y += f1[k].band(src, F1, 6, sr) + 0.5 * f2[k].band(src, F2, 8, sr); }
            mono[i] = y * std::pow(std::sin(M_PI * pos), 0.6) * 0.35; }
        reverbAmt = 0.35; delayFb = 0.1;
    }
    void jawHarp() {
        double ph = 0, f = note(0, 3); SVF a; int steps = p.lengthBars * 8; std::vector<int> on(8); for (auto& v : on) v = rnd() < 0.6 + 0.3 * ps();
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int st = (int)(t / (s16 * 2)) % 8; double ts = std::fmod(t, s16 * 2);
            double x = blepSaw(ph, f, sr); x = x > 0.6 ? 1 : -0.3;                      // buzzy reed
            double sweep = on[st] ? std::exp(-ts / (0.06 + 0.1 * ps())) : 0.0;
            double y = a.band(x, 350 + 2600 * sweep, 10 + 10 * ps(), sr);
            mono[i] = y * (on[st] ? std::min(1.0, ts / 0.003) * std::exp(-ts / 0.35) : 0.0); }
        (void) steps; delayFb = 0.2;
    }
    void toms() {
        int steps = p.lengthBars * 16; std::vector<int> pat(16); for (auto& v : pat) v = rnd() < 0.35 + 0.3 * ps() ? rndi(0, 3) : -1;
        for (int k = 0; k < steps; ++k) { int d = pat[k % 16]; bool roll = ps() > 0.6 && (k % 16) >= 12 && rnd() < 0.5;
            if (d < 0 && !roll) continue; int hits = roll ? 2 : 1;
            for (int h = 0; h < hits; ++h) { double f = note(std::max(0, d) * 2, 2) * 1.5, dur = 0.35; std::vector<double> s(at(dur)); double ph = 0;
                for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f * (1 + 0.8 * std::exp(-t / 0.03)) / sr; s[i] = (std::sin(ph) + 0.15 * noise() * std::exp(-t / 0.01)) * std::exp(-t / 0.18); }
                fade(s, at(0.0005), at(0.02)); add(mono, at(k * s16 + h * s16 / 2), s, k % 4 == 0 ? 1.0 : 0.75); } }
        delayFb = 0.15; reverbAmt = 0.15;
    }
    // ---- Sci-Fi
    void bleeps() {
        int steps = p.lengthBars * 32; double ph = 0;
        for (int k = 0; k < steps; ++k) { if (rnd() > 0.35 + 0.4 * ps()) continue; double f = note(rndi(0, 9), 5), dur = s16 / 2 * 0.8; std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { s[i] = blepPulse(ph, f, sr, 0.5) * 0.5; }
            fade(s, at(0.001), at(0.004)); add(mono, at(k * s16 / 2), s); }
        int hold = 1 + (int)(3 * ps()); double held = 0; for (size_t i = 0; i < N; ++i) { if (i % hold == 0) held = std::round(mono[i] * 6) / 6; mono[i] = held; }
        lowpassAll(9000); delayFb = 0.3;
    }
    void radio() {
        SVF a; double ph = 0, wf = note(4, 6), target = wf;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            double dial = 0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * (1.5 - ps())) + 3 * std::sin(2 * M_PI * t / (bar * 3.7)));
            if (i % at(0.25) == 0) target = note(rndi(0, 9), 5 + rndi(0, 1)); wf += (target - wf) * 0.0004;
            ph += 2 * M_PI * wf / sr;
            double hiss = a.band(noise(), 400 + 3500 * dial, 2 + 6 * ps(), sr) * 0.5, whistle = std::sin(ph) * (0.2 + 0.3 * std::pow(std::sin(M_PI * dial), 8));
            double am = 0.6 + 0.4 * std::sin(2 * M_PI * 50 * t * ps());
            mono[i] = (hiss + whistle) * am * std::pow(std::sin(M_PI * pos), 0.3); }
        delayFb = 0.15;
    }
    void robot() {
        double ph = 0, f = note(rndi(0, 2), 3); SVF a, b; static const double v1[] = { 730, 270, 300, 530, 660 }, v2[] = { 1090, 2290, 870, 1840, 1720 };
        std::vector<int> syl(8); for (auto& x : syl) x = rndi(0, 4);
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int st = (int)(t / (s16 * 2)) % 8; double ts = std::fmod(t, s16 * 2);
            double fr = f * (1 + (rnd() < 0.0005 * ps() ? 0.5 : 0)); double x = blepSaw(ph, fr, sr) * std::sin(2 * M_PI * f * 1.5 * t * ps() + 1);
            double y = a.band(x, v1[syl[st]], 10, sr) + 0.7 * b.band(x, v2[syl[st]], 12, sr);
            double gate = std::min(1.0, ts / 0.005) * (ts < s16 * 1.6 ? 1.0 : std::exp(-(ts - s16 * 1.6) / 0.01));
            mono[i] = y * gate; }
        delayFb = 0.2;
    }
    void teleport() {
        int per = std::max(1, p.lengthBars); double ph = 0;
        for (int b = 0; b < per; ++b) { double dur = bar * 0.75; std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = t / dur; double f = note(0, 4) * std::pow(2.0, (2 + 2 * ps()) * x);
                ph += 2 * M_PI * f / sr; s[i] = std::sin(ph + (1 + 3 * ps()) * std::sin(ph * 2.01)) * std::sin(M_PI * x) * (0.6 + 0.4 * std::sin(2 * M_PI * 30 * t)); }
            add(mono, at(b * bar), s); }
        for (int g = 0; g < 60 * p.lengthBars; ++g) { double f = note(rndi(5, 12), 6), d = 0.04; std::vector<double> s(at(d)); for (size_t i = 0; i < s.size(); ++i) s[i] = std::sin(2 * M_PI * f * i / sr) * std::sin(M_PI * i / s.size()) * 0.3;
            add(mono, at(rnd() * p.lengthBars * bar), s); }
        reverbAmt = 0.3; delayFb = 0.3;
    }
    // ---- Arps & Stabs
    std::vector<int> arpDegrees() { std::vector<int> base = { 0, 2, 4, 7 }; if (ps() > 0.5) base.push_back(9); if (ps() > 0.8) base.push_back(11);
        int mode = prndi(0, 2); std::vector<int> o = base; if (mode == 1) std::reverse(o.begin(), o.end()); if (mode == 2) { auto r = base; std::reverse(r.begin(), r.end()); o.insert(o.end(), r.begin() + 1, r.end() - 1); } if (p.patternSeed) { std::shuffle(o.begin() + 1, o.end(), prng); if (std::uniform_real_distribution<double>(0, 1)(prng) < 0.5) for (size_t q = 1; q < o.size(); q += 3) o[q] += 7; }   // NEW NOTES: new order / octave jumps
        return o; }
    void acidArp() {
        shaman::AcidEngine e; e.prepare(sr); int s16i = (int)(s16 * sr); auto deg = arpDegrees(); std::vector<shaman::MidiEv> ev;
        for (int k = 0; k < p.lengthBars * 16; ++k) { if (p.oneHit && k > 0) break; double f = note(deg[k % deg.size()], 3); int midi = (int)std::lround(69 + 12 * std::log2(f / 440.0)); bool sl = prnd() < 0.2 + 0.3 * ps();
            notesOut.push_back({ k * s16, semisOf(deg[k % deg.size()]), (sl ? s16i + s16i / 6 : s16i / 2) / sr, k % 4 == 0 ? 1.0f : 0.67f });   // 2.14.3: the real gate + slides
            ev.push_back({ k * s16i, 0, midi, k % 4 == 0 ? 120 : 80 }); ev.push_back({ k * s16i + (sl ? s16i + s16i / 6 : s16i / 2), 1, midi, 0 }); }
        std::sort(ev.begin(), ev.end(), [](auto& a, auto& b) { return a.offset < b.offset || (a.offset == b.offset && a.type > b.type); });
        std::vector<float> y(N); size_t k = 0;
        for (size_t s0 = 0; s0 < N; s0 += 64) { double pos = (double)s0 / N; shaman::EngineParams q; q.cutoff = 0.3 + 0.35 * std::sin(M_PI * pos); q.resonance = 0.65 + 0.3 * ps(); q.decaySec = 0.15;
            e.setParams(q); int len = (int)std::min<size_t>(64, N - s0); std::vector<shaman::MidiEv> loc;
            while (k < ev.size() && ev[k].offset < (int)(s0 + len)) { auto m = ev[k++]; m.offset -= (int)s0; loc.push_back(m); }
            shaman::renderBlock(e, y.data() + s0, len, loc.data(), (int)loc.size()); }
        for (size_t i = 0; i < N; ++i) mono[i] = y[i]; delayFb = 0.3;
    }
    void goaArp() {
        auto deg = arpDegrees(); double ph[2] = { 0, 0.5 }; SVF f;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N; int k = (int)(t / s16); double ts = std::fmod(t, s16);
            double fr = note(deg[k % deg.size()], 4); double x = blepSaw(ph[0], fr, sr) + blepSaw(ph[1], fr * 1.007, sr);
            double env = std::exp(-ts / (0.04 + 0.06 * ps())); double fc = 300 + (1500 + 3000 * std::sin(M_PI * pos)) * env;
            mono[i] = f.low(x, fc, 2 + 4 * ps(), sr) * std::min(1.0, ts / 0.002) * (ts < s16 * 0.85 ? 1.0 : 0.3) * 0.5; }
        delayFb = 0.35;
    }
    void pluckArp() {
        auto deg = arpDegrees();
        for (int k = 0; k < p.lengthBars * 16; ++k) { if (p.oneHit && k > 0) break; if (prnd() < 0.15 * (1 - ps())) continue; notesOut.push_back({ k * s16, semisOf(deg[k % deg.size()]), s16 * 0.9, 0.85f }); double f = note(deg[k % deg.size()], 4); size_t D = std::max<size_t>(2, (size_t)(sr / f));
            std::vector<double> buf(D); for (auto& v : buf) v = noise() * 0.5; std::vector<double> s(at(0.6)); size_t w = 0; double damp = 0.996 - 0.006 * (1 - ps());
            for (size_t i = 0; i < s.size(); ++i) { double a = buf[w], b = buf[(w + 1) % D]; double v = damp * 0.5 * (a + b); buf[w] = v; w = (w + 1) % D; s[i] = a; }
            fade(s, at(0.0005), at(0.02)); add(mono, at(k * s16), s, k % 4 == 0 ? 0.9 : 0.65); }
        delayFb = 0.35; reverbAmt = 0.15;
    }
    void stabs() {
        std::vector<int> chord = { 0, 2, 4 }; if (ps() > 0.5) chord.push_back(6); if (ps() > 0.75) chord[1] = 3;
        std::vector<int> when; for (int k = 0; k < p.lengthBars * 16; ++k) if ((k % 16 == 2 || k % 16 == 10 || (ps() > 0.6 && k % 16 == 7)) && prnd() < 0.85) when.push_back(k);
        for (int k : when) { int root = prndi(0, 3); double dur = s16 * (1.5 + ps()); std::vector<double> s(at(dur)); std::vector<double> ph(chord.size() * 2, 0.0); SVF f;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = 0; for (size_t c = 0; c < chord.size(); ++c) { double fr = note(root + chord[c], 4); x += blepSaw(ph[c * 2], fr * 0.996, sr) + blepSaw(ph[c * 2 + 1], fr * 1.004, sr); }
                s[i] = f.low(x / chord.size(), 400 + 5000 * std::exp(-t / 0.08), 1.5, sr) * std::exp(-t / (dur * 0.5)); }
            fade(s, at(0.001), at(0.01)); add(mono, at(k * s16), s, 0.6); }
        delayFb = 0.35; reverbAmt = 0.2;
    }
    // ---- Atmos
    void spacePad() {
        int voices = 6; std::vector<double> phl(voices, 0), phr(voices, 0); int degs[] = { 0, 2, 4, 7, 9, 11 }; SVF fl, fr;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, l = 0, r = 0;
            for (int v = 0; v < voices; ++v) { double f = note(degs[v] + (v > 3 && ps() < 0.4 ? -7 : 0), 3); l += blepSaw(phl[v], f * (1 - 0.003 * v), sr); r += blepSaw(phr[v], f * (1 + 0.003 * v), sr); }
            double fc = 400 + (800 + 1500 * ps()) * (0.5 - 0.5 * std::cos(2 * M_PI * t / (bar * 2)));
            double env = std::pow(std::sin(M_PI * pos), 0.8) / voices;
            L[i] = fl.low(l, fc, 1.5, sr) * env; R[i] = fr.low(r, fc, 1.5, sr) * env; }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.1;
    }
    void choir() {
        const int V = 5; double ph[V] = { 0 }; int degs[V] = { 0, 2, 4, 7, 9 }; SVF a[V], b[V];
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, y = 0;
            double vow = 0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * (2 - ps())));
            for (int v = 0; v < V; ++v) { double f = note(degs[v], 3) * (1 + 0.006 * std::sin(2 * M_PI * (5 + v * 0.4) * t + v));
                double src = blepSaw(ph[v], f, sr); y += a[v].band(src, 650 + 150 * vow, 7, sr) + 0.6 * b[v].band(src, 1100 - 300 * vow, 9, sr); }
            mono[i] = y * std::pow(std::sin(M_PI * pos), 0.7) * 0.25; }
        reverbAmt = 0.45; delayFb = 0.1;
    }
    void grainCloud() {
        int grains = (int)(p.lengthBars * (80 + 200 * ps()));
        for (int g = 0; g < grains; ++g) { double pos = rnd(); if (rnd() > std::sin(M_PI * pos)) continue;
            double f = note(rndi(0, 9), 4 + rndi(0, 1)), dur = 0.06 + 0.12 * rnd(); std::vector<double> s(at(dur)); double ph = rnd();
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; s[i] = (std::sin(2 * M_PI * f * t + ph) + 0.3 * std::sin(4 * M_PI * f * t)) * std::pow(std::sin(M_PI * t / dur), 2); }
            size_t st = at(pos * p.lengthBars * bar); double pan = rnd();
            for (size_t i = 0; i < s.size() && st + i < N; ++i) { L[st + i] += s[i] * std::cos(pan * M_PI / 2) * 0.35; R[st + i] += s[i] * std::sin(pan * M_PI / 2) * 0.35; } }
        stereoDone = true; reverbAmt = 0.35; delayFb = 0.2;
    }
    void wind() {
        SVF fl, fr; double whistleF = note(rndi(0, 5), 5);
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            double gust = 0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * 1.3)) * std::sin(2 * M_PI * t / (bar * 0.7) + 1);
            double fc = 300 + 2000 * gust, q = 2 + 10 * ps();
            double l = fl.band(noise(), fc, q, sr), r = fr.band(noise(), fc * 1.1, q, sr), w = ps() > 0.4 ? 0.15 * ps() * std::sin(2 * M_PI * whistleF * (1 + 0.02 * gust) * t) * gust : 0;
            double env = std::pow(std::sin(M_PI * pos), 0.5) * (0.3 + 0.7 * gust);
            L[i] = (l + w) * env; R[i] = (r + w) * env; }
        stereoDone = true; reverbAmt = 0.2; delayFb = 0.05;
    }
    // ---- Psy Perc
    void tabla() {
        int steps = p.lengthBars * 16; std::vector<int> pat(16); for (auto& v : pat) v = rnd() < 0.5 + 0.3 * ps() ? rndi(0, 2) : -1;
        for (int k = 0; k < steps; ++k) { int type = pat[k % 16]; if (type < 0) continue; double dur = type == 0 ? 0.5 : 0.18; std::vector<double> s(at(dur)); double ph = 0;
            double f = type == 0 ? note(0, 2) * 1.2 : note(rndi(2, 6), 4);
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; double bend = type == 0 ? 1 + 0.6 * (1 - std::exp(-t / 0.08)) : 1;
                ph += 2 * M_PI * f * bend / sr; s[i] = (std::sin(ph) + (type ? 0.5 * std::sin(2.76 * ph) : 0)) * std::exp(-t / (type == 0 ? 0.2 : 0.05)) + 0.2 * noise() * std::exp(-t / 0.004); }
            fade(s, at(0.0005), at(0.01)); add(mono, at(k * s16 + (k % 2 ? s16 * 0.08 * ps() : 0)), s, k % 4 == 0 ? 1.0 : 0.7); }
        delayFb = 0.15;
    }
    void clangs() {
        static const double part[] = { 1, 1.59, 2.14, 2.83, 3.71 }; int steps = p.lengthBars * 8;
        for (int k = 0; k < steps; ++k) { if (prnd() > 0.45 + 0.3 * ps()) continue; double f = note(prndi(0, 5), 3), dur = 0.4; std::vector<double> s(at(dur));
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, v = 0; for (int q = 0; q < 5; ++q) v += std::sin(2 * M_PI * f * part[q] * t) * std::exp(-t / (0.12 / (1 + 0.4 * q)));
                s[i] = std::tanh((1 + 2 * ps()) * v * 0.6) + 0.3 * noise() * std::exp(-t / 0.006); }
            fade(s, at(0.0005), at(0.02)); add(mono, at(k * s16 * 2 + (prnd() < 0.3 ? s16 : 0)), s, 0.7); }
        delayFb = 0.25; reverbAmt = 0.15;
    }
    void shakers() {
        Biquad hl = Biquad::hp(std::clamp(4000 * om_(), 800.0, 12000.0), sr), hr = Biquad::hp(std::clamp(4000 * om_(), 800.0, 12000.0), sr); double sw = 0.1 + 0.15 * ps();
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int k = (int)(t / s16); double ts = std::fmod(t, s16) - (k % 2 ? sw * s16 : 0); if (ts < 0) { L[i] = R[i] = 0; continue; }
            double accent = (k % 4 == 2) ? 1.0 : 0.6, env = accent * std::min(1.0, ts / 0.004) * std::exp(-ts / (0.025 + 0.03 * ps()));
            double pan = 0.5 + 0.3 * std::sin(2 * M_PI * t / bar);
            L[i] = hl(noise()) * env * std::cos(pan * M_PI / 2); R[i] = hr(noise()) * env * std::sin(pan * M_PI / 2); }
        stereoDone = true; delayFb = 0.1;
    }
    void stutter() {
        for (int b = 0; b < p.lengthBars * 4; ++b) { if (prnd() > 0.55 + 0.35 * ps()) continue; int reps = 2 + prndi(0, 2 + (int)(4 * ps())); double f = note(prndi(0, 6), 4);
            for (int r = 0; r < reps; ++r) { double step = s16 / (1 << std::min(3, r / 2)), dur = step * 0.7; std::vector<double> s(at(dur)); double ph = 0;
                for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f * (1 + 0.1 * r * ps()) / sr; s[i] = (std::tanh(3 * std::sin(ph)) * 0.6 + 0.4 * noise()) * std::exp(-t / (dur * 0.5)); }
                fade(s, at(0.0005), at(0.004)); double t0 = b * 4 * s16; for (int q = 0; q < r; ++q) t0 += s16 / (1 << std::min(3, q / 2)); add(mono, at(t0), s, 0.8); } }
        lowpassAll(12000); delayFb = 0.2;
    }

    // ================= v1.3 families =================
    // ---- shared building blocks
    void panAdd(const std::vector<double>& s, double startSec, double pan, double g) {
        size_t st = at(startSec); double gl = std::cos(pan * M_PI / 2) * g, gr = std::sin(pan * M_PI / 2) * g;
        for (size_t i = 0; i < s.size() && st + i < N; ++i) { L[st + i] += s[i] * gl; R[st + i] += s[i] * gr; } }
    double total() const { return p.lengthBars * bar; }
    double startIn(double d) { return rnd() * std::max(0.0, total() - d); }
    // struck object: partial ratios, base decay (s); higher partials decay faster
    std::vector<double> modalHit(double f, const std::vector<double>& ratios, double decay, double dur, double tilt, double noiseAmt) {
        std::vector<double> s(at(dur));
        for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, v = 0;
            for (size_t q = 0; q < ratios.size(); ++q) { double fq = f * ratios[q]; if (fq > sr * 0.45) continue;
                v += std::sin(2 * M_PI * fq * t) * std::exp(-t / (decay / (1 + q * 0.7))) / (1 + tilt * q); }
            s[i] = v + noiseAmt * noise() * std::exp(-t / 0.003); }
        fade(s, at(0.0003), at(0.01)); return s; }
    // plucked string (Karplus-Strong) with a pitch-bend curve; t60 = decay time in seconds
    template <class BEND> std::vector<double> pluck(double f, double dur, double t60, double bright, BEND bend) {
        size_t M = (size_t)(sr / (f * 0.45)) + 8; std::vector<double> buf(M, 0.0), s(at(dur));
        double d0 = sr / f, lp = 0, damp = std::pow(0.001, 1.0 / (f * t60));
        for (size_t i = 0; i < (size_t)d0 + 1 && i < M; ++i) { lp += bright * (noise() - lp); buf[i] = lp; }
        size_t w = ((size_t)d0 + 1) % M;
        auto rd = [&](double pos) { while (pos < 0) pos += (double)M; size_t i0 = (size_t)pos % M; double fr = pos - std::floor(pos); return buf[i0] * (1 - fr) + buf[(i0 + 1) % M] * fr; };
        for (size_t i = 0; i < s.size(); ++i) { double d = sr / (f * bend(i / sr)); double y0 = rd((double)w - d), y1 = rd((double)w - d - 1);
            buf[w] = damp * 0.5 * (y0 + y1); w = (w + 1) % M; s[i] = y0; }
        fade(s, at(0.0005), at(0.02)); return s; }
    // water drop / bubble: a sine whose pitch rises as it decays
    std::vector<double> drop(double f0, double dur, double rise, double dec) {
        std::vector<double> s(at(dur)); double ph = 0;
        for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f0 * (1 + rise * std::pow(t / dur, 0.6)) / sr; s[i] = std::sin(ph) * std::exp(-t / dec) * std::min(1.0, t / 0.001); }
        fade(s, at(0.0005), at(0.005)); return s; }
    // creak: stick-slip friction pulses exciting a resonating string whose pitch bends
    std::vector<double> creak(double f, double d, double rate, double bendAmt, double t60) {
        size_t M = (size_t)(sr / (f * 0.4)) + 8; std::vector<double> buf(M, 0.0), s(at(d)); size_t w = 0; double phs = 0, prev = 0, damp = std::pow(0.001, 1 / (f * t60));
        double dir = rnd() < 0.5 ? 1 : -0.6;
        for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = t / d, fc = f * (1 + bendAmt * dir * std::sin(M_PI * x));
            phs += rate * (0.6 + 0.8 * std::sin(M_PI * x)) / sr; double exc = 0; if (phs >= 1) { phs -= 1; exc = (0.5 + 0.5 * rnd()) * std::sin(M_PI * x); }
            double rp = (double)w - sr / fc; while (rp < 0) rp += (double)M; size_t i0 = (size_t)rp % M; double frc = rp - std::floor(rp);
            double y = buf[i0] * (1 - frc) + buf[(i0 + 1) % M] * frc; buf[w] = damp * (0.7 * y + 0.3 * prev) + exc; prev = y; w = (w + 1) % M; s[i] = y; }
        fade(s, at(0.01), at(0.05)); return s; }
    // rain: a hiss bed plus scattered drops
    void rainBed(double hiss, double hissFc, double dropsPerBar, int dropOct, double dropDec, double dropRise, double swellPer) {
        SVF fl, fr;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, sw = swellPer > 0 ? 0.65 + 0.35 * std::sin(2 * M_PI * t / swellPer) : 1.0;
            double e = std::pow(std::sin(M_PI * pos), 0.25) * sw * hiss, fc = std::min(sr * 0.4, hissFc * om_());
            L[i] += fl.band(noise(), fc, 0.8, sr) * e; R[i] += fr.band(noise(), fc * 1.05, 0.8, sr) * e; }
        int n = (int)(dropsPerBar * p.lengthBars);
        for (int k = 0; k < n; ++k) { double f = note(rndi(0, 9), dropOct) * (0.9 + 0.2 * rnd()); auto s = drop(f, dropDec * 5, dropRise, dropDec); panAdd(s, rnd() * total(), rnd(), 0.12 + 0.3 * rnd()); }
        stereoDone = true; }
    void lowpassStereo(double fc) { Biquad bl = Biquad::lp(fc, sr), br = Biquad::lp(fc, sr); for (size_t i = 0; i < N; ++i) { L[i] = bl(L[i]); R[i] = br(R[i]); } }

    // ---- Jungle (more)
    void treeFrogs() {      // high peepers answering each other left / right
        int frogs = 2 + (int)(3 * ps());
        for (int fr = 0; fr < frogs; ++fr) { double f = note(rndi(0, 6), 6) * (0.97 + 0.06 * rnd()), pan = fr % 2 ? 0.15 + 0.25 * rnd() : 0.6 + 0.25 * rnd();
            double period = bar * (0.5 + 0.5 * rnd()), gap = 0.045 + 0.03 * rnd(); int pulses = 2 + rndi(0, 3);
            for (double t0 = rnd() * period * 0.5 + (fr % 2) * period / 2; t0 < total() - 0.3; t0 += period)
                for (int k = 0; k < pulses; ++k) { double d = 0.035; std::vector<double> s(at(d)); double ph = 0;
                    for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f * (1 + (0.25 + 0.3 * ps()) * t / d) / sr; s[i] = std::sin(ph) * (1 + 0.4 * std::sin(2 * ph)) * std::sin(M_PI * t / d); }
                    panAdd(s, t0 + k * gap, pan, 0.6); } }
        stereoDone = true; delayFb = 0.15; reverbAmt = 0.25;
    }
    void monkeys() {        // "hoo-hoo-aah": rising syllables, the last one opens up
        int phrases = std::max(1, (int)(p.lengthBars * (1 + ps())));
        for (int q = 0; q < phrases; ++q) { int syl = 3 + rndi(0, 3); double f0 = note(rndi(0, 4), 4), t0 = startIn(1.3), pan = 0.2 + 0.6 * rnd();
            for (int k = 0; k < syl; ++k) { bool last = k == syl - 1; double d = last ? 0.35 : 0.13 + 0.05 * rnd(), up = last ? 1.6 + 0.6 * ps() : 1.25 + 0.1 * k;
                std::vector<double> s(at(d)); SVF a, b; double ph = 0;
                for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = t / d; double f = f0 * (1 + (up - 1) * std::sin(M_PI * 0.5 * x)) * (last ? 1 - 0.3 * x * x : 1.0);
                    double src = blepSaw(ph, f, sr) + 0.15 * noise();
                    s[i] = (a.band(src, last ? 400 + 500 * x : 350, 5, sr) + 0.6 * b.band(src, last ? 900 + 600 * x : 800, 7, sr)) * std::sin(M_PI * x); }
                fade(s, at(0.002), at(0.01)); panAdd(s, t0 + k * 0.17 + (last ? 0.05 : 0), pan, 1.0); } }
        stereoDone = true; delayFb = 0.2; reverbAmt = 0.3;
    }
    void howler() {         // distant howler monkeys: a rough low roar that swells and fades
        int roars = std::max(1, (int)(p.lengthBars * 0.5 * (1 + ps())));
        for (int r = 0; r < roars; ++r) { double d = std::min(total() * 0.9, bar * (0.8 + 0.6 * rnd())), f0 = note(rndi(0, 2), 3), t0 = startIn(d);
            std::vector<double> s(at(d)); SVF a, b; double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = t / d, v = std::sin(M_PI * x);
                double rough = 1 + 0.5 * std::sin(2 * M_PI * (28 + 10 * ps()) * t);
                double src = std::tanh(2 * (blepSaw(ph, f0 * (0.9 + 0.2 * v), sr) * rough + 0.4 * noise()));
                s[i] = (a.band(src, 350 + 450 * v, 4, sr) + 0.7 * b.band(src, 800 + 500 * v, 6, sr)) * std::pow(v, 1.5); }
            panAdd(s, t0, 0.3 + 0.4 * rnd(), 1.0); }
        stereoDone = true; reverbAmt = 0.45; delayFb = 0.1;
    }
    void tropicalBirds() {  // whistled phrases: glides between scale notes and trills
        int phrases = std::max(1, (int)(p.lengthBars * (1.5 + 2 * ps())));
        for (int q = 0; q < phrases; ++q) { int nn = 3 + rndi(0, 5); double pos = startIn(0.9), pan = rnd(); int deg = rndi(0, 6);
            for (int k = 0; k < nn; ++k) { int nd = deg + rndi(-3, 4); double f1 = note(deg, 6), f2 = note(nd, 6), d = 0.06 + 0.08 * rnd(); bool trill = rnd() < 0.3 + 0.3 * ps();
                std::vector<double> s(at(d)); double ph = 0;
                for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = t / d; double f = f1 * std::pow(f2 / f1, x * x * (3 - 2 * x)) * (trill ? 1 + 0.06 * std::sin(2 * M_PI * 35 * t) : 1.0);
                    ph += 2 * M_PI * f / sr; s[i] = std::sin(ph + 0.3 * ps() * std::sin(2 * ph)) * std::sin(M_PI * x); }
                panAdd(s, pos, pan, 0.6); pos += d + 0.02 + 0.03 * rnd(); deg = nd; } }
        stereoDone = true; delayFb = 0.25; reverbAmt = 0.25;
    }
    void parrots() {        // harsh squawks: a ring-modulated buzzy voice bending down
        int n = std::max(1, (int)(p.lengthBars * (1.5 + 2 * ps())));
        for (int k = 0; k < n; ++k) { double d = 0.14 + 0.18 * rnd(), f0 = note(rndi(0, 4), 5) * 0.8, t0 = startIn(d), dn = 0.25 + 0.3 * rnd();
            std::vector<double> s(at(d)); SVF a, b; double ph = 0, rm = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = t / d, f = f0 * (1 + 0.15 * std::sin(M_PI * x) - dn * x); (void) t;
                rm += 2 * M_PI * f * 0.37 / sr; double src = blepSaw(ph, f, sr) * (0.6 + 0.4 * std::sin(rm) * (0.5 + ps())) + 0.25 * noise();
                s[i] = std::tanh(1.5 * (a.band(src, 1400 + 400 * x, 5, sr) + 0.8 * b.band(src, 2600, 6, sr))) * std::pow(std::sin(M_PI * x), 0.5); }
            panAdd(s, t0, 0.15 + 0.7 * rnd(), 0.9); }
        stereoDone = true; delayFb = 0.2; reverbAmt = 0.25;
    }
    void cicadas() {        // pulsed high noise bands swelling in and out, several insects
        int bugs = 2 + (int)(3 * ps());
        for (int b = 0; b < bugs; ++b) { double fc = std::min(sr * 0.4, (4000 + 3000 * rnd()) * om_()), rate = 90 + 120 * rnd(), pan = rnd(), per = bar * (1 + rnd()), off = rnd() * per;
            SVF f; std::vector<double> s(N);
            for (size_t i = 0; i < N; ++i) { double t = i / sr, ph = std::fmod(t + off, per) / per, sw = std::pow(std::sin(M_PI * std::min(1.0, ph * 1.4)), 2);
                double am = std::pow(0.5 + 0.5 * std::sin(2 * M_PI * rate * t), 3); s[i] = f.band(noise(), fc * (1 + 0.05 * sw), 8, sr) * am * sw; }
            panAdd(s, 0, pan, 0.5); }
        stereoDone = true; delayFb = 0.05; reverbAmt = 0.15;
    }
    void swarm() {          // many detuned buzzing wings drifting around the stereo field
        int V = 8 + (int)(8 * ps()); std::vector<double> ph(V, 0), fr(V), off(V), am(V);
        for (int v = 0; v < V; ++v) { fr[v] = note(rndi(0, 3), 4) * (0.97 + 0.06 * rnd()); off[v] = rnd() * 6; am[v] = 2 + 6 * rnd(); }
        SVF fl, frr;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, l = 0, r = 0;
            for (int v = 0; v < V; ++v) { double x = blepSaw(ph[v], fr[v] * (1 + 0.02 * std::sin(2 * M_PI * am[v] * 0.3 * t + v)), sr) * (0.6 + 0.4 * std::sin(2 * M_PI * am[v] * t + v));
                double pn = 0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * (1 + 0.3 * (v % 3))) + off[v]); l += x * std::cos(pn * M_PI / 2); r += x * std::sin(pn * M_PI / 2); }
            double fc = 1500 + 1500 * std::sin(M_PI * pos), e = std::pow(std::sin(M_PI * pos), 0.6) / V;
            L[i] = fl.band(l, fc, 1.5, sr) * e; R[i] = frr.band(r, fc, 1.5, sr) * e; }
        stereoDone = true; delayFb = 0.1; reverbAmt = 0.15;
    }
    void bambooMarimba() {  // hollow tuned bamboo bars playing a 16th pattern
        int steps = p.lengthBars * 16; std::vector<int> pat(16), deg(16); for (int k = 0; k < 16; ++k) { pat[k] = prnd() < 0.35 + 0.3 * ps(); deg[k] = prndi(0, 7); }
        for (int k = 0; k < steps; ++k) { if (!pat[k % 16]) continue;
            auto s = modalHit(note(deg[k % 16], 4), { 1, 3.93, 9.2 }, 0.35, 0.6, 1.2, 0.1);
            panAdd(s, k * s16, 0.3 + 0.4 * ((k * 7) % 5) / 4.0, k % 4 == 0 ? 0.9 : 0.65); }
        stereoDone = true; delayFb = 0.3; reverbAmt = 0.15;
    }
    void lianaCreak() {     // stretched vines: friction creaks that bend in pitch
        int n = std::max(1, (int)(p.lengthBars * (0.75 + ps())));
        for (int c = 0; c < n; ++c) { double d = 0.5 + 0.8 * rnd(); auto s = creak(note(rndi(0, 4), 3), d, 25 + 50 * rnd(), 0.3 + 0.4 * ps(), 0.4); panAdd(s, startIn(d), 0.2 + 0.6 * rnd(), 1.0); }
        stereoDone = true; delayFb = 0.15; reverbAmt = 0.25;
    }
    void seedPods() {       // dry seed rattles with a pitched pod resonance, swung 16ths
        double sw = 0.08 + 0.12 * ps(); int steps = p.lengthBars * 16; std::vector<int> pat(16); for (int k = 0; k < 16; ++k) pat[k] = (k % 2 == 1) || prnd() < 0.3 + 0.4 * ps();
        for (int k = 0; k < steps; ++k) { if (!pat[k % 16]) continue; double d = 0.09 + 0.05 * rnd(), f = note(rndi(0, 6), 5); std::vector<double> s(at(d)); SVF a;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, g = rnd() < 0.25 ? noise() : 0.0; s[i] = (a.band(g, f, 6, sr) + 0.4 * g) * std::exp(-t / (d * 0.35)) * std::min(1.0, t / 0.002); }
            panAdd(s, k * s16 + (k % 2 ? sw * s16 : 0), 0.35 + 0.3 * (k % 3) / 2.0, k % 4 == 2 ? 1.0 : 0.65); }
        stereoDone = true; delayFb = 0.12;
    }
    void farDrums() {       // a tribe drumming far across the valley: dark, washed, distant
        int steps = p.lengthBars * 16; std::vector<int> pat(16); for (int k = 0; k < 16; ++k) pat[k] = (k % 4 == 0) ? 0 : (prnd() < 0.3 + 0.3 * ps() ? prndi(1, 3) : -1);
        for (int k = 0; k < steps; ++k) { int d = pat[k % 16]; if (d < 0) continue; double f = note(d * 2, 3); std::vector<double> s(at(0.4)); double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f * (1 + 0.5 * std::exp(-t / 0.03)) / sr; s[i] = (std::sin(ph) + 0.2 * noise() * std::exp(-t / 0.01)) * std::exp(-t / 0.2); }
            fade(s, at(0.0005), at(0.02)); panAdd(s, k * s16, 0.4 + 0.1 * (k % 3), k % 4 == 0 ? 1.0 : 0.6); }
        lowpassStereo(1400); stereoDone = true; reverbAmt = 0.6; delayFb = 0.25;
    }
    void bullfrog() {       // deep "rrr-uum" croaks: a throaty pulse train through a low resonance
        int n = std::max(1, (int)(p.lengthBars * (1 + 1.5 * ps())));
        for (int c = 0; c < n; ++c) { double d = 0.4 + 0.3 * rnd(), f0 = note(rndi(0, 2), 2), pr = 14 + 10 * rnd(), t0 = startIn(d);
            std::vector<double> s(at(d)); SVF a, b; double ph = 0, pp = 0;
            for (size_t i = 0; i < s.size(); ++i) { double x = (double)i / s.size(); pp += pr / sr; double pulse = std::pow(0.5 + 0.5 * std::sin(2 * M_PI * pp), 4);
                double src = blepSaw(ph, f0 * (1 + 0.15 * std::sin(M_PI * x)), sr) * pulse; s[i] = (a.band(src, 280 + 120 * std::sin(M_PI * x), 5, sr) + 0.5 * b.band(src, 650, 6, sr)) * std::sin(M_PI * x); }
            panAdd(s, t0, 0.35 + 0.3 * rnd(), 1.0); }
        stereoDone = true; reverbAmt = 0.25; delayFb = 0.15;
    }
    // ---- Forest
    void owl() {            // soft hoots: "hoo ... hoo-hoo", breathy, gliding down
        int calls = std::max(1, (int)(p.lengthBars * (0.75 + ps())));
        for (int c = 0; c < calls; ++c) { double f0 = note(rndi(0, 2), 4) * 0.75, t0 = startIn(1.3), pan = 0.2 + 0.6 * rnd(); int hoots = 2 + rndi(0, 2);
            for (int h = 0; h < hoots; ++h) { double d = h == 0 ? 0.45 : 0.25; std::vector<double> s(at(d)); SVF a; double ph = 0;
                for (size_t i = 0; i < s.size(); ++i) { double x = (double)i / s.size(); ph += 2 * M_PI * f0 * (1.05 - 0.1 * x) * (h ? 0.94 : 1.0) / sr;
                    s[i] = (std::sin(ph) + 0.15 * std::sin(2 * ph) + 0.3 * a.band(noise(), f0 * 2, 3, sr)) * std::pow(std::sin(M_PI * x), 1.5); }
                panAdd(s, t0 + (h == 0 ? 0 : 0.55 + (h - 1) * 0.3), pan, 0.9); } }
        stereoDone = true; reverbAmt = 0.45; delayFb = 0.3;
    }
    void wolf() {           // a long howl: rises, holds with vibrato, falls away
        int n = std::max(1, (int)(p.lengthBars / 2.0 * (1 + ps())));
        for (int c = 0; c < n; ++c) { double d = std::min(total() * 0.95, bar * (1.0 + 0.5 * rnd())), f0 = note(rndi(0, 4), 4) * 0.8, t0 = startIn(d);
            std::vector<double> s(at(d)); SVF a; double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = t / d;
                double up = x < 0.25 ? 0.75 + x : (x < 0.7 ? 1.0 + 0.012 * std::sin(2 * M_PI * 5.5 * t) : 1.0 - 0.5 * (x - 0.7)); double f = f0 * up;
                ph += 2 * M_PI * f / sr; double y = std::sin(ph) + 0.25 * std::sin(2 * ph) + 0.1 * std::sin(3 * ph);
                s[i] = (y + 0.15 * a.band(noise(), f * 2, 2, sr)) * std::pow(std::sin(M_PI * x), 0.7); }
            fade(s, at(0.01), at(0.05)); panAdd(s, t0, 0.3 + 0.4 * rnd(), 1.0); }
        stereoDone = true; reverbAmt = 0.5; delayFb = 0.35;
    }
    void woodpecker() {     // fast drum bursts on a hollow trunk, slowing slightly at the end
        int bursts = std::max(1, (int)(p.lengthBars * (1 + ps())));
        for (int b = 0; b < bursts; ++b) { double f = note(rndi(0, 4), 4) * 1.5, t = startIn(0.9), rate = 16 + 6 * rnd(), pan = 0.2 + 0.6 * rnd(); int hits = 10 + rndi(0, 10);
            for (int h = 0; h < hits; ++h) { auto s = modalHit(f, { 1, 2.4, 4.3 }, 0.05, 0.08, 0.8, 0.5); panAdd(s, t, pan, 0.8 * (1 - 0.3 * h / hits)); t += 1.0 / rate * (1 + 0.6 * std::pow((double)h / hits, 2)); } }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.2;
    }
    void branchSnaps() {    // dry cracks: a sharp break, then splintering ticks
        int n = std::max(1, (int)(p.lengthBars * (1.5 + 2 * ps())));
        for (int c = 0; c < n; ++c) { double t0 = startIn(0.5), pan = rnd(), f = note(rndi(0, 6), 4) * 2;
            panAdd(modalHit(f, { 1, 1.7, 2.9, 4.6 }, 0.02, 0.1, 0.3, 1.2), t0, pan, 1.0);
            int ticks = 3 + rndi(0, 6); for (int k = 0; k < ticks; ++k) panAdd(modalHit(f * (1.5 + rnd()), { 1, 2.3 }, 0.008, 0.03, 0.5, 0.8), t0 + 0.02 + 0.15 * rnd(), pan, 0.1 + 0.4 * rnd()); }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.15;
    }
    void leafRustle() {     // dense crisp micro-grains carried by gusts of wind
        SVF fl, fr; double per = bar * (1.2 + rnd());
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N;
            double gust = std::pow(std::max(0.0, 0.5 + 0.5 * std::sin(2 * M_PI * t / per - 1.5) * std::sin(2 * M_PI * t / (per * 0.43) + 0.7)), 1.5);
            double dens = 0.02 + 0.3 * gust * (0.5 + ps()), gl = rnd() < dens ? noise() : 0, gr = rnd() < dens ? noise() : 0;
            double fc = std::min(sr * 0.4, 3500 * om_() * (0.7 + 0.6 * gust)), e = std::pow(std::sin(M_PI * pos), 0.3) * (0.3 + gust);
            L[i] = fl.band(gl, fc, 1.2, sr) * e; R[i] = fr.band(gr, fc * 1.1, 1.2, sr) * e; }
        stereoDone = true; reverbAmt = 0.2; delayFb = 0.05;
    }
    void crow() {           // "caw caw": noisy nasal calls bending down
        int calls = std::max(1, (int)(p.lengthBars * (0.75 + ps())));
        for (int c = 0; c < calls; ++c) { int caws = 2 + rndi(0, 2); double f0 = note(rndi(0, 3), 4) * 1.4, t0 = startIn(1.0), pan = 0.15 + 0.7 * rnd();
            for (int k = 0; k < caws; ++k) { double d = 0.22; std::vector<double> s(at(d)); SVF a, b; double ph = 0;
                for (size_t i = 0; i < s.size(); ++i) { double x = (double)i / s.size(), f = f0 * (1.1 - 0.35 * x);
                    double src = blepSaw(ph, f, sr) + 0.6 * noise(); s[i] = std::tanh(2 * (a.band(src, 1300 - 300 * x, 4, sr) + 0.7 * b.band(src, 2300, 5, sr))) * std::pow(std::sin(M_PI * x), 0.6); }
                panAdd(s, t0 + k * 0.32, pan, 0.8); } }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.25;
    }
    void fireCrackle() {    // a campfire: sparse pops with tiny pitched pings over a soft roar
        SVF bed; for (size_t i = 0; i < N; ++i) { double pos = (double)i / N, v = bed.low(noise(), 400 * om_(), 0.7, sr) * 0.15 * std::pow(std::sin(M_PI * pos), 0.3); L[i] += v; R[i] += v; }
        int pops = (int)(p.lengthBars * (20 + 40 * ps()));
        for (int k = 0; k < pops; ++k) { double f = note(rndi(0, 9), 6) * (0.8 + 0.4 * rnd()); panAdd(modalHit(f, { 1, 1.6 }, 0.004 + 0.01 * rnd(), 0.03, 0.5, 2.0), rnd() * total(), rnd(), 0.2 + 0.8 * std::pow(rnd(), 2)); }
        stereoDone = true; reverbAmt = 0.15; delayFb = 0.1;
    }
    void mushroomPulse() {  // soft FM bloops on the 8ths with a spore-like sparkle around them
        int steps = p.lengthBars * 8; std::vector<int> deg(8); for (auto& d : deg) d = rndi(0, 6);
        for (int k = 0; k < steps; ++k) { if (rnd() < 0.15) continue; double f = note(deg[k % 8], 4), d = s16 * 1.6; std::vector<double> s(at(d)); double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f * (1 - 0.1 * t / d) / sr; s[i] = std::sin(ph + (0.5 + 1.5 * ps()) * std::exp(-t / 0.05) * std::sin(2 * ph)) * std::exp(-t / (d * 0.4)) * std::min(1.0, t / 0.004); }
            fade(s, at(0.001), at(0.01)); panAdd(s, k * 2 * s16, 0.5 + 0.25 * std::sin(k * 1.3), 0.8); }
        int n = (int)(p.lengthBars * (20 + 40 * ps()));
        for (int g = 0; g < n; ++g) { double f = note(rndi(5, 12), 6); std::vector<double> s(at(0.03)); for (size_t i = 0; i < s.size(); ++i) s[i] = std::sin(2 * M_PI * f * i / sr) * std::sin(M_PI * i / s.size()); panAdd(s, rnd() * total(), rnd(), 0.12); }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.35;
    }
    // ---- Rain & Water
    void drizzle()  { rainBed(0.2, 7000, 150 + 150 * ps(), 6, 0.005, 1.5, 0); reverbAmt = 0.2; delayFb = 0.05; }
    void downpour() {
        rainBed(0.9, 2500, 400 + 300 * ps(), 5, 0.004, 1.0, bar * 2);
        SVF a, b; for (size_t i = 0; i < N; ++i) { double pos = (double)i / N, e = 0.5 * std::pow(std::sin(M_PI * pos), 0.25); L[i] += a.low(noise(), 300 * om_(), 0.7, sr) * e; R[i] += b.low(noise(), 300 * om_(), 0.7, sr) * e; }
        reverbAmt = 0.2; delayFb = 0.02;
    }
    void thunder() {        // a crack, then a long rolling rumble, over light rain
        SVF al, ar, bl, br, c; double crackT = rnd() * total() * 0.35, rollP = 0.25 + 0.3 * rnd();
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, since = std::max(0.0, t - crackT);
            double roll = (t < crackT ? 0.15 * pos : 1.0) * std::exp(-since / (bar * (0.8 + 0.8 * ps()))) * (0.6 + 0.4 * std::sin(2 * M_PI * since / rollP + std::sin(since * 3)));
            double crack = (t >= crackT && since < 0.4) ? c.band(noise(), 1800 * om_(), 0.8, sr) * std::exp(-since / 0.08) * 2 : 0.0;
            L[i] = (al.low(noise(), 90 * om_(), 0.8, sr) * 3 + 0.5 * bl.low(noise(), 350 * om_(), 0.7, sr)) * roll + crack;
            R[i] = (ar.low(noise(), 90 * om_(), 0.8, sr) * 3 + 0.5 * br.low(noise(), 350 * om_(), 0.7, sr)) * roll + crack; }
        rainBed(0.1, 4000, 40, 6, 0.005, 1.5, 0); reverbAmt = 0.35; delayFb = 0.05;
    }
    void roofDrips() {      // drips on a tin roof: pitched metallic taps, loosely on the 16ths
        rainBed(0.05, 6000, 0, 6, 0.005, 1.5, 0);
        int steps = p.lengthBars * 16;
        for (int k = 0; k < steps; ++k) { if (rnd() > 0.25 + 0.3 * ps()) continue; panAdd(modalHit(note(rndi(0, 7), 5), { 1, 2.76, 5.4 }, 0.12, 0.3, 0.8, 0.1), k * s16 + rnd() * 0.03, 0.2 + 0.6 * rnd(), 0.4 + 0.4 * rnd()); }
        reverbAmt = 0.25; delayFb = 0.25;
    }
    void caveDrips() {      // single drops falling into a deep cave pool, big echoes
        int n = (int)(p.lengthBars * (3 + 4 * ps()));
        for (int k = 0; k < n; ++k) panAdd(drop(note(rndi(0, 7), 4), 0.3, 2.0 + ps(), 0.05), rndi(0, p.lengthBars * 8 - 1) * 2 * s16 + rnd() * 0.02, 0.2 + 0.6 * rnd(), 0.5 + 0.5 * rnd());
        stereoDone = true; reverbAmt = 0.7; delayFb = 0.5;
    }
    void stream() {         // a babbling brook: moving water noise and many small bubbles
        SVF fl, fr; double c = 0.5, target = 0.5;
        for (size_t i = 0; i < N; ++i) { double pos = (double)i / N; if (i % at(0.05) == 0) target = rnd(); c += (target - c) * 0.0008;
            double fc = (600 + 1900 * c) * om_(), e = 0.35 * std::pow(std::sin(M_PI * pos), 0.25);
            L[i] += fl.band(noise(), fc, 3, sr) * e; R[i] += fr.band(noise(), fc * 1.15, 3, sr) * e; }
        rainBed(0, 1000, 60 + 80 * ps(), 5, 0.012, 3.0, 0); reverbAmt = 0.2; delayFb = 0.1;
    }
    void waterfall() {      // a wide constant roar of falling water that slowly breathes
        SVF al, ar, bl, br; double per = bar * (2 + rnd());
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, br_ = 0.8 + 0.2 * std::sin(2 * M_PI * t / per), e = std::pow(std::sin(M_PI * pos), 0.2) * br_;
            L[i] = (al.low(noise(), 3000 * om_() * br_, 0.7, sr) + 0.6 * bl.band(noise(), 250 * om_(), 1, sr)) * e;
            R[i] = (ar.low(noise(), 3100 * om_() * br_, 0.7, sr) + 0.6 * br.band(noise(), 260 * om_(), 1, sr)) * e; }
        stereoDone = true; reverbAmt = 0.15; delayFb = 0.02;
    }
    void rainOnLeaves() {   // soft patter on big leaves, with bigger drips falling from above
        rainBed(0.08, 5000, 30 + 40 * ps(), 5, 0.01, 1.2, 0);
        int n = (int)(p.lengthBars * (200 + 200 * ps()));
        for (int k = 0; k < n; ++k) { std::vector<double> s(at(0.004)); Biquad h = Biquad::hp(std::min(sr * 0.4, 2500 * om_()), sr);
            for (size_t i = 0; i < s.size(); ++i) s[i] = h(noise()) * (1 - (double)i / s.size()); panAdd(s, rnd() * total(), rnd(), 0.1 + 0.25 * rnd()); }
        reverbAmt = 0.2; delayFb = 0.05;
    }
    // ---- Dark (more)
    void darkChoir() {      // low voices in an unstable, drifting cluster
        const int V = 6; double ph[V] = { 0 }; int degs[V] = { 0, 0, 2, 4, 1, 7 }; SVF a[V], b[V]; double dr[V]; for (double& x : dr) x = rnd() * 6;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, y = 0;
            for (int v = 0; v < V; ++v) { double f = note(degs[v], v < 2 ? 2 : 3) * (1 + (0.004 + 0.01 * ps()) * std::sin(2 * M_PI * (0.2 + 0.1 * v) * t + dr[v]));
                double src = blepSaw(ph[v], f, sr); y += a[v].band(src, 400 + 60 * std::sin(t * 0.7 + v), 7, sr) + 0.5 * b[v].band(src, 800, 9, sr); }
            mono[i] = y * std::pow(std::sin(M_PI * pos), 0.8) * 0.2; }
        reverbAmt = 0.5; delayFb = 0.15;
    }
    void demonWhisper() {   // whispered syllables, some reversed, with a demonic ring-mod flutter
        int syl = (int)(p.lengthBars * (3 + 4 * ps())); static const double F1[] = { 300, 400, 600, 350, 500 }, F2[] = { 900, 1700, 1000, 2100, 800 };
        for (int k = 0; k < syl; ++k) { double d = 0.2 + 0.35 * rnd(), t0 = startIn(d), rm = 30 + 40 * rnd() * ps(); int v = rndi(0, 4); bool rev = rnd() < 0.5;
            std::vector<double> s(at(d)); SVF a, b;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = t / d, env = rev ? x * x * std::min(1.0, (1 - x) * 20) : std::sin(M_PI * x);
                double y = a.band(noise(), F1[v] * om_(), 6, sr) + 0.7 * b.band(noise(), F2[v] * om_(), 8, sr); s[i] = y * env * (1 - ps() * 0.25 * (1 + std::sin(2 * M_PI * rm * t))); }
            panAdd(s, t0, rnd(), 0.8); }
        stereoDone = true; reverbAmt = 0.5; delayFb = 0.35;
    }
    void heartbeat() {      // "lub-dub" thumps on the half-time pulse
        double per = beat * 2 * (ps() > 0.6 ? 0.75 : 1.0);
        for (double t0 = 0; t0 < total() - 0.3; t0 += per) for (int h = 0; h < 2; ++h) { double f = note(0, 2) * (h ? 1.2 : 1.0); std::vector<double> s(at(0.25)); double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f * (1 + 1.2 * std::exp(-t / 0.02)) / sr; s[i] = std::tanh(1.5 * std::sin(ph)) * std::exp(-t / 0.08) * std::min(1.0, t / 0.002); }
            fade(s, at(0.0005), at(0.02)); add(mono, at(t0 + h * 0.16), s, h ? 0.7 : 1.0); }
        delayFb = 0.1; reverbAmt = 0.3;
    }
    void dungeonDrone() {   // detuned low saws with a slow ring-mod and a drifting filter
        double ph[4] = { 0, .2, .5, .7 }, fr[4] = { note(0, 2) * 0.997, note(0, 2) * 1.004, note(1, 2), note(0, 3) * 1.002 }; SVF f; double rmF = note(0, 2) * 0.5 + 3;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, x = 0; for (int k = 0; k < 4; ++k) x += blepSaw(ph[k], fr[k], sr) * (k == 2 ? 0.4 * ps() : 1.0);
            double ring = 1 - (0.3 + 0.5 * ps()) * (0.5 + 0.5 * std::sin(2 * M_PI * rmF * t)), fc = 250 + 900 * (0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * 2.3)));
            mono[i] = f.low(x * ring, fc, 2 + 3 * ps(), sr) * std::pow(std::sin(M_PI * pos), 0.5) * 0.3; }
        reverbAmt = 0.35; delayFb = 0.1;
    }
    void chains() {         // dragged chains: clusters of metal links plus a scraping band
        static const std::vector<double> link = { 1, 2.71, 4.53, 6.9 }; int n = (int)(p.lengthBars * (6 + 12 * ps()));
        for (int k = 0; k < n; ++k) { double t0 = rnd() * total(), pan = rnd(); int cl = 2 + rndi(0, 4);
            for (int c = 0; c < cl; ++c) panAdd(modalHit(note(rndi(0, 6), 5) * (0.9 + 0.2 * rnd()), link, 0.06, 0.15, 0.4, 0.6), t0 + c * (0.02 + 0.03 * rnd()), pan, 0.35); }
        SVF a, b; double per = bar * (1 + rnd());
        for (size_t i = 0; i < N; ++i) { double t = i / sr, sc = std::pow(std::max(0.0, std::sin(2 * M_PI * t / per)), 3), fc = std::min(sr * 0.4, (1500 + 2500 * sc) * om_());
            L[i] += a.band(noise(), fc, 10, sr) * sc * 0.25; R[i] += b.band(noise(), fc * 1.07, 10, sr) * sc * 0.25; }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.2;
    }
    void voidRumble() {     // sub-heavy rumble swelling from below, with a faint cold shimmer on top
        SVF a, b; double ph[3] = { 0, 0, 0 }, hf[3] = { note(0, 6), note(4, 6) * 1.003, note(7, 6) };
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, sw = 0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * 1.7) - 1.5), sh = 0;
            for (int k = 0; k < 3; ++k) { ph[k] += 2 * M_PI * hf[k] / sr; sh += std::sin(ph[k]) * (0.5 + 0.5 * std::sin(2 * M_PI * (0.3 + 0.2 * k) * t + k)); }
            double e = std::pow(std::sin(M_PI * pos), 0.5); sh *= 0.04 * (0.3 + ps());
            L[i] = (a.low(noise(), 120 * om_(), 1.5, sr) * 2.5 * (0.5 + 0.5 * sw) + sh) * e; R[i] = (b.low(noise(), 125 * om_(), 1.5, sr) * 2.5 * (0.5 + 0.5 * sw) + sh) * e; }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.1;
    }
    void musicBox() {       // a haunted music box unwinding: detuned tines, the melody drags
        int steps = p.lengthBars * 8; std::vector<int> mel(8); for (auto& m : mel) m = rndi(0, 9); double t = 0;
        for (int k = 0; k < steps && t < total() - 0.2; ++k) { double slow = 1 + (0.15 + 0.4 * ps()) * (double)k / steps; if (rnd() < 0.15) { t += 2 * s16 * slow; continue; }
            double f = note(mel[k % 8], 5) * (1 + 0.006 * (rnd() - 0.5) * (1 + 3 * ps()));
            panAdd(modalHit(f, { 1, 3.0, 5.8 }, 0.7, 1.2, 1.5, 0.02), t, 0.35 + 0.3 * rnd(), 0.6); t += 2 * s16 * slow; }
        stereoDone = true; reverbAmt = 0.45; delayFb = 0.3;
    }
    void cryptBells() {     // low inharmonic FM bells tolling in the dark
        int hits = std::max(1, (int)(p.lengthBars * (1 + ps())));
        for (int h = 0; h < hits; ++h) { double f = note(rndi(0, 4), 3), d = std::min(total(), bar * 1.5); std::vector<double> s(at(d)); double ph = 0, mp = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f / sr; mp += 2 * M_PI * f * 1.4 / sr;
                s[i] = std::sin(ph + (2 + 2 * ps()) * std::exp(-t / 0.6) * std::sin(mp)) * std::exp(-t / 1.1) * std::min(1.0, t / 0.002); }
            fade(s, at(0.0005), at(0.05)); panAdd(s, (h * total()) / hits + rnd() * 0.1, 0.3 + 0.4 * rnd(), 0.9); }
        stereoDone = true; reverbAmt = 0.5; delayFb = 0.2;
    }
    void breathRasp() {     // slow heavy breathing, in and out, through a rasping comb
        double cyc = beat * (3 + 2 * (1 - ps())); size_t M = at(0.12) + 4; std::vector<double> cb(M, 0.0); size_t w = 0; SVF a;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, ph = std::fmod(t, cyc) / cyc; bool in = ph < 0.45;
            double e = in ? std::sin(M_PI * ph / 0.45) * 0.7 : std::sin(M_PI * (ph - 0.45) / 0.55);
            double dl = (in ? 0.004 : 0.006) * (1 + 0.3 * std::sin(2 * M_PI * 0.7 * t)) * sr / om_(), rp = (double)w - dl; while (rp < 0) rp += (double)M;
            double y = a.band(noise(), std::min(sr * 0.4, (in ? 1800 : 900) * om_()), 1.2, sr), c = cb[(size_t)rp % M]; cb[w] = y + (0.5 + 0.35 * ps()) * c; w = (w + 1) % M;
            mono[i] = (y + c) * std::pow(std::max(0.0, e), 1.5) * std::pow(std::sin(M_PI * pos), 0.2); }
        reverbAmt = 0.3; delayFb = 0.1;
    }
    void coffinCreak() {    // a heavy lid or door creaking slowly open
        int n = std::max(1, (int)(p.lengthBars * (0.5 + 0.75 * ps())));
        for (int c = 0; c < n; ++c) { double d = 0.9 + 1.0 * rnd(); auto s = creak(note(rndi(0, 3), 3) * 0.8, d, 10 + 25 * rnd(), 0.2 + 0.4 * ps(), 0.8); panAdd(s, startIn(d), 0.3 + 0.4 * rnd(), 1.0); }
        stereoDone = true; reverbAmt = 0.45; delayFb = 0.15;
    }
    // ---- Underwater
    void whale() {          // long slow glides between low notes, moaning, in a huge space
        int calls = std::max(1, (int)(p.lengthBars * (0.5 + 0.5 * ps())));
        for (int c = 0; c < calls; ++c) { double d = std::min(total() * 0.9, bar * (1 + rnd())), t0 = startIn(d); int a = rndi(0, 4), b = a + rndi(-3, 5);
            double f1 = note(a, 3), f2 = note(b, 3); std::vector<double> s(at(d)); SVF fa; double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = t / d, sm = x * x * (3 - 2 * x), f = f1 * std::pow(f2 / f1, sm) * (1 + 0.01 * std::sin(2 * M_PI * 4 * t));
                ph += 2 * M_PI * f / sr; double y = std::sin(ph) + 0.3 * std::sin(2 * ph) + 0.15 * std::sin(3 * ph); s[i] = (y + 0.5 * fa.band(y, 700 + 400 * std::sin(M_PI * x), 4, sr)) * std::pow(std::sin(M_PI * x), 0.8); }
            panAdd(s, t0, 0.3 + 0.4 * rnd(), 1.0); }
        stereoDone = true; reverbAmt = 0.6; delayFb = 0.4;
    }
    void dolphins() {       // click trains that speed up, answered by fast whistles
        int n = std::max(1, (int)(p.lengthBars * (1 + 1.5 * ps())));
        for (int c = 0; c < n; ++c) { double t0 = startIn(0.9), pan = rnd();
            if (rnd() < 0.5) { int clicks = 8 + rndi(0, 16); double t = t0, gap = 0.05; double f = note(rndi(5, 8), 6);
                for (int k = 0; k < clicks; ++k) { panAdd(modalHit(f, { 1, 1.5 }, 0.0015, 0.008, 0.5, 1.0), t, pan, 0.5); t += gap; gap = std::max(0.006, gap * 0.9); } }
            else { double d = 0.25 + 0.3 * rnd(), f1 = note(rndi(0, 4), 6), f2 = note(rndi(5, 10), 6), shape = 0.5 + 0.5 * rnd(); std::vector<double> s(at(d)); double ph = 0;
                for (size_t i = 0; i < s.size(); ++i) { double x = (double)i / s.size(), f = f1 + (f2 - f1) * std::sin(M_PI * x * shape); ph += 2 * M_PI * f / sr; s[i] = std::sin(ph) * std::sin(M_PI * x); }
                panAdd(s, t0, pan, 0.5); } }
        stereoDone = true; reverbAmt = 0.35; delayFb = 0.3;
    }
    void deepBubbles() {    // big slow bubbles rising in clusters, heard through water
        int clusters = (int)(p.lengthBars * (2 + 3 * ps()));
        for (int c = 0; c < clusters; ++c) { double t0 = startIn(0.6), pan = rnd(); int k = 3 + rndi(0, 6);
            for (int b = 0; b < k; ++b) panAdd(drop(note(rndi(0, 6), 3) * (1 + 0.1 * rnd()), 0.25, 1.2 + 1.5 * ps(), 0.06), t0 + b * (0.03 + 0.06 * rnd()), std::clamp(pan + 0.2 * (rnd() - 0.5), 0.0, 1.0), 0.6); }
        lowpassStereo(1800); stereoDone = true; reverbAmt = 0.45; delayFb = 0.3;
    }
    void hullGroans() {     // a submarine hull under pressure: low metallic groans and creaks
        int n = std::max(1, (int)(p.lengthBars * (0.75 + ps())));
        for (int c = 0; c < n; ++c) { double d = 0.8 + 1.0 * rnd(), f = note(rndi(0, 3), 2) * 1.5; auto s = creak(f, d, 8 + 20 * rnd(), 0.15 + 0.3 * ps(), 1.5);
            auto ring = modalHit(f * 2, { 1, 2.76, 5.4, 8.9 }, 0.8, std::min(d, 1.5), 0.6, 0.0);
            for (size_t i = 0; i < s.size() && i < ring.size(); ++i) s[i] += 0.3 * ring[i] * std::sin(M_PI * i / s.size());
            panAdd(s, startIn(d), 0.3 + 0.4 * rnd(), 1.0); }
        stereoDone = true; reverbAmt = 0.55; delayFb = 0.25;
    }
    void jellyfish() {      // glassy shimmering clusters pulsing slowly, as if seen through deep water
        const int V = 5; double ph[V] = { 0 }; int degs[V] = { 0, 4, 7, 9, 11 }; double tr[V]; for (double& x : tr) x = 0.3 + 1.2 * rnd(); SVF fl, fr;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, l = 0, r = 0;
            for (int v = 0; v < V; ++v) { ph[v] += 2 * M_PI * note(degs[v], 5) / sr; double s = std::sin(ph[v] + 0.6 * ps() * std::sin(3 * ph[v])) * std::pow(0.5 + 0.5 * std::sin(2 * M_PI * tr[v] * t / bar + v), 3);
                l += s * (v % 2 ? 0.4 : 1.0); r += s * (v % 2 ? 1.0 : 0.4); }
            double e = std::pow(std::sin(M_PI * pos), 0.6) / V; L[i] = fl.low(l, 2500, 0.8, sr) * e; R[i] = fr.low(r, 2500, 0.8, sr) * e; }
        stereoDone = true; reverbAmt = 0.5; delayFb = 0.35;
    }
    void deepCurrent() {    // moving water pressure: dark filtered swells with distant gurgles
        SVF a, b; double per = bar * (1.5 + rnd());
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, sw = 0.5 + 0.5 * std::sin(2 * M_PI * t / per - 1.5), fc = (150 + 500 * sw) * om_(), e = std::pow(std::sin(M_PI * pos), 0.4) * (0.4 + 0.6 * sw);
            L[i] = a.low(noise(), fc, 2 + 4 * ps(), sr) * e * 2; R[i] = b.low(noise(), fc * 1.08, 2 + 4 * ps(), sr) * e * 2; }
        int g = (int)(p.lengthBars * (4 + 6 * ps())); for (int k = 0; k < g; ++k) panAdd(drop(note(rndi(0, 5), 3), 0.15, 1.0, 0.04), rnd() * total(), rnd(), 0.25);
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.2;
    }
    // ---- Mystic India
    void tanpura() {        // four strings Pa-Sa-Sa-Sa plucked in a cycle, with the buzzing jawari bridge
        double fs[4] = { note(4, 3), note(0, 4), note(0, 4) * 1.002, note(0, 3) }, cyc = bar / 2 * (1.3 - 0.5 * ps()); int k = 0;
        for (double t0 = 0; t0 < total() - 0.1; t0 += cyc / 4, ++k) { double d = std::min(cyc * 1.5, total() - t0);
            auto s = pluck(fs[k % 4], d, 3.0, 0.5, [](double) { return 1.0; });
            for (size_t i = 0; i < s.size(); ++i) { double j = 2 + 6 * std::exp(-(i / sr) / 0.6) * (0.5 + ps()); s[i] = std::tanh(j * s[i]) / std::tanh(j); }
            panAdd(s, t0, 0.35 + 0.1 * (k % 4), 0.5); }
        stereoDone = true; reverbAmt = 0.35; delayFb = 0.1;
    }
    void sitar() {          // plucked phrases with "meend" bends and sympathetic strings ringing
        int steps = p.lengthBars * 8, deg = rndi(0, 4);
        for (int k = 0; k < steps; ++k) { if (rnd() < 0.3) continue; int nd = deg + rndi(-2, 3); double f = note(deg, 4), ratio = note(nd, 4) / f; bool bend = rnd() < 0.3 + 0.4 * ps(); double d = 2 * s16 * (bend ? 2.5 : 1.5);
            auto s = pluck(f, d, 1.2, 0.8, [=](double t) { return bend ? 1 + (ratio - 1) * std::min(1.0, std::max(0.0, (t - 0.05) / 0.12)) : 1.0; });
            for (auto& v : s) v = std::tanh(3 * v) / std::tanh(3.0);
            panAdd(s, k * 2 * s16, 0.45, 0.6); if (bend) deg = nd; }
        size_t D = std::max<size_t>(2, (size_t)(sr / note(0, 4))); std::vector<double> cl(D, 0.0), cr(D, 0.0); size_t w = 0;
        for (size_t i = 0; i < N; ++i) { double l = cl[w], r = cr[w]; cl[w] = L[i] * 0.3 + 0.85 * r; cr[w] = R[i] * 0.3 + 0.85 * l; w = (w + 1) % D; L[i] += 0.3 * l; R[i] += 0.3 * r; }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.2;
    }
    void templeBells() {    // bright hand bells and a big temple bell, struck in loose clusters
        static const std::vector<double> bell = { 1, 2.0, 2.76, 4.07, 5.4, 6.8 }; int n = std::max(1, (int)(p.lengthBars * (2 + 3 * ps())));
        for (int k = 0; k < n; ++k) { bool big = rnd() < 0.2; double f = big ? note(rndi(0, 2), 3) : note(rndi(0, 6), 5), d = big ? std::min(total(), 3.0) : 1.0;
            auto s = modalHit(f, bell, big ? 1.6 : 0.5, d, 0.7, 0.05); double t0 = big ? std::floor(rnd() * p.lengthBars) * bar : rndi(0, p.lengthBars * 8 - 1) * 2 * s16;
            int rep = big ? 1 : 1 + rndi(0, 2); for (int r = 0; r < rep; ++r) panAdd(s, t0 + r * 0.09, big ? 0.5 : rnd(), big ? 0.8 : 0.35); }
        stereoDone = true; reverbAmt = 0.45; delayFb = 0.25;
    }
    void conch() {          // the shankha: a horn call that swells, holds and falls off, with breath
        int calls = std::max(1, (int)(p.lengthBars / 2.0 * (1 + ps())));
        for (int c = 0; c < calls; ++c) { double d = std::min(total() * 0.9, bar * (0.8 + 0.6 * rnd())), f0 = note(0, 3), t0 = (c * total()) / calls;
            std::vector<double> s(at(d)); SVF a, b, br; double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = t / d, f = f0 * (x < 0.1 ? 0.94 + 0.6 * x : (x > 0.85 ? 1 - 0.4 * (x - 0.85) : 1.0)) * (1 + 0.004 * std::sin(2 * M_PI * 5 * t));
                double src = blepSaw(ph, f, sr), e = x < 0.15 ? x / 0.15 : (x > 0.85 ? (1 - x) / 0.15 : 1.0);
                s[i] = (a.band(src, 500 + 300 * e, 5, sr) + 0.6 * b.band(src, 1400, 6, sr) + 0.2 * br.band(noise(), 1200, 2, sr)) * e; }
            panAdd(s, t0, 0.5, 1.0); }
        stereoDone = true; reverbAmt = 0.5; delayFb = 0.3;
    }
    void harmonium() {      // reed drone chords pumped by the bellows
        int degs[4] = { 0, 4, 7, 2 }; double ph[8] = { 0 }; SVF f;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double)i / N, x = 0; int chord = (int)(t / (bar * 2)) % 2;
            for (int v = 0; v < 4; ++v) { if (v == 3 && ps() < 0.5) continue; double fr = note(degs[v] + (chord && v == 1 ? 1 : 0), 3);
                for (int d = 0; d < 2; ++d) { x += 0.715 * blepPulse(ph[v * 2 + d], fr * (d ? 1.003 : 1.0), sr, 0.3) + 0.285; } }
            double bellows = 0.75 + 0.25 * std::sin(2 * M_PI * t / (beat * 2));
            mono[i] = f.low(x, 2200, 1, sr) * bellows * std::pow(std::sin(M_PI * pos), 0.4) * 0.15; }
        reverbAmt = 0.3; delayFb = 0.1;
    }
    void bansuri() {        // bamboo flute: a breathy tone with slides between notes
        int deg = rndi(0, 4); double t = 0;
        while (t < total() - 0.2) { int nd = std::clamp(deg + rndi(-2, 2), -2, 9); double d = std::min(s16 * (2 + 2 * rndi(0, 3)), total() - t);
            double f1 = note(deg, 5), f2 = note(nd, 5); std::vector<double> s(at(d)); SVF br; double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double tt = i / sr, x = tt / d, gl = std::min(1.0, tt / 0.07), f = (f1 + (f2 - f1) * gl * gl * (3 - 2 * gl)) * (1 + 0.006 * std::sin(2 * M_PI * 5.5 * tt) * x);
                ph += 2 * M_PI * f / sr; double e = std::min(1.0, tt / 0.03) * std::min(1.0, std::max(0.0, d - tt) / 0.05);
                s[i] = (std::sin(ph) + 0.08 * std::sin(2 * ph) + 0.25 * br.band(noise(), f, 3, sr)) * e; }
            panAdd(s, t, 0.5, 0.8); t += d + (rnd() < 0.2 ? s16 * 2 : 0); deg = nd; }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.3;
    }

#include "Animals2.inc"
#include "V217.inc"
    // ================= v1.4: Animals =================
    // voiced call: a buzzy source through two formants, with roughness (throat flutter) and breath
    template <class F0, class FA, class FB, class AMP>
    std::vector<double> call(double dur, F0 f0, FA fa, FB fb, AMP amp, double rough, double roughHz, double breath, double drive, double q1 = 5, double q2 = 7) {
        std::vector<double> s(at(dur));
        SVF pre, a, b;
        double ph = 0.0;
        double pk = 0.0;
        const double drv = std::min(drive, 1.85);
        const double norm = 1.0 / std::tanh(std::max(0.5, drv));
        for (size_t i = 0; i < s.size(); ++i) {
            double t = i / sr;
            double x = t / dur;
            double f = f0(x);
            pk += 0.18 * (noise() - pk);
            double buzz = pre.low(blepSaw(ph, f, sr), std::min(sr * 0.4, 2600.0), 0.75, sr);
            double src = buzz * (1.0 + 0.65 * rough * std::sin(2.0 * M_PI * roughHz * t)) + breath * pk * 1.4;
            double f1 = a.band(src, std::min(sr * 0.4, fa(x)), q1 * 0.75, sr);
            double f2 = b.band(src, std::min(sr * 0.4, fb(x)), q2 * 0.75, sr);
            s[i] = std::tanh(drv * (f1 + 0.55 * f2)) * norm * amp(x);
        }
        fade(s, at(0.004), at(0.015));
        return s;
    }
    // whistled call: a near-sine tone with a little second harmonic and breath noise
    template <class F0, class AMP>
    std::vector<double> whistle(double dur, F0 f0, AMP amp, double harm, double breath) {
        std::vector<double> s(at(dur)); SVF br; double ph = 0;
        for (size_t i = 0; i < s.size(); ++i) { double x = (double)i / s.size(), f = f0(x); ph += 2 * M_PI * f / sr;
            s[i] = (std::sin(ph) + harm * std::sin(2 * ph) + breath * br.band(noise(), std::min(sr * 0.4, f), 3, sr)) * amp(x); }
        fade(s, at(0.002), at(0.01)); return s; }
    static double bell(double x) { return std::sin(M_PI * std::clamp(x, 0.0, 1.0)); }
    int howMany(double perBar, double psychExtra) { return std::max(1, (int)(p.lengthBars * (perBar + psychExtra * ps()))); }

    // ---- birds
    void seagulls() {       // "kyow-kyow-kyow": a laughing series, each call a little lower
        for (int c = 0, n = howMany(0.75, 0.75); c < n; ++c) { int k = 3 + rndi(0, 4); double f0 = note(rndi(0, 4), 5) * 1.3, t = startIn(k * 0.3), pan = rnd();
            for (int j = 0; j < k; ++j) { double fj = f0 * (1 - 0.04 * j), d = j == 0 ? 0.35 : 0.2;
                panAdd(call(d, [&](double x) { return fj * (1 + 0.25 * bell(x * 1.3) - 0.2 * x); }, [&](double x) { return 2200 + 600 * bell(x); }, [&](double) { return 3400.0; },
                            [&](double x) { return std::pow(bell(x), 0.6); }, 0.25, 70, 0.1, 1.8), t, pan, 0.8); t += d + 0.05; } }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.3;
    }
    void eagleCry() {       // a piercing whistled chatter: quick pips, then a falling cry
        for (int c = 0, n = howMany(0.75, 0.75); c < n; ++c) { double f0 = note(rndi(0, 4), 6), t = startIn(1.0), pan = 0.2 + 0.6 * rnd(); int pips = 4 + rndi(0, 5);
            for (int j = 0; j < pips; ++j) { panAdd(whistle(0.05, [&](double x) { return f0 * (1 + 0.08 * x); }, bell, 0.15, 0.15), t, pan, 0.6); t += 0.075; }
            panAdd(whistle(0.5, [&](double x) { return f0 * (1.1 - 0.35 * x) * (1 + 0.015 * std::sin(x * 60)); }, [](double x) { return std::pow(bell(x), 0.5); }, 0.2, 0.25), t + 0.03, pan, 0.8); }
        stereoDone = true; reverbAmt = 0.45; delayFb = 0.35;
    }
    void hawkScreech() {    // "keeee-eeeer": a long, raspy, falling screech
        for (int c = 0, n = howMany(0.5, 0.75); c < n; ++c) { double d = 0.8 + 0.5 * rnd(), f0 = note(rndi(0, 4), 5) * 1.5;
            panAdd(call(d, [&](double x) { return f0 * (1.15 - 0.45 * x * x); }, [&](double x) { return 2600 - 900 * x; }, [&](double) { return 4200.0; },
                        [](double x) { return std::pow(bell(x), 0.4) * (x < 0.85 ? 1.0 : (1 - x) / 0.15); }, 0.35, 90, 0.5, 2.0, 4, 5), startIn(d), 0.2 + 0.6 * rnd(), 0.8); }
        stereoDone = true; reverbAmt = 0.5; delayFb = 0.3;
    }
    void ravenCroak() {     // deep rough "kraa" croaks in twos and threes
        for (int c = 0, n = howMany(1, 1); c < n; ++c) { int k = 1 + rndi(0, 2); double f0 = note(rndi(0, 3), 3) * 1.6, t = startIn(1.0), pan = rnd();
            for (int j = 0; j < k; ++j) { double d = 0.25 + 0.1 * rnd();
                panAdd(call(d, [&](double x) { return f0 * (1 - 0.15 * x); }, [&](double x) { return 900 + 300 * bell(x); }, [&](double) { return 1700.0; },
                            [](double x) { return std::pow(bell(x), 0.5); }, 0.8, 35, 0.4, 2.5, 4, 5), t, pan, 0.9); t += d + 0.12; } }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.25;
    }
    void songbird() {       // a small songbird: fast warbles, rapid trills, high sweeps
        for (int c = 0, n = howMany(1.5, 1.5); c < n; ++c) { double t = startIn(1.2), pan = rnd(); int parts = 3 + rndi(0, 4);
            for (int j = 0; j < parts; ++j) { int type = rndi(0, 2); double f = note(rndi(0, 9), 7), d = type == 1 ? 0.25 : 0.08 + 0.06 * rnd(), rate = 20 + 25 * rnd(), dir = rnd() < 0.5 ? 1 : -1;
                auto s = whistle(d, [&](double x) { return type == 0 ? f * (1 + 0.3 * dir * x) : type == 1 ? f * (1 + 0.08 * std::sin(2 * M_PI * rate * x * d)) : f * (1 + 0.25 * std::sin(M_PI * x)); }, bell, 0.05, 0.05);
                panAdd(s, t, pan, 0.45); t += d + 0.02 + 0.04 * rnd(); } }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.3;
    }
    void cuckoo() {         // "cu-ckoo": two soft notes falling a third, from somewhere in the trees
        for (int c = 0, n = howMany(1, 1); c < n; ++c) { int d0 = rndi(2, 6); double f1 = note(d0, 5), f2 = note(d0 - 2, 5), t = startIn(0.7), pan = 0.2 + 0.6 * rnd();
            panAdd(whistle(0.2, [&](double) { return f1; }, [](double x) { return std::pow(bell(x), 0.7); }, 0.1, 0.08), t, pan, 0.7);
            panAdd(whistle(0.32, [&](double x) { return f2 * (1 - 0.02 * x); }, [](double x) { return std::pow(bell(x), 0.7); }, 0.1, 0.08), t + 0.27, pan, 0.7); }
        stereoDone = true; reverbAmt = 0.5; delayFb = 0.35;
    }
    void doveCoo() {        // soft low "hoo-HOO-hoo-hoo" cooing
        for (int c = 0, n = howMany(0.75, 0.5); c < n; ++c) { double f0 = note(rndi(0, 3), 4) * 1.1, t = startIn(1.5), pan = 0.3 + 0.4 * rnd();
            const double len[] = { 0.3, 0.45, 0.25, 0.25 }, up[] = { 1.0, 1.08, 0.97, 0.95 };
            for (int j = 0; j < 4; ++j) { double fj = f0 * up[j]; panAdd(whistle(len[j], [&](double x) { return fj * (1 + 0.05 * bell(x)); }, [](double x) { return std::pow(bell(x), 1.2); }, 0.3, 0.35), t, pan, 0.8); t += len[j] + 0.08; } }
        stereoDone = true; reverbAmt = 0.35; delayFb = 0.2;
    }
    void peacock() {        // a loud nasal "may-AWE" call that rises then breaks down
        for (int c = 0, n = howMany(0.5, 0.75); c < n; ++c) { double f0 = note(rndi(0, 3), 5), t = startIn(0.9), pan = 0.2 + 0.6 * rnd();
            panAdd(call(0.18, [&](double x) { return f0 * (0.9 + 0.2 * x); }, [&](double) { return 1500.0; }, [&](double) { return 2500.0; }, [](double x) { return bell(x); }, 0.2, 60, 0.1, 2.2, 6, 7), t, pan, 0.8);
            panAdd(call(0.5, [&](double x) { return f0 * (1.25 - 0.35 * x * x); }, [&](double x) { return 1200 + 400 * bell(x); }, [&](double) { return 2800.0; }, [](double x) { return std::pow(bell(x), 0.5); }, 0.3, 60, 0.15, 2.5, 5, 6), t + 0.22, pan, 0.9); }
        stereoDone = true; reverbAmt = 0.45; delayFb = 0.3;
    }
    void flockTakeoff() {   // a flock lifting off: many wings flapping, getting denser, flying across
        int birds = 6 + (int)(10 * ps());
        for (int b = 0; b < birds; ++b) { double rate = 7 + 6 * rnd(), t0 = rnd() * total() * 0.5, dur = std::min(total() - t0, 0.6 + 1.2 * rnd()), p0 = rnd(), p1 = rnd();
            std::vector<double> s(at(dur)); SVF f; double fc = (600 + 800 * rnd()) * om_();
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = t / dur, ph = std::fmod(t * rate, 1.0); double flap = std::pow(std::sin(M_PI * ph), 6);
                s[i] = f.band(noise(), fc * (1 + 0.5 * flap), 1.5, sr) * flap * std::pow(bell(x), 0.3); }
            double pan = p0 + (p1 - p0) * 0.5; panAdd(s, t0, pan, 0.6); }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.1;
    }
    void kookaburra() {     // the laughing bird: chuckles that speed up and climb, then fall away
        for (int c = 0, n = howMany(0.5, 0.5); c < n; ++c) { double f0 = note(rndi(0, 3), 4) * 1.5, t = startIn(1.6), pan = 0.2 + 0.6 * rnd(); int k = 12 + rndi(0, 8);
            for (int j = 0; j < k; ++j) { double x = (double)j / k, fj = f0 * (1 + 0.6 * bell(x)), d = 0.07;
                panAdd(call(d, [&](double y) { return fj * (1 + 0.2 * y); }, [&](double) { return fj * 2; }, [&](double) { return 2500.0; }, bell, 0.3, 40, 0.2, 2.0, 4, 5), t, pan, 0.6 + 0.3 * bell(x));
                t += 0.11 - 0.04 * bell(x); } }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.25;
    }
    // ---- animals
    void elephant() {       // a trumpeting elephant: a brassy blast that rises and wobbles
        for (int c = 0, n = howMany(0.5, 0.5); c < n; ++c) { double d = 0.9 + 0.6 * rnd(), f0 = note(rndi(0, 3), 4) * 1.2;
            panAdd(call(d, [&](double x) { return f0 * (0.7 + 0.5 * std::min(1.0, x * 4)) * (1 + 0.04 * std::sin(x * d * 2 * M_PI * 7)) * (x > 0.8 ? 1 - 0.6 * (x - 0.8) : 1.0); },
                        [&](double x) { return 900 + 500 * bell(x); }, [&](double) { return 2200.0; },
                        [](double x) { return std::min(1.0, x * 10) * (x < 0.75 ? 1.0 : std::max(0.0, (1 - x) / 0.25)); }, 0.5, 30, 0.35, 3.0, 3, 4), startIn(d), 0.3 + 0.4 * rnd(), 1.0); }
        stereoDone = true; reverbAmt = 0.45; delayFb = 0.2;
    }
    void lionRoar() {       // a big roar swelling up, then a row of grunts
        for (int c = 0, n = howMany(0.4, 0.4); c < n; ++c) { double d = 1.2 + 0.4 * rnd(), f0 = note(rndi(0, 2), 2) * 1.3, t = startIn(d + 1.5), pan = 0.35 + 0.3 * rnd();
            panAdd(call(d, [&](double x) { return f0 * (0.8 + 0.5 * bell(x)); }, [&](double x) { return 350 + 350 * bell(x); }, [&](double x) { return 900 + 400 * bell(x); },
                        [](double x) { return std::pow(bell(x), 0.8); }, 0.9, 22, 0.7, 3.0, 3, 4), t, pan, 1.0);
            int grunts = 3 + rndi(0, 3); double tg = t + d;
            for (int j = 0; j < grunts; ++j) { double gd = 0.22; panAdd(call(gd, [&](double x) { return f0 * (0.9 - 0.2 * x); }, [&](double) { return 380.0; }, [&](double) { return 800.0; }, bell, 0.9, 20, 0.6, 3.0, 3, 4), tg, pan, 0.7 - 0.08 * j); tg += 0.38 + 0.08 * j; } }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.15;
    }
    void hyena() {          // rising "whoop" calls and a giggling cackle
        for (int c = 0, n = howMany(0.75, 0.75); c < n; ++c) { double f0 = note(rndi(0, 3), 4), t = startIn(1.4), pan = rnd();
            if (rnd() < 0.5) panAdd(call(0.7, [&](double x) { return f0 * (0.6 + 1.2 * x * x); }, [&](double x) { return 600 + 800 * x; }, [&](double) { return 1800.0; }, [](double x) { return std::pow(bell(x), 0.5); }, 0.1, 50, 0.1, 1.5), t, pan, 0.9);
            else { int k = 8 + rndi(0, 8); for (int j = 0; j < k; ++j) { double fj = f0 * 1.6 * (1 + 0.1 * std::sin(j * 1.7));
                panAdd(call(0.06, [&](double x) { return fj * (1 + 0.15 * x); }, [&](double) { return 1100.0; }, [&](double) { return 2400.0; }, bell, 0.3, 50, 0.2, 2.0), t, pan, 0.7); t += 0.09; } } }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.3;
    }
    void wolfPack() {       // several wolves howling together at different pitches
        int wolves = 3 + (int)(3 * ps()); double base = note(rndi(0, 2), 4) * 0.8;
        for (int w = 0; w < wolves; ++w) { double d = std::min(total() * 0.9, bar * (0.8 + 0.6 * rnd())), f0 = base * std::pow(2.0, (rndi(0, 7) - 2) / 12.0), t0 = rnd() * std::max(0.0, total() * 0.5 - 0.2);
            auto s = whistle(d, [&](double x) { return f0 * (x < 0.2 ? 0.8 + x : (x < 0.75 ? 1.0 + 0.012 * std::sin(x * d * 2 * M_PI * 5) : 1.0 - 0.4 * (x - 0.75))); },
                             [](double x) { return std::pow(bell(x), 0.6); }, 0.25, 0.15);
            panAdd(s, t0, (w + 0.5) / wolves, 0.6); }
        stereoDone = true; reverbAmt = 0.55; delayFb = 0.4;
    }
    void gibbons() {        // gibbon "great calls": whoops that rise faster and faster
        for (int c = 0, n = howMany(0.5, 0.5); c < n; ++c) { double f0 = note(rndi(0, 3), 4) * 1.4, t = startIn(2.0), pan = 0.2 + 0.6 * rnd(); int k = 6 + rndi(0, 5);
            for (int j = 0; j < k; ++j) { double x = (double)j / k, d = 0.32 - 0.18 * x, top = 1.4 + 0.8 * x;
                panAdd(whistle(d, [&](double y) { return f0 * (1 + (top - 1) * std::sin(M_PI * 0.5 * y)); }, [](double y) { return std::pow(bell(y), 0.6); }, 0.2, 0.1), t, pan, 0.5 + 0.4 * x); t += d + 0.04; } }
        stereoDone = true; reverbAmt = 0.5; delayFb = 0.35;
    }
    void chimps() {         // chimpanzee pant-hoots building into screams
        for (int c = 0, n = howMany(0.5, 0.5); c < n; ++c) { double f0 = note(rndi(0, 3), 4), t = startIn(2.0), pan = rnd(); int k = 8 + rndi(0, 6);
            for (int j = 0; j < k; ++j) { double x = (double)j / k; bool in = j % 2 == 0; double d = 0.14 - 0.06 * x, fj = f0 * (in ? 0.8 : 1.0) * (1 + 0.8 * x * x);
                panAdd(call(d, [&](double) { return fj; }, [&](double) { return in ? 400.0 : 700.0 + 600 * x; }, [&](double) { return in ? 900.0 : 1500.0 + 800 * x; }, bell, 0.2, 40, 0.5, 1.8), t, pan, 0.5 + 0.3 * x); t += d + 0.03; }
            double sd = 0.5; panAdd(call(sd, [&](double y) { return f0 * 2.2 * (1 + 0.1 * bell(y)); }, [&](double) { return 1600.0; }, [&](double) { return 3000.0; }, [](double y) { return std::pow(bell(y), 0.5); }, 0.5, 60, 0.4, 2.8), t, pan, 0.9); }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.25;
    }
    void snakeRattle() {    // a rattlesnake: a fast dry rattle that swells, with a hiss
        for (int c = 0, n = howMany(0.5, 0.75); c < n; ++c) { double d = 0.8 + 1.0 * rnd(), rate = 45 + 20 * rnd(); std::vector<double> s(at(d)); Biquad h = Biquad::hp(std::min(sr * 0.4, 3000 * om_()), sr); SVF hs; double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double x = (double)i / s.size(); ph += rate * (1 + 0.1 * std::sin(x * 9)) / sr; double click = std::pow(std::max(0.0, std::sin(2 * M_PI * ph)), 12);
                s[i] = (h(noise()) * click + 0.15 * hs.band(noise(), std::min(sr * 0.4, 6000 * om_()), 1, sr)) * std::pow(bell(x), 0.3); }
            panAdd(s, startIn(d), 0.3 + 0.4 * rnd(), 1.0); }
        stereoDone = true; reverbAmt = 0.2; delayFb = 0.1;
    }
    void batSwarm() {       // a cloud of bats: fast downward chirps all around
        int n = (int)(p.lengthBars * (30 + 60 * ps()));
        for (int k = 0; k < n; ++k) { double f = note(rndi(0, 6), 6) * (1 + 0.3 * rnd()), d = 0.012 + 0.015 * rnd();
            panAdd(whistle(d, [&](double x) { return f * (1.5 - 0.7 * x); }, bell, 0.0, 0.0), rnd() * total(), rnd(), 0.15 + 0.25 * rnd()); }
        stereoDone = true; reverbAmt = 0.35; delayFb = 0.3;
    }

    // ================= v1.5: monkeys, risers, impacts, downlifters =================
    double rx(size_t i) const { return (double)i / N; }
    // ---- monkeys
    void baboon() {         // "wa-HOO" two-part barks, low and harsh
        for (int c = 0, n = howMany(1, 1); c < n; ++c) { double f0 = note(rndi(0, 2), 3) * 1.4, t = startIn(0.8), pan = rnd();
            panAdd(call(0.12, [&](double x) { return f0 * (1 + 0.3 * x); }, [&](double) { return 600.0; }, [&](double) { return 1300.0; }, bell, 0.7, 30, 0.5, 2.6, 4, 5), t, pan, 0.8);
            panAdd(call(0.28, [&](double x) { return f0 * (1.5 - 0.5 * x); }, [&](double x) { return 700 + 300 * bell(x); }, [&](double) { return 1500.0; }, [](double x) { return std::pow(bell(x), 0.5); }, 0.6, 30, 0.5, 2.6, 4, 5), t + 0.16, pan, 1.0); }
        stereoDone = true; reverbAmt = 0.35; delayFb = 0.2;
    }
    void macaque() {        // rapid high chattering squeals
        for (int c = 0, n = howMany(1, 1.5); c < n; ++c) { double f0 = note(rndi(0, 4), 5), t = startIn(1.0), pan = rnd(); int k = 5 + rndi(0, 8);
            for (int j = 0; j < k; ++j) { double fj = f0 * (1 + 0.3 * rnd()), d = 0.05 + 0.04 * rnd();
                panAdd(call(d, [&](double x) { return fj * (1 + 0.4 * bell(x)); }, [&](double) { return fj * 1.5; }, [&](double) { return 3000.0; }, bell, 0.2, 60, 0.3, 2.0), t, pan, 0.6); t += d + 0.02 + 0.03 * rnd(); } }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.25;
    }
    void capuchin() {       // squeaky whistles and little chirps
        for (int c = 0, n = howMany(1.5, 1.5); c < n; ++c) { double f0 = note(rndi(0, 6), 6), t = startIn(0.6), pan = rnd(); int k = 2 + rndi(0, 3);
            for (int j = 0; j < k; ++j) { double d = 0.06 + 0.08 * rnd(), up = rnd() < 0.5 ? 1.3 : 0.8; panAdd(whistle(d, [&](double x) { return f0 * (1 + (up - 1) * x); }, bell, 0.3, 0.2), t, pan, 0.5); t += d + 0.03; } }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.3;
    }
    void orangutan() {      // a long call: low grumbles building into big bellows
        for (int c = 0, n = howMany(0.4, 0.3); c < n; ++c) { double f0 = note(rndi(0, 2), 2) * 1.6, t = startIn(2.5), pan = 0.3 + 0.4 * rnd(); int k = 5 + rndi(0, 4);
            for (int j = 0; j < k; ++j) { double x = (double)j / k, d = 0.25 + 0.35 * bell(x), fj = f0 * (1 + 0.6 * bell(x));
                panAdd(call(d, [&](double y) { return fj * (1 + 0.15 * bell(y)); }, [&](double) { return 350 + 400 * bell(x); }, [&](double) { return 800 + 500 * bell(x); },
                            [](double y) { return std::pow(bell(y), 0.7); }, 0.5, 25, 0.4, 1.8 + 1.5 * bell(x), 4, 5), t, pan, 0.5 + 0.5 * bell(x)); t += d + 0.08; } }
        stereoDone = true; reverbAmt = 0.45; delayFb = 0.2;
    }
    void monkeyTroop() {    // a whole troop: overlapping chatter, hoots and screeches all around
        int n = (int)(p.lengthBars * (8 + 10 * ps()));
        for (int k = 0; k < n; ++k) { int type = rndi(0, 2); double pan = rnd(), t = rnd() * total();
            if (type == 0) { double f = note(rndi(0, 4), 5); panAdd(call(0.07, [&](double x) { return f * (1 + 0.3 * bell(x)); }, [&](double) { return f * 1.5; }, [&](double) { return 2800.0; }, bell, 0.2, 60, 0.3, 2.0), t, pan, 0.4); }
            else if (type == 1) { double f = note(rndi(0, 3), 4); panAdd(call(0.15, [&](double x) { return f * (1 + 0.5 * std::sin(M_PI * 0.5 * x)); }, [&](double) { return 380.0; }, [&](double) { return 850.0; }, bell, 0.1, 40, 0.15, 1.5), t, pan, 0.5); }
            else { double f = note(rndi(0, 3), 5) * 1.5; panAdd(call(0.3, [&](double x) { return f * (1 + 0.1 * bell(x)); }, [&](double) { return 1700.0; }, [&](double) { return 3200.0; }, [](double x) { return std::pow(bell(x), 0.5); }, 0.5, 70, 0.4, 2.8), t, pan, 0.35); } }
        stereoDone = true; reverbAmt = 0.35; delayFb = 0.2;
    }
    void spiderMonkey() {   // a horse-like whinny: fast vibrato falling in pitch
        for (int c = 0, n = howMany(0.75, 0.75); c < n; ++c) { double d = 0.6 + 0.3 * rnd(), f0 = note(rndi(0, 4), 5);
            panAdd(call(d, [&](double x) { return f0 * (1.3 - 0.5 * x) * (1 + 0.08 * std::sin(2 * M_PI * 14 * x * d)); }, [&](double x) { return 1200 - 300 * x; }, [&](double) { return 2600.0; },
                        [](double x) { return std::pow(bell(x), 0.4); }, 0.3, 50, 0.2, 2.0), startIn(d), 0.2 + 0.6 * rnd(), 0.8); }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.3;
    }
    // ---- risers: every one builds (the end is much louder than the start)
    void highpassWash() {   // full noise with a highpass climbing out of the low end, getting wider
        SVF fl, fr;
        for (size_t i = 0; i < N; ++i) { double x = rx(i), fc = 200 * om_() * std::pow(40.0, x), nl = noise(), nr = noise();
            double l = nl - fl.low(nl, fc, 0.7, sr), r = nr - fr.low(nr, fc, 0.7, sr), a = 0.02 + std::pow(x, 2.2), w = 0.3 + 0.7 * x;
            L[i] = (l * (1 + w) + r * (1 - w)) * 0.5 * a; R[i] = (r * (1 + w) + l * (1 - w)) * 0.5 * a; }
        stereoDone = true; reverbAmt = 0.4; delayFb = 0.1;
    }
    void octaveStack() {    // voices stack in one by one while the whole chord climbs
        const int V = 5; int degs[V] = { 0, 4, 7, 9, 14 }; double ph[V] = { 0 }; SVF fl, fr;
        for (size_t i = 0; i < N; ++i) { double x = rx(i), up = std::pow(2.0, (1 + ps()) * std::pow(x, 1.5)), l = 0, r = 0;
            for (int v = 0; v < V; ++v) { double on = std::clamp(x * V * 1.2 - v, 0.0, 1.0); double sq = blepSaw(ph[v], note(degs[v], 3) * up, sr) * on; if (v % 2) { r += sq; l += 0.5 * sq; } else { l += sq; r += 0.5 * sq; } }
            double fc = 400 * std::pow(20.0, x), a = (0.05 + 0.95 * x * x) / V;
            L[i] = fl.low(l, fc, 1 + 2 * ps(), sr) * a * 2; R[i] = fr.low(r, fc, 1 + 2 * ps(), sr) * a * 2; }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.2;
    }
    void acidRiser() {      // a 303 line whose filter and resonance open all the way, doubling speed at the end
        shaman::AcidEngine e; e.prepare(sr); std::vector<shaman::MidiEv> ev; auto deg = arpDegrees(); double t = 0; int k = 0;
        while (t < total() - 0.01) { double x = t / total(), step = x > 0.75 ? s16 / 2 : s16; int st = (int)(t * sr), len = (int)(step * sr);
            double f = note(deg[k % deg.size()] + (x > 0.5 ? 7 : 0), 3); int midi = (int)std::lround(69 + 12 * std::log2(f / 440.0)); bool sl = rnd() < 0.25;
            ev.push_back({ st, 0, midi, k % 4 == 0 ? 120 : 90 }); ev.push_back({ st + (sl ? len + len / 6 : len / 2), 1, midi, 0 }); t += step; ++k; }
        std::sort(ev.begin(), ev.end(), [](auto& a, auto& b) { return a.offset < b.offset || (a.offset == b.offset && a.type > b.type); });
        std::vector<float> y(N); size_t q = 0;
        for (size_t s0 = 0; s0 < N; s0 += 64) { double x = rx(s0); shaman::EngineParams pr; pr.cutoff = 0.1 + 0.85 * std::pow(x, 1.3); pr.resonance = 0.6 + 0.35 * x; pr.decaySec = 0.12 + 0.2 * x; pr.envMod = 1 + 0.5 * x;
            e.setParams(pr); int len = (int)std::min<size_t>(64, N - s0); std::vector<shaman::MidiEv> loc;
            while (q < ev.size() && ev[q].offset < (int)(s0 + len)) { auto m = ev[q++]; m.offset -= (int)s0; loc.push_back(m); }
            shaman::renderBlock(e, y.data() + s0, len, loc.data(), (int)loc.size()); }
        for (size_t i = 0; i < N; ++i) mono[i] = y[i] * (0.15 + 0.85 * std::pow(rx(i), 1.5));
        delayFb = 0.2; reverbAmt = 0.2;
    }
    void tribalBuild() {    // toms speeding up 8ths -> 16ths -> 32nds, climbing in pitch
        double t = 0; int k = 0;
        while (t < total() - 0.01) { double x = t / total(), step = x < 0.5 ? s16 * 2 : (x < 0.8 ? s16 : s16 / 2), f = note((k % 3) * 2, 3) * (1 + 0.8 * x);
            std::vector<double> s(at(0.3)); double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double tt = i / sr; ph += 2 * M_PI * f * (1 + 0.6 * std::exp(-tt / 0.02)) / sr; s[i] = (std::sin(ph) + 0.25 * noise() * std::exp(-tt / 0.006)) * std::exp(-tt / 0.12); }
            fade(s, at(0.0005), at(0.02)); panAdd(s, t, 0.5 + 0.3 * std::sin(k * 1.7), 0.15 + 0.85 * std::pow(x, 1.3)); t += step; ++k; }
        stereoDone = true; reverbAmt = 0.25; delayFb = 0.15;
    }
    void gateRiser() {      // a saw chord chopped by a gate that doubles its speed every quarter
        double ph[6] = { 0 }; int degs[3] = { 0, 2, 4 }; SVF fl, fr; double gs = 0, gk = std::exp(-1 / (0.002 * sr));
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = rx(i); int stage = std::min(3, (int)(x * 4)); double rate = (1 << stage) / beat * (ps() > 0.6 ? 2 : 1);
            double g = std::fmod(t * rate, 1.0) < 0.55 ? 1.0 : 0.0; gs = g + (gs - g) * gk; double l = 0, r = 0;
            for (int v = 0; v < 3; ++v) { double f = note(degs[v], 3) * (1 + 0.5 * x * ps()); l += blepSaw(ph[v * 2], f * 0.995, sr); r += blepSaw(ph[v * 2 + 1], f * 1.005, sr); }
            double fc = 300 * std::pow(30.0, x), a = (0.05 + 0.95 * std::pow(x, 1.6)) / 3;
            L[i] = fl.low(l, fc, 1.5, sr) * a * gs; R[i] = fr.low(r, fc, 1.5, sr) * a * gs; }
        stereoDone = true; reverbAmt = 0.25; delayFb = 0.2;
    }
    void laserRiser() {     // laser zaps firing faster and climbing
        double t = 0;
        while (t < total() - 0.05) { double x = t / total(), step = s16 * (x < 0.5 ? 2 : (x < 0.8 ? 1 : 0.5)), f0 = note(rndi(3, 8), 4) * std::pow(2.0, 2 * x);
            std::vector<double> s(at(0.12)); double a = 0, b = 0;
            for (size_t i = 0; i < s.size(); ++i) { double tt = i / sr, f = f0 * std::exp(-tt / 0.03) + f0 * 0.3; a += 2 * M_PI * f / sr; b += 2 * M_PI * 2 * f / sr; s[i] = std::sin(a + (0.5 + 1.2 * ps()) * std::sin(b)) * std::exp(-tt / 0.04); }
            fade(s, at(0.0005), at(0.01)); panAdd(s, t, 0.5 + 0.4 * std::sin(t * 7), 0.1 + 0.9 * std::pow(x, 1.4)); t += step; }
        stereoDone = true; reverbAmt = 0.2; delayFb = 0.3;
    }
    void choirRiser() {     // a choir chord rising and opening its vowel from "oo" to "aa"
        const int V = 4; double ph[V] = { 0 }; int degs[V] = { 0, 4, 7, 11 }; SVF a[V], b[V];
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = rx(i), y = 0, up = std::pow(2.0, (0.5 + ps()) * x * x);
            for (int v = 0; v < V; ++v) { double f = note(degs[v], 3) * up * (1 + 0.005 * std::sin(2 * M_PI * (5 + v * 0.3) * t)), src = blepSaw(ph[v], f, sr);
                y += a[v].band(src, 400 + 500 * x, 7, sr) + 0.6 * b[v].band(src, 900 + 1000 * x, 9, sr); }
            mono[i] = y * (0.03 + 0.97 * x * x) * 0.25; }
        reverbAmt = 0.45; delayFb = 0.15;
    }
    void shepard(bool up) { // octave-spaced tones that seem to climb (or fall) forever
        const int V = 6; double ph[V] = { 0 }, base = note(0, 2), speed = (1 + 2 * ps()) / (bar * 2);
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = rx(i), y = 0;
            for (int v = 0; v < V; ++v) { double pos = std::fmod(v + (up ? 1 : -1) * speed * t + 100.0 * V, (double)V) / V, f = base * std::pow(2.0, pos * V);
                ph[v] += 2 * M_PI * f / sr; y += std::sin(ph[v]) * std::pow(std::sin(M_PI * pos), 2); }
            mono[i] = y * (up ? 0.1 + 0.9 * std::pow(x, 1.5) : std::pow(1 - x, 1.2) * std::min(1.0, x * 50)) * 0.4; }
        reverbAmt = 0.3; delayFb = 0.15;
    }
    void shepardRiser() { shepard(true); }
    void phaserRiser() {    // noise and a saw through a phaser sweeping faster and faster
        double z[2][6] = { { 0 } }, ph = 0, lph = 0;
        for (size_t i = 0; i < N; ++i) { double x = rx(i), rate = 0.5 * std::pow(2.0, (3 + 2 * ps()) * x); lph += 2 * M_PI * rate / sr; double lfo = 0.5 + 0.5 * std::sin(lph);
            double src = 0.6 * noise() + 0.5 * blepSaw(ph, note(0, 3) * (1 + x), sr);
            for (int ch = 0; ch < 2; ++ch) { double xx = src, fc = 200 + 5000 * (ch ? 1 - lfo : lfo) * (0.3 + 0.7 * x), tn = std::tan(M_PI * std::min(fc, sr * 0.45) / sr), g = (tn - 1) / (tn + 1);
                for (int s = 0; s < 6; ++s) { double o = g * xx + z[ch][s]; z[ch][s] = xx - g * o; xx = o; }
                (ch ? R[i] : L[i]) = (src + xx) * 0.5 * (0.03 + 0.97 * x * x); } }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.15;
    }
    void granularRiser() {  // sparkling grains getting denser, higher and louder
        int grains = (int)(p.lengthBars * (60 + 120 * ps()));
        for (int g = 0; g < grains; ++g) { double x = std::sqrt(rnd()), f = note(rndi(0, 9), 4) * std::pow(2.0, 1.5 * x), d = 0.04 + 0.06 * rnd(); std::vector<double> s(at(d));
            for (size_t i = 0; i < s.size(); ++i) s[i] = std::sin(2 * M_PI * f * i / sr) * std::pow(std::sin(M_PI * i / s.size()), 2);
            panAdd(s, x * total() * 0.98, rnd(), 0.2 + 0.8 * x); }
        stereoDone = true; reverbAmt = 0.35; delayFb = 0.25;
    }
    void subRiser() {       // a deep tone climbing out of the sub and saturating
        double ph = 0, f0 = note(0, 1), f1 = note(0, 4);
        for (size_t i = 0; i < N; ++i) { double x = rx(i), f = f0 * std::pow(f1 / f0, std::pow(x, 1.3)); ph += 2 * M_PI * f / sr; mono[i] = std::tanh((1 + 3 * x) * std::sin(ph)) * (0.1 + 0.9 * std::pow(x, 1.2)); }
        reverbAmt = 0.15; delayFb = 0.1;
    }
    void tensionDrone() {   // a dissonant cluster swelling up, its tremolo speeding up
        const int V = 5; double ph[V] = { 0 }, ratios[V] = { 1, 1.059, 1.122, 1.498, 1.587 }, tph = 0; SVF f;
        for (size_t i = 0; i < N; ++i) { double x = rx(i), y = 0; for (int v = 0; v < V; ++v) y += blepSaw(ph[v], note(0, 3) * ratios[v] * (1 + 0.05 * x), sr);
            tph += 2 * M_PI * 2 * std::pow(8.0, x) / sr; double trem = 1 - 0.5 * (0.5 + 0.5 * std::sin(tph)) * ps();
            mono[i] = f.low(y, 300 + 4000 * x * x, 2, sr) * trem * (0.02 + 0.98 * x * x) / V; }
        reverbAmt = 0.35; delayFb = 0.1;
    }
    void helicopterRiser() { // chopping noise whose chop rate climbs like rotor blades spinning up
        SVF fl, fr; double ph = 0;
        for (size_t i = 0; i < N; ++i) { double x = rx(i); ph += 3 * std::pow(12.0, x) / sr; double chop = std::pow(std::max(0.0, std::sin(2 * M_PI * ph)), 3), fc = std::min(sr * 0.4, (300 + 3000 * x) * om_()), a = chop * (0.05 + 0.95 * x * x);
            L[i] = fl.low(noise(), fc, 1.2, sr) * a; R[i] = fr.low(noise(), fc * 1.1, 1.2, sr) * a; }
        stereoDone = true; reverbAmt = 0.25; delayFb = 0.1;
    }
    void clapBuild() {      // claps on quarters, then 8ths, 16ths and 32nds
        double t = 0; int k = 0;
        while (t < total() - 0.01) { double x = t / total(), step = beat * (x < 0.25 ? 1 : (x < 0.5 ? 0.5 : (x < 0.75 ? 0.25 : 0.125)));
            std::vector<double> s(at(0.15)); SVF b; double fc = std::min(sr * 0.4, (1000 + 1500 * x) * om_());
            for (size_t i = 0; i < s.size(); ++i) { double tt = i / sr, bursts = tt < 0.03 ? (std::fmod(tt, 0.01) < 0.004 ? 1.0 : 0.2) : 1.0; s[i] = b.band(noise(), fc, 1.5, sr) * bursts * std::exp(-std::max(0.0, tt - 0.02) / 0.04); }
            fade(s, at(0.0005), at(0.01)); panAdd(s, t, 0.5 + 0.2 * std::sin(k * 2.1), 0.1 + 0.9 * std::pow(x, 1.3)); t += step; ++k; }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.15;
    }
    void reverseHit() {     // a reversed boom and crash swelling into a hard stop
        std::vector<double> tail(N); double ph = 0, f = note(0, 3); Biquad hp = Biquad::hp(2000, sr);
        for (size_t i = 0; i < N; ++i) { double t = i / sr; ph += 2 * M_PI * f * (1 + 0.5 * std::exp(-t / 0.05)) / sr; tail[i] = (0.7 * hp(noise()) + 0.6 * std::sin(ph + 2 * std::sin(2.7 * ph))) * std::exp(-t / (total() * 0.25)); }
        for (size_t i = 0; i < N; ++i) mono[i] = tail[N - 1 - i];
        reverbAmt = 0.2; delayFb = 0.05;
    }
    // ---- impacts
    void psyImpact() {      // an FM boom with a metallic crack and a long psychedelic tail
        double ph = 0, mp = 0, f = note(0, 1); Biquad hp = Biquad::hp(1500, sr);
        for (size_t i = 0; i < N; ++i) { double t = i / sr; ph += 2 * M_PI * (f + 180 * std::exp(-t / 0.04)) / sr; mp += 2 * M_PI * f * 3.7 / sr;
            mono[i] = std::tanh(2 * std::sin(ph)) * std::exp(-t / (0.5 + 0.5 * ps())) + std::sin(mp * 4 + (2 + 3 * ps()) * std::sin(mp)) * std::exp(-t / 0.25) * 0.35 + hp(noise()) * std::exp(-t / 0.05) * 0.5; }
        reverbAmt = 0.5 + 0.3 * ps(); delayFb = 0.2;
    }
    void metalSlam() {      // a heavy metal door slammed shut, ringing
        auto s = modalHit(note(rndi(0, 3), 3), { 1, 1.41, 2.33, 2.87, 3.91, 5.12, 6.4 }, 1.0 + 0.8 * ps(), total(), 0.3, 0.8);
        for (size_t i = 0; i < N && i < s.size(); ++i) mono[i] = std::tanh(1.5 * s[i]);
        reverbAmt = 0.45; delayFb = 0.15;
    }
    void thunderImpact() {  // a thunder crack right on top of you, rolling away
        SVF a, b, c;
        for (size_t i = 0; i < N; ++i) { double t = i / sr; double crack = c.band(noise(), 2000 * om_(), 0.8, sr) * std::exp(-t / 0.06) * 2;
            double rum = (a.low(noise(), 80 * om_(), 0.9, sr) * 4 + b.low(noise(), 300 * om_(), 0.7, sr)) * std::exp(-t / (0.8 + 0.8 * ps())) * (0.7 + 0.3 * std::sin(2 * M_PI * t * 3));
            mono[i] = crack + rum; }
        reverbAmt = 0.35; delayFb = 0.05;
    }
    void glitchHit() {      // a burst of chopped repeats, bit-crushed, then cut
        double f = note(rndi(0, 6), 4), t = 0, step = 0.04; int reps = 6 + (int)(10 * ps());
        std::vector<double> grain(at(step)); double ph = 0; for (size_t i = 0; i < grain.size(); ++i) { ph += 2 * M_PI * f / sr; grain[i] = (std::tanh(3 * std::sin(ph)) * 0.6 + 0.4 * noise()) * std::exp(-(i / sr) / 0.03); }
        fade(grain, at(0.001), at(0.003));
        for (int r = 0; r < reps; ++r) { double g = 1 - 0.6 * r / reps; size_t st = at(t); for (size_t k = 0; k < grain.size() && st + k < N; ++k) mono[st + k] += grain[k] * g * (r % 2 ? 0.7 : 1.0); t += step * (r < reps / 2 ? 1 : 0.5); }
        int hold = 2 + (int)(6 * ps()); double held = 0; for (size_t i = 0; i < N; ++i) { if (i % hold == 0) held = std::round(mono[i] * 8) / 8; mono[i] = held; }
        smoothGate(); reverbAmt = 0.2; delayFb = 0.35;
    }
    void cinematicBoom() {  // a deep trailer-style boom with a huge tail
        double ph = 0, ph2 = 0, f = note(0, 1) * 0.75; SVF lp;
        for (size_t i = 0; i < N; ++i) { double t = i / sr; ph += 2 * M_PI * (f + 60 * std::exp(-t / 0.1)) / sr; ph2 += 2 * M_PI * f * 2 / sr;
            double b = std::sin(ph) * std::exp(-t / (1.2 + ps())) + 0.3 * std::sin(ph2) * std::exp(-t / 0.6), n = lp.low(noise(), 600, 0.7, sr) * std::exp(-t / 0.3) * 0.8;
            mono[i] = std::tanh(1.5 * (b + n)); }
        reverbAmt = 0.7; delayFb = 0.1;
    }
    void zapImpact() {      // a giant laser zap diving from high to low
        double a = 0, b = 0;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, f = note(0, 6) * std::exp(-t / (0.08 + 0.1 * ps())) + note(0, 2); a += 2 * M_PI * f / sr; b += 2 * M_PI * 1.5 * f / sr;
            mono[i] = std::sin(a + (1 + 2 * ps()) * std::sin(b)) * std::exp(-t / 0.5); }
        reverbAmt = 0.4; delayFb = 0.35;
    }
    void bigGong() {        // a huge temple gong struck hard
        static const double part[] = { 1, 1.51, 2.0, 2.76, 3.58, 4.4, 5.3, 6.9 }; double f = note(rndi(0, 2), 2); Biquad hp = Biquad::hp(300, sr);
        for (size_t i = 0; i < N; ++i) { double t = i / sr, v = 0;
            for (int q = 0; q < 8; ++q) v += std::sin(2 * M_PI * f * part[q] * t * (1 + 0.002 * q * std::sin(2 * M_PI * 0.5 * t))) * std::exp(-t / (2.5 / (1 + 0.4 * q))) / (1 + 0.5 * q);
            mono[i] = v * (1 - std::exp(-t / 0.003)) + hp(noise()) * std::exp(-t / 0.02) * 0.3; }
        reverbAmt = 0.5; delayFb = 0.1;
    }
    void clapExplosion() {  // dozens of claps hitting at once in a big room
        int layers = 8 + (int)(12 * ps());
        for (int l = 0; l < layers; ++l) { double off = rnd() * 0.03, fc = std::min(sr * 0.4, (900 + 2000 * rnd()) * om_()), dec = 0.08 + 0.1 * rnd(); std::vector<double> s(at(0.6)); SVF b;
            for (size_t i = 0; i < s.size(); ++i) { double tt = i / sr; s[i] = b.band(noise(), fc, 1.2, sr) * std::exp(-tt / dec); }
            fade(s, at(0.0005), at(0.02)); panAdd(s, off, rnd(), 0.4); }
        stereoDone = true; reverbAmt = 0.55; delayFb = 0.2;
    }
    void waterSplash() {    // something big falling into water: a splash and a spray of drops
        SVF a, b;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, e = std::exp(-t / 0.25) * std::min(1.0, t / 0.005); L[i] += a.low(noise(), 2500 * om_(), 0.8, sr) * e; R[i] += b.low(noise(), 2600 * om_(), 0.8, sr) * e; }
        int n = 40 + (int)(60 * ps()); for (int k = 0; k < n; ++k) { double t = 0.02 + std::pow(rnd(), 2) * 1.2; panAdd(drop(note(rndi(0, 9), 5), 0.06, 2.0, 0.015), t, rnd(), 0.3 * std::max(0.0, 1 - t / 1.3)); }
        stereoDone = true; reverbAmt = 0.35; delayFb = 0.15;
    }
    void kickHit() {        // a distorted kick hit with a long ringing tail
        double ph = 0, f = note(0, 1);
        for (size_t i = 0; i < N; ++i) { double t = i / sr; ph += 2 * M_PI * (f + 300 * std::exp(-t / 0.03)) / sr; mono[i] = std::tanh((2 + 3 * ps()) * std::sin(ph)) * std::exp(-t / (0.35 + 0.4 * ps())); }
        reverbAmt = 0.5; delayFb = 0.3;
    }
    void whoosh() {         // a fast swish flying from left to right
        double d = 0.7 + 0.6 * (1 - ps()); SVF fl, fr;
        for (size_t i = 0; i < N; ++i) { double x = (i / sr) / d; if (x > 1) { L[i] = R[i] = 0; continue; }
            double e = std::pow(bell(x), 1.5), fc = std::min(sr * 0.4, (400 + 5000 * bell(x)) * om_());
            L[i] = fl.band(noise(), fc, 1.5 + 3 * ps(), sr) * e * std::cos(x * M_PI / 2); R[i] = fr.band(noise(), fc, 1.5 + 3 * ps(), sr) * e * std::sin(x * M_PI / 2); }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.2;
    }
    void shoutHit() {       // a shouted "HEY!" / "HA!" with a big echoing tail
        double f0 = note(rndi(0, 2), 3) * 1.3; bool hey = rnd() < 0.5;
        auto s = call(0.28, [&](double x) { return f0 * (1.1 - 0.2 * x); }, [&](double x) { return hey ? 500 + 250 * x : 750.0; }, [&](double x) { return hey ? 1800 + 600 * x : 1200.0; },
                      [](double x) { return std::min(1.0, x * 30) * std::pow(1 - x, 0.7); }, 0.15, 40, 0.6, 2.2, 4, 5);
        panAdd(s, 0.0, 0.5, 1.0); panAdd(s, 0.009, 0.2, 0.5); panAdd(s, 0.014, 0.8, 0.5);
        stereoDone = true; reverbAmt = 0.6; delayFb = 0.4;
    }
    // ---- downlifters: everything falls away
    void noiseDown() {      // noise falling from bright to dark, wide
        SVF fl, fr;
        for (size_t i = 0; i < N; ++i) { double x = rx(i), fc = std::min(sr * 0.4, 9000 * om_() * std::pow(120.0 / 9000, std::pow(x, 0.7))), e = std::pow(1 - x, 1.2) * std::min(1.0, x * 50);
            L[i] = fl.low(noise(), fc, 1 + 3 * ps(), sr) * e; R[i] = fr.low(noise(), fc * 1.05, 1 + 3 * ps(), sr) * e; }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.15;
    }
    void sawFall() {        // a thick detuned saw stack diving down 2-3 octaves
        const int V = 5; double pl[V] = { 0 }, pr[V] = { 0 }, f0 = note(0, 5), octs = 2 + ps(); SVF fl, fr;
        for (size_t i = 0; i < N; ++i) { double x = rx(i), f = f0 * std::pow(2.0, -octs * std::pow(x, 0.8)), l = 0, r = 0;
            for (int v = 0; v < V; ++v) { double d = (v - V / 2.0) * 0.007; l += blepSaw(pl[v], f * (1 + d), sr); r += blepSaw(pr[v], f * (1 - d), sr); }
            double fc = 8000 * std::pow(300.0 / 8000, x), e = std::pow(1 - x, 1.3) / V * std::min(1.0, x * 100);
            L[i] = fl.low(l, fc, 1.2, sr) * e; R[i] = fr.low(r, fc, 1.2, sr) * e; }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.2;
    }
    void subBomb() {        // the classic bomb drop: a tone diving into the sub, then a rumble
        double ph = 0, f1 = note(0, 4), f2 = note(0, 1) * 0.75, len = std::min(total(), bar);
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = std::min(1.0, t / len), f = f1 * std::pow(f2 / f1, std::pow(x, 0.6)); ph += 2 * M_PI * f / sr;
            mono[i] = std::tanh((1.5 + 2 * ps()) * std::sin(ph)) * (t < len ? 1.0 : std::exp(-(t - len) / 0.3)); }
        delayFb = 0.05; reverbAmt = 0.2;
    }
    void laserFall() {      // laser zaps falling down the octaves and slowing down
        double t = 0; int k = 0;
        while (t < total() - 0.1) { double x = t / total(), f0 = note(rndi(3, 8), 5) * std::pow(2.0, -2.5 * x); std::vector<double> s(at(0.15)); double a = 0, b = 0;
            for (size_t i = 0; i < s.size(); ++i) { double tt = i / sr, f = f0 * (1 + std::exp(-tt / 0.02)); a += 2 * M_PI * f / sr; b += 2 * M_PI * 2.01 * f / sr; s[i] = std::sin(a + (0.5 + ps()) * std::sin(b)) * std::exp(-tt / 0.05); }
            fade(s, at(0.0005), at(0.01)); panAdd(s, t, 0.5 + 0.4 * std::sin(k * 1.9), std::pow(1 - x, 1.2)); t += s16 * (x < 0.5 ? 1 : (x < 0.8 ? 2 : 4)); ++k; }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.35;
    }
    void shepardFall() { shepard(false); }
    void tapeStop() {       // a riff grinding to a halt, like pulling the plug on a turntable
        std::vector<int> pat(16), deg(16); for (int k = 0; k < 16; ++k) { pat[k] = rnd() < 0.6 || k % 4 == 0; deg[k] = rndi(0, 6); }
        double pos = 0, ph = 0, len = std::min(total(), bar * (1 + ps())); SVF f;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = std::min(1.0, t / len), speed = std::pow(1 - x, 1.5); pos += speed / sr;
            int st = (int)(pos / s16) % 16; double in = std::fmod(pos, s16) / s16, fr = note(deg[st], 3) * speed;
            double v = pat[st] ? blepSaw(ph, std::max(1.0, fr), sr) * std::min(1.0, in * 40) * std::exp(-in * 3) : 0.0;
            mono[i] = f.low(v, 300 + 3000 * speed, 1.5, sr) * (t < len ? 1.0 : 0.0) * 0.6; }
        smoothGate(); reverbAmt = 0.1; delayFb = 0.1;
    }
    void filterClose() {    // a bright saw chord whose filter slams shut while the pitch sags
        double ph[6] = { 0 }; int degs[3] = { 0, 2, 4 }; SVF fl, fr;
        for (size_t i = 0; i < N; ++i) { double x = rx(i), l = 0, r = 0;
            for (int v = 0; v < 3; ++v) { double f = note(degs[v], 3) * (1 - 0.3 * x * x); l += blepSaw(ph[v * 2], f * 0.995, sr); r += blepSaw(ph[v * 2 + 1], f * 1.005, sr); }
            double fc = 9000 * std::pow(150.0 / 9000, std::pow(x, 0.8)), e = std::pow(1 - x, 0.8) * std::min(1.0, x * 100) / 3;
            L[i] = fl.low(l, fc, 2 + 4 * ps(), sr) * e; R[i] = fr.low(r, fc, 2 + 4 * ps(), sr) * e; }
        stereoDone = true; reverbAmt = 0.25; delayFb = 0.2;
    }
    void spiralDown() {     // a tone spiralling down while circling around your head
        double ph = 0;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = rx(i), f = note(0, 6) * std::pow(2.0, -4 * x) * (1 + 0.1 * std::sin(2 * M_PI * 6 * t)); ph += 2 * M_PI * f / sr;
            double s = std::sin(ph + 0.5 * std::sin(2 * ph)) * std::pow(1 - x, 1.1) * std::min(1.0, x * 100), pn = 0.5 + 0.45 * std::sin(2 * M_PI * t * (1 + 3 * ps()) * (1 - x * 0.7));
            L[i] = s * std::cos(pn * M_PI / 2); R[i] = s * std::sin(pn * M_PI / 2); }
        stereoDone = true; reverbAmt = 0.35; delayFb = 0.3;
    }
    void windDown() {       // a howling wind dying away and dropping in pitch
        SVF fl, fr;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = rx(i), gust = 0.6 + 0.4 * std::sin(2 * M_PI * t / (bar * 0.7)), fc = std::min(sr * 0.4, 3000 * std::pow(0.08, x) * om_()), q = 2 + 8 * ps(), e = (1 - x) * gust * std::min(1.0, x * 50);
            L[i] = fl.band(noise(), fc, q, sr) * e; R[i] = fr.band(noise(), fc * 1.1, q, sr) * e; }
        stereoDone = true; reverbAmt = 0.3; delayFb = 0.05;
    }
    void dropTail() {       // a hit that falls away: a boom, then a long downward sweep
        double ph = 0; SVF f;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, x = rx(i); ph += 2 * M_PI * (note(0, 4) * std::pow(2.0, -3 * x) + note(0, 1)) / sr;
            mono[i] = std::tanh(2 * std::sin(ph)) * std::exp(-t / 0.4) + f.low(noise(), std::min(sr * 0.4, 6000 * std::pow(0.03, x) * om_()), 2, sr) * std::pow(1 - x, 1.2) * 0.6; }
        reverbAmt = 0.45; delayFb = 0.2;
    }

    // ================= v1.6 VOICES (sung, formant-synthesised: glottal pulse + 4 vowel formants) =================
    struct Reso { double b0 = 0, a1 = 0, a2 = 0, y1 = 0, y2 = 0;
        void set(double f, double bw, double sr) { f = std::min(f, sr * 0.45); double r = std::exp(-M_PI * bw / sr); a1 = -2 * r * std::cos(2 * M_PI * f / sr); a2 = r * r; b0 = 1 - r; }
        double operator()(double x) { double y = b0 * x - a1 * y1 - a2 * y2; y2 = y1; y1 = y; return y; } };
    struct Vowel { double f[4], bw[4]; };
    static const Vowel& vowel(int v) {   // a, o, u, e, i (adult male formants)
        static const Vowel t[] = { { { 800, 1150, 2900, 3900 }, { 80, 90, 120, 130 } }, { { 450, 800, 2830, 3800 }, { 70, 80, 100, 130 } },
                                   { { 325, 700, 2530, 3500 }, { 50, 60, 170, 180 } }, { { 400, 1700, 2600, 3200 }, { 60, 80, 120, 150 } },
                                   { { 270, 2140, 2950, 3900 }, { 60, 90, 100, 120 } } }; return t[std::clamp(v, 0, 4)]; }
    enum { VA, VO, VU, VE, VI };
    static Vowel mixV(int a, int b, double w) { Vowel o; w = std::clamp(w, 0.0, 1.0);
        for (int k = 0; k < 4; ++k) { o.f[k] = vowel(a).f[k] * (1 - w) + vowel(b).f[k] * w; o.bw[k] = vowel(a).bw[k] * (1 - w) + vowel(b).bw[k] * w; } return o; }
    // morph evenly through a list of vowels, x = 0..1
    static Vowel path(const std::vector<int>& seq, double x) { if (seq.size() == 1) return vowel(seq[0]);
        double q = std::clamp(x, 0.0, 0.9999) * (seq.size() - 1); int i = (int)q; return mixV(seq[i], seq[std::min(i + 1, (int)seq.size() - 1)], q - i); }
    // one singer: f0(t) and vowel(t) are functions of seconds; amp(t) the level envelope. gains = formant levels.
    template <class F0, class VW, class AMP>
    std::vector<double> sing(double dur, F0 f0, VW vw, AMP amp, double breath, double jitter = 0.004, const double* gains = nullptr) {
        static const double g0[] = { 1.0, 0.5, 0.25, 0.12 }; const double* g = gains ? gains : g0;
        std::vector<double> s(at(dur)); Reso r[4]; double ph = 0, prev = 0, jw = 0, pk = 1e-9;
        for (size_t i = 0; i < s.size(); ++i) { double t = i / sr;
            if (i % 32 == 0) { Vowel v = vw(t); for (int k = 0; k < 4; ++k) r[k].set(v.f[k] * (1 + 0.04 * p.tone - 0.02), v.bw[k], sr); }
            jw = 0.9995 * jw + 0.0005 * noise() * 30; double f = std::max(20.0, f0(t) * (1 + jitter * jw));
            ph += f / sr; if (ph >= 1) ph -= 1;
            const double ro = 0.6 * openQ;                 // Rosenberg glottal pulse; openQ < 1 = longer closed phase
            double gl = ph < ro ? 0.5 * (1 - std::cos(M_PI * ph / ro)) : ph < openQ ? std::cos(0.5 * M_PI * (ph - ro) / (openQ - ro)) : 0.0;
            double d = (gl - prev) * sr / (3 * f); prev = gl;
            double src = d + breath * noise(), y = 0; for (int k = 0; k < 4; ++k) y += g[k] * r[k](src);
            s[i] = y * amp(t); pk = std::max(pk, std::fabs(s[i])); }
        for (auto& v : s) v /= pk; fade(s, at(0.003), at(0.01)); return s; }
    double vib(double t, double depth, double rate, double phase, double delayIn = 0.3) const {   // singer vibrato that comes in late
        return 1 + depth * std::min(1.0, t / delayIn) * std::sin(2 * M_PI * rate * t + phase); }
    static double swell(double x, double a, double r) { return std::min(1.0, x / std::max(1e-6, a)) * std::min(1.0, (1 - x) / std::max(1e-6, r)); }
    void monoSafe() { for (size_t i = 0; i < N; ++i) { double l = L[i], r = R[i]; L[i] = 0.75 * l + 0.25 * r; R[i] = 0.75 * r + 0.25 * l; } }   // wide, but holds up in mono
    void stereoInit() { L.assign(N, 0.0); R.assign(N, 0.0); stereoDone = true; }

    void voxChoir(bool progression) {     // open "aah/ooh" choir on the scale chord; progression = i -> bII (Phrygian move) -> i
        stereoInit(); double T = total(); int V = 4 + (int)(3 * ps());
        static const int degs[] = { 0, 2, 4, 7, 0, 4, 2 }; static const int octs[] = { 2, 2, 2, 2, 3, 3, 3 };
        int va = rnd() < 0.5 ? VA : VO, vb = va == VA ? VO : VA;
        for (int v = 0; v < V; ++v) { double det = std::pow(2.0, (rnd() - 0.5) * 16 / 1200), rate = 4.6 + 0.8 * rnd(), phs = rnd() * 6, pan = 0.12 + 0.76 * (v % 4) / 3.0;
            double fa = note(degs[v], octs[v]) * det, fb = note(degs[v] + 1, octs[v]) * det;     // bII chord = every voice one scale step up
            auto f0 = [&](double t) { double x = t / T, w = 0;
                if (progression) { double seg = x * 3; w = (seg > 1 && seg < 2) ? std::min(1.0, (seg - 1) * 12) * std::min(1.0, (2 - seg) * 12) : 0; }
                return (fa * (1 - w) + fb * w) * vib(t, 0.006 + 0.008 * ps(), rate, phs, 0.8); };
            double mo = 1 + 2 * ps();
            auto vw = [&](double t) { return mixV(v % 2 ? va : vb, v % 2 ? vb : va, 0.5 - 0.5 * std::cos(2 * M_PI * mo * t / T)); };
            auto a = [&](double t) { return swell(t / T, 0.2, 0.3); };
            panAdd(sing(T, f0, vw, a, 0.08), 0, pan, 1.0 / V); }
        reverbAmt = 0.45; delayFb = 0.05;
    }
    void voxDark(bool cluster) {         // low "uu/oo" voices; cluster = with a minor-second rub
        stereoInit(); double T = total(); int V = cluster ? 5 : 4;
        static const int dc[] = { 0, 1, 4, 0, 0 }, dn[] = { 0, 0, 4, 7 };
        for (int v = 0; v < V; ++v) { int d = cluster ? dc[v] : dn[v]; int o = (v == V - 1 && cluster) ? 1 : 2;
            double f = note(d, o) * std::pow(2.0, (rnd() - 0.5) * 12 / 1200), rate = 3.6 + 0.8 * rnd(), phs = rnd() * 6, pan = 0.2 + 0.6 * rnd();
            std::vector<int> seq = cluster ? std::vector<int>{ VU, VU, VO, VU } : std::vector<int>{ VU, VO, VU, VA, VU };
            auto f0 = [&](double t) { return f * vib(t, 0.004 + 0.006 * ps(), rate, phs, 1.0) * (1 + 0.01 * ps() * std::sin(2 * M_PI * t / (T * 0.7) + phs)); };
            auto vw = [&](double t) { return path(seq, t / T); };
            auto a = [&](double t) { return swell(t / T, 0.3, 0.3); };
            panAdd(sing(T, f0, vw, a, 0.05, 0.003), 0, pan, 1.0 / V); }
        reverbAmt = 0.55; delayFb = 0.05;
    }
    // a sung syllable with a consonant onset: 'h' (breathy), 'y' (glide from "i"), 'm' (hum into the vowel)
    std::vector<double> syllable(double dur, double f, char cons, int vw, double accent) {
        double rate = 4.8 + 0.8 * rnd(), phs = rnd() * 6;
        auto f0 = [&](double t) { return f * (1 - 0.03 * std::exp(-t * 14)) * vib(t, 0.012, rate, phs, 0.35); };
        auto vf = [&](double t) { double x = t / std::max(0.05, dur * 0.35);
            if (cons == 'm') return path({ VU, VU, vw }, x); if (cons == 'y') return path({ VI, vw, vw }, x); return vowel(vw); };
        auto a = [&](double t) { double x = t / dur; double e = std::min(1.0, t / 0.015) * std::min(1.0, (1 - x) / 0.45);
            if (cons == 'm') e *= 0.55 + 0.45 * std::clamp((t - 0.12) / 0.05, 0.0, 1.0); return e * accent; };
        auto s = sing(dur, f0, vf, a, 0.12);
        if (cons == 'h') { Reso r[4]; Vowel v = vowel(vw); for (int k = 0; k < 4; ++k) r[k].set(v.f[k], v.bw[k] * 2, sr); double pk = 1e-9;
            std::vector<double> h(s.size()); for (size_t i = 0; i < h.size(); ++i) { double t = i / sr, n = noise(), y = 0; for (int k = 0; k < 4; ++k) y += r[k](n) / (1 + k); h[i] = y * std::exp(-t * 18); pk = std::max(pk, std::fabs(h[i])); }
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; s[i] = s[i] * std::clamp((t - 0.04) / 0.04, 0.0, 1.0) + 0.35 * accent * h[i] / pk; } }
        return s; }
    // a group of singers (some an octave down), each a little off in time and pitch, singing a pattern of (degree, cons, vowel, beats)
    struct Syl { int deg; char cons; int vw; double beats; bool rest; };
    void group(const std::vector<Syl>& pat, int octave, int V, double gain, double panLo, double panHi, bool lowDoubles) {
        double len = 0; for (auto& q : pat) len += q.beats * beat;
        for (int v = 0; v < V; ++v) { double det = std::pow(2.0, (rnd() - 0.5) * 24 / 1200), off = rnd() * 0.025, pan = panLo + (panHi - panLo) * (V > 1 ? (double)v / (V - 1) : 0.5);
            int o = octave - ((lowDoubles && v % 3 == 0) ? 1 : 0);
            for (double start = 0; start < total() - 0.05; start += len) { double pos = start; int k = 0;
                for (auto& q : pat) { double d = q.beats * beat * 0.92;
                    if (!q.rest && pos < total()) panAdd(syllable(std::min(d, total() - pos), note(q.deg, o) * det, q.cons, q.vw, k % 4 == 0 ? 1.0 : 0.78), pos + off, pan, gain / V);
                    pos += q.beats * beat; ++k; } } }
    }
    std::vector<Syl> chantPattern() {     // a 1-bar call in the scale; psych adds 8th-note syllables
        static const int dg[] = { 0, 0, 1, 0, 2, 1, 0, -1 }; static const char cs[] = { 'h', 'y' }; static const int vw[] = { VO, VA, VE };
        std::vector<Syl> pat; double b = 0;
        while (b < 3.99) { double len = (prnd() < 0.5 * ps() && b < 3.5) ? 0.5 : 1.0; if (b + len > 4) len = 4 - b;
            pat.push_back({ dg[prndi(0, 7)], cs[pat.size() % 2], vw[prndi(0, 2)], len, false }); b += len; }
        pat.back().beats = 4 - (b - pat.back().beats);   // keep the bar exact
        return pat; }
    void tribeChant() { stereoInit(); auto pat = chantPattern(); group(pat, 2, 4 + (int)(2 * ps()), 1.0, 0.1, 0.9, true);
        reverbAmt = 0.3; delayFb = 0.25; }
    void monkOm() { stereoInit(); std::vector<Syl> pat = { { 0, 'm', VO, 4, false }, { 0, 'h', VU, 4, false }, { ps() > 0.5 ? -1 : 0, 'm', VO, 4, false }, { 0, 'h', VU, 4, false } };
        group(pat, 1, 5, 1.0, 0.15, 0.85, false); reverbAmt = 0.5; delayFb = 0.05; }
    void callResponse() {               // a high lead calls, the low tribe answers (half a bar each)
        stereoInit(); int lead[3] = { rndi(3, 5), rndi(2, 4), rndi(1, 3) };
        std::vector<Syl> call = { { lead[0], 'h', VE, 0.5, false }, { lead[1], 'y', VA, 0.5, false }, { lead[2], 'h', VO, 1, false }, { 0, 'h', VA, 2, true } };
        std::vector<Syl> resp = { { 0, 'h', VA, 2, true }, { 0, 'h', VO, 0.5, false }, { 0, 'y', VA, 0.5, false }, { -1, 'h', VO, 1, false } };
        group(call, 3, 2, 0.9, 0.35, 0.65, false); group(resp, 2, 4 + (int)(2 * ps()), 1.0, 0.1, 0.9, true);
        reverbAmt = 0.3; delayFb = 0.25; }
    // overtone (throat) singing: a low drone with one very narrow formant that picks out single harmonics
    std::vector<double> overtone(double f, std::function<double(double)> harm, double phs) {
        static const double g[] = { 0.4, 2.5, 0.35, 0.08 }; double T = total();   // focus 1-2.2 kHz at ~20 Hz bandwidth + a second focus near 3 kHz
        auto f0 = [&](double t) { return f * (1 + 0.003 * std::sin(2 * M_PI * 0.3 * t + phs)); };
        auto vw = [&](double t) { Vowel v; double h = f * harm(t); double fs[4] = { 500, h, 3000 + 150 * std::sin(0.3 * t + phs), 3900 }, bws[4] = { 150, 20, 70, 250 };
            for (int k = 0; k < 4; ++k) { v.f[k] = fs[k]; v.bw[k] = bws[k]; } return v; };
        auto a = [&](double t) { return swell(t / T, 0.12, 0.2); };
        double oq = openQ; openQ = 0.7;                  // longer closed phase = brighter source (Levin & Edgerton)
        auto out = sing(T, f0, vw, a, 0.02, 0.002, g); openQ = oq; return out; }
    void overtoneDrone() { stereoInit(); double f = note(0, ps() > 0.6 ? 1 : 2) * (ps() > 0.6 ? 2 : 1), cyc = bar * (ps() > 0.5 ? 1 : 2);
        double base = note(0, 2); int lo = 11 + rndi(0, 3), span = 4 + (int)(5 * ps()); f = base;   // whistle lands at ~1-2 kHz
        auto s = overtone(f, [&](double t) { return lo + span * (0.5 - 0.5 * std::cos(2 * M_PI * t / cyc)); }, 0);
        panAdd(s, 0, 0.5, 1.0); reverbAmt = 0.35; delayFb = 0.1; }
    void overtoneMelody() { stereoInit(); static const int hs[] = { 12, 15, 16, 18, 20 }; std::vector<int> seq(8); for (auto& h : seq) h = hs[rndi(0, 4)];
        double step = beat * (ps() > 0.6 ? 1 : 2), f = note(0, 2);
        auto hm = [&](double off) { return [=](double t) { return (double)seq[(int)((t + off) / step) % 8]; }; };   // one harmonic per step
        panAdd(overtone(f, hm(0), 0), 0, 0.2, 0.7); panAdd(overtone(f * 1.004, hm(beat), 2), 0, 0.8, 0.7);
        reverbAmt = 0.4; delayFb = 0.15; }
    void reverseGhost() {               // a choir chord with a long tail, played backwards: swells up into the next downbeat
        stereoInit(); double T = total(); int degs[4] = { 0, 2, 4, 7 };
        for (int v = 0; v < 4; ++v) { double f = note(degs[v], v < 3 ? 3 : 4) * std::pow(2.0, (rnd() - 0.5) * 16 / 1200), rate = 5 + rnd(), phs = rnd() * 6;
            auto f0 = [&](double t) { return f * vib(t, 0.008, rate, phs, 0.1); };
            auto vw = [&](double t) { return path({ VA, VO, VU }, t / T); };
            auto a = [&](double t) { return std::exp(-t / (T * 0.25)); };
            std::vector<double> s = sing(T, f0, vw, a, 0.06);
            reverb(s, 0.75, 1.4 + 0.4 * ps()); std::reverse(s.begin(), s.end());
            for (size_t i = 0; i < s.size(); ++i) { double x = (double)i / s.size(); s[i] *= x * x; }
            panAdd(s, 0, 0.15 + 0.7 * v / 3.0, 0.25); }
        reverbAmt = 0.05; delayFb = 0.0; }


    // ================= v2.0 families (canon research: zaps, Goa sync sweeps, squelch, S&H, vowel talk, growl FX, delay throws) =================
    static double softClip(double x) { return std::tanh(x); }
    // one zap: sine with an exponential pitch dive + a tiny noise click, hard-ish clipped (canon: 3 kHz -> 80 Hz in 30-120 ms)
    std::vector<double> zap(double fStart, double fEnd, double dur, double click, double drive) {
        std::vector<double> s(at(dur)); double ph = 0, tau = dur / 4.5; Biquad hp = Biquad::hp(std::min(sr * 0.4, 3000.0), sr);
        for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, f = fEnd + (fStart - fEnd) * std::exp(-t / tau); ph += 2 * M_PI * f / sr;
            double e = std::exp(-t / (dur * 0.45)), c = click * hp(noise()) * std::exp(-t / 0.004);
            s[i] = softClip(drive * (std::sin(ph) * e + c)) / softClip(drive); }
        fade(s, at(0.0005), at(0.006)); return s; }
    void zapShot() {
        double f0 = note(rndi(9, 13), 6) * (1.2 + 0.6 * rnd()), f1 = note(0, 2) * (0.8 + 0.4 * rnd()), d = 0.06 + 0.07 * rnd();
        add(mono, 0, zap(f0, f1, d, 0.35, 1.5 + 2.5 * ps()));
        if (ps() > 0.45) add(mono, at(s16 * (rnd() < 0.5 ? 3 : 2)), zap(f0 * 1.5, f1 * 2, d * 0.7, 0.25, 2.0), 0.6);
        delayFb = 0.35 + 0.3 * ps(); reverbAmt = 0.15;
    }
    std::vector<double> zapSnareHit(double fz, double gain) {
        double d = 0.22; std::vector<double> s(at(d)); auto z = zap(fz, 180 * om_(), 0.05, 0.2, 2.0);
        SVF body, air; for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, n = noise();
            s[i] = (i < z.size() ? 0.8 * z[i] : 0) + 0.7 * body.band(n, 210 * om_(), 1.4, sr) * std::exp(-t / 0.07) + 0.35 * air.band(n, std::min(sr * 0.4, 6500.0), 1.0, sr) * std::exp(-t / 0.05); }
        for (auto& v : s) v = softClip(1.6 * v) * gain; fade(s, at(0.0005), at(0.01)); return s; }
    void zapSnare() {
        add(mono, 0, zapSnareHit(note(rndi(7, 11), 5) * 1.6, 1.0));
        if (ps() > 0.5) add(mono, at(beat * (rnd() < 0.5 ? 0.75 : 1.5)), zapSnareHit(note(rndi(7, 11), 5) * 2, 0.55));
        delayFb = 0.2 + 0.2 * ps(); reverbAmt = 0.3;
    }
    void zapRoll() {                    // a fill that speeds up 1/8 -> 1/16 -> 1/32, rising in pitch and level, landing on the end (= the downbeat)
        double T = total(), t = 0; double base = note(rndi(5, 9), 5) * 1.5;
        while (t < T - 0.02) { double x = t / T, stepLen = x < 0.5 ? beat / 2 : x < 0.8 ? beat / 4 : beat / 8;
            double f = base * std::pow(2.0, (1.0 + ps()) * x * x), g = 0.25 + 0.75 * std::pow(x, 1.3);
            auto h = zapSnareHit(f, g); if (t + h.size() / sr > T) h.resize((size_t) ((T - t) * sr)); fade(h, 0, at(0.004));
            add(mono, at(t), h); t += stepLen; }
        delayFb = 0.05; reverbAmt = 0.15;
    }
    void zapRhythm() {                  // a 1-bar zap groove for the kick + bass moments
        std::vector<int> pat(16); for (int k = 0; k < 16; ++k) pat[(size_t) k] = (k % 4 == 2 || prnd() < 0.18 + 0.3 * ps()) ? 1 : 0;
        std::vector<double> tune(16); for (auto& f : tune) f = note(rndi(4, 11), 5) * (1 + rnd());
        for (int k = 0; k < p.lengthBars * 16; ++k) { if (!pat[(size_t) (k % 16)]) continue;
            add(mono, at(k * s16), zap(tune[(size_t) (k % 16)], note(0, 3), 0.04 + 0.04 * rnd(), 0.2, 2.5), k % 4 == 2 ? 1.0 : 0.7); }
        delayFb = 0.3 + 0.2 * ps(); reverbAmt = 0.1;
    }
    void goaSyncSweep() {               // the classic Goa sound: hard-synced saw whose slave sweeps up and down, driven into a resonant band-pass
        // v2.0.1: sweep ceiling lowered (max ~+26 st), 4x oversampled sync oscillator, band-pass peak <= 2.3 kHz and a tracking low-pass:
        // the peak of the sweep was 80% energy in 2.5-8 kHz ("harsh at the top", Yaniv). Target < 35%.
        double pm = 0, psl = 0; SVF bpL, bpR, lpL, lpR; int steps = std::max(1, p.lengthBars * 2); std::vector<int> mot(4); for (auto& m : mot) m = prndi(0, 5);
        double cyc = bar * (ps() > 0.5 ? 1.0 : 2.0), semis = 16 + 10 * ps(); const int OS = 4; Biquad aa1 = Biquad::lp(sr * 0.45, sr * OS), aa2 = Biquad::lp(sr * 0.45, sr * OS);
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double) i / N; int st = std::min(steps - 1, (int) (t / (bar / 2)));
            double fm = note(mot[(size_t) (st % 4)], 3), sw = 0.5 - 0.5 * std::cos(2 * M_PI * t / cyc), ratio = std::pow(2.0, semis * sw / 12);
            double x = 0;
            for (int o = 0; o < OS; ++o) { double dm = fm / (sr * OS); pm += dm; if (pm >= 1) { pm -= 1; psl = pm * ratio; }   // hard sync: reset the slave every master cycle
                psl += dm * ratio; psl -= std::floor(psl); x = aa2(aa1(2 * psl - 1)); }                       // decimate after a steep low-pass
            x = std::tanh(1.6 * (x + 0.2)) - std::tanh(1.6 * 0.2);                                               // gentler asymmetric drive
            double fc = 450 + 1850 * sw, q = 1.4 + 2.5 * ps(), top = 1700 + 2000 * sw;
            double l = lpL.low(bpL.band(x, fc, q, sr) + 0.25 * x, top, 0.7, sr), r = lpR.low(bpR.band(x, fc * 1.05, q, sr) + 0.25 * x, top, 0.7, sr);
            double e = std::pow(std::sin(M_PI * pos), 0.4); L[i] = l * e; R[i] = r * e; }
        stereoDone = true; delayFb = 0.3 + 0.2 * ps(); reverbAmt = 0.15;
    }
    void distortedSquelch() {           // saw -> 4-pole HP (low res) -> heavy drive; cutoff jumps every 1/16 (S&H): "every cutoff spot sweet"
        SVF h1, h2; double ph = 0; std::vector<double> cut(16), on(16); std::vector<int> deg(16);
        for (int k = 0; k < 16; ++k) { cut[(size_t) k] = 200 * std::pow(12.0, prnd()); on[(size_t) k] = prnd() < 0.55 + 0.35 * ps(); deg[(size_t) k] = prnd() < 0.7 ? 0 : prndi(1, 5); }
        double drive = 4 + 8 * ps(); Biquad lp = Biquad::lp(7000, sr), sm = Biquad::lp(60, sr);
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int k = (int) (t / s16) % 16; double ts = std::fmod(t, s16);
            double f = note(deg[(size_t) k], 3), fc = sm(cut[(size_t) k]);
            double x = blepSaw(ph, f, sr); double hp1 = x - h1.low(x, fc, 0.7, sr); double hp2 = hp1 - h2.low(hp1, fc, 0.9, sr);
            double g = on[(size_t) k] ? std::min(1.0, ts / 0.002) * std::exp(-ts / (0.06 + 0.08 * ps())) : 0.0;
            mono[i] = lp(std::tanh(drive * hp2) * g); }
        delayFb = 0.25 + 0.2 * ps(); reverbAmt = 0.1;
    }
    void shCrawler() {                  // sample & hold on pitch, quantised to the scale with octave jumps, short glide, resonant LP following
        double rate = ps() > 0.6 ? s16 / 2 : s16, ph = 0, f = note(0, 4), target = f, glide = std::exp(-1 / ((0.005 + 0.02 * rnd()) * sr)); SVF lpL, lpR;
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double) i / N;
            if (i % std::max<size_t>(1, at(rate)) == 0) target = note(prndi(0, 6), 4 + (prnd() < 0.25 + 0.2 * ps() ? 1 : 0));
            f = target + (f - target) * glide; ph += f / sr; ph -= std::floor(ph);
            double tri = ph < 0.5 ? 4 * ph - 1 : 3 - 4 * ph, x = 0.7 * tri + 0.3 * std::sin(2 * M_PI * ph * 2);
            double e = std::pow(std::sin(M_PI * pos), 0.3), side = (int) (t / rate) % 2 ? 0.25 : 0.75;
            double y = lpL.low(x, f * 3, 2 + 3 * ps(), sr), z = lpR.low(x, f * 3.3, 2 + 3 * ps(), sr);
            L[i] = y * e * std::cos(side * M_PI / 2) * 1.4; R[i] = z * e * std::sin(side * M_PI / 2) * 1.4; }
        stereoDone = true; delayFb = 0.35 + 0.2 * ps(); reverbAmt = 0.1;
    }
    void vowelTalker() {                // a bright saw through the 4-formant vowel bank, morphing a-e-i-o-u on 1/8 or 1/16 steps: musical "yoi-yoi", not a robot
        Reso r[4]; double ph = 0, f = note(0, 3), sub = ps() > 0.55 ? s16 : s16 * 2; std::vector<int> seq(8); for (auto& v : seq) v = prndi(0, 4);
        std::vector<int> deg(4); for (auto& d : deg) d = prndi(0, 4); double bwScale = 1.0 - 0.5 * ps();
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double) i / N; int k = (int) (t / sub);
            double fx = std::fmod(t, sub) / sub, target = note(deg[(size_t) ((int) (t / beat) % 4)], 3); f += (target - f) * 0.0015;
            if (i % 32 == 0) { Vowel v = mixV(seq[(size_t) (k % 8)], seq[(size_t) ((k + 1) % 8)], std::pow(fx, 2.5));
                for (int q = 0; q < 4; ++q) r[q].set(v.f[q], v.bw[q] * bwScale, sr); }
            double x = blepSaw(ph, f * (1 + 0.006 * std::sin(2 * M_PI * 5.5 * t)), sr), y = 0; static const double gg[] = { 1.0, 0.7, 0.35, 0.2 };
            for (int q = 0; q < 4; ++q) y += gg[q] * r[q](x);
            mono[i] = std::tanh(3 * y) * std::pow(std::sin(M_PI * pos), 0.3); }
        delayFb = 0.25 + 0.2 * ps(); reverbAmt = 0.15;
    }
    void psyGrowlFX() {                 // 2-op FM, index swept by a synced LFO, through moving formants; HP keeps it off the bass
        // v2.0.1: was "shouting, not clean" (Yaniv): drive 2.5 -> 1.2, formant bandwidths x2 and lower F2 range, clean FM body mixed in,
        // softer gate edges (8 ms in / 25% out), low-pass 4.5 kHz.
        double pc = 0, pmod = 0, f = note(0, 3), rate = ps() > 0.6 ? s16 * 2 : beat; Reso r1, r2; Biquad hp = Biquad::hp(150, sr), lp = Biquad::lp(4500, sr), gs = Biquad::lp(120, sr);
        std::vector<int> gate(16); for (auto& g : gate) g = prnd() < 0.6 + 0.3 * ps();
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int k = (int) (t / s16) % 16; double ts = std::fmod(t, s16);
            double lfo = 0.5 - 0.5 * std::cos(2 * M_PI * t / rate), idx = 0.4 + (1.8 + 2.7 * ps()) * lfo;
            pmod += 2 * M_PI * f * 2 / sr; pc += 2 * M_PI * f / sr; double x = std::sin(pc + idx * std::sin(pmod));
            if (i % 32 == 0) { r1.set(280 + 420 * lfo, 180, sr); r2.set(750 + 750 * lfo, 260, sr); }
            double y = lp(hp(std::tanh(1.2 * (0.8 * r1(x) + 0.45 * r2(x) + 0.45 * x)) / std::tanh(1.2)));
            double g = gate[(size_t) k] ? std::min(1.0, ts / 0.008) * (ts < s16 * 0.75 ? 1.0 : std::max(0.0, 1 - (ts - s16 * 0.75) / (s16 * 0.25))) : 0.0;
            mono[i] = y * gs(g); }
        delayFb = 0.2 + 0.2 * ps(); reverbAmt = 0.12;
    }
    void delayThrow() {                 // one hit thrown into a tempo delay whose feedback climbs toward self-oscillation, with wow and HP/LP in the loop
        std::vector<double> src(at(0.25)); double ph = 0, f = note(rndi(0, 6), 4); int kind = rndi(0, 2); if (p.soundSeed && kind == 2) kind = 0;   // NEW SOUND: the saw source screams in the self-oscillating loop
        for (size_t i = 0; i < src.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f * (kind == 1 ? 1 + 2 * std::exp(-t / 0.02) : 1) / sr;
            src[i] = (kind == 0 ? std::sin(ph + 2 * std::sin(ph * 3.5) * std::exp(-t / 0.05)) : kind == 1 ? std::sin(ph) : blepSaw(ph, f, sr) * 0.6) * std::exp(-t / 0.07); }
        fade(src, at(0.001), at(0.02));
        size_t D = at(beat * (rnd() < 0.5 ? 0.75 : 0.5)); std::vector<double> dl(D * 2 + 8, 0.0), dr(D * 2 + 8, 0.0); size_t w = 0;
        Biquad hpL = Biquad::hp(300, sr), hpR = Biquad::hp(300, sr), lpL = Biquad::lp(4500, sr), lpR = Biquad::lp(4500, sr); double fbMax = 1.05 + 0.15 * ps();   // tanh in the loop keeps self-oscillation bounded
        for (size_t i = 0; i < N; ++i) { double t = i / sr, pos = (double) i / N, x = i < src.size() ? src[i] : 0;
            double wow = 1 + 0.004 * std::sin(2 * M_PI * 0.7 * t), rd = (double) D * wow; double rp = (double) w - rd; while (rp < 0) rp += (double) dl.size();
            size_t a0 = (size_t) rp % dl.size(), a1 = (a0 + 1) % dl.size(); double fr = rp - std::floor(rp);
            double ol = dl[a0] * (1 - fr) + dl[a1] * fr, orr = dr[a0] * (1 - fr) + dr[a1] * fr, fb = 0.75 + (fbMax - 0.75) * pos;
            dl[w] = x + std::tanh(lpR(hpR(orr)) * fb); dr[w] = std::tanh(lpL(hpL(ol)) * fb); w = (w + 1) % dl.size();
            L[i] = 0.6 * x + ol; R[i] = 0.6 * x + orr; }
        stereoDone = true; delayFb = 0.0; reverbAmt = 0.15;
    }
    void ringCrystals() {               // two sines drifting down independently, ring-modulated, sparse, into a big space
        int n = howMany(1.5, 2.5);
        for (int c = 0; c < n; ++c) { double d = 0.4 + 0.8 * rnd(), t0 = startIn(d), fa = note(rndi(0, 9), 5), fb = note(rndi(0, 9), 5) * 1.5, da = 1 + 2 * rnd(), db = 1 + 2 * rnd();
            std::vector<double> s(at(d)); double pa = 0, pb = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = t / d; pa += 2 * M_PI * fa * std::pow(2.0, -da * x / 12) / sr; pb += 2 * M_PI * fb * std::pow(2.0, -db * x / 12) / sr;
                s[i] = std::sin(pa) * std::sin(pb) * std::exp(-t / (d * 0.35)) * std::min(1.0, t / 0.002); }
            fade(s, 0, at(0.01)); panAdd(s, t0, rnd(), 0.6); }
        stereoDone = true; delayFb = 0.35; reverbAmt = 0.5;
    }
    void reverseTonalHit() {            // a pluck, bell or choir stab with a long reverb, reversed: swells into the downbeat at the end
        stereoInit(); double T = total(); int kind = rndi(0, 2); double f = note(rndi(0, 4), 4) * (ps() > 0.7 ? 0.5 : 1.0);
        for (int ch = 0; ch < 2; ++ch) { std::vector<double> s(N, 0.0); double ph = 0, ph2 = 0; SVF lp;
            for (size_t i = 0; i < std::min(N, at(1.2)); ++i) { double t = i / sr, e = std::exp(-t / 0.25), x;
                if (kind == 0) { x = lp.low(blepSaw(ph, f * (ch ? 1.003 : 0.997), sr), 300 + 6000 * std::exp(-t / 0.08), 2, sr); }
                else if (kind == 1) { ph += 2 * M_PI * f / sr; ph2 += 2 * M_PI * f * 3.5 / sr; x = std::sin(ph + 2.5 * std::exp(-t / 0.15) * std::sin(ph2)); }
                else { x = 0; for (int v = 0; v < 3; ++v) { static const double iv[] = { 1, 1.189, 1.498 }; x += std::sin(2 * M_PI * f * iv[v] * t * (1 + 0.003 * v)) + 0.3 * std::sin(4 * M_PI * f * iv[v] * t); } x *= 0.35; }
                s[i] = x * e; }
            reverb(s, 0.8, 1.4 + 0.3 * ch); std::reverse(s.begin(), s.end());
            for (size_t i = 0; i < N; ++i) { double x = (double) i / N; s[i] *= x * x; (ch ? R : L)[i] += s[i]; } }
        (void) T; delayFb = 0.0; reverbAmt = 0.05;
    }
    void overtoneRiser() {              // overtone singing whose whistle climbs harmonic 8 -> 24 over the length (riser)
        stereoInit(); double f = note(0, 2), T = total();
        auto s = overtone(f, [&](double t) { double x = t / T; return 8 + 16 * std::pow(x, 1.4); }, 0);
        for (size_t i = 0; i < s.size(); ++i) { double x = (double) i / s.size(); s[i] *= 0.2 + 0.8 * x * x; }
        panAdd(s, 0, 0.5, 1.0); reverbAmt = 0.35; delayFb = 0.1; }
    void gatedChoir() {                 // the open choir through an accented 1/16 trance gate (2-5 ms smooth edges)
        voxChoir(false); std::vector<int> g(16); for (int k = 0; k < 16; ++k) g[(size_t) k] = k % 4 == 0 || prnd() < 0.45 + 0.35 * ps();
        double sm = 0, k1 = std::exp(-1 / (0.003 * sr));
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int k = (int) (t / s16) % 16; double ts = std::fmod(t, s16);
            double target = g[(size_t) k] && ts < s16 * 0.7 ? (k % 4 == 0 ? 1.0 : 0.75) : 0.0; sm = target + (sm - target) * k1; L[i] *= sm; R[i] *= sm; }
        delayFb = 0.25; }


    // ================= v2.2 FIELD families: Yaniv's recordings, always processed (never raw) =================
    // play a registered recording at 'rate' (1 = original pitch & speed), from..to seconds of the recording, optionally reversed
    std::vector<double> smp(int id, double rate, double from = 0, double len = 1e9, bool rev = false) {
        const auto& sd = sampleSlot(id); const double ssr = sampleInfo(id).sr;
        if (!sd.d || sd.n < 8) return std::vector<double>(at(0.05), 0.0);
        double a = std::clamp(from * ssr, 0.0, (double) sd.n - 4), b = std::min((double) sd.n - 3, a + len * ssr), step = rate * ssr / sr;
        size_t n = (size_t) std::max(4.0, (b - a) / step); std::vector<double> s(n);
        for (size_t i = 0; i < n; ++i) { double q = rev ? b - i * step : a + i * step; long k = (long) q; double t = q - k;
            auto at_ = [&](long j) { return sd.d[std::clamp(j, 0L, (long) sd.n - 1)] / 32768.0; };
            double y0 = at_(k - 1), y1 = at_(k), y2 = at_(k + 1), y3 = at_(k + 2);   // Catmull-Rom
            s[i] = y1 + 0.5 * t * (y2 - y0 + t * (2 * y0 - 5 * y1 + 4 * y2 - y3 + t * (3 * (y1 - y2) + y3 - y0))); }
        fade(s, at(0.004), at(0.012)); return s; }
    double smpLen(int id) const { return sampleSlot(id).n / sampleInfo(id).sr; }
    // pitched recordings land on a note of the scale (nearest octave of the measured pitch); unpitched ones follow OCTAVE
    double keyRate(int id, int deg) { double f0 = sampleInfo(id).f0; if (f0 <= 0) return om_();
        double best = 1, bd = 1e9; for (int o = 1; o <= 7; ++o) { double f = note(deg, o) / om_(), d = std::fabs(std::log2(f / f0)); if (d < bd) { bd = d; best = f / f0; } } return best * om_(); }
    // tile a bed recording over the whole length with long crossfades; L and R read different places (wide, alive)
    void bed(int id, double rate, double sweepLo, double sweepHi) {
        stereoInit(); double sl = smpLen(id) / rate, xf = std::min(1.5, sl * 0.2);
        for (int ch = 0; ch < 2; ++ch) { std::vector<double> out(N, 0.0); double t = -rnd() * sl * 0.5 - ch * sl * 0.31;
            while (t < total()) { auto s = smp(id, rate); size_t fx = at(xf); for (size_t i = 0; i < std::min(fx, s.size()); ++i) { double w = (double) i / fx; s[i] *= std::sin(0.5 * M_PI * w); s[s.size() - 1 - i] *= std::cos(0.5 * M_PI * (1 - w)) ; }
                long st = (long) (t * sr); for (size_t i = 0; i < s.size(); ++i) { long j = st + (long) i; if (j >= 0 && j < (long) N) out[(size_t) j] += s[i]; }
                t += sl - xf; }
            SVF f; double ph = rnd() * 6;
            for (size_t i = 0; i < N; ++i) { double x = (double) i / N, fc = sweepLo * std::pow(sweepHi / sweepLo, 0.5 + 0.5 * std::sin(2 * M_PI * x * (1 + ps()) + ph));
                out[i] = f.low(out[i], std::min(fc, sr * 0.45), 0.8 + 1.2 * ps(), sr); }
            (ch ? R : L) = out; }
        for (size_t i = 0; i < N; ++i) { double l = L[i], r = R[i]; L[i] = 0.75 * l + 0.25 * r; R[i] = 0.75 * r + 0.25 * l; }   // wide but mono-safe
    }
    void calls(int id, int n, std::function<double()> rateFn, double revChance, double gain = 1.0) {   // scattered calls, panned
        stereoInit(); for (int k = 0; k < n; ++k) { auto s = smp(id, rateFn(), 0, 1e9, rnd() < revChance); double d = s.size() / sr;
            panAdd(s, startIn(std::min(d, total() * 0.9)), 0.15 + 0.7 * rnd(), gain); } }
    void stutter(int id, double from, double len, double rate, double step, double density) {           // 1/16-ish retriggered slices of a recording
        stereoInit(); std::vector<int> pat(16); for (auto& q : pat) q = prnd() < density; pat[0] = 1;
        double off = from; int steps = (int) (total() / step);
        for (int k = 0; k < steps; ++k) { if (!pat[(size_t) (k % 16)]) continue; if (k % 4 == 0) off = from + rnd() * std::max(0.0, smpLen(id) - from - len);
            auto s = smp(id, rate * std::pow(2.0, (rnd() < 0.3 * ps() ? 12 : 0) / 12.0), off, len); fade(s, at(0.002), at(std::min(0.02, len * 0.3)));
            panAdd(s, k * step, 0.5 + (k % 2 ? 0.25 : -0.25) * ps(), k % 4 == 0 ? 1.0 : 0.7); } }
    void grains(int id, double perSec, double gLen, double spread) {                                    // granular cloud
        stereoInit(); int n = (int) (total() * perSec * (0.6 + ps()));
        for (int k = 0; k < n; ++k) { double gl = gLen * (0.5 + rnd()), from = rnd() * std::max(0.0, smpLen(id) - gl), r = om_() * std::pow(2.0, (rnd() - 0.5) * spread / 6);
            auto s = smp(id, r, from, gl, rnd() < 0.25 * ps()); size_t h = s.size(); for (size_t i = 0; i < h; ++i) s[i] *= std::sin(M_PI * i / h);
            panAdd(s, rnd() * std::max(0.0, total() - s.size() / sr), rnd(), 0.5); } }

    void fldWolfHowl() { int n = howMany(0.4, 0.4); calls(SmpWolfHowl, n, [&] { return keyRate(SmpWolfHowl, rnd() < 0.6 ? 0 : 4) * (ps() > 0.7 && rnd() < 0.5 ? 0.5 : 1.0); }, 0.15 * ps()); reverbAmt = 0.45; delayFb = 0.3; }
    void fldWolfPack() { stereoInit(); double r = keyRate(SmpWolves, 0); for (int c = 0; c < 2; ++c) { auto s = smp(SmpWolves, r * (c ? 1.0 + 0.004 * (1 + 4 * ps()) : 1.0)); panAdd(s, rnd() * std::max(0.0, total() - s.size() / sr), c ? 0.8 : 0.2, 0.7); }
        reverbAmt = 0.5; delayFb = 0.25; }
    void fldRaven() { calls(SmpRaven, howMany(1.0, 1.0), [&] { return om_() * (rnd() < 0.5 ? 1.0 : 0.94 - 0.15 * ps()); }, 0.2 * ps()); reverbAmt = 0.35; delayFb = 0.35; }
    void fldLoonSpirit() { calls(SmpLoon, howMany(0.3, 0.3), [&] { return keyRate(SmpLoon, rndi(0, 4)); }, 0.1 * ps()); reverbAmt = 0.55; delayFb = 0.35; }
    void fldLoonLake() { stereoInit(); double r = keyRate(SmpLoons, 0); auto s = smp(SmpLoons, r); panAdd(s, 0, 0.35, 0.8); auto t = smp(SmpLoons, r * 1.5, 2.0); panAdd(t, total() * 0.4, 0.7, 0.4 * ps());
        reverbAmt = 0.5; delayFb = 0.3; }
    void fldMonkeyLaughs() { stutter(SmpMonkeyLaugh, 0.5, s16 * 0.9, om_(), s16, 0.45 + 0.35 * ps()); reverbAmt = 0.15; delayFb = 0.3; }
    void fldMonkeyTroop() { stereoInit(); int n = howMany(1.5, 2.0);
        for (int k = 0; k < n; ++k) { int id = rnd() < 0.6 ? SmpMonkeys : SmpGoofyLaugh; double len = 0.3 + 0.9 * rnd(), from = rnd() * std::max(0.0, smpLen(id) - len);
            auto s = smp(id, om_() * (0.85 + 0.4 * rnd()), from, len); fade(s, at(0.01), at(0.05)); panAdd(s, startIn(s.size() / sr), rnd(), 0.6); }
        reverbAmt = 0.3; delayFb = 0.2; }
    void fldInsectGrains() { grains(SmpInsect, 14, 0.07, 3 + 6 * ps()); reverbAmt = 0.3; delayFb = 0.2; }
    void fldLaughStutter() { stutter(SmpGoofyLaugh, 0.0, s16 * (ps() > 0.5 ? 0.45 : 0.9), om_(), ps() > 0.5 ? s16 / 2 : s16, 0.35 + 0.35 * ps()); reverbAmt = 0.12; delayFb = 0.3; }
    void fldHorrorBed(int id) { double r = om_() * (ps() > 0.65 ? 0.5 : 1.0); bed(id, r, 300, 9000); reverbAmt = 0.35; delayFb = 0.1;
        if (ps() > 0.4) { auto s = smp(id, r * 0.5, rnd() * 4, 4, true); for (size_t i = 0; i < s.size(); ++i) s[i] *= 0.35 * ps(); panAdd(s, startIn(s.size() / sr), rnd(), 1.0); } }
    void fldDoorKnocks() { stereoInit(); int hits = std::max(1, p.lengthBars);
        for (int k = 0; k < hits; ++k) { auto s = smp(SmpDoorKnock, om_() * (0.7 + 0.3 * rnd() - 0.2 * ps())); panAdd(s, k * bar + (rnd() < 0.5 ? beat * 2 : 0), 0.5, 1.0); }
        reverbAmt = 0.4; delayFb = 0.35; }
    void fldRavenNight() { calls(SmpRaven, howMany(0.5, 0.5), [&] { return om_() * (0.55 + 0.15 * rnd()); }, 0.4); reverbAmt = 0.6; delayFb = 0.4; }
    void fldRotorSync() { bed(SmpHelicopter, om_(), 200, 4000); double g = ps() > 0.5 ? s16 : s16 * 2;
        for (size_t i = 0; i < N; ++i) { double ph = std::fmod(i / sr, g) / g, e = 0.25 + 0.75 * std::pow(std::max(0.0, std::cos(M_PI * ph)), 2.0); L[i] *= e; R[i] *= e; }
        reverbAmt = 0.15; delayFb = 0.2; }
    void fldMotoDoppler() { stereoInit(); int n = std::max(1, p.lengthBars / 2); for (int k = 0; k < n; ++k) { auto s = smp(SmpMotorcycle, om_() * (1 - 0.25 * ps() * rnd()));
            std::vector<double> l(s.size()), r(s.size()); for (size_t i = 0; i < s.size(); ++i) { double x = (double) i / s.size(), pan = k % 2 ? 1 - x : x; l[i] = s[i] * std::cos(pan * M_PI / 2); r[i] = s[i] * std::sin(pan * M_PI / 2); }
            size_t st = at(std::min(k * bar * 2, std::max(0.0, total() - s.size() / sr))); add(L, st, l); add(R, st, r); }
        reverbAmt = 0.25; delayFb = 0.3; }
    void fldHeliRise() { stereoInit(); double T = total(); std::vector<double> s(N, 0.0); double pos = 0; const auto& sd = sampleSlot(SmpHelicopter); double ssr = sampleInfo(SmpHelicopter).sr;
        for (size_t i = 0; i < N && sd.d; ++i) { double x = (double) i / N, rate = om_() * (0.6 + (1.0 + 0.8 * ps()) * x * x); pos += rate * ssr / sr; if (pos >= sd.n - 2) pos = 0;
            s[i] = sd.d[(size_t) pos] / 32768.0 * (0.05 + 0.95 * x * x * x); }
        Biquad hp = Biquad::hp(150, sr); for (auto& v : s) v = hp(v); fade(s, at(0.01), at(0.01)); panAdd(s, 0, 0.5, 1.0); (void) T; reverbAmt = 0.1; delayFb = 0.1; }
    void fldDarkImpact() { auto s = smp(SmpDarkImpact, om_() * (1 - 0.2 * ps())); add(mono, 0, s);
        std::vector<double> sub(at(1.2)); double ph = 0; for (size_t i = 0; i < sub.size(); ++i) { double t = i / sr; ph += 2 * M_PI * note(0, 1) * 2 * (1 + 0.5 * std::exp(-t / 0.04)) / sr; sub[i] = std::sin(ph) * std::exp(-t / 0.35) * 0.6; }
        fade(sub, at(0.002), at(0.05)); add(mono, 0, sub); reverbAmt = 0.3; delayFb = 0.05; }
    void fldWoodCrack() { auto s = smp(SmpWoodCrack, om_() * (1 - 0.3 * ps()), 0.5 * rndi(0, 3), 1.0); add(mono, 0, s); reverbAmt = 0.35; delayFb = 0.2; }
    void fldMetalHit() { auto s = smp(SmpSheath, om_() * (0.8 + 0.4 * rnd())); size_t D = (size_t) std::max(8.0, sr / note(0, 4)); std::vector<double> y(s.size() + at(1.5), 0.0);
        for (size_t i = 0; i < y.size(); ++i) { double x = i < s.size() ? s[i] : 0; y[i] = x + (i >= D ? (0.82 + 0.12 * ps()) * y[i - D] : 0); }
        double pk = 1e-9; for (auto v : y) pk = std::max(pk, std::fabs(v)); for (auto& v : y) v /= pk; fade(y, at(0.001), at(0.1)); add(mono, 0, y); reverbAmt = 0.35; delayFb = 0.15; }
    void fldSwooshRise() { double T = total(); auto s = smp(SmpSwooshBoom, 4.0 / T, 0, 4.0); if (s.size() > N) s.resize(N);
        std::vector<double> y(N, 0.0); size_t off = N - s.size(); for (size_t i = 0; i < s.size(); ++i) y[off + i] = s[i] * std::pow((double) (off + i) / N, 1.5);
        add(mono, 0, y); reverbAmt = 0.15; delayFb = 0.1; }
    void fldSlowSwooshRise() { double T = total(); auto s = smp(SmpSlowSwoosh, std::max(0.25, 2.0 / T) * om_(), 1.15, 2.0, true);   // reversed from the tail up to the swoosh peak
        if (s.size() > N) s.erase(s.begin(), s.begin() + (long) (s.size() - N));   // 2.9.1 fix: was commented out -> wrote past the buffer when pitched down (keep the peak at the end)
        std::vector<double> y(N, 0.0); size_t off = N - s.size(); for (size_t i = 0; i < s.size(); ++i) y[off + i] = s[i] * std::pow((double) (off + i) / N, 2.0);
        add(mono, 0, y); reverbAmt = 0.2; delayFb = 0.1; }
    void fldBoingPerc() { stereoInit(); std::vector<int> pat(16), deg(16); for (int k = 0; k < 16; ++k) { pat[(size_t) k] = k % 4 == 0 || prnd() < 0.3 + 0.3 * ps(); deg[(size_t) k] = prndi(0, 5); }
        for (int k = 0; k < (int) (total() / s16); ++k) { if (!pat[(size_t) (k % 16)]) continue;
            auto s = smp(SmpBoing, om_() * (note(deg[(size_t) (k % 16)], 4) / note(0, 4)), 0, 0.35); fade(s, 0, at(0.05)); panAdd(s, k * s16, 0.5 + (k % 2 ? 0.2 : -0.2), k % 4 == 0 ? 1 : 0.7); }
        reverbAmt = 0.15; delayFb = 0.25; }
    void fldPagePerc() { stutter(SmpPage, 0.0, 0.08, om_() * 1.2, s16, 0.55 + 0.3 * ps()); reverbAmt = 0.1; delayFb = 0.15; }
    void fldIceSteps() { stutter(SmpFootsteps, 0.0, s16 * 1.2, om_(), ps() > 0.6 ? s16 : s16 * 2, 0.6 + 0.3 * ps()); reverbAmt = 0.2; delayFb = 0.2; }
    void fldAmbience() { bed(SmpAmbience, om_(), 500, 12000); reverbAmt = 0.3; delayFb = 0.1;
        if (ps() > 0.5) { auto s = smp(SmpAmbience, 2.0 * om_(), rnd() * 6, 3); for (auto& v : s) v *= 0.25; panAdd(s, startIn(s.size() / sr), rnd(), 1.0); } }


    // ================= v2.3 LIVE INSTRUMENTS (physical models: Karplus-Strong strings, modal bars / metal / membranes, lip & jet models) =================
    // plucked string: fractional delay loop, loss filter, pluck-position comb, optional jawari bridge buzz (delay shortened by displacement),
    // optional glide (meend) from f to fTo
    std::vector<double> pluck(double f, double dur, double t60, double bright, double pos, double buzz, double fTo = 0, double glideAt = 0.3) {
        size_t n = at(dur);
        std::vector<double> out(n, 0.0);
        const size_t M = (size_t) (sr / 20) + 8;
        std::vector<double> dl(M, 0.0);
        size_t w = 0;
        const double lpA = 0.55 + 0.4 * bright;
        const double lpDelay = (1.0 - lpA) / lpA;
        double D0 = sr / f - lpDelay;
        double g = std::pow(10.0, -3.0 / (f * t60));
        double lpS = 0.0;
        double buzzEnv = 0.0;
        size_t E = std::max<size_t>(2, (size_t) D0);
        std::vector<double> ex(E + 1);
        SVF ef;
        for (size_t i = 0; i <= E; ++i) {
            double win = std::sin(M_PI * (double) i / (double) E);
            ex[i] = ef.low(noise(), 700.0 + 6500.0 * bright, 0.7, sr) * win;
        }
        size_t P = std::max<size_t>(1, (size_t) (pos * D0));
        for (size_t i = E; i >= P && i <= E; --i) {
            ex[i] -= ex[i - P];
        }
        double pk = 1e-9;
        for (auto v : ex) {
            pk = std::max(pk, std::fabs(v));
        }
        for (auto& v : ex) {
            v /= pk;
        }
        for (size_t i = 0; i < n; ++i) {
            double t = i / sr;
            double D = D0;
            if (fTo > 0.0 && t > glideAt * dur) {
                D = sr / (f + (fTo - f) * std::min(1.0, (t - glideAt * dur) / (0.18 * dur))) - lpDelay;
            }
            D -= buzz * buzzEnv * D0 * 0.032;
            double rp = (double) w - std::max(2.0, D);
            while (rp < 0.0) {
                rp += (double) M;
            }
            size_t a = (size_t) rp % M;
            double fr = rp - std::floor(rp);
            double y = dl[a] * (1.0 - fr) + dl[(a + 1) % M] * fr;
            lpS += lpA * (y - lpS);
            double in = i <= E ? ex[i] : 0.0;
            double v = in + g * lpS;
            dl[w] = v;
            w = (w + 1) % M;
            buzzEnv += 0.12 * (std::max(0.0, y) - buzzEnv);
            out[i] = y;
        }
        fade(out, at(0.001), at(std::min(0.05, dur * 0.2)));
        return out;
    }
    // modal synthesis: struck resonators (ratio, decay (s), gain), mallet = half-sine of width 'hard' seconds; detune pairs give beating
    std::vector<double> modal(double f, double dur, const std::vector<std::array<double, 3>>& modes, double hard, double beat = 0, double glide = 0) {
        size_t n = at(dur); std::vector<double> out(n, 0.0); size_t mw = std::max<size_t>(2, at(hard));
        for (auto& m : modes) for (int pair = 0; pair < (beat > 0 ? 2 : 1); ++pair) {
            double fm = f * m[0] * (pair ? 1 + beat / (f * m[0]) : 1.0); if (fm > sr * 0.45) continue;
            double r = std::exp(-6.9 / (m[1] * sr)), y1 = 0, y2 = 0, ph = 0;
            for (size_t i = 0; i < n; ++i) { double t = i / sr, ff = fm * (1 + glide * (1 - std::exp(-t / 0.6)));
                double c = 2 * r * std::cos(2 * M_PI * ff / sr), x = i < mw ? std::sin(M_PI * i / mw) : 0.0;
                double y = c * y1 - r * r * y2 + x * (1 - r) * 8; y2 = y1; y1 = y; out[i] += y * m[2] * (beat > 0 ? 0.5 : 1.0); (void) ph; } }
        double pk = 1e-9; for (auto v : out) pk = std::max(pk, std::fabs(v)); for (auto& v : out) v /= pk;
        fade(out, 0, at(std::min(0.05, dur * 0.2))); return out; }
    // a phrase of scale degrees on a rhythm grid: returns (time, degree, length) events; dens 0..1
    struct NoteEv { double t; int deg; double len; };
    std::vector<NoteEv> phrase(double step, double dens, int lo, int hi, bool stepwise) {
        std::vector<NoteEv> ev; int deg = prndi(lo, hi); std::vector<int> pat(16); for (int k = 0; k < 16; ++k) pat[(size_t) k] = k == 0 || prnd() < dens;
        std::vector<int> dg(16); for (int k = 0; k < 16; ++k) { deg = stepwise ? std::clamp(deg + prndi(-2, 2), lo, hi) : prndi(lo, hi); dg[(size_t) k] = deg; }
        int steps = (int) std::round(total() / step);
        if (p.oneHit) return { { 0.0, 0, p.oneHitLen > 0 ? std::max(0.02, p.oneHitLen) : std::max(step, p.lengthBars * bar - beat) } };   // PLAY BY KEYS: one root note (2.9.1: as long as the pattern's own notes, so a key sounds like the WAV)
        for (int k = 0; k < steps; ++k) { if (!pat[(size_t) (k % 16)]) continue; int nx = k + 1; while (nx < steps && !pat[(size_t) (nx % 16)]) ++nx;
            ev.push_back({ k * step, dg[(size_t) (k % 16)], (nx - k) * step });
            notesOut.push_back({ k * step, semisOf(dg[(size_t) (k % 16)]), (nx - k) * step * 0.9, k % 4 == 0 ? 1.0f : 0.8f }); }
        return ev; }

    void instSitar() { stereoInit(); auto ev = phrase(ps() > 0.6 ? s16 : s16 * 2, 0.45 + 0.3 * ps(), 0, 9, true);
        std::vector<double> sym[4]; double sf[4]; for (int k = 0; k < 4; ++k) sf[k] = note(k == 0 ? 0 : k == 1 ? 4 : k == 2 ? 2 : 7, 4);
        std::vector<double> mix(N, 0.0);
        for (auto& e : ev) { double f = note(e.deg, 4), d = std::min(total() - e.t, std::max(0.4, e.len * 1.8)); bool meend = rnd() < 0.25 + 0.3 * ps();
            auto s = pluck(f, d, 2.2, 0.62, 0.13, 0.9, meend ? note(e.deg + 1, 4) : 0, 0.25); add(mix, at(e.t), s); }
        std::vector<double> symOut(N, 0.0);                                            // sympathetic strings ring along with the melody
        for (int k = 0; k < 4; ++k) { double D = sr / sf[k], g = std::pow(10.0, -3.0 / (sf[k] * 3.0)); std::vector<double> dl((size_t) D + 2, 0.0); size_t w = 0; double lp = 0;
            for (size_t i = 0; i < N; ++i) { size_t a = (w + 1) % dl.size(); double y = dl[a]; lp += 0.6 * (y - lp); dl[w] = 0.002 * mix[i] + g * lp; w = a; symOut[i] += y; } }
        double pk = 1e-9; for (auto v : symOut) pk = std::max(pk, std::fabs(v)); for (auto& v : symOut) v *= 0.25 / pk;
        for (size_t i = 0; i < N; ++i) { L[i] += mix[i] + symOut[i] * 0.6; R[i] += mix[i] * 0.85 + symOut[i]; }
        reverbAmt = 0.25; delayFb = 0.2; }
    void instTanpura() { stereoInit(); int strings[4] = { 4, 7, 7, 0 }; int octs[4] = { 2, 3, 3, 2 }; int i = 0;   // Pa Sa Sa Sa(low)
        for (double t = 0; t < total() - 0.05; t += beat, ++i) { int k = i % 4; auto s = pluck(note(strings[k] == 4 ? 4 : 0, octs[k]) * (strings[k] == 7 ? 2 : 1), std::min(total() - t, 5.0), 6.0, 0.6, 0.2, 1.6);
            panAdd(s, t, 0.3 + 0.13 * k, 0.6); }
        reverbAmt = 0.3; delayFb = 0.05; }
    void instOud() { stereoInit(); auto ev = phrase(s16, 0.5 + 0.35 * ps(), 0, 8, true);
        for (auto& e : ev) { double f = note(e.deg, 3), d = std::min(total() - e.t, std::max(0.25, e.len * 1.3));
            for (int c = 0; c < 2; ++c) { auto s = pluck(f * (c ? 1.0012 : 1.0), d, 1.2, 0.55, 0.18, 0.0, rnd() < 0.15 * ps() ? note(e.deg - 1, 3) : 0, 0.5); panAdd(s, e.t + c * 0.003, c ? 0.62 : 0.38, 0.6); } }
        reverbAmt = 0.2; delayFb = 0.2; }
    void instKalimba() { stereoInit(); auto ev = phrase(ps() > 0.6 ? s16 : s16 * 2, 0.5, 0, 9, false);
        for (auto& e : ev) { auto s = modal(note(e.deg, 4), std::min(total() - e.t, 2.5), { { 1, 1.8, 1 }, { 6.27, 0.25, 0.25 }, { 17.55, 0.06, 0.08 } }, 0.0015);
            panAdd(s, e.t, 0.3 + 0.4 * rnd(), 0.6); }
        reverbAmt = 0.25; delayFb = 0.3; }
    void instMarimba() { stereoInit(); auto ev = phrase(s16, 0.55 + 0.3 * ps(), 0, 10, true);
        for (auto& e : ev) { auto s = modal(note(e.deg, 3), std::min(total() - e.t, 1.4), { { 1, 0.9, 1 }, { 3.93, 0.25, 0.35 }, { 10.7, 0.06, 0.1 } }, 0.003);
            panAdd(s, e.t, 0.25 + 0.5 * (e.deg % 7) / 6.0, 0.6); }
        reverbAmt = 0.2; delayFb = 0.2; }
    void instHandpan() { stereoInit(); auto ev = phrase(s16 * 2, 0.45 + 0.3 * ps(), 0, 8, false);
        for (auto& e : ev) { bool ding = e.deg == 0 && rnd() < 0.5; double f = note(e.deg, ding ? 2 : 3);
            auto s = modal(f, std::min(total() - e.t, 4.0), { { 1, 3.2, 1 }, { 2.0, 2.2, 0.45 }, { 3.0, 1.2, 0.3 }, { 4.98, 0.4, 0.08 } }, 0.006, 0.6);
            panAdd(s, e.t, 0.3 + 0.4 * rnd(), 0.6); }
        reverbAmt = 0.3; delayFb = 0.25; }
    void instSteelDrum() { stereoInit(); auto ev = phrase(s16, 0.5 + 0.3 * ps(), 2, 10, true);
        for (auto& e : ev) { auto s = modal(note(e.deg, 4), std::min(total() - e.t, 1.6), { { 1, 1.1, 1 }, { 2.0, 0.9, 0.7 }, { 3.0, 0.5, 0.35 }, { 4.2, 0.2, 0.12 } }, 0.002, 0.8);
            panAdd(s, e.t, 0.35 + 0.3 * rnd(), 0.6); }
        reverbAmt = 0.2; delayFb = 0.25; }
    void instGong() { stereoInit(); int hits = std::max(1, p.lengthBars / 2); std::vector<std::array<double, 3>> m;
        for (int k = 0; k < 18; ++k) { double r = 1.0 + 0.47 * k * (1 + 0.08 * rnd()); m.push_back({ r, 1.5 + 5.0 * rnd() / (1 + 0.1 * k), std::exp(-std::pow((r - 4.5) / 3.5, 2)) * (0.6 + 0.4 * rnd()) }); }   // shimmer peaks around mode 4-5
        for (int h = 0; h < hits; ++h) { auto s = modal(note(0, 2), std::min(total() - h * bar * 2, 8.0), m, 0.0025, 0.9, (rnd() < 0.5 ? 1 : -1) * 0.03 * (0.5 + ps()));
            panAdd(s, h * bar * 2, 0.5, 0.8); }
        reverbAmt = 0.35; delayFb = 0.05; }
    void instSingingBowl() { stereoInit(); bool rubbed = rnd() < 0.5; double f = note(rndi(0, 4), 3);
        std::vector<std::array<double, 3>> m = { { 1, 9, 1 }, { 2.76, 6, 0.5 }, { 5.18, 3, 0.25 }, { 8.47, 1.5, 0.12 } };
        if (!rubbed) { for (double t = 0; t < total() - 0.1; t += bar * 2) panAdd(modal(f, std::min(total() - t, 9.0), m, 0.004, 1.2), t, 0.5, 0.8); }
        else { std::vector<double> s(N, 0.0); for (auto& mm : m) for (int pr = 0; pr < 2; ++pr) { double fm = f * mm[0] + pr * 1.3, ph = rnd() * 6;
                for (size_t i = 0; i < N; ++i) { double x = (double) i / N; ph += 2 * M_PI * fm / sr; s[i] += std::sin(ph) * mm[2] * std::min(1.0, x * 3) * (0.8 + 0.2 * std::sin(2 * M_PI * 0.4 * i / sr)); } }
            fade(s, at(0.3), at(0.5)); panAdd(s, 0, 0.5, 0.5); }
        reverbAmt = 0.35; delayFb = 0.05; }
    // membranes: circular-membrane mode ratios (Bessel) + a slap noise
    std::vector<double> drumHit(double f, double dur, double tension, double slap, double bend) {
        auto s = modal(f, dur, { { 1, 0.35 * tension, 1 }, { 1.59, 0.18, 0.5 }, { 2.14, 0.12, 0.35 }, { 2.30, 0.1, 0.3 }, { 2.65, 0.08, 0.2 }, { 2.92, 0.06, 0.15 } }, 0.003, 0, bend);
        SVF bp; for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; s[i] += slap * bp.band(noise(), 2500, 1.2, sr) * std::exp(-t / 0.012); } return s; }
    void instTabla() { stereoInit(); // theka (teental) compressed to 16 steps: Dha Dhin Dhin Dha | Dha Dhin Dhin Dha | Dha Tin Tin Na | Na Dhin Dhin Dha
        static const int bol[16] = { 3, 2, 2, 3, 3, 2, 2, 3, 3, 1, 1, 0, 0, 2, 2, 3 };   // 0 Na, 1 Tin, 2 Dhin, 3 Dha
        double sa = note(0, 4);
        for (int k = 0; k < (int) (total() / s16); ++k) { if (ps() < 0.35 && k % 2 == 1 && bol[k % 16] != 3) continue; int b = bol[k % 16]; double t = k * s16;
            std::vector<double> dayan = modal(sa, 0.6, { { 1, b == 0 ? 0.12 : 0.45, 1 }, { 2, 0.3, 0.55 }, { 3, 0.2, 0.35 }, { 4, 0.12, 0.2 }, { 5, 0.08, 0.12 } }, b == 0 ? 0.0008 : 0.002);
            panAdd(dayan, t, 0.6, b == 0 ? 0.55 : 0.45);
            if (b == 2 || b == 3) { auto ge = drumHit(70 * om_(), 0.5, 1.5, 0.05, 0.5 + 0.3 * ps()); panAdd(ge, t, 0.4, 0.7); } }
        reverbAmt = 0.12; delayFb = 0.12; }
    void instDarbuka() { stereoInit(); static const int mq[16] = { 2, 0, 1, 0, 0, 1, 0, 2, 0, 0, 1, 0, 2, 0, 1, 0 };   // maqsum: 2 doum, 1 tek, 0 rest
        for (int k = 0; k < (int) (total() / s16); ++k) { int h = mq[k % 16]; if (h == 0) { if (prnd() < 0.25 + 0.35 * ps()) h = 3; else continue; } double t = k * s16;
            if (h == 2) panAdd(drumHit(110 * om_(), 0.5, 1.2, 0.15, 0), t, 0.5, 0.9);
            else { std::vector<double> s(at(0.12)); SVF a, b2; for (size_t i = 0; i < s.size(); ++i) { double tt = i / sr, n = noise(); s[i] = (0.7 * a.band(n, 2600, 3, sr) + 0.8 * b2.band(n, 1150, 4, sr)) * std::exp(-tt / (h == 1 ? 0.035 : 0.02)); }
                fade(s, 0, at(0.01)); panAdd(s, t, h == 1 ? 0.62 : 0.45, h == 1 ? 0.8 : 0.45); } }
        reverbAmt = 0.15; delayFb = 0.12; }
    void instFrameDrum() { stereoInit(); for (int k = 0; k < (int) (total() / s16); ++k) { bool on = k % 4 == 0 || (k % 16 == 6) || (k % 16 == 10) || prnd() < 0.12 + 0.2 * ps(); if (!on) continue;
            bool low = k % 8 == 0; panAdd(drumHit((low ? 75 : 140) * om_(), low ? 0.9 : 0.35, low ? 2.0 : 0.8, low ? 0.08 : 0.3, 0), k * s16, 0.5 + (low ? 0 : 0.15), low ? 1.0 : 0.6); }
        reverbAmt = 0.2; delayFb = 0.1; }
    void instDidgeridoo() { stereoInit(); double f = note(0, 1) * 1.0, T = total(); std::vector<double> s(N, 0.0); Reso tube[3], mouth[2]; double ph = 0, pv = 0;
        tube[0].set(f, 6, sr); tube[1].set(f * 2.55, 10, sr); tube[2].set(f * 4.2, 14, sr);
        std::vector<int> pat(16); for (auto& q : pat) q = prndi(0, 3);
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int k = (int) (t / s16) % 16; double sx = std::fmod(t, s16) / s16;
            double ff = f * (1 + 0.004 * std::sin(2 * M_PI * 0.3 * t)); ph += ff / sr; if (ph >= 1) ph -= 1;
            double gl = ph < 0.35 ? std::sin(M_PI * ph / 0.35) : 0.0, d = (gl - pv) * sr / (4 * ff); pv = gl;               // lip buzz, short open phase
            if (i % 32 == 0) { int a = pat[(size_t) k], b = pat[(size_t) ((k + 1) % 16)]; double w = std::pow(sx, 2.0);
                static const double F1[4] = { 400, 650, 900, 500 }, F2[4] = { 900, 1500, 2200, 1150 };
                mouth[0].set(F1[a] * (1 - w) + F1[b] * w, 90, sr); mouth[1].set(F2[a] * (1 - w) + F2[b] * w, 140, sr); }
            double x = d + 0.05 * noise(), y = tube[0](x) * 1.0 + tube[1](x) * 0.6 + tube[2](x) * 0.3 + 0.2 * x;
            s[i] = std::tanh(1.5 * (0.6 * y + 0.8 * mouth[0](y) + 0.6 * mouth[1](y))) * std::min(1.0, t / 0.05) * std::min(1.0, (T - t) / 0.1); }
        if (ps() > 0.45) for (double t = beat * 3; t < T - 0.3; t += bar) { std::vector<double> o(at(0.25)); double q = 0;   // overblown "toot"
            for (size_t i = 0; i < o.size(); ++i) { q += 2 * M_PI * f * 2.55 / sr; o[i] = std::sin(q) * std::sin(M_PI * i / o.size()) * 0.5; } add(s, at(t), o); }
        panAdd(s, 0, 0.5, 1.0); reverbAmt = 0.15; delayFb = 0.15; }
    void instBansuri() { stereoInit(); auto ev = phrase(ps() > 0.6 ? beat / 2 : beat, 0.55, 2, 9, true); std::vector<double> s(N, 0.0);
        double f = note(ev.empty() ? 0 : ev[0].deg, 5), ph[6] = { 0 }; size_t e = 0; SVF br;
        for (size_t i = 0; i < N; ++i) { double t = i / sr; while (e + 1 < ev.size() && t >= ev[e + 1].t) ++e;
            double target = note(ev.empty() ? 0 : ev[e].deg, 5), since = ev.empty() ? t : t - ev[e].t; f += (target - f) * (since < 0.06 ? 0.004 : 0.0015);   // meend-like glide
            double vib = 1 + 0.008 * std::min(1.0, since / 0.4) * std::sin(2 * M_PI * 5.2 * t), x = 0; static const double amp[6] = { 1, 0.35, 0.18, 0.08, 0.04, 0.02 };
            for (int h = 0; h < 6; ++h) { ph[h] += 2 * M_PI * f * vib * (h + 1) / sr; x += amp[h] * std::sin(ph[h]); }
            double breath = br.band(noise(), std::min(sr * 0.4, f * 2), 1.5, sr) * (0.25 + 0.6 * std::exp(-since / 0.05));
            double env = std::min(1.0, t / 0.08) * std::min(1.0, (total() - t) / 0.15) * (0.8 + 0.2 * std::exp(-since / 0.1));
            s[i] = (x * 0.6 + breath) * env; }
        panAdd(s, 0, 0.5, 1.0); reverbAmt = 0.3; delayFb = 0.3; }
    void instJawHarp() { stereoInit(); double f = note(0, 2) * 1.0; std::vector<double> s(N, 0.0); double ph = 0; Reso mouth; std::vector<double> ff(16); for (auto& v : ff) v = 500 + 1500 * prnd();
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int k = (int) (t / s16) % 16; double sx = std::fmod(t, s16);
            double src = 0.5435 * blepPulse(ph, f, sr, 0.08) + 0.4565;                                          // narrow, buzzy reed pulse
            if (i % 32 == 0) mouth.set(ff[(size_t) k] + (ff[(size_t) ((k + 1) % 16)] - ff[(size_t) k]) * std::pow(sx / s16, 2), 40, sr);
            double env = (k % 2 == 0 || ps() > 0.5 ? 1.0 : 0.6) * std::exp(-sx / (0.12 + 0.2 * ps()));                           // re-plucked every 1/16
            s[i] = (0.8 * mouth(src) + 0.15 * src) * env; }
        fade(s, at(0.003), at(0.05)); panAdd(s, 0, 0.5, 1.0); reverbAmt = 0.15; delayFb = 0.25; }


    // ================= v2.4 batch A: Tribal, Sci-Fi, Zaps, Machines (fill every category to 15 families) =================
    std::vector<double> toneBurst(double f0, double f1, double dur, int wave, double decay) {   // wave 0 sine 1 square-ish 2 saw; f0 -> f1 exponential
        std::vector<double> s(at(dur)); double ph = 0;
        for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, x = t / dur, f = f0 * std::pow(f1 / f0, x); double y;
            if (wave == 2) y = blepSaw(ph, f, sr) * 0.6; else { ph += f / sr; ph -= std::floor(ph); y = wave == 1 ? std::tanh(4 * std::sin(2 * M_PI * ph)) * 0.6 : std::sin(2 * M_PI * ph); }
            s[i] = y * std::exp(-t / decay); }
        fade(s, at(0.001), at(std::min(0.02, dur * 0.3))); return s; }
    std::vector<double> noiseBurst(double dur, double fc, double q, double decay, double fcEnd = 0) {
        std::vector<double> s(at(dur)); SVF f; double pk = 0; for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, c = fcEnd > 0 ? fc * std::pow(fcEnd / fc, t / dur) : fc;
            pk += 0.12 * (noise() - pk);                                            // pink-ish source: less hiss than white noise
            s[i] = f.band(pk * 3, std::min(c, sr * 0.45), q, sr) * std::exp(-t / decay); }
        fade(s, at(0.0005), at(std::min(0.02, dur * 0.3))); return s; }
    template <class F> void grid(double step, double dens, F hit) {      // calls hit(k, t) on a 16-step pattern repeated over the length
        std::vector<int> pat(16); for (int k = 0; k < 16; ++k) pat[(size_t) k] = k == 0 || prnd() < dens;
        if (p.oneHit) { hit(0, 0.0); return; }
        for (int k = 0; k < (int) std::round(total() / step); ++k) if (pat[(size_t) (k % 16)]) { hit(k, k * step); notesOut.push_back({ k * step, 0.0, step * 0.9, k % 4 == 0 ? 1.0f : 0.75f }); } }

    // --- Tribal
    void trDjembe() { stereoInit(); grid(s16, 0.35 + 0.3 * ps(), [&](int k, double t) { int kind = k % 4 == 0 ? 0 : rndi(1, 2);
            auto s = kind == 0 ? drumHit(85 * om_(), 0.6, 1.6, 0.05, 0) : kind == 1 ? drumHit(260 * om_(), 0.25, 0.6, 0.25, 0) : drumHit(330 * om_(), 0.15, 0.3, 0.6, 0);
            panAdd(s, t, 0.4 + 0.2 * kind / 2.0, kind == 0 ? 1.0 : 0.7); }); reverbAmt = 0.15; delayFb = 0.12; }
    void trTalkingDrum() { stereoInit(); grid(s16, 0.3 + 0.3 * ps(), [&](int k, double t) { (void) k; double bend = (rnd() < 0.5 ? 1 : -1) * (0.3 + 0.5 * rnd());
            panAdd(drumHit(note(rndi(0, 4), 2), 0.45, 1.2, 0.08, bend), t, 0.5, 0.8); }); reverbAmt = 0.15; delayFb = 0.2; }
    void trLogDrum() { stereoInit(); grid(s16, 0.35 + 0.3 * ps(), [&](int k, double t) { (void) k;
            panAdd(modal(note(rndi(0, 5), 3), 0.5, { { 1, 0.25, 1 }, { 2.76, 0.08, 0.4 }, { 5.4, 0.03, 0.15 } }, 0.004), t, 0.3 + 0.4 * rnd(), 0.7); }); reverbAmt = 0.15; delayFb = 0.2; }
    void trRitualRattle() { stereoInit(); grid(s16, 0.6 + 0.3 * ps(), [&](int k, double t) { panAdd(noiseBurst(0.12, 2200 * std::sqrt(om_()), 1.8, k % 4 == 0 ? 0.05 : 0.025), t, k % 2 ? 0.65 : 0.35, k % 4 == 0 ? 0.9 : 0.5); });
        reverbAmt = 0.12; delayFb = 0.1; }
    void trBoneClacks() { stereoInit(); grid(s16, 0.4 + 0.3 * ps(), [&](int k, double t) { (void) k;
            panAdd(modal(1400 * om_() * (0.9 + 0.2 * rnd()), 0.15, { { 1, 0.04, 1 }, { 2.3, 0.02, 0.5 } }, 0.0008), t, 0.3 + 0.4 * rnd(), 0.6); }); reverbAmt = 0.2; delayFb = 0.25; }
    void trTaiko() { stereoInit(); for (double t = 0; t < total() - 0.1; t += beat * (ps() > 0.6 ? 1 : 2)) panAdd(drumHit(60 * om_(), std::min(1.5, total() - t), 2.5, 0.12, 0.05), t, 0.5, 1.0);
        reverbAmt = 0.35; delayFb = 0.05; }
    void trSurdo() { stereoInit(); for (double t = 0; t < total() - 0.1; t += beat) { bool open = std::fmod(t, 2 * beat) > beat * 0.5;
            panAdd(drumHit(55 * om_(), 0.6, open ? 2.0 : 0.5, 0.05, 0), t, 0.5, open ? 1.0 : 0.6); } reverbAmt = 0.15; delayFb = 0.05; }
    void trOceanDrum() { stereoInit(); for (int ch = 0; ch < 2; ++ch) { std::vector<double> s(N); SVF f; double c = 0;
            for (size_t i = 0; i < N; ++i) { double x = std::fmod(i / sr / (bar * (ps() > 0.5 ? 1 : 2)), 1.0), sw = 0.5 - 0.5 * std::cos(2 * M_PI * x); c = (300 + 1500 * sw) * om_();
                s[i] = f.band(noise() * (0.7 + 0.3 * (rnd() < 0.02)), c, 0.9, sr) * (0.2 + 0.8 * sw); } (ch ? R : L) = s; } stereoDone = true; monoSafe(); reverbAmt = 0.2; delayFb = 0.05; }
    void trBullroarer() { stereoInit(); std::vector<double> s(N); SVF f; double ph = 0; for (size_t i = 0; i < N; ++i) { double t = i / sr; ph += 2 * M_PI * 0.7 / sr;
            double fc = 300 * om_() * (1 + 0.6 * std::sin(ph)), am = 0.5 + 0.5 * std::sin(2 * M_PI * 2.0 * t); s[i] = f.band(noise(), fc, 6, sr) * am; }
        for (size_t i = 0; i < N; ++i) { double pan = 0.5 + 0.4 * std::sin(2 * M_PI * 0.7 * i / sr); L[i] = s[i] * std::cos(pan * M_PI / 2); R[i] = s[i] * std::sin(pan * M_PI / 2); } reverbAmt = 0.3; delayFb = 0.1; }
    void trRainstick() { stereoInit(); for (double t0 = 0; t0 < total() - 0.5; t0 += bar * 2) { int n = 400; for (int k = 0; k < n; ++k) { double x = (double) k / n, t = t0 + std::min(bar * 2, total() - t0 - 0.1) * std::pow(x, 0.8);
            panAdd(modal(1100 + 2000 * rnd(), 0.03, { { 1, 0.01, 1 } }, 0.0003), t, rnd(), 0.15 * (1 - x) + 0.05); } } reverbAmt = 0.25; delayFb = 0.05; }
    void trUdu() { stereoInit(); grid(s16 * 2, 0.4 + 0.3 * ps(), [&](int k, double t) { (void) k; double f = note(rndi(0, 3), 2); std::vector<double> s(at(0.4)); double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double tt = i / sr; ph += 2 * M_PI * f * (1.6 - 0.6 * std::exp(-tt / 0.05)) / sr; s[i] = std::sin(ph) * std::exp(-tt / 0.12); }   // the "bloop": pitch rises as the hole closes
            fade(s, at(0.002), at(0.03)); panAdd(s, t, 0.5, 1.0); }); reverbAmt = 0.2; delayFb = 0.2; }
    // --- Sci-Fi
    void sfComputer() { stereoInit(); grid(s16 / 2, 0.5 + 0.3 * ps(), [&](int k, double t) { (void) k; double f = note(rndi(0, 9), 5); panAdd(toneBurst(f, f, 0.05, 1, 0.03), t, rnd(), 0.5); }); reverbAmt = 0.1; delayFb = 0.2; }
    void sfScanner() { stereoInit(); for (double t = 0; t < total() - 0.1; t += beat * 2) { auto s = toneBurst(note(0, 5), note(0, 7), std::min(beat * 1.5, total() - t), 0, beat * 2);
            for (size_t i = 0; i < s.size(); ++i) s[i] *= 0.5 + 0.5 * std::sin(2 * M_PI * 24 * i / sr); panAdd(s, t, 0.3 + 0.4 * std::fmod(t / bar, 1.0), 0.6); } reverbAmt = 0.25; delayFb = 0.35; }
    void sfWarpEngine() { stereoInit(); double ph[3] = { 0, 0, 0 }; std::vector<double> s(N); SVF f;
        for (size_t i = 0; i < N; ++i) { double x = (double) i / N, fb = note(0, 2) * (1 + 0.5 * x * ps()); double y = 0; for (int k = 0; k < 3; ++k) y += blepSaw(ph[k], fb * (1 + 0.006 * (k - 1)), sr);
            s[i] = f.low(y, 300 + 2500 * (0.5 + 0.5 * std::sin(2 * M_PI * i / sr / (bar * 2))), 2.0, sr) * std::min(1.0, x * 8); }
        panAdd(s, 0, 0.5, 0.5); reverbAmt = 0.2; delayFb = 0.2; }
    void sfLaserBattle() { stereoInit(); grid(s16, 0.3 + 0.3 * ps(), [&](int k, double t) { (void) k; double f = (1600 + 1400 * rnd()) * om_(); panAdd(toneBurst(f, f / (3 + 3 * rnd()), 0.18, rnd() < 0.5 ? 1 : 0, 0.1), t, rnd(), 0.6); });
        reverbAmt = 0.2; delayFb = 0.3; }
    void sfForceField() { stereoInit(); std::vector<double> s(N); double ph = 0; for (size_t i = 0; i < N; ++i) { double t = i / sr; ph += 2 * M_PI * note(0, 2) / sr;
            double hum = std::sin(ph) + 0.5 * std::sin(2 * ph) + 0.3 * std::sin(3 * ph) + 0.2 * std::sin(5 * ph); s[i] = hum * (0.6 + 0.4 * std::sin(2 * M_PI * t / beat)) + 0.08 * noise() * (rnd() < 0.002); }
        panAdd(s, 0, 0.5, 0.5); reverbAmt = 0.3; delayFb = 0.1; }
    void sfTractorBeam() { stereoInit(); std::vector<double> s(N); double ph[4] = {}; for (size_t i = 0; i < N; ++i) { double x = (double) i / N, t = i / sr, y = 0;
            for (int k = 0; k < 4; ++k) { ph[k] += 2 * M_PI * note(k * 2, 3) * (1 + x * (0.5 + ps())) / sr; y += std::sin(ph[k]) / (k + 1); }
            s[i] = y * (0.6 + 0.4 * std::sin(2 * M_PI * 8 * t)) * std::min(1.0, x * 6); }
        panAdd(s, 0, 0.5, 0.6); reverbAmt = 0.3; delayFb = 0.25; }
    void sfMorse() { stereoInit(); double f = note(0, 5); grid(s16, 0.55, [&](int k, double t) { (void) k; double d = prnd() < 0.35 ? s16 * 2.2 : s16 * 0.7;
            std::vector<double> s(at(d)); double ph = 0; for (size_t i = 0; i < s.size(); ++i) { ph += 2 * M_PI * f / sr; s[i] = std::sin(ph); } fade(s, at(0.003), at(0.003)); panAdd(s, t, 0.5, 0.5); });
        reverbAmt = 0.2; delayFb = 0.35; }
    void sfSatellite() { stereoInit(); for (double t = 0; t < total() - 0.1; t += beat * (ps() > 0.5 ? 1 : 2)) { auto s = toneBurst(note(rndi(0, 4), 6), note(rndi(0, 4), 6), 0.3, 0, 0.12);
            panAdd(s, t, 0.2 + 0.6 * rnd(), 0.5); } reverbAmt = 0.4; delayFb = 0.45; }
    void sfGlitchComms() { stereoInit(); grid(s16 / 2, 0.35 + 0.3 * ps(), [&](int k, double t) { (void) k; auto s = toneBurst(note(rndi(0, 6), 4), note(rndi(0, 6), 4), 0.06, 2, 0.04);
            double q = 6 + 10 * rnd(); for (auto& v : s) v = std::round(v * q) / q; panAdd(s, t, rnd(), 0.5); }); reverbAmt = 0.1; delayFb = 0.3; }
    void sfHyperspace() { stereoInit(); double T = total(); for (int ch = 0; ch < 2; ++ch) { std::vector<double> s(N); SVF f;
            for (size_t i = 0; i < N; ++i) { double x = (double) i / N; s[i] = f.band(noise(), 200 * std::pow(14.0, x), 2.5 + ch * 0.5, sr) * std::pow(x, 1.5) * std::min(1.0, (1 - x) * 40); } (ch ? R : L) = s; }
        (void) T; stereoDone = true; monoSafe(); reverbAmt = 0.25; delayFb = 0.15; }
    void sfAlarm() { stereoInit(); std::vector<double> s(N); double ph = 0; for (size_t i = 0; i < N; ++i) { double t = i / sr, f = (std::fmod(t, beat) < beat / 2 ? note(4, 4) : note(0, 4));
            ph += 2 * M_PI * f / sr; s[i] = std::tanh(2 * std::sin(ph)) * 0.6; } fade(s, at(0.01), at(0.05)); panAdd(s, 0, 0.5, 0.5); reverbAmt = 0.25; delayFb = 0.2; }
    // --- Zaps
    void zpFM() { double f = note(rndi(9, 12), 6); std::vector<double> s(at(0.18)); double pc = 0, pm = 0;
        for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, fr = 80 + (f - 80) * std::exp(-t / 0.03); pc += 2 * M_PI * fr / sr; pm += 2 * M_PI * fr * 1.41 / sr; s[i] = std::sin(pc + 3 * std::exp(-t / 0.04) * std::sin(pm)) * std::exp(-t / 0.06); }
        fade(s, at(0.0005), at(0.01)); add(mono, 0, s); delayFb = 0.35 + 0.3 * ps(); reverbAmt = 0.15; }
    void zpNoise() { add(mono, 0, noiseBurst(0.2, 2600, 4, 0.06, 150)); delayFb = 0.35 + 0.3 * ps(); reverbAmt = 0.15; }
    void zpLaserStack() { for (int k = 0; k < 3; ++k) add(mono, 0, zap(note(rndi(8, 12), 6) * (1 + 0.3 * k), note(0, 2) * (1 + k), 0.08 + 0.04 * k, 0.2, 2.0), 0.5); delayFb = 0.3 + 0.3 * ps(); reverbAmt = 0.15; }
    void zpPingPong() { stereoInit(); for (int k = 0; k < 4; ++k) panAdd(zap(note(rndi(9, 12), 6), note(0, 3), 0.06, 0.2, 2.0), k * s16 * 1.5, k % 2 ? 0.9 : 0.1, std::pow(0.65, k)); delayFb = 0.2; reverbAmt = 0.15; }
    void zpEchoRise() { stereoInit(); int n = (int) (total() / s16); for (int k = 0; k < n; ++k) { double x = (double) k / n; panAdd(zap(note(rndi(9, 12), 6) * (1 + x), note(0, 3), 0.05, 0.2, 2.0), k * s16, k % 2 ? 0.7 : 0.3, 0.1 + 0.9 * x * x); }
        delayFb = 0.2; reverbAmt = 0.15; }
    void zpReverse() { auto z = zap(note(rndi(9, 12), 6), note(0, 2), 0.12, 0.3, 2.0); std::reverse(z.begin(), z.end()); fade(z, at(0.002), at(0.002)); add(mono, at(std::max(0.0, beat - z.size() / sr)), z); delayFb = 0.3 + 0.2 * ps(); reverbAmt = 0.25; }
    void zpBit() { auto z = zap(note(rndi(9, 12), 6), note(0, 2), 0.1, 0.2, 3.0); double q = 5 + 6 * (1 - ps()); for (auto& v : z) v = std::round(v * q) / q; fade(z, 0, at(0.005)); add(mono, 0, z); delayFb = 0.35 + 0.2 * ps(); reverbAmt = 0.1; }
    void zpSub() { add(mono, 0, zap(note(0, 3) * 2, note(0, 1), 0.25, 0.15, 1.5)); delayFb = 0.2; reverbAmt = 0.1; }
    void zpChirp() { auto z = toneBurst(note(0, 3), note(0, 7), 0.09, 0, 0.05); for (auto& v : z) v = std::tanh(2 * v); add(mono, 0, z); delayFb = 0.35 + 0.3 * ps(); reverbAmt = 0.15; }
    void zpBurst() { for (int k = 0; k < 3; ++k) add(mono, at(k * s16 * 2 / 3), zap(note(rndi(9, 12), 6) * (1 + 0.2 * k), note(0, 3), 0.05, 0.2, 2.0), 1.0 - 0.2 * k); delayFb = 0.3 + 0.2 * ps(); reverbAmt = 0.15; }
    void zpMetal() { auto z = zap(note(rndi(9, 12), 6), note(0, 2), 0.14, 0.2, 2.0); double ph = 0, fr = note(0, 5) * 1.41; for (auto& v : z) { ph += 2 * M_PI * fr / sr; v *= std::sin(ph); } fade(z, at(0.0005), at(0.01));
        add(mono, 0, z); delayFb = 0.35 + 0.2 * ps(); reverbAmt = 0.2; }
    // --- Machines
    void mcFactory() { stereoInit(); grid(s16, 0.45, [&](int k, double t) { if (k % 4 == 0) panAdd(modal(note(0, 3) * 1.7, 0.4, { { 1, 0.3, 1 }, { 2.4, 0.2, 0.7 }, { 3.9, 0.1, 0.5 } }, 0.001), t, 0.35, 0.8);
            else panAdd(noiseBurst(0.08, 7000, 1, 0.02), t, 0.65, 0.4); }); reverbAmt = 0.25; delayFb = 0.15; }
    void mcServo() { stereoInit(); for (double t = 0; t < total() - 0.1; t += beat) { bool up = (int) (t / beat) % 2 == 0; auto s = toneBurst(up ? 300 * om_() : 900 * om_(), up ? 900 * om_() : 300 * om_(), std::min(beat * 0.6, total() - t), 2, 1.0);
            SVF f; for (auto& v : s) v = f.band(v, 1200, 2, sr); panAdd(s, t, 0.5, 0.6); } reverbAmt = 0.15; delayFb = 0.1; }
    void mcDrill() { stereoInit(); std::vector<double> s(N); SVF f; for (size_t i = 0; i < N; ++i) { double t = i / sr, x = (double) i / N, am = 0.5 + 0.5 * std::sin(2 * M_PI * (40 + 30 * x) * t);
            s[i] = f.band(noise(), 1100 + 700 * x, 3, sr) * am * (std::fmod(t, bar) < bar * 0.6 ? 1.0 : 0.0); } fade(s, at(0.01), at(0.05)); panAdd(s, 0, 0.5, 0.5); reverbAmt = 0.15; delayFb = 0.1; }
    void mcSteam() { stereoInit(); for (double t = 0; t < total() - 0.1; t += beat * (ps() > 0.5 ? 1 : 2)) panAdd(noiseBurst(std::min(0.6, total() - t), 2000, 1.4, 0.25, 1000), t, 0.3 + 0.4 * rnd(), 0.7); reverbAmt = 0.25; delayFb = 0.15; }
    void mcConveyor() { stereoInit(); grid(s16, 0.7, [&](int k, double t) { panAdd(modal(note(0, 4) * (k % 2 ? 1.5 : 1.0), 0.12, { { 1, 0.05, 1 }, { 2.9, 0.03, 0.6 } }, 0.0008), t, k % 2 ? 0.6 : 0.4, k % 4 == 0 ? 0.8 : 0.4); });
        std::vector<double> hum(N); double ph = 0; for (size_t i = 0; i < N; ++i) { ph += 2 * M_PI * note(0, 2) / sr; hum[i] = 0.15 * std::sin(ph); } panAdd(hum, 0, 0.5, 1.0); reverbAmt = 0.2; delayFb = 0.1; }
    void mcEngineIdle() { stereoInit(); std::vector<double> s(N); double ph = 0; SVF f; for (size_t i = 0; i < N; ++i) { double fr = note(0, 1) * (1 + 0.04 * std::sin(2 * M_PI * 0.7 * i / sr) + 0.02 * noise());
            ph += fr / sr; double pulse = ph - std::floor(ph) < 0.15 ? 1.0 : 0.0; ph -= std::floor(ph); s[i] = f.low(pulse, 600, 1.5, sr); } panAdd(s, 0, 0.5, 0.7); reverbAmt = 0.1; delayFb = 0.05; }
    void mcTurbine() { stereoInit(); std::vector<double> s(N); double ph = 0; for (size_t i = 0; i < N; ++i) { double x = (double) i / N; ph += 2 * M_PI * (200 + 3000 * x * x) * om_() / sr;
            s[i] = (std::sin(ph) * 0.5 + 0.2 * noise() * x) * std::pow(x, 1.3); } fade(s, at(0.01), at(0.02)); panAdd(s, 0, 0.5, 0.7); reverbAmt = 0.15; delayFb = 0.1; }
    void mcTrain() { stereoInit(); for (double t = 0; t < total() - 0.1; t += beat / 2) panAdd(modal(note(0, 3) * 2, 0.15, { { 1, 0.05, 1 }, { 2.3, 0.03, 0.5 } }, 0.001), t + ((int) (t / (beat / 2)) % 2 ? s16 * 0.5 : 0), 0.5, 0.6);
        std::vector<double> s(N); SVF f; for (size_t i = 0; i < N; ++i) { double x = (double) i / N; s[i] = f.band(noise(), 700 * std::pow(0.5, x), 1.5, sr) * std::exp(-std::pow((x - 0.5) / 0.25, 2)); }
        for (size_t i = 0; i < N; ++i) { double x = (double) i / N; L[i] += s[i] * (1 - x); R[i] += s[i] * x; } reverbAmt = 0.2; delayFb = 0.1; }
    void mcTypewriter() { stereoInit(); grid(s16 / 2, 0.55 + 0.3 * ps(), [&](int k, double t) { (void) k; panAdd(noiseBurst(0.04, 2100, 2.5, 0.008), t, 0.3 + 0.4 * rnd(), 0.6); });
        for (double t = bar - s16; t < total(); t += bar) panAdd(modal(note(0, 6), 0.6, { { 1, 0.5, 1 }, { 2.76, 0.2, 0.3 } }, 0.0005), t, 0.7, 0.5); reverbAmt = 0.2; delayFb = 0.15; }
    void mcHydraulic() { stereoInit(); for (double t = 0; t < total() - 0.1; t += bar) { panAdd(noiseBurst(std::min(0.5, total() - t), 900, 1.0, 0.3, 300), t, 0.5, 0.6);
            if (t + beat < total()) panAdd(drumHit(50 * om_(), std::min(0.6, total() - t - beat * 0.75), 1.5, 0.1, 0), t + beat * 0.75, 0.5, 1.0); } reverbAmt = 0.3; delayFb = 0.05; }
    void mcHum() { stereoInit(); std::vector<double> s(N); double ph = 0; for (size_t i = 0; i < N; ++i) { ph += 2 * M_PI * note(0, 2) / sr; s[i] = 0.5 * std::tanh(3 * std::sin(ph)) + 0.4 * noise() * (rnd() < 0.003 * (1 + 3 * ps())); }
        panAdd(s, 0, 0.5, 0.5); reverbAmt = 0.15; delayFb = 0.1; }
    void mcJetFlyby() { stereoInit(); std::vector<double> s(N); SVF f; for (size_t i = 0; i < N; ++i) { double x = (double) i / N, c = 2200 * om_() * std::pow(0.15, x); s[i] = f.band(noise(), std::min(c, sr * 0.45), 1.2, sr) * std::exp(-std::pow((x - 0.45) / 0.22, 2)); }
        for (size_t i = 0; i < N; ++i) { double x = (double) i / N; L[i] += s[i] * std::cos(x * M_PI / 2); R[i] += s[i] * std::sin(x * M_PI / 2); } reverbAmt = 0.2; delayFb = 0.1; }


    // ================= v2.4 batch B: Arps & Stabs, Atmos, Psy Perc, Forest, Rain & Water =================
    std::vector<double> synthNote(double f, double dur, int wave, double cutoff, double envAmt, double decay, double q = 1.2) {   // filtered pluck / stab voice
        std::vector<double> s(at(dur)); double ph = 0, ph2 = 0; SVF lp;
        for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, e = std::exp(-t / decay), x;
            if (wave == 0) x = blepSaw(ph, f, sr) * 0.5 + blepSaw(ph2, f * 1.006, sr) * 0.5;
            else if (wave == 1) { x = blepPulse(ph, f, sr, 0.5) * 0.6; }
            else { ph += 2 * M_PI * f / sr; ph2 += 2 * M_PI * f * 3.5 / sr; x = std::sin(ph + 1.5 * e * std::sin(ph2)); }
            double fc = std::min(sr * 0.45, cutoff * (1 + envAmt * e)); s[i] = (wave == 2 ? x : lp.low(x, fc, q, sr)) * e; }
        fade(s, at(0.001), at(std::min(0.02, dur * 0.3))); return s; }
    std::vector<double> bubble(double f0, double rise, double decay) {      // van den Doel bubble: damped sine whose pitch rises
        std::vector<double> s(at(decay * 5)); double ph = 0; for (size_t i = 0; i < s.size(); ++i) { double t = i / sr; ph += 2 * M_PI * f0 * (1 + rise * t) / sr; s[i] = std::sin(ph) * std::exp(-t / decay); }
        fade(s, at(0.0005), at(0.004)); return s; }
    void padVoices(int nV, double f, int wave, double cut, double detune, double swell) {
        stereoInit();
        for (int v = 0; v < nV; ++v) {
            std::vector<double> s(N);
            double ph = rnd();
            double ph2 = rnd();
            SVF lp1, lp2;
            double d = 1.0 + detune * (v - (nV - 1) / 2.0) / nV;
            double lfo = rnd() * 6.0;
            for (size_t i = 0; i < N; ++i) {
                double x = (double) i / N;
                double t = i / sr;
                double y = wave == 0 ? blepSaw(ph, f * d, sr) : (ph2 += 2.0 * M_PI * f * d / sr, std::sin(ph2) + 0.25 * std::sin(2.0 * ph2));
                double fc = cut * (1.0 + 0.55 * std::sin(2.0 * M_PI * t / (bar * 2.0) + lfo));
                double filtered = lp2.low(lp1.low(y, fc, 0.75, sr), fc * 1.35, 0.707, sr);
                double att = std::clamp(x / std::max(1e-4, swell), 0.0, 1.0);
                double rel = std::clamp((1.0 - x) / 0.18, 0.0, 1.0);
                double env = (0.5 - 0.5 * std::cos(M_PI * att)) * (0.5 - 0.5 * std::cos(M_PI * rel));
                s[i] = filtered * env;
            }
            panAdd(s, 0, 0.15 + 0.7 * v / std::max(1, nV - 1), 1.0 / nV);
        }
    }
    // --- Arps & Stabs
    void arTrancePluck() { stereoInit(); auto ev = phrase(s16, 0.8, 0, 9, true); for (auto& e : ev) panAdd(synthNote(note(e.deg, 4), std::min(0.4, total() - e.t), 0, 600, 6, 0.09), e.t, 0.4 + 0.2 * rnd(), 0.6); reverbAmt = 0.2; delayFb = 0.35; }
    void arSync() { stereoInit(); auto ev = phrase(s16, 0.7, 0, 7, true); for (auto& e : ev) { auto s = synthNote(note(e.deg, 4), std::min(0.25, total() - e.t), 0, 1200, 3, 0.07, 3.0); panAdd(s, e.t, 0.5, 0.6); } reverbAmt = 0.15; delayFb = 0.4; }
    void arFMBell() { stereoInit(); auto ev = phrase(s16 * 2, 0.6, 2, 11, false); for (auto& e : ev) panAdd(synthNote(note(e.deg, 5), std::min(0.9, total() - e.t), 2, 0, 0, 0.3), e.t, rnd(), 0.5); reverbAmt = 0.3; delayFb = 0.35; }
    void arSupersawStab() { stereoInit(); grid(s16 * 2, 0.35, [&](int k, double t) { (void) k; for (int c : { 0, 2, 4 }) for (int d = 0; d < 3; ++d) {
            auto s = synthNote(note(c, 3) * (1 + 0.007 * (d - 1)), std::min(0.3, total() - t), 0, 900, 4, 0.12); panAdd(s, t, 0.2 + 0.3 * d, 0.2); } }); reverbAmt = 0.25; delayFb = 0.3; }
    void arRaveOrgan() { stereoInit(); grid(s16, 0.4, [&](int k, double t) { (void) k; for (int c : { 0, 2, 4 }) { auto s = synthNote(note(c, 4), std::min(0.15, total() - t), 1, 2500, 1, 0.1); panAdd(s, t, 0.5, 0.35); } }); reverbAmt = 0.2; delayFb = 0.3; }
    void arChordPluck() { stereoInit(); int base = rndi(0, 3); for (int k = 0; k < (int) (total() / s16); ++k) { int deg = base + (k % 3) * 2 + ((k / 8) % 2 ? 1 : 0);
            panAdd(synthNote(note(deg, 4), std::min(0.3, total() - k * s16), 0, 800, 5, 0.08), k * s16, 0.3 + 0.2 * (k % 3), 0.5); } reverbAmt = 0.2; delayFb = 0.3; }
    void arOctaveBounce() { stereoInit(); int deg = rndi(0, 4); for (int k = 0; k < (int) (total() / s16); ++k) { if (k % 16 == 0) deg = rndi(0, 4);
            panAdd(synthNote(note(deg, k % 2 ? 4 : 3), std::min(0.2, total() - k * s16), 0, 700, 5, 0.06), k * s16, k % 2 ? 0.6 : 0.4, 0.6); } reverbAmt = 0.15; delayFb = 0.3; }
    void arSquareLead() { stereoInit(); auto ev = phrase(s16, 0.6, 0, 8, true); for (auto& e : ev) panAdd(synthNote(note(e.deg, 4), std::min(e.len * 0.9, total() - e.t), 1, 1800, 1.5, 0.25), e.t, 0.5, 0.5); reverbAmt = 0.2; delayFb = 0.35; }
    void arPumpStabs() { stereoInit(); for (double t = 0; t < total() - 0.05; t += beat) { for (int c : { 0, 2, 4, 7 }) { auto s = synthNote(note(c, 3), std::min(beat, total() - t), 0, 1500, 1, 1.0);
                for (size_t i = 0; i < s.size(); ++i) s[i] *= std::min(1.0, (i / sr) / (beat * 0.45));                                        // sidechain-style pump
                panAdd(s, t, 0.3 + 0.13 * c / 2, 0.25); } } reverbAmt = 0.25; delayFb = 0.1; }
    void arEchoes() { stereoInit(); auto ev = phrase(beat, 0.5, 0, 9, false); for (auto& e : ev) panAdd(synthNote(note(e.deg, 4), 0.3, 0, 1000, 4, 0.08), e.t, rnd(), 0.6); reverbAmt = 0.3; delayFb = 0.6; }
    void arPhrygianRun() { stereoInit(); double step = s16 / 2; for (double t0 = 0; t0 < total() - 0.1; t0 += bar) { int d = rndi(7, 10);
            for (int k = 0; k < 8 && t0 + k * step < total(); ++k) panAdd(synthNote(note(d - k, 4), 0.15, 0, 1400, 3, 0.05), t0 + bar - 8 * step + k * step, 0.5, 0.6); } reverbAmt = 0.2; delayFb = 0.35; }
    // --- Atmos
    void atDarkDrone() { padVoices(4, note(0, 2), 0, 500, 0.012, 0.3); reverbAmt = 0.4; delayFb = 0.1; }
    void atShimmerPad() { padVoices(4, note(0, 4), 1, 3000, 0.004, 0.4); reverbAmt = 0.55; delayFb = 0.3; }
    void atEvolvingPad() { stereoInit(); for (int v = 0; v < 3; ++v) { auto vw = [&, v](double t) { return path({ VA, VO, VU, VE, VA }, std::fmod(t / total() + v * 0.2, 1.0)); };
            auto s = sing(total(), [&, v](double t) { return note(v * 2, 3) * (1 + 0.003 * std::sin(t + v)); }, vw, [&](double t) { return swell(t / total(), 0.3, 0.2); }, 0.03, 0.002);
            panAdd(s, 0, 0.2 + 0.3 * v, 0.35); } reverbAmt = 0.45; delayFb = 0.15; }
    void atBreathPad() { stereoInit(); for (int ch = 0; ch < 2; ++ch) { std::vector<double> s(N); Reso r[2]; double pk = 0;
            for (size_t i = 0; i < N; ++i) { double x = (double) i / N; if (i % 32 == 0) { Vowel v = path({ VU, VA, VO, VU }, std::fmod(x + ch * 0.3, 1.0)); r[0].set(v.f[0] * om_(), 60, sr); r[1].set(v.f[1] * om_(), 80, sr); }
                pk += 0.1 * (noise() - pk); s[i] = (r[0](pk) + 0.6 * r[1](pk)) * swell(x, 0.25, 0.2); } (ch ? R : L) = s; } stereoDone = true; monoSafe(); reverbAmt = 0.4; delayFb = 0.1; }
    void atCosmicWash() { stereoInit(); for (int ch = 0; ch < 2; ++ch) { std::vector<double> s(N); SVF f; double pk = 0;
            for (size_t i = 0; i < N; ++i) { double x = (double) i / N, t = i / sr; pk += 0.15 * (noise() - pk); s[i] = f.band(pk, note((int) (x * 6) % 5, 4) * (ch ? 1.01 : 1), 12, sr) * swell(x, 0.3, 0.2) * (0.6 + 0.4 * std::sin(t * 0.7 + ch)); }
            (ch ? R : L) = s; } stereoDone = true; monoSafe(); reverbAmt = 0.5; delayFb = 0.2; }
    void atDreamStrings() { padVoices(6, note(0, 3), 0, 2000, 0.01, 0.35); reverbAmt = 0.45; delayFb = 0.1; }
    void atSubDrone() { stereoInit(); std::vector<double> s(N); double ph = 0; for (size_t i = 0; i < N; ++i) { double x = (double) i / N; ph += 2 * M_PI * note(0, 2) / sr; s[i] = std::tanh(1.8 * std::sin(ph)) * swell(x, 0.2, 0.2); }
        panAdd(s, 0, 0.5, 0.6); reverbAmt = 0.2; delayFb = 0.0; }
    void atGlassPad() { stereoInit(); for (int c : { 0, 2, 4, 6 }) { std::vector<double> s(N); double pc = 0, pm = 0; for (size_t i = 0; i < N; ++i) { double x = (double) i / N;
            pc += 2 * M_PI * note(c, 4) / sr; pm += 2 * M_PI * note(c, 4) * 2 / sr; s[i] = std::sin(pc + 0.8 * std::sin(pm)) * swell(x, 0.3, 0.25); } panAdd(s, 0, 0.2 + 0.2 * c / 2, 0.25); }
        reverbAmt = 0.5; delayFb = 0.2; }
    void atTidePad() { padVoices(4, note(0, 3), 0, 1200, 0.008, 0.2); for (size_t i = 0; i < N; ++i) { double w = 0.35 + 0.65 * std::pow(0.5 - 0.5 * std::cos(2 * M_PI * i / sr / (bar * 2)), 1.5); L[i] *= w; R[i] *= w; }
        reverbAmt = 0.45; delayFb = 0.15; }
    void atNightAir() { stereoInit(); for (int ch = 0; ch < 2; ++ch) { std::vector<double> s(N); SVF f; double pk = 0; for (size_t i = 0; i < N; ++i) { pk += 0.05 * (noise() - pk); s[i] = f.low(pk, 600, 0.7, sr) * 2 * swell((double) i / N, 0.2, 0.2); } (ch ? R : L) = s; }
        stereoDone = true; for (int k = 0; k < howMany(1, 1); ++k) panAdd(toneBurst(note(rndi(0, 6), 6), note(rndi(0, 6), 6), 0.4, 0, 0.12), startIn(0.4), rnd(), 0.12); monoSafe(); reverbAmt = 0.5; delayFb = 0.3; }
    // --- Psy Perc
    void pcRimClicks() { stereoInit(); grid(s16, 0.45, [&](int k, double t) { (void) k; panAdd(modal(1700 * om_(), 0.08, { { 1, 0.02, 1 }, { 2.7, 0.01, 0.6 } }, 0.0004), t, 0.3 + 0.4 * rnd(), 0.6); }); reverbAmt = 0.15; delayFb = 0.25; }
    void pcTomRolls() { stereoInit(); for (double t0 = bar - beat; t0 < total(); t0 += bar) for (int k = 0; k < 8; ++k) panAdd(drumHit((180 - 12 * k) * om_(), 0.3, 0.8, 0.05, 0), t0 + k * s16 / 2, 0.3 + 0.05 * k, 0.5 + 0.06 * k);
        reverbAmt = 0.2; delayFb = 0.1; }
    void pcMetalTicks() { stereoInit(); grid(s16, 0.55, [&](int k, double t) { (void) k; panAdd(modal(2200 * om_() * (0.9 + 0.2 * rnd()), 0.1, { { 1, 0.03, 1 }, { 2.41, 0.02, 0.7 }, { 3.9, 0.01, 0.4 } }, 0.0003), t, rnd(), 0.4); });
        reverbAmt = 0.2; delayFb = 0.3; }
    void pcWoodBlocks() { stereoInit(); grid(s16, 0.4, [&](int k, double t) { (void) k; panAdd(modal(note(rndi(0, 4), 5), 0.12, { { 1, 0.05, 1 }, { 3.1, 0.02, 0.3 } }, 0.0006), t, 0.3 + 0.4 * rnd(), 0.6); }); reverbAmt = 0.15; delayFb = 0.25; }
    void pcSnapClaps() { stereoInit(); for (double t = beat; t < total() - 0.05; t += beat * 2) { for (int r = 0; r < 3; ++r) panAdd(noiseBurst(0.15, 1500 * om_(), 1.2, r == 2 ? 0.06 : 0.008), t + r * 0.009, 0.4 + 0.1 * r, 0.6); }
        reverbAmt = 0.3; delayFb = 0.1; }
    void pcHatShuffle() { stereoInit(); for (int k = 0; k < (int) (total() / s16); ++k) { if (k % 4 == 0) continue; double sw = (k % 2) ? s16 * 0.12 : 0; panAdd(noiseBurst(0.08, 3600 * std::sqrt(om_()), 1.8, k % 4 == 2 ? 0.05 : 0.02), k * s16 + sw, 0.6, k % 4 == 2 ? 0.6 : 0.35); }
        reverbAmt = 0.1; delayFb = 0.1; }
    void pcConga() { stereoInit(); static const int pat[16] = { 1, 0, 2, 0, 1, 1, 2, 0, 1, 0, 2, 2, 1, 0, 2, 0 };
        for (int k = 0; k < (int) (total() / s16); ++k) { int h = pat[k % 16]; if (!h) continue; panAdd(drumHit((h == 1 ? 190 : 260) * om_(), 0.3, 0.6, 0.15, 0.05), k * s16, h == 1 ? 0.4 : 0.6, h == 1 ? 0.8 : 0.6); }
        reverbAmt = 0.15; delayFb = 0.1; }
    void pcGlitchPerc() { stereoInit(); grid(s16 / 2, 0.4, [&](int k, double t) { (void) k; auto s = rnd() < 0.5 ? noiseBurst(0.05, 1500 + 3000 * rnd(), 3, 0.01) : toneBurst(note(rndi(0, 6), 5), note(0, 3), 0.04, 1, 0.02);
            double q = 4 + 8 * rnd(); for (auto& v : s) v = std::round(v * q) / q; panAdd(s, t, rnd(), 0.5); }); reverbAmt = 0.1; delayFb = 0.3; }
    // --- Forest
    void foNightingale() { stereoInit(); for (int c = 0; c < howMany(0.8, 1.0); ++c) { double t0 = startIn(1.5); int notes = 4 + rndi(0, 8);
            for (int k = 0; k < notes; ++k) { double f = (1300 + 1300 * rnd()) * om_(); panAdd(toneBurst(f, f * (0.75 + 0.5 * rnd()), 0.07, 0, 0.04), t0 + k * 0.08, 0.3 + 0.4 * rnd(), 0.5); } } reverbAmt = 0.35; delayFb = 0.1; }
    void foCuckoo() { stereoInit(); for (double t = beat; t < total() - 0.6; t += bar) { panAdd(toneBurst(note(4, 4), note(4, 4) * 0.98, 0.25, 0, 0.15), t, 0.3, 0.6); panAdd(toneBurst(note(2, 4), note(2, 4) * 0.98, 0.3, 0, 0.18), t + 0.3, 0.3, 0.6); }
        reverbAmt = 0.45; delayFb = 0.15; }
    void foTreeCreak() { stereoInit(); for (int c = 0; c < howMany(0.5, 0.5); ++c) { double d = 0.8 + rnd(); std::vector<double> s(at(d)); double ph = 0;
            for (size_t i = 0; i < s.size(); ++i) { double t = i / sr, f = 30 + 25 * std::sin(M_PI * t / d); ph += f / sr; s[i] = (ph - std::floor(ph) < 0.05 ? 1.0 : 0.0) * std::sin(M_PI * t / d); }
            SVF b; for (auto& v : s) v = b.band(v, 700 * om_(), 3, sr); panAdd(s, startIn(d), rnd(), 0.8); } reverbAmt = 0.35; delayFb = 0.1; }
    void foPineWind() { stereoInit(); for (int ch = 0; ch < 2; ++ch) { std::vector<double> s(N); SVF f; double pk = 0; for (size_t i = 0; i < N; ++i) { double t = i / sr, g = 0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * 1.5) + ch);
            pk += 0.2 * (noise() - pk); s[i] = f.band(pk, (800 + 1400 * g) * om_(), 1.5, sr) * (0.3 + 0.7 * g) * swell((double) i / N, 0.15, 0.15); } (ch ? R : L) = s; } stereoDone = true; monoSafe(); reverbAmt = 0.3; delayFb = 0.05; }
    void foFireflies() { stereoInit(); for (int k = 0; k < howMany(6, 6); ++k) panAdd(toneBurst(note(rndi(0, 9), 5), note(rndi(0, 9), 5), 0.2, 0, 0.06), startIn(0.2), rnd(), 0.25); reverbAmt = 0.55; delayFb = 0.35; }
    void foDeerSteps() { stereoInit(); for (double t = 0; t < total() - 0.2; t += beat * (0.8 + 0.4 * rnd())) { panAdd(noiseBurst(0.12, 900 * om_(), 1.0, 0.03), t, 0.5, 0.7); panAdd(noiseBurst(0.08, 2500 * std::sqrt(om_()), 1.5, 0.015), t + 0.02, 0.55, 0.3); }
        reverbAmt = 0.2; delayFb = 0.05; }
    void foForestDrone() { padVoices(3, note(0, 2), 1, 400, 0.01, 0.3); for (int k = 0; k < howMany(2, 2); ++k) panAdd(noiseBurst(0.3, 2000, 1, 0.1), startIn(0.3), rnd(), 0.15); reverbAmt = 0.4; delayFb = 0.1; }
    // --- Rain & Water
    void rwTinRoof() { stereoInit(); for (int k = 0; k < (int) (total() * (25 + 25 * ps())); ++k) panAdd(modal(2200 * om_() * (0.7 + 0.6 * rnd()), 0.12, { { 1, 0.05, 1 }, { 2.3, 0.03, 0.5 } }, 0.0003), startIn(0.12), rnd(), 0.15 + 0.2 * rnd());
        reverbAmt = 0.25; delayFb = 0.05; }
    void rwPuddles() { stereoInit(); for (int k = 0; k < (int) (total() * (8 + 10 * ps())); ++k) panAdd(bubble(note(rndi(0, 9), 5), 2 + 4 * rnd(), 0.015 + 0.02 * rnd()), startIn(0.2), rnd(), 0.4); reverbAmt = 0.25; delayFb = 0.15; }
    void rwOceanWaves() { stereoInit(); for (int ch = 0; ch < 2; ++ch) { std::vector<double> s(N); SVF f; double pk = 0; for (size_t i = 0; i < N; ++i) { double t = i / sr, ph = std::fmod(t / (bar * 1.5) + ch * 0.1, 1.0), w = std::pow(std::sin(M_PI * ph), 3);
            pk += 0.25 * (noise() - pk); s[i] = f.low(pk, (300 + 2200 * w) * om_(), 0.7, sr) * (0.2 + 0.8 * w); } (ch ? R : L) = s; } stereoDone = true; monoSafe(); reverbAmt = 0.25; delayFb = 0.0; }
    void rwRiverRocks() { stereoInit(); for (int k = 0; k < (int) (total() * (40 + 30 * ps())); ++k) panAdd(bubble((300 + 900 * rnd()) * om_(), 3 + 5 * rnd(), 0.006 + 0.01 * rnd()), startIn(0.1), rnd(), 0.25);
        std::vector<double> bed(N); SVF f; double pk = 0; for (size_t i = 0; i < N; ++i) { pk += 0.2 * (noise() - pk); bed[i] = f.band(pk, 900 * om_(), 0.8, sr) * 0.3; } panAdd(bed, 0, 0.5, 1.0); reverbAmt = 0.2; delayFb = 0.0; }
    void rwDripDelay() { stereoInit(); grid(s16 * 2, 0.35, [&](int k, double t) { (void) k; panAdd(bubble(note(rndi(0, 6), 5), 1.5, 0.03), t, rnd(), 0.7); }); reverbAmt = 0.4; delayFb = 0.55; }
    void rwStormWind() { stereoInit(); for (int ch = 0; ch < 2; ++ch) { std::vector<double> s(N); SVF f, g; double pk = 0; for (size_t i = 0; i < N; ++i) { double t = i / sr, gust = 0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * 0.9) + ch * 2);
            pk += 0.3 * (noise() - pk); s[i] = f.band(pk, (400 + 900 * gust) * om_(), 2, sr) * (0.3 + 0.7 * gust) + 0.4 * g.band(noise(), 3000, 0.6, sr) * 0.5; } (ch ? R : L) = s; } stereoDone = true; monoSafe(); reverbAmt = 0.25; delayFb = 0.0; }
    void rwFountain() { stereoInit(); for (int k = 0; k < (int) (total() * 60); ++k) panAdd(bubble((900 + 1500 * rnd()) * om_(), 4 + 6 * rnd(), 0.004 + 0.006 * rnd()), startIn(0.05), 0.3 + 0.4 * rnd(), 0.15); reverbAmt = 0.3; delayFb = 0.0; }


    // ================= v2.4 batch C: Underwater, Mystic India, Downlifters, Voices, Psy Classics, Horror, Ear Candy =================
    std::vector<double> sweepTone(double f0, double f1, double dur, double ampA, double ampR) {   // smooth glide with attack/release
        std::vector<double> s(at(dur)); double ph = 0; for (size_t i = 0; i < s.size(); ++i) { double x = (double) i / s.size(); ph += 2 * M_PI * f0 * std::pow(f1 / f0, x) / sr;
            s[i] = (std::sin(ph) + 0.25 * std::sin(2 * ph)) * swell(x, ampA, ampR); } return s; }
    // --- Underwater
    void uwSonarDeep() { stereoInit(); for (double t = 0; t < total() - 0.1; t += bar) panAdd(toneBurst(note(0, 4), note(0, 4) * 0.995, std::min(1.2, total() - t), 0, 0.4), t, 0.5, 0.7); reverbAmt = 0.6; delayFb = 0.45; }
    void uwSubmarine() { stereoInit(); std::vector<double> s(N); double ph = 0; SVF f; for (size_t i = 0; i < N; ++i) { double t = i / sr; ph += 2 * M_PI * note(0, 1) * 2 / sr;
            s[i] = f.low(std::tanh(2 * std::sin(ph)) + 0.3 * noise(), 250 * om_(), 1.5, sr) * (0.8 + 0.2 * std::sin(2 * M_PI * 0.25 * t)); } fade(s, at(0.05), at(0.1)); panAdd(s, 0, 0.5, 0.8); reverbAmt = 0.4; delayFb = 0.1; }
    void uwBubbleStream() { stereoInit(); int n = (int) (total() * (15 + 15 * ps())); for (int k = 0; k < n; ++k) { double t = startIn(0.1), x = t / total();
            panAdd(bubble((200 + 900 * x + 300 * rnd()) * om_(), 3 + 4 * rnd(), 0.01 + 0.02 * rnd()), t, 0.4 + 0.2 * rnd(), 0.35); } reverbAmt = 0.4; delayFb = 0.1; }
    void uwCoralClicks() { stereoInit(); int n = (int) (total() * (60 + 60 * ps())); for (int k = 0; k < n; ++k) panAdd(noiseBurst(0.01, 1800 * om_(), 2, 0.002), startIn(0.01), rnd(), 0.15 + 0.3 * rnd()); reverbAmt = 0.35; delayFb = 0.05; }
    void uwAbyss() { padVoices(3, note(0, 1) * 2, 1, 250, 0.015, 0.4); reverbAmt = 0.55; delayFb = 0.1; }
    void uwWhaleLow() { stereoInit(); for (int c = 0; c < howMany(0.4, 0.4); ++c) { double d = 1.5 + 1.5 * rnd(); auto s = sweepTone(note(rndi(0, 4), 2), note(rndi(0, 4), 2) * (rnd() < 0.5 ? 0.7 : 1.4), d, 0.3, 0.3);
            panAdd(s, startIn(d), rnd(), 0.7); } reverbAmt = 0.6; delayFb = 0.3; }
    void uwPressure() { stereoInit(); for (int c = 0; c < howMany(1, 1); ++c) { auto s = modal(90 * om_() * (0.8 + 0.4 * rnd()), 1.2, { { 1, 0.6, 1 }, { 1.47, 0.4, 0.6 }, { 2.3, 0.3, 0.4 }, { 3.1, 0.2, 0.2 } }, 0.02, 0, -0.05);
            panAdd(s, startIn(1.2), rnd(), 0.7); } reverbAmt = 0.5; delayFb = 0.1; }
    void uwKelp() { stereoInit(); for (int ch = 0; ch < 2; ++ch) { std::vector<double> s(N); SVF f; double pk = 0; for (size_t i = 0; i < N; ++i) { double t = i / sr, sw = 0.5 + 0.5 * std::sin(2 * M_PI * t / (bar * 2) + ch * 1.5);
            pk += 0.08 * (noise() - pk); s[i] = f.low(pk, (150 + 500 * sw) * om_(), 1.2, sr) * 3; } (ch ? R : L) = s; } monoSafe(); reverbAmt = 0.45; delayFb = 0.05; }
    void uwDive() { stereoInit(); std::vector<double> s(N); double ph = 0; SVF f; for (size_t i = 0; i < N; ++i) { double x = (double) i / N; ph += 2 * M_PI * note(0, 3) * std::pow(0.25, x) / sr;
            s[i] = f.low(std::sin(ph) + 0.3 * std::sin(3 * ph) + 0.15 * noise(), 3000 * std::pow(0.05, x), 1.0, sr) * swell(x, 0.05, 0.1); } panAdd(s, 0, 0.5, 0.8); reverbAmt = 0.5; delayFb = 0.2; }
    // --- Mystic India
    void inKeherwa() { stereoInit(); static const int bol[8] = { 3, 1, 0, 1, 0, 2, 3, 1 };   // Dha Ge Na Ti Na Ka Dhi Na (8-beat Keherwa), 0 Na 1 Tin 2 Ka 3 Dha
        double sa = note(0, 4); for (int k = 0; k < (int) (total() / (s16 * 2)); ++k) { int b = bol[k % 8]; double t = k * s16 * 2;
            if (b != 2) panAdd(modal(sa, 0.5, { { 1, b == 0 ? 0.12 : 0.4, 1 }, { 2, 0.25, 0.5 }, { 3, 0.15, 0.3 }, { 4, 0.1, 0.2 } }, b == 0 ? 0.0008 : 0.002), t, 0.6, 0.5);
            else panAdd(noiseBurst(0.05, 1200, 2, 0.015), t, 0.6, 0.4);
            if (b == 3) panAdd(drumHit(68 * om_(), 0.5, 1.5, 0.05, 0.4), t, 0.4, 0.7); } reverbAmt = 0.15; delayFb = 0.1; }
    void inJhala() { stereoInit(); for (int k = 0; k < (int) (total() / (s16 / 2)); ++k) { bool chik = k % 2 == 1; double f = chik ? note(0, 5) : note(rndi(0, 4), 4);
            panAdd(pluck(f, 0.3, chik ? 0.5 : 1.5, chik ? 0.8 : 0.6, 0.12, 0.7), k * s16 / 2, chik ? 0.65 : 0.4, chik ? 0.35 : 0.6); } reverbAmt = 0.2; delayFb = 0.15; }
    void inShehnai() { stereoInit(); auto ev = phrase(beat / 2, 0.6, 0, 8, true); std::vector<double> s(N, 0.0); double f = note(0, 4), ph = 0; size_t e = 0; Reso r1, r2; r1.set(1100, 120, sr); r2.set(2600, 200, sr);
        for (size_t i = 0; i < N; ++i) { double t = i / sr; while (e + 1 < ev.size() && t >= ev[e + 1].t) ++e; double target = note(ev.empty() ? 0 : ev[e].deg, 4); f += (target - f) * 0.002;
            double reed = 0.625 * blepPulse(ph, f * (1.0 + 0.006 * std::sin(2.0 * M_PI * 6.0 * t)), sr, 0.2) + 0.375;   // double reed: narrow buzzy pulse
            s[i] = (0.5 * r1(reed) + 0.35 * r2(reed) + 0.1 * reed) * std::min(1.0, t / 0.05) * std::min(1.0, (total() - t) / 0.1); }
        panAdd(s, 0, 0.5, 0.8); reverbAmt = 0.3; delayFb = 0.25; }
    void inSantoor() { stereoInit(); auto ev = phrase(s16, 0.7, 0, 10, true); for (auto& e : ev) for (int tr = 0; tr < (ps() > 0.5 ? 2 : 1); ++tr)
            panAdd(pluck(note(e.deg, 4), std::min(1.2, total() - e.t), 1.8, 0.62, 0.08, 0.0), e.t + tr * s16 / 2, 0.3 + 0.4 * (e.deg % 5) / 4.0, 0.45); reverbAmt = 0.3; delayFb = 0.2; }
    void inGhungroo() { stereoInit(); grid(s16, 0.55, [&](int k, double t) { (void) k; for (int b = 0; b < 4; ++b) panAdd(modal(2900 * std::sqrt(om_()) * (0.85 + 0.3 * rnd()), 0.12, { { 1, 0.06, 1 }, { 1.53, 0.04, 0.5 } }, 0.0004), t + 0.004 * b, rnd(), 0.18); });
        reverbAmt = 0.25; delayFb = 0.15; }
    void inManjira() { stereoInit(); for (double t = 0; t < total() - 0.1; t += beat) { bool open = (int) (t / beat) % 2 == 0;
            panAdd(modal(note(0, 5) * 1.5, open ? 1.2 : 0.15, { { 1, open ? 0.8 : 0.08, 1 }, { 2.16, 0.5, 0.6 }, { 3.62, 0.3, 0.4 }, { 5.07, 0.2, 0.3 } }, 0.0005, 3.0), t, 0.55, open ? 0.6 : 0.4); }
        reverbAmt = 0.25; delayFb = 0.1; }
    void inMantraDrone() { stereoInit(); for (int v = 0; v < 3; ++v) { auto s = sing(total(), [&, v](double t) { return note(v == 2 ? 4 : 0, v == 0 ? 2 : 3) * vib(t, 0.003, 4.5, v, 1.0); },
            [&](double t) { return path({ VO, VU, VO, VA, VO }, t / total()); }, [&](double t) { return swell(t / total(), 0.2, 0.2); }, 0.05, 0.003); panAdd(s, 0, 0.3 + 0.2 * v, 0.4); }
        reverbAmt = 0.45; delayFb = 0.1; }
    void inAlaap() { stereoInit(); auto ev = phrase(beat, 0.6, 0, 7, true); for (auto& e : ev) { double d = std::min(total() - e.t, e.len * 1.5 + 0.5);
            panAdd(pluck(note(e.deg, 3), d, 3.0, 0.55, 0.13, 1.0, rnd() < 0.5 ? note(e.deg + (rnd() < 0.5 ? 1 : -1), 3) : 0, 0.35), e.t, 0.5, 0.8); } reverbAmt = 0.35; delayFb = 0.2; }
    void inVeena() { stereoInit(); auto ev = phrase(beat / 2, 0.5, 0, 7, true); for (auto& e : ev) panAdd(pluck(note(e.deg, 2), std::min(total() - e.t, 2.0), 2.5, 0.45, 0.2, 0.5, rnd() < 0.4 ? note(e.deg + 1, 2) : 0, 0.3), e.t, 0.45, 0.8);
        reverbAmt = 0.3; delayFb = 0.15; }
    // --- Downlifters
    void dnSawDive() { stereoInit(); for (int v = 0; v < 3; ++v) { std::vector<double> s(N); double ph = 0; SVF f; for (size_t i = 0; i < N; ++i) { double x = (double) i / N, fr = note(0, 5) * std::pow(0.25, x) * (1 + 0.008 * (v - 1));
            s[i] = f.low(blepSaw(ph, fr, sr), 6000 * std::pow(0.08, x), 1.0, sr) * swell(x, 0.01, 0.15) * (1 - 0.7 * x); } panAdd(s, 0, 0.2 + 0.3 * v, 0.35); } reverbAmt = 0.3; delayFb = 0.2; }
    void dnNoiseFall() { stereoInit(); for (int ch = 0; ch < 2; ++ch) { std::vector<double> s(N); SVF f; for (size_t i = 0; i < N; ++i) { double x = (double) i / N; s[i] = f.band(noise(), 4000 * om_() * std::pow(0.05, x), 1.5, sr) * std::pow(1 - x, 1.5); }
            (ch ? R : L) = s; } monoSafe(); reverbAmt = 0.3; delayFb = 0.1; }
    void dnBubbleDown() { stereoInit(); int n = (int) (total() * 20); for (int k = 0; k < n; ++k) { double t = startIn(0.1), x = t / total(); panAdd(bubble(note(rndi(0, 6), 5) * std::pow(0.2, x), -2, 0.02), t, rnd(), 0.4 * (1 - x) + 0.05); }
        reverbAmt = 0.35; delayFb = 0.2; }
    void dnChoirFall() { stereoInit(); double T = total(); for (int v = 0; v < 4; ++v) { static const int d[4] = { 0, 2, 4, 7 };
            auto s = sing(T, [&, v](double t) { return note(d[v], 3) * std::pow(0.5, t / T); }, [&](double t) { return path({ VA, VO, VU }, t / T); }, [&](double t) { return std::pow(1 - t / T, 1.2); }, 0.06);
            panAdd(s, 0, 0.2 + 0.2 * v, 0.3); } reverbAmt = 0.45; delayFb = 0.15; }
    // --- Voices
    void voFemaleChoir() { stereoInit(); double T = total(); for (int v = 0; v < 5; ++v) { static const int d[5] = { 0, 2, 4, 7, 9 };
            auto s = sing(T, [&, v](double t) { return note(d[v], 4) * vib(t, 0.009, 5.3 + 0.2 * v, v, 0.6); },
                [&](double t) { Vowel w = path({ VA, VO, VA }, t / T); for (int q = 0; q < 4; ++q) w.f[q] *= 1.17; return w; }, [&](double t) { return swell(t / T, 0.2, 0.25); }, 0.07);   // female formants ~17% higher
            panAdd(s, 0, 0.1 + 0.2 * v, 0.25); } reverbAmt = 0.45; delayFb = 0.1; }
    void voChantPulse() { stereoInit(); std::vector<Syl> pat; for (int k = 0; k < 8; ++k) pat.push_back({ k % 4 == 3 ? 1 : 0, 'h', k % 2 ? VA : VO, 0.5, rnd() < 0.2 });
        group(pat, 2, 5, 1.0, 0.1, 0.9, true); reverbAmt = 0.3; delayFb = 0.25; }
    void voSopranoVocalise() { stereoInit(); auto ev = phrase(beat, 0.6, 2, 9, true); std::vector<double> mixd(N, 0.0);
        for (auto& e : ev) { double d = std::min(total() - e.t, e.len); if (d < 0.1) continue; double f = note(e.deg, 4) * 2;
            auto s = sing(d, [&](double t) { return f * (1 - 0.02 * std::exp(-t * 12)) * vib(t, 0.012, 5.5, e.t, 0.3); }, [&](double t) { (void) t; Vowel w = vowel(VA); for (int q = 0; q < 4; ++q) w.f[q] *= 1.25; return w; },
                [&](double t) { return std::min(1.0, t / 0.06) * std::min(1.0, (d - t) / 0.12); }, 0.05); add(mixd, at(e.t), s, 0.8); }
        panAdd(mixd, 0, 0.5, 1.0); reverbAmt = 0.45; delayFb = 0.25; }
    // --- Psy Classics
    void pcDopplerFly() { stereoInit(); for (double t0 = 0; t0 < total() - 0.5; t0 += bar * 2) { double d = std::min(bar * 2, total() - t0); std::vector<double> l(at(d)), r(at(d)); double ph = 0;
            for (size_t i = 0; i < l.size(); ++i) { double x = (double) i / l.size(), fr = note(0, 4) * (1 + 0.12 * std::tanh((0.5 - x) * 8)), g = std::exp(-std::pow((x - 0.5) / 0.2, 2));
                double y = blepSaw(ph, fr, sr) * 0.4 * g; l[i] = y * std::cos(x * M_PI / 2); r[i] = y * std::sin(x * M_PI / 2); } add(L, at(t0), l); add(R, at(t0), r); } reverbAmt = 0.25; delayFb = 0.25; }
    void pcBufferStutter() { stereoInit(); std::vector<double> src(at(beat)); for (int k = 0; k < 4; ++k) add(src, at(k * s16), synthNote(note(rndi(0, 6), 4), s16 * 0.9, 0, 900, 4, 0.08));
        for (double t0 = 0; t0 < total() - 0.05; t0 += beat) { int cut = rnd() < 0.5 ? 1 : rnd() < 0.5 ? 2 : 4; double len = beat / cut;
            for (int r = 0; r < cut && t0 + r * len < total(); ++r) { std::vector<double> sl(src.begin(), src.begin() + std::min(src.size(), at(len))); fade(sl, at(0.002), at(0.004)); panAdd(sl, t0 + r * len, 0.5, 0.7); } }
        reverbAmt = 0.15; delayFb = 0.25; }
    void pcTranceGatePad() { padVoices(4, note(0, 3), 0, 1500, 0.01, 0.1); std::vector<int> g(16); for (int k = 0; k < 16; ++k) g[(size_t) k] = k % 4 != 3 && prnd() < 0.75; double sm = 0, k1 = std::exp(-1 / (0.003 * sr));
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int k = (int) (t / s16) % 16; double tg = g[(size_t) k] && std::fmod(t, s16) < s16 * 0.7 ? 1.0 : 0.0; sm = tg + (sm - tg) * k1; L[i] *= sm; R[i] *= sm; }
        reverbAmt = 0.25; delayFb = 0.25; }
    void pcAcidRun() { stereoInit(); std::vector<int> deg(16), acc(16), sl(16); for (int k = 0; k < 16; ++k) { deg[(size_t) k] = prnd() < 0.6 ? 0 : prndi(1, 5); acc[(size_t) k] = prnd() < 0.3; sl[(size_t) k] = prnd() < 0.2; }
        std::vector<double> s(N); double ph = 0, f = note(0, 2), env = 0; SVF lp;
        for (size_t i = 0; i < N; ++i) { double t = i / sr; int k = (int) (t / s16) % 16; double ts = std::fmod(t, s16); if (ts < 1 / sr) env = acc[(size_t) k] ? 1.0 : 0.6;
            double target = note(deg[(size_t) k], 2) * (deg[(size_t) k] > 3 ? 2 : 1); f += (target - f) * (sl[(size_t) k] ? 0.0015 : 0.05); env *= std::exp(-1 / (0.12 * sr));
            double fc = 250 + 3000 * env * (0.6 + 0.6 * ps()); s[i] = std::tanh(2 * lp.low(blepSaw(ph, f, sr), fc, 6 + 6 * acc[(size_t) k], sr)) * (ts < s16 * 0.85 ? 1.0 : 0.6); }
        Biquad hp = Biquad::hp(110, sr); for (auto& v : s) v = hp(v); panAdd(s, 0, 0.5, 0.8); reverbAmt = 0.1; delayFb = 0.3; }
    void pcHoover() { stereoInit(); for (double t0 = 0; t0 < total() - 0.1; t0 += bar) { double d = std::min(bar, total() - t0); for (int v = 0; v < 5; ++v) { std::vector<double> s(at(d)); double ph = rnd();
            for (size_t i = 0; i < s.size(); ++i) {
                double x = (double) i / s.size();
                double fr = note(0, 3) * (1.0 + 0.5 * std::exp(-x * 8.0)) * (1.0 + 0.01 * (v - 2));
                double pw = 0.5 + 0.35 * std::sin(2.0 * M_PI * 3.0 * x + v);
                s[i] = blepPulse(ph, fr, sr, pw) * 0.5 * swell(x, 0.02, 0.2);
            }
            SVF f; for (auto& q : s) q = f.low(q, 2500, 0.8, sr); panAdd(s, t0, 0.1 + 0.2 * v, 0.25); } } reverbAmt = 0.25; delayFb = 0.2; }
    void pcReeseGrowl() { stereoInit(); std::vector<double> s(N); double a = 0, b = 0; SVF f; for (size_t i = 0; i < N; ++i) { double t = i / sr, fr = note(0, 2);
            double y = blepSaw(a, fr, sr) + blepSaw(b, fr * 1.012, sr); s[i] = std::tanh(1.5 * f.low(y, 300 + 1200 * (0.5 + 0.5 * std::sin(2 * M_PI * t / beat)), 2.5, sr)); }
        Biquad hp = Biquad::hp(120, sr); for (auto& v : s) v = hp(v); fade(s, at(0.01), at(0.05)); panAdd(s, 0, 0.5, 0.7); reverbAmt = 0.1; delayFb = 0.1; }
    void pcGoaLeadRiff() { stereoInit(); auto ev = phrase(s16, 0.65, 0, 9, true); for (auto& e : ev) { auto s = synthNote(note(e.deg, 4), std::min(e.len * 0.95, total() - e.t), 0, 1600, 2, 0.4, 2.0);
            panAdd(s, e.t, 0.5, 0.55); } reverbAmt = 0.2; delayFb = 0.45; }
    // --- Horror
    void hrHeartbeat() { stereoInit(); for (double t = 0; t < total() - 0.3; t += beat * 1.5) { panAdd(drumHit(48 * om_(), 0.3, 1.0, 0.0, 0), t, 0.5, 1.0); panAdd(drumHit(42 * om_(), 0.3, 0.8, 0.0, 0), t + 0.22, 0.5, 0.7); }
        reverbAmt = 0.3; delayFb = 0.05; }
    void hrMusicBox() { stereoInit(); auto ev = phrase(s16 * 2, 0.6, 2, 10, false); for (auto& e : ev) panAdd(modal(note(e.deg, 5) * (1 + 0.015 * (rnd() - 0.5) * (1 + 2 * ps())), std::min(1.0, total() - e.t), { { 1, 0.6, 1 }, { 3.9, 0.2, 0.3 }, { 9.2, 0.05, 0.1 } }, 0.0006), e.t, 0.5, 0.5);
        reverbAmt = 0.45; delayFb = 0.3; }
    void hrHauntedDrone() { stereoInit(); for (int v = 0; v < 4; ++v) { static const double iv[4] = { 0, 1, 6, 11 }; std::vector<double> s(N); double ph = rnd() * 6;
            for (size_t i = 0; i < N; ++i) { double x = (double) i / N; ph += 2 * M_PI * note(0, 3) * std::pow(2.0, iv[v] / 12) * (1 + 0.003 * std::sin(i / sr * (0.5 + v))) / sr; s[i] = std::sin(ph) * swell(x, 0.3, 0.2); }
            panAdd(s, 0, 0.2 + 0.2 * v, 0.3); } reverbAmt = 0.55; delayFb = 0.2; }
    void hrMetalScrape() { stereoInit(); for (int c = 0; c < howMany(0.6, 0.6); ++c) { double d = 1 + rnd(); std::vector<double> ex(at(d)); for (size_t i = 0; i < ex.size(); ++i) ex[i] = noise() * std::sin(M_PI * i / ex.size()) * (rnd() < 0.3 ? 1 : 0.2);
            std::vector<double> y(ex.size(), 0.0); for (double m : { 1.0, 2.31, 3.87, 5.12 }) { double fr = 420 * om_() * m, r = std::exp(-6.9 / (0.8 * sr)), c2 = 2 * r * std::cos(2 * M_PI * fr / sr), y1 = 0, y2 = 0;
                for (size_t i = 0; i < y.size(); ++i) { double v = c2 * y1 - r * r * y2 + ex[i] * 0.02; y2 = y1; y1 = v; y[i] += v / m; } }
            double pk = 1e-9; for (auto v : y) pk = std::max(pk, std::fabs(v)); for (auto& v : y) v /= pk; fade(y, at(0.05), at(0.1)); panAdd(y, startIn(d), rnd(), 0.6); } reverbAmt = 0.45; delayFb = 0.15; }
    void hrGhostHowl() { stereoInit(); for (int c = 0; c < howMany(0.5, 0.5); ++c) { double d = 1.5 + rnd(); std::vector<double> s(at(d)); Reso r; double pk = 0;
            for (size_t i = 0; i < s.size(); ++i) { double x = (double) i / s.size(); if (i % 32 == 0) r.set((350 + 500 * std::sin(M_PI * x)) * om_(), 25, sr); pk += 0.2 * (noise() - pk); s[i] = r(pk) * std::sin(M_PI * x); }
            panAdd(s, startIn(d), rnd(), 0.7); } reverbAmt = 0.55; delayFb = 0.2; }
    void hrClockEcho() { stereoInit(); for (double t = 0; t < total() - 0.05; t += beat) panAdd(modal(1800 * om_() * ((int) (t / beat) % 2 ? 0.85 : 1.0), 0.1, { { 1, 0.02, 1 }, { 2.2, 0.01, 0.5 } }, 0.0003), t, (int) (t / beat) % 2 ? 0.3 : 0.7, 0.6);
        reverbAmt = 0.5; delayFb = 0.5; }
    void hrChains() { stereoInit(); for (int c = 0; c < howMany(1, 1); ++c) { double t0 = startIn(0.6); for (int k = 0; k < 6 + rndi(0, 6); ++k)
            panAdd(modal(1300 * om_() * (0.8 + 0.5 * rnd()), 0.25, { { 1, 0.1, 1 }, { 2.7, 0.06, 0.6 }, { 4.4, 0.04, 0.4 } }, 0.0004), t0 + k * 0.04 * (0.5 + rnd()), rnd(), 0.35); } reverbAmt = 0.4; delayFb = 0.15; }
    void hrHorrorStabs() { stereoInit(); for (double t = 0; t < total() - 0.1; t += bar * (ps() > 0.5 ? 0.5 : 1)) { for (int c : { 0, 1, 6 }) for (int v = 0; v < 2; ++v)
            panAdd(synthNote(note(0, 3) * std::pow(2.0, c / 12.0) * (1 + 0.006 * v), std::min(0.6, total() - t), 0, 2500, 1, 0.25), t, 0.3 + 0.4 * v, 0.25); } reverbAmt = 0.45; delayFb = 0.2; }
    void hrTheremin() { stereoInit(); std::vector<double> s(N); double ph = 0, f = note(0, 4); int deg = 0; for (size_t i = 0; i < N; ++i) { double t = i / sr; if (i % at(beat) == 0) deg = rndi(0, 7);
            f += (note(deg, 4) - f) * 0.0004; ph += 2 * M_PI * f * (1 + 0.012 * std::sin(2 * M_PI * 6 * t)) / sr; s[i] = (std::sin(ph) + 0.1 * std::sin(2 * ph)) * swell((double) i / N, 0.1, 0.1); }
        panAdd(s, 0, 0.5, 0.6); reverbAmt = 0.5; delayFb = 0.3; }
    // --- Ear Candy
    void ecBloops() { stereoInit(); grid(s16, 0.4, [&](int k, double t) { (void) k; double f = note(rndi(0, 7), 4); panAdd(toneBurst(f * 0.6, f * 1.6, 0.09, 0, 0.05), t, rnd(), 0.6); }); reverbAmt = 0.2; delayFb = 0.35; }
    void ecSpiralPings() { stereoInit(); int n = (int) (total() / s16); for (int k = 0; k < n; ++k) { if (k % 2 && ps() < 0.5) continue; double a = k * 0.6; auto s = toneBurst(note(k % 7, 5), note(k % 7, 5), 0.18, 0, 0.06);
            panAdd(s, k * s16, 0.5 + 0.45 * std::sin(a), 0.5); } reverbAmt = 0.3; delayFb = 0.35; }
    void ecSparkles() { stereoInit(); static const int pent[5] = { 0, 2, 4, 7, 9 }; for (double t0 = 0; t0 < total() - 0.3; t0 += bar) for (int k = 0; k < 10; ++k)
            panAdd(modal(note(pent[(k * 2 + rndi(0, 1)) % 5] + 7 * (k / 5), 5), 0.5, { { 1, 0.3, 1 }, { 2.76, 0.08, 0.3 } }, 0.0004), t0 + k * s16 / 2, rnd(), 0.35 * (1 - k / 12.0)); reverbAmt = 0.4; delayFb = 0.3; }

    void lowpassAll(double fc) { Biquad b = Biquad::lp(fc, sr); for (auto& v : mono) v = b(v); }
    void smoothGate() { Biquad b = Biquad::lp(8000, sr); for (auto& v : mono) v = b(v); }
    void delayAndSpace() {
        double amount = p.space;                                   // SPACE 0 = dry and close, 1 = long ping-pong + big reverb
        size_t D = at(beat * delayBeats); double fb = std::min(0.82, (0.15 + delayFb) * 1.5 * amount); double mix = 0.75 * amount;
        std::vector<double> dl(D, 0.0), dr(D, 0.0); size_t w = 0;
        Biquad lpL = Biquad::lp(5000, sr), lpR = Biquad::lp(5000, sr);
        for (size_t i = 0; i < N; ++i) { double ol = dl[w], orr = dr[w];
            dl[w] = (L[i] + R[i]) * 0.5 + lpR(orr) * fb; dr[w] = lpL(ol) * fb; w = (w + 1) % D;
            L[i] += mix * ol; R[i] += mix * orr; }
        double m = std::min(0.6, (0.2 + reverbAmt) * amount * amount * 1.2);
        if (m > 0.01) { reverb(L, m, 1.0 + 0.4 * amount); reverb(R, m, 1.07 + 0.4 * amount); }
    }
    void psychLayer() {
        const int cat = categoryOf(p.family);
        if (isTransition(p.family)) {
            return;
        }
        double amt = std::clamp((ps() - 0.15) / 0.85, 0.0, 1.0);
        if (amt <= 0.0) {
            return;
        }
        const bool organic = (cat == CatInstruments || cat == CatIndia || cat == CatJungle || cat == CatAnimals || cat == CatAnimals2 || cat == CatForest || cat == CatRain || cat == CatOcean);
        const bool padLike = (cat == CatAtmos || cat == CatVoices || cat == CatDark || cat == CatHorror || cat == CatPads || cat == CatAtmosBG);
        double rate = organic ? (0.5 + 1.5 * amt) / bar : (padLike ? (0.5 + 2.0 * amt) / bar : (1.0 + 5.0 * amt) / bar);
        double zl[6] = { 0.0 };
        double zr[6] = { 0.0 };
        const double maxDelaySec = organic ? 0.0 : (padLike ? 0.0025 : 0.0045);
        size_t D = std::max<size_t>(4, at(maxDelaySec));
        std::vector<double> bl(D + 2, 0.0);
        std::vector<double> br(D + 2, 0.0);
        size_t w = 0;
        const double phaserMix = organic ? (0.18 * amt) : (padLike ? (0.28 * amt) : (0.48 * amt));
        for (size_t i = 0; i < N; ++i) {
            double t = i / sr;
            double l1 = 0.5 + 0.5 * std::sin(2.0 * M_PI * rate * t);
            double l2 = 0.5 + 0.5 * std::sin(2.0 * M_PI * rate * t + 1.5707963);
            auto ph = [&](double x, double* z, double lfo) {
                double fc = 320.0 + 3200.0 * lfo * lfo;
                double tn = std::tan(M_PI * std::min(fc, sr * 0.45) / sr);
                double g = (tn - 1.0) / (tn + 1.0);
                for (int s = 0; s < 6; ++s) {
                    double o = g * x + z[s];
                    z[s] = x - g * o;
                    x = o;
                }
                return x;
            };
            double pl = ph(L[i], zl, l1);
            double pr = ph(R[i], zr, l2);
            double vl = L[i];
            double vr = R[i];
            if (maxDelaySec > 0.0) {
                bl[w] = L[i];
                br[w] = R[i];
                double d = (0.5 + 0.45 * std::sin(2.0 * M_PI * rate * 0.35 * t)) * (double) D * amt;
                double rp = (double) w - d;
                while (rp < 0.0) {
                    rp += (double) bl.size();
                }
                size_t i0 = (size_t) rp % bl.size();
                size_t i1 = (i0 + 1) % bl.size();
                double fr = rp - std::floor(rp);
                vl = bl[i0] * (1.0 - fr) + bl[i1] * fr;
                vr = br[i0] * (1.0 - fr) + br[i1] * fr;
                w = (w + 1) % bl.size();
            }
            L[i] = (1.0 - phaserMix) * vl + phaserMix * 0.5 * (vl + pl);
            R[i] = (1.0 - phaserMix) * vr + phaserMix * 0.5 * (vr + pr);
        }
    }
    // v2.8 NEW SOUND colour: every family gets a new character (the notes and rhythm are never touched - this runs after them).
    // Two of six tasteful characters, picked and tuned by the sound seed; plus a different echo time and room.
    void colourLayer() {
        std::mt19937 c(p.soundSeed * 2654435761u + 12345u); auto u = [&](double a, double b) { return std::uniform_real_distribution<double>(a, b)(c); };
        int first = (int) (u(0, 6)), second = (first + 1 + (int) u(0, 5)) % 6;
        auto hfShare = [&] { Biquad a = Biquad::hp(2500, sr), b2 = Biquad::hp(2500, sr); double e = 0, t = 0; for (size_t i = 0; i < N; i += 2) { double x = b2(a(L[i])); e += x * x; t += L[i] * L[i]; } return t > 0 ? e / t : 0.0; };
        const double hf0 = hfShare(); const auto L0 = L, R0 = R;
        for (int pass = 0; pass < 2; ++pass) {
        if (pass == 1) { L = L0; R = R0; first = 0; second = 3; }            // too bright? use warm + ensemble instead (never harsh)
        static const double vowels[5][2] = { { 730, 1090 }, { 530, 1840 }, { 270, 2290 }, { 570, 840 }, { 440, 1020 } };
        for (int ch : { first, second }) switch (ch) {
            case 0: { double lo = u(1.5, 3.5), hi = -u(2, 5); Biquad a = Biquad::shelf(320, lo, false, sr), b = Biquad::shelf(320, lo, false, sr), d = Biquad::shelf(5000, hi, true, sr), e = Biquad::shelf(5000, hi, true, sr);
                for (size_t i = 0; i < N; ++i) { L[i] = d(a(L[i])); R[i] = e(b(R[i])); } break; }                                     // warm
            case 1: { double hi = u(2, 4); Biquad a = Biquad::shelf(6500, hi, true, sr), b = Biquad::shelf(6500, hi, true, sr), d = Biquad::shelf(250, -3, false, sr), e = Biquad::shelf(250, -3, false, sr);
                for (size_t i = 0; i < N; ++i) { L[i] = a(d(L[i])); R[i] = b(e(R[i])); } break; }                                      // airy
            case 2: { const double* v = vowels[(int) u(0, 5)]; double sh = u(0.85, 1.2), db = u(3, 6);
                Biquad a = Biquad::peak(v[0] * sh, 3, db, sr), b = Biquad::peak(v[0] * sh, 3, db, sr), d = Biquad::peak(v[1] * sh, 4, db, sr), e = Biquad::peak(v[1] * sh, 4, db, sr);
                for (size_t i = 0; i < N; ++i) { L[i] = d(a(L[i])); R[i] = e(b(R[i])); } break; }                                      // vocal formant
            case 3: { double rate = u(0.2, 0.8), depth = u(0.002, 0.005), base = u(0.008, 0.016), mix = u(0.3, 0.5); size_t D = at(base + depth) + 4;
                std::vector<double> bl(D, 0.0), br(D, 0.0); size_t w = 0;
                for (size_t i = 0; i < N; ++i) { bl[w] = L[i]; br[w] = R[i]; double t = i / sr;
                    auto tap = [&](std::vector<double>& b, double ph) { double d = (base + depth * std::sin(2 * M_PI * rate * t + ph)) * sr, rp = (double) w - d; while (rp < 0) rp += (double) D;
                        size_t i0 = (size_t) rp % D, i1 = (i0 + 1) % D; double fr = rp - std::floor(rp); return b[i0] * (1 - fr) + b[i1] * fr; };
                    double cl = tap(bl, 0), cr = tap(br, 1.9); L[i] = L[i] * (1 - 0.5 * mix) + cr * mix; R[i] = R[i] * (1 - 0.5 * mix) + cl * mix; w = (w + 1) % D; } break; }   // ensemble
            case 4: { double drive = u(1.5, 3.0), mix = u(0.3, 0.55); Biquad a = Biquad::lp(9000, sr), b = Biquad::lp(9000, sr); double pk = 1e-9;
                for (size_t i = 0; i < N; ++i) pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i])));
                for (size_t i = 0; i < N; ++i) { double xl = L[i] / pk, xr = R[i] / pk;
                    L[i] = pk * ((1 - mix) * xl + mix * a(std::tanh(drive * xl) / std::tanh(drive))); R[i] = pk * ((1 - mix) * xr + mix * b(std::tanh(drive * xr) / std::tanh(drive))); } break; }   // tape grit
            default: { double f = u(500, 2500), q = u(0.7, 1.5); Biquad a = Biquad::peak(f, q, -u(4, 8), sr), b = Biquad::peak(f * 1.12, q, -u(4, 8), sr);
                for (size_t i = 0; i < N; ++i) { L[i] = a(L[i]); R[i] = b(R[i]); } break; }                                            // hollow / notched
        }
        if (pass == 0) { double hf1 = hfShare(); if (!(hf1 > std::max(0.25, 1.8 * hf0))) break; } }
        static const double times[4] = { 0.5, 0.75, 1.0, 1.5 }; delayBeats = times[(int) u(0, 4)];
        reverbAmt = std::clamp(reverbAmt + u(-0.12, 0.15), 0.0, 0.8); delayFb = std::clamp(delayFb + u(-0.1, 0.1), 0.05, 0.6);
    }
    void reverb(std::vector<double>& x, double mix, double size) {
        static const int cd[] = { 1557, 1617, 1491, 1422, 1277, 1356 };
        static const double cg[] = { 0.84, 0.83, 0.85, 0.86, 0.87, 0.86 };
        std::vector<double> diff = x;
        for (int d : { 142, 225, 341, 441 }) {
            size_t D = std::max<size_t>(4, (size_t) (d * sr / 44100.0));
            std::vector<double> buf(D, 0.0);
            size_t w = 0;
            for (size_t i = 0; i < diff.size(); ++i) {
                double b = buf[w];
                double y = -0.55 * diff[i] + b;
                buf[w] = diff[i] + 0.55 * y;
                w = (w + 1) % D;
                diff[i] = y;
            }
        }
        std::vector<double> out(x.size(), 0.0);
        for (int c = 0; c < 6; ++c) {
            size_t D = std::max<size_t>(8, (size_t) (cd[c] * size * sr / 44100.0));
            std::vector<double> buf(D, 0.0);
            size_t w = 0;
            double lp = 0.0;
            for (size_t i = 0; i < diff.size(); ++i) {
                lp += 0.45 * (buf[w] - lp);
                double y = diff[i] + cg[c] * lp;
                buf[w] = y;
                w = (w + 1) % D;
                out[i] += y / 6.0;
            }
        }
        for (size_t i = 0; i < x.size(); ++i) {
            x[i] = (1.0 - mix) * x[i] + mix * out[i];
        }
    }
    Stereo finish() {
        // ear candy sits above kick & bass (250 Hz); risers 150 Hz; booms and sub drops keep their low end
        static const double catHp[] = { 250, 150, 90, 250, 80, 200, 150, 110, 150, 150, 100, 90, 110, 120, 150, 150, 110, 120, 150, 90, 110, 45, 70, 300, 300, 120, 45, 110, 60 };   // per category: keep clear of kick & bass
        static_assert(sizeof(catHp) / sizeof(catHp[0]) == NumCategories, "one high-pass per category");   // 2.15: a new category without its entry read past the end
        double hpf = keepsLowEnd(p.family) ? 25 : catHp[categoryOf(p.family)];
        switch (p.family) {   // sounds whose body lives low (they get the SUB/low end on purpose)
            case BullfrogBass: hpf = 80; break; case ThunderRoll: case VoidRumble: hpf = 35; break; case HeartbeatSub: hpf = 45; break;
            case DeepCurrent: hpf = 50; break; case LionRoar: hpf = 60; break; case ElephantTrumpet: hpf = 90; break; case HullGroans: hpf = 60; break;
            case PdSaw: case PdPwm: case PdClean: case PdString: case PdChoir: case PdGlass: case PdHollow: case PdOrgan: case PdBreath: case PdMorph: case PdDream: case PdGoaSweep: case PdShimmer: case PdDark:
                hpf = p.seed % 8 == 3 ? 55 : 110; break;   // 2.17 pads: the Low ones keep their body, the rest sit above the bass
            case A2LionRoar: case A2ElephantTrumpet: case A2AlligatorBellow: case A2Bittern: case A2Humpback: case A2BearGrowl: case A2RedDeerRoar: hpf = 40; break;   // 2.15: big bodies keep their low end
            default: break; }
        Biquad hl = Biquad::hp(hpf, sr), hr = Biquad::hp(hpf, sr), hl2 = Biquad::hp(hpf, sr), hr2 = Biquad::hp(hpf, sr);
        double tc = 3000 * std::pow(16000.0 / 3000.0, p.tone); Biquad tl = Biquad::lp(tc, sr), tr = Biquad::lp(tc, sr);
        for (size_t i = 0; i < N; ++i) { L[i] = tl(hl2(hl(L[i]))); R[i] = tr(hr2(hr(R[i]))); }
        double pk = 1e-9; for (size_t i = 0; i < N; ++i) pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i])));
        double g = 0.7 / pk;                                         // FX layer peak -3 dBFS before optional sub
        if (p.sub) {                                                 // sub follows the sound's own level envelope
            double f = note(0, 1), env = 0, ph = 0, rel = std::exp(-1 / (0.05 * sr));
            for (size_t i = 0; i < N; ++i) { double a = std::max(std::fabs(L[i]), std::fabs(R[i])) * g; env = std::max(a, env * rel);
                ph += 2 * M_PI * f / sr; double s = 0.35 * std::sin(ph) * std::min(1.0, env * 1.5); L[i] = L[i] * g + s; R[i] = R[i] * g + s; }
            g = 1;
        }
        const int fcat = categoryOf(p.family); const bool hitCat = fcat == CatHats || fcat == CatShakers || fcat == CatClaps || fcat == CatPerc2;   // 2.17: keep the stick's attack
        Stereo o; o.L.resize(N); o.R.resize(N); size_t fa = at(hitCat ? 0.0002 : 0.002), fb = at(0.02);
        for (size_t i = 0; i < N; ++i) { double w = 1; if (i < fa) w = (double)i / fa; if (N - 1 - i < fb) w = (double)(N - 1 - i) / fb;
            double l = L[i] * g * w, r = R[i] * g * w; auto sc = [](double v) { return std::fabs(v) < 0.85 ? v : std::copysign(0.85 + 0.14 * std::tanh((std::fabs(v) - 0.85) / 0.14), v); };
            o.L[i] = (float) sc(l); o.R[i] = (float) sc(r); }
        return o;
    }
    double sr; SoundParams p; std::mt19937 rng, prng, srng; double beat = 0.41, bar = 1.65, s16 = 0.1; size_t N = 0;
    std::vector<double> mono, L, R; bool stereoDone = false; double delayFb = 0.3, reverbAmt = 0.0, openQ = 1.0, delayBeats = 0.75;
};
} // namespace shamanfx
