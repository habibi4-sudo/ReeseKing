#include "BankPage.h"
using juce::String; using juce::Colour; using Safe = juce::Component::SafePointer<BankPage>;
static const Colour ink (0xffe6dccb);
juce::File BankPage::draftFile() { return KingProcessor::presetFolder().getSiblingFile ("The Reese King Bank Draft").withFileExtension ("tmp"); }

BankPage::BankPage (KingProcessor& p, const Skin& s, const String& open, std::function<void()> ch, std::function<void()> close) : Page (p, s, "BANK BUILDER", std::move (close)), changed (std::move (ch))
{
    files = KingProcessor::userPresets(); left.setModel (&leftRows); inside.setModel (&rightRows); left.setMultipleSelectionEnabled (true); inside.setMultipleSelectionEnabled (true); left.setTitle ("Your presets"); inside.setTitle ("Sounds in this bank");
    for (auto* l : { &left, &inside }) { l->setColour (juce::ListBox::backgroundColourId, Colour (0xff0b0a0b)); l->setColour (juce::ListBox::outlineColourId, brand::gold.withAlpha (.3f)); l->setOutlineThickness (1); l->getVerticalScrollBar().setColour (juce::ScrollBar::thumbColourId, brand::oldGold); addAndMakeVisible (l); }
    int limit[] { 40, 40, 200, 40, 24 }, n = 0; const char* const hints[] { "Name of the bank", "Made by", "A line about it (optional)", "Name of the sound", "Style: Bass, Lead, Pads..." }; for (auto* e : { &name, &author, &info, &soundName, &soundStyle }) { brand::field (*e, skin); e->setTextToShowWhenEmpty (hints[n], Colour (0x77f6ead6)); e->setTitle (hints[n]); e->setInputRestrictions (limit[n++]); addAndMakeVisible (e); }
    name.onTextChange = [this] { bank.name = name.getText(); touched(); }; author.onTextChange = [this] { bank.author = author.getText(); touched(); }; info.onTextChange = [this] { bank.info = info.getText(); touched(); };
    soundName.onTextChange = [this] { if (const int r = inside.getSelectedRow(); ! quiet && inside.getNumSelectedRows() == 1 && r < (int) bank.sounds.size() && banks::cleanName (soundName.getText(), 40).isNotEmpty()) { bank.sounds[(size_t) r].name = banks::cleanName (soundName.getText(), 40); inside.repaintRow (r); touched(); } };
    soundStyle.onTextChange = [this] { if (quiet) return; const auto t = banks::cleanName (soundStyle.getText(), 24); const auto rows = inside.getSelectedRows(); for (int i = 0; i < rows.size(); ++i) if (rows[i] < (int) bank.sounds.size()) bank.sounds[(size_t) rows[i]].style = t.isEmpty() ? String ("Custom") : t; inside.repaint(); touched(); };
    auto button = [this] (const String& t, std::function<void()> f, bool main = false) { auto* b = buttons.add (new juce::TextButton (t)); b->onClick = std::move (f); b->getProperties().set ("main", main); addAndMakeVisible (b); };
    button ("ADD  >", [this] { juce::StringArray f; const auto r = left.getSelectedRows(); for (int i = 0; i < r.size(); ++i) f.add (files[r[i]].getFullPathName()); if (f.isEmpty()) say ("Select presets on the left first.", false); else addPresets (f); });
    button ("ADD ALL", [this] { juce::StringArray f; for (auto& x : files) f.add (x.getFullPathName()); if (f.isEmpty()) say ("You have no saved presets yet. Use ADD CURRENT SOUND.", false); else addPresets (f); });
    button ("ADD FILES...", [this] { Safe sp (this); chooser = std::make_unique<juce::FileChooser> ("Presets", KingProcessor::presetFolder(), "*.reeseking"); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [sp] (const juce::FileChooser& c) { if (sp == nullptr) return; juce::StringArray f; for (auto& x : c.getResults()) f.add (x.getFullPathName()); if (! f.isEmpty()) sp->addPresets (f); }); });
    button ("ADD CURRENT SOUND", [this] { addCurrent(); }); button ("UP", [this] { move (-1); }); button ("DOWN", [this] { move (1); }); button ("REMOVE", [this] { removeChosen(); });
    button ("NEW", [this] { Safe sp (this); if (bank.sounds.empty()) { fresh(); return; } juce::PopupMenu m; m.setLookAndFeel (&look); m.addSectionHeader ("Empty the builder? Exported files stay."); m.addItem ("Yes, start a new bank", [sp] { if (sp != nullptr) sp->fresh(); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (buttons[7])); });
    button ("OPEN...", [this] { askOpen(); }); button ("INSTALL HERE", [this] { installHere(); }); button ("EXPORT .trkExp", [this] { askExport(); }, true);
    bank.id = banks::newId(); if (open.isNotEmpty()) { if (const int i = banks::indexOf (open); i >= 0) load (banks::installed()[(size_t) i]); } else if (Bank d; draftFile().existsAsFile() && banks::read (draftFile(), d).isEmpty()) load (d);
    if (bank.sounds.empty()) say ("Add presets from the left, or the sound you hear now.");
}
BankPage::~BankPage() { readTexts(); if (dirty && ! bank.sounds.empty()) { auto b = bank; if (banks::cleanName (b.name, 40).isEmpty()) b.name = "Untitled"; banks::write (b, draftFile()); } left.setModel (nullptr); inside.setModel (nullptr); }

void BankPage::say (const String& s, bool ok) { status = s; good = ok; repaint(); }
void BankPage::readTexts() { bank.name = name.getText(); bank.author = author.getText(); bank.info = info.getText(); }
void BankPage::touched() { if (! quiet) { dirty = true; save = 90; } repaint (box (508, 100, 460, 80)); }
void BankPage::timerCallback() { Page::timerCallback(); if (save > 0 && --save == 0 && ! bank.sounds.empty()) { auto b = bank; if (banks::cleanName (b.name, 40).isEmpty()) b.name = "Untitled"; banks::write (b, draftFile()); dirty = false; } }      // the draft survives closing the window, the DAW or a crash
void BankPage::load (Bank b) { bank = std::move (b); bank.file = juce::File(); const juce::ScopedValueSetter<bool> q (quiet, true); name.setText (bank.name, false); author.setText (bank.author, false); info.setText (bank.info, false); inside.updateContent(); inside.deselectAllRows(); soundName.clear(); soundStyle.clear(); dirty = true; save = 90; say (String ((int) bank.sounds.size()) + " sounds in \"" + bank.name + "\"."); }
void BankPage::fresh() { draftFile().deleteFile(); Bank b; b.id = banks::newId(); b.author = bank.author; load (std::move (b)); dirty = false; save = 0; say ("A new, empty bank."); }
void BankPage::add (BankSound s)
{
    const auto plain = s.name; for (int i = 2; ; ++i) { bool taken = false; for (auto& o : bank.sounds) taken |= o.name == s.name; if (! taken) break; s.name = plain.substring (0, 36) + " " + String (i); } bank.sounds.push_back (std::move (s));
}
void BankPage::addPresets (const juce::StringArray& f)
{
    int n = 0, bad = 0; for (auto& x : f) { if (juce::File (x).isDirectory()) { continue; } BankSound s; if ((int) bank.sounds.size() < banks::mostSounds && banks::readPreset (juce::File (x), s)) { add (std::move (s)); ++n; } else ++bad; }
    show(); touched(); say (String (n) + (n == 1 ? " sound added." : " sounds added.") + (bad > 0 ? " " + String (bad) + " couldn't be read." : String()), bad == 0);
}
void BankPage::addCurrent() { if ((int) bank.sounds.size() >= banks::mostSounds) { say ("The bank is full.", false); return; } BankSound s { banks::cleanName (proc.presetName, 40), "Custom", proc.soundNow() }; if (s.name.isEmpty()) s.name = "Untitled"; add (std::move (s)); show(); touched(); say ("\"" + bank.sounds.back().name + "\" added, exactly as it sounds now."); }
/** After adding: the list grows and the newest sound is ready to be named. */
void BankPage::show() { inside.updateContent(); const juce::ScopedValueSetter<bool> q (quiet, true); if (! bank.sounds.empty()) { inside.selectRow ((int) bank.sounds.size() - 1); soundName.setText (bank.sounds.back().name, false); soundStyle.setText (bank.sounds.back().style, false); } }
void BankPage::removeChosen()
{
    const auto r = inside.getSelectedRows(); if (r.isEmpty()) { say ("Select sounds on the right first.", false); return; } for (int i = r.size(); --i >= 0;) if (r[i] < (int) bank.sounds.size()) bank.sounds.erase (bank.sounds.begin() + r[i]);
    { const juce::ScopedValueSetter<bool> q (quiet, true); inside.deselectAllRows(); inside.updateContent(); soundName.clear(); soundStyle.clear(); } touched(); if (bank.sounds.empty()) draftFile().deleteFile(); say (String (r.size()) + " taken out. Your saved presets are untouched.");
}
void BankPage::move (int by)
{
    const int r = inside.getSelectedRow(), to = r + by; if (inside.getNumSelectedRows() != 1) { say ("Select one sound on the right to move it.", false); return; } if (to < 0 || to >= (int) bank.sounds.size()) return; std::swap (bank.sounds[(size_t) r], bank.sounds[(size_t) to]); const juce::ScopedValueSetter<bool> q (quiet, true); inside.selectRow (to); inside.repaint(); dirty = true; save = 90;
}
String BankPage::exportTo (const juce::File& f)
{
    readTexts(); const auto to = banks::named (f, banks::ending); const auto e = banks::write (bank, to); if (e.isNotEmpty()) say (e, false); else say ("Exported " + to.getFileName() + ": " + String ((int) bank.sounds.size()) + " sounds, " + juce::File::descriptionOfSizeInBytes (to.getSize()) + "."); return e;
}
void BankPage::askExport()
{
    readTexts(); if (banks::cleanName (bank.name, 40).isEmpty() || bank.sounds.empty()) { say (bank.sounds.empty() ? "The bank is empty: add a sound first." : "Give the bank a name first.", false); return; } Safe sp (this);
    chooser = std::make_unique<juce::FileChooser> ("Export expansion bank", juce::File::getSpecialLocation (juce::File::userDesktopDirectory).getChildFile (juce::File::createLegalFileName (banks::cleanName (bank.name, 40)) + banks::ending), String ("*") + banks::ending); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [sp] (const juce::FileChooser& c) { if (sp != nullptr && c.getResult() != juce::File()) sp->exportTo (c.getResult()); });
}
String BankPage::openBank (const juce::File& f) { Bank b; const auto e = banks::read (f, b); if (e.isNotEmpty()) say (e, false); else load (std::move (b)); return e; }
void BankPage::askOpen()
{
    Safe sp (this); chooser = std::make_unique<juce::FileChooser> ("Open a bank to work on", banks::folder(), String ("*") + banks::ending); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [sp] (const juce::FileChooser& c) { if (sp != nullptr && c.getResult() != juce::File()) sp->openBank (c.getResult()); });
}
void BankPage::installHere()
{
    readTexts(); const juce::TemporaryFile temp (banks::ending); String id; auto e = banks::write (bank, temp.getFile()); if (e.isEmpty()) e = banks::install (temp.getFile(), id); if (e.isNotEmpty()) { say (e, false); return; } say ("Installed. \"" + banks::cleanName (bank.name, 40) + "\" is in the preset browser now."); changed();
}

//== Lists ======================================================================
void BankPage::Rows::selectedRowsChanged (int r)      // a click plays it
{
    if (p.quiet) return; auto& l = mine ? p.left : p.inside; const int n = l.getNumSelectedRows();
    if (mine) { if (n == 1 && r >= 0 && r < p.files.size()) { p.proc.loadPreset (p.files[r]); p.changed(); } return; }
    const juce::ScopedValueSetter<bool> q (p.quiet, true); if (n != 1 || r < 0 || r >= (int) p.bank.sounds.size()) { p.soundName.clear(); p.soundStyle.clear(); return; } const auto& s = p.bank.sounds[(size_t) r]; p.soundName.setText (s.name, false); p.soundStyle.setText (s.style, false); p.proc.audition (s, p.bank.name.isEmpty() ? String ("New bank") : p.bank.name); p.changed();
}
void BankPage::Rows::paintListBoxItem (int r, juce::Graphics& g, int w, int h, bool sel)
{
    const auto a = juce::Rectangle<int> (w, h); if (sel) { g.setColour (p.skin.soft.withAlpha (.4f)); g.fillRect (a); } else if (r % 2 == 1) { g.setColour (Colour (0x0affffff)); g.fillRect (a); } g.setFont (brand::label ((float) h * .64f)); g.setColour (sel ? juce::Colours::white : Colour (0xfff0e6d6)); const int in = h / 3;
    if (mine) { g.drawText (getNameForRow (r), a.reduced (in, 0), juce::Justification::centredLeft); return; } if (r >= (int) p.bank.sounds.size()) return; const auto& s = p.bank.sounds[(size_t) r]; g.setColour (ink.withAlpha (.45f)); g.drawText (String (r + 1), a.withWidth (h * 3 / 2), juce::Justification::centred); g.setColour (sel ? juce::Colours::white : Colour (0xfff0e6d6)); g.drawText (s.name, a.withTrimmedLeft (h * 3 / 2).withTrimmedRight (w * 34 / 100), juce::Justification::centredLeft); g.setFont (brand::label ((float) h * .5f)); g.setColour (p.skin.glow.withAlpha (.85f)); g.drawText (s.style + (s.state["textureData"].toString().isNotEmpty() ? "  +  audio" : ""), a.withTrimmedRight (in), juce::Justification::centredRight);
}

//== Layout =====================================================================
void BankPage::place()
{
    const float h = 44; for (auto* e : { &name, &author, &info, &soundName, &soundStyle }) { e->applyFontToAllText (brand::label (26 * k)); e->setIndents (px (12), px (8)); } name.setBounds (box (50, 136, 520, h)); author.setBounds (box (582, 136, 370, h)); info.setBounds (box (50, 188, 902, h));
    left.setRowHeight (px (34)); inside.setRowHeight (px (34)); left.setBounds (box (50, 300, 384, 432)); inside.setBounds (box (476, 300, 476, 380)); soundName.setBounds (box (476, 690, 256, h)); soundStyle.setBounds (box (742, 690, 210, h));
    const float b[][3] { { 50, 742, 120 }, { 178, 742, 120 }, { 306, 742, 128 }, { 50, 796, 384 }, { 476, 742, 152 }, { 638, 742, 152 }, { 800, 742, 152 }, { 34, 914, 150 }, { 194, 914, 150 }, { 354, 914, 260 }, { 624, 914, 344 } }; for (int i = 0; i < buttons.size(); ++i) buttons[i]->setBounds (box (b[i][0], b[i][1], b[i][2], i >= 7 ? 54.f : 46.f));
}
void BankPage::draw (juce::Graphics& g)
{
    section (g, 34, 92, 934, 152, "THE BANK"); section (g, 34, 254, 416, 600, "YOUR SAVED PRESETS"); section (g, 460, 254, 508, 600, "IN THIS BANK"); g.setFont (brand::label (22 * k)); g.setColour (ink.withAlpha (.7f)); g.drawText (String ((int) bank.sounds.size()) + (bank.sounds.size() == 1 ? " SOUND" : " SOUNDS"), box (700, 263, 250, 28), juce::Justification::centredRight);
    g.setFont (brand::label (19 * k)); g.drawFittedText ("Click a sound to hear it. Select several to give them one style.", box (476, 794, 474, 50), juce::Justification::centredLeft, 2, .8f); g.setFont (brand::label (25 * k)); g.setColour (good ? brand::gold : skin.glow); g.drawFittedText (status, box (40, 864, 922, 40), juce::Justification::centredLeft, 1, .6f);
}
