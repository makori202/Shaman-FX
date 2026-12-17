// Renders the SHAMAN FX window to PNG files (no DAW needed) so the UI can be checked on every CI build.
#include "../source/PluginProcessor.h"
#include "../source/PluginEditor.h"
using namespace juce;
static void shoot(ShamanFXEditor& ed, const File& f) {
    auto img = ed.createComponentSnapshot(ed.getLocalBounds(), true, 1.0f);
    f.deleteFile(); FileOutputStream out(f); PNGImageFormat png; png.writeImageToStream(img, out); out.flush();
    printf("wrote %s (%dx%d)\n", f.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
}
int main(int argc, char** argv) {
    ScopedJuceInitialiser_GUI gui;
    File dir = File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "snapshots"); dir.createDirectory();
    {
        ShamanFXProcessor p;
        std::unique_ptr<ShamanFXEditor> ed(dynamic_cast<ShamanFXEditor*>(p.createEditor()));
        ed->setSize(fxui::W, fxui::H);
        shoot(*ed, dir.getChildFile("ui_default.png"));
        // a tweaked state: a jungle preset, filter + motion engaged
        for (int i = 0; i < shamanfx::numPresets(); ++i) if (shamanfx::presets()[(size_t) i].name == "Tree Frogs Goa") { if (!p.favourites.count(i + 1)) p.toggleLiked(i + 1); if (!p.disliked.count(i + 3)) p.toggleDisliked(i + 3); ed->panel.showPreset(i); break; }
        auto set = [&](const char* id, float v) { if (auto* q = p.apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); };
        set("cutoff", 1200); set("res", 0.6f); set("drive", 6); set("lfodepth", 0.4f); set("envamt", -0.35f); set("ftype", 5); set("width", 1.4f); set("lfoshape", 1);
        ed->repaint(); shoot(*ed, dir.getChildFile("ui_tweaked.png"));
        // 2.14: a saved MY SOUND loaded, the RISE module open
        set("patternvar", 7); set("soundvar", 3); const auto f = p.saveMySound("Frogs Night"); p.loadMySound(f); set("sstart", 0.18f); set("send", 0.8f);
        std::function<void(Component&)> clickRise = [&](Component& c) { for (auto* ch : c.getChildren()) { if (auto* b = dynamic_cast<TextButton*>(ch)) if (b->getButtonText() == "RISE" && b->getProperties()["row"]) if (b->onClick) b->onClick();
            clickRise(*ch); } };
        clickRise(*ed); ed->repaint(); shoot(*ed, dir.getChildFile("ui_mysound_rise.png")); f.deleteFile();
        // 2.15.1 crash check: ONE-SHOTS on, then every category (some have no one-shots at all) - 2.15.0 crashed here
        std::function<void(Component&)> walk = [&](Component& c) { for (auto* ch : c.getChildren()) {
                if (auto* b = dynamic_cast<TextButton*>(ch)) if (b->getButtonText() == "ONE-SHOTS") { b->setToggleState(true, dontSendNotification); if (b->onClick) b->onClick(); }
                walk(*ch); } };
        walk(*ed); int lists = 0;
        std::function<void(Component&)> cats = [&](Component& c) { for (auto* ch : c.getChildren()) { if (auto* lb = dynamic_cast<ListBox*>(ch)) { if (lists++ == 0) for (int r = 0; r < lb->getModel()->getNumRows(); ++r) { lb->selectRow(r); ed->repaint(); } } cats(*ch); } };
        cats(*ed); shoot(*ed, dir.getChildFile("ui_oneshots.png")); printf("ONE-SHOTS through every category: no crash\n");
    }
    return 0;
}
