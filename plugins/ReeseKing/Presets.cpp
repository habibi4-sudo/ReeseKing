// Factory sounds: 25 made by hand, then the library of 4,500 (made and checked by tests/BankMaker.h). Only what differs from a control's default is listed. Banks: Classic, Dark, Nasty, Bounce, Air, Moving.
#include "PluginProcessor.h"
#include <BinaryData.h>
using namespace king;
#include "PresetGains.h"

static std::vector<Preset> byHand()
{
        struct P { const char* bank; const char* name; std::vector<std::pair<Id, float>> set; const char* pattern = ""; };
        std::vector<P> v {
        { "Classic", "Midnight Throne", { { beat, .57f }, { cutoff, 820 }, { bite, .18f }, { fdrive, .3f }, { spread, .3f }, { noon, 1 }, { nofreq, 420 }, { nosweep, .45f } } },
        { "Classic", "Detroit 88", { { w1, 0 }, { w2, .3f }, { mix, .7f }, { beatmode, 2 }, { beat, .5f }, { cutoff, 520 }, { bite, .1f }, { ar, .4f }, { chon, 1 }, { chwidth, .35f }, { spread, .2f } } },
        { "Classic", "Sampler Jungle", { { beatmode, 2 }, { beat, .62f }, { cutoff, 650 }, { bite, .14f }, { cron, 1 }, { crbits, .72f }, { crrate, .82f }, { spread, .1f }, { sublevel, .6f } } },
        { "Classic", "Garage Slide", { { beat, .71f }, { cutoff, 700 }, { fenv, .3f }, { fd, .25f }, { fs, .2f }, { glide, .45f }, { spread, .25f } } },
        { "Classic", "Plain Two Saws", { { beatmode, 1 }, { beat, .5f }, { cutoff, 2400 }, { bite, .05f }, { saon, 0 }, { fdrive, 0 }, { fenv, 0 } } },
        { "Dark", "Slow Coronation", { { beat, .29f }, { cutoff, 480 }, { voices, 2 }, { spread, .5f }, { noon, 1 }, { nofreq, 300 }, { nosweep, .7f }, { ar, .5f }, { drift, .15f } } },
        { "Dark", "Crypt Walker", { { beat, .43f }, { ftype, 1 }, { cutoff, 560 }, { bite, .4f }, { ldepth, .22f }, { lrate, .3f }, { phon, 1 }, { phrate, .15f }, { phdepth, .5f }, { reon, 1 }, { remix, .16f } } },
        { "Dark", "Deep Water", { { w1, .3f }, { w2, .22f }, { beat, .43f }, { cutoff, 420 }, { voices, 2 }, { chon, 1 }, { chrate, .15f }, { chwidth, .7f }, { aa, .03f }, { ar, .6f } } },
        { "Dark", "Oil Drum Church", { { beat, .29f }, { cutoff, 900 }, { voices, 3 }, { spread, .6f }, { spon, 1 }, { sptype, 2 }, { spmix, .3f }, { ar, .5f } } },
        { "Nasty", "Guillotine", { { beat, .57f }, { cutoff, 3400 }, { bite, .3f }, { fdrive, .6f }, { dion, 1 }, { digain, .55f }, { ditone, .6f }, { noon, 1 }, { nofreq, 700 }, { nosweep, .9f }, { voices, 2 }, { spread, .5f } } },
        { "Nasty", "Chain of Command", { { w2, .72f }, { beat, .71f }, { cutoff, 2600 }, { bite, .45f }, { fdrive, .5f }, { ldepth, .35f }, { lrate, .57f }, { dion, 1 }, { digain, .45f }, { phon, 1 }, { phrate, .3f }, { phdepth, .8f } } },
        { "Nasty", "Jump Up Jester", { { w1, .7f }, { w2, .8f }, { beat, .86f }, { ftype, 3 }, { cutoff, 1100 }, { bite, .5f }, { ldepth, .6f }, { lrate, .71f }, { lshape, 1 }, { dion, 1 }, { digain, .5f }, { ditone, .65f } } },
        { "Nasty", "Neuro Regent", { { beat, .57f }, { w2, .9f }, { voices, 2 }, { cutoff, 5200 }, { fdrive, .7f }, { dion, 1 }, { digain, .62f }, { ditone, .7f }, { noon, 1 }, { nofreq, 900 }, { nosweep, 1 }, { moon, 1 }, { mofreq, 1500 }, { moblend, .35f }, { eqon, 1 }, { eqmid, -4 }, { eqhigh, 3 }, { lphase, .25f } } },
        { "Nasty", "Broken Bitcrown", { { beat, .71f }, { cutoff, 4800 }, { cron, 1 }, { crbits, .3f }, { crrate, .45f }, { fdrive, .4f }, { spread, .4f }, { noon, 1 }, { nosweep, .6f } } },
        { "Bounce", "808 Majesty", { { w1, .1f }, { w2, .1f }, { mix, .5f }, { beat, .43f }, { cutoff, 600 }, { sublevel, .92f }, { subshape, .35f }, { ad, 1.4f }, { as, 0 }, { ar, .3f }, { glide, .5f }, { saheat, .45f } } },
        { "Bounce", "Drill Slider", { { beat, .57f }, { cutoff, 750 }, { sublevel, .88f }, { subshape, .25f }, { ad, 2 }, { as, .2f }, { glide, .62f }, { fenv, .25f }, { fd, .3f }, { spread, .2f } } },
        { "Bounce", "Phonk Carriage", { { beat, .71f }, { cutoff, 1500 }, { dion, 1 }, { digain, .5f }, { ditone, .4f }, { sublevel, .8f }, { subshape, .6f }, { ad, .9f }, { as, .3f }, { texon, 1 }, { txtype, 3 }, { txlevel, .25f } } },
        { "Bounce", "House Pluck", { { beatmode, 1 }, { beat, .4f }, { cutoff, 380 }, { fenv, .62f }, { fd, .16f }, { fs, 0 }, { ad, .35f }, { as, 0 }, { ar, .12f }, { bite, .3f }, { deon, 1 }, { detime, 3 }, { demix, .2f } } },
        { "Air", "Empty Palace", { { poly, 1 }, { subon, 0 }, { beat, .14f }, { voices, 4 }, { spread, .85f }, { cutoff, 1900 }, { aa, .8f }, { ar, 2.2f }, { chon, 1 }, { reon, 1 }, { resize, .8f }, { remix, .5f }, { output, -8 } } },
        { "Air", "Rain on Velvet", { { poly, 1 }, { subon, 0 }, { beat, .29f }, { voices, 3 }, { spread, .8f }, { cutoff, 1300 }, { aa, .5f }, { ar, 1.8f }, { texon, 1 }, { txtype, 0 }, { txlevel, .45f }, { spon, 1 }, { sptype, 0 }, { spmix, .45f }, { output, -8 } } },
        { "Air", "Choir of Kings", { { poly, 1 }, { subon, 0 }, { fam1, 13 }, { fam2, 13 }, { w1, .5f }, { w2, .4f }, { ensemble, .85f }, { beatmode, 1 }, { beat, .04f }, { voices, 7 }, { spread, .85f }, { cutoff, 9000 }, { ftype, 2 }, { fdrive, 0 }, { saon, 0 }, { fenv, .05f }, { aa, .22f }, { ar, 1.2f }, { texon, 1 }, { txtype, 4 }, { txlevel, .18f }, { spon, 1 }, { sptype, 0 }, { spmix, .4f }, { output, -8 } } },
        { "Air", "Glass Regalia", { { poly, 1 }, { subon, 0 }, { w1, .5f }, { w2, .62f }, { oct2, 1 }, { beatmode, 1 }, { beat, .35f }, { voices, 2 }, { spread, .7f }, { cutoff, 3400 }, { fenv, .3f }, { ad, 1.2f }, { as, .3f }, { ar, .9f }, { deon, 1 }, { detime, 5 }, { demix, .35f }, { reon, 1 }, { remix, .35f }, { output, -8 } } },
        { "Moving", "Royal March", { { seqon, 1 }, { step, 3 }, { beat, .57f }, { cutoff, 1200 }, { bite, .3f }, { fenv, .35f }, { fd, .18f }, { fs, .1f }, { ar, .06f } }, "0 1 .6 0 0 .5 0 .6 .4 0 0 .5 0 .9 .6 3 .7 .4 0 0 .5 0 .8 .5 0 1 .6 0 0 .5 7 .8 .4 0 0 .5 5 .9 .6 3 .7 .4 0 .6 .4 0 0 .5" },
        { "Moving", "Two Step Guard", { { seqon, 1 }, { step, 3 }, { swing, .5f }, { beat, .71f }, { cutoff, 900 }, { fenv, .3f }, { fd, .2f }, { glide, .4f }, { ar, .08f } }, "0 1 .9 0 0 .5 0 0 .5 0 .8 .5 0 0 .5 0 0 .5 10 .7 .4 0 0 .5 0 0 .5 0 .9 .9 0 0 .5 0 0 .5 3 .8 .5 0 0 .5 0 .6 .4 0 0 .5" },
        { "Moving", "Machine Procession", { { seqon, 1 }, { step, 1 }, { beat, .57f }, { ftype, 1 }, { cutoff, 700 }, { bite, .5f }, { ldepth, .3f }, { lrate, .14f }, { texon, 1 }, { txtype, 1 }, { txlevel, .4f }, { deon, 1 }, { detime, 3 }, { demix, .22f }, { ar, .1f } } },
        };
        for (size_t i = 0; i < v.size() && i < sizeof (kPresetGain) / sizeof (kPresetGain[0]); ++i)      // loudness matched by tests/king_test.cpp --levels
        {
            float base = defs()[output].def; for (auto& kv : v[i].set) if (kv.first == output) base = kv.second;
            v[i].set.push_back ({ output, juce::jlimit (-30.f, 6.f, base + kPresetGain[i]) });
        }
        std::vector<Preset> out; for (auto& p : v) { Preset q { "King's Picks", p.bank, p.name, {}, p.pattern }; for (auto& kv : p.set) q.set.push_back ({ (int) kv.first, kv.second }); out.push_back (std::move (q)); }
        return out;
}
int handMadePresets() { return (int) (sizeof (kPresetGain) / sizeof (kPresetGain[0])); }

const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> all = []
    {
        auto v = byHand(); juce::MemoryInputStream raw (BinaryData::presets_gz, (size_t) BinaryData::presets_gzSize, false); juce::GZIPDecompressorInputStream gz (&raw, false, juce::GZIPDecompressorInputStream::gzipFormat);
        std::map<juce::String, int> ids; for (int i = 0; i < count; ++i) ids[defs()[(size_t) i].id] = i;
        for (auto& l : juce::StringArray::fromLines (gz.readEntireStreamAsString()))      // family|bank|name|id=value,...|pattern
        {
            const auto f = juce::StringArray::fromTokens (l, "|", ""); if (f.size() < 4) continue; Preset p { f[0], f[1], f[2], {}, f[4] };
            for (auto& kv : juce::StringArray::fromTokens (f[3], ",", "")) if (const auto i = ids.find (kv.upToFirstOccurrenceOf ("=", false, false)); i != ids.end()) p.set.push_back ({ i->second, kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue() });
            v.push_back (std::move (p));
        }
        return v;
    }();
    return all;
}
