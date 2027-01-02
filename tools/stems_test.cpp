/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz */
/* StemsTest: the plugin's STEMS key really makes its stems (SwtdStems.h). Linked with the plugin, no window needed.
 * STEMS_PROG="n": with that program. STEMS_DIR: where the files stay. */
#include <juce_audio_utils/juce_audio_utils.h>
#include "../SwtdStems.h"
#include <cstdio>
namespace juce { namespace detail { bool dispatchNextMessageOnSystemQueue(bool returnIfNoPendingMessages); } }
static int bad = 0;
static void ok(bool good, const juce::String &s) { std::printf("%s %s\n", good ? "ok  " : "FAIL", s.toRawUTF8()); std::fflush(stdout); bad += !good; }
static void pump(int ms) { const auto t = juce::Time::getMillisecondCounter(); while (juce::Time::getMillisecondCounter() - t < (juce::uint32)ms) if (!juce::detail::dispatchNextMessageOnSystemQueue(true)) juce::Thread::sleep(1); }
using Buf = juce::AudioBuffer<float>;
static Buf load(const juce::File &f) { juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatReader> r(w.createReaderFor(new juce::FileInputStream(f), true)); Buf b; if (r) { b.setSize(2, (int)r->lengthInSamples); r->read(&b, 0, b.getNumSamples(), 0, true, true); } return b; }
static double db(const Buf &b) { double s = 0; for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) s += (double)b.getSample(c, i) * b.getSample(c, i); return 10 * std::log10(s / juce::jmax(1, b.getNumSamples() * b.getNumChannels()) + 1e-20); }
static int onset(const Buf &b) { const float t = b.getMagnitude(0, b.getNumSamples()) * .1f; for (int i = 0; i < b.getNumSamples(); ++i) if (std::fabs(b.getSample(0, i)) > t) return i; return -1; }

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    auto *h = dynamic_cast<swtd::stems::Host *>(p.get());
    ok(h != nullptr, "the plugin makes stems");
    if (!h) return 1;
    p->enableAllBuses();
    p->setRateAndBufferSizeDetails(48000, 512);
    p->prepareToPlay(48000, 512);
    if (const auto s = juce::SystemStats::getEnvironmentVariable("STEMS_PROG", {}); s.isNotEmpty()) p->setCurrentProgram(s.getIntValue());
    pump(300);
    /* STEMS_SHOT=FILE.png: only a picture of the window, twice its size, to see where the key sits */
    if (const auto f = juce::SystemStats::getEnvironmentVariable("STEMS_SHOT", {}); f.isNotEmpty()) {
        std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditorIfNeeded());
        if (const auto w = juce::SystemStats::getEnvironmentVariable("STEMS_W", {}).getIntValue(); w > 0) ed->setSize(w, juce::roundToInt((double)w * ed->getHeight() / ed->getWidth()));
        ed->setVisible(true);
        pump(3000);
        const auto im = ed->createComponentSnapshot(ed->getLocalBounds(), true, 2.0f);
        juce::File out(f);
        out.deleteFile();
        juce::FileOutputStream o(out);
        juce::PNGImageFormat().writeImageToStream(im, o);
        printf("%s %dx%d\n", f.toRawUTF8(), im.getWidth(), im.getHeight());
        return 0;
    }
    Buf idle(juce::jmax(2, p->getTotalNumOutputChannels()), 512);
    juce::MidiBuffer m;
    auto live = [&] { float k = 0; for (int i = 0; i < 40; ++i) { idle.clear(); p->processBlock(idle, m); k = juce::jmax(k, idle.getMagnitude(0, 512)); } return k; };
    float own = live();   /* (a drone, or a sequencer of its own that runs from the start) */
    juce::Array<juce::File> got;
    Buf before;
    for (int round = 0; round < 2; ++round) {
        const auto job = h->stemJob();
        bool over = false;
        const auto t0 = juce::Time::getMillisecondCounter();
        auto x = swtd::stems::Export::start(*p, *h, [&](swtd::stems::Export &) { over = true; });
        float heard = 0;
        while (!over && juce::Time::getMillisecondCounter() - t0 < 240000) { heard = juce::jmax(heard, live()); pump(20); }
        if (over && x->state == 2 && round == 0 && p->getCurrentProgram() + 1 < p->getNumPrograms()) {   /* the one it starts with is empty: the next */
            ok(!x->folder.exists() && x->files.isEmpty(), "an empty pattern: no folder");
            p->setCurrentProgram(p->getCurrentProgram() + 1);
            pump(300);
            live();
            round = -1;
            continue;
        }
        ok(over && x->state == 1, "made in " + juce::String((juce::Time::getMillisecondCounter() - t0) / 1000.0, 1) + " s: " + x->folder.getFileName());
        if (own < 1e-3f) ok(heard < 1e-3f, "the open plugin stays quiet meanwhile"); else std::printf("     (the open plugin plays by itself: peak %.2f)\n", own);
        if (!over || x->state != 1) return 1;
        const auto want = (int)std::llround(job.length() * 60.0 / juce::jlimit(20.0, 400.0, job.bpm) * 48000) + (int)(job.tail * 48000);
        Buf sum(2, want), mix, fx;
        sum.clear();
        int stems = 0, first = want;
        bool same = true, finite = true;
        for (auto &f : x->files) {
            auto b = load(f);
            same &= b.getNumSamples() == want;
            for (int i = 0; i < b.getNumSamples(); ++i) finite &= std::isfinite(b.getSample(0, i));
            if (round == 0) std::printf("     %-44s %6.1f dB  peak %.2f  from %d\n", f.getFileName().toRawUTF8(), db(b), b.getMagnitude(0, b.getNumSamples()), onset(b));
            if (f.getFileName().endsWith(" MIX.wav")) { mix = b; continue; }
            if (f.getFileName().endsWith(" FX.wav")) fx = b; else { ++stems; first = juce::jmin(first, onset(b)); }
            for (int c = 0; c < 2; ++c) sum.addFrom(c, 0, b, c, 0, juce::jmin(want, b.getNumSamples()));
        }
        ok(same && finite, "every file is " + juce::String(want / 48000.0, 2) + " s long (" + juce::String(job.length(), 2) + " beats and what rings)");
        ok(stems >= 1, juce::String(stems) + " tracks");
        ok(mix.getNumSamples() == want && db(mix) > -50, "the mix plays");
        if (fx.getNumSamples() == want && mix.getNumSamples() == want) {
            Buf d(mix);
            for (int c = 0; c < 2; ++c) d.addFrom(c, 0, fx, c, 0, want, -1.0f);
            ok(db(d) - db(mix) > -20, "FX is not the whole mix once more");
        }
        if (mix.getNumSamples() == want) {
            /* the stems together against the mix: one gain for all (a master stage may sit on the mix) */
            double a = 0, c2 = 0;
            for (int c = 0; c < 2; ++c) for (int i = 0; i < want; ++i) { a += (double)sum.getSample(c, i) * mix.getSample(c, i); c2 += (double)sum.getSample(c, i) * sum.getSample(c, i); }
            const double g = c2 > 0 ? a / c2 : 0;
            Buf rest(mix);
            for (int c = 0; c < 2; ++c) rest.addFrom(c, 0, sum, c, 0, want, (float)-g);
            const double r = db(rest) - db(mix);
            /* a tape or its wow on the mix alone makes it a hair late and bends the phases: then the likeness, up to 10 ms late */
            double like = 0;
            int late = 0;
            if (r >= -6.0) for (int lag = 0; lag < 480; ++lag) {
                double xy = 0;
                for (int c = 0; c < 2; ++c) for (int i = lag; i < want; i += 1) xy += (double)mix.getSample(c, i) * sum.getSample(c, i - lag);
                double m2 = 0;
                for (int c = 0; c < 2; ++c) { const double q = mix.getRMSLevel(c, 0, want); m2 += q * q * want; }
                const double v = xy / std::sqrt(c2 * m2 + 1e-20);
                if (v > like) { like = v; late = lag; }
            }
            if (r >= -6.0) ok(like > 0.6, "all stems together are the mix: likeness " + juce::String(like, 2) + ", the mix " + juce::String(late) + " samples late");
            else ok(r < -6.0, "all stems together are the mix: gain " + juce::String(20 * std::log10(std::fabs(g) + 1e-9), 1) + " dB, rest " + juce::String(r, 1) + " dB");
            ok(std::abs(onset(mix) - onset(sum)) < 480, "and start with it: " + juce::String(onset(mix)) + " / " + juce::String(onset(sum)));
        }
        if (round == 1) { Buf d(before); for (int c = 0; c < 2; ++c) d.addFrom(c, 0, mix, c, 0, juce::jmin(d.getNumSamples(), mix.getNumSamples()), -1.0f); ok(db(d) - db(mix) < -20, "a second time the same: " + juce::String(db(d) - db(mix), 1) + " dB"); ok(got.getReference(0).existsAsFile(), "the first folder is still there"); }
        before = mix; got = x->files;
        if (const auto dir = juce::SystemStats::getEnvironmentVariable("STEMS_DIR", {}); dir.isNotEmpty()) for (auto &f : got) f.copyFileTo(juce::File(dir).getChildFile(f.getFileName()));
        if (round == 1 || bad) x->folder.deleteRecursively();
    }
    /* closed in the middle of it: it stops, nothing is left behind */
    bool called = false;
    auto x = swtd::stems::Export::start(*p, *h, [&](swtd::stems::Export &) { called = true; });
    juce::Thread::sleep(60);
    const auto t1 = juce::Time::getMillisecondCounter();
    p.reset();
    ok(juce::Time::getMillisecondCounter() - t1 < 3000, "closed while it makes them: gone in " + juce::String(juce::Time::getMillisecondCounter() - t1) + " ms");
    pump(200);
    ok(!called && !x->folder.exists(), "and no half folder");
    x.reset();
    std::printf(bad ? "%d FAILED\n" : "all fine\n", bad);
    return bad != 0;
}
