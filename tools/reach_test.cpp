/* ReachTest: does a project from before the filter envelope's longer reach (SwtdReach.h) still sound the same?
 * -DSWTD_REACH=ON builds it, linked with the plugin. A new project must come back as it was, an old one (the same without
 * the mark) with its ENV AMOUNT knobs converted once - and nothing else moved. */
#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/EnvReach.h"
#include <cstdio>

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter();

static std::vector<float> values(juce::AudioProcessor &p)
{
    std::vector<float> v;
    for (auto *x : p.getParameters())
        v.push_back(dynamic_cast<juce::RangedAudioParameter *>(x) ? static_cast<juce::RangedAudioParameter *>(x)->convertFrom0to1(x->getValue()) : x->getValue());
    return v;
}
static void unmark(juce::XmlElement &x)
{
    x.removeAttribute("envReach");
    for (auto *c : x.getChildIterator())
        unmark(*c);
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    int bad = 0, knobs = 0;
    for (float at : {1.0f, 0.93f, 0.8f, 0.7f, 0.55f, 0.3f, 0.0f}) {
        std::unique_ptr<juce::AudioProcessor> a(createPluginFilter()), b(createPluginFilter()), c(createPluginFilter()), d(createPluginFilter());
        for (auto *q : {a.get(), b.get(), c.get(), d.get()})
            q->prepareToPlay(48000.0, 256);
        for (auto *x : a->getParameters())
            if (x->getName(100).containsIgnoreCase("env") || x->getName(100).containsIgnoreCase("eg") || x->getName(100).containsIgnoreCase("contour"))
                x->setValueNotifyingHost(at);
        const auto va = values(*a);
        juce::MemoryBlock now, old, again;
        a->getStateInformation(now);
        b->setStateInformation(now.getData(), (int)now.getSize());
        auto xml = juce::AudioProcessor::getXmlFromBinary(now.getData(), (int)now.getSize());
        if (!xml || !xml->hasAttribute("envReach")) { std::printf("FAIL no mark in the project\n"); return 1; }
        unmark(*xml);
        juce::AudioProcessor::copyXmlToBinary(*xml, old);
        c->setStateInformation(old.getData(), (int)old.getSize());
        c->getStateInformation(again);
        d->setStateInformation(again.getData(), (int)again.getSize());
        const auto vb = values(*b), vc = values(*c), vd = values(*d);
        for (size_t i = 0; i < va.size(); i++) {
            const auto name = a->getParameters()[(int)i]->getName(60);
            if (std::abs(va[i] - vb[i]) > 1e-4f) { bad++; std::printf("FAIL new project: %s %g -> %g\n", name.toRawUTF8(), va[i], vb[i]); }
            if (std::abs(vc[i] - vd[i]) > 1e-4f) { bad++; std::printf("FAIL converted twice: %s %g -> %g\n", name.toRawUTF8(), vc[i], vd[i]); }
            if (std::abs(va[i] - vc[i]) <= 1e-4f) continue;
            if (at == 1.0f) { knobs++; std::printf("converted: %s %g -> %g\n", name.toRawUTF8(), va[i], vc[i]); }
            if (std::abs(swtd_reach_upgrade(&ENV_REACH, va[i]) - vc[i]) > 2e-3f + 0.01f * ENV_REACH.step) { bad++; std::printf("FAIL old project: %s %g -> %g, not %g\n", name.toRawUTF8(), va[i], vc[i], swtd_reach_upgrade(&ENV_REACH, va[i])); }
        }
    }
    std::printf("%s: %d ENV AMOUNT knobs, %d faults\n", bad || !knobs ? "FAIL" : "ok", knobs, bad);
    return bad || !knobs ? 1 : 0;
}
