/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz
 *
 * SwtdBreath.h - BREATH: what blows a wind instrument. The same switch in every one of them (the first: TRAUERKLOSS 1.1).
 *
 *   AUTO         the key's velocity, with pressure, CC 2 and CC 11 on top: how the plugin always was, bit for bit
 *   AFTERTOUCH   pressure on the key alone
 *   one CC       (mod wheel, CC 2, CC 11, or Learn any other): it alone is the breath, from silence to full, on any channel.
 *                Until it has moved once the velocity plays, so that nobody sits before a silent instrument
 *
 * It belongs to the player's controller: kept with the project, not with a sound, and not a parameter.
 *
 * Wiring (header only, JUCE):
 *   processor: a public member  swtd::Breath breath;
 *   MIDI:      const bool blew = breath.take(m);  before midiLearn.handle;  call the plugin's own handle(m) only if !blew
 *   controls:  breath.step() once every 32 samples, then
 *                breath.chosen()  something else than AUTO: pressure, CC 2 and CC 11 no longer count
 *                breath.blown()   0..1, or -1: velocity plays
 *                breath.touch()   pressure alone:  swtd::Breath::pressed(pressure) is how hard
 *                breath.wheel()   the mod wheel is the breath: it does nothing else then
 *              below LOW the sound has to fade into silence: times swtd::Breath::fade(blown)
 *   state:     breath.save(state) / breath.load(state)
 *   window:    a class of the plugin's own look on top of swtd::BreathKey, which brings the click, the menu and Learn
 *   test:      tools/breath_test.h
 */
#pragma once
#include <atomic>
#include <cmath>
#include <functional>

namespace swtd
{
class Breath
{
public:
    enum { TOUCH = -2, AUTO = -1 };
    static constexpr float LOW = .16f;
    static bool can(int cc) { return cc > 0 && cc < 120 && cc != 32 && cc != 6 && cc != 38 && cc != 64 && !(cc >= 96 && cc <= 101); }      /* not the bank, not the pedal, not what belongs to (N)RPN */
    static juce::String name(int b) { return b == AUTO ? "AUTO" : b == TOUCH ? "AFTERTOUCH" : b == 1 ? "MOD WHEEL" : "CC " + juce::String(b); }
    static float fade(float x) { if (x < 0 || x >= LOW) return 1.0f; x /= LOW; return x * x * (3 - 2 * x); }
    /* an instrument that hardly gets softer by itself: so many dB less towards zero, and the fade below LOW. Only for a chosen source */
    float down(float pressure, float dB) const { if (!deaf()) return 1.0f; const float x = touch() ? pressed(pressure) : now; return fade(touch() ? 1.0f : x) * std::pow(10.0f, -.05f * dB * (1 - x)); }
    static float pressed(float x) { return .22f + .78f * juce::jlimit(0.0f, 1.0f, x); }

    /* the window */
    int by() const { return source.load(); }
    void set(int b) { learning = false; shown = -1.0f; source = b == TOUCH || b == AUTO || can(b) ? b : (int)AUTO; }
    void learn(bool on) { learning = on; }                 /* the next CC that moves is the breath */
    bool learns() const { return learning.load(); }
    float level() const { return shown.load(); }           /* what the chosen CC says, -1: none chosen, or it never moved */
    juce::String says() const { return learns() ? juce::String("MOVE A CONTROL") : name(by()); }

    /* the sound: no memory, no locks. True: this message was the breath and nothing else */
    bool take(const juce::MidiMessage &m)
    {
        if (!m.isController()) return false;
        const int cc = m.getControllerNumber(); if (learning.load() && can(cc)) { source = cc; learning = false; }
        const int b = source.load(); if (b < 0 || cc != b) return false;
        if (b != was) { was = b; now = -1; }
        to = (float)m.getControllerValue() / 127.0f; return true;
    }
    void step(float pull = .10f)
    {
        const int b = source.load(); if (b != was) { was = b; to = now = -1; }
        if (b >= 0 && to >= 0) { if (now < 0) now = to; now += (to - now) * pull; if (to <= 0 && now < 1e-3f) now = 0; }
        shown = b >= 0 ? to : -1.0f;
    }
    bool chosen() const { return was != AUTO; }
    bool touch() const { return was == TOUCH; }
    bool wheel() const { return was == 1; }
    float blown() const { return was >= 0 ? now : -1.0f; }
    bool deaf() const { return touch() || blown() >= 0; }   /* how hard a key is struck no longer counts */

    void save(juce::ValueTree &t) const { t.setProperty("breath", by(), nullptr); }
    void load(const juce::ValueTree &t) { set((int)t.getProperty("breath", (int)AUTO)); }

    void menu(juce::Component &c, const juce::String &header)
    {
        if (learns()) { learn(false); return; }
        enum { LEARN = 1000, OF = 10 }; const int b = by(); juce::PopupMenu m; auto add = [&](int s, const juce::String &t) { m.addItem(OF + s, t, true, s == b); };
        m.addSectionHeader(header); add(AUTO, "Auto: velocity, with pressure, CC 2 and CC 11"); add(TOUCH, "Aftertouch"); add(1, "Mod wheel (CC 1)"); add(2, "Breath controller (CC 2)"); add(11, "Expression (CC 11)");
        if (b > 0 && b != 1 && b != 2 && b != 11) add(b, name(b));
        m.addSeparator(); m.addItem(LEARN, "Learn: move any controller");
        juce::Component::SafePointer<juce::Component> safe(&c);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&c), [safe, this](int r) { if (safe == nullptr || r == 0) return; if (r == LEARN) learn(true); else set(r - OF); });      /* the window is there, so the processor is too */
    }

private:
    std::atomic<int> source { AUTO }; std::atomic<bool> learning { false }; std::atomic<float> shown { -1 };
    int was = AUTO; float to = -1, now = -1;
};

/* The switch on the panel. The plugin draws it (`draw`) and calls tick() with its other lights */
class BreathKey : public juce::Component
{
public:
    BreathKey(Breath &b, juce::String menuHeader) : breath(b), header(std::move(menuHeader)) { setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle("BREATH"); }
    void tick() { const auto t = breath.says(); const float l = breath.level(); if (t != says || std::abs(l - level) > .004f) { says = t; level = l; repaint(); } }
    void paint(juce::Graphics &g) override { if (says.isEmpty()) says = breath.says(); draw(g, says, level, isMouseOver()); }
    void mouseDown(const juce::MouseEvent &) override { breath.menu(*this, header); }
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
protected:
    /* says: what blows; level: 0..1 how much of it comes in, below 0: show none */
    virtual void draw(juce::Graphics &, const juce::String &says, float level, bool over) = 0;
    /* a thread of light, from its left (or with `back` from its right) as long as the breath */
    static void thread(juce::Graphics &g, juce::Rectangle<float> r, float level, juce::Colour rest, juce::Colour glow, juce::Colour core, bool back = false)
    {
        const float round = r.getHeight() * .5f; g.setColour(rest); g.fillRoundedRectangle(r, round); if (level < .005f) return;
        const float w = juce::jmax(r.getHeight(), r.getWidth() * juce::jmin(1.0f, level)); const auto q = back ? r.withLeft(r.getRight() - w) : r.withWidth(w);
        for (float e = 5; e > .5f; e -= 1) { g.setColour(glow.withAlpha(.055f)); g.fillRoundedRectangle(q.expanded(e), round + e); } g.setColour(core); g.fillRoundedRectangle(q, round);
    }
private:
    Breath &breath; juce::String header, says; float level = -1;
};
}
