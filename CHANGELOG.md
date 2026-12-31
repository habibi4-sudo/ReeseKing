# Changes

## 0.6.0
- Ten expansions for the website, 20,000 sounds: `tests/Expansions.h`.
- **Real choirs.** A new wave family, Choir: five vowels (OO, OH, AH, EH, EE) that stay where they belong on every note. The new **Ensemble** control on the WAVES page turns the copies of a wave into singers, each with a pitch, a vibrato and a start of its own. It also makes strings.
- All 140 factory choirs and Choir of Kings are redone with it. The old ones used a recorded major chord, so minor chords clashed.
- **Arpeggiator** in the sequencer: up, down, up-down, random, as played, converge, over 1 to 4 octaves. The ARP button.
- A new Texture sound, Breath.
- Banks store only what a sound changes: far smaller, on disk and in memory. Banks made with 0.6 need 0.6; older banks open as before.

## 0.5.0
- **Expansion banks.** The bank builder puts your own presets together, with a name, an author and a style for each sound, and exports one compressed `.trkExp` file. Texture recordings travel inside.
- Import `.trkExp` files with IMPORT BANK in the browser, from the menu, or by dropping them on the window. Banks get their own shelves; the arrows, search, stars and hide work in them.
- Importing a newer version of a bank updates it. Damaged files are refused with a clear message.
- Preset names with a dot ("Bass 2.0") are saved in full.

## 0.4.0
**CPU and crackles**
- The Space reverb did its heavy maths again for every tiny slice of audio. It now works in whole blocks. At 2,048 samples the worst preset measured went from 112% to 14% of a core on the test machine, the average from 22% to 4%.
- The audio thread no longer asks for memory, loads tables or makes textures while playing.
- LFO to Phase no longer buzzes. Sleeps after five seconds of silence.
- Performance menu: Eco, Normal, High; most notes at once; live CPU. Exports always use High.
- Exports start with the Space reverb in place, so two exports of the same bar are identical.

**Matrix**: 12 slots, 17 sources (three LFOs, three envelopes, velocity, key, wheel, aftertouch, random, the Crown, the sequencer, four macros), 43 destinations. Rings on the knobs show the range and where it is now. Right-click a knob: Modulate with.

**Waves**: 13 families instead of 2 (classic, seven Casio-style phase distortion, vocal, organ, FM, fold, sync), start phase per wave, three ways for a note to start, half-octave bandwidth steps against aliasing.

**Presets**: 500 new sounds in Reese Synths > Synth. The other 4,000 were played again at three pitches and several velocities: 78 replaced, 11 re-levelled. A cross in the browser hides sounds you don't like.

**Projects**: your own Texture sound is stored in the project and in presets. Projects from 0.1 to 0.3 open as they were.

**Access**: Tab, arrow keys and screen readers reach every control.

## 0.3.0
15 more skins (19 in all) and a picture picker.

## 0.2.0
OCR Audio branding, license window, a library of 4,000 presets with a browser.

## 0.1.0
First version.
