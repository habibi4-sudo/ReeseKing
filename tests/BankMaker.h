// Makes and grades the factory library: 4,500 Reese basses, pads and synths from recipes. Every sound is played before it gets in: a low, a middle and
// a high note, softly and hard. Silent, crackling, clipping, whistling, harsh, heavy on the computer, dead at one end of the keyboard, bass-less
// basses, pads that don't hold and near copies are thrown away and replaced.
//   king_test out --bank <part> <parts>       makes everything from nothing (parts run side by side; art/join_bank.py puts them together)
//   king_test out --make <bank>               one bank only
//   king_test out --regrade <part> <parts>    plays the library again after a change to the engine: keeps what passes, evens out its level, replaces the rest
// What this can't do is like a sound. For that there is the cross in the preset browser: Hidden.txt is the list of what a pair of ears refused.
#pragma once
#include "PluginProcessor.h"
#include <ctime>
#include <map>
#include <set>
#include <iostream>

namespace bank
{
using namespace king;
struct Rng      // same results on every computer
{
    juce::uint64 s; explicit Rng (juce::uint64 seed) : s (seed * 0x9E3779B97F4A7C15ull + 1) { for (int i = 0; i < 4; ++i) next(); }
    juce::uint64 next() { s ^= s >> 12; s ^= s << 25; s ^= s >> 27; return s * 2685821657736338717ull; }
    float u() { return (float) (next() >> 40) / 16777216.f; }
    float r (float a, float b) { return a + (b - a) * u(); }
    float lg (float a, float b) { return a * std::pow (b / a, u()); }
    int   n (int a, int b) { return a + (int) (next() % (juce::uint64) (b - a + 1)); }
    bool  p (float chance) { return u() < chance; }
    template <size_t N> float pick (const float (&v)[N]) { return v[(size_t) n (0, (int) N - 1)]; }
};
struct Sound { std::map<int, float> v; juce::String pattern; void set (Id i, float x) { v[i] = x; } float get (Id i) const { auto f = v.find (i); return f != v.end() ? f->second : defs()[(size_t) i].def; } };
enum Family { bass, pad, synth };
struct Kind_ { Family family; const char* sub; int howMany; void (*make) (Sound&, Rng&); const char* first; const char* second; int rules = 0; };
enum Rules { smooth808 = 1, whistles = 2, sung = 4 };

inline float cr (int index) { return (float) index / 7.f; }                    // a Crown position in tempo sync
inline float hzPos (float hz) { return std::log (hz / .05f) / std::log (400.f); }

// Ingredients shared by the recipes ------------------------------------------------
inline void crownIn (Sound& s, Rng& r, int slow, int fast, float freeChance = .15f, float classicChance = .1f)
{
    if (r.p (freeChance)) { s.set (beatmode, 1); s.set (beat, hzPos (r.lg (.18f, slow <= 2 ? 1.2f : 5.f))); } else if (r.p (classicChance)) { s.set (beatmode, 2); s.set (beat, r.r (.3f, .75f)); } else s.set (beat, cr (r.n (slow, fast)));
}
inline void saws (Sound& s, Rng& r)
{
    switch (r.n (0, 5)) { case 0: case 1: break; case 2: s.set (w1, r.r (.42f, .6f)); s.set (w2, r.r (.35f, .5f)); break; case 3: s.set (w1, r.r (.55f, .85f)); break; case 4: s.set (w2, r.r (.55f, .85f)); break; default: s.set (w1, r.r (.4f, .7f)); s.set (w2, r.r (.4f, .7f)); }
    s.set (mix, r.r (.38f, .62f));
}
inline void rounds (Sound& s, Rng& r) { s.set (w1, r.r (.05f, .35f)); s.set (w2, r.r (.08f, .32f)); s.set (mix, r.r (.35f, .65f)); }
inline void notchIn (Sound& s, Rng& r, float lo, float hi) { s.set (noon, 1); s.set (nofreq, r.lg (lo, hi)); s.set (nosweep, r.r (.25f, 1)); }
inline void grit (Sound& s, Rng& r, float lo, float hi) { s.set (dion, 1); s.set (digain, r.r (lo, hi)); s.set (ditone, r.r (.4f, .85f)); }
inline void crushIn (Sound& s, Rng& r) { s.set (cron, 1); s.set (crbits, r.r (.25f, .75f)); s.set (crrate, r.r (.5f, .92f)); }
inline void phaserIn (Sound& s, Rng& r) { s.set (phon, 1); s.set (phrate, r.r (.05f, .5f)); s.set (phdepth, r.r (.35f, .95f)); }
inline void chorusIn (Sound& s, Rng& r) { s.set (chon, 1); s.set (chrate, r.r (.08f, .5f)); s.set (chwidth, r.r (.35f, .95f)); }
inline void morphIn (Sound& s, Rng& r) { s.set (moon, 1); s.set (mofreq, r.lg (300, 4000)); s.set (moblend, r.r (.1f, .75f)); }
inline void wobble (Sound& s, Rng& r, int slow, int fast) { s.set (lrate, cr (r.n (slow, fast))); s.set (lshape, (float) (r.p (.6f) ? r.n (0, 1) : r.n (2, 4))); s.set (ldepth, r.r (.15f, .65f) * (r.p (.8f) ? 1.f : -1.f)); }
inline void delayIn (Sound& s, Rng& r, float lo, float hi) { s.set (deon, 1); s.set (detime, (float) r.n (0, 6)); s.set (defdbk, r.r (.15f, .65f)); s.set (demix, r.r (lo, hi)); }
inline void roomIn (Sound& s, Rng& r, float lo, float hi) { if (r.p (.6f)) { s.set (reon, 1); s.set (resize, r.r (.3f, .95f)); s.set (remix, r.r (lo, hi)); } else { s.set (spon, 1); s.set (sptype, (float) r.n (0, 3)); s.set (spmix, r.r (lo, hi) * .9f); } }
inline void textureIn (Sound& s, Rng& r, float lo, float hi, int from = 0, int to = 3) { s.set (texon, 1); s.set (txtype, (float) r.n (from, to)); s.set (txlevel, r.r (lo, hi)); s.set (txpitch, r.pick ({ 0, 0, 0, -12, 12, -5, 7 })); s.set (txstart, r.r (0, .6f)); s.set (txloop, r.r (.25f, 1)); s.set (txrev, r.p (.25f) ? 1.f : 0.f); }
inline void eqIn (Sound& s, Rng& r) { s.set (eqon, 1); s.set (eqlow, r.r (-5, 4)); s.set (eqmid, r.r (-7, 5)); s.set (eqhigh, r.r (-6, 6)); }
inline void throneIn (Sound& s, Rng& r, float lo, float hi) { s.set (sublevel, r.r (lo, hi)); if (r.p (.45f)) s.set (subshape, r.r (.05f, .6f)); }
inline void noThrone (Sound& s) { s.set (subon, 0); }
inline void filterOn (Sound& s, Rng& r, float lo, float hi, float res) { s.set (cutoff, r.lg (lo, hi)); s.set (bite, r.r (.02f, res)); s.set (fdrive, r.r (0, .5f)); s.set (fkey, r.r (0, .7f)); s.set (ftype, r.p (.55f) ? 0.f : r.p (.6f) ? 1.f : 2.f); s.set (fenv, r.r (-.1f, .35f)); s.set (fa, r.lg (.002f, .05f)); s.set (fd, r.lg (.08f, 1.2f)); s.set (fs, r.r (0, .7f)); s.set (saheat, r.r (.05f, .55f)); }
inline void pattern (Sound& s, Rng& r, float density, bool melodic)
{
    static const int scales[4][6] { { 0, 3, 5, 7, 10, 12 }, { 0, 2, 3, 7, 8, 12 }, { 0, 1, 5, 7, 8, 12 }, { 0, 5, 7, 10, 12, 12 } }; const auto& sc = scales[r.n (0, 3)]; const int loop = r.p (.5f) ? 8 : 16; float v[16][3];
    for (int i = 0; i < 16; ++i) { if (i >= loop && ! r.p (.12f)) { std::copy (v[i - loop], v[i - loop] + 3, v[i]); continue; } const bool hit = i == 0 || r.p (i % 4 == 0 ? density + .2f : i % 2 == 0 ? density : density * .7f); v[i][0] = (float) (i == 0 || ! melodic || r.p (.45f) ? 0 : sc[r.n (0, 5)]); v[i][1] = hit ? r.r (.55f, 1) : 0; v[i][2] = r.r (.25f, .95f); }
    s.set (seqon, 1); s.set (step, r.pick ({ 3, 3, 3, 1, 4, 1 })); s.set (swing, r.p (.4f) ? r.r (.1f, .7f) : 0); s.pattern.clear(); for (auto& x : v) s.pattern << juce::String (x[0], 0) << " " << juce::String (x[1], 2) << " " << juce::String (x[2], 2) << " ";
}

// Basses ------------------------------------------------------------------------------
inline void bassBody (Sound& s, Rng& r) { s.set (aa, r.lg (.001f, .012f)); s.set (ar, r.lg (.05f, .5f)); s.set (glide, r.p (.7f) ? r.r (.08f, .55f) : 0); s.set (spread, r.r (.05f, .5f)); s.set (width, r.r (.6f, 1.4f)); if (r.p (.3f)) s.set (voices, (float) r.n (2, 3)); }
inline void bClassic (Sound& s, Rng& r) { saws (s, r); bassBody (s, r); crownIn (s, r, 2, 5, .2f, .35f); filterOn (s, r, 380, 1500, .3f); throneIn (s, r, .55f, .8f); if (r.p (.35f)) notchIn (s, r, 250, 1200); if (r.p (.3f)) chorusIn (s, r); if (r.p (.2f)) crushIn (s, r); }
inline void bDark (Sound& s, Rng& r) { saws (s, r); bassBody (s, r); crownIn (s, r, 1, 4); filterOn (s, r, 180, 650, .4f); throneIn (s, r, .6f, .85f); s.set (drift, r.p (.4f) ? r.r (.05f, .4f) : 0); if (r.p (.55f)) notchIn (s, r, 160, 700); if (r.p (.35f)) phaserIn (s, r); if (r.p (.2f)) roomIn (s, r, .06f, .18f); if (r.p (.2f)) textureIn (s, r, .15f, .35f); }
inline void bNeuro (Sound& s, Rng& r) { saws (s, r); s.set (w2, r.r (.5f, 1)); bassBody (s, r); crownIn (s, r, 3, 6); filterOn (s, r, 1200, 7000, .5f); s.set (fdrive, r.r (.3f, .9f)); throneIn (s, r, .55f, .75f); grit (s, r, .35f, .85f); notchIn (s, r, 350, 2500); if (r.p (.45f)) morphIn (s, r); if (r.p (.45f)) phaserIn (s, r); if (r.p (.5f)) eqIn (s, r); if (r.p (.5f)) wobble (s, r, 3, 6); if (r.p (.3f)) s.set (lphase, r.r (.1f, .6f)); }
inline void bJump (Sound& s, Rng& r) { saws (s, r); bassBody (s, r); crownIn (s, r, 4, 7); filterOn (s, r, 500, 2600, .65f); s.set (ftype, r.pick ({ 0, 1, 3, 3, 5 })); wobble (s, r, 4, 6); s.set (ldepth, r.r (.4f, .85f)); throneIn (s, r, .55f, .8f); if (r.p (.7f)) grit (s, r, .25f, .7f); if (r.p (.25f)) crushIn (s, r); }
inline void bGarage (Sound& s, Rng& r) { if (r.p (.5f)) saws (s, r); else rounds (s, r); bassBody (s, r); crownIn (s, r, 4, 6); filterOn (s, r, 350, 1400, .35f); s.set (fenv, r.r (.15f, .55f)); s.set (fd, r.lg (.08f, .35f)); s.set (fs, r.r (0, .35f)); s.set (ad, r.lg (.25f, 1.2f)); s.set (as, r.r (.2f, .9f)); s.set (glide, r.r (.3f, .65f)); throneIn (s, r, .65f, .88f); if (r.p (.35f)) chorusIn (s, r); }
inline void b808 (Sound& s, Rng& r) { rounds (s, r); bassBody (s, r); crownIn (s, r, 2, 5); filterOn (s, r, 300, 1600, .25f); throneIn (s, r, .82f, 1); s.set (subshape, r.r (.1f, .8f)); s.set (ad, r.lg (.7f, 3.5f)); s.set (as, r.p (.7f) ? 0.f : r.r (.1f, .5f)); s.set (ar, r.lg (.1f, .7f)); s.set (glide, r.r (.25f, .75f)); if (r.p (.35f)) grit (s, r, .1f, .45f); if (r.p (.2f)) textureIn (s, r, .15f, .3f, 1, 3); }
inline void bSub (Sound& s, Rng& r) { rounds (s, r); bassBody (s, r); crownIn (s, r, 1, 4); filterOn (s, r, 120, 420, .2f); throneIn (s, r, .8f, 1); s.set (as, r.r (.6f, 1)); if (r.p (.4f)) chorusIn (s, r); }
inline void bFilth (Sound& s, Rng& r) { saws (s, r); bassBody (s, r); crownIn (s, r, 3, 6); filterOn (s, r, 900, 9000, .45f); grit (s, r, .5f, 1); throneIn (s, r, .55f, .75f); if (r.p (.55f)) crushIn (s, r); if (r.p (.5f)) notchIn (s, r, 300, 3000); if (r.p (.35f)) eqIn (s, r); if (r.p (.2f)) textureIn (s, r, .2f, .5f, 1, 3); }
inline void bRolling (Sound& s, Rng& r) { switch (r.n (0, 3)) { case 0: bDark (s, r); break; case 1: bNeuro (s, r); break; case 2: bGarage (s, r); break; default: bClassic (s, r); } s.set (ar, r.lg (.03f, .15f)); pattern (s, r, r.r (.35f, .75f), r.p (.75f)); if (r.p (.2f)) delayIn (s, r, .08f, .2f); }

// Pads --------------------------------------------------------------------------------
inline void padBody (Sound& s, Rng& r) { s.set (poly, 1); noThrone (s); s.set (voices, (float) r.n (2, 5)); s.set (spread, r.r (.5f, 1)); s.set (width, r.r (.9f, 1.7f)); s.set (aa, r.lg (.15f, 2.2f)); s.set (as, r.r (.65f, 1)); s.set (ar, r.lg (.7f, 4)); s.set (fa, r.lg (.1f, 2)); s.set (fd, r.lg (.5f, 4)); s.set (saheat, r.r (0, .3f)); }
/* pads */
inline void pDeep (Sound& s, Rng& r) { saws (s, r); padBody (s, r); crownIn (s, r, 0, 3, .3f, 0); filterOn (s, r, 250, 900, .3f); padBody (s, r); roomIn (s, r, .15f, .4f); if (r.p (.45f)) chorusIn (s, r); if (r.p (.4f)) phaserIn (s, r); if (r.p (.35f)) s.set (oct1, -1); }
inline void pAir (Sound& s, Rng& r) { if (r.p (.5f)) saws (s, r); else rounds (s, r); crownIn (s, r, 0, 3, .35f, 0); filterOn (s, r, 1500, 7000, .2f); padBody (s, r); chorusIn (s, r); roomIn (s, r, .3f, .6f); if (r.p (.4f)) textureIn (s, r, .2f, .5f, 0, 2); if (r.p (.3f)) s.set (oct2, 1); if (r.p (.4f)) eqIn (s, r); }
/** Singers: the choir waves, many copies, each with a pitch, a vibrato and a start of its own. The Crown stands almost still, so nothing beats like a Reese. */
inline void singers (Sound& s, Rng& r, float vowelLo, float vowelHi)
{
    s.set (poly, 1); noThrone (s); s.set (fam1, 13); s.set (fam2, 13); const float v = r.r (vowelLo, vowelHi); s.set (w1, v); s.set (w2, std::max (0.f, std::min (1.f, v + r.r (-.14f, .14f)))); s.set (mix, r.r (.4f, .6f)); s.set (voices, (float) r.n (5, 8)); s.set (ensemble, r.r (.65f, 1)); s.set (beatmode, 1); s.set (beat, r.r (0, .12f)); s.set (spread, r.r (.6f, 1)); s.set (width, r.r (1, 1.5f));
    s.set (cutoff, r.lg (3500, 14000)); s.set (bite, r.r (0, .08f)); s.set (fdrive, 0); s.set (fkey, r.r (0, .4f)); s.set (ftype, 2); s.set (fenv, r.r (0, .12f)); s.set (saon, 0); s.set (aa, r.lg (.08f, .7f)); s.set (as, r.r (.8f, 1)); s.set (ad, r.lg (.6f, 3)); s.set (ar, r.lg (.4f, 2.2f)); s.set (fa, r.lg (.05f, .8f));
}
inline void breathIn (Sound& s, Rng& r, float lo, float hi) { s.set (texon, 1); s.set (txtype, 4); s.set (txlevel, r.r (lo, hi)); s.set (txpitch, 0); s.set (txstart, r.r (0, .3f)); s.set (txloop, 1); }
inline void hall (Sound& s, Rng& r, float lo, float hi) { if (r.p (.6f)) { s.set (spon, 1); s.set (sptype, r.p (.8f) ? 0.f : 3.f); s.set (spmix, r.r (lo, hi)); } else { s.set (reon, 1); s.set (resize, r.r (.6f, .98f)); s.set (remix, r.r (lo, hi)); } }
inline void pChoir (Sound& s, Rng& r) { singers (s, r, 0, 1); hall (s, r, .25f, .55f); if (r.p (.7f)) breathIn (s, r, .1f, .3f); if (r.p (.25f)) chorusIn (s, r); if (r.p (.2f)) s.set (oct2, r.p (.6f) ? 1.f : -1.f); if (r.p (.3f)) eqIn (s, r); }
inline void pCinema (Sound& s, Rng& r) { saws (s, r); crownIn (s, r, 0, 2, .4f, 0); filterOn (s, r, 300, 2200, .45f); padBody (s, r); s.set (aa, r.lg (.6f, 3)); s.set (fenv, r.r (.15f, .6f)); s.set (fa, r.lg (.8f, 4)); s.set (spon, 1); s.set (sptype, (float) r.n (0, 3)); s.set (spmix, r.r (.25f, .6f)); if (r.p (.6f)) textureIn (s, r, .25f, .65f); if (r.p (.4f)) notchIn (s, r, 300, 2500); if (r.p (.3f)) delayIn (s, r, .12f, .35f); }
inline void pMotion (Sound& s, Rng& r) { saws (s, r); crownIn (s, r, 2, 5, .2f, 0); filterOn (s, r, 500, 3000, .45f); padBody (s, r); wobble (s, r, 1, 5); if (r.p (.5f)) s.set (lamp, r.r (.2f, .8f)); if (r.p (.4f)) s.set (lphase, r.r (.1f, .5f)); if (r.p (.6f)) phaserIn (s, r); if (r.p (.5f)) notchIn (s, r, 300, 2500); if (r.p (.5f)) delayIn (s, r, .12f, .35f); roomIn (s, r, .15f, .4f); }
inline void pTape (Sound& s, Rng& r) { if (r.p (.5f)) saws (s, r); else rounds (s, r); crownIn (s, r, 1, 4, .4f, 0); filterOn (s, r, 500, 2500, .3f); padBody (s, r); s.set (drift, r.r (.2f, .9f)); s.set (lsync, 0); s.set (lrate, r.r (.3f, .6f)); s.set (lpitch, r.r (.05f, .14f)); crushIn (s, r); s.set (crbits, r.r (.5f, .85f)); textureIn (s, r, .15f, .4f, 3, 3); s.set (txpitch, 0); if (r.p (.6f)) roomIn (s, r, .15f, .35f); }

// Synths ------------------------------------------------------------------------------
inline void synthBody (Sound& s, Rng& r) { noThrone (s); s.set (spread, r.r (.2f, .8f)); s.set (width, r.r (.8f, 1.5f)); if (r.p (.5f)) s.set (voices, (float) r.n (2, 4)); if (r.p (.3f)) s.set (oct2, r.p (.7f) ? 1.f : -1.f); }
inline void sLead (Sound& s, Rng& r) { saws (s, r); crownIn (s, r, 3, 6, .4f); filterOn (s, r, 1400, 9000, .45f); synthBody (s, r); s.set (glide, r.r (.1f, .55f)); s.set (as, r.r (.6f, 1)); s.set (ar, r.lg (.08f, .5f)); if (r.p (.45f)) grit (s, r, .15f, .6f); if (r.p (.4f)) { s.set (lsync, 0); s.set (lrate, r.r (.72f, .82f)); s.set (lpitch, r.r (.08f, .2f)); } if (r.p (.6f)) delayIn (s, r, .1f, .35f); if (r.p (.5f)) roomIn (s, r, .1f, .3f); }
inline void sPluck (Sound& s, Rng& r) { if (r.p (.7f)) saws (s, r); else rounds (s, r); crownIn (s, r, 3, 6, .4f); filterOn (s, r, 250, 1800, .5f); synthBody (s, r); s.set (poly, 1); s.set (fenv, r.r (.35f, .8f)); s.set (fd, r.lg (.06f, .4f)); s.set (fs, r.r (0, .15f)); s.set (ad, r.lg (.15f, .9f)); s.set (as, 0); s.set (ar, r.lg (.08f, .7f)); if (r.p (.65f)) delayIn (s, r, .12f, .4f); if (r.p (.6f)) roomIn (s, r, .12f, .4f); }
inline void sKeys (Sound& s, Rng& r) { rounds (s, r); if (r.p (.4f)) s.set (w2, r.r (.3f, .7f)); crownIn (s, r, 2, 5, .4f, 0); filterOn (s, r, 700, 4500, .3f); synthBody (s, r); s.set (poly, 1); s.set (fenv, r.r (.1f, .5f)); s.set (ad, r.lg (.8f, 4)); s.set (as, r.r (0, .45f)); s.set (ar, r.lg (.15f, .9f)); if (r.p (.6f)) chorusIn (s, r); if (r.p (.3f)) phaserIn (s, r); roomIn (s, r, .1f, .3f); }
inline void sStab (Sound& s, Rng& r) { saws (s, r); crownIn (s, r, 4, 7, .35f); filterOn (s, r, 700, 5000, .5f); synthBody (s, r); s.set (poly, 1); s.set (voices, (float) r.n (2, 4)); s.set (fenv, r.r (.2f, .6f)); s.set (fd, r.lg (.05f, .3f)); s.set (fs, r.r (0, .3f)); s.set (ad, r.lg (.12f, .5f)); s.set (as, r.r (0, .2f)); s.set (ar, r.lg (.05f, .4f)); if (r.p (.4f)) grit (s, r, .1f, .5f); if (r.p (.3f)) crushIn (s, r); if (r.p (.6f)) delayIn (s, r, .1f, .35f); if (r.p (.7f)) roomIn (s, r, .1f, .35f); }
/** A slot of the matrix. */
inline void mod (Sound& s, int src, int target, float amount) { for (int i = 0; i < kSlots; ++i) if (s.get ((Id) (m1s + i * 3)) < .5f) { s.set ((Id) (m1s + i * 3), (float) src); s.set ((Id) (m1d + i * 3), (float) destOf (target)); s.set ((Id) (m1a + i * 3), amount); return; } }
/** The big one: every kind of polyphonic and mono synth, on all wave families and the matrix. */
inline void sSynth (Sound& s, Rng& r)
{
    synthBody (s, r); crownIn (s, r, 1, 6, .35f, .1f); s.set (poly, r.p (.75f) ? 1.f : 0.f); s.set (aa, r.lg (.002f, .06f)); s.set (as, r.r (.45f, 1)); s.set (ad, r.lg (.3f, 2.5f)); s.set (ar, r.lg (.12f, 1.1f)); if (s.get (poly) < .5f) s.set (glide, r.r (0, .45f)); s.set (w1, r.r (.1f, .9f)); s.set (w2, r.r (.1f, .9f)); s.set (mix, r.r (.25f, .75f)); filterOn (s, r, 700, 6500, .45f); s.set (ftype, r.pick ({ 0, 0, 1, 1, 2, 3, 5 }));
    auto fam = [&] (int a, int b) { s.set (fam1, (float) a); s.set (fam2, (float) b); };
    switch (r.n (0, 9))
    {
        case 0: fam (0, r.n (0, 1)); saws (s, r); s.set (voices, (float) r.n (2, 5)); s.set (fenv, r.r (.1f, .5f)); if (r.p (.6f)) chorusIn (s, r); break;                                   // analog
        case 1: fam (r.n (1, 5), r.n (1, 7)); mod (s, srcFilt, w1, r.r (.2f, .7f)); if (r.p (.5f)) mod (s, srcMod, w2, r.r (-.6f, .6f)); s.set (cutoff, r.lg (2500, 14000)); break;            // phase distortion
        case 2: fam (r.n (6, 7), r.n (0, 7)); mod (s, srcMod, w1, r.r (-.7f, .7f)); s.set (es, r.r (0, .4f)); s.set (cutoff, r.lg (2500, 12000)); break;                                       // resonant sweep
        case 3: fam (8, r.pick ({ 0, 8, 8, 9 })); mod (s, r.p (.5f) ? srcLfo2 : srcMod, w1, r.r (.2f, .6f)); if (r.p (.5f)) mod (s, srcLfo3, w2, r.r (.1f, .4f)); s.set (cutoff, r.lg (2200, 9000)); break;      // talking
        case 4: fam (9, r.pick ({ 9, 9, 0, 1 })); s.set (as, r.r (.7f, 1)); s.set (fenv, r.r (0, .2f)); s.set (cutoff, r.lg (1500, 8000)); if (r.p (.7f)) phaserIn (s, r); break;              // organ
        case 5: fam (10, r.pick ({ 10, 10, 0, 1 })); mod (s, srcMod, w1, r.r (.15f, .6f)); s.set (ed, r.lg (.08f, 1.2f)); mod (s, srcVel, w1, r.r (.05f, .3f)); s.set (w1, r.r (.02f, .4f)); s.set (cutoff, r.lg (3000, 14000)); s.set (as, r.r (.15f, .8f)); break;     // FM
        case 6: fam (11, r.pick ({ 11, 0, 1, 11 })); mod (s, r.p (.5f) ? srcLfo2 : srcFilt, w1, r.r (.15f, .6f)); s.set (cutoff, r.lg (1500, 7000)); break;                                      // wavefolder
        case 7: fam (12, r.pick ({ 12, 0, 1 })); mod (s, r.p (.6f) ? srcMod : srcLfo2, w1, r.r (-.7f, .7f)); s.set (ed, r.lg (.15f, 1.5f)); if (r.p (.5f)) grit (s, r, .1f, .4f); break;        // hard sync
        case 8: fam (r.n (0, 12), r.n (0, 12)); mod (s, srcLfo2, mix, r.r (.2f, .6f)); s.set (l2rate, cr (r.n (1, 5))); wobble (s, r, 2, 5); break;                                                // morphing
        default: fam (r.n (0, 12), r.n (0, 12)); s.set (cron, 1); s.set (crbits, r.r (.35f, .8f)); s.set (crrate, r.r (.6f, .95f)); s.set (as, r.r (.3f, 1)); break;                            // 8 bit
    }
    if (r.p (.35f)) s.set (oct2, r.pick ({ 1, 1, -1 })); if (r.p (.3f)) mod (s, srcVel, cutoff, r.r (.1f, .35f)); if (r.p (.25f)) mod (s, srcKey, cutoff, r.r (.05f, .25f)); if (r.p (.25f)) mod (s, srcRandom, toPan, r.r (.15f, .5f)); if (r.p (.25f)) mod (s, srcLfo3, toPan, r.r (.1f, .5f)); if (r.p (.2f)) mod (s, srcCrown, cutoff, r.r (-.2f, .2f)); s.set (l3rate, r.r (.35f, .75f)); s.set (phmode, r.pick ({ 0, 0, 1, 2 })); if (r.p (.3f)) s.set (ph2, r.r (.05f, .95f)); if (r.p (.3f)) s.set (drift, r.r (.05f, .4f));
    if (r.p (.3f)) chorusIn (s, r); if (r.p (.15f)) phaserIn (s, r); if (r.p (.15f)) notchIn (s, r, 400, 3000); if (r.p (.15f)) morphIn (s, r); if (r.p (.45f)) delayIn (s, r, .08f, .32f); if (r.p (.55f)) roomIn (s, r, .08f, .32f); if (r.p (.12f)) textureIn (s, r, .15f, .4f); if (r.p (.25f)) eqIn (s, r);
    // the wheel and the macros always do something useful: open, warp, space
    mod (s, srcWheel, r.p (.6f) ? cutoff : w1, r.r (.2f, .45f)); mod (s, srcMac1, cutoff, r.p (.8f) ? .4f : -.4f); mod (s, srcMac2, r.p (.5f) ? w1 : w2, s.get (w1) > .5f ? -.6f : .6f); mod (s, srcMac3, spread, .6f); if (s.get (deon) > .5f) mod (s, srcMac4, demix, .5f); else if (s.get (reon) > .5f) mod (s, srcMac4, remix, .5f); else if (s.get (spon) > .5f) mod (s, srcMac4, spmix, .5f); else mod (s, srcMac4, fdrive, .6f);
}
inline void sSequence (Sound& s, Rng& r) { switch (r.n (0, 2)) { case 0: sPluck (s, r); break; case 1: sLead (s, r); break; default: sKeys (s, r); } s.set (poly, 0); s.set (glide, r.p (.4f) ? r.r (.1f, .45f) : 0); s.set (ar, r.lg (.04f, .25f)); pattern (s, r, r.r (.5f, .95f), true); if (r.p (.6f)) delayIn (s, r, .12f, .35f); }
inline void sBrass (Sound& s, Rng& r) { saws (s, r); crownIn (s, r, 2, 5, .3f, 0); filterOn (s, r, 350, 1500, .3f); synthBody (s, r); s.set (poly, 1); s.set (fenv, r.r (.25f, .65f)); s.set (fa, r.lg (.03f, .35f)); s.set (fd, r.lg (.3f, 1.5f)); s.set (fs, r.r (.3f, .8f)); s.set (aa, r.lg (.01f, .12f)); s.set (as, r.r (.6f, .95f)); s.set (ar, r.lg (.1f, .5f)); s.set (saheat, r.r (.2f, .6f)); if (r.p (.5f)) chorusIn (s, r); roomIn (s, r, .1f, .3f); }

static const Kind_ kinds[] {
    { bass, "Classic",  300, bClassic, "Detroit|Vintage|Original|Heritage|Old Crown|First|Pressed|Dubplate|Warehouse|Basement|Loft|Belleville|Rewind|Honest|Faithful|Seasoned|Proper|Ancestral|Rolling|Steady|Sunday|Hardcore|Selector|Bonfire", "Reese|Throne|Rumble|Lineage|Anthem|Pressure|Decree|Banner|Monarch|Groove|Cellar|Session|Weight|Regent|Dynasty|Bassline|Cabinet|Riddim|Oath|Hymn" },
    { bass, "Dark",     250, bDark, "Black|Midnight|Hollow|Buried|Obsidian|Sunless|Coal|Raven|Crypt|Dungeon|Starless|Umbral|Grave|Cold|Silent|Nocturnal|Haunted|Eclipse|Catacomb|Pitch", "Keep|Mantle|Veil|Chamber|Procession|Shroud|Kingdom|Abyss|Fog|Tomb|Vigil|Undertow|Omen|Passage|Curfew|Whisper|Moat|Requiem|Cloak|Hunger" },
    { bass, "Neuro",    250, bNeuro, "Synaptic|Cortex|Hydraulic|Mutant|Cyber|Nerve|Reactor|Serrated|Toxic|Razor|Plasma|Titanium|Voltage|Parasite|Biomech|Quantum|Venom|Kinetic|Fractured|Magnetic", "Tyrant|Engine|Spine|Weapon|Protocol|Jaw|Swarm|Circuit|Talon|Reflex|Mandible|Breach|Exo|Torsion|Signal|Growler|Drill|Machine|Claw|Surge" },
    { bass, "Jump Up",  200, bJump, "Rowdy|Cheeky|Bouncing|Barking|Rude|Loose|Wild|Clown|Skanking|Rubber|Mad|Screwface|Jester's|Gremlin|Bossy|Naughty|Wobbling|Lively", "Jester|Bark|Wobbler|Yelp|Racket|Prank|Stomper|Riot|Squelch|Skank|Hooligan|Tantrum|Shout|Bounce|Mob|Grin" },
    { bass, "Garage",   200, bGarage, "Two Step|Velvet|Shuffled|Swinging|Champagne|Sliding|Champion|Night Bus|Silk|Postcode|Smooth|Skipping|Late|Uptown|Polished|Speed|Sweet|Balcony", "Slide|Swinger|Skipper|Dub|Groover|Shuffle|Strut|Waltz|Roller|Cruiser|Lounge|Duke|Courtier|Taxi|Mover|Affair" },
    { bass, "808",      250, b808, "Royal|Diamond|Trunk|Chrome|Heavy|Golden|Marble|Knocking|Bulletproof|Platinum|Armored|Sovereign|Street|Velour|Tinted|Mafia|Drill|Trap|Phonk|Concrete", "808|Boom|Slider|Knock|Thump|Trunk|Majesty|Kick|Quake|Slab|Ransom|Motorcade|Bankroll|Fist|Cannon|Boulder|Drop|Vault" },
    { bass, "Sub",      150, bSub, "Deep|Abyssal|Submerged|Low|Subterranean|Seismic|Tidal|Still|Gentle|Bottomless|Ocean|Tectonic|Patient|Warm|Quiet", "Foundation|Pressure|Floor|Trench|Bedrock|Current|Pillar|Tide|Anchor|Mass|Root|Harbor|Plate|Pulse" },
    { bass, "Filthy",   200, bFilth, "Filthy|Rotten|Shredded|Molten|Scorched|Rusted|Savage|Brutal|Ripped|Burning|Feral|Ruthless|Diseased|Wrecked|Acid|Blistered|Ragged|Sludge", "Guillotine|Chainsaw|Furnace|Butcher|Warlord|Grinder|Massacre|Gutter|Inferno|Usurper|Hammer|Wreck|Fang|Rebellion|Slag|Torch" },
    { bass, "Rolling",  200, bRolling, "Marching|Rolling|Galloping|Patrolling|Charging|Prowling|Stalking|Driven|Relentless|Restless|Running|Tireless|Chasing|Circling|Pacing|Advancing", "Cavalry|Parade|Guard|Convoy|Patrol|Crusade|Regiment|Pursuit|Caravan|Legion|Horsemen|March|Column|Squadron|Drill|Hunt" },
    { pad, "Deep",      180, pDeep, "Sunken|Heavy|Slow|Drowned|Ancient|Bronze|Low|Sleeping|Dim|Velvet|Umber|Twilight|Submarine|Buried|Weighted|Solemn", "Cathedral|Palace|Horizon|Dusk|Lullaby|Mantle|Reverie|Basin|Mist|Tapestry|Slumber|Chamber|Ember|Vault|Monolith" },
    { pad, "Airy",      180, pAir, "Silver|Floating|Weightless|Pale|Crystal|Feathered|Morning|Translucent|Distant|Drifting|Lunar|Snowlit|Open|Halcyon|Gossamer|Glass", "Halo|Canopy|Skyline|Aurora|Veil|Breath|Cloud|Garden|Daybreak|Wings|Crown|Balcony|Meadow|Lantern|Terrace" },
    { pad, "Choir",     140, pChoir, "Sacred|Royal|Kneeling|Candlelit|Celestial|Hushed|Holy|Chanting|Marble|Cloistered|Humming|Blessed|Evensong", "Choir|Coronation|Chapel|Voices|Hymnal|Vespers|Congregation|Anointing|Psalm|Requiem|Procession|Abbey" },
    { pad, "Cinematic", 180, pCinema, "Fallen|Epic|Forgotten|Burning|Endless|Stormlit|Exiled|Conquered|Colossal|Frozen|Desert|Last|Prophetic|Shattered|Rising|Crimson", "Empire|Battlefield|Prologue|Siege|Kingdom|Exodus|Citadel|Legend|Dynasty|Ruins|Throne|Frontier|Epilogue|Banner|Oath" },
    { pad, "Moving",    180, pMotion, "Turning|Breathing|Shifting|Pulsing|Orbiting|Swaying|Spiralling|Rippling|Circling|Migrating|Shimmering|Wandering|Flickering|Swelling|Revolving", "Tide|Orrery|Current|Carousel|Constellation|Pendulum|Weather|River|Mirage|Banners|Lanterns|Clockwork|Dunes|Satellites" },
    { pad, "Tape",      140, pTape, "Faded|Dusty|Worn|Sepia|Warped|Yellowed|Thrifted|Crackling|Rewound|Sunbleached|Nostalgic|Mothballed|Tarnished", "Cassette|Photograph|Memory|Polaroid|Heirloom|Postcard|Attic|Reel|Diary|Wallpaper|Matinee|Keepsake" },
    { synth, "Lead",    200, sLead, "Piercing|Royal|Searing|Golden|Screaming|Proud|Blazing|Sharp|Triumphant|Rogue|Gilded|Laser|Ascending|Fearless|Neon|Sworn", "Herald|Lance|Sabre|Trumpet|Victory|Falcon|Spear|Beacon|Challenger|Messenger|Duel|Comet|Knight|Sceptre|Arrow" },
    { synth, "Pluck",   180, sPluck, "Dripping|Tiny|Jewelled|Snapping|Polished|Icy|Springing|Brittle|Glinting|Nimble|Bright|Woven|Pearl|Clipped|Sugared", "Ruby|Harp|Pebble|Needle|Droplet|Locket|Coin|Bead|Thimble|Lute|Spark|Button|Trinket|Pin|Gem" },
    { synth, "Keys",    160, sKeys, "Ivory|Ebony|Parlour|Mellow|Candle|Smoky|Lacquered|Drawing Room|Amber|Cobalt|Late Night|Walnut|Mirrored|Dreaming", "Organ|Clavier|Piano|Harmonium|Keys|Celeste|Ballad|Nocturne|Sonata|Recital|Tines|Ledger|Hour" },
    { synth, "Stab",    160, sStab, "Rave|Swift|Sudden|Hoover|Hard|Flash|Steel|Punchy|Ruthless|Cold|Twin|Electric|Mentasm|Snap", "Stab|Dagger|Ambush|Strike|Hit|Verdict|Jab|Slash|Alarm|Execution|Blow|Command|Salute" },
    { synth, "Sequence", 170, sSequence, "Ticking|Coded|Hopping|Woven|Looping|Clockwork|Twinkling|Spinning|Skipping|Dancing|Threaded|Counting|Patterned|Racing", "Court|Mosaic|Carousel|Cipher|Minuet|Automaton|Tapestry|Ritual|Abacus|Chessboard|Courier|Gears|Quadrille" },
    { synth, "Brass",   130, sBrass, "Imperial|Burnished|Ceremonial|Noble|Bold|Gleaming|Stately|Regal|Copper|Heroic|Grand|Parading", "Fanfare|Horns|Bugle|Entrance|Procession|Brass|Salute|Coronet|Overture|Arrival|Cortege|Herald" },
    { synth, "Synth",   500, sSynth, "Analog|Digital|Neon|Velvet|Chrome|Solar|Polar|Sonic|Hyper|Prism|Voltaic|Astral|Binary|Cosmic|Electric|Fluid|Hollow|Infra|Liquid|Magnetic|Orbital|Plastic|Radiant|Stellar|Ultra|Vector|Xenon|Zenith|Turbo|Glassy|Copper|Midnight", "Monarch|Regent|Empress|Matrix|Oscillator|Circuit|Realm|Sovereign|Machine|Signal|Kingdom|Prophet|Voyager|Majesty|Generator|Spectrum|Dominion|Highness|Emperor|Module|Wave|Consort|Baron|Viscount|Laureate|Resonator" },
};

// Judging ------------------------------------------------------------------------------
inline juce::String brief (float v, int places) { if (places == 0) return juce::String (juce::roundToInt (v)); return juce::String (v, places).trimCharactersAtEnd ("0").trimCharactersAtEnd ("."); }
constexpr int kPrint = 48; using Print = std::array<float, kPrint>;
struct Verdict { bool ok = false; juce::String why; float gain = 0, cpu = 0; Print print {}; };
struct Take { bool nan = false; float loud = 0, held = 0, ear = 0, dc = 0, whistle = 0, low = 0, high = 0, harsh = 0, crackle = 0, after = 0, wobble = 0; std::array<float, 16> band {}; std::array<float, 8> shape {}; };

inline double cpuNow() { return (double) std::clock() / CLOCKS_PER_SEC; }
/** One performance, measured. */
inline Take listen (KingProcessor& p, const std::vector<int>& notes, float vel, double hold, double tail, double& cpu)
{
    Take t; constexpr double sr = 44100; const int block = 512, len = (int) ((hold + tail) * sr); p.engine.reset(); juce::AudioBuffer<float> out (2, len); out.clear(); const auto c0 = cpuNow();
    for (int at = 0; at < len; at += block) { const int m = std::min (block, len - at); juce::MidiBuffer mb; for (int n : notes) { if (at == 0) mb.addEvent (juce::MidiMessage::noteOn (1, n, vel), 0); const int off = (int) (hold * sr); if (off >= at && off < at + m) mb.addEvent (juce::MidiMessage::noteOff (1, n), off - at); } float* c[2] { out.getWritePointer (0, at), out.getWritePointer (1, at) }; juce::AudioBuffer<float> b (c, 2, m); p.processBlock (b, mb); }
    cpu = std::max (cpu, (cpuNow() - c0) / (hold + tail)); const float *l = out.getReadPointer (0), *r = out.getReadPointer (1);
    const int w = (int) (sr * .3), hop = w / 4; double sum = 0, dc = 0; int cnt = 0; for (int at = 0; at + w <= len; at += hop) { double e = 0; for (int i = 0; i < w; i += 2) e += l[at + i] * (double) l[at + i] + r[at + i] * (double) r[at + i]; const float q = (float) std::sqrt (e / w); if (at < hold * sr) t.loud = std::max (t.loud, q); else t.after = std::max (t.after, q); if (at > hold * sr * .5 && at < hold * sr - w) { sum += q; ++cnt; } } t.held = cnt > 0 ? (float) (sum / cnt) : 0;
    for (int i = 0; i < len; i += 3) { if (! Engine::sane (l[i]) || ! Engine::sane (r[i])) { t.nan = true; return t; } dc += l[i]; } t.dc = (float) std::fabs (dc * 3 / len);
    { float last = 1e9f; const int q = (int) (sr * .08); for (int at = (int) (sr * .3); at + q < hold * sr; at += q) { double e = 0; for (int i = 0; i < q; ++i) e += l[at + i] * (double) l[at + i]; const float db = 10 * std::log10 ((float) (e / q) + 1e-12f); if (last < 1e8f) t.wobble = std::max (t.wobble, db - last); last = std::min (last, db); } }      // how much the level climbs again after it began to fall
    // crackle: single jumps far beyond anything the sound does regularly. Every 20 ms has its biggest jump; a crackle towers over its neighbours
    { const int f = 882; std::vector<float> j; for (int at = 2; at + f < len; at += f) { float top = 0; for (int i = at; i < at + f; ++i) top = std::max (top, std::fabs (l[i] - 2 * l[i - 1] + l[i - 2])); j.push_back (top); } for (size_t i = 4; i + 2 < j.size(); ++i) if (i != (size_t) (hold * sr / f) && i != (size_t) (hold * sr / f) + 1) { const float around = std::max ({ j[i - 2], j[i - 1], j[i + 1], j[i + 2], .01f }); if (j[i] > .12f) t.crackle = std::max (t.crackle, j[i] / around); } }
    juce::dsp::FFT f (12); std::vector<double> bins (2048, 0.0); std::vector<float> d (8192); for (int at = (int) (sr * .04); at + 4096 < len; at += 4096) { std::fill (d.begin(), d.end(), 0.f); for (int i = 0; i < 4096; ++i) d[(size_t) i] = (l[at + i] + r[at + i]) * (float) (.5 - .5 * std::cos (twoPi * i / 4096)); f.performFrequencyOnlyForwardTransform (d.data()); for (int i = 1; i < 2048; ++i) bins[(size_t) i] += d[(size_t) i] * (double) d[(size_t) i]; }
    std::array<double, 16> band {}; double total = 1e-12, top = 0, low = 0, high = 0, ear = 0, harsh = 0; for (int i = 1; i < 2048; ++i) { const double hz = i * sr / 4096, e = bins[(size_t) i], q = hz * hz / (hz * hz + 110.0 * 110.0); band[(size_t) juce::jlimit (0, 15, (int) (std::log2 (hz / 30) * 1.7))] += e; total += e; ear += e * (.15 + .85 * q); if (hz > 1500) top = std::max (top, e + bins[(size_t) i - 1]); if (hz < 75) low += e; if (hz > 130) high += e; if (hz > 5500 && hz < 14000) harsh += e; }
    t.whistle = (float) (top / total); t.low = (float) (low / total); t.high = (float) (high / total); t.harsh = (float) (harsh / total); t.ear = t.loud * (float) std::sqrt (ear / total);
    for (size_t i = 0; i < 16; ++i) t.band[i] = juce::jlimit (-60.f, 0.f, (float) (10 * std::log10 (band[i] / total + 1e-9))) / 12; for (int q = 0; q < 8; ++q) { double e = 0; const int a = len * q / 8, b = len * (q + 1) / 8; for (int i = a; i < b; i += 4) e += l[i] * (double) l[i]; t.shape[(size_t) q] = juce::jlimit (-40.f, 6.f, (float) (10 * std::log10 (e * 4 / (b - a) + 1e-9) - 20 * std::log10 (t.loud + 1e-9f))) / 9; }
    return t;
}
inline float dbOf (float x) { return 20 * std::log10 (x + 1e-9f); }
inline Verdict judge (KingProcessor& p, const Kind_& k, const Sound& s)
{
    Verdict v; auto no = [&v] (const char* why) { v.why = why; return v; }; const bool many = s.get (poly) > .5f, isSub = juce::String (k.sub) == "Sub"; std::array<float, count> val; for (int i = 0; i < count; ++i) val[(size_t) i] = s.get ((Id) i); val[output] = -6;
    p.applyValues (val, s.pattern); p.setPlayHead (nullptr); p.setRateAndBufferSizeDetails (44100, 512); p.prepareToPlay (44100, 512); if (s.get (spon) > .5f) for (int i = 0; i < 6; ++i) { juce::Thread::sleep (8); juce::AudioBuffer<float> b (2, 512); b.clear(); juce::MidiBuffer none; p.processBlock (b, none); }      // lets the convolution arrive
    const double hold = k.family == pad ? 2.6 : 1.5; double cpu = 0; std::vector<int> main { 60 }; if (k.family == bass) main = { 31 }; else if (many) main = { 48, 55, 60, 63 };
    const auto a = listen (p, main, .8f, hold, .5, cpu); if (a.nan) return no ("nan"); if (a.loud < .012f) return no ("quiet"); if (a.dc > .01f) return no ("dc"); if (k.family == pad && a.held < a.loud * .3f) return no ("pad fades"); if (a.whistle > .22f && (k.rules & whistles) == 0) return no ("whistle"); if (a.harsh > .18f) return no ("harsh"); if (a.crackle > 9) return no ("crackle"); if (a.after > a.loud * 1.6f) return no ("grows after release");
    if (k.family == bass && a.low < .12f) return no ("no bass"); if ((k.rules & smooth808) != 0) { if (a.wobble > .8f) return no ("wobbles"); if (a.low < .5f) return no ("no weight"); if (a.harsh > .01f) return no ("harsh"); } else if (k.family == bass && a.high < (isSub ? .002f : .02f)) return no ("only sub"); if (k.family != bass && a.high < .5f) return no ("muddy");
    // the ends of the keyboard
    const auto lo = listen (p, { k.family == bass ? 26 : k.family == pad ? 41 : 45 }, 1.f, 1, .15, cpu), hi = listen (p, { k.family == bass ? 45 : k.family == pad ? 74 : 79 }, .6f, 1, .15, cpu); const float one = many && k.family != bass ? 4.5f : 0;      // one note against a chord
    for (auto* t : { &lo, &hi }) { if (t->nan) return no ("nan"); if (t->dc > .012f) return no ("dc"); if (t->crackle > 11) return no ("crackle"); } if (dbOf (hi.ear) < dbOf (a.ear) - 17 - one) return no ("dies up high"); if (dbOf (lo.ear) < dbOf (a.ear) - 17 - one) return no ("dies down low"); if (dbOf (hi.ear) > dbOf (a.ear) + 7 || dbOf (lo.ear) > dbOf (a.ear) + 9) return no ("jumps out"); if (hi.whistle > .5f && k.family == bass) return no ("whistle"); if (hi.harsh > .3f) return no ("harsh");
    // touch: harder is louder, softer still speaks
    const auto soft = listen (p, { main[0] }, .25f, .6, .05, cpu), hard = listen (p, { main[0] }, 1.f, .6, .05, cpu); const float touch_ = dbOf (hard.ear) - dbOf (soft.ear); if (touch_ < (k.family == bass || s.get (dion) > .5f ? -1.f : .5f)) return no ("no touch");      // distortion evens it out, and should
    if (touch_ > 20) return no ("too much touch"); v.cpu = (float) cpu; if (cpu > .16) return no ("heavy");
    const float loudest = std::max (a.ear, std::max (lo.ear, hi.ear) * .8f), wantDb = k.family == bass ? -19.5f : k.family == pad ? -21.f : -20.f; v.gain = wantDb - dbOf (loudest); const float roomLeft = -.8f - dbOf (std::max ({ a.loud, lo.loud, hi.loud }) * 1.9f); v.gain = juce::jlimit (-24.f, 12.f, std::min (v.gain, roomLeft)); if (v.gain <= -24.f || -6 + v.gain > 6) return no ("level");
    for (size_t i = 0; i < 16; ++i) { v.print[i] = a.band[i]; v.print[24 + i / 2] += lo.band[i] * .35f; v.print[32 + i / 2] += hi.band[i] * .35f; } for (size_t i = 0; i < 8; ++i) { v.print[16 + i] = a.shape[i]; v.print[40 + i] = soft.shape[i] * .4f; } v.ok = true; return v;
}
inline float apart (const Sound& a, const Sound& b, const Print& x, const Print& y)      // how different two sounds are: heard + how they are made
{
    float d = 0; for (size_t i = 0; i < (size_t) kPrint; ++i) d += (x[i] - y[i]) * (x[i] - y[i]); float k = 0; auto at = [] (const Sound& s, Id i) { const auto& q = defs()[(size_t) i]; const float v = s.get (i); return q.kind == Kind::log ? std::log (v / q.lo) / std::log (q.hi / q.lo) : (v - q.lo) / (q.hi - q.lo); };
    for (Id i : { beat, beatmode, w1, w2, ldepth, lrate, lamp, step, phon, chon, dion, cron, noon, moon, deon, reon, spon, texon, txtype, sptype, fam1, fam2, m1s, m1d, cutoff, saheat, aa, ad, ar, ed, m1a, glide, subshape, arp, arpoct, voices, detime, oct2 }) { const float t = at (a, i) - at (b, i); k += t * t; } if (a.pattern != b.pattern) k += .5f; return std::sqrt (d) + .8f * std::sqrt (k);
}

inline juce::String lineOf (const char* fam, const char* sub, const juce::String& name, const Sound& s)
{
    juce::String o; o << fam << "|" << sub << "|" << name << "|"; bool first = true; for (auto& kv : s.v) { const auto& q = defs()[(size_t) kv.first]; if (std::fabs (kv.second - q.def) < 1e-4f) continue; o << (first ? "" : ",") << q.id << "=" << brief (kv.second, q.hi > 100 ? 0 : kv.second < .1f && kv.second > 0 ? 4 : 3); first = false; } return o << "|" << s.pattern.trim();
}
static const char* const famNames[] { "Reese Bass", "Reese Pads", "Reese Synths" };

/** The library as it is, played again. */
inline int regrade (KingProcessor& p, int part, int parts)
{
    const auto& all = factoryPresets(); std::map<juce::String, int> why; int kept = 0, moved_ = 0, changed = 0; std::vector<float> cost;
    for (int i = handMadePresets() + part; i < (int) all.size(); i += parts)
    {
        const auto& q = all[(size_t) i]; const Kind_* k = nullptr; for (auto& x : kinds) if (q.bank == x.sub && q.family == famNames[x.family]) k = &x; if (k == nullptr) continue; Sound s; s.pattern = q.pattern; for (auto& kv : q.set) s.v[kv.first] = kv.second; auto v = judge (p, *k, s); bool same = true;
        if (! v.ok) { ++why[v.why]; ++changed; same = false; Rng r (770001 + (juce::uint64) i * 31); do { s = {}; k->make (s, r); v = judge (p, *k, s); } while (! v.ok); }
        const float to = -6 + v.gain; if (! same || std::fabs (s.get (output) - to) > 2.f) { if (same) ++moved_; s.set (output, to); } if (same) ++kept; cost.push_back (v.cpu); std::cout << i << "#" << lineOf (famNames[k->family], k->sub, q.name, s) << std::endl;
    }
    std::sort (cost.begin(), cost.end()); std::cerr << kept << " kept (" << moved_ << " with a new level), " << changed << " replaced; CPU median " << 100 * cost[cost.size() / 2] << "%, worst " << 100 * cost.back() << "%" << std::endl; for (auto& w : why) std::cerr << "   replaced, " << w.first << ": " << w.second << std::endl; return 0;
}
/** One bank of the library with a new recipe: names and places stay. Prints the whole library in the format of --regrade. */
inline int remake (KingProcessor& p, const juce::String& what)
{
    const auto& all = factoryPresets(); std::vector<std::pair<Sound, Print>> in; for (int i = handMadePresets(); i < (int) all.size(); ++i)
    {
        const auto& q = all[(size_t) i]; const Kind_* k = nullptr; for (auto& x : kinds) if (q.bank == x.sub && q.family == famNames[x.family]) k = &x; Sound s; s.pattern = q.pattern; for (auto& kv : q.set) s.v[kv.first] = kv.second;
        if (q.bank == what) { Rng r (880001 + (juce::uint64) i * 31); Verdict v; for (;;) { s = {}; k->make (s, r); v = judge (p, *k, s); bool twin = false; if (v.ok) for (auto& o : in) twin |= apart (s, o.first, v.print, o.second) < 1.1f; if (v.ok && ! twin) break; } s.set (output, -6 + v.gain); in.push_back ({ s, v.print }); } std::cout << i << "#" << lineOf (famNames[k->family], k->sub, q.name, s) << std::endl;
    } std::cerr << in.size() << " remade" << std::endl; return 0;
}
inline int run (KingProcessor& p, int part, int parts, const juce::String& only = {})
{
    int made = 0; std::map<juce::String, int> why;
    for (int ki = 0; ki < (int) std::size (kinds); ++ki)
    {
        const auto& k = kinds[ki]; if (only.isNotEmpty() ? only != k.sub : ki % parts != part) continue; const auto a = juce::StringArray::fromTokens (k.first, "|", ""), b = juce::StringArray::fromTokens (k.second, "|", ""); Rng r (9001 + (juce::uint64) ki * 7919); std::vector<juce::String> names; for (auto& x : a) for (auto& y : b) if (x != y) names.push_back (x + " " + y); for (size_t i = names.size(); i > 1; --i) std::swap (names[i - 1], names[(size_t) (r.next() % i)]);
        if ((int) names.size() < k.howMany) { std::cerr << "not enough names for " << k.sub << std::endl; return 1; } std::vector<std::pair<Sound, Print>> in; float need = 1.9f; int tries = 0;
        while ((int) in.size() < k.howMany)
        {
            if (++tries % 100 == 0) need *= .955f; Sound s; k.make (s, r); const auto v = judge (p, k, s); if (! v.ok) { ++why[v.why]; continue; } bool twin = false; for (auto& o : in) if (apart (s, o.first, v.print, o.second) < need) { twin = true; break; } if (twin) { ++why["twin"]; continue; }
            s.set (output, -6 + v.gain); std::cout << lineOf (famNames[k.family], k.sub, names[in.size()], s) << std::endl; in.push_back ({ s, v.print }); ++made;
        }
        std::cerr << k.sub << ": " << k.howMany << " from " << tries << " tries, distance " << need << std::endl;
    }
    for (auto& w : why) std::cerr << "   refused, " << w.first << ": " << w.second << std::endl; std::cerr << made << " made" << std::endl; return 0;
}
}
