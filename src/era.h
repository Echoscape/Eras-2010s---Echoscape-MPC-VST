// era.h - ERAs 2010s: the decade's built-in models and presets.
// Model names describe the gear's type and era; no trademarks or artist names are used.
// SPDX-License-Identifier: MIT
#pragma once

static const char* kEraName = "ERAs 2010s";
static constexpr char kEraUid[5] = "Ep6X";
//                                     In    Pitch  Dist   Delay  Mod    Amp   Cab   Dyn    Rev   Master
static const bool kEraDefaultOn[10] = { true, false, false, false, true, true, true, false, true, true };

using eras::ModelDef;
static const ModelDef kEraPreamps[8] = {
    { "Clean DI",           0, { 0, 0.0f, 0.0f, 1000.0f, 0.0f, 20000.0f } },
    { "Boutique Channel",   2, { 2, 1.0f, 1.0f, 2000.0f, 1.5f, 20000.0f } },
    { "Bedroom Interface",  0, { 0, -0.5f, 0.5f, 2500.0f, 1.0f, 18000.0f } },
    { "Cassette Portable",  3, { 3, 2.0f, 0.0f, 1000.0f, -4.0f, 9000.0f } },
    { "Valve Mic Pre",      1, { 1, 2.0f, -1.0f, 600.0f, 1.5f, 16000.0f } },
    { "Phone Memo",         4, { 4, -6.0f, 3.0f, 1800.0f, -4.0f, 7000.0f } },
    { "Bass DI",            2, { 2, 3.0f, -2.0f, 500.0f, 1.0f, 16000.0f } },
    { "Glossy Pop Pre",     0, { 0, 0.5f, -1.0f, 400.0f, 4.0f, 20000.0f } },
};
static const ModelDef kEraMics[8] = {
    { "No Mic", 0, {} }, { "Dynamic", 1, {} }, { "Ribbon", 2, {} }, { "Condenser", 3, {} },
    { "Room Pair", 4, {} }, { "Telephone", 5, {} }, { "Tape Room", 6, {} }, { "Overhead", 7, {} },
};
static const ModelDef kEraDists[8] = {
    { "Gold Drive", 1, {} }, { "Green Overdrive", 0, {} }, { "Big Box Fuzz", 4, {} }, { "Clean Boost", 12, {} },
    { "Lo-Fi Crush", 7, {} }, { "Garage Fuzz", 5, {} }, { "Wave Fold", 11, {} }, { "Modern Metal", 9, {} },
};
static const ModelDef kEraAmps[8] = {
    { "Boutique Clean", 11, {} }, { "Black Panel Twin", 1, {} }, { "Class A 30", 3, {} }, { "Solid State Chorus", 13, {} },
    { "Tube Crunch 50", 4, {} }, { "Tight Modern", 15, {} }, { "Small Tweed", 2, {} }, { "Bass Stack", 7, {} },
};
static const ModelDef kEraCabs[8] = {
    { "2x12 Open Back", 2, {} }, { "1x12 Open Back", 0, {} }, { "2x12 Blue Alnico", 1, {} }, { "4x12 V-Type", 5, {} },
    { "1x8 Practice", 8, {} }, { "2x12 Closed", 9, {} }, { "8x10 Bass", 7, {} }, { "1x15 Bass", 6, {} },
};
static const ModelDef kEraReverbs[8] = {
    { "Big Sky Hall",  2, { 2.0f, 1.5f, 0.30f, 0.35f, 0.1f, 20.0f } },
    { "Shimmer",       6, { 1.8f, 1.5f, 0.20f, 0.40f, 0.0f, 10.0f } },
    { "Cloud",         7, { 2.2f, 1.8f, 0.30f, 0.60f, 0.0f, 10.0f } },
    { "Gated 80s",     8, { 1.5f, 1.1f, 0.30f, 0.10f, 0.3f, 0.0f } },
    { "Studio Plate",  1, { 1.0f, 1.0f, 0.20f, 0.25f, 0.0f, 0.0f } },
    { "Bedroom",       0, { 0.45f, 0.3f, 0.45f, 0.10f, 0.7f, 0.0f } },
    { "Spring Tank",   4, { 0.6f, 0.6f, 0.35f, 0.40f, 0.0f, 0.0f } },
    { "Reverse",       9, { 1.4f, 1.2f, 0.30f, 0.20f, 0.0f, 0.0f } },
};
static const ModelDef kEraMachines[8] = {
    { "Clean",            0, { 0, 0.0f, 0.0f, 0.0f, 22000.0f, 0.0f } },
    { "Streaming Loud",   0, { 4, 1.2f, 1.0f, 1.5f, 20000.0f, 0.0f } },
    { "Cassette Wobble",  0, { 3, 1.0f, 2.0f, -4.0f, 9500.0f, 0.40f } },
    { "Analog Summing",   0, { 2, 0.7f, 0.5f, 1.0f, 20000.0f, 0.0f } },
    { "VHS Dub",          0, { 3, 1.2f, 2.5f, -6.0f, 7000.0f, 0.55f } },
    { "Tape 15 ips",      0, { 3, 0.8f, 1.5f, -0.5f, 17000.0f, 0.06f } },
    { "Sampler 12-Bit",   1, { 4, 0.6f, 1.0f, -2.0f, 14000.0f, 0.0f } },
    { "Valve Bus",        0, { 1, 0.8f, 1.0f, 0.0f, 19000.0f, 0.0f } },
};
static const ModelDef kEraDelays[8] = {
    { "Analog BBD", 2, {} }, { "Digital Delay", 0, {} }, { "Tape Echo", 1, {} }, { "Smear", 9, {} },
    { "Ping Pong", 4, {} }, { "Modulated", 7, {} }, { "Lo-Fi Delay", 6, {} }, { "Reverse", 5, {} },
};
static const ModelDef kEraMods[8] = {
    { "Wobble Chorus", 0, {} }, { "Vibrato", 5, {} }, { "Phaser", 2, {} }, { "Harmonic Trem", 22, {} },
    { "Slice", 20, {} }, { "Flanger", 1, {} }, { "Resonator", 23, {} }, { "Reverse", 21, {} },
};
static const ModelDef kEraDyns[8] = {
    { "Opto Leveler",  3, { 8.0f, 0.10f, 1.0f, 1.0f } },
    { "Pedal Squash",  8, { 3.0f, 0.10f, 0.0f, 0.0f } },
    { "Side Pump",     6, { 2.0f, 0.0f, 0.0f, 1.0f } },
    { "FET Limiter",   4, { 2.0f, 0.15f, 0.0f, 0.0f } },
    { "Noise Gate",    0, { 0, 0, 0, 0 } },
    { "Comp + Gate",   2, { 6.0f, 0.0f, 0.0f, 0.0f } },
    { "Brick Limiter", 7, { 0, 0, 0, 0 } },
    { "Volume Swell",  1, { 0, 0, 0, 0 } },
};

template <class Prog>
inline void addEraPrograms(Prog& prog)
{
    prog("GTR Neon Funk Clean", { {kVolume, -3.0f}, {kAmpModel, 3}, {kAmpGain, 25}, {kCabModel, 1}, {kModOn, 1}, {kModModel, 0}, {kRate, 0.7f}, {kDepth, 40},
                                  {kModMix, 50}, {kDynOn, 1}, {kDynModel, 1}, {kThreshold, -26}, {kRevModel, 3}, {kRevMix, 18} });
    prog("GTR Dreamy Jangle", { {kVolume, -1.5f}, {kAmpModel, 1}, {kAmpGain, 30}, {kCabModel, 0}, {kModOn, 1}, {kModModel, 0}, {kRate, 0.5f}, {kDepth, 55},
                                {kModMix, 60}, {kDelayOn, 1}, {kDlyModel, 0}, {kDlyTime, 380}, {kFeedback, 40}, {kDlyMix, 30},
                                {kRevModel, 2}, {kRevMix, 35} });
    prog("GTR Seasick Vibrato", { {kVolume, -3.0f}, {kAmpModel, 6}, {kAmpGain, 35}, {kCabModel, 1}, {kModOn, 1}, {kModModel, 1}, {kRate, 1.2f}, {kDepth, 60},
                                  {kModMix, 100}, {kRevModel, 5}, {kRevMix, 15}, {kMachine, 2}, {kMDrive, 30} });
    prog("GTR Ambient Swell", { {kVolume, 2.3f}, {kDynOn, 1}, {kDynModel, 7}, {kThreshold, -40}, {kAttack, 120}, {kAmpModel, 0}, {kAmpGain, 25}, {kCabModel, 0},
                                {kDelayOn, 1}, {kDlyModel, 3}, {kDlyTime, 520}, {kFeedback, 50}, {kDlyMix, 30}, {kRevModel, 1},
                                {kDecay, 75}, {kRevMix, 50} });
    prog("GTR Indie Crunch", { {kVolume, -2.8f}, {kDistOn, 1}, {kDistModel, 0}, {kDrive, 45}, {kAmpModel, 2}, {kAmpGain, 45}, {kCabModel, 2}, {kRevModel, 4},
                               {kRevMix, 12} });
    prog("BAS Bedroom Pop", { {kVolume, 1.4f}, {kPreamp, 6}, {kAmpOn, 0}, {kCabOn, 0}, {kModOn, 1}, {kModModel, 0}, {kDepth, 25}, {kModMix, 30},
                              {kDynOn, 1}, {kDynModel, 0}, {kThreshold, -22}, {kRevOn, 0}, {kMachine, 2}, {kMDrive, 25} });
    prog("BAS Synth Pop Drive", { {kVolume, -5.6f}, {kDistOn, 1}, {kDistModel, 1}, {kDrive, 35}, {kDistMix, 50}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0},
                                  {kRevOn, 0}, {kDynOn, 1}, {kDynModel, 1} });
    prog("BAS Lo-Fi Tape", { {kVolume, 1.5f}, {kPreamp, 3}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kMachine, 2}, {kMDrive, 35} });
    prog("BAS Pumped", { {kVolume, -0.5f}, {kPreamp, 6}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kDynOn, 1}, {kDynModel, 2}, {kThreshold, -26},
                         {kRatio, 8}, {kRelease, 200} });
    prog("BAS Clean DI", { {kVolume, -1.8f}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kDynOn, 1}, {kDynModel, 0}, {kMachine, 3} });
    prog("DRM Gated Revival", { {kVolume, -3.7f}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevModel, 3}, {kDecay, 35}, {kRevMix, 30}, {kDynOn, 1},
                                {kDynModel, 3}, {kThreshold, -20}, {kMachine, 3} });
    prog("DRM Bedroom Kit", { {kVolume, -3.9f}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kMic, 4}, {kRevModel, 5}, {kRevMix, 18}, {kMachine, 2}, {kMDrive, 35} });
    prog("DRM Pumped Loop", { {kVolume, -2.9f}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kDynOn, 1}, {kDynModel, 2}, {kThreshold, -24}, {kRatio, 8},
                              {kAttack, 5}, {kRelease, 180}, {kMachine, 1} });
    prog("DRM VHS Beat", { {kVolume, -2.7f}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kMachine, 4}, {kMDrive, 40} });
    prog("DRM Stadium Pop", { {kVolume, -4.4f}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevModel, 0}, {kDecay, 45}, {kRevMix, 22}, {kDynOn, 1}, {kDynModel, 3},
                              {kThreshold, -18}, {kMachine, 1} });
    prog("VOX Tuned Pop", { {kVolume, -3.8f}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kPitchOn, 1}, {kPitchMode, 5}, {kSpeed, 10}, {kPitchMix, 100},
                            {kDynOn, 1}, {kDynModel, 0}, {kThreshold, -20}, {kRevModel, 4}, {kRevMix, 18} });
    prog("VOX Harmony Stack", { {kVolume, -2.4f}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kPitchOn, 1}, {kPitchMode, 4}, {kSemis, 2}, {kPitchMix, 50},
                                {kRevModel, 0}, {kRevMix, 25} });
    prog("VOX Bedroom Whisper", { {kVolume, -4.1f}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kPreamp, 2}, {kDynOn, 1}, {kDynModel, 0}, {kThreshold, -26},
                                  {kRevModel, 5}, {kRevMix, 20}, {kMachine, 2}, {kMDrive, 25} });
    prog("VOX Shimmer Hook", { {kVolume, -3.1f}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kDelayOn, 1}, {kDlyModel, 4}, {kDlyDiv, 11}, {kFeedback, 30},
                               {kDlyMix, 18}, {kRevModel, 1}, {kRevMix, 30} });
    prog("VOX Phone Memo", { {kVolume, -4.4f}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kPreamp, 5}, {kMic, 5}, {kRevOn, 0}, {kMachine, 2} });
    prog("BUS Streaming Glue", { {kVolume, -1.5f}, {kInOn, 0}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kDynOn, 1}, {kDynModel, 0}, {kDynPos, 1},
                                 {kThreshold, -14}, {kRatio, 2}, {kMachine, 3}, {kMDrive, 25} });
    prog("BUS Chillwave", { {kVolume, 3.2f}, {kInOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kModOn, 1}, {kModModel, 0}, {kDepth, 30}, {kModMix, 30},
                            {kMachine, 2}, {kMDrive, 30} });
    prog("BUS Pump", { {kVolume, -4.2f}, {kInOn, 0}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kDynOn, 1}, {kDynModel, 2}, {kDynPos, 1},
                       {kThreshold, -20}, {kRatio, 6}, {kRelease, 180}, {kMachine, 1} });
    prog("BUS VHS", { {kVolume, -1.7f}, {kInOn, 0}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kMachine, 4}, {kMDrive, 30} });
    prog("BUS Tape Warmth", { {kVolume, -0.4f}, {kInOn, 0}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kMachine, 5}, {kMDrive, 35} });
    prog("MST 2016 Streaming", { {kVolume, -4.3f}, {kInOn, 0}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kDynOn, 1}, {kDynModel, 6}, {kDynPos, 1},
                                 {kThreshold, -10}, {kMachine, 1}, {kMDrive, 20} });
    prog("MST Lo-Fi Cassette", { {kVolume, 0.4f}, {kInOn, 0}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kMachine, 2}, {kMDrive, 25} });
    prog("MST Tape Master", { {kVolume, -1.7f}, {kInOn, 0}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kDynOn, 1}, {kDynModel, 0}, {kDynPos, 1},
                              {kThreshold, -12}, {kMachine, 5}, {kMDrive, 25} });
    prog("MST Valve Glue", { {kVolume, -0.3f}, {kInOn, 0}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kDynOn, 1}, {kDynModel, 0}, {kDynPos, 1},
                             {kThreshold, -10}, {kRatio, 2}, {kMachine, 7}, {kMDrive, 20} });
    prog("MST Clean Glue", { {kVolume, 0.7f}, {kInOn, 0}, {kModOn, 0}, {kAmpOn, 0}, {kCabOn, 0}, {kRevOn, 0}, {kDynOn, 1}, {kDynModel, 0}, {kDynPos, 1},
                             {kThreshold, -10}, {kRatio, 2}, {kMachine, 0} });
}
