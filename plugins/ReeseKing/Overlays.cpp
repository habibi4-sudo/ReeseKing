#include "Overlays.h"
#include <BinaryData.h>
using juce::String; using juce::Colour;

namespace brand
{
static juce::Typeface::Ptr face (int which) { static const juce::Typeface::Ptr a = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowSemiCondensedBold_ttf, BinaryData::BarlowSemiCondensedBold_ttfSize), b = juce::Typeface::createSystemTypefaceFor (BinaryData::SairaStencilOne_ttf, BinaryData::SairaStencilOne_ttfSize); return which == 0 ? a : b; }
juce::Font label (float h) { return juce::Font (juce::FontOptions (face (0)).withHeight (h)); }
juce::Font stencil (float h) { return juce::Font (juce::FontOptions (face (1)).withHeight (h)); }
void crown (juce::Graphics& g, juce::Rectangle<float> r, Colour top, Colour bottom)
{
    static const juce::Image mask = [] { auto m = juce::ImageFileFormat::loadFrom (BinaryData::ocr_crown_mask_png, (size_t) BinaryData::ocr_crown_mask_pngSize); return m.getClippedImage ({ 54, 26, 404, 461 }); }();
    juce::Graphics::ScopedSaveState s (g); const float k = std::min (r.getWidth() / 404, r.getHeight() / 461); const auto t = juce::AffineTransform::scale (k).translated (r.getCentreX() - 202 * k, r.getCentreY() - 230.5f * k); g.reduceClipRegion (mask, t); g.setGradientFill (juce::ColourGradient::vertical (top, r.getY(), bottom, r.getBottom())); g.fillRect (r);
}
}
void BrandLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.5f); const bool main = b.getProperties()["main"]; const float a = b.isEnabled() ? 1.f : .4f; const auto top = main ? skin->soft.withMultipliedBrightness (over ? .85f : .68f) : Colour (over ? 0xff38383a : 0xff2a2a2c);
    g.setGradientFill (juce::ColourGradient::vertical (top.withAlpha (a), r.getY(), top.darker (down ? .2f : .7f).withAlpha (a), r.getBottom())); g.fillRoundedRectangle (r, 5); g.setColour (brand::gold.withAlpha ((main || over ? .9f : .45f) * a)); g.drawRoundedRectangle (r, 5, 1.4f);
}
void BrandLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) { g.setFont (brand::label ((float) b.getHeight() * .5f)); g.setColour (Colour (0xfff6ead6).withAlpha (b.isEnabled() ? 1.f : .45f)); g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 0), juce::Justification::centred, 1, .7f); }

void brand::plate (juce::Graphics& g, juce::Rectangle<float> r, const Skin& s, float k)
{
    juce::Path p; const float c = 26 * k; p.startNewSubPath (r.getX() + c, r.getY()); p.lineTo (r.getRight() - c, r.getY()); p.lineTo (r.getRight(), r.getY() + c); p.lineTo (r.getRight(), r.getBottom() - c); p.lineTo (r.getRight() - c, r.getBottom()); p.lineTo (r.getX() + c, r.getBottom()); p.lineTo (r.getX(), r.getBottom() - c); p.lineTo (r.getX(), r.getY() + c); p.closeSubPath();
    g.setGradientFill (juce::ColourGradient::vertical (Colour (0xff232123), r.getY(), Colour (0xff111012), r.getBottom())); g.fillPath (p); g.setColour (s.soft.withAlpha (.25f)); g.strokePath (p, juce::PathStrokeType (9 * k)); g.setGradientFill (juce::ColourGradient::vertical (brand::gold, r.getY(), brand::oldGold, r.getBottom())); g.strokePath (p, juce::PathStrokeType (3 * k));
}
//== Skins ======================================================================
SkinPicker::Tile::Tile (const Skin& a, SkinPicker& b) : Button (a.name), s (a), p (b) { int n = 0; if (const auto* d = BinaryData::getNamedResource ((String (a.name).toLowerCase() + "_thumb_jpg").toRawUTF8(), n)) im = juce::ImageFileFormat::loadFrom (d, (size_t) n); setTitle (String (a.name) + " skin"); }
void SkinPicker::Tile::paintButton (juce::Graphics& g, bool over, bool)
{
    const bool on = p.now == s.name; auto r = getLocalBounds().toFloat().reduced (3 * p.k); const auto label = r.removeFromBottom (32 * p.k); const float w = r.getHeight() * (float) im.getWidth() / (float) juce::jmax (1, im.getHeight()); const auto pic = r.withSizeKeepingCentre (juce::jmin (w, r.getWidth()), r.getHeight());
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality); g.drawImage (im, pic); if (on) { g.setColour (s.soft.withAlpha (.35f)); g.drawRect (pic.expanded (3 * p.k), 6 * p.k); } g.setColour (on ? s.glow : over || hasKeyboardFocus (true) ? brand::gold : brand::gold.withAlpha (.25f)); g.drawRect (pic.expanded (p.k), (on || over ? 2.6f : 1.2f) * p.k);
    g.setFont (brand::label (25 * p.k)); g.setColour (on ? s.glow : over ? juce::Colours::white : Colour (0xffe6dccb)); g.drawFittedText (String (s.name).toUpperCase(), label.toNearestInt(), juce::Justification::centred, 1, .7f);
}
SkinPicker::SkinPicker (const String& n, BrandLook& l, std::function<void (const String&)> pick, std::function<void()> close) : now (n), look (l)
{
    for (auto& s : skins()) { auto* t = tiles.add (new Tile (s, *this)); addAndMakeVisible (t); t->onClick = [this, t, pick] { now = t->s.name; pick (now); repaint(); }; } back.setLookAndFeel (&look); back.getProperties().set ("main", true); back.onClick = std::move (close); addAndMakeVisible (back);
}
void SkinPicker::paint (juce::Graphics& g)
{
    brand::plate (g, getLocalBounds().toFloat().reduced (5 * k), *look.skin, k); brand::crown (g, { 32 * k, 22 * k, 60 * k, 62 * k }, brand::gold.brighter (.4f), brand::oldGold); g.setFont (brand::stencil (33 * k)); g.setColour (brand::gold); g.drawText ("OCR AUDIO", juce::Rectangle<float> (104 * k, 22 * k, 260 * k, 34 * k), juce::Justification::centredLeft); g.setFont (brand::label (24 * k)); g.setColour (Colour (0xffe6dccb)); g.drawText (String (tiles.size()) + " SKINS", juce::Rectangle<float> (104 * k, 56 * k, 260 * k, 28 * k), juce::Justification::centredLeft);
}
void SkinPicker::resized()
{
    k = (float) getWidth() / 1000; auto px = [this] (float v) { return juce::roundToInt (v * k); }; back.setBounds (getWidth() - px (232), px (28), px (200), px (54)); auto r = getLocalBounds().reduced (px (30), px (22)); r.removeFromTop (px (74)); const int cols = 5, rows = (tiles.size() + cols - 1) / cols, w = r.getWidth() / cols, h = r.getHeight() / rows;
    for (int i = 0; i < tiles.size(); ++i) { const int row = i / cols, inRow = juce::jmin (cols, tiles.size() - row * cols), shift = (cols - inRow) * w / 2; tiles[i]->setBounds (juce::Rectangle<int> (r.getX() + shift + (i % cols) * w, r.getY() + row * h, w, h).reduced (px (5), px (4))); }
}

void brand::field (juce::TextEditor& e, const Skin& s) { e.setColour (juce::TextEditor::backgroundColourId, Colour (0xff070708)); e.setColour (juce::TextEditor::textColourId, Colour (0xfff6ead6)); e.setColour (juce::TextEditor::highlightColourId, s.soft.withAlpha (.45f)); e.setColour (juce::TextEditor::outlineColourId, brand::gold.withAlpha (.45f)); e.setColour (juce::TextEditor::focusedOutlineColourId, s.glow); e.setColour (juce::CaretComponent::caretColourId, s.glow); }

//== License ====================================================================
LicenseCard::LicenseCard (ocr::LicenseClient& l, const Skin& s, BrandLook& lf, std::function<void()> c) : license (l), skin (s), close (std::move (c))
{
    setLookAndFeel (nullptr); for (auto* x : { &title, &info, &status, &keyLabel }) { x->setJustificationType (juce::Justification::centred); x->setInterceptsMouseClicks (false, false); addAndMakeVisible (x); }
    keyLabel.setText ("YOUR OCR AUDIO LICENSE KEY", juce::dontSendNotification); keyLabel.setColour (juce::Label::textColourId, brand::gold); brand::field (key, skin); key.setJustification (juce::Justification::centred); key.setTextToShowWhenEmpty ("OCRA-XXXX-XXXX-XXXX", Colour (0x55f6ead6)); key.setTitle ("License key"); key.setSelectAllWhenFocused (true); key.onTextChange = [this] { tidyKey(); }; key.onReturnKey = [this] { if (go.isEnabled()) activate(); }; addAndMakeVisible (key);
    for (auto* b : { &paste, &go, &get, &back }) { b->setLookAndFeel (&lf); addAndMakeVisible (b); } go.getProperties().set ("main", true); go.onClick = [this] { activate(); }; paste.onClick = [this] { key.setText (juce::SystemClipboard::getTextFromClipboard(), true); }; get.onClick = [this] { juce::URL (license.getConfig().websiteUrl).launchInDefaultBrowser(); }; back.onClick = [this] { close(); }; refresh();
}
void LicenseCard::refresh()
{
    using S = ocr::LicenseClient::State; const auto st = license.getState(); String t, i; back.setButtonText ("CLOSE"); go.setEnabled (st != S::DeveloperBuild);
    switch (st) { case S::Licensed: t = "LICENSED"; i = "Licensed to " + license.getLicensedTo() + ". Every OCR Audio plug-in on this computer is unlocked."; if (key.isEmpty()) key.setText (license.getLicenseKey(), false); go.setButtonText ("USE ANOTHER KEY"); break;
                  case S::Trial: { const int d = license.trialDaysLeft(); t = "TRIAL: " + String (d) + (d == 1 ? " DAY LEFT" : " DAYS LEFT"); i = "Everything is unlocked during the trial. One free key unlocks this and every other OCR Audio plug-in on this computer, for good."; back.setButtonText ("KEEP TRYING"); break; }
                  case S::TrialExpired: t = "YOUR TRIAL HAS ENDED"; i = "Enter your key to bring the sound back. One free key unlocks every OCR Audio plug-in on this computer, for good."; break;
                  case S::DeveloperBuild: t = "DEVELOPER BUILD"; i = "Always unlocked, no key needed. In a RELEASE build your customers enter their key here."; break; }
    title.setText (t, juce::dontSendNotification); info.setText (i, juce::dontSendNotification); title.setColour (juce::Label::textColourId, skin.glow); info.setColour (juce::Label::textColourId, Colour (0xffe6dccb)); status.setColour (juce::Label::textColourId, good ? brand::gold : skin.glow); repaint();
}
/** Whatever is typed or pasted becomes OCRA-XXXX-XXXX-XXXX. */
void LicenseCard::tidyKey()
{
    const auto was = key.getText(); const auto raw = was.toUpperCase().retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"); const int at = raw.indexOf ("OCRA"); const auto s = (at > 0 ? raw.substring (at) : raw).substring (0, 16); String out; for (int i = 0; i < s.length(); ++i) { if (i > 0 && i % 4 == 0) out << "-"; out << s.substring (i, i + 1); }
    if (out != was) { const bool end = key.getCaretPosition() >= was.length(); const int c = key.getCaretPosition(); key.setText (out, false); key.setCaretPosition (end ? out.length() : c); } status.setText ({}, juce::dontSendNotification);
}
void LicenseCard::activate()
{
    tidyKey(); go.setEnabled (false); good = false; status.setText ("Checking your key...", juce::dontSendNotification); juce::Component::SafePointer<LicenseCard> sp (this);
    license.activateAsync (key.getText(), [sp] (ocr::LicenseClient::ActivationResult r) { if (sp == nullptr) return; sp->good = r.ok; sp->status.setText (r.ok ? "Activated. Long live the king!" : r.message, juce::dontSendNotification); sp->refresh(); });
}
juce::Rectangle<int> LicenseCard::card() const { return getLocalBounds().withSizeKeepingCentre (getWidth() * 76 / 100, getHeight() * 58 / 100).translated (0, -getHeight() / 40); }
void LicenseCard::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (.78f)); const auto r = card().toFloat(); const float k = (float) getWidth() / 1000; brand::plate (g, r, skin, k); const float h = r.getHeight();
    brand::crown (g, { r.getCentreX() - 70 * k, r.getY() + 34 * k, 140 * k, 150 * k }, brand::gold.brighter (.4f), brand::oldGold); g.setFont (brand::stencil (50 * k)); g.setGradientFill (juce::ColourGradient::vertical (brand::gold.brighter (.4f), r.getY() + 190 * k, brand::oldGold, r.getY() + 245 * k)); g.drawText ("OCR AUDIO", juce::Rectangle<float> (r.getX(), r.getY() + 188 * k, r.getWidth(), 58 * k), juce::Justification::centred);
    g.setFont (brand::label (27 * k)); g.setColour (Colour (0xffe6dccb)); g.drawText (String ("THE REESE KING  ") + FX_VERSION, juce::Rectangle<float> (r.getX(), r.getY() + 244 * k, r.getWidth(), 32 * k), juce::Justification::centred); g.setColour (brand::gold.withAlpha (.35f)); g.fillRect (r.getX() + 70 * k, r.getY() + h * .4f, r.getWidth() - 140 * k, 1.5f * k);
}
void LicenseCard::resized()
{
    const float k = (float) getWidth() / 1000; auto r = card().reduced (juce::roundToInt (62 * k), 0); auto px = [k] (float v) { return juce::roundToInt (v * k); }; r.removeFromTop (juce::roundToInt ((float) r.getHeight() * .41f)); title.setFont (brand::label (46 * k)); info.setFont (brand::label (25 * k)); keyLabel.setFont (brand::label (21 * k)); status.setFont (brand::label (24 * k)); key.applyFontToAllText (brand::label (41 * k));
    title.setBounds (r.removeFromTop (px (56))); info.setBounds (r.removeFromTop (px (72))); r.removeFromTop (px (6)); keyLabel.setBounds (r.removeFromTop (px (27))); auto kr = r.removeFromTop (px (64)); paste.setBounds (kr.removeFromRight (px (125)).withTrimmedLeft (px (12))); key.setBounds (kr); key.setIndents (4, juce::jmax (0, (kr.getHeight() - px (44)) / 2)); status.setBounds (r.removeFromTop (px (54)));
    auto b = r.removeFromTop (px (58)); const int w = (b.getWidth() - px (24)) / 3; go.setBounds (b.removeFromLeft (w)); b.removeFromLeft (px (12)); get.setBounds (b.removeFromLeft (w)); b.removeFromLeft (px (12)); back.setBounds (b);
}

//== Browser ====================================================================
void PresetBrowser::stock()
{
    shelves.clear(); gen = -1; const auto& mine = banks::installed(); gen = banks::generation(); int extra = 0; for (auto& b : mine) extra += (int) b.sounds.size(); files = KingProcessor::userPresets(); stars = KingProcessor::favourites(); binned = KingProcessor::hidden(); const auto& all = factoryPresets(); shelves.push_back ({ "EVERYTHING", {}, {}, (int) all.size() + files.size() + extra, true }); shelves.push_back ({ "FAVOURITES", "*", {}, stars.size(), true });
    shelves.push_back ({ "YOUR PRESETS", "User", {}, files.size(), true });
    for (auto& b : mine) { shelves.push_back ({ b.name, "#" + b.id, {}, (int) b.sounds.size(), true }); std::vector<std::pair<String, int>> st; for (auto& q : b.sounds) { auto f = std::find_if (st.begin(), st.end(), [&] (auto& x) { return x.first == q.style; }); if (f == st.end()) st.push_back ({ q.style, 1 }); else ++f->second; } if (st.size() > 1) for (auto& x : st) shelves.push_back ({ x.first, "#" + b.id, x.first, x.second, false }); }
    std::vector<String> fams; std::map<String, std::vector<std::pair<String, int>>> banks; std::map<String, int> totals; for (auto& q : all) { if (std::find (fams.begin(), fams.end(), q.family) == fams.end()) fams.push_back (q.family); auto& b = banks[q.family]; auto f = std::find_if (b.begin(), b.end(), [&] (auto& x) { return x.first == q.bank; }); if (f == b.end()) b.push_back ({ q.bank, 1 }); else ++f->second; ++totals[q.family]; }
    for (auto& b : banks) for (size_t i = 1; i < b.second.size(); ++i) if (b.second[i].first == "Synth") std::rotate (b.second.begin(), b.second.begin() + (std::ptrdiff_t) i, b.second.begin() + (std::ptrdiff_t) i + 1);      // the big one goes on top
    for (auto& f : fams) { shelves.push_back ({ f.toUpperCase(), f, {}, totals[f], true }); if (f != "King's Picks") for (auto& b : banks[f]) shelves.push_back ({ b.first, f, b.first, b.second, false }); }
    shelves.push_back ({ "HIDDEN", "-", {}, binned.size(), true });
}
PresetBrowser::PresetBrowser (KingProcessor& p, const Skin& s, BrandLook& lf, std::function<void()> ch, std::function<void()> save, std::function<void()> c, std::function<void()> imp, std::function<void (const String&)> mk) : proc (p), skin (s), changed (std::move (ch)), close (std::move (c)), build (std::move (mk)), look (lf)
{
    stock();
    shelfList.setModel (&shelfModel); list.setModel (this); for (auto* l : { &shelfList, &list }) { l->setColour (juce::ListBox::backgroundColourId, Colour (0xff0b0a0b)); l->setColour (juce::ListBox::outlineColourId, brand::gold.withAlpha (.3f)); l->setOutlineThickness (1); l->getVerticalScrollBar().setColour (juce::ScrollBar::thumbColourId, brand::oldGold); addAndMakeVisible (l); }
    list.setTitle ("Presets"); shelfList.setTitle ("Categories"); brand::field (search, skin); search.setTextToShowWhenEmpty ("Search " + String ((int) factoryPresets().size() / 100 * 100) + " sounds: name or style", Colour (0x77f6ead6)); search.setTitle ("Search presets"); search.onTextChange = [this] { fill(); }; search.onEscapeKey = [this] { close(); }; addAndMakeVisible (search);
    for (auto* b : { &random, &saveB, &import, &make, &folder, &back }) { b->setLookAndFeel (&lf); addAndMakeVisible (b); } random.getProperties().set ("main", true); random.onClick = [this] { if (! rows.empty()) list.selectRow (juce::Random::getSystemRandom().nextInt ((int) rows.size())); }; saveB.onClick = std::move (save); folder.onClick = [] { KingProcessor::presetFolder().createDirectory(); KingProcessor::presetFolder().revealToUser(); }; back.onClick = [this] { close(); }; import.onClick = std::move (imp); make.onClick = [this] { build ({}); };
    show ({}, {}, {});
}
void PresetBrowser::show (const String& f, const String& b, const String& words) { family = f; bank = b; search.setText (words, false); fill(); }
void PresetBrowser::fill()
{
    const auto words = juce::StringArray::fromTokens (search.getText().toLowerCase(), " ", ""); auto fits = [&words] (const String& hay) { const auto h = hay.toLowerCase(); for (auto& w : words) if (w.isNotEmpty() && ! h.contains (w)) return false; return true; }; const auto& all = factoryPresets(); rows.clear(); proc.tour.clear();
    for (int i = 0; i < (int) all.size(); ++i) { const auto& p = all[(size_t) i]; if ((family == "-") != binned.contains (p.name)) continue; if (family == "-") {} else if (family == "*" ? ! stars.contains (p.name) : family.isNotEmpty() && family != p.family) continue; if (bank.isNotEmpty() && bank != p.bank) continue; if (! fits (p.name + " " + p.bank + " " + p.family)) continue; rows.push_back (i); proc.tour.push_back (i); }
    if (family.isEmpty() || family == "User" || family == "*") for (int i = 0; i < files.size(); ++i) { const auto n = files[i].getFileNameWithoutExtension(); if ((family != "*" || stars.contains (n)) && fits (n + " user")) rows.push_back (-i - 1); }
    const auto& inst = banks::installed(); if (gen != banks::generation()) stock(); proc.tourGen = gen; if (family.isEmpty() || family == "*" || family == "-" || family.startsWithChar ('#')) for (size_t b = 0; b < inst.size(); ++b)
    {
        const auto& k_ = inst[b]; if (family.startsWithChar ('#') && family.substring (1) != k_.id) continue; for (size_t i = 0; i < k_.sounds.size(); ++i) { const auto& p = k_.sounds[i]; if ((family == "-") != binned.contains (p.name) || (family == "*" && ! stars.contains (p.name)) || (bank.isNotEmpty() && bank != p.style) || ! fits (p.name + " " + p.style + " " + k_.name + " " + k_.author)) continue; const int id = banks::base + (int) b * banks::stride + (int) i; rows.push_back (id); proc.tour.push_back (id); }
    }
    const juce::ScopedValueSetter<bool> q (quiet, true); shelfList.updateContent(); list.updateContent(); list.deselectAllRows(); for (size_t i = 0; i < rows.size(); ++i) if (nameOf (rows[i]) == proc.presetName && (rows[i] >= banks::base) == proc.expansion.isNotEmpty()) { list.selectRow ((int) i); break; } list.repaint(); shelfList.repaint(); repaint();
}
void PresetBrowser::Shelves::paintListBoxItem (int r, juce::Graphics& g, int w, int h, bool)
{
    if (r >= (int) b.shelves.size()) return; const auto& s = b.shelves[(size_t) r]; const bool on = s.family == b.family && s.bank == b.bank; const auto a = juce::Rectangle<int> (w, h); if (on) { g.setColour (b.skin.soft.withAlpha (.35f)); g.fillRect (a); g.setColour (b.skin.glow); g.fillRect (0, 0, 3, h); }
    g.setFont (brand::label ((float) h * (s.head ? .62f : .6f))); g.setColour (s.head ? brand::gold : Colour (0xffe6dccb)); g.drawText (s.family.startsWithChar ('#') && s.head ? s.title.toUpperCase() : s.title, a.withTrimmedLeft (h * (s.head ? 4 : 9) / 10).withTrimmedRight (h * 2), juce::Justification::centredLeft); g.setColour (Colour (0x99e6dccb)); g.setFont (brand::label ((float) h * .5f)); g.drawText (String (s.count), a.withTrimmedRight (h / 3), juce::Justification::centredRight);
}
void PresetBrowser::Shelves::listBoxItemClicked (int r, const juce::MouseEvent& e) { if (r >= (int) b.shelves.size()) return; if (e.mods.isPopupMenu() && b.shelves[(size_t) r].family.startsWithChar ('#')) b.bankMenu (b.shelves[(size_t) r].family.substring (1)); b.family = b.shelves[(size_t) r].family; b.bank = b.shelves[(size_t) r].bank; b.fill(); b.list.scrollToEnsureRowIsOnscreen (0); }
void PresetBrowser::bankMenu (const String& id)
{
    const int i = banks::indexOf (id); if (i < 0) return; const auto& q = banks::installed()[(size_t) i]; juce::Component::SafePointer<PresetBrowser> sp (this); juce::PopupMenu m; m.setLookAndFeel (&look); m.addSectionHeader (q.name + (q.author.isNotEmpty() ? " by " + q.author : String())); if (q.info.isNotEmpty()) m.addItem (q.info, false, false, nullptr);
    m.addItem ("Open in the bank builder", [sp, id] { if (sp != nullptr) sp->build (id); }); m.addItem ("Show the file", [f = q.file] { f.revealToUser(); }); m.addSeparator(); m.addItem ("Remove (moves the file to the recycle bin)", [sp, id] { banks::remove (id); if (sp != nullptr) { sp->family.clear(); sp->bank.clear(); sp->fill(); } }); m.showMenuAsync ({});
}
static juce::Path star (juce::Rectangle<float> r) { juce::Path p; p.addStar (r.getCentre(), 5, r.getWidth() * .2f, r.getWidth() * .48f); return p; }
void PresetBrowser::paintListBoxItem (int r, juce::Graphics& g, int w, int h, bool sel)
{
    if (r >= (int) rows.size()) return; const int id = rows[(size_t) r]; const auto n = nameOf (id); const auto a = juce::Rectangle<int> (w, h); if (sel) { g.setColour (skin.soft.withAlpha (.4f)); g.fillRect (a); } else if (r % 2 == 1) { g.setColour (Colour (0x0affffff)); g.fillRect (a); }
    const auto st = star (a.withWidth (h).toFloat().reduced ((float) h * .12f)); if (stars.contains (n)) { g.setColour (brand::gold); g.fillPath (st); } else { g.setColour (Colour (0x55e6dccb)); g.strokePath (st, juce::PathStrokeType (1)); }
    { const bool out = binned.contains (n); g.setColour (out ? skin.glow : Colour (0x33e6dccb)); const auto x = juce::Rectangle<int> (h, 0, h * 7 / 10, h).toFloat().reduced ((float) h * .16f, (float) h * .32f); g.drawLine ({ x.getTopLeft(), x.getBottomRight() }, 1.8f); g.drawLine ({ x.getBottomLeft(), x.getTopRight() }, 1.8f); }
    g.setFont (brand::label ((float) h * .64f)); g.setColour (sel ? juce::Colours::white : Colour (0xfff0e6d6)); g.drawText (n, a.withTrimmedLeft (h * 18 / 10).withTrimmedRight (w * 38 / 100), juce::Justification::centredLeft); g.setFont (brand::label ((float) h * .5f)); g.setColour (skin.glow.withAlpha (.8f)); const Bank* from = nullptr; const auto* bs = banks::sound (id, &from); g.drawText (bs != nullptr ? from->name + "  /  " + bs->style : id >= banks::base ? String() : id >= 0 ? factoryPresets()[(size_t) id].family + "  /  " + factoryPresets()[(size_t) id].bank : String ("Yours"), a.withTrimmedRight (h / 2), juce::Justification::centredRight);
}
void PresetBrowser::listBoxItemClicked (int r, const juce::MouseEvent& e)      // star = favourite, cross = never show me this again
{
    const int h = list.getRowHeight(); if (r >= (int) rows.size() || e.x >= h * 17 / 10) return; const auto n = nameOf (rows[(size_t) r]); auto count = [this] (const String& f, int c) { for (auto& s : shelves) if (s.family == f) s.count = c; };
    if (e.x < h) { KingProcessor::setFavourite (n, ! stars.contains (n)); stars = KingProcessor::favourites(); count ("*", stars.size()); list.repaintRow (r); }
    else { KingProcessor::setHidden (n, ! binned.contains (n)); binned = KingProcessor::hidden(); count ("-", binned.size()); const auto at = list.getViewport()->getViewPosition(); fill(); list.getViewport()->setViewPosition (at); }
    shelfList.repaint();
}
void PresetBrowser::selectedRowsChanged (int r) { if (quiet || r < 0 || r >= (int) rows.size()) return; const int id = rows[(size_t) r]; if (id >= banks::base) { if (gen != banks::generation()) return; proc.applyBankSound (id); } else if (id >= 0) proc.applyFactory (id); else proc.loadPreset (files[-id - 1]); changed(); }
void PresetBrowser::paint (juce::Graphics& g)
{
    brand::plate (g, getLocalBounds().toFloat().reduced (5 * k), skin, k); brand::crown (g, { 32 * k, 22 * k, 60 * k, 62 * k }, brand::gold.brighter (.4f), brand::oldGold); g.setFont (brand::stencil (33 * k)); g.setColour (brand::gold); g.drawText ("OCR AUDIO", juce::Rectangle<float> (104 * k, 22 * k, 260 * k, 34 * k), juce::Justification::centredLeft); g.setFont (brand::label (24 * k)); g.setColour (Colour (0xffe6dccb)); g.drawText (String ((int) rows.size()) + (rows.size() == 1 ? " SOUND" : " SOUNDS"), juce::Rectangle<float> (104 * k, 56 * k, 260 * k, 28 * k), juce::Justification::centredLeft);
}
void PresetBrowser::resized()
{
    k = (float) getWidth() / 1000; auto px = [this] (float v) { return juce::roundToInt (v * k); }; auto r = getLocalBounds().reduced (px (32), px (24)); auto top = r.removeFromTop (px (62)); top.removeFromLeft (px (330)); search.applyFontToAllText (brand::label (30 * k)); search.setBounds (top.reduced (0, px (4))); search.setIndents (px (14), px (10)); r.removeFromTop (px (12));
    auto low = r.removeFromBottom (px (54)); r.removeFromBottom (px (12)); const int w = (low.getWidth() - px (60)) / 6; for (auto* b : { &random, &saveB, &import, &make, &folder, &back }) { b->setBounds (low.removeFromLeft (w)); low.removeFromLeft (px (12)); } shelfList.setRowHeight (px (34)); list.setRowHeight (px (38)); shelfList.setBounds (r.removeFromLeft (px (300))); r.removeFromLeft (px (12)); list.setBounds (r);
}
