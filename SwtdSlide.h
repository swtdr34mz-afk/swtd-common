#pragma once
/* MPE slide (CC 74 on a note's own channel) for the synths, 24.12.2026.
   The engines read the slide around the middle: 0.5 (CC 64) = the cutoff knob, 0 = 40 semitones down. A controller whose
   slide rests at 0 (Expressive E Osmose, its second pressure zone) then shut the filter as soon as it came in.
   MpeSlide sits between the CC and the engine and turns the value into one the engine reads the same old way:
     UP ONLY     (new default) 0 = the knob, pressing only opens it: the engine gets 0.5 .. 1
     AROUND KNOB (the old way; a project saved before keeps it) 0.5 = the knob: the engine gets the value as it came
     OFF         the engine always gets 0.5 (the knob)
   and a depth (25 .. 100 %) that scales the move. Saved with the project; a project without it loads AROUND KNOB.
   Use:
     swtd::MpeSlide mpeSlide;                                   (in the processor)
     engine.mpeSlide(ch, mpeSlide.map(v));                      (v = CC 74 / 127, where the engine got v before)
     mpeSlide.save(state);  mpeSlide.load(state);               (getState / setState, next to the "mpe" flag)
     mpeSlide.addTo(menu, 900200, mpeOn);  mpeSlide.handle(r, 900200)   (the menu that switches MPE; 900200 .. 900208 are its
                                                                 ids: no other item of that menu may have them, VCM is 900100) */
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

namespace swtd
{
struct MpeSlide
{
    enum { AROUND = 0, UP = 1, OFF = 2 };
    std::atomic<int> mode{UP};
    std::atomic<float> depth{1.0f};

    /* v 0..1 as CC 74 came -> the value to give the engine (which reads 0.5 as the knob) */
    float map(float v) const
    {
        v = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
        const float d = depth.load();
        switch (mode.load())
        {
            case UP: return 0.5f + 0.5f * v * d;
            case OFF: return 0.5f;
            default: return 0.5f + (v - 0.5f) * d;
        }
    }

    void save(juce::ValueTree& state) const
    {
        state.setProperty("mpeSlide", mode.load(), nullptr);
        state.setProperty("mpeSlideAmt", (double)depth.load(), nullptr);
    }
    /* a state from before (without it): AROUND KNOB, as that project sounded */
    void load(juce::ValueTree& state)
    {
        mode = juce::jlimit(0, 2, (int)state.getProperty("mpeSlide", (int)AROUND));
        depth = (float)juce::jlimit(0.25, 1.0, (double)state.getProperty("mpeSlideAmt", 1.0));
        state.removeProperty("mpeSlide", nullptr);
        state.removeProperty("mpeSlideAmt", nullptr);
    }

    void addTo(juce::PopupMenu& m, int base, bool enabled) const
    {
        juce::PopupMenu s;
        const int md = mode.load();
        s.addItem(base + 0, "UP ONLY (rest = the knob, pressing opens)", true, md == UP);
        s.addItem(base + 1, "AROUND KNOB (middle = the knob)", true, md == AROUND);
        s.addItem(base + 2, "OFF", true, md == OFF);
        s.addSeparator();
        s.addSectionHeader("DEPTH");
        const float d = depth.load();
        for (int k = 1; k <= 4; k++)
            s.addItem(base + 3 + k, juce::String(k * 25) + " %", md != OFF, std::abs(d - (float)k * 0.25f) < 0.01f);
        m.addSubMenu("MPE SLIDE (CC 74 on the cutoff)", s, enabled);
    }
    /* true when r was one of its items */
    bool handle(int r, int base)
    {
        if (r >= base && r <= base + 2) { mode = r == base ? UP : r == base + 1 ? AROUND : OFF; return true; }
        if (r >= base + 4 && r <= base + 7) { depth = (float)(r - base - 3) * 0.25f; return true; }
        return false;
    }
};
} // namespace swtd
