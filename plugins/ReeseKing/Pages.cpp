#include "Pages.h"
using juce::String; using juce::Colour; using namespace king;
static const Colour ink (0xffe6dccb);

void PageLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider& s)
{
    const auto c = juce::Rectangle<int> (x, y, w, h).toFloat().getCentre(); const float r = (float) juce::jmin (w, h) * .36f, a0 = juce::degreesToRadians (-135.f), sweep = juce::degreesToRadians (270.f); const bool centre = s.getMinimum() < 0 && s.getMaximum() > 0;
    juce::Path back, lit; back.addCentredArc (c.x, c.y, r * 1.28f, r * 1.28f, 0, a0, a0 + sweep, true); g.setColour (Colour (0xff070708)); g.strokePath (back, juce::PathStrokeType (r * .2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float from = centre ? .5f : 0; lit.addCentredArc (c.x, c.y, r * 1.28f, r * 1.28f, 0, a0 + sweep * juce::jmin (from, pos), a0 + sweep * juce::jmax (from, pos) + .001f, true); g.setColour (skin->soft.withAlpha (.35f)); g.strokePath (lit, juce::PathStrokeType (r * .3f)); g.setColour (skin->glow); g.strokePath (lit, juce::PathStrokeType (r * .1f));
    g.setGradientFill (juce::ColourGradient::vertical (Colour (0xff4a474a), c.y - r, Colour (0xff141315), c.y + r)); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2); g.setGradientFill (juce::ColourGradient::vertical (Colour (0xff2c2a2d), c.y - r, Colour (0xff1c1b1d), c.y + r)); g.fillEllipse (c.x - r * .78f, c.y - r * .78f, r * 1.56f, r * 1.56f); g.setColour (brand::gold.withAlpha (s.hasKeyboardFocus (true) ? 1.f : .4f)); g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, s.hasKeyboardFocus (true) ? 2.4f : 1.1f);
    const float a = a0 + sweep * pos; const juce::Point<float> d (std::sin (a), -std::cos (a)); g.setColour (skin->glow); g.drawLine ({ c + d * r * .3f, c + d * r * .92f }, r * .14f);
}
void PageLook::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    const auto r = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (1, (float) h * .16f); g.setColour (Colour (0xff070708)); g.fillRoundedRectangle (r, 3); const float mid = r.getCentreX(), at = juce::jlimit (r.getX(), r.getRight(), pos); g.setColour (skin->soft.withAlpha (.75f)); g.fillRect (juce::Rectangle<float> (juce::jmin (mid, at), r.getY() + 2, std::fabs (at - mid), r.getHeight() - 4)); g.setColour (skin->glow); g.fillRect (at - 1.5f, r.getY() + 1, 3.f, r.getHeight() - 2);
    g.setColour (brand::gold.withAlpha (s.hasKeyboardFocus (true) ? 1.f : .35f)); g.drawRoundedRectangle (r, 3, s.hasKeyboardFocus (true) ? 2.f : 1.f); g.setFont (brand::label (r.getHeight() * .72f)); g.setColour (juce::Colours::white.withAlpha (.92f)); g.drawText (s.getTextFromValue (s.getValue()), r, juce::Justification::centred);
}
void PageLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b)
{
    const auto r = juce::Rectangle<int> (w, h).toFloat().reduced (1); const bool idle = b.getSelectedItemIndex() <= 0 && b.getProperties()["off"]; g.setColour (Colour (0xff0b0a0b)); g.fillRoundedRectangle (r, 4); g.setColour (brand::gold.withAlpha (b.hasKeyboardFocus (true) ? 1.f : idle ? .22f : .5f)); g.drawRoundedRectangle (r, 4, b.hasKeyboardFocus (true) ? 2.f : 1.2f);
    b.setColour (juce::ComboBox::textColourId, idle ? ink.withAlpha (.4f) : ink); juce::Path t; const float s = (float) h * .14f, cx = (float) w - (float) h * .4f, cy = (float) h * .52f; t.addTriangle (cx - s, cy - s * .6f, cx + s, cy - s * .6f, cx, cy + s * .8f); g.setColour (skin->glow.withAlpha (idle ? .4f : 1.f)); g.fillPath (t);
}

Dial::Dial (KingProcessor& p, Id i, const String& n) : Slider (RotaryVerticalDrag, NoTextBox), proc (p), id (i), label (n), link (*p.param (i), *this)
{
    setTitle (defs()[(size_t) i].name); setDoubleClickReturnValue (true, defs()[(size_t) i].def); setWantsKeyboardFocus (true); setMouseDragSensitivity (180); setTooltip (defs()[(size_t) i].name);
}
void Dial::paint (juce::Graphics& g)
{
    auto r = getLocalBounds(); const auto t = r.removeFromBottom (r.getHeight() / 5); getLookAndFeel().drawRotarySlider (g, r.getX(), r.getY(), r.getWidth(), r.getHeight(), (float) valueToProportionOfLength (getValue()), 0, 0, *this);
    const bool live = isMouseOverOrDragging() || hasKeyboardFocus (true); g.setFont (brand::label ((float) t.getHeight() * .95f)); g.setColour (live ? juce::Colours::white : ink); g.drawFittedText (live ? proc.text (id).toUpperCase() : label, t.expanded (8, 0), juce::Justification::centred, 1, .6f);
}
Choice::Choice (KingProcessor& p, Id i, float value, const String& t) : TextButton (t), proc (p), id (i), v (value) { setTitle (String (defs()[(size_t) i].name) + ": " + t); setMouseClickGrabsKeyboardFocus (false); onClick = [this] { if (defs()[(size_t) id].kind == Kind::onoff) proc.set (id, proc.value (id) > .5f ? 0.f : 1.f); else proc.set (id, v); look(); }; look(); }
bool Choice::look() { const bool on = std::fabs (proc.value (id) - v) < .5f; if (on == was) return false; was = on; getProperties().set ("main", on); setToggleState (on, juce::dontSendNotification); repaint(); return true; }

//== Shared =====================================================================
Page::Page (KingProcessor& p, const Skin& s, const String& t, std::function<void()> close) : proc (p), skin (s), title (t)
{
    look.skin = &s; look.setColour (juce::PopupMenu::backgroundColourId, Colour (0xff151516)); look.setColour (juce::PopupMenu::textColourId, skin.text); look.setColour (juce::PopupMenu::highlightedBackgroundColourId, skin.soft.withMultipliedBrightness (.45f)); look.setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white); setLookAndFeel (&look);
    setTitle (t); setFocusContainerType (FocusContainerType::keyboardFocusContainer); back.getProperties().set ("main", true); back.onClick = std::move (close); addAndMakeVisible (back); startTimerHz (30);
}
Page::~Page() { stopTimer(); setLookAndFeel (nullptr); }
Dial* Page::dial (Id i, const String& n) { auto* d = dials.add (new Dial (proc, i, n)); addAndMakeVisible (d); return d; }
Choice* Page::choice (Id i, float v, const String& t) { auto* c = choices.add (new Choice (proc, i, v, t)); addAndMakeVisible (c); return c; }
juce::ComboBox* Page::list (Id i)
{
    auto* b = boxes.add (new juce::ComboBox()); const auto& d = defs()[(size_t) i]; b->addItemList (juce::StringArray::fromTokens (d.choices, "|", ""), 1); b->setTitle (d.name); b->setWantsKeyboardFocus (true); b->setScrollWheelEnabled (false); addAndMakeVisible (b); links.add (new juce::ComboBoxParameterAttachment (*proc.param (i), *b)); return b;
}
void Page::timerCallback() { for (auto* c : choices) c->look(); }
void Page::section (juce::Graphics& g, float x, float y, float w, float h, const String& t)
{
    const auto r = box (x, y, w, h).toFloat(); g.setGradientFill (juce::ColourGradient::vertical (Colour (0xff1e1c1f), r.getY(), Colour (0xff151416), r.getBottom())); g.fillRoundedRectangle (r, 7 * k); g.setColour (brand::gold.withAlpha (.42f)); g.drawRoundedRectangle (r, 7 * k, 1.4f * k); g.setFont (brand::label (25 * k)); g.setColour (brand::gold); g.drawText (t, box (x + 16, y + 9, w - 32, 28), juce::Justification::centredLeft);
}
void Page::paint (juce::Graphics& g)
{
    brand::plate (g, getLocalBounds().toFloat().reduced (5 * k), skin, k); brand::crown (g, { 32 * k, 20 * k, 56 * k, 58 * k }, brand::gold.brighter (.4f), brand::oldGold); g.setFont (brand::stencil (38 * k)); g.setColour (brand::gold); g.drawText (title, juce::Rectangle<float> (102 * k, 26 * k, 460 * k, 46 * k), juce::Justification::centredLeft); draw (g);
}
void Page::resized() { k = (float) getWidth() / 1000; back.setBounds (box (800, 26, 168, 48)); place(); }

//== Matrix =====================================================================
MatrixPage::MatrixPage (KingProcessor& p, const Skin& s, std::function<void()> close) : Page (p, s, "MATRIX", std::move (close))
{
    for (int i = 0; i < kSlots; ++i)
    {
        const Id src = (Id) (m1s + i * 3), dst = (Id) (m1d + i * 3), amt = (Id) (m1a + i * 3); list (src)->getProperties().set ("off", true); auto* a = amounts.add (new Amount (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox)); a->setTitle (defs()[(size_t) amt].name); a->setDoubleClickReturnValue (true, 0); a->setWantsKeyboardFocus (true); a->setScrollWheelEnabled (false); addAndMakeVisible (a);
        amountLinks.add (new juce::SliderParameterAttachment (*proc.param (amt), *a)); a->textFromValueFunction = [] (double v) { return (v > 0 ? "+" : "") + String (juce::roundToInt (v * 100)) + "%"; }; list (dst)->getProperties().set ("off", true);
        auto* c = clears.add (new juce::TextButton ("X")); c->setTitle ("Clear slot " + String (i + 1)); c->onClick = [this, src, dst, amt] { proc.set (src, 0); proc.set (dst, 0); proc.set (amt, 0); }; addAndMakeVisible (c);
    }
    dial (l2rate, "RATE"); dial (l3rate, "RATE"); list (l2shape); list (l3shape); choice (l2sync, 1, "SYNC"); choice (l3sync, 1, "SYNC"); dial (ea, "A"); dial (ed, "D"); dial (es, "S"); dial (er, "R"); for (int i = 0; i < 4; ++i) dial ((Id) (mac1 + i), "MACRO " + String (i + 1)); proc.engine.viewWanted = true;
}
MatrixPage::~MatrixPage() { proc.engine.viewWanted = false; }
void MatrixPage::place()
{
    for (int i = 0; i < kSlots; ++i) { const float x = i < 6 ? 34.f : 508.f, y = 100.f + (float) (i % 6) * 53; boxes[i * 2]->setBounds (box (x + 32, y, 140, 42)); amounts[i]->setBounds (box (x + 176, y, 104, 42)); boxes[i * 2 + 1]->setBounds (box (x + 284, y, 138, 42)); clears[i]->setBounds (box (x + 426, y + 5, 32, 32)); }
    for (int j = 0; j < 2; ++j) { const float x = j == 0 ? 34.f : 270.f; dials[j]->setBounds (box (x + 120, 678, 92, 112)); boxes[kSlots * 2 + j]->setBounds (box (x + 14, 684, 102, 40)); choices[j]->setBounds (box (x + 14, 736, 102, 40)); }
    for (int j = 0; j < 4; ++j) dials[2 + j]->setBounds (box (514.f + (float) j * 112, 678, 106, 112)); for (int j = 0; j < 4; ++j) dials[6 + j]->setBounds (box (50.f + (float) j * 124, 836, 116, 128));
}
void MatrixPage::timerCallback()
{
    Page::timerCallback(); trailAt = (trailAt + 1) % 48; for (int i = 0; i < 3; ++i) trail[(size_t) i][(size_t) trailAt] = proc.engine.viewSource[(size_t) (srcLfo1 + i)].load(); for (int i = 0; i < kSlots; ++i) repaint (box (i < 6 ? 34.f : 508.f, 100.f + (float) (i % 6) * 53, 30, 42)); repaint (box (34, 424, 934, 200)); if (! amounts.isEmpty()) for (int i = 0; i < kSlots; ++i) { const bool off = proc.value ((Id) (m1s + i * 3)) < .5f && proc.value ((Id) (m1d + i * 3)) < .5f; if (clears[i]->isVisible() == off) clears[i]->setVisible (! off); }
}
void MatrixPage::draw (juce::Graphics& g)
{
    for (int i = 0; i < kSlots; ++i)      // a small live meter beside every slot
    {
        const auto r = box (i < 6 ? 34.f : 508.f, 100.f + (float) (i % 6) * 53, 26, 42).toFloat(); const int s = juce::roundToInt (proc.value ((Id) (m1s + i * 3))); g.setColour (Colour (0xff070708)); g.fillRoundedRectangle (r, 3); if (s == 0) { g.setColour (ink.withAlpha (.35f)); g.setFont (brand::label (20 * k)); g.drawText (String (i + 1), r, juce::Justification::centred); continue; }
        const float v = juce::jlimit (-1.f, 1.f, proc.engine.viewSource[(size_t) s].load()); g.setColour (skin.glow); if (bipolar (s)) g.fillRect (r.reduced (3 * k, 0).withTop (r.getCentreY() - juce::jmax (0.f, v) * r.getHeight() * .46f).withBottom (r.getCentreY() + juce::jmax (0.f, -v) * r.getHeight() * .46f + 1)); else g.fillRect (r.reduced (3 * k, 2 * k).withTop (r.getBottom() - 2 * k - juce::jmax (1.f, v * (r.getHeight() - 4 * k))));
    }
    static const char* const tags[] { "", "LFO 1", "LFO 2", "LFO 3", "FILTER", "AMP", "MOD E", "VEL", "KEY", "WHEEL", "TOUCH", "RND", "CROWN", "SEQ", "M 1", "M 2", "M 3", "M 4" }; static_assert (std::size (tags) == sources);
    section (g, 34, 424, 934, 200, "SOURCES, LIVE"); const int n = sources - 1; const float w = 906.f / (float) n;
    for (int s = 1; s <= n; ++s)
    {
        const auto r = box (48 + w * (float) (s - 1), 468, w - 8, 108).toFloat(); const float v = juce::jlimit (-1.f, 1.f, proc.engine.viewSource[(size_t) s].load()); bool used = false; for (int i = 0; i < kSlots; ++i) used |= juce::roundToInt (proc.value ((Id) (m1s + i * 3))) == s; g.setColour (Colour (0xff070708)); g.fillRoundedRectangle (r, 3); g.setColour (skin.glow.withAlpha (used ? 1.f : .4f));
        if (s <= srcLfo3) { juce::Path p; for (int i = 0; i < 48; ++i) { const float y = r.getCentreY() - trail[(size_t) (s - 1)][(size_t) ((trailAt + 1 + i) % 48)] * r.getHeight() * .42f, x = r.getX() + 3 * k + (r.getWidth() - 6 * k) * (float) i / 47; if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y); } g.strokePath (p, juce::PathStrokeType (2 * k)); }
        else if (bipolar (s)) g.fillRect (r.reduced (8 * k, 0).withTop (r.getCentreY() - juce::jmax (0.f, v) * r.getHeight() * .46f).withBottom (r.getCentreY() + juce::jmax (0.f, -v) * r.getHeight() * .46f + 2 * k)); else g.fillRect (r.reduced (8 * k, 3 * k).withTop (r.getBottom() - 3 * k - juce::jmax (1.5f * k, v * (r.getHeight() - 6 * k))));
        g.setFont (brand::label (18 * k)); g.setColour (used ? juce::Colours::white : ink.withAlpha (.6f)); g.drawFittedText (tags[s], box (45 + w * (float) (s - 1), 578, w - 2, 38), juce::Justification::centred, 2, .7f);
    }
    section (g, 34, 634, 226, 168, "LFO 2"); section (g, 270, 634, 226, 168, "LFO 3"); section (g, 506, 634, 462, 168, "MOD ENVELOPE"); section (g, 34, 812, 520, 156, "");
    section (g, 564, 812, 404, 156, "HOW IT WORKS"); g.setFont (brand::label (19 * k)); g.setColour (ink.withAlpha (.85f)); g.drawFittedText ("Pick a source, a destination and an amount. Or right-click any knob on the panel and choose \"Modulate with\". Automate the four macros in your DAW.", box (580, 850, 374, 110), juce::Justification::topLeft, 5, .8f);
}

//== Waves ======================================================================
WavesPage::WavesPage (KingProcessor& p, const Skin& s, std::function<void()> close) : Page (p, s, "WAVES", std::move (close))
{
    const auto fams = juce::StringArray::fromTokens (kFamilies, "|", ""); perWave = fams.size(); for (Id f : { fam1, fam2 }) for (int i = 0; i < fams.size(); ++i) choice (f, (float) i, fams[i].toUpperCase());
    dial (w1, "SHAPE"); dial (ph1, "PHASE"); dial (oct1, "OCTAVE"); dial (w2, "SHAPE"); dial (ph2, "PHASE"); dial (oct2, "OCTAVE"); dial (mix, "MIX"); dial (voices, "VOICES"); dial (spread, "SPREAD"); dial (drift, "DRIFT"); dial (ensemble, "ENSEMBLE"); int n = 0; for (auto& t : juce::StringArray::fromTokens (kPhaseModes, "|", "")) choice (phmode, (float) n++, t.toUpperCase());
}
void WavesPage::place()
{
    for (int w = 0; w < 2; ++w)
    {
        const float y = w == 0 ? 96.f : 452.f; for (int i = 0; i < perWave; ++i) choices[w * perWave + i]->setBounds (box (48.f + (float) (i % 7) * 130, y + 48 + (float) (i / 7) * 46, 124, 40)); for (int j = 0; j < 3; ++j) dials[w * 3 + j]->setBounds (box (600.f + (float) j * 118, y + 162, 112, 150));
    }
    for (int j = 0; j < 5; ++j) dials[6 + j]->setBounds (box (42.f + (float) j * 92, 838, 90, 130)); for (int j = 0; j < 3; ++j) choices[perWave * 2 + j]->setBounds (box (542.f + (float) j * 138, 862, 130, 46));
}
void WavesPage::draw (juce::Graphics& g)
{
    for (int w = 0; w < 2; ++w)
    {
        const float y = w == 0 ? 96.f : 452.f; section (g, 34, y, 934, 346, "WAVE " + String (w + 1)); const auto r = box (48, y + 146, 530, 184).toFloat(); g.setColour (Colour (0xff070708)); g.fillRoundedRectangle (r, 5 * k); g.setColour (brand::gold.withAlpha (.5f)); g.drawRoundedRectangle (r, 5 * k, 1.5f * k); g.setColour (ink.withAlpha (.12f)); g.fillRect (r.getX(), r.getCentreY(), r.getWidth(), 1.f);
        juce::Path p; const int f = juce::roundToInt (proc.value (w == 0 ? fam1 : fam2)); const float sh = proc.value (w == 0 ? w1 : w2), at = proc.value (w == 0 ? ph1 : ph2); float top = .5f; for (int i = 0; i < 400; ++i) top = juce::jmax (top, std::fabs (Tables::get().look (f, sh, (float) i / 400))); for (int i = 0; i <= 400; ++i) { const float t = (float) i / 400, v = Tables::get().look (f, sh, t * 2 + at + 1) / top; const float x = r.getX() + 8 * k + t * (r.getWidth() - 16 * k), yy = r.getCentreY() - v * r.getHeight() * .42f; if (i == 0) p.startNewSubPath (x, yy); else p.lineTo (x, yy); }
        g.setColour (skin.soft.withAlpha (.2f)); g.strokePath (p, juce::PathStrokeType (10 * k, juce::PathStrokeType::curved)); g.setColour (skin.glow); g.strokePath (p, juce::PathStrokeType (2.6f * k, juce::PathStrokeType::curved));
    }
    section (g, 34, 808, 474, 164, ""); section (g, 518, 808, 450, 164, "A NOTE STARTS"); static const char* const help[] { "Every note starts the same way: the tightest punch.", "The waves keep running in time with the song.", "Every note starts somewhere else, like an old analog." }; g.setFont (brand::label (19 * k)); g.setColour (ink.withAlpha (.85f)); g.drawFittedText (help[juce::jlimit (0, 2, juce::roundToInt (proc.value (phmode)))], box (542, 914, 410, 46), juce::Justification::centredLeft, 2, .8f);
}
