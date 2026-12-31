#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

using juce::String;
using namespace king;
#ifndef FX_PRODUCT_ID
 #define FX_PRODUCT_ID "ReeseKing"
#endif
static const char* const kStateTag = "REESEKING";
static const char* const kPlainPattern = "0 1 .5 0 0 .5 0 .7 .5 0 0 .5 0 1 .5 0 0 .5 3 .8 .5 0 0 .5 0 1 .5 0 0 .5 0 .7 .5 0 0 .5 7 .9 .5 0 0 .5 5 .8 .5 3 .6 .5";

//== Values as text =============================================================
String KingProcessor::format (Id id, float v, int mode, bool lfoSync)
{
    const auto& d = defs()[(size_t) id];
    auto hz = [] (float f) { return f >= 1000 ? String (f / 1000, 2) + " kHz" : f < 20 ? String (f, 2) + " Hz" : String (juce::roundToInt (f)) + " Hz"; };
    switch (d.fmt)
    {
        case Fmt::pct:  return String (juce::roundToInt (v * 100)) + "%";
        case Fmt::bip:  return (v > 0 ? "+" : "") + String (juce::roundToInt (v * 100)) + "%";
        case Fmt::hz:   return hz (v);
        case Fmt::oct:  return (v > 0 ? "+" : "") + String (juce::roundToInt (v)) + " oct";
        case Fmt::semi: return (v > 0 ? "+" : "") + String (juce::roundToInt (v)) + " st";
        case Fmt::db:   return v <= -39.9f ? String ("-inf dB") : (v > 0 ? "+" : "") + String (v, 1) + " dB";
        case Fmt::secs: return v < 1 ? String (juce::roundToInt (v * 1000)) + " ms" : String (v, 2) + " s";
        case Fmt::num:  return String (juce::roundToInt (v));
        case Fmt::beat: return mode == 0 ? String (beatNames[beatIndex (v)]) : mode == 1 ? hz (.05f * std::pow (400.f, v)) : String (v * v * 80, 1) + " CENTS";
        case Fmt::lfo:  return lfoSync ? String (lfoNames[juce::jlimit (0, 7, juce::roundToInt (v * 7))]) : hz (.05f * std::pow (400.f, v));
        case Fmt::lfo2: case Fmt::lfo3: return format (lrate, v, mode, lfoSync);
        case Fmt::deg:  return String (juce::roundToInt (v * 360)) + " deg";
        case Fmt::name: break;
    }
    if (d.choices != nullptr) return juce::StringArray::fromTokens (d.choices, "|", "")[juce::roundToInt (v)];
    return v > .5f ? "On" : "Off";
}
String KingProcessor::text (Id id) const { return format (id, value (id), juce::roundToInt (value (beatmode)), value (id == l2rate ? l2sync : id == l3rate ? l3sync : lsync) > .5f); }

juce::AudioProcessorValueTreeState::ParameterLayout KingProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < count; ++i)
    {
        const auto& d = defs()[(size_t) i]; const juce::ParameterID id { d.id, 1 }; const auto which = (Id) i;
        switch (d.kind)
        {
            case Kind::onoff:  l.add (std::make_unique<juce::AudioParameterBool> (id, d.name, d.def > .5f)); break;
            case Kind::choice: l.add (std::make_unique<juce::AudioParameterChoice> (id, d.name, juce::StringArray::fromTokens (d.choices, "|", ""), juce::roundToInt (d.def))); break;
            case Kind::whole:  l.add (std::make_unique<juce::AudioParameterInt> (id, d.name, (int) d.lo, (int) d.hi, juce::roundToInt (d.def), juce::AudioParameterIntAttributes().withStringFromValueFunction ([which] (int v, int) { return format (which, (float) v, 0, true); }))); break;
            default:
            {
                juce::NormalisableRange<float> r (d.lo, d.hi);
                if (d.kind == Kind::log) r = { d.lo, d.hi, [] (float a, float b, float t) { return a * std::pow (b / a, t); }, [] (float a, float b, float v) { return std::log (juce::jlimit (a, b, v) / a) / std::log (b / a); } };
                // hosts get plain text for the two controls whose meaning depends on a mode
                auto show = [which, f = d.fmt] (float v, int) { return f == Fmt::beat || f == Fmt::lfo || f == Fmt::lfo2 || f == Fmt::lfo3 ? String (juce::roundToInt (v * 100)) + "%" : format (which, v, 0, true); };
                l.add (std::make_unique<juce::AudioParameterFloat> (id, d.name, r, d.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction (show)));
            }
        }
    }
    return l;
}

ocr::LicenseConfig KingProcessor::licenseConfig() { ocr::LicenseConfig c; c.productId = "reeseking"; c.productName = JucePlugin_Name; return c; }

static juce::File skinFile() { return KingProcessor::presetFolder().getSiblingFile ("The Reese King Skin.txt"); }
void KingProcessor::rememberSkin (const String& n) { skinFile().getParentDirectory().createDirectory(); skinFile().replaceWithText (n); }

KingProcessor::KingProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, kStateTag, layout()), license (licenseConfig())
{
    for (int i = 0; i < count; ++i) { const char* id = defs()[(size_t) i].id; raw[(size_t) i] = apvts.getRawParameterValue (id); params[(size_t) i] = apvts.getParameter (id); }
    if (const auto s = skinFile().loadFileAsString().trim(); s.isNotEmpty() && s.length() < 40) skin = s;
    setPattern (kPlainPattern); applyFactory (0); startTimerHz (10);
}

void KingProcessor::prepareToPlay (double sr, int block)
{
    for (int i = 0; i < count; ++i) engine.setParam (i, raw[(size_t) i]->load());
    engine.prepare (sr, block); engine.feedSpace (juce::roundToInt (value (sptype))); keyboard.reset();
}

void KingProcessor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = audio.getNumSamples(); const auto began = juce::Time::getHighResolutionTicks();
    if (audio.getNumChannels() < 2 || n == 0) { audio.clear(); return; }
    keyboard.processNextMidiBuffer (midi, 0, n, true);
    for (int i = 0; i < count; ++i) engine.setParam (i, raw[(size_t) i]->load (std::memory_order_relaxed));

    double bpm = 120, ppq = 0; bool playing = false;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto b = pos->getBpm()) bpm = *b; if (auto q = pos->getPpqPosition()) { ppq = *q; playing = pos->getIsPlaying(); } }
    engine.setTransport (bpm, playing, ppq); engine.setOffline (isNonRealtime());

    auto *L = audio.getWritePointer (0), *R = audio.getWritePointer (1); int at = 0;
    auto wheels = [this] { engine.setBend (midiBend + panelBend.load()); engine.setWheel (std::max (midiWheel, panelWheel.load())); }; wheels();
    for (const auto meta : midi)
    {
        if (meta.numBytes > 3) continue; const auto m = meta.getMessage(); const int to = juce::jlimit (at, n, meta.samplePosition);
        if (to > at) { engine.render (L + at, R + at, to - at); at = to; }
        if (m.isNoteOn())                       engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())                 engine.noteOff (m.getNoteNumber());
        else if (m.isPitchWheel())              { midiBend = 2 * (float) (m.getPitchWheelValue() - 8192) / 8192.f; wheels(); }
        else if (m.isControllerOfType (1))      { midiWheel = (float) m.getControllerValue() / 127.f; wheels(); }
        else if (m.isChannelPressure())         engine.setTouch ((float) m.getChannelPressureValue() / 127.f);
        else if (m.isAftertouch())              engine.setTouch ((float) m.getAfterTouchValue() / 127.f);
        else if (m.isSustainPedalOn())          engine.setSustain (true);
        else if (m.isSustainPedalOff())         engine.setSustain (false);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
    }
    if (at < n) engine.render (L + at, R + at, n - at);
    for (int c = 2; c < audio.getNumChannels(); ++c) audio.clear (c, 0, n);

    // The OCR Audio trial ran out: fade to silence until it's activated
    const float target = license.shouldSilence() ? 0.f : 1.f;
    if (gate < 1.f || target < 1.f) { const float by = 1.f / (float) (getSampleRate() * .5); for (int i = 0; i < n; ++i) { gate = target > gate ? std::min (1.f, gate + by) : std::max (target, gate - by); L[i] *= gate; R[i] *= gate; } }
    const float load = (float) (juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - began) * getSampleRate() / n); cpu.store (cpu.load (std::memory_order_relaxed) + std::min (1.f, (float) n / (float) (getSampleRate() * .4)) * (load - cpu.load (std::memory_order_relaxed)), std::memory_order_relaxed);
}

//== State ======================================================================
void KingProcessor::set (Id id, float v)
{
    auto* p = param (id); const float n = p->convertTo0to1 (juce::jlimit (defs()[(size_t) id].lo, defs()[(size_t) id].hi, v)); if (std::fabs (n - p->getValue()) < 1e-6f) return;
    p->beginChangeGesture(); p->setValueNotifyingHost (n); p->endChangeGesture();
}
void KingProcessor::applyValues (const std::array<float, count>& v, const String& pat)
{
    for (int i = 0; i < count; ++i) { if (isSetting (i)) continue; auto* p = params[(size_t) i]; const float n = p->convertTo0to1 (juce::jlimit (defs()[(size_t) i].lo, defs()[(size_t) i].hi, v[(size_t) i])); if (std::fabs (n - p->getValue()) > 1e-6f) p->setValueNotifyingHost (n); }
    setPattern (pat.isNotEmpty() ? pat : String (kPlainPattern));
}
static std::array<float, count> plainValues() { std::array<float, count> v; for (int i = 0; i < count; ++i) v[(size_t) i] = defs()[(size_t) i].def; return v; }
void KingProcessor::setPattern (const String& s)
{
    const auto t = juce::StringArray::fromTokens (s, " ", ""); if (t.size() < kSeq * lanes) return;
    for (int i = 0; i < kSeq; ++i) for (int l = 0; l < lanes; ++l) engine.pattern[(size_t) l][(size_t) i] = juce::jlimit (0.f, l == laneNote ? 12.f : 1.f, t[i * lanes + l].getFloatValue());
}
juce::ValueTree KingProcessor::capture()
{
    auto t = apvts.copyState(); String s; for (int i = 0; i < kSeq; ++i) for (int l = 0; l < lanes; ++l) s << String (engine.pattern[(size_t) l][(size_t) i].load(), 2) << " ";
    t.setProperty ("pattern", s.trim(), nullptr); t.setProperty ("name", presetName, nullptr); t.setProperty ("bank", presetBank, nullptr); t.setProperty ("index", presetIndex, nullptr); if (expansion.isNotEmpty()) t.setProperty ("expansion", expansion, nullptr); else t.removeProperty ("expansion", nullptr);
    t.setProperty ("uiScale", uiScale, nullptr); t.setProperty ("skin", skin, nullptr); t.removeProperty ("texture", nullptr); if (textureData.isNotEmpty()) { t.setProperty ("textureName", textureFile, nullptr); t.setProperty ("textureData", textureData, nullptr); } else { t.removeProperty ("textureName", nullptr); t.removeProperty ("textureData", nullptr); } t.setProperty ("made", FX_VERSION, nullptr);
    return t;
}
void KingProcessor::restore (juce::ValueTree t, bool withWindow)
{
    auto v = plainValues(); for (const auto& c : t) if (c.hasType ("PARAM")) if (const int i = find (c["id"].toString().toRawUTF8()); i >= 0) if (const float x = (float) c["value"]; Engine::sane (x)) v[(size_t) i] = x;      // a damaged file must not bring in a "nan"
    if (const auto line = t["set"].toString(); line.isNotEmpty()) for (auto& kv : juce::StringArray::fromTokens (line, ",", "")) if (const int i = find (kv.upToFirstOccurrenceOf ("=", false, false).toRawUTF8()); i >= 0) if (const float x = kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue(); Engine::sane (x)) v[(size_t) i] = x;
    applyValues (v, t["pattern"].toString()); expansion = t["expansion"].toString().substring (0, 40); presetName = t.getProperty ("name", "Untitled").toString().substring (0, 40); presetBank = t["bank"].toString(); presetIndex = juce::jlimit (0, (int) factoryPresets().size() - 1, (int) t["index"]);
    if (withWindow) { uiScale = juce::jlimit (0.f, 2.f, (float) t["uiScale"]); skin = t.getProperty ("skin", "Oxblood").toString(); }
    if (withWindow) for (int i = 0; i < count; ++i) if (isSetting (i)) set ((Id) i, v[(size_t) i]);      // quality belongs to the project, not to a preset
    clearTexture(); if (const auto data = t["textureData"].toString(); data.isNotEmpty()) unpackTexture (data, t["textureName"].toString().substring (0, 80)); else if (const auto f = t["texture"].toString(); f.isNotEmpty() && juce::File::isAbsolutePath (f)) loadTexture (juce::File (f));
}
void KingProcessor::getStateInformation (juce::MemoryBlock& out) { if (auto x = capture().createXml()) copyXmlToBinary (*x, out); }
void KingProcessor::setStateInformation (const void* d, int size) { if (auto x = getXmlFromBinary (d, size)) if (x->hasTagName (kStateTag)) restore (juce::ValueTree::fromXml (*x), true); }

//== Presets ====================================================================
void KingProcessor::applyFactory (int i)
{
    const auto& all = factoryPresets(); const int n = (int) all.size(); i = ((i % n) + n) % n; const auto& p = all[(size_t) i];
    auto v = plainValues(); for (auto& kv : p.set) v[(size_t) kv.first] = kv.second; applyValues (v, p.pattern); clearTexture(); presetName = p.name; presetBank = i < handMadePresets() ? p.bank : p.family + " / " + p.bank; presetIndex = i; expansion.clear();
}
juce::File& KingProcessor::testFolder() { static juce::File f; return f; }
juce::File KingProcessor::presetFolder() { if (testFolder() != juce::File()) return testFolder().getChildFile ("The Reese King Presets"); return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("OCR Audio").getChildFile ("The Reese King Presets"); }
static juce::File favouriteFile() { return KingProcessor::presetFolder().getChildFile ("Favourites.txt"); }
juce::StringArray KingProcessor::favourites() { auto l = juce::StringArray::fromLines (favouriteFile().loadFileAsString()); l.removeEmptyStrings(); return l; }
void KingProcessor::setFavourite (const String& n, bool on) { auto l = favourites(); if (on) l.addIfNotAlreadyThere (n); else l.removeString (n); presetFolder().createDirectory(); favouriteFile().replaceWithText (l.joinIntoString ("\n") + "\n"); }
static juce::File hiddenFile() { return KingProcessor::presetFolder().getChildFile ("Hidden.txt"); }
juce::StringArray KingProcessor::hidden() { auto l = juce::StringArray::fromLines (hiddenFile().loadFileAsString()); l.removeEmptyStrings(); return l; }
void KingProcessor::setHidden (const String& n, bool on) { auto l = hidden(); if (on) l.addIfNotAlreadyThere (n); else l.removeString (n); presetFolder().createDirectory(); hiddenFile().replaceWithText (l.joinIntoString ("\n") + "\n"); }
juce::Array<juce::File> KingProcessor::userPresets() { auto f = presetFolder().findChildFiles (juce::File::findFiles, true, "*.reeseking"); f.sort(); return f; }
bool KingProcessor::applyBankSound (int number)
{
    const Bank* b = nullptr; const auto* q = banks::sound (number, &b); if (q == nullptr) return false; const auto id = b->id; audition (*q, b->name + " / " + q->style); expansion = id; return true;
}
void KingProcessor::audition (const BankSound& q, const String& where) { restore (q.state.createCopy(), false); presetName = q.name; presetBank = where; expansion.clear(); }
juce::ValueTree KingProcessor::soundNow() { return banks::soundOnly (capture()); }
void KingProcessor::step (int dir)
{
    // where we are: a number of the factory, of an installed bank, or one of the user's own files
    const auto& inst = banks::installed(); if (tourGen != banks::generation()) { tour.erase (std::remove_if (tour.begin(), tour.end(), [] (int i) { return i >= banks::base; }), tour.end()); tourGen = banks::generation(); } int now = presetIndex;
    if (expansion.isNotEmpty()) if (const int b = banks::indexOf (expansion); b >= 0) for (size_t i = 0; i < inst[(size_t) b].sounds.size(); ++i) if (inst[(size_t) b].sounds[i].name == presetName) { now = banks::base + b * banks::stride + (int) i; break; }
    auto go = [this] (int n) { if (n >= banks::base) applyBankSound (n); else applyFactory (n); };
    if (presetBank != "User") if (const auto it = std::find (tour.begin(), tour.end(), now); it != tour.end()) { const int n = (int) tour.size(); go (tour[(size_t) ((((int) (it - tour.begin()) + dir) % n + n) % n)]); return; }
    const auto mine = userPresets(); const int nf = (int) factoryPresets().size(), nm = nf + mine.size(); std::vector<int> all; for (size_t b = 0; b < inst.size(); ++b) for (size_t i = 0; i < inst[b].sounds.size(); ++i) all.push_back (banks::base + (int) b * banks::stride + (int) i); const int n = nm + (int) all.size(); int at = now;
    if (now >= banks::base) at = nm + (int) (std::find (all.begin(), all.end(), now) - all.begin()); else if (presetBank == "User") for (int i = 0; i < mine.size(); ++i) if (mine[i].getFileNameWithoutExtension() == presetName) at = nf + i;
    const auto out = hidden(); auto nameAt = [&] (int i) { return i < nf ? factoryPresets()[(size_t) i].name : i < nm ? String() : banks::sound (all[(size_t) (i - nm)])->name; }; int left = n; do at = ((at + dir) % n + n) % n; while (--left > 0 && out.contains (nameAt (at))); if (at < nf) applyFactory (at); else if (at < nm) loadPreset (mine[at - nf]); else go (all[(size_t) (at - nm)]);
}
bool KingProcessor::savePreset (const juce::File& f)
{
    f.getParentDirectory().createDirectory(); const auto was = std::make_pair (presetName, presetBank); presetName = f.getFileNameWithoutExtension(); presetBank = "User"; auto x = capture().createXml();
    if (x != nullptr) { x->removeAttribute ("uiScale"); x->removeAttribute ("skin"); x->removeAttribute ("expansion"); if (x->writeTo (f)) { expansion.clear(); return true; } } presetName = was.first; presetBank = was.second; return false;
}
bool KingProcessor::loadPreset (const juce::File& f)
{
    auto x = juce::parseXML (f); if (x == nullptr || ! x->hasTagName (kStateTag)) return false; restore (juce::ValueTree::fromXml (*x), false); presetName = f.getFileNameWithoutExtension(); presetBank = "User"; expansion.clear(); return true;
}

//== Your own sound in the Texture layer ========================================
static std::shared_ptr<Sample> readTexture (std::unique_ptr<juce::InputStream> in, const String& name)
{
    if (in == nullptr) return {}; juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (m.createReaderFor (std::move (in))); if (r == nullptr || r->lengthInSamples < 512 || r->sampleRate < 1000 || r->numChannels < 1) return {};
    const int len = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 30)); juce::AudioBuffer<float> b ((int) std::min (2u, r->numChannels), len); if (! r->read (&b, 0, len, 0, true, true)) return {};
    auto s = std::make_shared<Sample>(); s->rate = r->sampleRate; s->name = name; s->d.assign ((size_t) len, 0.f); float top = .001f;
    for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < len; ++i) s->d[(size_t) i] += b.getSample (c, i); for (float v : s->d) if (Engine::sane (v)) top = std::max (top, std::fabs (v)); for (auto& v : s->d) v = Engine::sane (v) ? v * .7f / top : 0.f; return s;
}
/** The sound travels inside the project and the preset (as FLAC), so both open on any computer, even when the file is gone. */
static String packTexture (const Sample& s)
{
    juce::MemoryBlock out; { juce::FlacAudioFormat f; std::unique_ptr<juce::OutputStream> o = std::make_unique<juce::MemoryOutputStream> (out, false); auto w = f.createWriterFor (o, juce::AudioFormatWriterOptions().withSampleRate (s.rate).withNumChannels (1).withBitsPerSample (16)); if (w == nullptr) return {}; const float* ch[1] { s.d.data() }; if (! w->writeFromFloatArrays (ch, 1, (int) s.d.size())) return {}; } return juce::Base64::toBase64 (out.getData(), out.getSize());
}
bool KingProcessor::loadTexture (const juce::File& f)
{
    auto s = readTexture (f.createInputStream(), f.getFileNameWithoutExtension()); if (s == nullptr) return false; textureData = packTexture (*s); textureFile = s->name; engine.setSample (std::move (s)); return true;
}
bool KingProcessor::unpackTexture (const String& data, const String& name)
{
    juce::MemoryOutputStream raw; if (data.length() > 24000000 || ! juce::Base64::convertFromBase64 (raw, data)) return false; auto s = readTexture (std::make_unique<juce::MemoryInputStream> (raw.getData(), raw.getDataSize(), true), name); if (s == nullptr) return false; textureData = data; textureFile = name; engine.setSample (std::move (s)); return true;
}
void KingProcessor::clearTexture() { engine.setSample (nullptr); textureFile.clear(); textureData.clear(); }

juce::AudioProcessorEditor* KingProcessor::createEditor() { return new KingEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KingProcessor(); }
