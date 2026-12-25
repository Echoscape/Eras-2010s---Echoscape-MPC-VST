# ERAs 2010s

**Version 1.1.0** · by ECHOSCAPE

![ERAs 2010s](images/mpc-1-MAIN.png)

## Download

| File | For |
|---|---|
| [`ERAs-2010s-v1.1.0-MPC-32bit.zip`](https://github.com/Echoscape/Eras-2010s---Echoscape-MPC-VST/raw/main/download/ERAs-2010s-v1.1.0-MPC-32bit.zip) | MPC X, X SE, Live, Live II, One, One+, Key 61, Key 37, Force (standalone) |
| [`ERAs-2010s-v1.1.0-MPC-64bit.zip`](https://github.com/Echoscape/Eras-2010s---Echoscape-MPC-VST/raw/main/download/ERAs-2010s-v1.1.0-MPC-64bit.zip) | MPC Live III, XL, Sample (standalone) |
| [`ERAs-2010s-v1.1.0-Windows-VST2.zip`](https://github.com/Echoscape/Eras-2010s---Echoscape-MPC-VST/raw/main/download/ERAs-2010s-v1.1.0-Windows-VST2.zip) | MPC desktop software on Windows |
| [`ERAs-2010s-v1.1.0-Windows-VST3.zip`](https://github.com/Echoscape/Eras-2010s---Echoscape-MPC-VST/raw/main/download/ERAs-2010s-v1.1.0-Windows-VST3.zip) | Windows DAWs that load VST3 (x64 and ARM64), generic controls, no custom window |
| [`ERAs-2010s-v1.1.0-Windows-CLAP.zip`](https://github.com/Echoscape/Eras-2010s---Echoscape-MPC-VST/raw/main/download/ERAs-2010s-v1.1.0-Windows-CLAP.zip) | Windows DAWs that load CLAP (x64, ARM64 in a subfolder), generic controls, no custom window |

Standalone MPC: unzip and copy the plugin folder into **VST2 Plugins** at the top of your USB drive or SD card, then restart (MPC OS 3.10.1 or later, External Plugin Support on in Preferences > Enhancements). Each zip has an INSTALL.txt.

## Screens

![](images/mpc-4-DIST.png)
![](images/desktop-page-5.png)

## Build from source

This folder is an [MPC Plugin SDK](https://github.com/Echoscape/mpc-sdk) project: put it in the SDK's `plugins/` folder and run `python tools/build.py "plugins/ERAs 2010s" --desktop`; `python tools/build_wrappers.py "plugins/ERAs 2010s"` makes the VST3 and CLAP builds.

The DSP engine is shared by all seven decades; the full engine source and all decades are in [ERAS-Mpc-Vst](https://github.com/Echoscape/ERAS-Mpc-Vst).

A multi-effect for the Akai MPC (standalone and desktop) by ECHOSCAPE, modelled on the sound of the 2010s.
One of seven ERAs plugins (1960s to 2020s) built on the same engine. Look: pastel vaporwave, boutique brushed-metal pedals with tube windows, a cassette-and-laptop master.

## Pages

MAIN shows the ERAs logo and an on/off switch for every section, each with a small picture of its device.
Every other page has its settings on the left (driven by the Q-Links) and the device on the right, which lights up
when the section is on.

| Page | What it does |
|---|---|
| INPUT | Preamp / DI models (built in, or NAM files from Content/NAM/Preamp), mic models or mic IRs (Content/IR/Mic), gain, warmth, low cut, air, NAM HQ |
| PITCH | Shift, octave down/up, drop tune, harmony with key and scale snap, pitch correction, doubler, octaves |
| DIST | Treble booster, overdrive, blues drive, distortion, fuzz face, op-amp and classic big fuzz, metal, grunge, wave fold, clean boost, or NAM files from Content/NAM/Drive |
| DELAY | BBD, digital, tape echo, ducking, ping pong, reverse, lo-fi, mod, smear, slapback; free time or tempo divisions |
| MOD | Chorus, phaser, flanger, tremolo, vibrato, ring mod, filters and auto-wah, tempo slice/chop, reverse, harmonic tremolo, resonator |
| AMP | 16 built-in amp models, or NAM captures from Content/NAM/Amp, with bass/mid/treble/presence/master |
| CAB | 10 built-in cab shapes, or cab IRs from Content/IR/Cab, mic type, position, room, low and high cut |
| DYN | Gate, auto gate, compressor, comp + gate and more, before or after the effects |
| REVERB | Room, plate, hall, concert, spring, chamber, shimmer, cloud, gated, reverse, or IRs from Content/IR/Reverb |
| MASTER | Tape machines and consoles (built in, or NAM from Content/NAM/Master) plus low cut, low/mid/high EQ and high cut |

## Presets

48 presets, as MPC preset files in folders: Guitar (8), Dream Jangle (14), Bass (5), Drums (5), Vocals (6), Mix Bus (5), Mastering (5).
They use only the built-in models, so they work without any Content files, and they are level-matched.
The **Dream Jangle** folder is a set of dream-pop jangle sounds. Preset names are original; no artist or song names.

On the MPC, browse them in the plugin's preset list (or the sounds browser in the MPC desktop software).
Presets you save on the MPC go next to them.

### Presets that use your own files

A preset or project that uses one of your NAM or IR files remembers the file by **name** as well as by its
place in the list, so it finds the same capture even after you add or remove files. If the file is missing,
the knob keeps its old position.

## Your own NAM and IR files

Put files in a `Content` folder inside the plugin folder (next to `plugin.json`):

```
Content/NAM/Preamp   Content/NAM/Drive   Content/NAM/Amp   Content/NAM/Master
Content/IR/Mic       Content/IR/Cab      Content/IR/Reverb
```

Up to 48 files per folder, sorted by name. They appear after the built-in models in each Model list.
`.nam` files (standard and A2 "slimmable" captures) and `.wav` IRs at any sample rate are supported.
Files load in the background and crossfade in, so the audio never stops.

A personal content pack (your own files, never shared) adds a **My Rig** folder of presets built around those files.

CPU notes:
- NAM runs at the project sample rate. 48 kHz captures used at 44.1 kHz shift slightly in tone.
- NAM HQ (INPUT page) is off by default and uses the light version of a slimmable capture.
  HQ uses the full model and costs several times more CPU; leave it off on the MPC if you stack many NAM slots.
- Long reverb IRs cost more than short cab IRs; built-in reverbs are cheapest.

## Install

MPC standalone (MPC OS 3.10.1 or later): turn on Preferences > Enhancements > External Plugin Support, copy the
`ECHOSCAPE - VST - ERAs 2010s` folder to the plugin folder on your MPC drive, and restart.
MPC desktop (3.10.2 or later): copy the folder into `Documents/MPC 3/VST2 Plugins`.

Model and preset names are descriptive and original; no brand names or artists are used.
