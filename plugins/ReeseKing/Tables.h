// THE REESE KING - the wave families, made once per computer process and shared by every instance.
//
//   13 families x 13 shapes x 21 bandwidths, plus the choir (see below). Each bandwidth is half an octave from the next, so a high note keeps its brightness without
//   folding back. Tables shrink with their bandwidth (a wave with 16 harmonics doesn't need 4096 points).
//   Every wave is turned so its fundamental starts like a sine; its size is kept, so it can be taken out exactly ("headless"): when the
//   Throne is on there is then no fundamental left to cancel and the clean sub is the only thing down there.
#pragma once
#include <juce_dsp/juce_dsp.h>
#include <complex>
#include <functional>
#include <vector>

namespace king
{
class Tables
{
    using Spectrum_ = std::vector<std::complex<double>>;
public:
    static constexpr int families = 14, plain = 13, choir = 13, zones = 26, steps = 8, frames = 13, mips = 21, maxSize = 4096, topHarmonic = 1024;

    static const Tables& get() { static const Tables t; return t; }

    static int harmonics (int mip) { static const std::array<int, mips> h = [] { std::array<int, mips> a {}; for (int m = 0; m < mips; ++m) a[(size_t) m] = std::max (1, (int) (topHarmonic / std::pow (2.0, m * .5))); return a; }(); return h[(size_t) mip]; }
    static int bitsOf (int mip) { int b = 10; while (b < 12 && (1 << b) < harmonics (mip) * 64) ++b; return b; }

    const float* wave (int family, int frame, int mip) const { return data.data() + start[(size_t) mip] + (size_t) (family * frames + frame) * (size_t) ((1 << bits[(size_t) mip]) + 1); }
    float fundamental (int family, int frame) const { return head[(size_t) (family * frames + frame)]; }
    const float* sine (int b) const { return sines[(size_t) (b - 8)].data(); }
    int bitsFor (int mip) const { return bits[(size_t) mip]; }

    /** The richest version whose fold-over stays above 19 kHz, where nobody hears it. */
    static int mipFor (double freq, double sampleRate)
    {
        const double room = std::max (sampleRate * .5, sampleRate - 19000.0) / std::max (1.0, freq); int m = 0; while (m < mips - 1 && (double) harmonics (m) > room) ++m; return m;
    }

    // The choir. A voice's vowel sits at fixed frequencies whatever note is sung; an ordinary wave drags it along and sounds like a chipmunk.
    // So the choir has its own waves for every minor third from C1 up, and the notes between are blended. Nothing in them lies above 10 kHz: no aliasing.
    static double zoneHz (double z) { return 32.7032 * std::pow (2.0, z * .25); }
    /** Which table a note needs: a bandwidth for ordinary waves, a position between two zones for the choir. */
    static int slotFor (int family, double freq, double sampleRate) { if (family != choir) return mipFor (freq, sampleRate); return juce::jlimit (0, (zones - 1) * steps - 1, (int) (std::log2 (std::max (1.0, freq) / 32.7032) * 4 * steps + .5)); }
    int bitsAt (int family, int slot) const { return family == choir ? 12 : bitsFor (slot); }

    /** One cycle, ready to play: two neighbouring shapes mixed, with or without the fundamental. */
    void blend (float* out, int family, float shape, int mip, bool headless) const
    {
        if (family == choir)
        {
            const float f = juce::jlimit (0.f, 1.f, shape) * (float) (frames - 1); const int a = std::min (frames - 2, (int) f), z = mip / steps; const float t = f - (float) a, u = (float) (mip % steps) / (float) steps, h = headless ? -1.f : 0.f; const float *p = sung (a, z), *q = sung (a + 1, z), *r = sung (a, z + 1), *v = sung (a + 1, z + 1), *s = sine (12); const float c0 = (1 - t) * (1 - u), c1 = t * (1 - u), c2 = (1 - t) * u, c3 = t * u, first = h * (c0 * p[maxSize + 1] + c1 * q[maxSize + 1] + c2 * r[maxSize + 1] + c3 * v[maxSize + 1]);
            for (int i = 0; i <= maxSize; ++i) out[i] = c0 * p[i] + c1 * q[i] + c2 * r[i] + c3 * v[i] + first * s[i]; return;
        }
        const float f = juce::jlimit (0.f, 1.f, shape) * (float) (frames - 1); const int a = std::min (frames - 2, (int) f), size = (1 << bits[(size_t) mip]) + 1; const float t = f - (float) a;
        const float *x = wave (family, a, mip), *y = wave (family, a + 1, mip), *s = sine (bits[(size_t) mip]); const float h = headless ? fundamental (family, a) * (1 - t) + fundamental (family, a + 1) * t : 0.f;
        for (int i = 0; i < size; ++i) out[i] = x[i] + t * (y[i] - x[i]) - h * s[i];
    }

    /** For drawing. */
    float look (int family, float shape, float phase) const
    {
        const float f = juce::jlimit (0.f, 1.f, shape) * (float) (frames - 1); const int a = std::min (frames - 2, (int) f), n = 1 << bits[5]; const float t = f - (float) a; if (family == choir) { const int i = ((int) (phase * (float) maxSize)) & (maxSize - 1); return sung (a, 8)[i] * (1 - t) + sung (a + 1, 8)[i] * t; } const int i = ((int) (phase * (float) n)) & (n - 1);
        return wave (family, a, 5)[i] * (1 - t) + wave (family, a + 1, 5)[i] * t;
    }
    size_t bytes() const { return (data.size() + voices.size()) * sizeof (float); }

private:
    std::vector<float> voices; const float* sung (int frame, int zone) const { return voices.data() + (size_t) (frame * zones + zone) * (size_t) (maxSize + 2); }      // one cycle, its first point again, and how loud its fundamental is
    /** Five vowels, OO OH AH EH EE, by where the throat resonates. Low notes are men (longer throats), high ones women. */
    static Spectrum_ singer (double x, double hz)
    {
        static const double v[5][5][2] { { { 325, 0 }, { 700, -11 }, { 2530, -26 }, { 3500, -34 }, { 4950, -50 } }, { { 450, 0 }, { 800, -7 }, { 2830, -18 }, { 3500, -26 }, { 4950, -46 } }, { { 760, 0 }, { 1150, -4 }, { 2800, -14 }, { 3500, -22 }, { 4950, -42 } }, { { 480, 0 }, { 1720, -13 }, { 2600, -17 }, { 3400, -24 }, { 4950, -44 } }, { { 300, 0 }, { 2150, -16 }, { 2850, -18 }, { 3600, -26 }, { 4950, -44 } } }; static const double width[5] { 95, 115, 150, 190, 240 };
        const double p = x * 4, size = juce::jlimit (.84, 1.16, 1 + .13 * std::log2 (hz / 230)); const int a = std::min (3, (int) p); const double t = p - a; Spectrum_ s ((size_t) topHarmonic + 1); juce::uint32 seed = 99;
        for (int n = 1; n <= topHarmonic; ++n)
        {
            seed = seed * 1664525u + 1013904223u; const double f = n * hz; if (f > 10000) break; double g = 0; for (int k = 0; k < 5; ++k) { double c = v[a][k][0] * std::pow (v[a + 1][k][0] / v[a][k][0], t) * size; if (k == 0) c = std::max (c, hz); const double d = (f - c) / (width[k] * (1 + hz / 900)); g += std::pow (10.0, (v[a][k][1] * (1 - t) + v[a + 1][k][1] * t) / 20) / (1 + d * d); }
            g += .02 / (1 + f / 700); if (n == 1) g += .16; g *= std::min (1.0, (10000 - f) / 3000); s[(size_t) n] = std::polar (.5 * g, -juce::MathConstants<double>::halfPi + (n == 1 ? 0.0 : (double) (seed >> 8) / 16777216.0 * juce::MathConstants<double>::twoPi));      // scattered phases: many throats, no buzz
        } return s;
    }
    std::vector<float> data; std::array<size_t, mips> start {}; std::array<int, mips> bits {}; std::vector<float> head; std::array<std::vector<float>, 5> sines;
    using Spectrum = std::vector<std::complex<double>>; static constexpr double pi2 = juce::MathConstants<double>::twoPi;

    static Spectrum spectrumOf (const std::function<double (double)>& f)
    {
        static juce::dsp::FFT fft (13); constexpr int n = 8192; std::vector<float> d ((size_t) n * 2, 0.f); for (int i = 0; i < n; ++i) d[(size_t) i] = (float) f ((double) i / n);
        fft.performRealOnlyForwardTransform (d.data()); Spectrum s ((size_t) topHarmonic + 1); for (int k = 1; k <= topHarmonic; ++k) s[(size_t) k] = { d[(size_t) k * 2] / n, d[(size_t) k * 2 + 1] / n }; return s;
    }
    static void align (Spectrum& s) { if (std::abs (s[1]) < 1e-7) return; const double turn = -pi2 / 4 - std::arg (s[1]); for (int n = 1; n <= topHarmonic; ++n) s[(size_t) n] *= std::polar (1.0, turn * n); }
    template <typename F> static Spectrum sines_ (F&& amp) { Spectrum s ((size_t) topHarmonic + 1); for (int n = 1; n <= topHarmonic; ++n) s[(size_t) n] = { 0.0, -.5 * amp (n) }; return s; }

    static Spectrum classic (double x)
    {
        auto corner = [] (int c, int n) -> double { const bool odd = n % 2 == 1; switch (c) { case 0: return n == 1 ? 1.0 : 0.0; case 1: return odd ? (n % 4 == 1 ? 1.0 : -1.0) * .81 / (n * n) : 0.0; case 2: return .6366 / n; case 3: return odd ? 1.1 / n : 0.0; default: return .9 * std::sin (pi2 / 2 * n * .12) / n * 1.6; } };
        const double p = x * 4; const int a = std::min (3, (int) p); const double t = p - a; return sines_ ([&] (int n) { return corner (a, n) * (1 - t) + corner (a + 1, n) * t; });
    }
    /** The Casio CZ way: read a cosine with a bent phase. x = how far it is bent. */
    static Spectrum bent (int type, double x)
    {
        auto knee = [] (double t, double k) { return t < k ? t * .5 / k : .5 + (t - k) * .5 / (1 - k); }; std::function<double (double)> f;
        switch (type)
        {
            case 1:     // sawtooth, then the resonant sweep (as in 0.1: old presets sound the same)
                if (x <= .5) { const double k = .5 - .485 * (x * 2); f = [=] (double t) { return -std::cos (pi2 * knee (t, k)); }; }
                else { const double r = 1 + (x - .5) * 2 * 9, b = std::min (1.0, (x - .5) * 6); f = [=] (double t) { const double saw = -std::cos (pi2 * knee (t, .015)), res = (1 - t) * (1 - std::cos (pi2 * t * r)) - .5 * (1 - t); return saw * (1 - b) + (saw * .35 + res) * b; }; } break;
            case 2: { const double w = .5 - .485 * x; f = [=] (double t) { const double h = std::fmod (t, .5), p = std::min (.5, h * .5 / w); return -std::cos (pi2 * (p + (t >= .5 ? .5 : 0))); }; break; }
            case 3: { const double w = 1 - .965 * x; f = [=] (double t) { return -std::cos (pi2 * std::min (1.0, t / w)); }; break; }
            case 4: { const double w = .97 - .9 * x; f = [=] (double t) { const double p = t < w ? t / w : 1 + (t - w) / (1 - w); return -std::cos (pi2 * p) * (t < w ? 1.0 : .8) + .25 * std::sin (pi2 * t); }; break; }
            case 5: { const double w = .5 - .47 * x; f = [=] (double t) { const double p = t < .5 ? t : t < .5 + w ? .5 + (t - .5) * .5 / w : 1.0; return -std::cos (pi2 * p); }; break; }
            case 6: { const double r = 1 + x * 14; f = [=] (double t) { const double w = 1 - std::fabs (2 * t - 1); return w * (1 - std::cos (pi2 * t * r)) - w; }; break; }
            default:{ const double r = 1 + x * 14; f = [=] (double t) { const double w = t < .5 ? 1.0 : 2 - 2 * t; return w * (1 - std::cos (pi2 * t * r)) - w; }; break; }
        }
        auto s = spectrumOf (f); align (s); return s;
    }
    static Spectrum make (int family, double x)
    {
        if (family == 0) return classic (x); if (family <= 7) return bent (family, x); Spectrum s;
        switch (family)
        {
            case 8:     // vowels at 55 Hz: OO - OH - AH - EH - EE
            {
                static const double v[5][3] { { 320, 800, 2250 }, { 460, 900, 2450 }, { 720, 1150, 2500 }, { 540, 1850, 2500 }, { 280, 2250, 3000 } }; const double p = x * 4; const int a = std::min (3, (int) p); const double t = p - a;
                return sines_ ([&] (int n) { const double hz = n * 55.0; double g = .035 + (n == 1 ? .5 : 0); static const double lv[3] { 1, .6, .35 }, bw[3] { 90, 120, 190 }; for (int k = 0; k < 3; ++k) { const double c = v[a][k] * std::pow (v[a + 1][k] / v[a][k], t), d = (hz - c) / bw[k]; g += lv[k] / (1 + d * d); } return g / std::sqrt ((double) n) * (hz > 5000 ? 5000 / hz : 1); });
            }
            case 9:     // drawbars pulled out one after the other
            {
                static const int bar[9] { 1, 2, 3, 4, 6, 8, 10, 12, 16 }; return sines_ ([&] (int n) { for (int k = 0; k < 9; ++k) if (bar[k] == n) return k == 0 ? 1.0 : juce::jlimit (0.0, 1.0, x * 10 - k + 1) * (k % 3 == 1 ? .8 : .55); return 0.0; });
            }
            case 10: { const double i1 = std::min (1.0, x * 2) * 3.2, i2 = std::max (0.0, x * 2 - 1) * 2.4; s = spectrumOf ([=] (double t) { return std::sin (pi2 * t + i1 * std::sin (pi2 * t) + i2 * std::sin (pi2 * 3 * t)); }); break; }
            case 11: { const double g = 1 + x * 8.5; s = spectrumOf ([=] (double t) { const double q = std::sin (pi2 * t); return std::sin (g * q + .25 * x) - std::sin (.25 * x) + .15 * q; }); break; }
            default: { const double r = 1 + x * 6; s = spectrumOf ([=] (double t) { const double q = t * r; const double saw = 1 - 2 * (q - std::floor (q)); return saw * std::min (1.0, (1 - t) * 12) + .3 * std::sin (pi2 * t); }); break; }
        }
        align (s); return s;
    }

    Tables()
    {
        size_t total = 0; for (int m = 0; m < mips; ++m) { bits[(size_t) m] = bitsOf (m); start[(size_t) m] = total; total += (size_t) (plain * frames) * (size_t) ((1 << bits[(size_t) m]) + 1); } data.assign (total, 0.f); head.assign ((size_t) (families * frames), 0.f);
        for (int b = 8; b <= 12; ++b) { auto& s = sines[(size_t) (b - 8)]; s.resize ((size_t) (1 << b) + 1); for (size_t i = 0; i < s.size(); ++i) s[i] = (float) std::sin (pi2 * (double) i / (1 << b)); }
        std::array<std::unique_ptr<juce::dsp::FFT>, 5> fft; for (int b = 8; b <= 12; ++b) fft[(size_t) (b - 8)] = std::make_unique<juce::dsp::FFT> (b); std::vector<float> d ((size_t) maxSize * 2);
        for (int fam = 0; fam < plain; ++fam) for (int f = 0; f < frames; ++f)
        {
            const auto s = make (fam, (double) f / (frames - 1)); double power = 0; for (int n = 1; n <= topHarmonic; ++n) power += 2 * std::norm (s[(size_t) n]); const double level = .42 / std::sqrt (std::max (1e-12, power)); head[(size_t) (fam * frames + f)] = (float) (-2 * s[1].imag() * level);
            for (int m = 0; m < mips; ++m)
            {
                const int b = bits[(size_t) m], size = 1 << b, top = std::min (harmonics (m), size / 2 - 1); std::fill (d.begin(), d.begin() + size * 2, 0.f);
                for (int n = 1; n <= top; ++n) { const auto c = s[(size_t) n] * (level * size); d[(size_t) n * 2] = (float) c.real(); d[(size_t) n * 2 + 1] = (float) c.imag(); d[(size_t) (size - n) * 2] = (float) c.real(); d[(size_t) (size - n) * 2 + 1] = (float) -c.imag(); }
                fft[(size_t) (b - 8)]->performRealOnlyInverseTransform (d.data()); auto* out = data.data() + start[(size_t) m] + (size_t) (fam * frames + f) * (size_t) (size + 1); std::copy (d.begin(), d.begin() + size, out); out[size] = out[0];
            }
        }
        voices.assign ((size_t) (frames * zones) * (size_t) (maxSize + 2), 0.f); for (int f = 0; f < frames; ++f) for (int z = 0; z < zones; ++z)
        {
            const auto s = singer ((double) f / (frames - 1), zoneHz (z)); double power = 0; for (auto& c : s) power += 2 * std::norm (c); const double level = .34 / std::sqrt (power); std::fill (d.begin(), d.end(), 0.f);
            for (int n = 1; n <= topHarmonic; ++n) { const auto c = s[(size_t) n] * (level * maxSize); d[(size_t) n * 2] = (float) c.real(); d[(size_t) n * 2 + 1] = (float) c.imag(); d[(size_t) (maxSize - n) * 2] = (float) c.real(); d[(size_t) (maxSize - n) * 2 + 1] = (float) -c.imag(); }
            fft[4]->performRealOnlyInverseTransform (d.data()); auto* out = voices.data() + (size_t) (f * zones + z) * (size_t) (maxSize + 2); std::copy (d.begin(), d.begin() + maxSize, out); out[maxSize] = out[0]; out[maxSize + 1] = (float) (-2 * s[1].imag() * level);
        }
    }
};
}
