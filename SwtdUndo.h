/* SwtdUndo.h - UNDO | REDO for a drum machine's patterns, kits, whatever it edits (message thread only).
 *
 * A step of the history is a pair of functions. "take" writes down what is there now and returns a function that puts it
 * back; so the same take() serves UNDO and REDO, and the history needs to know nothing about patterns:
 *
 *   history.before("pat 3", "STEP", [this] { return [this, p = patternCopy(3)] { putPattern(3, p); }; });
 *   putPattern(3, changed);
 *
 * before() is called ahead of every change. Changes with the same key in quick succession (a drag over the steps, a velocity
 * pulled up) are one step. Choosing another pattern is none: the key and the function say which pattern they mean. */
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <vector>

namespace swtd
{
class History
{
public:
    using Restore = std::function<void()>;
    using Take = std::function<Restore()>;

    void before (const juce::String& key, const juce::String& label, const Take& take)
    {
        if (busy) return;                       /* (UNDO itself writes through the same doors) */
        const auto now = juce::Time::getMillisecondCounter();
        const bool same = ! back.empty() && back.back().key == key && now - last < 500 && ! closed;
        last = now;
        closed = false;
        forth.clear();
        if (! same)
        {
            back.push_back ({ key, label, take, take() });
            if (back.size() > 64) back.erase (back.begin());
        }
        ++version;
    }
    void close() { closed = true; }             /* the next change is a step of its own (a mouse button let go) */
    void clear() { back.clear(); forth.clear(); ++version; }   /* another project: nothing of the old one comes back */

    bool canUndo() const { return ! back.empty(); }
    bool canRedo() const { return ! forth.empty(); }
    juce::String undoLabel() const { return back.empty() ? juce::String() : back.back().label; }
    juce::String redoLabel() const { return forth.empty() ? juce::String() : forth.back().label; }
    bool undo() { return move (back, forth); }
    bool redo() { return move (forth, back); }

    /* Ctrl/Cmd + Z, + Shift + Z, + Y; true: it was one of them (also with nothing to undo - the DAW's own undo would be
       a surprise then) */
    bool key (const juce::KeyPress& k)
    {
        const auto m = k.getModifiers();
        if (! m.isCommandDown() || m.isAltDown()) return false;
        const int c = juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) k.getKeyCode());
        if (c == 'z') { m.isShiftDown() ? redo() : undo(); return true; }
        if (c == 'y') { redo(); return true; }
        return false;
    }
    int version = 0;                            /* counts up with every change: the buttons look here */

private:
    struct Entry { juce::String key, label; Take take; Restore put; };
    bool move (std::vector<Entry>& from, std::vector<Entry>& to)
    {
        if (from.empty()) return false;
        Entry e = std::move (from.back());
        from.pop_back();
        const Restore now = e.take();
        busy = true;
        e.put();
        busy = false;
        e.put = now;
        to.push_back (std::move (e));
        closed = true;
        ++version;
        return true;
    }
    std::vector<Entry> back, forth;
    juce::uint32 last = 0;
    bool busy = false, closed = false;
};
} // namespace swtd
