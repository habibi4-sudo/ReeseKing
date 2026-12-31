#include "PluginEditor.h"
#include <BinaryData.h>
using juce::String; using juce::Colour; using namespace king;

const std::vector<Skin>& skins()
{
    // name (its artwork is assets/skins/<name>_*), light, glow around the light, text on screens, true = pale knobs (they get a dark slot behind the pointer)
    static const std::vector<Skin> s {
        { "Oxblood", Colour (0xffff5a40), Colour (0xffff2a12), Colour (0xfff2dcc0) },
        { "Porcelain", Colour (0xff5a9bff), Colour (0xff1f63ff), Colour (0xffe6eefc) },
        { "Verdigris", Colour (0xffffa347), Colour (0xffff7a14), Colour (0xfff6e6c8) },
        { "Warehouse", Colour (0xffa8ec48), Colour (0xff74d010), Colour (0xffeef2e6) },
        { "Carbon", Colour (0xffffc52e), Colour (0xfff0a000), Colour (0xfff6f0de) },
        { "Walnut", Colour (0xffffb066), Colour (0xfff07a20), Colour (0xfff6e8cc) },
        { "Marble", Colour (0xffffdba8), Colour (0xffe0a860), Colour (0xfff8ecd2), true },
        { "Magma", Colour (0xffff7a30), Colour (0xffff3c04), Colour (0xfff8e2d0) },
        { "Glacier", Colour (0xff5fd2ff), Colour (0xff10a0f0), Colour (0xffe4f6ff), true },
        { "Amethyst", Colour (0xffc98aff), Colour (0xff8a30ff), Colour (0xfff8e4ee) },
        { "Vapor", Colour (0xffff6ac4), Colour (0xffff1c98), Colour (0xffd4faff), true },
        { "Midas", Colour (0xffffd98a), Colour (0xffe8a838), Colour (0xfffbe9c0), true },
        { "Camo", Colour (0xffff5046), Colour (0xfff02014), Colour (0xffece6c8) },
        { "Chrome", Colour (0xffd8efff), Colour (0xff86b8e8), Colour (0xffeef5fc) },
        { "Bubblegum", Colour (0xffff7ab0), Colour (0xffff2f80), Colour (0xffffeef4), true },
        { "Scrapyard", Colour (0xff4ff0c0), Colour (0xff10b890), Colour (0xffece4d2) },
        { "Serpent", Colour (0xff6cf58c), Colour (0xff18c848), Colour (0xffeef0cc) },
        { "Nebula", Colour (0xff7cbcff), Colour (0xff3a78ff), Colour (0xffe8eeff) },
        { "Blueprint", Colour (0xffd4e8ff), Colour (0xff6cacf4), Colour (0xfff0f6ff) },
    };
    return s;
}
static juce::Image picture (const String& name) { int n = 0; const auto* d = BinaryData::getNamedResource (name.toRawUTF8(), n); return d != nullptr ? juce::ImageFileFormat::loadFrom (d, (size_t) n) : juce::Image(); }

/** Shrinks by averaging, so fine edges stay smooth at any window size. */
static juce::Image resample (const juce::Image& in, int w, int h)
{
    if (w >= in.getWidth()) return in.rescaled (w, h, juce::Graphics::highResamplingQuality);
    const auto src = in.convertedToFormat (juce::Image::ARGB); juce::Image out (juce::Image::ARGB, w, h, false); const int sw = src.getWidth(), sh = src.getHeight();
    std::vector<float> mid ((size_t) (w * sh * 4)); const juce::Image::BitmapData a (src, juce::Image::BitmapData::readOnly); juce::Image::BitmapData b (out, juce::Image::BitmapData::writeOnly);
    auto pass = [] (int n, int m, auto&& read, auto&& write) { const float r = (float) n / (float) m; for (int i = 0; i < m; ++i) { const float from = (float) i * r, to = from + r; float s[4] {}, sum = 0; for (int j = (int) from; j < std::min (n, (int) std::ceil (to)); ++j) { const float k = std::min (to, (float) j + 1) - std::max (from, (float) j); sum += k; for (int c = 0; c < 4; ++c) s[c] += k * read (j, c); } for (int c = 0; c < 4; ++c) write (i, c, s[c] / sum); } };
    for (int y = 0; y < sh; ++y) { const auto* l = a.getLinePointer (y); auto* o = mid.data() + (size_t) (y * w * 4); pass (sw, w, [l] (int i, int c) { return (float) l[i * 4 + c]; }, [o] (int i, int c, float v) { o[i * 4 + c] = v; }); }
    for (int x = 0; x < w; ++x) pass (sh, h, [&] (int i, int c) { return mid[(size_t) ((i * w + x) * 4 + c)]; }, [&] (int i, int c, float v) { b.getLinePointer (i)[x * 4 + c] = (juce::uint8) (v + .5f); });
    return out;
}
static juce::Rectangle<float> rect (const float* r) { return { r[0], r[1], r[2], r[3] }; }

/** Lies invisibly over a control. The keyboard and screen readers find the control through it: Tab to walk, arrows to change, Enter to switch. */
struct ControlHandle : juce::Component
{
    KingProcessor& proc; int id; std::function<void()> press;
    ControlHandle (KingProcessor& p, int i, std::function<void()> f) : proc (p), id (i), press (std::move (f)) { setInterceptsMouseClicks (false, false); setWantsKeyboardFocus (true); setTitle (id >= 0 ? String (defs()[(size_t) id].name) : String ("Edit sequencer ") + (id == -1 ? "notes" : id == -2 ? "velocity" : "length")); }
    bool onOff() const { return id < 0 || defs()[(size_t) id].kind == Kind::onoff; }
    void flip() { if (id < 0) press(); else proc.set ((Id) id, proc.value ((Id) id) > .5f ? 0.f : 1.f); }
    void nudge (float by) { const auto& d = defs()[(size_t) id]; if (d.kind == Kind::choice || d.kind == Kind::whole) proc.set ((Id) id, proc.value ((Id) id) + (by > 0 ? 1.f : -1.f)); else if (id == beat && proc.value (beatmode) < .5f) proc.set (beat, (float) (beatIndex (proc.value (beat)) + (by > 0 ? 1 : -1)) / 7.f); else { auto* p = proc.param ((Id) id); p->beginChangeGesture(); p->setValueNotifyingHost (juce::jlimit (0.f, 1.f, p->getValue() + by)); p->endChangeGesture(); } if (auto* h = getAccessibilityHandler()) h->notifyAccessibilityEvent (juce::AccessibilityEvent::valueChanged); }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (onOff()) { if (k == juce::KeyPress::returnKey) { flip(); return true; } return false; } const float s = k.getModifiers().isShiftDown() ? .002f : .02f; const int c = k.getKeyCode();
        if (c == juce::KeyPress::upKey || c == juce::KeyPress::rightKey) nudge (s); else if (c == juce::KeyPress::downKey || c == juce::KeyPress::leftKey) nudge (-s); else if (c == juce::KeyPress::pageUpKey) nudge (.1f); else if (c == juce::KeyPress::pageDownKey) nudge (-.1f); else if (c == juce::KeyPress::homeKey) proc.set ((Id) id, defs()[(size_t) id].def); else return false; return true;
    }
    void focusGained (FocusChangeType) override { repaint(); } void focusLost (FocusChangeType) override { repaint(); }
    void paint (juce::Graphics& g) override { if (hasKeyboardFocus (false)) { g.setColour (juce::Colours::white); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1), 5, 2); } }
    struct Value : juce::AccessibilityValueInterface
    {
        ControlHandle& h; explicit Value (ControlHandle& x) : h (x) {} bool isReadOnly() const override { return false; } double getCurrentValue() const override { return h.proc.value ((Id) h.id); } void setValue (double v) override { h.proc.set ((Id) h.id, (float) v); } AccessibleValueRange getRange() const override { const auto& d = defs()[(size_t) h.id]; return { { d.lo, d.hi }, d.kind == Kind::choice || d.kind == Kind::whole ? 1.0 : (d.hi - d.lo) / 100.0 }; } String getCurrentValueAsString() const override { return h.proc.text ((Id) h.id); } void setValueAsString (const String& s) override { setValue (s.getDoubleValue()); }
    };
    struct Switch : juce::AccessibilityHandler { ControlHandle& h; explicit Switch (ControlHandle& x) : AccessibilityHandler (x, juce::AccessibilityRole::toggleButton, juce::AccessibilityActions().addAction (juce::AccessibilityActionType::press, [&x] { x.flip(); }).addAction (juce::AccessibilityActionType::toggle, [&x] { x.flip(); })), h (x) {} juce::AccessibleState getCurrentState() const override { auto s = AccessibilityHandler::getCurrentState().withCheckable(); return h.id >= 0 && h.proc.value ((Id) h.id) > .5f ? s.withChecked() : s; } };
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override { if (onOff()) return std::make_unique<Switch> (*this); return std::make_unique<juce::AccessibilityHandler> (*this, juce::AccessibilityRole::slider, juce::AccessibilityActions(), juce::AccessibilityHandler::Interfaces { std::make_unique<Value> (*this) }); }
};

//== Window =====================================================================
KingEditor::KingEditor (KingProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look); setOpaque (true); setSkin (proc.skin);
    limits.setFixedAspectRatio ((double) layout::W / layout::H); limits.setSizeLimits (500, 600, 1600, 1920); setConstrainer (&limits); setResizable (true, true);
    if (proc.uiScale <= 0) { int h = 900; if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) h = juce::jlimit (640, 960, juce::roundToInt ((float) d->userBounds.getHeight() * .84f)); proc.uiScale = (float) h / (float) layout::H; }
    setSize (juce::roundToInt (layout::W * proc.uiScale), juce::roundToInt (layout::H * proc.uiScale)); setWantsKeyboardFocus (proc.wrapperType == juce::AudioProcessor::wrapperType_Standalone); startTimerHz (30);
    setMouseClickGrabsKeyboardFocus (false);      // a click must not take the typing keys away from the DAW
    for (auto& c : layout::controls) { auto* h = handles.add (new ControlHandle (proc, c.id, c.id < 0 ? std::function<void()> ([this, l = -c.id - 1] { lane = l; repaint(); }) : std::function<void()>())); addAndMakeVisible (h); } addAndMakeVisible (handles.add (new ControlHandle (proc, beat, {}))); resized();
    // The license window opens by itself when the trial is over, and once on a new computer
    using S = ocr::LicenseClient::State; const auto st = proc.license.getState(); const auto seenIt = proc.license.getConfig().folder.getChildFile ("welcomed"); if (st == S::TrialExpired || (st == S::Trial && ! seenIt.existsAsFile())) { showLicense(); seenIt.getParentDirectory().createDirectory(); seenIt.create(); }
}
KingEditor::~KingEditor() { stopTimer(); page.reset(); picker.reset(); browser.reset(); card.reset(); playKey (-1); setLookAndFeel (nullptr); }
void KingEditor::resized() { scale = (float) getWidth() / (float) layout::W; proc.uiScale = scale; artW = 0; if (card != nullptr) card->setBounds (getLocalBounds()); if (picker != nullptr) picker->setBounds ((R (120, 205, 1360, 1345) * scale).toNearestInt()); if (browser != nullptr) browser->setBounds ((R (120, 205, 1360, 1345) * scale).toNearestInt()); if (page != nullptr) page->setBounds ((R (120, 205, 1360, 1345) * scale).toNearestInt());
    for (int i = 0; i < handles.size(); ++i) { if (i == handles.size() - 1) { handles[i]->setBounds ((R (layout::crown.x, layout::crown.y, 0, 0).expanded (layout::crown.r * 1.4f) * scale).toNearestInt()); break; } const auto& c = layout::controls[i]; handles[i]->setBounds ((c.type >= layout::vfader ? R (juce::Point<float> (c.x, c.y), juce::Point<float> (c.bx, c.by)).expanded (24) : c.type == layout::led ? R (c.x - 14, c.y - 15, c.hit, 30) : R (c.x, c.y, 0, 0).expanded (c.rb * 1.45f)).operator* (scale).toNearestInt()); } }
void KingEditor::setSkin (const String& name)
{
    skin = &skins()[0]; for (auto& s : skins()) if (name == s.name) skin = &s; look.skin = skin; proc.skin = skin->name; const auto n = String (skin->name).toLowerCase();
    panelArt = picture (n + "_panel_jpg"); crownArt = picture (n + "_crown_jpg"); capV = picture (n + "_vcap_png"); capH = picture (n + "_hcap_png"); artW = 0;
    look.setColour (juce::PopupMenu::backgroundColourId, Colour (0xff151516)); look.setColour (juce::PopupMenu::textColourId, skin->text); look.setColour (juce::PopupMenu::headerTextColourId, skin->glow); look.setColour (juce::PopupMenu::highlightedBackgroundColourId, skin->soft.withMultipliedBrightness (.45f)); look.setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white); repaint();
}
void KingEditor::showLicense()
{
    juce::Component::SafePointer<KingEditor> sp (this); card = std::make_unique<LicenseCard> (proc.license, *skin, look, [sp] { juce::MessageManager::callAsync ([sp] { if (sp != nullptr) sp->card.reset(); }); }); addAndMakeVisible (*card); card->setBounds (getLocalBounds());
}

void KingEditor::showBanks (const String& open)
{
    juce::Component::SafePointer<KingEditor> sp (this); browser.reset(); picker.reset(); page.reset(); pageIs = 3; page = std::make_unique<BankPage> (proc, *skin, open, [sp] { if (sp != nullptr) sp->repaint(); }, [sp] { juce::MessageManager::callAsync ([sp] { if (sp != nullptr) sp->showPage (0); }); }); addAndMakeVisible (*page); resized();
}
void KingEditor::askImport()
{
    juce::Component::SafePointer<KingEditor> sp (this); chooser = std::make_unique<juce::FileChooser> ("Import expansion banks", juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads"), String ("*") + banks::ending);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [sp] (const juce::FileChooser& c) { if (sp == nullptr || c.getResults().isEmpty()) return; juce::StringArray f; for (auto& x : c.getResults()) f.add (x.getFullPathName()); sp->importBanks (f); });
}
void KingEditor::importBanks (const juce::StringArray& f)
{
    String id, error; int n = 0; for (auto& x : f) { String one; if (const auto e = banks::install (juce::File (x), one); e.isEmpty()) { ++n; id = one; } else error << (error.isEmpty() ? "" : "\n") << e; }
    if (n > 0) { browser.reset(); showBrowser(); browser->show ("#" + id, {}, {}); const int i = banks::indexOf (id); readout = n == 1 && i >= 0 ? "IMPORTED: " + String ((int) banks::installed()[(size_t) i].sounds.size()) + " SOUNDS" : String (n) + " BANKS IMPORTED"; readoutFor = 90; }
    if (error.isNotEmpty() && juce::Desktop::getInstance().getDisplays().getPrimaryDisplay() != nullptr) { juce::PopupMenu m; m.setLookAndFeel (&look); m.addSectionHeader ("Not imported"); for (auto& l : juce::StringArray::fromLines (error)) m.addItem (l, true, false, [] {}); m.showMenuAsync ({}); } repaint();
}
void KingEditor::showPage (int which)
{
    juce::Component::SafePointer<KingEditor> sp (this); const bool same = page != nullptr && pageIs == which; page.reset(); pageIs = 0; if (same || which == 0) { repaint(); return; } browser.reset(); picker.reset(); pageIs = which;
    auto close = [sp] { juce::MessageManager::callAsync ([sp] { if (sp != nullptr) sp->showPage (0); }); }; if (which == 1) page = std::make_unique<MatrixPage> (proc, *skin, close); else page = std::make_unique<WavesPage> (proc, *skin, close); addAndMakeVisible (*page); resized();
}
void KingEditor::showBrowser()
{
    juce::Component::SafePointer<KingEditor> sp (this); if (browser != nullptr) { browser.reset(); return; } picker.reset(); page.reset();
    browser = std::make_unique<PresetBrowser> (proc, *skin, look, [sp] { if (sp != nullptr) sp->repaint(); }, [sp] { if (sp != nullptr) sp->savePreset(); }, [sp] { juce::MessageManager::callAsync ([sp] { if (sp != nullptr) sp->browser.reset(); }); }, [sp] { if (sp != nullptr) sp->askImport(); }, [sp] (const String& id) { juce::MessageManager::callAsync ([sp, id] { if (sp != nullptr) sp->showBanks (id); }); }); addAndMakeVisible (*browser); resized();
}

//== Drawing ====================================================================
void KingEditor::prepareArt (float px)
{
    const int w = juce::roundToInt ((float) getWidth() * px), h = juce::roundToInt ((float) getHeight() * px); if (w == artW || panelArt.isNull()) return; artW = w; panelNow = resample (panelArt, w, h);
    const float k = (float) w / (float) layout::W; const int cw = juce::roundToInt (layout::crownBox[2] * k), ch = juce::roundToInt (layout::crownBox[3] * k), fw = crownArt.getWidth() / 8; for (int i = 0; i < 8; ++i) crownNow[i] = resample (crownArt.getClippedImage ({ i * fw, 0, fw, crownArt.getHeight() }), cw, ch);
}
void KingEditor::paint (G& g)
{
    prepareArt (g.getInternalContext().getPhysicalPixelScaleFactor()); g.setImageResamplingQuality (G::mediumResamplingQuality); g.drawImage (panelNow, getLocalBounds().toFloat());
    g.addTransform (juce::AffineTransform::scale (scale)); const auto clip = g.getClipBounds().toFloat();
    if (clip.intersects (rect (layout::crownBox))) drawCrown (g);
    for (auto& s : layout::screens) if (clip.intersects (rect (s.r))) { G::ScopedSaveState st (g); drawScreen (g, s); }
    for (auto& c : layout::controls) { if (! clip.intersects (R (c.x, c.y, 0, 0).expanded (c.rb * 2 + 60))) continue; if (c.type == layout::knob) { drawKnob (g, c); if (reach[(size_t) c.id] != 0) drawModulation (g, c); } else if (c.type == layout::led) drawLed (g, c); else drawFader (g, c); }
    drawChips (g); if (clip.getBottom() > layout::keysTop) { drawKeys (g); drawWheels (g); drawLicenseLed (g); }
}
void KingEditor::line (G& g, const juce::Path& p, float w) { using J = juce::PathStrokeType; g.setColour (skin->soft.withAlpha (.18f)); g.strokePath (p, J (w * 4.2f, J::curved, J::rounded)); g.setColour (skin->glow); g.strokePath (p, J (w, J::curved, J::rounded)); }
void KingEditor::drawKnob (G& g, const layout::Control& c)
{
    const float v = proc.param ((Id) c.id)->getValue(), a0 = juce::degreesToRadians (-135.f), sweep = juce::degreesToRadians (270.f); const int lights = c.r > 34 ? 24 : 14; const auto kind = defs()[(size_t) c.id]; const bool centre = kind.lo < 0 && kind.hi > 0;
    for (int i = 0; i <= lights; ++i)
    {
        const float t = (float) i / (float) lights; const bool on = centre ? (v >= .5f ? t >= .5f - 1e-3f && t <= v + 1e-3f : t <= .5f + 1e-3f && t >= v - 1e-3f) : t <= v + 1e-3f; if (! on && ! skin->paleKnobs) continue;
        const float a = a0 + sweep * t; const juce::Point<float> d (std::sin (a), -std::cos (a)); const juce::Line<float> l (c.bx + d.x * c.rb * 1.16f, c.by + d.y * c.rb * 1.16f, c.bx + d.x * c.rb * 1.35f, c.by + d.y * c.rb * 1.35f);
        if (skin->paleKnobs) { g.setColour (Colour (0xff17181b)); g.drawLine (l, c.r > 34 ? 7.f : 6.f); if (! on) continue; }
        g.setColour (skin->soft.withAlpha (.28f)); g.drawLine (l, 7.f); g.setColour (skin->glow); g.drawLine (l, c.r > 34 ? 3.4f : 2.8f);
    }
    const float a = a0 + sweep * v; const juce::Point<float> d (std::sin (a), -std::cos (a)); const juce::Line<float> l (c.x + d.x * c.r * .28f, c.y + d.y * c.r * .28f, c.x + d.x * c.r * 1.02f, c.y + d.y * c.r * 1.02f);
    if (skin->paleKnobs) { juce::Path slot; slot.startNewSubPath (l.getStart()); slot.lineTo (l.getEnd()); g.setColour (Colour (0xff101114)); g.strokePath (slot, juce::PathStrokeType (juce::jmax (8.f, c.r * .4f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    g.setColour (skin->soft.withAlpha (.35f)); g.drawLine (l, c.r * .34f); g.setColour (skin->glow); g.drawLine (l, juce::jmax (3.2f, c.r * .16f)); g.setColour (juce::Colours::white.withAlpha (.5f)); g.drawLine (l, juce::jmax (1.f, c.r * .045f));
}
static const juce::Rectangle<float> matrixChip (424, 660, 150, 30), wavesChip (438, 283, 132, 30), arpChip (992, 660, 142, 30);
void KingEditor::drawChips (G& g)      // the two buttons that open the pages; drawn here, so every skin gets them
{
    int used = 0; for (int i = 0; i < kSlots; ++i) used += proc.value ((Id) (m1s + i * 3)) > .5f && proc.value ((Id) (m1d + i * 3)) > .5f;
    auto chip = [&] (R r, const String& t, bool on) { g.setGradientFill (juce::ColourGradient::vertical (Colour (0xff1c1b1d), r.getY(), Colour (0xff0b0a0b), r.getBottom())); g.fillRoundedRectangle (r, 6); g.setColour (on ? skin->glow : brand::gold.withAlpha (.75f)); g.drawRoundedRectangle (r, 6, 1.8f); g.setFont (font (21)); g.setColour (on ? skin->glow : Colour (0xfff2e6d2)); g.drawText (t, r, juce::Justification::centred); };
    chip (matrixChip, used > 0 ? "MATRIX  " + String (used) : String ("MATRIX"), used > 0); chip (arpChip, proc.value (arp) < .5f ? String ("ARP") : proc.text (arp).toUpperCase() + (proc.value (arpoct) > 1.5f ? " " + String (juce::roundToInt (proc.value (arpoct))) : String()), proc.value (arp) > .5f && proc.value (seqon) > .5f); chip (wavesChip, "WAVES", proc.value (fam1) > .5f || std::fabs (proc.value (fam2) - 1) > .5f);
}
/** How far the matrix can move a knob (thin arc), and where it has moved it right now (dot). */
void KingEditor::drawModulation (G& g, const layout::Control& c)
{
    const float v = proc.param ((Id) c.id)->getValue(), a0 = juce::degreesToRadians (-135.f), sweep = juce::degreesToRadians (270.f), by = reach[(size_t) c.id], r = c.rb * 1.52f; juce::Path p; const float to = juce::jlimit (0.f, 1.f, v + by); p.addCentredArc (c.bx, c.by, r, r, 0, a0 + sweep * std::min (v, to), a0 + sweep * std::max (v, to), true); g.setColour (juce::Colours::black.withAlpha (.6f)); g.strokePath (p, juce::PathStrokeType (6)); g.setColour (skin->text); g.strokePath (p, juce::PathStrokeType (2.6f));
    if (proc.engine.viewNotes.load() > 0) { const float a = a0 + sweep * juce::jlimit (0.f, 1.f, proc.engine.viewMod[(size_t) c.id].load()); const juce::Point<float> at (c.bx + std::sin (a) * r, c.by - std::cos (a) * r); g.setColour (skin->soft); g.fillEllipse (R (13, 13).withCentre (at)); g.setColour (juce::Colours::white); g.fillEllipse (R (7, 7).withCentre (at)); }
}
void KingEditor::drawFader (G& g, const layout::Control& c)
{
    const float v = proc.param ((Id) c.id)->getValue(); const juce::Point<float> a (c.x, c.y), b (c.bx, c.by), at = a + (b - a) * v; const bool tall = c.type == layout::vfader;
    g.setColour (Colour (0xff050506)); g.drawLine ({ a, b }, 9); g.setColour (skin->text.withAlpha (.14f)); g.drawLine ({ a.translated (tall ? 5.5f : 0, tall ? 0 : 5.5f), b.translated (tall ? 5.5f : 0, tall ? 0 : 5.5f) }, 1); g.setColour (skin->soft.withAlpha (.25f)); g.drawLine ({ a, at }, 12); g.setColour (skin->glow); g.drawLine ({ a, at }, 4);
    const auto& im = tall ? capV : capH; const auto r = R ((float) im.getWidth(), (float) im.getHeight()).withCentre (at); g.setColour (juce::Colours::black.withAlpha (.35f)); g.fillRoundedRectangle (r.reduced (r.getWidth() * .14f, r.getHeight() * .12f).translated (4, 7), 6); g.setOpacity (1); g.drawImage (im, r);
    const auto l = tall ? juce::Line<float> (at.x - 15, at.y, at.x + 15, at.y) : juce::Line<float> (at.x, at.y - 25, at.x, at.y + 25); g.setColour (skin->soft.withAlpha (.4f)); g.drawLine (l, 8); g.setColour (skin->glow); g.drawLine (l, 3.4f);
}
void KingEditor::drawLed (G& g, const layout::Control& c)
{
    const bool on = c.id < 0 ? lane == -c.id - 1 : proc.value ((Id) c.id) > .5f; const auto r = R (c.r * 2, c.r * 2).withCentre ({ c.x, c.y });
    if (on) { g.setGradientFill ({ skin->soft.withAlpha (.55f), c.x, c.y, skin->soft.withAlpha (0.f), c.x + c.r * 3.4f, c.y, true }); g.fillEllipse (r.expanded (c.r * 2.4f)); g.setColour (skin->glow); g.fillEllipse (r); g.setColour (juce::Colours::white.withAlpha (.55f)); g.fillEllipse (r.reduced (c.r * .55f).translated (-c.r * .15f, -c.r * .2f)); }
    else { g.setColour (Colour (0xff0c0c0d)); g.fillEllipse (r); g.setColour (skin->glow.withAlpha (.35f)); g.drawEllipse (r, 1.6f); }
}
void KingEditor::drawLicenseLed (G& g)      // gold when licensed, blinking red when the trial is over
{
    using S = ocr::LicenseClient::State; const auto st = proc.license.getState(); const auto* q = layout::licenseLed; const auto c = st == S::Licensed || st == S::DeveloperBuild ? Colour (0xffffd27a) : skin->glow; const bool on = st != S::TrialExpired || juce::Time::getMillisecondCounter() % 1000 < 500; if (! on) return;
    g.setGradientFill ({ c.withAlpha (.6f), q[0], q[1], c.withAlpha (0.f), q[0] + q[2] * 3.4f, q[1], true }); g.fillEllipse (R (q[2] * 6.8f, q[2] * 6.8f).withCentre ({ q[0], q[1] })); g.setColour (c); g.fillEllipse (R (q[2] * 2, q[2] * 2).withCentre ({ q[0], q[1] }));
}
void KingEditor::drawCrown (G& g)
{
    const float v = proc.value (beat), angle = v * 270; const int f = ((int) std::floor (std::fmod (angle, 30.f) / 3.75f + .5f)) % 8; g.setOpacity (1); if (crownNow[f].isValid()) g.drawImage (crownNow[f], rect (layout::crownBox));
    const auto& c = layout::crown; const float a = juce::degreesToRadians (-135.f + angle); const juce::Point<float> gem (c.x + std::sin (a) * c.r, c.y - std::cos (a) * c.r); const float gr = 17;
    g.setGradientFill ({ skin->soft.withAlpha (.75f), gem.x, gem.y, skin->soft.withAlpha (0.f), gem.x + gr * 3, gem.y, true }); g.fillEllipse (R (gr * 6, gr * 6).withCentre (gem)); g.setColour (skin->glow); g.fillEllipse (R (gr * 2, gr * 2).withCentre (gem)); g.setColour (juce::Colours::white.withAlpha (.6f)); g.fillEllipse (R (gr * .8f, gr * .6f).withCentre (gem.translated (-gr * .25f, -gr * .35f)));

    // the glass: two waves adding up, with the gap that is really playing
    const float gap = proc.engine.viewGap.load(), level = juce::jlimit (0.f, 1.f, proc.engine.viewPeak.load() * 2.5f), rx = c.gr * .86f, cy = c.gy - c.gr * .2f; juce::Path p;
    for (int i = 0; i <= 240; ++i) { const float x = (float) i / 120.f - 1, e = std::fabs (std::cos (juce::MathConstants<float>::pi * (gap * .5f + x * .85f))), y = e * std::sqrt (std::max (0.f, 1 - x * x)) * std::sin (x * 38) * c.gr * (.2f + .24f * level); if (i == 0) p.startNewSubPath (c.gx + x * rx, cy + y); else p.lineTo (c.gx + x * rx, cy + y); }
    line (g, p, 2.4f); static const char* const modes[] { "TEMPO SYNC", "FREE", "CLASSIC DETUNE" }; const int m = juce::roundToInt (proc.value (beatmode));
    g.setColour (skin->glow); g.setFont (font (42)); g.drawText (proc.text (beat).toUpperCase(), R (c.gr * 1.8f, 44).withCentre ({ c.gx, c.gy + c.gr * .4f }), juce::Justification::centred); g.setColour (skin->glow.withAlpha (.75f)); g.setFont (font (19)); g.drawText (m == 0 && proc.value (beatlock) > .5f ? "SONG LOCK" : modes[m], R (c.gr * 1.6f, 22).withCentre ({ c.gx, c.gy + c.gr * .68f }), juce::Justification::centred);
}
float KingEditor::filterShape (float hz) const
{
    const float w = hz / proc.value (cutoff), res = proc.value (bite), k = 2 - 1.93f * std::pow (res, .7f); auto den = [w] (float d) { return std::sqrt ((1 - w * w) * (1 - w * w) + d * d * w * w); };
    switch (juce::roundToInt (proc.value (ftype))) { case 0: return 1 / (den (1.848f - .9f * res) * den (std::max (.06f, .765f - .7f * res))); case 1: { std::complex<float> s (0, w), q = 1.f + s; q *= q; q *= q; return std::abs ((1 + res * 2) / (q + res * 4.1f)); }
                                                            case 2: return 1 / den (k); case 3: return w * (.6f + k * .5f) / den (k); case 4: return w * w / den (k); default: return std::fabs (1 - w * w) / den (k); }
}
void KingEditor::drawScreen (G& g, const layout::Screen& s)
{
    const auto r = rect (s.r); const String id (s.id); g.reduceClipRegion (r.toNearestInt()); juce::Path p; auto plot = [&] (int n, auto&& f) { const auto q = r.reduced (12, 10); for (int i = 0; i <= n; ++i) { const float t = (float) i / (float) n, y = juce::jlimit (q.getY() - 20, q.getBottom() + 20, q.getCentreY() - f (t) * q.getHeight() * .5f); if (i == 0) p.startNewSubPath (q.getX(), y); else p.lineTo (q.getX() + q.getWidth() * t, y); } };
    if (id == "preset")
    {
        using S = ocr::LicenseClient::State; const auto st = proc.license.getState(); const bool val = readoutFor > 0; g.setColour (skin->glow); g.setFont (font (36)); g.drawFittedText (val ? readout : proc.presetName.toUpperCase(), r.reduced (52, 0).withHeight (r.getHeight() * .62f).toNearestInt(), juce::Justification::centred, 1, .7f);
        g.setFont (font (17.5f)); g.setColour (st == S::TrialExpired ? skin->glow : skin->text.withAlpha (.65f)); g.drawText (proc.presetBank.toUpperCase() + "   |   " + proc.license.describe(), r.withTrimmedTop (r.getHeight() * .6f).withTrimmedBottom (r.getHeight() * .1f), juce::Justification::centred);
        for (int d : { -1, 1 }) { const float x = d < 0 ? r.getX() + 26 : r.getRight() - 26, y = r.getCentreY(); juce::Path t; t.addTriangle (x - 8.f * (float) d, y - 13, x - 8.f * (float) d, y + 13, x + 10.f * (float) d, y); g.setColour (skin->glow); g.fillPath (t); }
    }
    else if (id == "wave1" || id == "wave2") { const int b = id == "wave1" ? 0 : 1; plot (200, [&] (float t) { return .75f * king::Tables::get().look (juce::roundToInt (proc.value (b == 0 ? fam1 : fam2)), proc.value (b == 0 ? w1 : w2), t * 2) / .85f; }); line (g, p); }
    else if (id == "filter")
    {
        plot (240, [&] (float t) { const float hz = 25 * std::pow (800.f, t); float m = filterShape (hz); if (proc.value (noon) > .5f) { const float w = hz / proc.value (nofreq); m *= std::fabs (1 - w * w) / std::sqrt ((1 - w * w) * (1 - w * w) + .3f * w * w); } return juce::jlimit (-1.2f, 1.05f, juce::Decibels::gainToDecibels (m, -60.f) / 26 + .35f); });
        line (g, p); g.setFont (font (20)); g.setColour (skin->text.withAlpha (.6f)); g.drawText (proc.text (ftype).toUpperCase(), r.reduced (12, 6), juce::Justification::topRight);
    }
    else if (id == "lfo")
    {
        const int sh = juce::roundToInt (proc.value (lshape)); auto f = [sh] (float x) { x -= std::floor (x); switch (sh) { case 0: return std::sin (juce::MathConstants<float>::twoPi * x); case 1: return x < .25f ? x * 4 : x < .75f ? 2 - x * 4 : x * 4 - 4; case 2: return 1 - 2 * x; case 3: return x < .5f ? 1.f : -1.f; default: { static const float q[] { .3f, -.7f, .9f, -.2f, .6f, -.9f, .1f, .5f }; return q[(int) (x * 8) & 7]; } } };
        plot (200, [&] (float t) { return .7f * f (t); }); line (g, p); const auto q = r.reduced (12, 10); const float t = proc.engine.viewLfoPhase.load(); const juce::Point<float> at (q.getX() + t * q.getWidth(), q.getCentreY() - .35f * q.getHeight() * proc.engine.viewLfo.load()); g.setColour (skin->soft.withAlpha (.4f)); g.fillEllipse (R (22, 22).withCentre (at)); g.setColour (skin->text); g.fillEllipse (R (10, 10).withCentre (at));
    }
    else if (id == "seq")
    {
        const auto q = r.reduced (10, 9); const float w = q.getWidth() / kSeq; const int now = proc.engine.viewStep.load();
        for (int i = 0; i < kSeq; ++i)
        {
            const float vel = proc.engine.pattern[laneVel][(size_t) i].load(), v = lane == laneNote ? (proc.engine.pattern[laneNote][(size_t) i].load() + 1) / 13 : proc.engine.pattern[(size_t) lane][(size_t) i].load(); const auto cell = R (q.getX() + (float) i * w, q.getY(), w, q.getHeight()).reduced (2.5f, 0);
            if (i == now) { g.setColour (skin->soft.withAlpha (.22f)); g.fillRect (cell.expanded (2, 0)); } g.setColour (skin->text.withAlpha (i % 4 == 0 ? .4f : .2f)); g.fillRect (cell.withTop (cell.getBottom() - 3)); const bool rest = vel < .02f; const float h = juce::jmax (4.f, (cell.getHeight() - 7) * v);
            if (! rest || lane != laneVel) { g.setColour (rest ? skin->glow.withAlpha (.18f) : i == now ? skin->text : skin->glow); g.fillRect (cell.withTrimmedBottom (6).withTop (cell.getBottom() - 6 - h)); }
        }
    }
    else if (id == "texture")
    {
        const auto own = proc.engine.getSample(); const auto& t = own != nullptr ? *own : Engine::factoryTexture (juce::roundToInt (proc.value (txtype))); const auto q = r.reduced (10, 8); const int n = 90; const float st = std::min (.95f, proc.value (txstart)), en = st + (.03f + .97f * proc.value (txloop)) * (1 - st), at = proc.engine.viewTex.load();
        for (int i = 0; i < n; ++i) { const size_t a = t.d.size() * (size_t) i / (size_t) n, b = t.d.size() * (size_t) (i + 1) / (size_t) n; float top = 0; for (size_t j = a; j < b; j += 7) top = std::max (top, std::fabs (t.d[j])); const float x = (float) i / (float) n, h = juce::jmax (2.f, top * q.getHeight()); g.setColour (skin->glow.withAlpha (x >= st && x <= en ? 1.f : .22f)); g.fillRect (q.getX() + x * q.getWidth(), q.getCentreY() - h * .5f, q.getWidth() / (float) n - 1.4f, h); }
        if (at >= 0) { g.setColour (skin->text); g.fillRect (q.getX() + (st + at * 1.f) * q.getWidth(), q.getY(), 2.5f, q.getHeight()); } g.setFont (font (20)); g.setColour (skin->text.withAlpha (.75f)); g.drawText (t.name.toUpperCase(), r.reduced (12, 5), juce::Justification::topLeft);
    }
    else if (id == "eq") { Engine::setEq (eq, proc.value (eqlow), proc.value (eqmid), proc.value (eqhigh), 48000); plot (200, [&] (float t) { const double hz = 30 * std::pow (600.0, (double) t); return juce::Decibels::gainToDecibels (eq[0].response (hz, 48000) * eq[1].response (hz, 48000) * eq[2].response (hz, 48000)) / 19; }); g.setColour (skin->text.withAlpha (.15f)); g.fillRect (r.getX() + 12, r.getCentreY(), r.getWidth() - 24, 1.5f); line (g, p); }
}
void KingEditor::drawKeys (G& g) { for (auto& k : layout::keys) if (lit[(size_t) (24 + k.semi)]) { G::ScopedSaveState st (g); if (! k.black) for (auto& b : layout::keys) if (b.black) g.excludeClipRegion (rect (b.r).expanded (3, 4).toNearestInt()); const auto r = rect (k.r); g.setGradientFill (juce::ColourGradient::vertical (skin->soft.withAlpha (k.black ? .9f : .75f), r.getBottom(), skin->soft.withAlpha (.12f), r.getY())); g.fillRect (r); } }
void KingEditor::drawWheels (G& g) { for (int i = 0; i < 2; ++i) { const auto r = rect (layout::wheels[i]); const float v = i == 0 ? .5f + proc.panelBend.load() / 4 : proc.panelWheel.load(), y = r.getBottom() - 12 - v * (r.getHeight() - 24); g.setColour (skin->soft.withAlpha (.35f)); g.fillRoundedRectangle (R (r.getWidth() + 6, 13).withCentre ({ r.getCentreX(), y }), 5); g.setColour (skin->glow); g.fillRoundedRectangle (R (r.getWidth(), 5).withCentre ({ r.getCentreX(), y }), 2); } }

//== Life =======================================================================
void KingEditor::timerCallback()
{
    auto touch = [this] (R r) { repaint ((r * scale).getSmallestIntegerContainer().expanded (2)); };
    for (auto& c : layout::controls) if (c.id >= 0) { const float v = proc.param ((Id) c.id)->getValue(); if (std::fabs (v - seen[(size_t) c.id]) > 1e-5f) { touch (c.type >= layout::vfader ? R (juce::Point<float> (c.x, c.y), juce::Point<float> (c.bx, c.by)).expanded (55) : R (c.x, c.y, 0, 0).expanded (c.rb * 1.6f + 14)); if (c.type == layout::knob || c.type == layout::led) for (auto& s : layout::screens) if (std::strcmp (s.id, "preset") != 0) touch (rect (s.r)); } }
    for (int i = 0; i < count; ++i) { const float v = proc.param ((Id) i)->getValue(); if (std::fabs (v - seen[(size_t) i]) > 1e-5f) { seen[(size_t) i] = v; if (i == arp || i == arpoct) touch (arpChip); if (i == beat || i == beatmode || i == beatlock) touch (rect (layout::crownBox)); } }
    std::array<float, count> now_ {}; for (int i = 0; i < kSlots; ++i) { const int d = juce::roundToInt (proc.value ((Id) (m1d + i * 3))); if (proc.value ((Id) (m1s + i * 3)) > .5f && d > 0 && d < kDestCount && kDestIds[d] < count) now_[(size_t) kDestIds[d]] += proc.value ((Id) (m1a + i * 3)); }
    if (now_ != reach) { reach = now_; repaint(); } for (auto& c : layout::controls) if (c.id >= 0 && reach[(size_t) c.id] != 0) if (const float m = proc.engine.viewMod[(size_t) c.id].load(); std::fabs (m - dots[(size_t) c.id]) > .002f) { dots[(size_t) c.id] = m; touch (R (c.bx, c.by, 0, 0).expanded (c.rb * 1.7f + 10)); }
    if (const float gp = proc.engine.viewGap.load(); std::fabs (gp - shownGap) > 1e-4f || proc.engine.viewPeak.load() > .001f) { shownGap = gp; const auto& c = layout::crown; touch (R (c.gr * 2, c.gr * 2).withCentre ({ c.gx, c.gy })); }
    for (auto& s : layout::screens) if (const String id (s.id); id == "lfo" || (id == "seq" && proc.value (seqon) > .5f) || (id == "texture" && proc.value (texon) > .5f)) touch (rect (s.r));
    for (int n = 0; n < 128; ++n) if (const bool on = proc.keyboard.isNoteOnForChannels (0xffff, n); on != lit[(size_t) n]) { lit[(size_t) n] = on; repaint (0, (int) (layout::keysTop * scale), getWidth(), getHeight()); }
    if (readoutFor > 0 && grabbed < 0) --readoutFor; const String now = readoutFor > 0 ? readout : proc.presetName + proc.presetBank + proc.license.describe(); if (proc.license.shouldSilence()) touch (rect (layout::licenseButton)); if (now != shownName) { shownName = now; touch (rect (layout::licenseButton)); touch (rect (layout::screens[layout::presetScreen].r)); }
}

//== Mouse ======================================================================
int KingEditor::controlAt (juce::Point<float> p) const
{
    int best = -1; float near_ = 1e9f; for (int i = 0; i < (int) std::size (layout::controls); ++i)
    {
        const auto& c = layout::controls[i]; float d = 1e9f;
        if (c.type == layout::knob) { d = std::min (p.getDistanceFrom ({ c.x, c.y }), p.getDistanceFrom ({ c.bx, c.by })); if (d > c.rb * 1.45f) continue; }
        else if (c.type == layout::led) { if (! R (c.x - 16, c.y - 17, c.hit, 34).contains (p)) continue; d = 0; }
        else { if (! R (juce::Point<float> (c.x, c.y), juce::Point<float> (c.bx, c.by)).expanded (c.type == layout::vfader ? 24.f : 40.f, 26).contains (p)) continue; d = 0; }
        if (d < near_) { near_ = d; best = i; }
    }
    return best;
}
int KingEditor::screenAt (juce::Point<float> p) const { for (int i = 0; i < (int) std::size (layout::screens); ++i) if (rect (layout::screens[i].r).expanded (6).contains (p)) return i; return -1; }
int KingEditor::keyAt (juce::Point<float> p) const { for (bool black : { true, false }) for (auto& k : layout::keys) if (k.black == black && rect (k.r).expanded (black ? 1.f : 4.f, black ? 0.f : 6.f).contains (p)) return 24 + k.semi; return -1; }
void KingEditor::playKey (int n) { if (n == note) return; if (note >= 0) proc.keyboard.noteOff (1, note, 0); note = n; if (n >= 0) proc.keyboard.noteOn (1, n, .85f); }
void KingEditor::turn (int i, float d) { const auto id = (Id) layout::controls[i].id; grabValue = juce::jlimit (0.f, 1.f, grabValue + d); auto* p = proc.param (id); p->setValueNotifyingHost (p->convertTo0to1 (p->convertFrom0to1 (grabValue))); readout = String (defs()[(size_t) id].name).toUpperCase() + "  " + proc.text (id); readoutFor = 40; }

static const int kCrown = 1000;
void KingEditor::mouseDown (const juce::MouseEvent& e)
{
    const auto p = art (e); last = e.position; const auto& cr = layout::crown; const float dc = p.getDistanceFrom ({ cr.gx, cr.gy }); const bool right = e.mods.isPopupMenu();
    if (dc < cr.gr * .95f) { crownMenu(); return; }
    if (dc < cr.r * 1.42f) { if (right) { crownMenu(); return; } grabbed = kCrown; grabValue = proc.value (beat); proc.param (beat)->beginChangeGesture(); return; }
    if (rect (layout::skinButton).contains (p)) { showSkins(); return; } if (rect (layout::menuButton).contains (p)) { mainMenu(); return; } if (rect (layout::licenseButton).contains (p)) { showLicense(); return; }
    if (matrixChip.expanded (4).contains (p)) { showPage (1); return; } if (wavesChip.expanded (4).contains (p)) { showPage (2); return; } if (arpChip.expanded (2).contains (p)) { arpMenu(); return; }
    if (const int c = controlAt (p); c >= 0)
    {
        const auto& k = layout::controls[c]; if (k.id < 0) { lane = -k.id - 1; repaint(); return; } if (k.type == layout::led) { proc.set ((Id) k.id, proc.value ((Id) k.id) > .5f ? 0.f : 1.f); return; }
        if (right) { controlMenu ((Id) k.id); return; }
        grabbed = c; grabValue = proc.param ((Id) k.id)->getValue(); proc.param ((Id) k.id)->beginChangeGesture(); turn (c, 0); return;
    }
    if (const int s = screenAt (p); s >= 0)
    {
        const String id (layout::screens[s].id); const auto r = rect (layout::screens[s].r); auto next = [this] (Id q, int n) { proc.set (q, (float) ((juce::roundToInt (proc.value (q)) + 1) % n)); };
        if (id == "preset") { if (p.x < r.getX() + 55) proc.step (-1); else if (p.x > r.getRight() - 55) proc.step (1); else showBrowser(); repaint(); }
        else if (id == "lfo") next (lshape, 5); else if (id == "filter") next (ftype, 6); else if (id == "texture") { if (proc.textureFile.isNotEmpty()) proc.clearTexture(); else next (txtype, 5); repaint(); } else if (id == "seq") { seqDrag = true; editSequence (p, right); }
        return;
    }
    for (int i = 0; i < 2; ++i) if (rect (layout::wheels[i]).expanded (12).contains (p)) { wheelHeld = i; mouseDrag (e); return; }
    playKey (keyAt (p));
}
void KingEditor::mouseDrag (const juce::MouseEvent& e)
{
    const auto p = art (e); const auto d = e.position - last; last = e.position; const float fine = e.mods.isShiftDown() ? .12f : 1.f;
    if (grabbed == kCrown) { grabValue = juce::jlimit (0.f, 1.f, grabValue + (d.x - d.y) / (scale * 520) * fine); proc.param (beat)->setValueNotifyingHost (grabValue); readout = "CROWN  " + proc.text (beat); readoutFor = 40; }
    else if (grabbed >= 0) { const auto& c = layout::controls[grabbed]; const float len = c.type == layout::knob ? 420.f : juce::Point<float> (c.x, c.y).getDistanceFrom ({ c.bx, c.by }); turn (grabbed, (c.type == layout::vfader ? -d.y : c.type == layout::hfader ? d.x : d.x - d.y) / (scale * len) * fine); }
    else if (seqDrag) editSequence (p, e.mods.isPopupMenu());
    else if (wheelHeld >= 0) { const auto r = rect (layout::wheels[wheelHeld]); const float v = juce::jlimit (0.f, 1.f, (r.getBottom() - 12 - p.y) / (r.getHeight() - 24)); if (wheelHeld == 0) proc.panelBend = (v - .5f) * 4; else proc.panelWheel = v; repaint ((r.expanded (10) * scale).toNearestInt()); }
    else if (note >= 0) { const int n = keyAt (p); if (n >= 0) playKey (n); }
}
void KingEditor::mouseUp (const juce::MouseEvent&) { if (grabbed == kCrown) proc.param (beat)->endChangeGesture(); else if (grabbed >= 0) proc.param ((Id) layout::controls[grabbed].id)->endChangeGesture(); if (wheelHeld == 0) { proc.panelBend = 0; repaint(); } grabbed = wheelHeld = -1; seqDrag = false; playKey (-1); }
void KingEditor::mouseMove (const juce::MouseEvent& e) { const auto p = art (e); const auto& c = layout::crown; const bool hot = matrixChip.contains (p) || wavesChip.contains (p) || arpChip.contains (p) || controlAt (p) >= 0 || screenAt (p) >= 0 || p.getDistanceFrom ({ c.x, c.y }) < c.r * 1.4f || rect (layout::skinButton).contains (p) || rect (layout::menuButton).contains (p) || rect (layout::licenseButton).contains (p); setMouseCursor (hot ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void KingEditor::mouseDoubleClick (const juce::MouseEvent& e) { const auto p = art (e); if (const int c = controlAt (p); c >= 0 && layout::controls[c].id >= 0 && layout::controls[c].type != layout::led) proc.set ((Id) layout::controls[c].id, defs()[(size_t) layout::controls[c].id].def); }
void KingEditor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const auto p = art (e); const auto& cr = layout::crown; Id id; if (p.getDistanceFrom ({ cr.x, cr.y }) < cr.r * 1.42f) id = beat; else { const int c = controlAt (p); if (c < 0 || layout::controls[c].id < 0 || layout::controls[c].type == layout::led) return; id = (Id) layout::controls[c].id; }
    auto* q = proc.param (id); const auto& d = defs()[(size_t) id]; const float up = w.deltaY > 0 ? 1.f : -1.f; if (d.kind == Kind::choice || d.kind == Kind::whole) proc.set (id, proc.value (id) + up); else if (id == beat && proc.value (beatmode) < .5f) proc.set (beat, (float) (beatIndex (proc.value (beat)) + (int) up) / 7.f); else { q->beginChangeGesture(); q->setValueNotifyingHost (juce::jlimit (0.f, 1.f, q->getValue() + w.deltaY * (e.mods.isShiftDown() ? .02f : .12f))); q->endChangeGesture(); }
    readout = String (d.name).toUpperCase() + "  " + proc.text (id); readoutFor = 40;
}
void KingEditor::editSequence (juce::Point<float> p, bool rest)
{
    const auto q = rect (layout::screens[layout::seqScreen].r).reduced (10, 9); const int i = juce::jlimit (0, kSeq - 1, (int) ((p.x - q.getX()) / q.getWidth() * kSeq)); const float v = juce::jlimit (0.f, 1.f, (q.getBottom() - 4 - p.y) / (q.getHeight() - 10)); auto& a = proc.engine.pattern;
    if (rest) a[laneVel][(size_t) i] = 0; else if (lane == laneNote) { a[laneNote][(size_t) i] = (float) juce::jlimit (0, 12, juce::roundToInt (v * 13 - .5f)); if (a[laneVel][(size_t) i] < .02f) a[laneVel][(size_t) i] = .8f; } else if (lane == laneVel) a[laneVel][(size_t) i] = v < .06f ? 0 : v; else a[laneLen][(size_t) i] = juce::jmax (.05f, v);
    const int n = juce::roundToInt (a[laneNote][(size_t) i].load()); readout = "STEP " + String (i + 1) + "  " + (rest || a[laneVel][(size_t) i] < .02f ? String ("REST") : lane == laneNote ? "+" + String (n) + " ST" : String (juce::roundToInt (100 * a[(size_t) lane][(size_t) i].load())) + "%"); readoutFor = 40; repaint ((q.expanded (12) * scale).toNearestInt());
}
bool KingEditor::keyPressed (const juce::KeyPress&) { return proc.wrapperType == juce::AudioProcessor::wrapperType_Standalone; }
bool KingEditor::keyStateChanged (bool)
{
    if (proc.wrapperType != juce::AudioProcessor::wrapperType_Standalone) return false; static const char row[] = "awsedftgyhujkolp;"; for (int i = 0; row[i] != 0; ++i) { const bool d = juce::KeyPress::isKeyCurrentlyDown (row[i]) || juce::KeyPress::isKeyCurrentlyDown (juce::CharacterFunctions::toUpperCase (row[i])); if (d == typed[(size_t) i]) continue; typed[(size_t) i] = d; if (d) proc.keyboard.noteOn (1, 36 + i, .85f); else proc.keyboard.noteOff (1, 36 + i, 0); } return true;
}

//== Menus ======================================================================
void KingEditor::savePreset()
{
    KingProcessor::presetFolder().createDirectory(); chooser = std::make_unique<juce::FileChooser> ("Save preset", KingProcessor::presetFolder().getChildFile (juce::File::createLegalFileName (proc.presetName) + ".reeseking"), "*.reeseking"); juce::Component::SafePointer<KingEditor> sp (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [sp] (const juce::FileChooser& c) { const auto f = c.getResult(); if (sp != nullptr && f != juce::File()) { sp->proc.savePreset (banks::named (f, ".reeseking")); sp->repaint(); } });
}
void KingEditor::showSkins()
{
    if (picker != nullptr) { picker.reset(); return; } browser.reset(); page.reset(); juce::Component::SafePointer<KingEditor> sp (this);
    picker = std::make_unique<SkinPicker> (proc.skin, look, [sp] (const String& n) { if (sp != nullptr) { sp->setSkin (n); KingProcessor::rememberSkin (n); } }, [sp] { juce::MessageManager::callAsync ([sp] { if (sp != nullptr) sp->picker.reset(); }); }); addAndMakeVisible (*picker); resized();
}
void KingEditor::controlMenu (Id id)
{
    juce::Component::SafePointer<KingEditor> sp (this); juce::PopupMenu m; m.setLookAndFeel (&look); m.addSectionHeader (String (defs()[(size_t) id].name) + ": " + proc.text (id)); m.addItem ("Reset", [sp, id] { if (sp != nullptr) sp->proc.set (id, defs()[(size_t) id].def); });
    if (const int dest = destOf (id); dest > 0)
    {
        juce::PopupMenu by; by.setLookAndFeel (&look); int s = 0, mine = 0; for (auto& n : juce::StringArray::fromTokens (kSources, "|", "")) { if (s > 0) by.addItem (n, [sp, s, dest] { if (sp == nullptr) return; auto& q = sp->proc; for (int i = 0; i < kSlots; ++i) if (q.value ((Id) (m1s + i * 3)) < .5f || q.value ((Id) (m1d + i * 3)) < .5f) { q.set ((Id) (m1a + i * 3), .3f); q.set ((Id) (m1d + i * 3), (float) dest); q.set ((Id) (m1s + i * 3), (float) s); sp->showPage (0); sp->showPage (1); return; } }); ++s; }
        m.addSubMenu ("Modulate with", by); for (int i = 0; i < kSlots; ++i) mine += juce::roundToInt (proc.value ((Id) (m1d + i * 3))) == dest; if (mine > 0) m.addItem ("Remove its modulation", [sp, dest] { if (sp == nullptr) return; auto& q = sp->proc; for (int i = 0; i < kSlots; ++i) if (juce::roundToInt (q.value ((Id) (m1d + i * 3))) == dest) for (int j = 0; j < 3; ++j) q.set ((Id) (m1s + i * 3 + j), 0); });
    }
    if (defs()[(size_t) id].choices != nullptr) { m.addSeparator(); int n = 0; for (auto& s : juce::StringArray::fromTokens (defs()[(size_t) id].choices, "|", "")) { m.addItem (s, true, juce::roundToInt (proc.value (id)) == n, [sp, id, n] { if (sp != nullptr) sp->proc.set (id, (float) n); }); ++n; } } m.showMenuAsync ({});
}
void KingEditor::arpMenu()
{
    juce::Component::SafePointer<KingEditor> sp (this); juce::PopupMenu m; m.setLookAndFeel (&look); m.addSectionHeader ("Arpeggiator: plays the held keys one by one"); int n = 0; for (auto& s : juce::StringArray::fromTokens (kArps, "|", "")) { m.addItem (s, true, juce::roundToInt (proc.value (arp)) == n, [sp, n] { if (sp == nullptr) return; sp->proc.set (arp, (float) n); if (n > 0) sp->proc.set (seqon, 1); sp->repaint(); }); ++n; }
    m.addSectionHeader ("Octaves"); for (int i = 1; i <= 4; ++i) m.addItem (String (i), true, juce::roundToInt (proc.value (arpoct)) == i, [sp, i] { if (sp != nullptr) { sp->proc.set (arpoct, (float) i); sp->repaint(); } }); m.showMenuAsync ({});
}
void KingEditor::crownMenu()
{
    juce::Component::SafePointer<KingEditor> sp (this); juce::PopupMenu m; m.setLookAndFeel (&look); m.addSectionHeader ("Crown: speed of the beating"); static const char* const n[] { "Tempo sync (same on every key)", "Free, in Hz (same on every key)", "Classic detune (faster on higher keys)" }; for (int i = 0; i < 3; ++i) m.addItem (n[i], true, juce::roundToInt (proc.value (beatmode)) == i, [sp, i] { if (sp != nullptr) sp->proc.set (beatmode, (float) i); });
    m.addSeparator(); m.addItem ("Follow the song position (identical bounces)", proc.value (beatmode) < .5f, proc.value (beatlock) > .5f, [sp] { if (sp != nullptr) sp->proc.set (beatlock, sp->proc.value (beatlock) > .5f ? 0.f : 1.f); }); m.showMenuAsync ({});
}
void KingEditor::mainMenu()
{
    juce::Component::SafePointer<KingEditor> sp (this); juce::PopupMenu m, z; m.setLookAndFeel (&look); for (int s : { 40, 45, 50, 60, 75, 100 }) z.addItem (String (layout::W * s / 100) + " x " + String (layout::H * s / 100), true, juce::roundToInt (scale * 100) == s, [sp, s] { if (sp != nullptr) sp->setSize (layout::W * s / 100, layout::H * s / 100); });
    m.addItem ("Browse presets...", [sp] { if (sp != nullptr) sp->showBrowser(); }); m.addItem ("Save preset...", [sp] { if (sp != nullptr) sp->savePreset(); }); m.addItem ("Load your own sound into Texture...", [sp] { if (sp == nullptr) return; sp->chooser = std::make_unique<juce::FileChooser> ("Texture", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg"); sp->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [sp] (const juce::FileChooser& c) { if (sp != nullptr && c.getResult() != juce::File()) sp->filesDropped ({ c.getResult().getFullPathName() }, 0, 0); }); });
    juce::PopupMenu q, v; q.addSectionHeader ("Engine now: " + String (100 * proc.cpu.load(), 1) + "% of one core, " + String (proc.engine.viewNotes.load()) + " notes"); static const char* const grades[] { "Eco: lightest", "Normal", "High: cleanest distortion" }; for (int i = 0; i < 3; ++i) q.addItem (grades[i], true, juce::roundToInt (proc.value (quality)) == i, [sp, i] { if (sp != nullptr) sp->proc.set (quality, (float) i); }); for (int i = 2; i <= 8; ++i) v.addItem (String (i), true, juce::roundToInt (proc.value (maxnotes)) == i, [sp, i] { if (sp != nullptr) sp->proc.set (maxnotes, (float) i); }); q.addSeparator(); q.addSubMenu ("Most notes at once", v); q.addItem ("Exports always use High", false, false, nullptr);
    m.addSeparator(); m.addItem ("Import expansion bank (.trkExp)...", [sp] { if (sp != nullptr) sp->askImport(); }); m.addItem ("Bank builder...", [sp] { if (sp != nullptr) sp->showBanks(); });
    m.addSeparator(); m.addItem ("Modulation matrix...", [sp] { if (sp != nullptr) sp->showPage (1); }); m.addItem ("Waves...", [sp] { if (sp != nullptr) sp->showPage (2); }); m.addSubMenu ("Performance", q);
    m.addSeparator(); m.addSubMenu ("Window size", z); m.addItem ("Enter license key...", [sp] { if (sp != nullptr) sp->showLicense(); }); m.addSeparator(); m.addItem (String ("The Reese King ") + FX_VERSION + " by OCR Audio", false, false, nullptr); m.showMenuAsync ({});
}
void KingEditor::filesDropped (const juce::StringArray& f, int, int) {
    juce::StringArray expansions, presets; for (auto& n : f) { if (n.endsWithIgnoreCase (banks::ending)) expansions.add (n); else if (n.endsWithIgnoreCase (".reeseking")) presets.add (n); } auto* builder = dynamic_cast<BankPage*> (page.get());
    if (! expansions.isEmpty()) { if (builder != nullptr && expansions.size() == 1) builder->openBank (juce::File (expansions[0])); else { if (page != nullptr) showPage (0); importBanks (expansions); } return; } if (builder != nullptr && ! presets.isEmpty()) { builder->addPresets (presets); return; }
    if (f.isEmpty()) return; const juce::File x (f[0]); if (x.hasFileExtension ("reeseking")) proc.loadPreset (x); else if (proc.loadTexture (x)) proc.set (texon, 1); repaint(); }
