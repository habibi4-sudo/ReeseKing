// A sound in 26 numbers: level in 26 bands (dB). Two versions of the plug-in must agree on it.
#pragma once
#include "PluginProcessor.h"
inline juce::String fingerprint (KingProcessor& p)
{
    p.setRateAndBufferSizeDetails (48000, 256); p.prepareToPlay (48000, 256); juce::AudioBuffer<float> b (2, 256); juce::dsp::FFT f (13); std::vector<float> d (16384), all; std::vector<double> band (26, 0.0);
    for (int i = 0; i < 40; ++i) { juce::Thread::sleep (3); b.clear(); juce::MidiBuffer m; p.processBlock (b, m); }
    for (int i = 0; i < 750; ++i) { b.clear(); juce::MidiBuffer m; if (i == 0) for (int n : { 36, 48, 55 }) m.addEvent (juce::MidiMessage::noteOn (1, n, .8f), 0); p.processBlock (b, m); for (int j = 0; j < 256; ++j) all.push_back (b.getSample (0, j) + b.getSample (1, j)); }
    for (size_t at = 0; at + 8192 <= all.size(); at += 8192) { std::fill (d.begin(), d.end(), 0.f); for (size_t i = 0; i < 8192; ++i) d[i] = all[at + i] * (float) (.5 - .5 * std::cos (6.283185307179586 * (double) i / 8192)); f.performFrequencyOnlyForwardTransform (d.data()); for (int i = 1; i < 4096; ++i) band[(size_t) juce::jlimit (0, 25, (int) (std::log2 (i * 48000.0 / 8192 / 25) * 2.7))] += d[(size_t) i] * (double) d[(size_t) i]; }
    juce::String s; for (double x : band) s << juce::String (10 * std::log10 (x + 1e-3), 2) << " "; return s.trim();
}
