# THE REESE KING  0.6.0

A Reese synthesizer by **OCR Audio** (JUCE 9, C++17): VST3 plus a standalone app for Windows x64 and macOS. It uses the same OCR Audio license as Model 77, CompMan and the others.

![The Reese King](docs/Oxblood.jpg)

## Build it (Windows)
1. Unzip somewhere simple, e.g. `C:\Dev\REESEKING_0.6.0`. Not inside another plug-in's folder.
2. Double-click **`ReeseKing-Builder.bat`**, then **Check tools**.
3. **Build DEV** (unlocked, for you) > **Install VST3s into Windows** > open your DAW. It's under **OCR Audio**.
4. For customers: **Release EVERYTHING** builds the 30-day-trial version and its installers into `dist\Installers`.

**Mac:** the Builder's CLOUD buttons, or **`REESEKING-TERMINAL.bat`**. Builds go to their own private GitHub repo, `ReeseKing`, so they can't disturb Model 77's.

## What makes it different
A normal Reese detunes two saws, so the wobble gets faster on every higher note and the sub drops out whenever the saws cancel.

- **The Crown** moves the phase gap between the waves directly. The wobble has one speed on every key, locks to the tempo, and can follow the song position so every bounce is identical. Click the glass for Tempo Sync, Free (Hz) or Classic Detune.
- **The Throne** is a clean mono sub locked to the pitch. While it's on, the waves are played without their fundamental, so there is nothing left down there to cancel.

## The panel
| Section | What's in it |
|---|---|
| **Source** | Two waves, each from 14 families, the choir among them: click WAVES for the page with all of them, start phase and how a note begins. Octaves, 1 to 8 voices per wave, spread, mix, drift |
| **Filter** | Low 24, Ladder, Low 12, Band, High, Notch. Click its screen to change. Envelope, key tracking, drive |
| **Motion** | One LFO to cutoff (DEPTH), AMP, PITCH and the wave PHASE. Click its screen to change shape. **MATRIX** opens 12 modulation slots, LFO 2 and 3, a third envelope and four macros |
| **Sequencer** | 16 steps of note, velocity and length. Draw on the screen, right-click for a rest. **ARP** plays held chords one key at a time |
| **Effects** | Notch (moves with the Crown), Saturate, Distort (both oversampled: 2x Eco, 4x Normal, 8x High and exports), Crush, Phaser, Chorus, Morph, EQ, Delay, Reverb, Space (convolution) |
| **Texture** | Rain, Machine, Choir, Vinyl, Breath, or drop your own audio file on the window. Click its screen to change. Your own file is saved inside the project |
| **Skins** | 19, picked by picture with the SKIN button: Oxblood, Porcelain, Verdigris, Warehouse, Carbon, Walnut, Marble, Magma, Glacier, Amethyst, Vapor, Midas, Camo, Chrome, Bubblegum, Scrapyard, Serpent, Nebula, Blueprint. New instances open with the one you picked last |

Drag knobs up or right, Shift for fine, double-click to reset, right-click for options and "Modulate with". Tab and the arrow keys work too. The mod wheel adds the LFO to the wave phase. Standalone: play with the computer keys A to `;`.
![Matrix](docs/Matrix.jpg) ![Waves](docs/Waves.jpg)

## Presets
4,525 factory sounds: 25 made by hand (King's Picks) and a library of 4,500.

| Family | Styles |
|---|---|
| **Reese Bass** (2,000) | Classic, Dark, Neuro, Jump Up, Garage, 808, Sub, Filthy, Rolling (sequenced) |
| **Reese Pads** (1,000) | Deep, Airy, Choir, Cinematic, Moving, Tape |
| **Reese Synths** (1,500) | **Synth (500)**, Lead, Pluck, Keys, Stab, Sequence, Brass |

Click the preset name to open the browser: search, categories, a star for favourites, a cross to hide what you don't like, SURPRISE ME. The arrows walk through whatever list you last looked at.
The library is made from recipes in `tests/BankMaker.h`. Each one was played low, middle and high, softly and hard; silent, whistling, harsh, crackling, heavy, bass-less and near-identical ones were thrown out. How to regrade it or add a bank: see the top of that file and of `art/join_bank.py`.

## Expansion banks (.trkExp)
**Make one:** save your sounds as presets, open **BUILD A BANK** in the browser (or MENU > Bank builder), add them, name the bank, give each sound a style, **EXPORT .trkExp**. ADD CURRENT SOUND takes what you hear without saving it first. The builder keeps your draft when you close it.
**Open one:** IMPORT BANK, or drop the file on the window. Banks live in `Documents/OCR Audio/The Reese King Banks`; right-click a bank in the browser to edit or remove it.
To publish an update, open the bank in the builder, change it and export again: it replaces the old one on your customers' computers. NEW always starts a separate bank.

![Bank builder](docs/BankBuilder.jpg)

**The ten OCR Audio expansions** are made by `tests/Expansions.h`: `ReeseKing_Test <out> --expansion <1-10>`, then `--audit <out>` checks them, `--demo <file> <out.wav>` plays them, and `art/make_panel.py <skin> 1200 36 <out> cover <name> "LINE|LINE"` with `art/cover_text.py` makes the cover.

## If it uses too much CPU
**MENU > Performance** shows what the engine uses right now. Eco halves the oversampling and allows 3 voices per wave; *Most notes at once* limits long pads. Your exports are always made in High.

## The license window
The LICENSE button above the keys opens it any time. It opens by itself the first time on a new computer and when the trial is over. The light: gold = licensed, skin color = trial, blinking = trial over.
**Build DEV never asks for a key.** Build RELEASE to see what your customers see.

Your own presets are saved in `Documents/OCR Audio/The Reese King Presets`.

## Files
```
plugins.json              name, plug-in code (RsKg), version
plugins/ReeseKing/        Params.h (every control), Tables.h (waves), Engine.h (sound), PluginProcessor, PluginEditor, Pages (matrix, waves), Banks (the .trkExp format), BankPage (bank builder), Overlays (license window, browser), Presets.cpp, Layout.h (made by art/make_layout.py)
Source/ocr_licensing/     the shared OCR Audio license module, unchanged
art/                      the 3D model of the panel and the scripts that make the artwork
tests/                    king_test (measures the claims above), HostTest (DAWs, damage, old projects, threads, CPU), BankMaker (presets)
TESTING.md, CHANGELOG.md
```
Tests: add `-DFX_SNAPSHOTS=ON` to CMake, build `ReeseKing_Test`, run it with a folder name. After changing presets run it with `--levels` and paste the result into `PresetGains.h`.

Never change `code`, `companyCode` or `bundleIdPrefix` in plugins.json after the first release: DAWs use them to find the plug-in in old projects.
Fonts: Barlow Semi Condensed, Saira Stencil One, Anton, Archivo Black (all OFL).
