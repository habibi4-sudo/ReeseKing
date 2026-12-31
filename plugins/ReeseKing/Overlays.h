// The two windows that open over the panel: the license card and the preset browser.
#pragma once
#include "PluginProcessor.h"

struct Skin { const char* name; juce::Colour glow, soft, text; bool paleKnobs = false; };
const std::vector<Skin>& skins();

namespace brand
{
juce::Font label (float height);                             // Barlow, as on the panel
juce::Font stencil (float height);                           // Saira Stencil, the OCR AUDIO lettering
void plate (juce::Graphics&, juce::Rectangle<float>, const Skin&, float k);      // the bevelled board all windows stand on
void field (juce::TextEditor&, const Skin&);                 // the look of everything you can type in
void crown (juce::Graphics&, juce::Rectangle<float>, juce::Colour top, juce::Colour bottom);      // the OCR Audio crown
const juce::Colour gold { 0xffe9bd72 }, oldGold { 0xff9a6526 };
}

struct BrandLook : juce::LookAndFeel_V4
{
    const Skin* skin = nullptr;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    juce::Font getPopupMenuFont() override { return brand::label (17); }
};

/** Enter the OCRA key here. Same key and license file as every OCR Audio plug-in. */
class LicenseCard : public juce::Component
{
public:
    LicenseCard (ocr::LicenseClient&, const Skin&, BrandLook&, std::function<void()> close);
    void paint (juce::Graphics&) override;
    void resized() override;
    void setKeyForTesting (const juce::String& k) { key.setText (k, false); tidyKey(); }
private:
    void activate(); void refresh(); void tidyKey();
    juce::Rectangle<int> card() const;
    ocr::LicenseClient& license; const Skin& skin; std::function<void()> close; bool good = false;
    juce::Label title, info, status, keyLabel; juce::TextEditor key; juce::TextButton paste { "PASTE" }, go { "ACTIVATE" }, get { "GET A FREE KEY" }, back { "CLOSE" };
};

/** Every skin as a picture. A click puts it on straight away. */
class SkinPicker : public juce::Component
{
public:
    SkinPicker (const juce::String& now, BrandLook&, std::function<void (const juce::String&)> pick, std::function<void()> close);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    struct Tile : juce::Button { const Skin& s; juce::Image im; SkinPicker& p; Tile (const Skin&, SkinPicker&); void paintButton (juce::Graphics&, bool over, bool down) override; };
    juce::String now; juce::OwnedArray<Tile> tiles; juce::TextButton back { "DONE" }; BrandLook& look; float k = 1;
};

/** Search, categories, favourites, and one click to hear a sound. The keys below stay playable. */
class PresetBrowser : public juce::Component, private juce::ListBoxModel
{
public:
    PresetBrowser (KingProcessor&, const Skin&, BrandLook&, std::function<void()> changed, std::function<void()> save, std::function<void()> close, std::function<void()> import, std::function<void (const juce::String& bankId)> build);
    void paint (juce::Graphics&) override;
    void resized() override;
    void show (const juce::String& family, const juce::String& bank, const juce::String& words);      // empty = everything
    int shown() const { return (int) rows.size(); }
private:
    struct Shelf { juce::String title, family, bank; int count; bool head; };
    struct Shelves : juce::ListBoxModel { PresetBrowser& b; explicit Shelves (PresetBrowser& x) : b (x) {} int getNumRows() override { return (int) b.shelves.size(); } void paintListBoxItem (int, juce::Graphics&, int, int, bool) override; void listBoxItemClicked (int, const juce::MouseEvent&) override; juce::String getNameForRow (int r) override { return b.shelves[(size_t) r].title; } };
    int getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
    void listBoxItemClicked (int, const juce::MouseEvent&) override;
    void selectedRowsChanged (int) override;
    juce::String getNameForRow (int r) override { return nameOf (rows[(size_t) r]); }
    juce::String nameOf (int id) const { if (const auto* q = banks::sound (id)) return q->name; return id >= banks::base ? juce::String() : id >= 0 ? factoryPresets()[(size_t) id].name : files[-id - 1].getFileNameWithoutExtension(); }
    void fill();
    void stock();                                          // the categories
    void bankMenu (const juce::String& bankId);
    KingProcessor& proc; const Skin& skin; std::function<void()> changed, close; std::function<void (const juce::String&)> build; BrandLook& look; int gen = -1; std::vector<Shelf> shelves; std::vector<int> rows; juce::Array<juce::File> files; juce::StringArray stars, binned; juce::String family, bank; bool quiet = false;
    Shelves shelfModel { *this }; juce::ListBox shelfList, list; juce::TextEditor search; juce::TextButton random { "SURPRISE ME" }, saveB { "SAVE" }, folder { "FOLDER" }, import { "IMPORT BANK" }, make { "BUILD A BANK" }, back { "CLOSE" }; float k = 1;
};
