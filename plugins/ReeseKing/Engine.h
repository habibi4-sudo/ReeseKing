// THE REESE KING - sound engine.
//
//   voices:  two stacks of waves around ONE master pitch  ->  drive  ->  filter  ->  amp
//   mids:    notch  ->  saturate / distort (oversampled)  ->  crush  ->  low cut  ->  phaser  ->  chorus  ->  morph  ->  EQ  ->  delay  ->  reverb  ->  space  ->  width
//   Throne:  a clean mono sub, locked to the master pitch, added after all of that
//
// The Crown: a normal Reese detunes its oscillators and takes whatever beating comes out, faster on every higher note.
// Here nothing is detuned. The PHASE GAP between the stacks is moved directly, so the beating has one speed on every key and
// can sit exactly on the tempo. Copy i of wave 1 sits at -(i + 1/2) gaps, copy i of wave 2 at +(i + 1/2): every pair is a
// whole number of gaps apart, so the complete pattern repeats after one cycle no matter how many copies there are.
//
// Rules for everything that runs in render(): no allocation, no locks that wait, no files, no std::vector growth.
// tests/king_test.cpp counts allocations and fails if there is one.
#pragma once
#include "Params.h"
#include "Tables.h"
#include <atomic>
#include <cstring>
#include <map>
#include <memory>

namespace king
{
constexpr int kVoices = 8, kStack = 8, kChunk = 32, kSpaceBlock = 512;
constexpr double twoPi = juce::MathConstants<double>::twoPi;
constexpr float fPi = juce::MathConstants<float>::pi;
inline float dbGain (float db) { return db <= -39.9f ? 0.f : std::pow (10.f, db / 20.f); }
inline float prewarp (float hz, double sr) { return std::tan (fPi * std::min (hz, (float) sr * .47f) / (float) sr); }

//== Building blocks ============================================================
/** State variable filter (trapezoidal), stable under fast modulation. */
struct Svf
{
    float s1[2] {}, s2[2] {}, k = 1, a1 = 1, a2 = 0, a3 = 0, low = 0, band = 0, high = 0;
    void warped (float g, float damping) { k = damping; a1 = 1 / (1 + g * (g + k)); a2 = g * a1; a3 = g * a2; }
    void set (float hz, float damping, double sr) { warped (prewarp (hz, sr), damping); }
    void run (int c, float x) { const float v3 = x - s2[c], v1 = a1 * s1[c] + a2 * v3, v2 = s2[c] + a2 * s1[c] + a3 * v3; s1[c] = 2 * v1 - s1[c]; s2[c] = 2 * v2 - s2[c]; low = v2; band = v1; high = x - k * v1 - v2; }
    void clear() { s1[0] = s1[1] = s2[0] = s2[1] = 0; }
};
/** Close to tanh, a fraction of the cost. */
inline float softTanh (float x) { x = std::max (-4.f, std::min (4.f, x)); const float q = x * x; return x * (135135.f + q * (17325.f + q * (378.f + q))) / (135135.f + q * (62370.f + q * (3150.f + q * 28.f))); }
struct Ladder
{
    float z[2][4] {}; float g = .1f, res = 0, tail = 1;
    void warped (float w, float r) { g = w / (1 + w); res = r * 4.1f; tail = 1 / (1 + res * g * g * g * g); }
    float run (int c, float x)
    {
        auto* s = z[c]; const float rest = (((s[0] * g + s[1]) * g + s[2]) * g + s[3]) * (1 - g); float u = softTanh ((x * (1 + res * .5f) - res * rest) * tail);
        for (int i = 0; i < 4; ++i) { const float v = (u - s[i]) * g, y = v + s[i]; s[i] = y + v; u = y; } return u;
    }
    void clear() { std::fill (&z[0][0], &z[0][0] + 8, 0.f); }
};
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1[2] {}, x2[2] {}, y1[2] {}, y2[2] {};
    enum Type { lowShelf, peak, highShelf };
    void set (Type t, double hz, double db, double sr)
    {
        const double A = std::pow (10.0, db / 40), w = twoPi * std::min (hz, sr * .45) / sr, c = std::cos (w), q = t == peak ? .8 : .707, al = std::sin (w) / (2 * q), r = 2 * std::sqrt (A) * al; double B0, B1, B2, A0, A1, A2;
        if (t == peak) { B0 = 1 + al * A; B1 = -2 * c; B2 = 1 - al * A; A0 = 1 + al / A; A1 = -2 * c; A2 = 1 - al / A; }
        else
        {
            const double s = t == lowShelf ? 1 : -1;
            B0 = A * ((A + 1) - s * (A - 1) * c + r); B1 = s * 2 * A * ((A - 1) - s * (A + 1) * c); B2 = A * ((A + 1) - s * (A - 1) * c - r);
            A0 = (A + 1) + s * (A - 1) * c + r; A1 = -s * 2 * ((A - 1) + s * (A + 1) * c); A2 = (A + 1) + s * (A - 1) * c - r;
        }
        b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0); a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
    }
    float run (int c, float x) { const float y = b0 * x + b1 * x1[c] + b2 * x2[c] - a1 * y1[c] - a2 * y2[c]; x2[c] = x1[c]; x1[c] = x; y2[c] = y1[c]; y1[c] = y; return y; }
    float response (double hz, double sr) const { const std::complex<double> z = std::polar (1.0, -twoPi * hz / sr); return (float) std::abs (((double) b0 + (double) b1 * z + (double) b2 * z * z) / (1.0 + (double) a1 * z + (double) a2 * z * z)); }
    void clear() { for (int c = 0; c < 2; ++c) x1[c] = x2[c] = y1[c] = y2[c] = 0; }
};
struct EnvRates { float a = 0, d = 0, s = 0, r = 0; };
struct Env
{
    enum Stage { off, attack, decay, release } stage = off; float v = 0;
    void on() { stage = attack; }
    void letGo() { if (stage != off) stage = release; }
    float run (const EnvRates& q)
    {
        switch (stage)
        {
            case attack:  v += q.a * (1.25f - v); if (v >= 1) { v = 1; stage = decay; } break;
            case decay:   v += q.d * (q.s - v); break;
            case release: v += q.r * (-.0004f - v); if (v <= 0) { v = 0; stage = off; } break;
            default: break;
        }
        return v;
    }
    static float coef (float secs, double sr, bool isAttack) { return 1 - (float) std::exp (-1 / (std::max (.0005, (double) secs) * sr * (isAttack ? .62 : .28))); }
    static EnvRates rates (float a, float d, float s, float r, double sr) { return { coef (a, sr, true), coef (d, sr, false), s, coef (r, sr, false) }; }
};
/** x / sqrt (1 + x^2) with exact first-order anti-aliasing. For this curve the usual awkward division disappears: no special case, no logarithm. */
struct SoftDrive { float x1 = 0, f1 = 1; float run (float x) { const float f = std::sqrt (1 + x * x), y = (x + x1) / (f + f1); x1 = x; f1 = f; return y; } };
/** The Distort curve (soft clip + a touch of fold) with the same anti-aliasing. */
struct HardDrive
{
    double x1 = 0, f1 = .75 - .35 / 1.1;
    static double curve (double z) { const double q = std::max (-4.0, std::min (4.0, z)); return .75 * z / std::sqrt (1 + z * z) + .35 * std::sin (1.1 * q); }
    static double area (double z) { const double a = std::fabs (z); return .75 * std::sqrt (1 + z * z) + .35 * (a <= 4 ? -std::cos (1.1 * a) / 1.1 : -std::cos (4.4) / 1.1 + std::sin (4.4) * (a - 4)); }
    float run (float x) { const double z = x, f = area (z), d = z - x1, y = std::fabs (d) > 1e-5 ? (f - f1) / d : curve (.5 * (z + x1)); x1 = z; f1 = f; return (float) y; }
};
struct Noise { juce::uint32 s = 22222; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (juce::int32) s * 4.656613e-10f; } };

struct Sample { std::vector<float> d; double rate = 44100; juce::String name; };
using Signals = std::array<float, sources>;

//== One key ====================================================================
struct Voice
{
    int note = -1, root = -1; float vel = 1, semis = 0, target = 0, dice = 0; juce::uint32 born = 0; int gateLeft = -1;
    double phase = 0, gap = 0; float offs[2] {}, push = 0; float wander[2] {}, wanderTo[2] {}; int wanderIn = 0; bool fresh = true;
    Env amp, filt, mod; Svf f1, f2; Ladder ladder; SoftDrive drive[2]; float sub = 0, gl = 0, gr = 0;
    double texAt = 0; float texFade = 0;
    // the ensemble: every copy becomes a singer with a pitch, a vibrato and a start of its own
    struct Singer { double at = 0; float cents = 0, aim = 0, turn = 0, rate = 5, late = 0, up = 0; int hold = 0; }; Singer singer[2][kStack]; float age = 0; bool sung = false;
    // the two waves as they sound right now: mixed only when something about them changes
    struct Wave { float shape = -1; int family = -1, mip = -1; bool headless = false; int bits = 8; std::vector<float> t = std::vector<float> ((size_t) Tables::maxSize + 1, 0.f); } wave[2];
    bool busy() const { return amp.stage != Env::off; }
    void quiet() { note = root = -1; amp = filt = mod = {}; gateLeft = -1; sub = 0; gl = gr = 0; clearSound(); phase = gap = 0; push = offs[0] = offs[1] = 0; wander[0] = wander[1] = wanderTo[0] = wanderTo[1] = 0; wanderIn = 0; texAt = 0; texFade = 0; born = 0; }
    void clearSound() { f1.clear(); f2.clear(); ladder.clear(); drive[0] = drive[1] = {}; }
};

//== The instrument =============================================================
class Engine
{
public:
    Engine() { tables = &Tables::get(); factoryTexture (0); for (int i = 0; i < count; ++i) want[(size_t) i] = now[(size_t) i] = defs()[(size_t) i].def; }      // everything heavy is made here, never while playing

    void prepare (double rate, int block)
    {
        sr = rate; juce::ignoreUnused (block);
        for (int q = 0; q < 3; ++q) { over[q] = std::make_unique<juce::dsp::Oversampling<float>> (2, (size_t) q + 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true); over[q]->initProcessing (kChunk); }
        const auto size = [] (double n) { size_t s = 1024; while ((double) s < n) s *= 2; return s; }; for (auto& d : echo) d.assign (size (sr * 4 + 8), 0.f); for (auto& d : chorus) d.assign (size (sr * .02 + kChunk + 8), 0.f);
        room.setSampleRate (sr); { const juce::ScopedLock l (spaceGate); const int type = juce::jlimit (0, 3, juce::roundToInt (want[sptype])); irWaiting = false; loadSpace (cachedSpace (type, sr)); space.prepare ({ sr, (juce::uint32) kSpaceBlock, 2 }); space.reset(); spaceLoaded = type; }      // loading first makes prepare() wait for it: the first note of a bounce has its reverb
        for (int i = 0; i < count; ++i) now[(size_t) i] = want[(size_t) i]; reset();
    }
    void reset()
    {
        for (auto& v : voice) v.quiet(); heldN = 0; for (auto& d : echo) std::fill (d.begin(), d.end(), 0.f); for (auto& d : chorus) std::fill (d.begin(), d.end(), 0.f); echoBlank = echo[0].size(); room.reset(); roomSet = {}; for (auto& c : spaceIn) std::fill (std::begin (c), std::end (c), 0.f); for (auto& c : spaceOut) std::fill (std::begin (c), std::end (c), 0.f); spaceAt = 0; spaceRest = 0;
        for (auto* f : { &notchA, &notchB, &morph, &cutA, &cutB, &toneF }) f->clear(); for (auto& e : eq) e.clear(); eqSet[0] = 1e9f; for (auto& c : ap) for (auto& x : c) x = 0; side = sideZ = phLfo = chLfo = echoLen = peak = 0; echoLp[0] = echoLp[1] = crushHold[0] = crushHold[1] = 0; crushAt = 1; cutHz = 60; seqStep = -1; arpAt = 0; seqVel = 0;
        for (auto& l : lfos) l = {}; free = 0; noise = {}; viewGap = 0; lead = 0; chord = {}; bite1[0] = bite1[1] = {}; for (auto& o : over) if (o != nullptr) o->reset(); osUsed = -1; calm = 1 << 30; clock = 0;
    }
    void setParam (int i, float v) { want[(size_t) i] = v; }
    /** Rendering to a file: always the best quality. */
    void setOffline (bool b) { offline = b; }
    void setTransport (double b, bool playing, double ppq) { bpm = juce::jlimit (20.0, 400.0, b); rolling = playing; if (playing) song = ppq; }
    void setBend (float semis) { bend = semis; }
    void setWheel (float v) { wheel = v; }
    void setTouch (float v) { touch = v; }
    void setSustain (bool on) { sustain = on; if (! on) for (int i = heldN; --i >= 0;) if (held[(size_t) i].lifted) { const int n = held[(size_t) i].note; drop (n); lift (n); } }

    void noteOn (int note, float vel)
    {
        calm = 0; drop (note); if (heldN == 0 && ! rolling) { free = 0; seqStep = -1; } if (heldN == 0) arpAt = 0; if (heldN < (int) held.size()) held[(size_t) heldN++] = { note, vel, false };
        if (want[seqon] > .5f) return;       // the sequencer plays it on its next step
        strike (note, note, vel, heldN > 1);
    }
    void noteOff (int note) { for (int i = 0; i < heldN; ++i) if (held[(size_t) i].note == note && sustain) { held[(size_t) i].lifted = true; return; } drop (note); lift (note); }
    void allOff() { heldN = 0; for (auto& v : voice) release (v); }
    bool asleep() const { return calm > (juce::int64) (sr * 5); }

    /** Replaces the output. */
    void render (float* L, float* R, int n)
    {
        if (irWaiting.load (std::memory_order_acquire)) { loadSpace (std::move (irNext)); irWaiting.store (false, std::memory_order_release); }
        if (asleep()) { std::fill (L, L + n, 0.f); std::fill (R, R + n, 0.f); const double q = bpm / 60 / sr * n; if (rolling) song += q; free += q; viewPeak = 0; viewNotes = 0; viewStep = -1; viewTex = -1; return; }      // nothing has sounded for five seconds: cost nothing
        while (n > 0) { const int m = std::min (n, kChunk); chunk (L, R, m); L += m; R += m; n -= m; }
    }

    // Message thread
    void setSample (std::shared_ptr<const Sample> s) { { const juce::SpinLock::ScopedLockType l (sampleLock); own.swap (s); } }      // the old one is freed after the lock is gone
    std::shared_ptr<const Sample> getSample() const { const juce::SpinLock::ScopedLockType l (sampleLock); return own; }
    static const Sample& factoryTexture (int i) { static const std::array<Sample, 5> t { bake (0), bake (1), bake (2), bake (3), bake (4) }; return t[(size_t) juce::jlimit (0, 4, i)]; }
    /** Call often: loads the chosen space when it changed (the convolution does the heavy part on its own thread, one for all instances). */
    void feedSpace (int type)
    {
        const juce::ScopedLock l (spaceGate);      // hosts may prepare on one thread while the window's timer is here
        if (type == spaceLoaded.load() || sr <= 0 || irWaiting.load (std::memory_order_acquire)) return; irNext = cachedSpace (type, sr); spaceLoaded = type; irWaiting.store (true, std::memory_order_release);      // the audio thread takes it from here
    }

    std::array<std::array<std::atomic<float>, kSeq>, lanes> pattern {};       // note: semitones 0..12, velocity 0..1 (0 = rest), length 0..1

    // For the panel
    std::atomic<float> viewGap { 0 }, viewLfo { 0 }, viewLfoPhase { 0 }, viewPeak { 0 }, viewTex { -1 }; std::atomic<int> viewStep { -1 }, viewNotes { 0 };
    std::array<std::atomic<float>, sources> viewSource {};                    // every modulation source, live
    std::array<std::atomic<float>, count> viewMod {};                         // where modulation has moved each control, 0..1 (only valid for controls that are a destination)

private:
    /** Hands a response to the convolution. Only where process() can't be running: on the audio thread (it only moves the buffer, no memory is touched) or in prepare. */
    void loadSpace (juce::AudioBuffer<float>&& ir) { space.loadImpulseResponse (std::move (ir), sr, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::yes); }
    juce::AudioBuffer<float> irNext; std::atomic<bool> irWaiting { false };
    struct Held { int note = 0; float vel = 0; bool lifted = false; };
    struct Lfo { double at = 0; int cycle = -1; float random = 0, v = 0; };
    struct Slot { int src, dst; float amt; };
    double sr = 44100; const Tables* tables = nullptr; std::array<float, count> want {}, now {}, eff {};
    std::array<Voice, kVoices> voice; std::array<Held, 64> held {}; int heldN = 0; juce::uint32 clock = 0; bool sustain = false, offline = false; float bend = 0, wheel = 0, touch = 0;
    double bpm = 120, song = 0, free = 0; bool rolling = false; int seqStep = -1, arpAt = 0; float seqVel = 0; Lfo lfos[3]; Noise noise; std::array<Slot, kSlots> slot {}; int slots = 0; std::array<bool, targets> hit {}; Signals chord {}; int lead = 0; juce::int64 calm = 1 << 30; EnvRates ampR, filtR, modR;
    std::unique_ptr<juce::dsp::Oversampling<float>> over[3]; int osUsed = -1;
    juce::SharedResourcePointer<juce::dsp::ConvolutionMessageQueue> queue; juce::dsp::Convolution space { *queue }; std::atomic<int> spaceLoaded { -1 }; juce::CriticalSection spaceGate; float spaceIn[2][kSpaceBlock] {}, spaceOut[2][kSpaceBlock] {}; int spaceAt = 0, spaceRest = 0;
    juce::Reverb room; juce::Reverb::Parameters roomSet;
    Svf notchA, notchB, morph, cutA, cutB, toneF; Biquad eq[3]; float eqSet[3] { 1e9f, 0, 0 }, ap[2][6] {}, phLfo = 0, chLfo = 0, side = 0, sideZ = 0, crushHold[2] {}, crushAt = 1, echoLp[2] {}; HardDrive bite1[2]; std::vector<float> echo[2], chorus[2]; size_t echoAt = 0, chorusAt = 0, echoBlank = 0; float echoLen = 0, cutHz = 60, peak = 0;
    std::shared_ptr<const Sample> own; mutable juce::SpinLock sampleLock;

    float p (int i) const { return eff[(size_t) i]; }
    bool sw (int i) const { return want[(size_t) i] > .5f; }
    int  n (int i) const { return juce::roundToInt (want[(size_t) i]); }
    int  grade() const { return offline ? 2 : juce::jlimit (0, 2, n (quality)); }

    //-- Notes
    static void release (Voice& v) { v.amp.letGo(); v.filt.letGo(); v.mod.letGo(); }
    void drop (int note) { int k = 0; for (int i = 0; i < heldN; ++i) if (held[(size_t) i].note != note) held[(size_t) k++] = held[(size_t) i]; heldN = k; }
    void strike (int note, int root, float vel, bool legato)
    {
        ++clock; Voice* v = nullptr; const bool many = sw (poly); const int room_ = many ? juce::jlimit (2, kVoices, n (maxnotes)) : 1;
        if (! many) { v = &voice[0]; for (size_t i = 1; i < voice.size(); ++i) release (voice[i]); }
        else
        {
            for (int i = 0; i < room_; ++i) if (auto& x = voice[(size_t) i]; x.busy() && x.root == root) v = &x;
            if (v == nullptr) for (int i = 0; i < room_; ++i) if (! voice[(size_t) i].busy()) { v = &voice[(size_t) i]; break; }
            if (v == nullptr) { v = &voice[0]; for (int i = 0; i < room_; ++i) { auto& x = voice[(size_t) i]; const bool a = x.amp.stage == Env::release, b = v->amp.stage == Env::release; if (a != b ? a : a ? x.amp.v < v->amp.v : x.born < v->born) v = &x; } }      // steal the quietest fading note, else the oldest
        }
        const bool sounding = v->busy() && v->amp.stage != Env::release, first = v->note < 0;
        v->note = note; v->root = root; v->vel = vel; v->target = (float) note; v->born = clock; v->gateLeft = -1; lead = (int) (v - voice.data());
        if (first || want[glide] < .005f || many) v->semis = v->target;
        if (legato && sounding && ! many) return;          // slide there, keep everything running
        const int mode = n (phmode); v->dice = noise.next();
        if (! v->busy()) { v->clearSound(); v->texAt = 0; v->fresh = true; v->sub = 0; v->sung = false; v->phase = mode == 1 ? std::fmod (free * 60 / bpm * 440 * std::pow (2.0, (v->semis - 69) / 12), 4.0) : mode == 2 ? 2 + 2 * noise.next() : 0; }
        v->gap = mode == 2 ? 1 + noise.next() : 0; v->amp.on(); v->filt.on(); v->mod.on();
    }
    void lift (int root)
    {
        if (sw (seqon)) { if (heldN == 0) for (auto& v : voice) if (v.gateLeft < 0) release (v); return; }
        if (! sw (poly) && heldN > 0) { if (voice[0].root == root) { const auto h = held[(size_t) heldN - 1]; strike (h.note, h.note, h.vel, true); } return; }
        for (auto& v : voice) if (v.root == root) release (v);
    }
    void sequence (double at, int m)
    {
        const double len = stepQuarters[n (step)]; const long pair = (long) std::floor (at / (2 * len)); const double in = at - (double) pair * 2 * len, turn = len * (1 + .6 * p (swing) * .55);
        const int s = (int) (((pair * 2 + (in >= turn ? 1 : 0)) % kSeq + kSeq) % kSeq);
        for (auto& v : voice) if (v.gateLeft >= 0) { v.gateLeft -= m; if (v.gateLeft < 0) { release (v); v.gateLeft = -1; } }
        if (s == seqStep) return; seqStep = s; viewStep = s; if (heldN == 0) return;
        const float vel = pattern[laneVel][(size_t) s].load (std::memory_order_relaxed); if (vel < .02f) return; seqVel = vel;
        const int up = juce::roundToInt (pattern[laneNote][(size_t) s].load (std::memory_order_relaxed)), gate = std::max (kChunk, (int) (pattern[laneLen][(size_t) s].load (std::memory_order_relaxed) * len * 60 / bpm * sr));
        if (const int how = n (arp); how > 0)
        {
            // one held key after the other, over as many octaves as asked
            std::array<Held, 64> k; std::copy (held.begin(), held.begin() + heldN, k.begin()); if (how != 5) for (int i = 1; i < heldN; ++i) for (int j = i; j > 0 && k[(size_t) j].note < k[(size_t) j - 1].note; --j) std::swap (k[(size_t) j], k[(size_t) j - 1]);
            const int all = heldN * juce::jlimit (1, 4, n (arpoct)); int at_ = arpAt % all; switch (how) { case 2: at_ = all - 1 - at_; break; case 3: { const int loop = std::max (1, 2 * all - 2), q = arpAt % loop; at_ = q < all ? q : loop - q; break; } case 4: at_ = std::min (all - 1, (int) ((noise.next() * .5f + .5f) * (float) all)); break; case 6: at_ = at_ % 2 == 0 ? at_ / 2 : all - 1 - at_ / 2; break; default: break; } ++arpAt;
            const auto h = k[(size_t) (at_ % heldN)]; const int note = std::min (120, h.note + up + 12 * (at_ / heldN)); strike (note, note, h.vel * vel, false); voice[(size_t) lead].gateLeft = gate; return;
        }
        const bool many = sw (poly); for (int i = many ? 0 : heldN - 1; i < heldN && i < kVoices; ++i) { const auto h = held[(size_t) i]; strike (h.note + up, h.note, h.vel * vel, false); voice[(size_t) lead].gateLeft = gate; }
    }

    //-- Modulation
    static float lfoShape (int s, double x, float rnd) { x -= std::floor (x); switch (s) { case 0: return (float) std::sin (twoPi * x); case 1: return (float) (x < .25 ? x * 4 : x < .75 ? 2 - x * 4 : x * 4 - 4); case 2: return (float) (1 - 2 * x); case 3: return x < .5 ? 1.f : -1.f; default: return rnd; } }
    void turnLfo (Lfo& l, Id rate, Id sync, Id shape, double beatNow, int m)
    {
        const float r = p (rate); if (sw (sync)) l.at = beatNow / lfoQuarters[juce::jlimit (0, 7, juce::roundToInt (r * 7))]; else l.at += .05 * std::pow (400.0, (double) r) / sr * m;
        if (const int c = (int) std::floor (l.at); c != l.cycle) { l.cycle = c; l.random = noise.next(); } l.v = lfoShape (n (shape), l.at, l.random);
    }
    static float moved (int id, float v, float by) { const auto& d = defs()[(size_t) id]; if (d.kind == Kind::log) return juce::jlimit (d.lo, d.hi, v * std::pow (d.hi / d.lo, by)); return juce::jlimit (d.lo, d.hi, v + by * (d.hi - d.lo)); }
    float sum (int target, const Signals& s) const { float by = 0; for (int i = 0; i < slots; ++i) if (slot[(size_t) i].dst == target) by += slot[(size_t) i].amt * s[(size_t) slot[(size_t) i].src]; return by; }
    void signalsOf (const Voice& v, Signals& s) const
    {
        s[srcOff] = 0; s[srcLfo1] = lfos[0].v; s[srcLfo2] = lfos[1].v; s[srcLfo3] = lfos[2].v; s[srcFilt] = v.filt.v; s[srcAmp] = v.amp.v; s[srcMod] = v.mod.v; s[srcVel] = v.vel; s[srcKey] = juce::jlimit (-1.f, 1.f, (v.semis - 60) / 36); s[srcWheel] = wheel; s[srcTouch] = touch; s[srcRandom] = v.dice; s[srcCrown] = std::cos ((float) (twoPi * v.gap)); s[srcSeq] = seqVel; for (int i = 0; i < 4; ++i) s[(size_t) (srcMac1 + i)] = now[(size_t) (mac1 + i)];
    }

    //-- Up to 32 samples
    void chunk (float* L, float* R, int m)
    {
        const float slide = 1 - std::exp (-(float) m / (float) (sr * .012)); for (size_t i = 0; i < now.size(); ++i) now[i] += slide * (want[i] - now[i]);
        slots = 0; hit.fill (false); for (int i = 0; i < kSlots; ++i) { const int s = n (m1s + i * 3), d = n (m1d + i * 3); if (s > 0 && s < sources && d > 0 && d < kDestCount && std::fabs (now[(size_t) (m1a + i * 3)]) > .001f) { slot[(size_t) slots++] = { s, kDestIds[d], now[(size_t) (m1a + i * 3)] }; hit[(size_t) kDestIds[d]] = true; } }
        eff = now; if (slots > 0) for (int i = 1; i < kDestCount; ++i) { const int id = kDestIds[i]; if (id < count && hit[(size_t) id] && ! perVoice (id)) eff[(size_t) id] = moved (id, now[(size_t) id], sum (id, chord)); }

        const double quarter = bpm / 60 / sr, beatNow = rolling ? song : free;
        if (sw (seqon)) sequence (beatNow, m); else { if (seqStep >= 0) for (auto& v : voice) if (v.gateLeft >= 0) { release (v); v.gateLeft = -1; } seqStep = -1; viewStep = -1; }
        turnLfo (lfos[0], lrate, lsync, lshape, beatNow, m); if (slots > 0 || viewWanted) { turnLfo (lfos[1], l2rate, l2sync, l2shape, beatNow, m); turnLfo (lfos[2], l3rate, l3sync, l3shape, beatNow, m); } viewLfo = lfos[0].v; viewLfoPhase = (float) (lfos[0].at - std::floor (lfos[0].at));
        ampR = Env::rates (p (aa), p (ad), p (as), p (ar), sr); filtR = Env::rates (p (fa), p (fd), p (fs), p (fr), sr); modR = Env::rates (p (ea), p (ed), p (es), p (er), sr);

        alignas (32) float mid[2][kChunk] {}, low[kChunk] {};
        int lowest = -1, playing = 0; for (int i = 0; i < kVoices; ++i) { const auto& v = voice[(size_t) i]; if (! v.busy()) continue; ++playing; if (v.amp.stage != Env::release && (lowest < 0 || v.target < voice[(size_t) lowest].target)) lowest = i; }
        if (lowest < 0) for (int i = 0; i < kVoices; ++i) if (voice[(size_t) i].busy() && voice[(size_t) i].sub > .5f) lowest = i;
        {
            const juce::SpinLock::ScopedTryLockType tl (sampleLock); const Sample* tex = sw (texon) ? (tl.isLocked() && own != nullptr ? own.get() : &factoryTexture (n (txtype))) : nullptr;
            float tv = -1; for (int i = 0; i < kVoices; ++i) if (auto& v = voice[(size_t) i]; v.busy()) { play (v, m, i == lowest, beatNow, quarter, mid, low, tex, i == lead); if (i == lead) { viewGap = (float) (v.gap - 2 * std::floor (v.gap / 2)); if (tex != nullptr) tv = (float) v.texAt; } } viewTex = tv;
        }
        if (! voice[(size_t) lead].busy()) { signalsOf (voice[(size_t) lead], chord); } for (int i = 0; i < sources; ++i) viewSource[(size_t) i].store (chord[(size_t) i], std::memory_order_relaxed); viewNotes = playing;
        effects (mid, m, lowest >= 0 ? voice[(size_t) lowest].semis : -1.f, quarter);
        if (slots > 0) for (int i = 1; i < kDestCount; ++i) { const int id = kDestIds[i]; if (id < count && hit[(size_t) id]) { const auto& d = defs()[(size_t) id]; const float v = perVoice (id) ? moved (id, now[(size_t) id], sum (id, chord)) : eff[(size_t) id]; viewMod[(size_t) id].store (d.kind == Kind::log ? std::log (v / d.lo) / std::log (d.hi / d.lo) : (v - d.lo) / (d.hi - d.lo), std::memory_order_relaxed); } }

        const float g0 = dbGain (p (output)); float top = 0; for (int i = 0; i < m; ++i) { L[i] = guard ((mid[0][i] + low[i]) * g0); R[i] = guard ((mid[1][i] + low[i]) * g0); top = std::max (top, std::max (std::fabs (L[i]), std::fabs (R[i]))); }
        if (! sane (top)) { std::fill (L, L + m, 0.f); std::fill (R, R + m, 0.f); const auto h = held; const int hn = heldN; reset(); held = h; heldN = hn; calm = 0; top = 0; }      // a bad number must never reach the speakers or stick in a filter
        peak = std::max (top, peak * std::pow (.995f, (float) m / 16)); viewPeak = peak; if (rolling) song += quarter * m; free += quarter * m; if (playing > 0 || top > 2e-5f || (sw (seqon) && heldN > 0)) calm = 0; else calm += m;
    }
public:
    std::atomic<bool> viewWanted { false };          // the modulation page is open: keep every source moving
    /** Checks the bits: with fast maths switched on, compilers throw std::isfinite away. */
    static bool sane (float x) { juce::uint32 b; std::memcpy (&b, &x, 4); return (b & 0x7f800000u) != 0x7f800000u; }
private:
    /** Clean up to 0.8, then rounds off: a preset can never slam the DAW's meter. */
    static float guard (float x) { const float a = std::fabs (x); if (a <= .8f) return x; return std::copysign (.8f + .2f * std::tanh ((a - .8f) * 5), x); }

    /** One stack member: reads its table with a 32-bit phase, so there is no wrap to test for. */
    static void addWave (const float* t, int bits, juce::uint32 at, juce::uint32 step_, float gl, float gr, float* l, float* r, int m)
    {
        const int sh = 32 - bits; const juce::uint32 mask = (1u << sh) - 1; const float k = 1.f / (float) (1u << sh); float y[kChunk];
        for (int i = 0; i < m; ++i) { const juce::uint32 a = at + step_ * (juce::uint32) i; const auto j = a >> sh; const float f = (float) (juce::int32) (a & mask) * k; y[i] = t[j] + f * (t[j + 1] - t[j]); }
        for (int i = 0; i < m; ++i) { l[i] += y[i] * gl; r[i] += y[i] * gr; }
    }
    /** One singer: never quite on the note, vibrato that grows in, comes in when the breath is ready. */
    void sing (Voice& v, Voice::Singer& s, const float* t, int bits, double at, double by, double perSample, int m, float crowd, float loud, float pan, float x[2][kChunk])
    {
        if (--s.hold < 0) { s.hold = (int) (sr * (.25 + .2 * (1 + noise.next())) / kChunk); s.aim = noise.next() * 15; } s.cents += (float) m / (float) (sr * .16) * (s.aim - s.cents); s.turn += (float) (twoPi * s.rate / sr * m); if (s.turn > fPi) s.turn -= 2 * fPi;
        const float vibrato = std::sin (s.turn) * 17 * juce::jlimit (0.f, 1.f, (v.age - .25f) * 1.6f), scoop = -35 * std::exp (-v.age * 14) * s.late; const double bend_ = perSample * ((s.cents + vibrato + scoop) * crowd) * 5.7762e-4;      // cents to ratio
        const float want_ = v.age > s.late * crowd * .11f ? 1.f : 0.f, from = s.up; s.up += (1 - std::exp (-(float) m / (float) (sr * (.004 + .05 * crowd)))) * (want_ - s.up); const float step_ = (s.up - from) / (float) m;
        float y[kChunk] {}, none[kChunk]; addWave (t, bits, turns (at + s.at), turns (by + bend_), 1, 0, y, none_ (none), m); s.at += bend_ * m; s.at -= std::floor (s.at); const float gl = loud * std::sqrt (std::max (0.f, 1 - pan)), gr = loud * std::sqrt (std::max (0.f, 1 + pan)); for (int i = 0; i < m; ++i) { const float z = y[i] * (from + step_ * (float) i); x[0][i] += z * gl; x[1][i] += z * gr; }
    }
    static float* none_ (float* p) { std::fill (p, p + kChunk, 0.f); return p; }
    static juce::uint32 turns (double x) { return (juce::uint32) (juce::int64) ((x - std::floor (x)) * 4294967296.0); }

    template <int type> static void filterRun (Voice& v, float x[2][kChunk], int m, float bandGain)
    {
        for (int c = 0; c < 2; ++c) for (int i = 0; i < m; ++i)
        {
            float y = x[c][i];
            if constexpr (type == 0) { v.f1.run (c, y); v.f2.run (c, v.f1.low); y = v.f2.low; } else if constexpr (type == 1) y = v.ladder.run (c, y); else { v.f1.run (c, y); if constexpr (type == 2) y = v.f1.low; else if constexpr (type == 3) y = v.f1.band * bandGain; else if constexpr (type == 4) y = v.f1.high; else y = v.f1.low + v.f1.high; }
            x[c][i] = y;
        }
    }

    void play (Voice& v, int m, bool lowestVoice, double beatNow, double quarter, float mid[2][kChunk], float* low, const Sample* tex, bool leads)
    {
        Signals own_; signalsOf (v, own_); if (leads) chord = own_; auto q = [&] (int id) { return hit[(size_t) id] ? moved (id, now[(size_t) id], sum (id, own_)) : now[(size_t) id]; }; const float lfo = lfos[0].v;
        // pitch
        const float gl_ = p (glide), secs = .6f * gl_ * gl_; if (secs > .0005f) v.semis += (1 - std::exp (-(float) m / (float) (sr * secs * .4))) * (v.target - v.semis); else v.semis = v.target;
        float extra = 0; if (hit[toPitch]) { for (int i = 0; i < slots; ++i) if (slot[(size_t) i].dst == toPitch) { const float a = slot[(size_t) i].amt; extra += a * std::fabs (a) * 24 * own_[(size_t) slot[(size_t) i].src]; } }
        const double hz = 440 * std::pow (2.0, (v.semis + bend + extra + lfo * p (lpitch) * p (lpitch) * 12 - 69) / 12), dPhase = hz / sr;

        // the Crown
        const int mode = n (beatmode); double dGap; const float crownAt = hit[beat] ? p (beat) : want[beat];
        if (mode == 0) dGap = quarter / beatQuarters[beatIndex (crownAt)]; else if (mode == 1) dGap = .05 * std::pow (400.0, (double) p (beat)) / sr; else dGap = dPhase * (std::pow (2.0, p (beat) * p (beat) * 80 / 1200) - 1);
        if (mode == 0 && sw (beatlock) && rolling) v.gap = std::fmod (beatNow / beatQuarters[beatIndex (crownAt)], 2.0);
        if (--v.wanderIn < 0) { v.wanderIn = (int) (sr * .15 / kChunk); for (auto& w : v.wanderTo) w = noise.next(); } for (int i = 0; i < 2; ++i) v.wander[i] += .024f * (v.wanderTo[i] - v.wander[i]);

        // everything that bends the phases is slid across the chunk: jumping there would buzz
        const float dr_ = q (drift) * .35f, push = lfo * p (lphase) * .5f + wheel * .5f * lfo + (hit[toGap] ? sum (toGap, own_) * .5f : 0.f), offs[2] { v.wander[0] * dr_ + q (ph1), v.wander[1] * dr_ + q (ph2) };
        if (v.fresh) { v.push = push; v.offs[0] = offs[0]; v.offs[1] = offs[1]; }
        const bool throne = sw (subon); const int limit = grade() == 0 ? 3 : kStack, stack = juce::jlimit (1, limit, n (voices)); const float norm = 1.f / std::sqrt ((float) stack), mx = q (mix), level[2] { std::min (1.f, 2 * (1 - mx)) * norm, std::min (1.f, 2 * mx) * norm }, wide = q (spread);
        const float crowd = p (ensemble); if (crowd > .001f) { if (! v.sung) { v.sung = true; v.age = 0; for (auto& row : v.singer) for (auto& q_ : row) { q_ = {}; q_.at = noise.next() + 1; q_.cents = noise.next() * 14; q_.turn = noise.next() * 3; q_.rate = 5.4f + noise.next() * .8f; q_.late = .5f + .5f * noise.next(); } } v.age += (float) (m / sr); } else v.sung = false;
        alignas (32) float x[2][kChunk] {};
        for (int w = 0; w < 2; ++w)
        {
            const double byPush = (push - v.push) / m, byOffs = (offs[w] - v.offs[w]) / m; if (level[w] >= 1e-4f)
            {
                const double mult = std::ldexp (1.0, n (w == 0 ? oct1 : oct2)); auto& t = v.wave[w]; const int fam = juce::jlimit (0, Tables::families - 1, n (w == 0 ? fam1 : fam2)), mip = Tables::slotFor (fam, hz * mult, sr); const float shape = q (w == 0 ? w1 : w2);
                if (mip != t.mip || fam != t.family || throne != t.headless || std::fabs (shape - t.shape) > 2e-4f) { t.mip = mip; t.family = fam; t.headless = throne; t.shape = shape; t.bits = tables->bitsAt (fam, mip); tables->blend (t.t.data(), fam, shape, mip, throne); }
                for (int i = 0; i < stack; ++i)
                {
                    const double side_ = (w == 0 ? -1 : 1) * (i + .5), at = v.phase * mult + side_ * (v.gap + v.push) + v.offs[w] + (i == 0 ? 0 : i * .381966 + w * .17), by = dPhase * mult + side_ * (dGap + byPush) + byOffs;
                    if (crowd > .001f) { sing (v, v.singer[w][i], t.t.data(), t.bits, at, by, dPhase * mult, m, crowd, level[w], wide * (w == 0 ? -1.f : 1.f) * (i % 2 == 0 ? 1.f : -1.f) * (.3f + .7f * (float) i / (float) std::max (1, stack - 1)), x); continue; }
                    const float pan = wide * (w == 0 ? -1.f : 1.f) * (i % 2 == 0 ? 1.f : -1.f) * (.55f + .45f * (float) i / (float) kStack); addWave (t.t.data(), t.bits, turns (at), turns (by), level[w] * std::sqrt (1 - pan), level[w] * std::sqrt (1 + pan), x[0], x[1], m);
                }
            }
            v.offs[w] = offs[w];
        }
        v.push = push; if (tex != nullptr && tex->d.size() > 256) texture (v, m, x, *tex, q (txstart), q (txlevel));

        // drive, filter
        const float hzF = juce::jlimit (20.f, 20000.f, q (cutoff) * std::exp2 (q (fenv) * v.filt.v * 6 + p (fkey) * (v.semis - 36) / 12 + lfo * p (ldepth) * 4)), res = q (bite), dr = q (fdrive), g = prewarp (hzF, sr), k = 2 - 1.93f * std::pow (res, .7f); const int type = n (ftype);
        if (dr > .002f) { const float in = 1 + dr * dr * 14, back = 1 / std::pow (in, .62f); for (int c = 0; c < 2; ++c) for (int i = 0; i < m; ++i) x[c][i] = v.drive[c].run (x[c][i] * in) * back; }
        switch (type)
        {
            case 0: v.f1.warped (g, 1.848f - .9f * res); v.f2.warped (g, std::max (.06f, .765f - .7f * res)); filterRun<0> (v, x, m, 1); break; case 1: v.ladder.warped (g, res); filterRun<1> (v, x, m, 1); break;
            case 2: v.f1.warped (g, k); filterRun<2> (v, x, m, 1); break; case 3: v.f1.warped (g, k); filterRun<3> (v, x, m, .6f + k * .5f); break; case 4: v.f1.warped (g, k); filterRun<4> (v, x, m, 1); break; default: v.f1.warped (g, k); filterRun<5> (v, x, m, 1); break;
        }

        // amp, tremolo and pan; the clean sub beside it
        float gain = (.35f + .65f * v.vel) * (1 - p (lamp) * (.5f - .5f * lfo)), panTo = 0; if (hit[toAmp]) for (int i = 0; i < slots; ++i) if (slot[(size_t) i].dst == toAmp) { const int s = slot[(size_t) i].src; const float a = slot[(size_t) i].amt; float z = bipolar (s) ? .5f + .5f * own_[(size_t) s] : own_[(size_t) s]; if (a < 0) z = 1 - z; gain *= 1 - std::fabs (a) * (1 - z); } if (hit[toPan]) panTo = juce::jlimit (-1.f, 1.f, sum (toPan, own_));
        const float tl = gain * std::min (1.f, 1 - panTo), tr = gain * std::min (1.f, 1 + panTo); if (v.fresh) { v.gl = tl; v.gr = tr; } const float dl = (tl - v.gl) / (float) m, dR = (tr - v.gr) / (float) m;
        float env[kChunk]; for (int i = 0; i < m; ++i) { env[i] = v.amp.run (ampR); v.filt.run (filtR); v.mod.run (modR); } for (int i = 0; i < m; ++i) { mid[0][i] += x[0][i] * env[i] * (v.gl + dl * (float) i); mid[1][i] += x[1][i] * env[i] * (v.gr + dR * (float) i); } v.gl = tl; v.gr = tr;
        const float sl = throne ? q (sublevel) : 0.f, sg = sl * sl * .85f * (.35f + .65f * v.vel), sh = q (subshape), aim = lowestVoice ? 1.f : 0.f;
        if (sg > 0 && (lowestVoice || v.sub > 1e-4f))
        {
            const float fade = 1 - std::exp (-1 / (float) (sr * .004)), out = sg / (1 + .25f * sh); const double mult = std::ldexp (1.0, n (suboct)); const auto* s = tables->sine (12); const auto at = turns (v.phase * mult), by = turns (dPhase * mult); auto sine = [s] (juce::uint32 a) { const auto j = a >> 20; return s[j] + (float) (juce::int32) (a & 0xfffff) * (1.f / 1048576.f) * (s[j + 1] - s[j]); };
            for (int i = 0; i < m; ++i) { v.sub += fade * (aim - v.sub); const auto a = at + by * (juce::uint32) i; float y = sine (a); if (sh > .001f) y += sh * (.35f * sine (a * 2) + .22f * sine (a * 3)); low[i] += v.sub * env[i] * out * y; }
        }
        else v.sub = aim > 0 ? v.sub : 0.f;
        v.phase = std::fmod (v.phase + dPhase * m, 4.0); v.gap = std::fmod (v.gap + dGap * m, 2.0); v.fresh = false;
    }

    // read at the key's pitch, or stretched (two overlapping grains keep the speed whatever the pitch)
    void texture (Voice& v, int m, float x[2][kChunk], const Sample& tex, float startAt, float loud)
    {
        const double all = (double) tex.d.size(), from = juce::jlimit (0.f, .95f, startAt) * all, loop = std::max (std::min (all, 2048.0), std::min (all - from, (.03 + .97 * p (txloop)) * (all - from))), rate = tex.rate / sr, pit = std::pow (2.0, (v.semis - 48 + p (txpitch)) / 12);
        const float g = loud * loud * 1.6f; if (g < 1e-5f) return; const bool rev = sw (txrev); double at = v.texAt * all; const float edge = (float) (1 / (loop * .08)); const float* d = tex.d.data(); const double last = all - 2;
        auto read = [&] (double z) { while (z >= loop) z -= loop; while (z < 0) z += loop; const float e = std::min (1.f, (float) std::min (z, loop - z) * edge + .02f); if (rev) z = loop - z; z += from; const size_t j = (size_t) (z < 0 ? 0 : z > last ? last : z); return e * (d[j] + (float) (z - (double) j) * (d[j + 1] - d[j])); };
        if (sw (txstretch))
        {
            const double grain = .09 * tex.rate, df = rate / grain;
            for (int i = 0; i < m; ++i)
            {
                v.texFade += (float) df; if (v.texFade >= 1) v.texFade -= 1; const double f = v.texFade, h = f < .5 ? f + .5 : f - .5; const float tri = 1 - std::fabs (2 * (float) f - 1), w0 = tri * tri * (3 - 2 * tri), w1_ = 1 - w0; const double a = at + f * grain * (pit - 1), b = at + h * grain * (pit - 1);
                x[0][i] += g * (read (a) * w0 + read (b) * w1_); x[1][i] += g * (read (a + 3100) * w0 + read (b + 3100) * w1_); at += rate;
            }
        }
        else for (int i = 0; i < m; ++i) { x[0][i] += g * read (at); x[1][i] += g * read (at + 900); at += rate * pit; }
        v.texAt = std::fmod (at, loop) / all;
    }

    //-- Everything after the voices. The sub never comes through here.
    void effects (float x[2][kChunk], int m, float lowestNote, double quarter)
    {
        if (sw (noon)) { const float hz = juce::jlimit (40.f, 16000.f, p (nofreq) * std::exp2 (2.2f * p (nosweep) * std::cos ((float) twoPi * viewGap.load (std::memory_order_relaxed)))); notchA.set (hz, .55f, sr); notchB.set (hz * 2.1f, .5f, sr); for (int c = 0; c < 2; ++c) for (int i = 0; i < m; ++i) { notchA.run (c, x[c][i]); notchB.run (c, notchA.low + notchA.high); x[c][i] = notchB.low + notchB.high; } }

        if (const bool sat = sw (saon), dist = sw (dion); sat || dist)
        {
            const int o = grade(); if (o != osUsed) { over[o]->reset(); osUsed = o; } float* ch[2] { x[0], x[1] }; juce::dsp::AudioBlock<float> b (ch, 2, (size_t) m); auto up = over[o]->processSamplesUp (b); const size_t un = up.getNumSamples();
            const float h = p (saheat), sg = 1 + h * h * 24, sb = std::pow (sg, -.6f), sm = p (samix), dg = 1.5f * std::pow (60.f, p (digain)), db_ = .42f + .12f * (1 - p (digain)), bias = .12f * h, still = softTanh (bias); if (dist) toneF.set (500 * std::pow (32.f, p (ditone)), 1.3f, sr * (2 << o));
            for (int c = 0; c < 2; ++c) { auto* d = up.getChannelPointer ((size_t) c); if (sat) for (size_t i = 0; i < un; ++i) d[i] += sm * ((softTanh (d[i] * sg + bias) - still) * sb - d[i]); if (dist) for (size_t i = 0; i < un; ++i) { toneF.run (c, bite1[c].run (d[i] * dg) * db_); d[i] = toneF.low; } }
            over[o]->processSamplesDown (b);
        }
        else osUsed = -1;
        if (sw (cron))
        {
            const float levels = std::exp2 (2 + 10 * p (crbits)), inc = std::pow (40.f, p (crrate) - 1);
            for (int i = 0; i < m; ++i) { crushAt += inc; const bool take = crushAt >= 1; if (take) crushAt -= 1; for (int c = 0; c < 2; ++c) { if (take) crushHold[c] = std::round (x[c][i] * levels) / levels; x[c][i] = crushHold[c]; } }
        }
        if (sw (subon))      // distortion makes new low end out of beating saws: clear the Throne's floor
        {
            if (lowestNote >= 0) { const float to = juce::jlimit (30.f, 400.f, 440 * std::exp2 ((lowestNote - 69) / 12) * 1.45f); cutHz += .12f * (to - cutHz); } cutA.set (cutHz, 1.848f, sr); cutB.set (cutHz, .765f, sr);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < m; ++i) { cutA.run (c, x[c][i]); cutB.run (c, cutA.high); x[c][i] = cutB.high; }
        }
        else { cutB.set (18, 1.41f, sr); for (int c = 0; c < 2; ++c) for (int i = 0; i < m; ++i) { cutB.run (c, x[c][i]); x[c][i] = cutB.high; } }

        if (sw (phon))
        {
            phLfo += (float) (.03 * std::pow (160.0, (double) p (phrate)) / sr * m); phLfo -= std::floor (phLfo); const float dp = p (phdepth);
            for (int c = 0; c < 2; ++c) { const float s = .5f + .5f * std::sin ((float) twoPi * (phLfo + (float) c * .22f)), hz = 180 * std::pow (24.f, s * dp + (1 - dp) * .4f), t = prewarp (hz, sr), a = (t - 1) / (t + 1);
                for (int i = 0; i < m; ++i) { float y = x[c][i]; for (auto& z : ap[c]) { const float o = a * y + z; z = y - a * o; y = o; } x[c][i] = (x[c][i] + y) * .5f + (1 - dp) * .2f * x[c][i]; } }
        }
        if (sw (chon))
        {
            const float w = p (chwidth), was = chLfo; chLfo += (float) (.08 * std::pow (50.0, (double) p (chrate)) / sr) * (float) m; const size_t mask = chorus[0].size() - 1; float d0[2], dd[2];
            for (int c = 0; c < 2; ++c) { auto len = [&] (float at) { return (float) sr * (.011f + .0045f * std::sin ((float) twoPi * (at + (float) c * .25f * w))); }; d0[c] = len (was); dd[c] = (len (chLfo) - d0[c]) / (float) m; } chLfo -= std::floor (chLfo); const float cross = .5f * w, dry = 1 - .35f * w, wet = .65f * w;
            for (int i = 0; i < m; ++i)
            {
                float o[2]; for (int c = 0; c < 2; ++c) { chorus[c][chorusAt] = x[c][i]; const float z = d0[c] + dd[c] * (float) i; const int whole_ = (int) z; const float f = z - (float) whole_, a = chorus[c][(chorusAt - (size_t) whole_) & mask], b = chorus[c][(chorusAt - (size_t) whole_ - 1) & mask]; o[c] = a + f * (b - a); }
                chorusAt = (chorusAt + 1) & mask; x[0][i] = x[0][i] * dry + wet * (o[0] * (1 - cross) + o[1] * cross); x[1][i] = x[1][i] * dry + wet * (o[1] * (1 - cross) - o[0] * cross);
            }
        }
        if (sw (moon)) { morph.set (p (mofreq), .7f, sr); const float b = p (moblend) * 2, lo = std::max (0.f, 1 - b), hi = std::max (0.f, b - 1), bd = 1 - std::fabs (1 - b); for (int c = 0; c < 2; ++c) for (int i = 0; i < m; ++i) { morph.run (c, x[c][i]); x[c][i] = morph.low * lo + morph.band * bd + morph.high * hi; } }
        if (sw (eqon)) { if (std::fabs (eqSet[0] - p (eqlow)) + std::fabs (eqSet[1] - p (eqmid)) + std::fabs (eqSet[2] - p (eqhigh)) > .002f) { eqSet[0] = p (eqlow); eqSet[1] = p (eqmid); eqSet[2] = p (eqhigh); setEq (eq, eqSet[0], eqSet[1], eqSet[2], sr); } for (auto& e : eq) for (int c = 0; c < 2; ++c) for (int i = 0; i < m; ++i) x[c][i] = e.run (c, x[c][i]); }

        // delay: ping-pong. Switched off it empties its memory, then costs nothing; switching it on never plays something old
        if (const bool on = sw (deon); on || echoBlank < echo[0].size())
        {
            const size_t mask = echo[0].size() - 1; const float to = (float) juce::jlimit (32.0, (double) mask - 4, timeQuarters[n (detime)] / quarter), fb = p (defdbk) * .92f, wet = p (demix); if (echoLen < 1) echoLen = to; echoBlank = on ? 0 : echoBlank + (size_t) m;
            if (! on) for (int i = 0; i < m; ++i) { echo[0][echoAt] = echo[1][echoAt] = 0; echoAt = (echoAt + 1) & mask; }
            else for (int i = 0; i < m; ++i)
            {
                echoLen += .0006f * (to - echoLen); const size_t whole_ = (size_t) echoLen; const float f = echoLen - (float) whole_; float o[2]; for (int c = 0; c < 2; ++c) { const float a = echo[c][(echoAt - whole_) & mask], b = echo[c][(echoAt - whole_ - 1) & mask]; o[c] = a + f * (b - a); echoLp[c] += .35f * (o[c] - echoLp[c]); }
                echo[0][echoAt] = .5f * (x[0][i] + x[1][i]) + echoLp[1] * fb; echo[1][echoAt] = echoLp[0]; echoAt = (echoAt + 1) & mask; x[0][i] += o[0] * wet; x[1][i] += o[1] * wet;
            }
        }
        if (sw (reon)) { const float size = .3f + .68f * p (resize), wet = p (remix) * .55f; if (std::fabs (roomSet.roomSize - size) + std::fabs (roomSet.wetLevel - wet) > .0005f || roomSet.damping != .45f) { roomSet.roomSize = size; roomSet.damping = .45f; roomSet.wetLevel = wet; roomSet.dryLevel = .5f * (1 - .35f * p (remix)); roomSet.width = 1; room.setParameters (roomSet); } room.processStereo (x[0], x[1], m); }

        // space: a long convolution. It only ever sees whole blocks of 512, whatever the DAW sends, because its FFTs cost the same for 16 samples as for 512.
        // That makes the reverb (not the dry sound) 512 samples late, which the ear takes for the size of the room.
        if (const bool on = sw (spon); on || spaceRest > 0)
        {
            spaceRest = on ? (int) (sr * 3.5) : spaceRest - m; const float wet = on ? p (spmix) : 0.f;
            for (int i = 0; i < m; ++i)
            {
                for (int c = 0; c < 2; ++c) { spaceIn[c][spaceAt] = on ? x[c][i] : 0.f; x[c][i] = x[c][i] * (1 - .4f * wet) + spaceOut[c][spaceAt] * wet * 1.8f; }
                if (++spaceAt == kSpaceBlock) { spaceAt = 0; for (int c = 0; c < 2; ++c) std::copy (spaceIn[c], spaceIn[c] + kSpaceBlock, spaceOut[c]); float* ch[2] { spaceOut[0], spaceOut[1] }; juce::dsp::AudioBlock<float> b (ch, 2, (size_t) kSpaceBlock); space.process (juce::dsp::ProcessContextReplacing<float> (b)); }
            }
        }

        // width: everything under ~150 Hz stays in the middle
        const float wd = p (width), a = 1 - (float) std::exp (-twoPi * 150 / sr); for (int i = 0; i < m; ++i) { const float md = .5f * (x[0][i] + x[1][i]), s = .5f * (x[0][i] - x[1][i]); side += a * (s - side); const float h = s - side; sideZ += a * (h - sideZ); const float o = (h - sideZ) * wd; x[0][i] = md + o; x[1][i] = md - o; }
    }
public:
    static void setEq (Biquad* e, float lo, float md, float hi, double rate) { e[0].set (Biquad::lowShelf, 140, lo, rate); e[1].set (Biquad::peak, 750, md, rate); e[2].set (Biquad::highShelf, 4500, hi, rate); }

    //== Sounds made from scratch, so there are no sample files to install ======
    static juce::AudioBuffer<float> cachedSpace (int type, double rate)      // message thread; shared by all instances
    {
        static juce::CriticalSection gate; static std::map<std::pair<int, int>, juce::AudioBuffer<float>> made; const juce::ScopedLock l (gate); const auto key = std::make_pair (type, (int) rate); auto f = made.find (key); if (f == made.end()) f = made.emplace (key, makeSpace (type, rate)).first; return f->second;
    }
    static juce::AudioBuffer<float> makeSpace (int type, double rate)
    {
        const double secs[] { 3.2, 1.6, .55, 2.2 }; const int len = (int) (rate * secs[type]); juce::AudioBuffer<float> b (2, len); Noise nz; nz.s = 777u + (juce::uint32) type * 991u;
        for (int c = 0; c < 2; ++c)
        {
            auto* d = b.getWritePointer (c); float lp = 0, hp = 0;
            for (int i = 0; i < len; ++i)
            {
                const double t = i / rate; float x = nz.next(), env = 0, damp = .5f;
                switch (type)
                {
                    case 0: env = (float) (std::exp (-t * 2.1) * (1 - std::exp (-t * 45))); damp = .55f * (float) std::exp (-t * 1.2) + .05f; break;
                    case 1: env = (float) std::exp (-t * 4.3); damp = .85f; x += .35f * (float) std::sin (twoPi * (2100 + 900 * std::exp (-t * 6)) * t); break;
                    case 2: env = (float) std::exp (-t * 10); damp = .4f; for (double f : { 163.0, 291.0, 412.0, 688.0, 1130.0 }) x += (float) (.9 * std::sin (twoPi * f * (1 + .01 * c) * t) * std::exp (-t * 5)); break;
                    default: env = (float) (std::exp (-t * 3) * (.55 + .45 * std::cos (twoPi * t * 11) * std::exp (-t * 2))); damp = .22f; break;
                }
                lp += damp * (x - lp); hp += .008f * (lp - hp); d[i] = (lp - hp) * env;
            }
        }
        return b;
    }
private:
    static Sample bake (int type)
    {
        Sample s; s.rate = 44100; s.name = juce::StringArray::fromTokens (kTextures, "|", "")[type]; const int len = 44100 * 3; s.d.resize ((size_t) len); Noise nz; nz.s = 4242u + (juce::uint32) type * 77u; float a = 0, b = 0, drop = 0; double ph[6] {};
        for (int i = 0; i < len; ++i)
        {
            const double t = i / 44100.0; float x = 0;
            switch (type)
            {
                case 0: { const float w = nz.next(); a += .35f * (w - a); if (nz.next() > .9988f) drop = .9f; drop *= .9965f; x = a * .35f + drop * (float) std::sin (twoPi * (900 + 1400 * drop) * t) * .5f; break; }
                case 1: { ph[0] += 48.0 / 44100; ph[1] += 97.3 / 44100; const double beat8 = std::fmod (t * 6, 1.0); a += .12f * (nz.next() - a); x = (float) (.4 * std::tanh (3 * std::sin (twoPi * ph[0])) + .25 * std::tanh (4 * std::sin (twoPi * ph[1])) + a * 1.6 * std::exp (-beat8 * 7)); break; }
                case 2: { const double f[] { 130.8, 196.0, 261.6, 329.6, 392.0, 523.3 }; for (int k = 0; k < 6; ++k) { ph[k] += f[k] * (1 + .004 * std::sin (twoPi * (.31 + .13 * k) * t)) / 44100; for (int h = 1; h < 6; ++h) x += (float) (.075 / h * std::sin (twoPi * h * ph[k])) * (h == 3 || h == 4 ? 1.8f : 1.f); } a += .5f * (nz.next() - a); x += a * .05f; break; }
                case 4: { static const double v[3][2] { { 750, 160 }, { 1200, 220 }, { 2800, 500 } }; const float w = nz.next(); for (int k = 0; k < 3; ++k) { const double r = std::exp (-juce::MathConstants<double>::pi * v[k][1] / 44100), c = 2 * r * std::cos (twoPi * v[k][0] / 44100), y = w * (1 - r) * (k == 0 ? 1 : k == 1 ? .8 : .6) + c * ph[k * 2] - r * r * ph[k * 2 + 1]; ph[k * 2 + 1] = ph[k * 2]; ph[k * 2] = y; x += (float) y; } a += .3f * (w - a); x += (w - a) * .02f; break; }      // air through a mouth
                default: { a += .05f * (nz.next() - a); b += .6f * (nz.next() - b); if (nz.next() > .9993f) drop = nz.next(); drop *= .82f; x = a * .9f + (b - a) * .06f + drop * .9f; break; }
            }
            s.d[(size_t) i] = x;
        }
        float top = .001f; for (float v : s.d) top = std::max (top, std::fabs (v)); for (auto& v : s.d) v *= .7f / top; return s;
    }
};
}
