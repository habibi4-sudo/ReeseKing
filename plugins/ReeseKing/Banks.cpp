#include "Banks.h"
#include "PluginProcessor.h"
#include <juce_cryptography/juce_cryptography.h>
#include <map>
using juce::String;

namespace banks
{
static const juce::Identifier kBank ("BANK"), kSound ("SOUND"), kAudio ("AUDIO"), kState ("REESEKING");
static constexpr char kMagic[8] { 'T', 'R', 'K', 'E', 'X', 'P', 0, 1 };
static constexpr int kLevel = 2;      // goes up when sounds need controls that older versions don't have. 1 = 0.5, 2 = 0.6 (choir, ensemble, arpeggiator)
static constexpr juce::int64 mostBytes = 400ll << 20;

String newId() { return juce::Uuid().toString(); }
String cleanName (const String& s, int longest) { String o; for (auto p = s.getCharPointer(); ! p.isEmpty(); ++p) o << (*p < 32 ? String (" ") : String::charToString (*p)); return o.trim().substring (0, longest).trim(); }
juce::File named (const juce::File& f, const String& e) { return f.getFileName().endsWithIgnoreCase (e) ? f : f.getSiblingFile (f.getFileName() + e); }
juce::ValueTree soundOnly (juce::ValueTree s) { s = s.createCopy(); for (auto* n : { "uiScale", "skin", "bank", "index", "expansion" }) s.removeProperty (n, nullptr); return s; }
juce::ValueTree compact (juce::ValueTree s)
{
    s = soundOnly (s); std::array<float, king::count> v; for (int i = 0; i < king::count; ++i) v[(size_t) i] = king::defs()[(size_t) i].def; bool any = false; for (const auto& c : s) if (c.hasType ("PARAM")) if (const int i = king::find (c["id"].toString().toRawUTF8()); i >= 0) { v[(size_t) i] = (float) c["value"]; any = true; } if (! any) return s; s.removeAllChildren (nullptr);
    String o; for (int i = 0; i < king::count; ++i) if (! king::isSetting (i)) if (const auto& d = king::defs()[(size_t) i]; std::fabs (v[(size_t) i] - d.def) > 1e-6f) o << (o.isEmpty() ? "" : ",") << d.id << "=" << String (v[(size_t) i], 6).trimCharactersAtEnd ("0").trimCharactersAtEnd ("."); s.setProperty ("set", o.isEmpty() ? String ("-") : o, nullptr); return s;
}
bool readPreset (const juce::File& f, BankSound& out)
{
    auto x = f.getSize() < (64ll << 20) ? juce::parseXML (f) : nullptr; if (x == nullptr || ! x->hasTagName (kState.toString())) return false;
    out.name = cleanName (f.getFileNameWithoutExtension(), 40); out.style = "Custom"; out.state = soundOnly (juce::ValueTree::fromXml (*x)); return true;
}

String write (const Bank& b, const juce::File& f)
{
    if (cleanName (b.name, 40).isEmpty()) return "Give the bank a name first."; if (b.sounds.empty()) return "The bank is empty: add a sound first."; if ((int) b.sounds.size() > mostSounds) return "A bank holds up to " + String (mostSounds) + " sounds.";
    juce::ValueTree t (kBank); t.setProperty ("id", b.id, nullptr); t.setProperty ("name", cleanName (b.name, 40), nullptr); t.setProperty ("author", cleanName (b.author, 40), nullptr); t.setProperty ("info", cleanName (b.info, 200), nullptr); t.setProperty ("made", FX_VERSION, nullptr); t.setProperty ("level", kLevel, nullptr); std::map<String, bool> have;
    for (auto& s : b.sounds)
    {
        auto st = compact (s.state); if (const auto d = st["textureData"].toString(); d.isNotEmpty())
        { const auto id = juce::SHA256 (d.toRawUTF8(), d.getNumBytesAsUTF8()).toHexString().substring (0, 24); if (! have[id]) { have[id] = true; juce::ValueTree a (kAudio); a.setProperty ("id", id, nullptr); a.setProperty ("data", d, nullptr); t.addChild (a, (int) have.size() - 1, nullptr); } st.removeProperty ("textureData", nullptr); st.setProperty ("textureId", id, nullptr); }
        st.setProperty ("name", s.name, nullptr); juce::ValueTree q (kSound); q.setProperty ("name", s.name, nullptr); q.setProperty ("style", s.style, nullptr); q.addChild (st, -1, nullptr); t.addChild (q, -1, nullptr);
    }
    const auto text = t.toXmlString (juce::XmlElement::TextFormat().singleLine()); const auto size = (juce::int64) text.getNumBytesAsUTF8(); if (size > mostBytes) return "The bank is too big: its recordings add up to more than 400 MB."; juce::MemoryBlock packed; { juce::MemoryOutputStream m (packed, false); juce::GZIPCompressorOutputStream z (m, 9); if (! z.write (text.toRawUTF8(), (size_t) size)) return "Compressing failed."; }
    f.getParentDirectory().createDirectory(); juce::TemporaryFile temp (f); bool ok = false;      // written beside the target and swapped in, so a full disk never ruins an existing bank
    if (juce::FileOutputStream o (temp.getFile()); o.openedOk()) { ok = o.write (kMagic, 8) && o.writeInt64 (size); const auto sum = juce::SHA256 (packed).getRawData(); ok = ok && o.write (sum.getData(), sum.getSize()) && o.write (packed.getData(), packed.getSize()); o.flush(); ok = ok && o.getStatus().wasOk(); }
    return ok && temp.overwriteTargetFileWithTemporary() ? String() : "Couldn't write " + f.getFileName() + ". Is the folder writable and the disk not full?";
}

/** Our own files are four levels deep. Anything much deeper, or with a document type, was made to break the reader. */
static bool plainXml (const char* p, const char* end)
{
    int depth = 0; char quote = 0; bool tag = false; for (; p < end; ++p)
    {
        if (tag) { if (quote != 0) { if (*p == quote) quote = 0; } else if (*p == '"' || *p == '\'') quote = *p; else if (*p == '>') { if (p[-1] == '/') --depth; tag = false; } continue; }
        if (*p != '<') continue; tag = true; if (p + 1 < end && p[1] == '/') --depth; else if (p + 1 < end && p[1] == '?') { while (p < end && *p != '>') ++p; tag = false; } else if (p + 1 < end && p[1] == '!') return false; else if (++depth > 12) return false;
    } return depth == 0 && ! tag;
}
String read (const juce::File& f, Bank& out)
{
    const String broken = f.getFileName() + " is damaged or incomplete. Download or copy it again."; juce::FileInputStream in (f); if (! in.openedOk()) return "Couldn't open " + f.getFileName() + "."; char magic[8] {}; if (in.read (magic, 8) != 8 || std::memcmp (magic, kMagic, 6) != 0) return f.getFileName() + " isn't a Reese King bank."; if (magic[7] != kMagic[7]) return f.getFileName() + " was made with a newer version of The Reese King. Update the plug-in to open it.";
    const auto size = in.readInt64(); char sum[32] {}; if (size < 20 || size > mostBytes || in.getTotalLength() > mostBytes || in.read (sum, 32) != 32) return broken; juce::MemoryBlock packed; in.readIntoMemoryBlock (packed); const auto real = juce::SHA256 (packed).getRawData(); if (real.getSize() != 32 || std::memcmp (real.getData(), sum, 32) != 0) return broken;
    juce::MemoryBlock text; { juce::MemoryInputStream m (packed, false); juce::GZIPDecompressorInputStream z (&m, false, juce::GZIPDecompressorInputStream::zlibFormat); z.readIntoMemoryBlock (text, (int) size + 1); } if ((juce::int64) text.getSize() != size) return broken; const auto* c = static_cast<const char*> (text.getData()); if (! plainXml (c, c + size) || ! juce::CharPointer_UTF8::isValidString (c, (int) size)) return broken;
    const auto x = juce::parseXML (String::fromUTF8 (c, (int) size)); if (x == nullptr || ! x->hasTagName (kBank.toString())) return broken; const auto t = juce::ValueTree::fromXml (*x);
    if ((int) t.getProperty ("level", 1) > kLevel) return f.getFileName() + " needs a newer version of The Reese King.";
    Bank b; b.id = t["id"].toString().retainCharacters ("0123456789abcdefABCDEF").substring (0, 32); b.name = cleanName (t["name"].toString(), 40); b.author = cleanName (t["author"].toString(), 40); b.info = cleanName (t["info"].toString(), 200); b.file = f; if (b.id.isEmpty() || b.name.isEmpty()) return broken; std::map<String, juce::var> audio;
    for (const auto& q : t)
    {
        if (q.hasType (kAudio)) { audio[q["id"].toString()] = q["data"]; continue; } if (! q.hasType (kSound) || (int) b.sounds.size() >= mostSounds) continue; auto st = q.getChildWithName (kState); const auto n = cleanName (q["name"].toString(), 40); if (! st.isValid() || n.isEmpty()) continue; st = compact (st);
        if (const auto a = audio.find (st["textureId"].toString()); a != audio.end()) st.setProperty ("textureData", a->second, nullptr); st.removeProperty ("textureId", nullptr); st.removeProperty ("texture", nullptr);      // a path from somebody else's computer means nothing here
        auto style = cleanName (q["style"].toString(), 24); b.sounds.push_back ({ n, style.isEmpty() ? String ("Custom") : style, st });
    }
    if (b.sounds.empty()) return broken; out = std::move (b); return {};
}

//== Installed ==================================================================
juce::File folder() { const auto p = KingProcessor::presetFolder(); return p.getSiblingFile ("The Reese King Banks"); }
static std::vector<Bank> list; static String signature ("?"); static int gen = 0;
static juce::Array<juce::File> filesThere() { auto f = folder().findChildFiles (juce::File::findFiles, false, String ("*") + ending); f.sort(); return f; }
const std::vector<Bank>& installed()
{
    const auto files = filesThere(); String s (folder().getFullPathName()); for (auto& f : files) s << "|" << f.getFileName() << f.getSize() << ":" << f.getLastModificationTime().toMilliseconds(); if (s == signature) return list;
    signature = s; ++gen; list.clear(); for (auto& f : files) { Bank b; if (read (f, b).isNotEmpty() || list.size() > 900) continue; bool twice = false; for (auto& o : list) twice |= o.id == b.id; if (! twice) list.push_back (std::move (b)); }
    std::stable_sort (list.begin(), list.end(), [] (const Bank& a, const Bank& b) { return a.name.compareIgnoreCase (b.name) < 0; }); return list;
}
int generation() { return gen; }
int indexOf (const String& id) { const auto& l = installed(); for (size_t i = 0; i < l.size(); ++i) if (l[i].id == id) return (int) i; return -1; }
const BankSound* sound (int n, const Bank** bank) { n -= base; if (n < 0) return nullptr; const auto b = (size_t) (n / stride), s = (size_t) (n % stride); if (b >= list.size() || s >= list[b].sounds.size()) return nullptr; if (bank != nullptr) *bank = &list[b]; return &list[b].sounds[s]; }
String install (const juce::File& f, String& bankId)
{
    Bank b; if (const auto e = read (f, b); e.isNotEmpty()) return e; bankId = b.id; juce::File to; if (const int i = indexOf (b.id); i >= 0) to = list[(size_t) i].file;
    if (to == juce::File()) { folder().createDirectory(); auto n = juce::File::createLegalFileName (b.name).trim(); if (n.isEmpty()) n = "Bank"; to = folder().getChildFile (n + ending); for (int i = 2; to.exists() && to != f; ++i) to = folder().getChildFile (n + " " + String (i) + ending); } if (to == f) { signature = "?"; return {}; }
    juce::TemporaryFile temp (to); if (! f.copyFileTo (temp.getFile()) || ! temp.overwriteTargetFileWithTemporary()) return "Couldn't copy the bank into " + folder().getFullPathName() + "."; signature = "?"; installed(); return {};
}
String remove (const String& id) { const int i = indexOf (id); if (i < 0) return {}; const auto f = list[(size_t) i].file; const bool ok = f.moveToTrash() || f.deleteFile(); signature = "?"; installed(); return ok ? String() : "Couldn't remove " + f.getFileName() + "."; }
}
