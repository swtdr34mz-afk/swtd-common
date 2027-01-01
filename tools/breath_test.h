/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz
 *
 * breath_test.h - is BREATH (SwtdBreath.h) really the breath of this instrument? For a plugin's own test:
 *   swtd::breathTest(processor, ok, key, calm, who);   calm(): vibrato, liveliness and room at zero, the instrument chosen
 *   swtd::breathWindow(editor, panel, panel.blows, ok, tick, folder);   it is clicked where it stands; pictures breath-*.png
 * ok(bool, text) is the plugin's own. */
#pragma once
#include <functional>
#include "../SwtdBreath.h"

namespace swtd
{
template <class P, class Ok, class Calm> void breathTest(P &p, Ok ok, int key, Calm calm, const juce::String &who = {}, bool everything = true)
{
    using M = juce::MidiMessage; struct Look { double db = -200, bright = 0; }; std::vector<float> rec; auto &b = p.blower;
    auto run = [&](double s, std::initializer_list<M> l = {}) { juce::MidiBuffer m; for (auto &x : l) m.addEvent(x, 0); juce::AudioBuffer<float> a(2, 256); rec.clear(); const double sr = p.getSampleRate(); for (int i = 0; i < s * sr / 256; i++) { p.processBlock(a, m); m.clear(); for (int k = 0; k < 256; k++) rec.push_back(.5f * (a.getSample(0, k) + a.getSample(1, k))); } };
    /* how loud the second half is, and how much of it lies above the fourth partial */
    auto look = [&] { const double sr = p.getSampleRate(), c = 1 - std::exp(-6.283185307 * juce::jlimit(600.0, 3000.0, 4.5 * 440 * std::pow(2, (key - 69) / 12.0)) / sr); double e = 0, h = 0, z1 = 0, z2 = 0; const size_t n = rec.size() / 2; for (size_t i = 0; i < rec.size(); i++) { double x = rec[i]; z1 += c * (x - z1); x -= z1; z2 += c * (x - z2); x -= z2; if (i >= n) { e += rec[i] * rec[i]; h += x * x; } } Look l; l.db = 10 * std::log10(e / (double)n + 1e-16); l.bright = 10 * std::log10((h + 1e-16) / (e + 1e-16)); return l; };
    auto cc = [](int n, int v, int ch = 1) { return M::controllerEvent(ch, n, v); }; auto on = [&](float v) { return M::noteOn(1, key, v); }; auto off = [&] { run(1.5, { M::noteOff(1, key) }); }; auto one = [](double x, int d = 1) { return d > 0 ? juce::String(x, d) : juce::String(juce::roundToInt(x)); };
    const std::initializer_list<int> all { 1, 2, 11, 21 }, two { 2, 11 };
    for (int c : everything ? all : two)
    {
        calm(); b.set(c); run(.3); run(1.2, { on(.7f) }); const auto first = look(); off();
        run(.3, { cc(c, 30) }); run(1.6, { on(1.0f) }); const auto soft = look(); run(1.6, { cc(c, 127) }); const auto full = look(); run(1.2, { cc(c, 0) }); const auto none = look(); run(1.6, { cc(c, 90) }); const auto back = look(); off();
        run(1.6, { on(1.0f) }); const auto hard = look(); off(); run(1.6, { on(.15f) }); const auto weak = look(); off(); run(.5, { cc(c, 0) }); run(1.6, { on(1.0f) }); const auto still = look(); float peak = 0; for (float x : rec) peak = juce::jmax(peak, std::abs(x)); off();
        ok(first.db > -50, who + Breath::name(c) + ", never moved: the velocity plays, " + one(first.db) + " dB");
        ok(full.db > soft.db + 6 && full.bright > soft.bright + .3 && back.db > soft.db + 2 && std::abs(back.db - hard.db) < 6 && none.db < -85 && still.db < -85 && peak < .003f, who + Breath::name(c) + " blows: soft " + one(soft.db) + " dB, full " + one(full.db) + ", brighter by " + one(full.bright - soft.bright) + ", at zero " + one(none.db, 0) + ", back at 90 " + one(back.db) + " (a new key " + one(hard.db) + ")" + ", a key at zero " + one(still.db, 0) + ", its start " + one(20 * std::log10((double)peak + 1e-8), 0));
        ok(std::abs(weak.db - hard.db) < 2.5, who + Breath::name(c) + ": a weak key is as loud as a hard one, " + one(weak.db - hard.db) + " dB");
    }
    calm(); b.set(Breath::TOUCH); run(.3); run(1.6, { on(1.0f), cc(11, 0), cc(2, 0) }); const auto light = look(); run(1.6, { M::channelPressureChange(1, 127) }); const auto press = look(); run(1.5, { M::noteOff(1, key), M::channelPressureChange(1, 0), cc(11, 127), cc(2, 127) });
    ok(light.db > -60 && press.db > light.db + 4 && press.bright > light.bright, who + "AFTERTOUCH alone: " + one(light.db) + " -> " + one(press.db) + " dB, CC 2 and CC 11 at zero do not matter");
    if (everything)
    {
        calm(); b.set(1); run(.2, { cc(1, 127) }); run(1.5, { on(.8f) }); off();
        b.learn(true); run(.1, { cc(64, 0), cc(0, 5), cc(101, 0), on(.5f) }); const bool waits = b.learns(); run(.1, { cc(23, 64, 5) }); ok(waits && !b.learns() && b.by() == 23 && std::abs(b.level() - 64 / 127.f) < .01f, "Learn takes the next real controller, on any channel"); off();
        auto *knob = p.getParameters().getLast(); p.midiLearn.learn(knob->getParameterIndex()); run(.1, { cc(23, 90) }); run(.1, { cc(23, 40) }); ok(std::abs(b.level() - 40 / 127.f) < .01f, "a knob that learned the same CC does not take the breath away"); p.midiLearn.forget(knob->getParameterIndex());
        juce::MemoryBlock keep; p.getStateInformation(keep); b.set(Breath::AUTO); p.setStateInformation(keep.getData(), (int)keep.getSize()); const bool kept = b.by() == 23; p.setCurrentProgram(1); const bool stays = b.by() == 23;
        b.set(Breath::AUTO); struct X : juce::AudioProcessor { using juce::AudioProcessor::getXmlFromBinary; using juce::AudioProcessor::copyXmlToBinary; }; juce::MemoryBlock m, old; p.getStateInformation(m); auto x = X::getXmlFromBinary(m.getData(), (int)m.getSize()); x->removeAttribute("breath"); X::copyXmlToBinary(*x, old); b.set(2); p.setStateInformation(old.getData(), (int)old.getSize());
        ok(kept && stays && b.by() == Breath::AUTO, "BREATH is kept with the project, another sound leaves it, an old project is AUTO");
    }
    b.set(Breath::AUTO); run(.5, { cc(1, 0), cc(2, 127), cc(11, 127), M::controllerEvent(1, 121, 0) }); calm();
}
template <class P, class Ok> void breathWindow(juce::AudioProcessorEditor &e, juce::Component &panel, BreathKey &key, P &p, Ok ok, std::function<void()> tick, const juce::File &dir)
{
    auto shot = [&](const juce::String &n) { for (int i = 0; i < 4; i++) tick(); const auto im = e.createComponentSnapshot(e.getLocalBounds()); juce::File f(dir.getChildFile("breath-" + n + ".png")); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); };
    auto send = [&](int n, int v) { juce::AudioBuffer<float> a(2, 256); juce::MidiBuffer m; m.addEvent(juce::MidiMessage::controllerEvent(1, n, v), 0); for (int i = 0; i < 40; i++) { p.processBlock(a, m); m.clear(); } };
    auto &b = p.blower; shot("auto"); b.set(2); send(2, 90); shot("cc"); b.set(1); send(1, 50); shot("wheel"); b.set(Breath::TOUCH); shot("touch"); b.learn(true); shot("learn"); b.set(Breath::AUTO); send(1, 0); send(2, 127); tick();
    const auto q = key.getBounds(); auto at = [&](int x, int y) { return panel.getComponentAt(x, y) == &key; };
    ok(at(q.getCentreX(), q.getCentreY()) && at(q.getX() + 2, q.getCentreY()) && at(q.getRight() - 3, q.getCentreY()) && at(q.getCentreX(), q.getY() + 2) && at(q.getCentreX(), q.getBottom() - 3) && !at(q.getCentreX(), q.getY() - 2) && panel.getLocalBounds().contains(q), "BREATH is clicked where it stands");
}
}
