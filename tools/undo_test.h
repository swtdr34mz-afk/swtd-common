/* UNDO | REDO, tested on the plugin (JUCE console tools include it): steps back and forth, a branch, and a kit with all
 * its parameters. toggle(n): one change of its own; on(n): is it there. */
#pragma once
#include "../SwtdUndo.h"
#include <cstdio>
#include <cmath>
namespace undotest
{
inline int run (swtd::History& h, juce::AudioProcessor& p, const std::function<void(int)>& toggle, const std::function<bool(int)>& on)
{
    int fails = 0;
    auto say = [&] (const char* what, bool ok) { std::printf ("undo, %s: %s\n", what, ok ? "passed" : "FAILED"); fails += ok ? 0 : 1; };
    h.clear();
    const bool a = on (5), b = on (6);
    auto set = [&] (int n) { h.close(); toggle (n); h.close(); };
    set (5); set (6);
    bool ok = on (5) != a && on (6) != b;
    h.undo(); ok = ok && on (5) != a && on (6) == b;
    h.undo(); ok = ok && on (5) == a && ! h.canUndo();
    h.redo(); h.redo(); ok = ok && on (5) != a && on (6) != b && ! h.canRedo();
    h.undo(); set (7); ok = ok && ! h.canRedo();
    say ("steps", ok);
    if (p.getNumPrograms() > 1)
    {
        h.close();
        const int kit = p.getCurrentProgram();
        std::vector<float> v;
        for (auto* q : p.getParameters()) v.push_back (q->getValue());
        p.setCurrentProgram ((kit + 1) % p.getNumPrograms());
        bool other = false, same = true;
        for (int i = 0; i < p.getParameters().size(); ++i) other = other || std::fabs (p.getParameters()[i]->getValue() - v[(size_t) i]) > 1.0e-4f;
        h.undo();
        for (int i = 0; i < p.getParameters().size(); ++i) same = same && std::fabs (p.getParameters()[i]->getValue() - v[(size_t) i]) < 1.0e-4f;
        say ("kit", other && same && p.getCurrentProgram() == kit);
    }
    h.clear();
    return fails;
}
} // namespace undotest
