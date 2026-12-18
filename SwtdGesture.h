#pragma once
/* Host gestures done right (input audit 18.12.2026, see the VST3 page "Parameters and Automation"):
   - one gesture per user action: begin/end are counted per parameter, only the outermost pair reaches the host.
     A helper that does begin/set/end inside an open drag gesture is then harmless, and an extra end is ignored,
     so a mouseUp may always call gestureEnd().
   - no mouse-up (wheel, keys, timers): gestureTouch() opens the gesture on the first move and closes it after
     ~350 ms without one.
   - wheelSteps(): a notched wheel gives one step per notch, a trackpad / Magic Mouse is summed up (and its
     inertia ignored) instead of one step per tiny event.
   Message thread only. */
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>

namespace swtd
{
namespace gesture_detail
{
    struct Open { int depth = 0; juce::uint32 gen = 0; };
    inline std::map<juce::AudioProcessorParameter*, Open>& open() { static std::map<juce::AudioProcessorParameter*, Open> m; return m; }
    inline std::map<const void*, float>& wheel() { static std::map<const void*, float> m; return m; }
}

inline void gestureBegin (juce::AudioProcessorParameter* p)
{
    if (p == nullptr) return;
    auto& o = gesture_detail::open()[p];
    if (o.depth++ == 0) p->beginChangeGesture();
}

inline void gestureEnd (juce::AudioProcessorParameter* p)
{
    if (p == nullptr) return;
    auto& m = gesture_detail::open();
    auto it = m.find (p);
    if (it == m.end() || it->second.depth <= 0) return;      // not open: nothing to close
    if (--it->second.depth == 0) { m.erase (it); p->endChangeGesture(); }
}

/* a move without a mouse-up: begin now (once), end after `ms` without another move. `owner` is the component
   that moved it; if it is gone by then (editor closed) the plugin may be gone too, so nothing is touched. */
inline void gestureTouch (juce::Component* owner, juce::AudioProcessorParameter* p, int ms = 350)
{
    if (p == nullptr) return;
    auto& m = gesture_detail::open();
    auto it = m.find (p);
    if (it == m.end() || it->second.gen == 0)                  // not yet held by a touch
    {
        gestureBegin (p);
        it = m.find (p);
    }
    const auto gen = ++it->second.gen;
    juce::Component::SafePointer<juce::Component> safe (owner);
    juce::Timer::callAfterDelay (ms, [safe, p, gen]
    {
        if (safe == nullptr) return;
        auto& mm = gesture_detail::open();
        auto i = mm.find (p);
        if (i == mm.end() || i->second.gen != gen) return;    // moved again since: a later timer closes it
        i->second.gen = 0;
        gestureEnd (p);
    });
}

/* whole steps for this wheel event (sign: up = +) */
inline int wheelSteps (const void* owner, const juce::MouseWheelDetails& w, float perStep = 0.12f)
{
    const float d = std::abs (w.deltaY) >= std::abs (w.deltaX) ? w.deltaY : -w.deltaX;
    if (! w.isSmooth) return d > 0 ? 1 : d < 0 ? -1 : 0;      // a notched wheel: one notch, one step
    if (w.isInertial) return 0;                                // the trackpad's coasting: ignored
    auto& acc = gesture_detail::wheel()[owner];
    acc += d;
    const int n = (int) (acc / perStep);
    acc -= (float) n * perStep;
    return n;
}
} // namespace swtd
