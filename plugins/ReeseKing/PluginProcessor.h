// THE REESE KING by OCR Audio
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "ocr_licensing/OCRLicensing.h"
#include "Banks.h"

struct Preset
{
    juce::String family, bank, name;
    std::vector<std::pair<int, float>> set;           // control, value; everything else goes to its default
    juce::String pattern;                             // "note vel len" x 16, empty = the plain one
};
const std::vector<Preset>& factoryPresets();          // the hand-made ones first, then the 4,500 of assets/library/presets.gz
int handMadePresets();

class KingProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    KingProcessor();
    ~KingProcessor() override { stopTimer(); }

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                          { return true; }
    const juce::String getName() const override              { return JucePlugin_Name; }
    bool acceptsMidi() const override                        { return true; }
    bool producesMidi() const override                       { return false; }
    double getTailLengthSeconds() const override             { return 6.0; }
    int getNumPrograms() override                            { return 1; }
    int getCurrentProgram() override                         { return 0; }
    void setCurrentProgram (int) override                    {}
    const juce::String getProgramName (int) override         { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Presets (message thread)
    void applyFactory (int index);
    void step (int direction);                               // factory sounds, then the user's own
    bool savePreset (const juce::File&);
    bool loadPreset (const juce::File&);
    bool applyBankSound (int number);                        // one of an installed expansion bank (see Banks.h)
    void audition (const BankSound&, const juce::String& where);
    juce::ValueTree soundNow();                              // what is playing, ready to go into a bank
    static juce::File presetFolder();
    static juce::File& testFolder();                         // tests keep out of your documents
    static juce::Array<juce::File> userPresets();
    void applyValues (const std::array<float, king::count>&, const juce::String& pattern);
    std::vector<int> tour;                                   // what the arrows walk through: the list last shown in the browser (empty = everything)
    static juce::StringArray favourites();
    static void setFavourite (const juce::String& name, bool on);
    static juce::StringArray hidden();                       // sounds you never want to see again
    static void setHidden (const juce::String& name, bool on);
    int tourGen = -1;                                        // which list of banks the tour's numbers belong to
    juce::String expansion;                                  // id of the bank this sound came from, empty = none
    juce::String presetName, presetBank;
    int presetIndex = 0;

    bool loadTexture (const juce::File&);
    void clearTexture();
    juce::String textureFile;                                // its name; empty = a factory texture

    float value (king::Id id) const { return raw[(size_t) id]->load (std::memory_order_relaxed); }
    juce::RangedAudioParameter* param (king::Id id) const { return params[(size_t) id]; }
    void set (king::Id id, float realValue);                 // as one gesture
    juce::String text (king::Id id) const;                   // the value the way the panel shows it

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboard;
    king::Engine engine;
    ocr::LicenseClient license;
    std::atomic<float> cpu { 0 };                            // share of real time the engine uses, 1 = all of it
    std::atomic<float> panelBend { 0 }, panelWheel { 0 };
    float uiScale = 0;                                       // 0 = pick one that fits the screen
    juce::String skin { "Oxblood" };                         // new instances open with the skin you picked last
    static void rememberSkin (const juce::String&);

    static juce::String format (king::Id id, float v, int beatMode, bool lfoSync);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    static ocr::LicenseConfig licenseConfig();
    void timerCallback() override { engine.feedSpace (juce::roundToInt (value (king::sptype))); }
    juce::ValueTree capture();
    void restore (juce::ValueTree, bool withWindow);
    void setPattern (const juce::String&);
    bool unpackTexture (const juce::String& base64Flac, const juce::String& name);
    juce::String textureData;

    std::array<std::atomic<float>*, king::count> raw {};
    std::array<juce::RangedAudioParameter*, king::count> params {};
    float gate = 1, midiBend = 0, midiWheel = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KingProcessor)
};
