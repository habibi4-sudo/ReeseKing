// Expansion banks: many sounds in one compressed file, <name>.trkExp.
//
//   8 bytes   "TRKEXP" 0 1        (the last byte is the format's version)
//   8 bytes   size of the contents before compression
//   32 bytes  SHA-256 of the compressed contents: a half downloaded file is recognised, not half loaded
//   rest      gzip of <BANK id name author info made> <AUDIO id data/>... <SOUND name style> <REESEKING ...> </SOUND>... </BANK>
//
// Your own Texture recordings travel inside; one used by twenty sounds is stored once. Installed banks are simply files in banks::folder().
// Everything here belongs to the message thread.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <vector>

struct BankSound { juce::String name, style; juce::ValueTree state; };
struct Bank { juce::String id, name, author, info; std::vector<BankSound> sounds; juce::File file; };

namespace banks
{
constexpr int mostSounds = 5000, base = 1000000, stride = 10000;      // a bank sound's number: base + bank * stride + sound
inline constexpr const char* ending = ".trkExp";

juce::String newId();
juce::String cleanName (const juce::String&, int longest);
juce::File named (const juce::File&, const juce::String& ending);     // adds the ending unless it's there; dots in the name survive
juce::ValueTree soundOnly (juce::ValueTree state);                    // a project or preset without window size, skin and so on
juce::ValueTree compact (juce::ValueTree state);                       // the controls that aren't at their default, in one line of text: a bank of 2,500 stays small in memory too
bool readPreset (const juce::File&, BankSound&);                      // a .reeseking file

/** Empty = fine, otherwise a sentence for the user. */
juce::String write (const Bank&, const juce::File&);
juce::String read (const juce::File&, Bank&);

juce::File folder();
const std::vector<Bank>& installed();                                 // looks at the folder again when something in it changed
int generation();                                                     // counts up whenever that list changes: old numbers are then worthless
juce::String install (const juce::File&, juce::String& bankId);       // copies the file in; a bank with the same id is updated
juce::String remove (const juce::String& bankId);                     // to the recycle bin
int indexOf (const juce::String& bankId);
const BankSound* sound (int number, const Bank** bank = nullptr);
}
