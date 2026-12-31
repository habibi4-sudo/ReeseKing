#pragma once
#include "PluginProcessor.h"
#include "Layout.h"
#include "BankPage.h"

class KingEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit KingEditor (KingProcessor&);
    ~KingEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyStateChanged (bool) override;
    bool keyPressed (const juce::KeyPress&) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray&, int, int) override;

    void setSkin (const juce::String&);
    void showLicense();
    void showBrowser();
    void showSkins();
    void showBanks (const juce::String& open = {});          // the bank builder
    void importBanks (const juce::StringArray& files);       // .trkExp
    void showPage (int which);                               // 1 matrix, 2 waves, 0 none
    PresetBrowser* getBrowser() const { return browser.get(); }
    Page* getPage() const { return page.get(); }
    void tick() { timerCallback(); }                         // lets the test draw frames without a message loop

private:
    using R = juce::Rectangle<float>; using G = juce::Graphics;
    void timerCallback() override;
    //-- finding things on the panel (all in 1600 x 1920 artwork pixels)
    juce::Point<float> art (const juce::MouseEvent& e) const { return e.position / scale; }
    int controlAt (juce::Point<float>) const;               // index into layout::controls, or -1
    int screenAt (juce::Point<float>) const;
    int keyAt (juce::Point<float>) const;                   // MIDI note, or -1
    //-- drawing
    void prepareArt (float pixelScale);
    void drawKnob (G&, const layout::Control&);
    void drawFader (G&, const layout::Control&);
    void drawLed (G&, const layout::Control&);
    void drawCrown (G&);
    void drawLicenseLed (G&);
    void drawChips (G&);
    void drawModulation (G&, const layout::Control&);
    void drawScreen (G&, const layout::Screen&);
    void drawKeys (G&);
    void drawWheels (G&);
    void line (G&, const juce::Path&, float width = 2.6f);
    float filterShape (float hz) const;
    //-- doing things
    void turn (int control, float normDelta);
    void editSequence (juce::Point<float>, bool rest);
    void controlMenu (king::Id); void mainMenu(); void crownMenu(); void arpMenu(); void savePreset(); void askImport();
    void playKey (int note);

    KingProcessor& proc; const Skin* skin = nullptr; float scale = .5f;
    juce::Image panelArt, crownArt, capV, capH, panelNow, crownNow[8]; int artW = 0;
    std::array<float, king::count> seen {}; int hover = -1, grabbed = -1, wheelHeld = -1, note = -1, lane = 0; bool seqDrag = false; float grabValue = 0; juce::Point<float> last;
    juce::String readout, shownName; int readoutFor = 0; float shownGap = -9; std::array<bool, 128> lit {}; std::array<bool, 20> typed {};
    std::unique_ptr<LicenseCard> card; std::unique_ptr<PresetBrowser> browser; std::unique_ptr<SkinPicker> picker; std::unique_ptr<Page> page; int pageIs = 0; std::array<float, king::count> dots {}; std::array<float, king::count> reach {}; juce::OwnedArray<juce::Component> handles; std::unique_ptr<juce::FileChooser> chooser; juce::ComponentBoundsConstrainer limits; BrandLook look; king::Biquad eq[3];
    juce::Font font (float h) const { return brand::label (h); }
};
