// The Reese King, tested without a DAW.   king_test <out folder> [--levels] [--shots]
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "PresetGains.h"
#include "BankMaker.h"
#include "HostTest.h"
#include "Expansions.h"
#include <BinaryData.h>
#include <iostream>
#include <juce_cryptography/juce_cryptography.h>
using namespace king; using Buf = juce::AudioBuffer<float>;
static int failures = 0;
static void check (bool ok, const juce::String& what) { std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl; if (! ok) ++failures; }
static constexpr double SR = 48000;

struct Host : juce::AudioPlayHead { double bpm = 120, ppq = 0; bool on = false; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (on); return p; } };
struct Ev { double at; int note; bool on; };

static Buf play (KingProcessor& p, const std::vector<Ev>& ev, double secs, Host* h = nullptr, double from = 0, int block = 256)
{
    p.setPlayHead (h); p.setRateAndBufferSizeDetails (SR, block); p.prepareToPlay (SR, block); const int n = (int) (secs * SR); Buf out (2, n); out.clear();
    for (int at = 0; at < n; at += block)
    {
        const int m = std::min (block, n - at); juce::MidiBuffer mb; for (auto& e : ev) { const int s = (int) (e.at * SR); if (s >= at && s < at + m) mb.addEvent (e.on ? juce::MidiMessage::noteOn (1, e.note, .8f) : juce::MidiMessage::noteOff (1, e.note), s - at); }
        if (h != nullptr) h->ppq = from + at / SR * h->bpm / 60; float* ch[2] { out.getWritePointer (0, at), out.getWritePointer (1, at) }; Buf b (ch, 2, m); p.processBlock (b, mb);
    }
    p.setPlayHead (nullptr); return out;
}
static void wav (const juce::File& f, const Buf& b) { f.deleteFile(); if (auto s = f.createOutputStream()) { std::unique_ptr<juce::OutputStream> o (std::move (s)); juce::WavAudioFormat w; if (auto wr = w.createWriterFor (o, juce::AudioFormatWriterOptions().withSampleRate (SR).withNumChannels (2).withBitsPerSample (24))) wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); } }
/** Level of one frequency over time (Hann window), in dB. */
static std::vector<double> track (const Buf& b, double hz, double win, double hop, double from) { std::vector<double> v; const int w = (int) (win * SR); for (int s = (int) (from * SR); s + w < b.getNumSamples(); s += (int) (hop * SR)) { std::complex<double> a; for (int i = 0; i < w; ++i) a += std::polar ((double) (b.getSample (0, s + i) + b.getSample (1, s + i)) * .5 * (.5 - .5 * std::cos (twoPi * i / w)), -twoPi * hz * i / SR); v.push_back (20 * std::log10 (std::abs (a) * 4 / w + 1e-9)); } return v; }
static double swingOf (const std::vector<double>& v) { const auto m = std::minmax_element (v.begin(), v.end()); return *m.second - *m.first; }
static double hzOf (int n) { return 440 * std::pow (2.0, (n - 69) / 12.0); }
static double rms (const Buf& b) { double s = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) s += b.getSample (c, i) * (double) b.getSample (c, i); return std::sqrt (s / (2.0 * b.getNumSamples())); }
/** Speed of the beating: strongest slow rhythm in the level of the second harmonic. */
static double beatOf (const Buf& b, int note) { auto v = track (b, 2 * hzOf (note), .12, .01, .3); for (auto& x : v) x = std::pow (10, x / 20); double mean = 0; for (double x : v) mean += x; mean /= (double) v.size(); double best = 0, at = 0; for (double f = .3; f < 9; f += .01) { std::complex<double> a; for (size_t i = 0; i < v.size(); ++i) a += std::polar ((v[i] - mean) * (.5 - .5 * std::cos (twoPi * (double) i / (double) v.size())), -twoPi * f * (double) i * .01); if (std::abs (a) > best) { best = std::abs (a); at = f; } } return at; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; juce::StringArray args (argv + 1, argc - 1); const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (args.isEmpty() ? "test-out" : args[0]); out.createDirectory();
    KingProcessor p; auto plain = [&p] { p.applyFactory (4); };      // Plain Two Saws

    if (args.contains ("--levels"))
    {
        juce::String s ("// Written by tests/king_test.cpp --levels: dB added to each factory preset so they are equally loud.\n#pragma once\nstatic const float kPresetGain[] { ");
        for (int i = 0; i < handMadePresets(); ++i) { p.applyFactory (i); const bool poly_ = p.value (poly) > .5f; std::vector<Ev> e { { 0, poly_ ? 48 : 31, true } }; if (poly_) { e.push_back ({ 0, 55, true }); e.push_back ({ 0, 63, true }); } const auto b = play (p, e, 4); double top = 0; for (int at = 0; at + 19200 <= b.getNumSamples(); at += 4800) { Buf w (2, 19200); for (int c = 0; c < 2; ++c) w.copyFrom (c, 0, b, c, at, 19200); top = std::max (top, rms (w)); } const double had = i < (int) std::size (kPresetGain) ? (double) kPresetGain[i] : 0.0; s << juce::String (juce::jlimit (-14.0, 11.0, had + (poly_ ? -18.0 : -14.5) - 20 * std::log10 (top + 1e-6)), 1) << "f, "; }
        std::cout << s.trimCharactersAtEnd (", ") << " };" << std::endl; return 0;
    }

    if (const int b = args.indexOf ("--bank"); b >= 0) return bank::run (p, args[b + 1].getIntValue(), args[b + 2].getIntValue());

    if (const int b = args.indexOf ("--make"); b >= 0) return bank::run (p, 0, 1, args[b + 1]);
    if (const int b = args.indexOf ("--remake"); b >= 0) return bank::remake (p, args[b + 1]);
    if (const int b = args.indexOf ("--audit"); b >= 0) return bank::audit (p, juce::File::getCurrentWorkingDirectory().getChildFile (args[b + 1]));
    if (const int b = args.indexOf ("--demo"); b >= 0) return bank::demo (p, juce::File::getCurrentWorkingDirectory().getChildFile (args[b + 1]), juce::File::getCurrentWorkingDirectory().getChildFile (args[b + 2]), std::max (1, args[b + 3].getIntValue()), args[b + 4]);
    if (const int b = args.indexOf ("--expansion"); b >= 0) return bank::expansion (p, args[b + 1].getIntValue(), out, args[b + 2].getIntValue());
    if (const int b = args.indexOf ("--regrade"); b >= 0) return bank::regrade (p, args[b + 1].getIntValue(), args[b + 2].getIntValue());

    if (args.contains ("--cpu"))      // worst case for every preset: eight long notes (or fast mono notes), the way FL Studio cuts blocks
    {
        std::vector<std::pair<double, int>> cost; const int stepBy = std::max (1, args[args.indexOf ("--cpu") + 1].getIntValue()), blk = std::max (32, args[args.indexOf ("--cpu") + 2].getIntValue());
        for (int i = 0; i < (int) factoryPresets().size(); i += stepBy) { p.applyFactory (i); const bool many = p.value (poly) > .5f; std::vector<Ev> e; if (many) for (int k = 0; k < 16; ++k) e.push_back ({ k * .05, 40 + (k * 5) % 37, true }); else for (int k = 0; k < 8; ++k) { e.push_back ({ k * .12, 31 + k % 5, true }); e.push_back ({ k * .12 + .1, 31 + k % 5, false }); } play (p, e, .3, nullptr, 0, blk); juce::Thread::sleep (p.value (spon) > .5f ? 40 : 0); const auto t = juce::Time::getMillisecondCounterHiRes(); play (p, e, 1.5, nullptr, 0, blk); cost.push_back ({ (juce::Time::getMillisecondCounterHiRes() - t) / 15, i }); }
        std::sort (cost.rbegin(), cost.rend()); double sum = 0; for (auto& c : cost) sum += c.first; std::cout << cost.size() << " presets, average " << juce::String (sum / (double) cost.size(), 1) << "%, median " << juce::String (cost[cost.size() / 2].first, 1) << "%, worst " << juce::String (cost[0].first, 1) << "%  over 20%: " << std::count_if (cost.begin(), cost.end(), [] (auto& c) { return c.first > 20; }) << std::endl;
        std::map<juce::String, std::pair<double, int>> fam; for (auto& c : cost) { auto& f = fam[factoryPresets()[(size_t) c.second].family + "/" + factoryPresets()[(size_t) c.second].bank]; f.first += c.first; ++f.second; } for (auto& f : fam) std::cout << "   " << f.first << ": " << juce::String (f.second.first / f.second.second, 1) << "%" << std::endl;
        for (size_t k = 0; k < 12 && k < cost.size(); ++k) { p.applyFactory (cost[k].second); juce::String w; for (auto id : { texon, spon, reon, chon, phon, deon, dion, cron, noon, moon, eqon }) if (p.value (id) > .5f) w << defs()[(size_t) id].id << " "; std::cout << "   " << juce::String (cost[k].first, 1) << "%  " << p.presetName << "  voices " << p.value (voices) << "  " << w << std::endl; } return 0;
    }

    std::cout << "THE REESE KING " << FX_VERSION << std::endl;
    if (const int b = args.indexOf ("--torture"); b >= 0) { torture::all (check, std::max (2.0, args[b + 1].getDoubleValue())); std::cout << (failures == 0 ? "ALL GOOD" : juce::String (failures) + " FAILED") << std::endl; return failures; }
    if (! args.contains ("--shots"))
    {
    // 1. One wobble speed on every key
    {
        plain(); p.set (beatmode, 1); p.set (beat, std::log (2.f / .05f) / std::log (400.f)); juce::String s; double lo = 99, hi = 0; for (int n : { 24, 31, 36, 43, 48, 60 }) { const double f = beatOf (play (p, { { 0, n, true } }, 8), n) / 2; lo = std::min (lo, f); hi = std::max (hi, f); s << juce::String (f, 2) << " "; } check (hi - lo < .06 && std::abs (lo - 2) < .1, "Crown at 2 Hz, notes C1 to C4 beat at: " + s + "Hz");
        p.set (beatmode, 2); p.set (beat, .7f); s.clear(); for (int n : { 24, 36, 48 }) s << juce::String (beatOf (play (p, { { 0, n, true } }, 8), n) / 2, 2) << " "; std::cout << "        (classic detune, same notes C1 C2 C3: " << s << "Hz)" << std::endl;
    }
    // 2. The sub never drops out
    {
        for (int preset : { 4, 0, 9 }) { p.applyFactory (preset); p.set (output, -12); p.set (beatmode, 1); p.set (beat, .5f); p.set (width, 1); const auto on = swingOf (track (play (p, { { 0, 31, true } }, 8), hzOf (31), .25, .05, .6)); p.set (subon, 0); const auto off = swingOf (track (play (p, { { 0, 31, true } }, 8), hzOf (31), .25, .05, .6)); check (on < 1.0, factoryPresets()[(size_t) preset].name + ": fundamental moves " + juce::String (on, 2) + " dB with the Throne, " + juce::String (off, 1) + " dB without"); }
    }
    // 3. Bounces are identical; the song position decides the phase
    {
        p.applyFactory (0); p.set (beatlock, 1); Host h; h.on = true; const auto a = play (p, { { .1, 31, true }, { 1.5, 31, false } }, 2, &h, 16), b = play (p, { { .1, 31, true }, { 1.5, 31, false } }, 2, &h, 16); float d = 0; for (int i = 0; i < a.getNumSamples(); ++i) d = std::max (d, std::fabs (a.getSample (0, i) - b.getSample (0, i))); check (d < 1e-4f, "Two bounces of the same bar differ by " + juce::String (juce::Decibels::gainToDecibels (d, -200.f), 1) + " dB");
    }
    // 4. Aliasing: a high note with full drive; everything that isn't a harmonic is dirt
    for (int driven : { 0, 1 })
    {
        plain(); p.set (subon, 0); p.set (beatmode, 1); p.set (beat, 0); p.set (mix, 0); p.set (cutoff, 20000); p.set (output, -12); if (driven) { p.set (dion, 1); p.set (digain, 1); p.set (ditone, 1); }
        const int note = 72; p.param (beat)->setValueNotifyingHost (0); const auto b = play (p, { { 0, note, true } }, 3); juce::dsp::FFT f (16); std::vector<float> d (131072, 0.f); for (int i = 0; i < 65536; ++i) { const double w = i / 65536.0 * twoPi; d[(size_t) i] = b.getSample (0, 48000 + i) * (float) (.35875 - .48829 * std::cos (w) + .14128 * std::cos (2 * w) - .01168 * std::cos (3 * w)); } f.performFrequencyOnlyForwardTransform (d.data());
        double good = 0, bad = 0; for (int i = 40; i < 65536 * 16 / 48; ++i) { const double hz = i * SR / 65536, k = hz / hzOf (note); const double off = std::abs (k - std::round (k)) * hzOf (note); (off < 12 ? good : bad) += d[(size_t) i] * (double) d[(size_t) i]; } const double r = 10 * std::log10 (bad / good); check (r < (driven ? -40 : -55), juce::String (driven ? "Full distortion" : "Clean saw") + ", C5: aliasing " + juce::String (r, 1) + " dB below the note (under 16 kHz)");
    }
    // 5. Every preset: speaks, no clipping, no bad numbers, stops
    {
        int bad = 0; for (int i = 0; i < handMadePresets(); ++i) { p.applyFactory (i); const auto b = play (p, { { .05, 31, true }, { .4, 38, true }, { .7, 38, false }, { 1.5, 31, false } }, 14); bool nan = false; for (int j = 0; j < b.getNumSamples(); ++j) nan |= ! std::isfinite (b.getSample (0, j)); const float top = b.getMagnitude (0, b.getNumSamples()), tail = b.getMagnitude (b.getNumSamples() - 4800, 4800); const float dc = [&] { double s = 0; for (int j = 0; j < 72000; ++j) s += b.getSample (0, j); return (float) std::fabs (s / 72000); }(); if (nan || top < .05f || top > 1.f || tail > .01f || dc > .01f) { ++bad; std::cout << "        " << factoryPresets()[(size_t) i].name << ": peak " << top << " tail " << tail << " dc " << dc << (nan ? " NaN" : "") << std::endl; } } check (bad == 0, juce::String (handMadePresets()) + " hand-made presets speak, stay under 0 dBFS, have no DC and fall silent");
    }
    // 6. Every knob does something
    {
        juce::String dead; for (int i = 0; i < count; ++i)
        {
            const auto& d = defs()[(size_t) i]; const juce::String id (d.id); if (i == beatlock || i == output || i == maxnotes) continue; plain(); p.set (cutoff, 1200); p.set (saon, 1); for (auto o : { texon, seqon }) p.set (o, 0); const char* const mods[] { "ph", "ch", "di", "cr", "no", "mo", "de", "re", "sp" }; for (auto* m : mods) if (id.startsWith (m) && id.length() > 3) p.set ((Id) find ((juce::String (m) + "on").toRawUTF8()), 1); if (id.startsWith ("tx")) p.set (texon, 1); if (id == "txrev" || id == "txpitch") p.set (txtype, 1); if (id.startsWith ("eq") && i != eqon) p.set (eqon, 1); if (i == eqon) p.set (eqlow, 8); if (i == ad) p.set (as, .3f); p.engine.pattern[laneVel][1] = .8f; if (i == step || i == swing) p.set (seqon, 1); if (i == lrate || i == lshape || i == lsync) p.set (ldepth, .6f); if (i == lsync) p.set (lrate, .3f); if (id[0] == 'f' && id.length() == 2) p.set (fenv, .6f);
            if (i == ph1 || i == ph2) { plain(); const auto a = play (p, { { 0, 31, true } }, 1); p.set ((Id) i, .4f); const auto b = play (p, { { 0, 31, true } }, 1); double diff = 0; for (int j = 0; j < a.getNumSamples(); ++j) diff += std::fabs (a.getSample (0, j) - b.getSample (0, j)); if (diff / a.getNumSamples() < 1e-4) dead << id << " "; continue; }
            if (i == arp || i == arpoct) { p.set (seqon, 1); if (i == arpoct) p.set (arp, 1); for (int j = 0; j < 16; ++j) p.engine.pattern[laneVel][(size_t) j] = .8f; }
            if (i == quality) { p.set (dion, 1); p.set (digain, 1); } p.set (cutoff, 1200); const int sl = i >= m1s && i <= m12a ? (i - m1s) / 3 : 0; auto slot_ = [&] (float s, float d, float a) { p.set ((Id) (m1s + sl * 3), s); p.set ((Id) (m1d + sl * 3), d); p.set ((Id) (m1a + sl * 3), a); }; if (id.startsWith ("l2")) slot_ (srcLfo2, 12, .5f); if (id.startsWith ("l3")) slot_ (srcLfo3, 12, .5f); if (id[0] == 'e' && id.length() == 2) slot_ (srcMod, 12, .5f); if (id.startsWith ("mac")) slot_ ((float) (srcMac1 + i - mac1), 12, .5f); if (i == es || i == er) p.set (es, .3f); if (i >= m1s && i <= m12a) { p.set (mac4, 1); slot_ (srcMac4, 12, .7f); if ((i - m1s) % 3 == 0) p.set ((Id) i, 0); if ((i - m1s) % 3 == 1) p.set ((Id) i, 0); }
            const std::vector<Ev> e { { 0, 31, true }, { .5, 38, true }, { .9, 38, false }, { 1.4, 31, false } }; const auto a = play (p, e, 2); const auto r = p.param ((Id) i); const float was = r->getValue(); p.set ((Id) i, r->convertFrom0to1 (was > .5f ? 0.f : 1.f)); const auto b = play (p, e, 2); double diff = 0; for (int j = 0; j < a.getNumSamples(); ++j) diff += std::fabs (a.getSample (0, j) - b.getSample (0, j)) + std::fabs (a.getSample (1, j) - b.getSample (1, j)); if (diff / a.getNumSamples() < 1e-4) dead << id << " ";
        }
        check (dead.isEmpty(), "Every control changes the sound" + (dead.isEmpty() ? juce::String() : ", except: " + dead));
    }
    // 7. Save and recall
    {
        p.applyFactory (12); p.set (cutoff, 1234); p.engine.pattern[laneNote][3] = 7; juce::MemoryBlock m; p.getStateInformation (m); KingProcessor q; q.setStateInformation (m.getData(), (int) m.getSize()); bool same = q.presetName == p.presetName && q.engine.pattern[laneNote][3].load() == 7.f; for (int i = 0; i < count; ++i) same &= std::fabs (p.param ((Id) i)->getValue() - q.param ((Id) i)->getValue()) < 1e-4f; check (same, "Project save and recall");
    }
    // 8. Licensing: the trial ends in silence, a license brings it back
    { p.applyFactory (4); p.license.setStateForTesting (ocr::LicenseClient::State::TrialExpired); auto b = play (p, { { 0, 31, true } }, 3); check (b.getMagnitude (96000, 40000) < 1e-6f, "Trial over: fades to silence"); p.license.setStateForTesting (ocr::LicenseClient::State::Licensed); b = play (p, { { 0, 31, true } }, 3); check (b.getMagnitude (96000, 40000) > .05f, "Licensed: plays"); p.license.refresh(); }
    // 8b. Activation against a pretend server, with a key pair made for this test
    {
        juce::RSAKey pub, priv; juce::RSAKey::createKeyPair (pub, priv, 1024); const auto part = [] (const juce::RSAKey& k_, int i) { return juce::StringArray::fromTokens (k_.toString(), ",", "")[i]; };
        auto sign = [&] (const juce::String& json, bool forged) { auto b64 = [] (const void* d, size_t n_) { return juce::Base64::toBase64 (d, n_).replace ("+", "-").replace ("/", "_").removeCharacters ("="); }; const auto body = b64 (json.toRawUTF8(), json.getNumBytesAsUTF8()); const auto hash = juce::SHA256 (body.toRawUTF8(), body.getNumBytesAsUTF8()).getRawData(); juce::BigInteger n_, d; n_.parseString (part (priv, 1), 16); d.parseString (part (priv, 0), 16); const size_t k_ = (size_t) (n_.getHighestBit() + 8) / 8; static const juce::uint8 info[] { 0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0x04, 0x20 };
            juce::String em ("0001"); while ((size_t) em.length() < 2 * (k_ - 52)) em << "ff"; em << "00" << juce::String::toHexString (info, 19, 0) << juce::String::toHexString (hash.getData(), (int) hash.getSize(), 0); juce::BigInteger m; m.parseString (em, 16); m.exponentModulo (d, n_); if (forged) m = m + juce::BigInteger (1); auto le = m.toMemoryBlock(); juce::MemoryBlock be (k_, true); for (size_t i = 0; i < k_ && i < le.getSize(); ++i) be[k_ - 1 - i] = le[i]; return body + "." + b64 (be.getData(), be.getSize()); };
        auto tryIt = [&] (const juce::String& machine, bool forged, int status, ocr::LicenseClient::State& after) { const auto dir = juce::File::createTempFile ("lic"); ocr::LicenseConfig c; c.productId = "reeseking"; c.useBuiltInServerConfig = false; c.activateUrl = "https://test"; c.modulusHex = part (pub, 1); c.exponentHex = part (pub, 0); c.folder = dir.getChildFile ("a"); c.sharedFolder = dir.getChildFile ("b"); c.backupFolder = dir.getChildFile ("c"); juce::String error; { ocr::LicenseClient l (c); l.setTransport ([&] (const juce::String&, const juce::String&) { return ocr::HttpResult { status, "{\"ok\":true,\"token\":\"" + sign ("{\"v\":2,\"product\":\"*\",\"key\":\"OCRA-TEST-TEST-TEST\",\"machine\":\"" + machine + "\",\"name\":\"Tester\"}", forged) + "\"}" }; }); error = l.activate ("ocra-test-test-test").error; } ocr::LicenseClient again (c); after = again.getState(); dir.deleteRecursively(); return error; };
        using S = ocr::LicenseClient::State; S a; const auto me = ocr::LicenseClient::machineId(); juce::String e = tryIt (me, false, 200, a); check (e.isEmpty() && a == S::Licensed, "Right key: activates, and stays licensed after a restart"); e = tryIt ("somebody-else", false, 200, a); check (e == "bad_token" && a == S::Trial, "Activation made for another computer: refused"); e = tryIt (me, true, 200, a); check (e == "bad_token" && a == S::Trial, "Forged token: refused"); e = tryIt (me, false, 0, a); check (e == "offline" && a == S::Trial, "No internet: says so, trial goes on");
    }
    // 8c. The library
    {
        const auto& all = factoryPresets(); std::map<juce::String, int> fam; std::set<juce::String> names; for (auto& q : all) { ++fam[q.family]; names.insert (q.name); } juce::String s; for (auto& f : fam) s << f.first << " " << f.second << "  "; check ((int) all.size() == 4500 + handMadePresets() && names.size() == all.size(), "Library: " + s + "every name different");
        int bad = 0; float lo = 99, hi = -99; juce::Random r (5); for (int t = 0; t < 120; ++t) { const int i = handMadePresets() + r.nextInt (4500); p.applyFactory (i); const bool many = p.value (poly) > .5f, low_ = all[(size_t) i].family == "Reese Bass"; std::vector<Ev> ev { { 0, low_ ? 31 : 48, true }, { 1.2, low_ ? 31 : 48, false } }; if (many) for (int n : { 55, 60, 63 }) { ev.push_back ({ 0, n, true }); ev.push_back ({ 1.2, n, false }); } const auto b = play (p, ev, 20); const float top = b.getMagnitude (0, 96000), tail = b.getMagnitude (b.getNumSamples() - 4800, 4800), db = juce::Decibels::gainToDecibels (top); lo = std::min (lo, db); hi = std::max (hi, db); if (top < .03f || top > 1 || tail > .01f || ! std::isfinite (top)) { ++bad; std::cout << "        " << all[(size_t) i].name << ": peak " << top << " tail " << tail << std::endl; } } check (bad == 0, "120 library sounds picked at random play and stop (peaks " + juce::String (lo, 1) + " to " + juce::String (hi, 1) + " dBFS)");
    }
    // 9. Hosts, old projects, damage, threads, speed
    torture::all (check, 6);
    // 10. Listen
    const std::vector<Ev> riff { { 0, 29, true }, { 1.9, 29, false }, { 2, 29, true }, { 2.9, 32, true }, { 3.0, 29, false }, { 3.6, 32, false }, { 3.62, 27, true }, { 4.0, 27, false }, { 4.0, 29, true }, { 7.4, 29, false } }; juce::Random pick (77); int n = 0; const std::vector<Ev> chords { { 0, 48, true }, { 0, 55, true }, { 0, 60, true }, { 0, 63, true }, { 2.6, 48, false }, { 2.6, 55, false }, { 2.6, 60, false }, { 2.6, 63, false }, { 2.7, 44, true }, { 2.7, 56, true }, { 2.7, 60, true }, { 2.7, 63, true }, { 5, 44, false }, { 5, 56, false }, { 5, 60, false }, { 5, 63, false } }; const std::vector<Ev> tune { { 0, 60, true }, { .4, 60, false }, { .5, 63, true }, { .9, 63, false }, { 1, 67, true }, { 1.4, 67, false }, { 1.5, 70, true }, { 2.4, 70, false }, { 2.5, 67, true }, { 2.9, 67, false }, { 3, 63, true }, { 4.4, 63, false } };
    for (auto* want : { "Dark", "Neuro", "808", "Garage", "Deep", "Airy", "Cinematic", "Synth", "Lead", "Pluck", "Sequence" }) { std::vector<int> c; for (int i = handMadePresets(); i < (int) factoryPresets().size(); ++i) if (factoryPresets()[(size_t) i].bank == want) c.push_back (i); if (c.empty()) continue; const int i = c[(size_t) pick.nextInt ((int) c.size())]; p.applyFactory (i); const auto& f = factoryPresets()[(size_t) i].family; std::cout << "        demo: " << want << " / " << p.presetName << std::endl; wav (out.getChildFile ("demo" + juce::String (n++) + ".wav"), f == "Reese Bass" ? play (p, { { 0, 29, true }, { 1.4, 29, false }, { 1.5, 32, true }, { 2, 32, false }, { 2, 27, true }, { 2.5, 27, false }, { 2.5, 29, true }, { 4.6, 29, false } }, 5) : f == "Reese Pads" ? play (p, chords, 7) : play (p, tune, 5.5)); }
    }
    // Every skin has all its artwork, in the right size
    {
        juce::String bad; for (auto& s : skins()) for (auto* part : { "_panel_jpg", "_crown_jpg", "_vcap_png", "_hcap_png", "_thumb_jpg" }) { int n = 0; const auto id = juce::String (s.name).toLowerCase() + part; const auto* d = BinaryData::getNamedResource (id.toRawUTF8(), n); const auto im = d != nullptr ? juce::ImageFileFormat::loadFrom (d, (size_t) n) : juce::Image(); if (im.isNull() || (juce::String (part) == "_panel_jpg" && (im.getWidth() != 1600 || im.getHeight() != 1920)) || (juce::String (part) == "_crown_jpg" && im.getWidth() != 8 * 417)) bad << id << " "; } check (bad.isEmpty(), juce::String (skins().size()) + " skins, all artwork present" + (bad.isEmpty() ? "" : ", except " + bad));
    }
    // Pictures of the real window
    for (auto& s : skins())
    {
        p.applyFactory (juce::String (s.name) == "Oxblood" ? 0 : juce::String (s.name) == "Porcelain" ? 20 : juce::String (s.name) == "Verdigris" ? 12 : juce::String (s.name) == "Warehouse" ? 22 : (int) (&s - &skins()[0]) + 1); p.skin = s.name; p.uiScale = .75f; play (p, { { 0, p.value (poly) > .5f ? 48 : 31, true } }, 1.3); p.keyboard.noteOn (1, 31, .8f); std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); auto* k = dynamic_cast<KingEditor*> (e.get()); k->tick(); const auto im = k->createComponentSnapshot (k->getLocalBounds()); const auto f = out.getChildFile (juce::String (s.name) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); p.keyboard.reset();
        auto snap = [&] (const juce::String& n) { const auto i3 = k->createComponentSnapshot (k->getLocalBounds()); const auto f3 = out.getChildFile (n + ".png"); f3.deleteFile(); juce::FileOutputStream o3 (f3); juce::PNGImageFormat().writeImageToStream (i3, o3); };
        if (juce::String (s.name) == "Oxblood" || juce::String (s.name) == "Glacier")
        {
            const float want_[][3] { { 1, 12, .5f }, { 2, 9, .35f }, { 6, 28, -.4f }, { 7, 12, .3f }, { 14, 24, .6f }, { 12, 5, .45f } }; int n = 0; for (auto& q : want_) { p.set ((Id) (m1s + n * 3), q[0]); p.set ((Id) (m1d + n * 3), q[1]); p.set ((Id) (m1a + n * 3), q[2]); ++n; } p.set (fam1, 8); p.set (fam2, 12); p.set (w1, .4f); p.set (w2, .55f); p.set (ph2, .25f); p.set (mac1, .6f); p.engine.viewWanted = true; play (p, { { 0, 43, true } }, 1); k->tick(); snap (juce::String (s.name) + "-Modulated"); k->showPage (1); for (int i = 0; i < 50; ++i) { juce::AudioBuffer<float> b (2, 1470); juce::MidiBuffer none; p.processBlock (b, none); k->getPage()->tick(); } snap (juce::String (s.name) + "-Matrix"); k->showPage (2); k->getPage()->tick(); snap (juce::String (s.name) + "-Waves"); k->showPage (0);
            const auto dir = juce::File::createTempFile ("shots"); KingProcessor::testFolder() = dir; int z = 0; for (int id : { 30, 700, 1300, 2100, 2650, 4100, 4230, 4390 }) { p.applyFactory (id); p.savePreset (KingProcessor::presetFolder().getChildFile (p.presetName + ".reeseking")); } k->showBanks(); if (auto* q = dynamic_cast<BankPage*> (k->getPage())) { juce::StringArray f; for (auto& x : KingProcessor::userPresets()) if (z++ < 6) f.add (x.getFullPathName()); q->addPresets (f); static const char* const st[] { "Bass", "Bass", "Pads", "Lead", "Lead", "Pads" }; for (size_t i = 0; i < q->getBank().sounds.size(); ++i) q->getBank().sounds[i].style = st[i % 6]; q->setTexts ("Street Royalty Vol. 1", "OCR Audio", "Heavy basses, wide pads and sharp leads"); q->choose (2); const auto out_ = dir.getChildFile ("Street Royalty Vol. 1"); q->exportTo (out_); snap (juce::String (s.name) + "-Builder"); k->showPage (0); k->importBanks ({ out_.getFullPathName() + ".trkExp" }); snap (juce::String (s.name) + "-Bank"); k->showBrowser(); } KingProcessor::testFolder() = juce::File(); dir.deleteRecursively();
        }
        if (juce::String (s.name) == "Oxblood") { p.license.setStateForTesting (ocr::LicenseClient::State::TrialExpired); k->showLicense(); for (auto* x : k->getChildren()) if (auto* c = dynamic_cast<LicenseCard*> (x)) c->setKeyForTesting ("ocra 7f3k 9qx2"); const auto i2 = k->createComponentSnapshot (k->getLocalBounds()); const auto f2 = out.getChildFile ("License.png"); f2.deleteFile(); juce::FileOutputStream o2 (f2); juce::PNGImageFormat().writeImageToStream (i2, o2); p.license.refresh(); }
        else if (juce::String (s.name) == "Nebula") { k->showSkins(); const auto i2 = k->createComponentSnapshot (k->getLocalBounds()); const auto f2 = out.getChildFile ("Skins.png"); f2.deleteFile(); juce::FileOutputStream o2 (f2); juce::PNGImageFormat().writeImageToStream (i2, o2); }
        else if (juce::String (s.name) == "Porcelain") { k->showBrowser(); auto* b = k->getBrowser(); if (juce::String (s.name) == "Porcelain") b->show ("Reese Synths", "Synth", {}); else if (juce::String (s.name) == "Verdigris") b->show ({}, {}, "royal"); const auto i2 = k->createComponentSnapshot (k->getLocalBounds()); const auto f2 = out.getChildFile ("Browser-" + juce::String (s.name) + ".png"); f2.deleteFile(); juce::FileOutputStream o2 (f2); juce::PNGImageFormat().writeImageToStream (i2, o2); }
    }
    std::cout << (failures == 0 ? "ALL GOOD" : juce::String (failures) + " FAILED") << std::endl; return failures;
}
