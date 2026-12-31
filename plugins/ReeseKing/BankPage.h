// The bank builder: put your own sounds together, give them styles, save one compressed .trkExp file.
#pragma once
#include "Pages.h"

class BankPage : public Page
{
public:
    /** open = id of an installed bank to work on, empty = carry on with the draft. */
    BankPage (KingProcessor&, const Skin&, const juce::String& open, std::function<void()> changed, std::function<void()> close); ~BankPage() override;
    void addPresets (const juce::StringArray& files);                    // .reeseking files, also dropped on the window
    juce::String openBank (const juce::File&);
    juce::String exportTo (const juce::File&);
    void addCurrent();
    Bank& getBank() { return bank; }
    void setTexts (const juce::String& n, const juce::String& by, const juce::String& about) { name.setText (n); author.setText (by); info.setText (about); }
    void choose (int row) { inside.selectRow (row); }
private:
    struct Rows : juce::ListBoxModel
    {
        BankPage& p; bool mine; Rows (BankPage& x, bool m) : p (x), mine (m) {}
        int getNumRows() override { return mine ? p.files.size() : (int) p.bank.sounds.size(); }
        void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
        void selectedRowsChanged (int) override; void listBoxItemDoubleClicked (int r, const juce::MouseEvent&) override { if (mine && r >= 0 && r < p.files.size()) p.addPresets ({ p.files[r].getFullPathName() }); }
        void deleteKeyPressed (int) override { if (! mine) p.removeChosen(); }
        juce::String getNameForRow (int r) override { return mine ? (r < p.files.size() ? p.files[r].getFileNameWithoutExtension() : juce::String()) : (r < (int) p.bank.sounds.size() ? p.bank.sounds[(size_t) r].name : juce::String()); }
    };
    void place() override; void draw (juce::Graphics&) override; void timerCallback() override;
    void add (BankSound); void removeChosen(); void move (int by); void show(); void touched(); void readTexts(); void say (const juce::String&, bool good = true); void fresh(); void askExport(); void askOpen(); void installHere(); void load (Bank);
    static juce::File draftFile();
    std::function<void()> changed; Bank bank; juce::Array<juce::File> files; Rows leftRows { *this, true }, rightRows { *this, false }; juce::ListBox left, inside; juce::TextEditor name, author, info, soundName, soundStyle; juce::OwnedArray<juce::TextButton> buttons; juce::String status; bool good = true, quiet = false, dirty = false; int save = 0; std::unique_ptr<juce::FileChooser> chooser;
};
