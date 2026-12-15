#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "SwtdHelp.h"
static const swtd::TipText kTips[] = { { "CUTOFF", "Bright or dark, the filter." }, { "SYNC", "Hard sync." } };
struct Proc : juce::AudioProcessor {
    juce::AudioParameterFloat *cut = new juce::AudioParameterFloat({"cut",1}, "Filter Cutoff", 20.f, 20000.f, 1000.f);
    juce::AudioParameterBool *sync = new juce::AudioParameterBool({"sync",1}, "Osc Sync", false);
    Proc() { addParameter(cut); addParameter(sync); }
    const juce::String getName() const override { return "t"; }
    void prepareToPlay(double,int) override {} void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    double getTailLengthSeconds() const override { return 0; } bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; } juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; } int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {} const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {} void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*,int) override {}
};
struct Panel : juce::Component { void paint(juce::Graphics&) override {} };   /* painted knobs, like the plugins */
int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    Proc p;
    juce::Component ed; Panel panel;
    ed.setSize(600, 300); ed.setVisible(true); ed.addAndMakeVisible(panel); panel.setBounds(0, 0, 600, 300);
    juce::Slider realSlider; ed.addAndMakeVisible(realSlider); realSlider.setBounds(400, 200, 100, 40);
    int fails = 0;
    {
        swtd::Tips tips { &ed, "t", kTips };
        tips.setFinder([&](juce::Component &c, juce::Point<int> pt) -> swtd::Found {
            swtd::Found f;
            if (&c == &panel) {
                if (juce::Rectangle<int>(50, 50, 60, 60).contains(pt)) { f.param = p.cut; f.label = "CUTOFF"; }
                if (juce::Rectangle<int>(200, 60, 40, 30).contains(pt)) { f.param = p.sync; f.label = "SYNC"; }
            }
            if (&c == &realSlider) { f.param = p.cut; f.label = "CUTOFF"; }
            return f;
        });
        for (int i = 0; i < 4; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil(800);
        std::vector<juce::Component*> ctl;
        for (auto *c : ed.getChildren()) if (c->getTitle() == "Controls") for (auto *k : c->getChildren()) ctl.push_back(k);
        printf("proxies: %d\n", (int)ctl.size());
        for (auto *k : ctl) {
            auto hh = k->createAccessibilityHandler(); auto *h = hh.get();
            printf("  role=%d title='%s' desc='%s' value='%s' bounds=%s\n", (int)h->getRole(), k->getTitle().toRawUTF8(),
                   k->getDescription().toRawUTF8(), h->getValueInterface()->getCurrentValueAsString().toRawUTF8(), k->getBounds().toString().toRawUTF8());
        }
        if (ctl.size() != 2) fails++;
        else {
            auto h0 = ctl[0]->createAccessibilityHandler(); auto *h = h0.get();
            if (h->getRole() != juce::AccessibilityRole::slider || !ctl[0]->getTitle().startsWith("CUTOFF")) fails++;
            ctl[0]->keyPressed(juce::KeyPress(juce::KeyPress::endKey));
            if (p.cut->get() < 19999.f) { fails++; printf("End key did not set max\n"); }
            auto t0 = ctl[1]->createAccessibilityHandler(); auto *t = t0.get();
            t->getActions().invoke(juce::AccessibilityActionType::press);
            if (!p.sync->get() || !t->getCurrentState().isChecked()) { fails++; printf("toggle failed\n"); }
            if (!ctl[0]->getBounds().contains(juce::Rectangle<int>(55, 55, 50, 50))) { fails++; printf("bounds\n"); }
        }
        printf("real slider title='%s'\n", realSlider.getTitle().toRawUTF8());
        if (!realSlider.getTitle().startsWith("CUTOFF")) fails++;
        /* the mouse still reaches the panel */
        if (ed.getComponentAt(80, 80) != &panel) { fails++; printf("layer blocks the mouse\n"); }
        /* visual tooltip text unchanged */
    }
    printf(fails ? "FAIL %d\n" : "OK\n", fails);
    return fails;
}
