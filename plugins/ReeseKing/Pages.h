// The two pages behind the MATRIX and WAVES buttons: modulation and oscillators. Ordinary JUCE sliders, boxes and buttons with our own look,
// so automation, the keyboard and screen readers work without extra code.
#pragma once
#include "Overlays.h"

/** Draws the small knobs, boxes and buttons of the pages. */
struct PageLook : BrandLook
{
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    int getSliderThumbRadius (juce::Slider&) override { return 2; }
    juce::Slider::SliderLayout getSliderLayout (juce::Slider& s) override { auto l = BrandLook::getSliderLayout (s); if (s.isHorizontal()) l.sliderBounds = s.getLocalBounds().reduced (2, 0); return l; }
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float lo, float hi, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox& b) override { return brand::label ((float) b.getHeight() * .56f); }
    void positionComboBoxText (juce::ComboBox& b, juce::Label& l) override { l.setBounds (6, 1, b.getWidth() - b.getHeight() * 7 / 10, b.getHeight() - 2); l.setFont (getComboBoxFont (b)); l.setMinimumHorizontalScale (.7f); }
};

/** A knob with its name, which turns into the value while you use it. */
class Dial : public juce::Slider
{
public:
    Dial (KingProcessor&, king::Id, const juce::String& shortName);
    void paint (juce::Graphics&) override;
    juce::String getTextFromValue (double) override { return proc.text (id); }
private:
    KingProcessor& proc; king::Id id; juce::String label; juce::SliderParameterAttachment link;
};
/** A button that is lit while its control has one value. */
class Choice : public juce::TextButton
{
public:
    Choice (KingProcessor&, king::Id, float value, const juce::String& text); bool look();
private:
    KingProcessor& proc; king::Id id; float v; bool was = false;
};

class Page : public juce::Component, protected juce::Timer
{
public:
    Page (KingProcessor&, const Skin&, const juce::String& title, std::function<void()> close);
    ~Page() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick() { timerCallback(); }
protected:
    virtual void place() = 0;  virtual void draw (juce::Graphics&) = 0;
    int px (float v) const { return juce::roundToInt (v * k); }
    juce::Rectangle<int> box (float x, float y, float w, float h) const { return { px (x), px (y), px (w), px (h) }; }       // the page is 1000 wide and 989 high
    void section (juce::Graphics&, float x, float y, float w, float h, const juce::String&);
    void timerCallback() override;
    Dial* dial (king::Id, const juce::String&); Choice* choice (king::Id, float, const juce::String&); juce::ComboBox* list (king::Id);
    KingProcessor& proc; const Skin& skin; PageLook look; juce::String title; juce::TextButton back { "DONE" }; juce::OwnedArray<Dial> dials; juce::OwnedArray<Choice> choices; juce::OwnedArray<juce::ComboBox> boxes; juce::OwnedArray<juce::ComboBoxParameterAttachment> links; float k = 1;
};

/** Twelve slots: a source, how much, a destination. Below: the extra sources. */
class MatrixPage : public Page
{
public:
    MatrixPage (KingProcessor&, const Skin&, std::function<void()> close); ~MatrixPage() override;
private:
    struct Amount : juce::Slider { using Slider::Slider; };
    void place() override; void draw (juce::Graphics&) override; void timerCallback() override;
    juce::OwnedArray<juce::Slider> amounts; juce::OwnedArray<juce::SliderParameterAttachment> amountLinks; juce::OwnedArray<juce::TextButton> clears; std::array<std::array<float, 48>, 3> trail {}; int trailAt = 0;
};

/** Both waves: family, shape, phase, octave, and how a note starts. */
class WavesPage : public Page
{
public:
    WavesPage (KingProcessor&, const Skin&, std::function<void()> close);
private:
    void place() override; void draw (juce::Graphics&) override; int perWave = 0;
};
