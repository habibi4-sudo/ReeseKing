# Testing The Reese King

## By machine
`sh tools/ci/release-check.sh [JUCE folder]` builds the plug-in and must end with `READY`. On GitHub: **Actions > test > Run workflow**.

| What | How |
|---|---|
| Crackles | Memory requests on the audio thread are counted over 500 presets with random playing and automation. The limit is zero |
| CPU | Every 7th preset, eight notes held, 2,048-sample blocks. Fails above 25% of one core |
| Hosts | 44.1 to 192 kHz, blocks of 1 to 4,096 samples and random sizes, bigger blocks than announced, stop/start, export mode |
| Damage | Broken project and preset files, panels of random values, one thread playing while another changes everything |
| Old projects | `tests/old-projects` holds files written by the real 0.3.0, with the spectrum they had. Add a set for every released version |
| Same export twice | Sample for sample |
| Accessibility | Every control has a name and answers the keyboard |
| Sound | Beating speed, sub level, aliasing of every wave family, preset levels |

For memory and thread errors build with `-DCMAKE_CXX_FLAGS="-fsanitize=address,undefined"` or `"-fsanitize=thread"` and run `ReeseKing_Test out --torture 30`.

## By hand, in each DAW you support
A machine can't press these buttons. Tick them once per release:

1. Scan, load, open and close the window five times, resize it.
2. Play eight notes of a Cinematic pad at your usual buffer size. Look at the CPU meter.
3. Load a sound of your own into Texture, save the project, move the audio file, reopen the project.
4. Export the same bar twice; both files should null.
5. Automate Cutoff, the Crown and Macro 1. Undo.
6. Freeze or bounce in place. Duplicate the track. Open ten instances.
7. Open a project made with the previous version.
8. FL Studio: also try *Use fixed size buffers* on and off, and typing-keyboard notes while the window is open.

## By ear
In the preset browser the cross hides a sound for good. The names collect in `Documents/OCR Audio/The Reese King Presets/Hidden.txt`: that's the list to replace in the next version.
