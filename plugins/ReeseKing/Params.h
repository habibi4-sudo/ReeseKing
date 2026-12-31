// THE REESE KING by OCR Audio - every control, in one table. The panel, the engine and the presets all use these ids.
#pragma once
#include <array>
#include <cstring>

namespace king
{
enum class Kind { lin, log, whole, onoff, choice };
enum class Fmt  { pct, bip, hz, oct, semi, db, secs, num, name, beat, lfo, lfo2, lfo3, deg };

inline constexpr const char* kBeatModes = "Tempo Sync|Free Hz|Classic Detune";
inline constexpr const char* kFilters   = "Low 24|Ladder|Low 12|Band|High|Notch";
inline constexpr const char* kLfoShapes = "Sine|Triangle|Saw|Square|Random";
inline constexpr const char* kSteps     = "1/4|1/8|1/8T|1/16|1/16T|1/32";
inline constexpr const char* kTimes     = "1/16|1/8T|1/8|1/8D|1/4|1/4D|1/2";
inline constexpr const char* kSpaces    = "Cathedral|Steel Plate|Oil Drum|Tunnel";
inline constexpr const char* kTextures  = "Rain|Machine|Choir|Vinyl|Breath";

// The oscillators' wave families. Only ever add to the end of these lists: projects store the position.
inline constexpr const char* kFamilies  = "Classic|CZ Saw|CZ Square|CZ Pulse|CZ Double|CZ Saw Pulse|CZ Reso Tri|CZ Reso Trap|Vocal|Organ|FM|Fold|Sync|Choir";
inline constexpr const char* kPhaseModes = "Retrigger|Free Run|Random";
inline constexpr const char* kArps      = "Off|Up|Down|Up Down|Random|As Played|Converge";
inline constexpr const char* kQualities = "Eco|Normal|High";
inline constexpr const char* kSources   = "Off|LFO 1|LFO 2|LFO 3|Filter Env|Amp Env|Mod Env|Velocity|Key|Mod Wheel|Aftertouch|Random|Crown|Sequencer|Macro 1|Macro 2|Macro 3|Macro 4";
inline constexpr const char* kDests     = "Off|Pitch|Amp|Pan|Phase Gap|Wave 1|Wave 2|Wave Mix|Spread|Drift|Phase 1|Phase 2|Cutoff|Bite|Filter Drive|Filter Env|Crown|LFO 1 Rate|LFO 2 Rate|LFO 3 Rate|Phaser Rate|Phaser Depth|Chorus Width|Saturate|Distort|Distort Tone|Crush Bits|Crush Rate|Notch Freq|Notch Sweep|Morph Freq|Morph Blend|Delay Feedback|Delay Mix|Reverb Mix|Space Mix|Texture Level|Texture Start|EQ Low|EQ Mid|EQ High|Sub Level|Sub Shape|Width";

#define KING_SLOT(X, n) \
    X(m##n##s,   "Mod " #n " Source",      choice, 0, 17, 0, name, kSources) \
    X(m##n##d,   "Mod " #n " Destination", choice, 0, 43, 0, name, kDests) \
    X(m##n##a,   "Mod " #n " Amount",      lin,   -1,  1, 0, bip,  nullptr)

//        id        name                 kind    lo     hi     default  format      choices
#define KING_PARAMS(X) \
    X(beat,      "Crown",               lin,    0,     1,     .57f,    beat,       nullptr) \
    X(beatmode,  "Crown Mode",          choice, 0,     2,     0,       name,       kBeatModes) \
    X(beatlock,  "Follow Song",         onoff,  0,     1,     0,       name,       nullptr) \
    X(w1,        "Wave 1",              lin,    0,     1,     .5f,     pct,        nullptr) \
    X(oct1,      "Octave 1",            whole,  -2,    2,     0,       oct,        nullptr) \
    X(w2,        "Wave 2",              lin,    0,     1,     .5f,     pct,        nullptr) \
    X(oct2,      "Octave 2",            whole,  -2,    2,     0,       oct,        nullptr) \
    X(voices,    "Voices",              whole,  1,     8,     1,       num,        nullptr) \
    X(spread,    "Spread",              lin,    0,     1,     .35f,    pct,        nullptr) \
    X(mix,       "Wave Mix",            lin,    0,     1,     .5f,     pct,        nullptr) \
    X(drift,     "Drift",               lin,    0,     1,     0,       pct,        nullptr) \
    X(cutoff,    "Cutoff",              log,    30,    20000, 900,     hz,         nullptr) \
    X(bite,      "Bite",                lin,    0,     1,     .15f,    pct,        nullptr) \
    X(fenv,      "Filter Envelope",     lin,    -1,    1,     .15f,    bip,        nullptr) \
    X(fkey,      "Filter Key Track",    lin,    0,     1,     .3f,     pct,        nullptr) \
    X(fdrive,    "Filter Drive",        lin,    0,     1,     .2f,     pct,        nullptr) \
    X(ftype,     "Filter Type",         choice, 0,     5,     0,       name,       kFilters) \
    X(lrate,     "LFO Rate",            lin,    0,     1,     .4f,     lfo,        nullptr) \
    X(ldepth,    "LFO to Cutoff",       lin,    -1,    1,     0,       bip,        nullptr) \
    X(lamp,      "LFO to Amp",          lin,    0,     1,     0,       pct,        nullptr) \
    X(lpitch,    "LFO to Pitch",        lin,    0,     1,     0,       pct,        nullptr) \
    X(lphase,    "LFO to Phase",        lin,    0,     1,     0,       pct,        nullptr) \
    X(lsync,     "LFO Sync",            onoff,  0,     1,     1,       name,       nullptr) \
    X(lshape,    "LFO Shape",           choice, 0,     4,     0,       name,       kLfoShapes) \
    X(seqon,     "Sequencer",           onoff,  0,     1,     0,       name,       nullptr) \
    X(step,      "Step Length",         choice, 0,     5,     3,       name,       kSteps) \
    X(swing,     "Swing",               lin,    0,     1,     0,       pct,        nullptr) \
    X(phon,      "Phaser",              onoff,  0,     1,     0,       name,       nullptr) \
    X(phrate,    "Phaser Rate",         lin,    0,     1,     .3f,     pct,        nullptr) \
    X(phdepth,   "Phaser Depth",        lin,    0,     1,     .6f,     pct,        nullptr) \
    X(chon,      "Chorus",              onoff,  0,     1,     0,       name,       nullptr) \
    X(chrate,    "Chorus Rate",         lin,    0,     1,     .3f,     pct,        nullptr) \
    X(chwidth,   "Chorus Width",        lin,    0,     1,     .6f,     pct,        nullptr) \
    X(saon,      "Saturate",            onoff,  0,     1,     1,       name,       nullptr) \
    X(saheat,    "Saturate Heat",       lin,    0,     1,     .3f,     pct,        nullptr) \
    X(samix,     "Saturate Mix",        lin,    0,     1,     1,       pct,        nullptr) \
    X(dion,      "Distort",             onoff,  0,     1,     0,       name,       nullptr) \
    X(digain,    "Distort Gain",        lin,    0,     1,     .4f,     pct,        nullptr) \
    X(ditone,    "Distort Tone",        lin,    0,     1,     .5f,     pct,        nullptr) \
    X(cron,      "Crush",               onoff,  0,     1,     0,       name,       nullptr) \
    X(crbits,    "Crush Bits",          lin,    0,     1,     .7f,     pct,        nullptr) \
    X(crrate,    "Crush Rate",          lin,    0,     1,     .7f,     pct,        nullptr) \
    X(noon,      "Notch",               onoff,  0,     1,     0,       name,       nullptr) \
    X(nofreq,    "Notch Frequency",     log,    80,    8000,  600,     hz,         nullptr) \
    X(nosweep,   "Notch Sweep",         lin,    0,     1,     .5f,     pct,        nullptr) \
    X(moon,      "Morph",               onoff,  0,     1,     0,       name,       nullptr) \
    X(mofreq,    "Morph Frequency",     log,    60,    12000, 1200,    hz,         nullptr) \
    X(moblend,   "Morph Blend",         lin,    0,     1,     .5f,     pct,        nullptr) \
    X(deon,      "Delay",               onoff,  0,     1,     0,       name,       nullptr) \
    X(detime,    "Delay Time",          choice, 0,     6,     3,       name,       kTimes) \
    X(defdbk,    "Delay Feedback",      lin,    0,     1,     .35f,    pct,        nullptr) \
    X(demix,     "Delay Mix",           lin,    0,     1,     .25f,    pct,        nullptr) \
    X(reon,      "Reverb",              onoff,  0,     1,     0,       name,       nullptr) \
    X(resize,    "Reverb Size",         lin,    0,     1,     .5f,     pct,        nullptr) \
    X(remix,     "Reverb Mix",          lin,    0,     1,     .25f,    pct,        nullptr) \
    X(spon,      "Space",               onoff,  0,     1,     0,       name,       nullptr) \
    X(sptype,    "Space Type",          choice, 0,     3,     0,       name,       kSpaces) \
    X(spmix,     "Space Mix",           lin,    0,     1,     .3f,     pct,        nullptr) \
    X(texon,     "Texture",             onoff,  0,     1,     0,       name,       nullptr) \
    X(txtype,    "Texture Sound",       choice, 0,     4,     0,       name,       kTextures) \
    X(txlevel,   "Texture Level",       lin,    0,     1,     .5f,     pct,        nullptr) \
    X(txpitch,   "Texture Pitch",       whole,  -24,   24,    0,       semi,       nullptr) \
    X(txstart,   "Texture Start",       lin,    0,     1,     0,       pct,        nullptr) \
    X(txloop,    "Texture Loop",        lin,    0,     1,     1,       pct,        nullptr) \
    X(txrev,     "Texture Reverse",     onoff,  0,     1,     0,       name,       nullptr) \
    X(txstretch, "Texture Stretch",     onoff,  0,     1,     1,       name,       nullptr) \
    X(eqon,      "Equalizer",           onoff,  0,     1,     0,       name,       nullptr) \
    X(eqlow,     "EQ Low",              lin,    -15,   15,    0,       db,         nullptr) \
    X(eqmid,     "EQ Mid",              lin,    -15,   15,    0,       db,         nullptr) \
    X(eqhigh,    "EQ High",             lin,    -15,   15,    0,       db,         nullptr) \
    X(aa,        "Amp Attack",          log,    .001f, 10,    .004f,   secs,       nullptr) \
    X(ad,        "Amp Decay",           log,    .005f, 12,    .5f,     secs,       nullptr) \
    X(as,        "Amp Sustain",         lin,    0,     1,     1,       pct,        nullptr) \
    X(ar,        "Amp Release",         log,    .005f, 12,    .12f,    secs,       nullptr) \
    X(fa,        "Filter Attack",       log,    .001f, 10,    .004f,   secs,       nullptr) \
    X(fd,        "Filter Decay",        log,    .005f, 12,    .5f,     secs,       nullptr) \
    X(fs,        "Filter Sustain",      lin,    0,     1,     .4f,     pct,        nullptr) \
    X(fr,        "Filter Release",      log,    .005f, 12,    .3f,     secs,       nullptr) \
    X(subon,     "Throne",              onoff,  0,     1,     1,       name,       nullptr) \
    X(sublevel,  "Sub Level",           lin,    0,     1,     .7f,     pct,        nullptr) \
    X(subshape,  "Sub Shape",           lin,    0,     1,     0,       pct,        nullptr) \
    X(suboct,    "Sub Octave",          whole,  -2,    0,     0,       oct,        nullptr) \
    X(poly,      "Poly",                onoff,  0,     1,     0,       name,       nullptr) \
    X(glide,     "Glide",               lin,    0,     1,     .25f,    pct,        nullptr) \
    X(width,     "Width",               lin,    0,     2,     1,       pct,        nullptr) \
    X(output,    "Output",              lin,    -40,   6,     -6,      db,         nullptr) \
    X(fam1,      "Wave 1 Family",       choice, 0,     13,    0,       name,       kFamilies) \
    X(fam2,      "Wave 2 Family",       choice, 0,     13,    1,       name,       kFamilies) \
    X(ph1,       "Wave 1 Phase",        lin,    0,     1,     0,       deg,        nullptr) \
    X(ph2,       "Wave 2 Phase",        lin,    0,     1,     0,       deg,        nullptr) \
    X(phmode,    "Phase Start",         choice, 0,     2,     0,       name,       kPhaseModes) \
    X(l2rate,    "LFO 2 Rate",          lin,    0,     1,     .3f,     lfo2,       nullptr) \
    X(l2sync,    "LFO 2 Sync",          onoff,  0,     1,     1,       name,       nullptr) \
    X(l2shape,   "LFO 2 Shape",         choice, 0,     4,     0,       name,       kLfoShapes) \
    X(l3rate,    "LFO 3 Rate",          lin,    0,     1,     .6f,     lfo3,       nullptr) \
    X(l3sync,    "LFO 3 Sync",          onoff,  0,     1,     0,       name,       nullptr) \
    X(l3shape,   "LFO 3 Shape",         choice, 0,     4,     1,       name,       kLfoShapes) \
    X(ea,        "Mod Env Attack",      log,    .001f, 10,    .01f,    secs,       nullptr) \
    X(ed,        "Mod Env Decay",       log,    .005f, 12,    .6f,     secs,       nullptr) \
    X(es,        "Mod Env Sustain",     lin,    0,     1,     0,       pct,        nullptr) \
    X(er,        "Mod Env Release",     log,    .005f, 12,    .4f,     secs,       nullptr) \
    X(mac1,      "Macro 1",             lin,    0,     1,     0,       pct,        nullptr) \
    X(mac2,      "Macro 2",             lin,    0,     1,     0,       pct,        nullptr) \
    X(mac3,      "Macro 3",             lin,    0,     1,     0,       pct,        nullptr) \
    X(mac4,      "Macro 4",             lin,    0,     1,     0,       pct,        nullptr) \
    KING_SLOT(X, 1) KING_SLOT(X, 2) KING_SLOT(X, 3) KING_SLOT(X, 4) KING_SLOT(X, 5) KING_SLOT(X, 6) \
    KING_SLOT(X, 7) KING_SLOT(X, 8) KING_SLOT(X, 9) KING_SLOT(X, 10) KING_SLOT(X, 11) KING_SLOT(X, 12) \
    X(ensemble,  "Ensemble",            lin,    0,     1,     0,       pct,        nullptr) \
    X(arp,       "Arpeggiator",         choice, 0,     6,     0,       name,       kArps) \
    X(arpoct,    "Arp Octaves",         whole,  1,     4,     1,       num,        nullptr) \
    X(quality,   "Quality",             choice, 0,     2,     1,       name,       kQualities) \
    X(maxnotes,  "Max Notes",           whole,  2,     8,     8,       num,        nullptr)

enum Id : int
{
   #define X(id, name, kind, lo, hi, def, fmt, choices) id,
    KING_PARAMS (X)
   #undef X
    count
};

struct Def { const char* id; const char* name; Kind kind; float lo, hi, def; Fmt fmt; const char* choices; };

inline const std::array<Def, count>& defs()
{
    static const std::array<Def, count> d {{
       #define X(id, name, kind, lo, hi, def, fmt, choices) { #id, name, Kind::kind, lo, hi, def, Fmt::fmt, choices },
        KING_PARAMS (X)
       #undef X
    }};
    return d;
}
inline int find (const char* id) { for (int i = 0; i < count; ++i) if (std::strcmp (defs()[(size_t) i].id, id) == 0) return i; return -1; }

//== Modulation matrix ==========================================================
inline constexpr int kSlots = 12;
enum Source { srcOff, srcLfo1, srcLfo2, srcLfo3, srcFilt, srcAmp, srcMod, srcVel, srcKey, srcWheel, srcTouch, srcRandom, srcCrown, srcSeq, srcMac1, srcMac2, srcMac3, srcMac4, sources };
inline constexpr bool bipolar (int s) { return (s >= srcLfo1 && s <= srcLfo3) || s == srcKey || s == srcRandom || s == srcCrown; }
enum Special : int { toPitch = count, toAmp, toPan, toGap, targets };          // destinations that aren't a knob
inline constexpr int kDestIds[] { -1, toPitch, toAmp, toPan, toGap, w1, w2, mix, spread, drift, ph1, ph2, cutoff, bite, fdrive, fenv, beat, lrate, l2rate, l3rate, phrate, phdepth, chwidth, saheat, digain, ditone, crbits, crrate, nofreq, nosweep, mofreq, moblend, defdbk, demix, remix, spmix, txlevel, txstart, eqlow, eqmid, eqhigh, sublevel, subshape, width };
inline constexpr int kDestCount = (int) (sizeof (kDestIds) / sizeof (kDestIds[0]));
inline int destOf (int id) { for (int i = 1; i < kDestCount; ++i) if (kDestIds[i] == id) return i; return 0; }
/** These answer for every note on their own; the rest follow the newest note. */
inline constexpr bool perVoice (int t) { return t >= count || t == w1 || t == w2 || t == mix || t == spread || t == drift || t == ph1 || t == ph2 || t == cutoff || t == bite || t == fdrive || t == fenv || t == txlevel || t == txstart || t == sublevel || t == subshape; }
/** The computer's business, not the sound's: presets never touch these. */
inline constexpr bool isSetting (int id) { return id == quality || id == maxnotes; }

// The Crown. Tempo sync: length of one beating cycle in quarter notes.
inline constexpr int kBeatLengths = 8;
inline constexpr float beatQuarters[kBeatLengths] { 32, 16, 8, 4, 2, 1, .5f, .25f };
inline constexpr const char* beatNames[kBeatLengths] { "8 BARS", "4 BARS", "2 BARS", "1 BAR", "1/2", "1/4", "1/8", "1/16" };
inline int beatIndex (float v) { const int i = (int) (v * (kBeatLengths - 1) + .5f); return i < 0 ? 0 : i >= kBeatLengths ? kBeatLengths - 1 : i; }
inline constexpr float lfoQuarters[8] { 16, 8, 4, 2, 1, .5f, .25f, .125f };
inline constexpr const char* lfoNames[8] { "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32" };
inline constexpr float stepQuarters[6] { 1, .5f, 1.f / 3, .25f, 1.f / 6, .125f };
inline constexpr float timeQuarters[7] { .25f, 1.f / 3, .5f, .75f, 1, 1.5f, 2 };

inline constexpr int kSeq = 16;            // steps
enum Lane { laneNote, laneVel, laneLen, lanes };
}
