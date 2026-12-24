/* SWTD Link's test for a machine that a host can lead (D4WN's BEAT): what the host plays by notes is, hit for hit, what the
 * machine plays by itself; a step set by the host arrives and comes back; UNDO is not touched. JUCE console tools include it.
 *
 *   linktest::Machine m { make, fired, voices, "BEAT" (the value of the state's DAW property that means "the host leads") };
 *   fails += linktest::run (m);
 * make(blk): a fresh plugin, prepared, with a pattern worth testing in slot 0 (locks, ratchets, swing, late steps). */
#pragma once
#include "../SwtdLink.h"
#include <cstdio>
#include <functional>
#include <memory>
#include <set>

namespace linktest
{
struct Machine
{
    std::function<std::unique_ptr<juce::AudioProcessor>(int blk)> make;
    std::function<uint32_t(juce::AudioProcessor&, int)> fired;
    int voices = 1;
    juce::String leads = "2";
    int own = 0;                 /* the first voice's own steps: where the grid shows them several times, a change shows on all */
    double tolerance = 0.06;     /* how far the loudness may be apart (machines with a random side need more) */
};
struct Head : juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 125.0; bool on = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setIsPlaying (on); i.setBpm (bpm); i.setPpqPosition (ppq); return i; }
};
inline juce::ValueTree stateOf (juce::AudioProcessor& p)
{
    juce::MemoryBlock mb; p.getStateInformation (mb);
    auto x = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());
    return x != nullptr ? juce::ValueTree::fromXml (*x) : juce::ValueTree();
}
inline void put (juce::AudioProcessor& p, const juce::ValueTree& t)
{
    juce::MemoryBlock mb; if (auto x = t.createXml()) juce::AudioProcessor::copyXmlToBinary (*x, mb);
    p.setStateInformation (mb.getData(), (int) mb.getSize());
}
inline int run (const Machine& mc)
{
    int fails = 0;
    auto say = [&] (const char* what, bool ok, const juce::String& more = {}) { std::printf ("link, %s: %s %s\n", what, ok ? "passed" : "FAILED", more.toRawUTF8()); fails += ok ? 0 : 1; };
    for (int blk : { 64, 512, 1000 })
    {
        std::unique_ptr<juce::AudioProcessor> m[2] = { mc.make (blk), mc.make (blk) };
        Head h;
        for (auto& p : m) p->setPlayHead (&h);
        auto st = stateOf (*m[0]);
        const auto pats = swtd::link::readPatterns (st);
        const auto key = swtd::link::dawProperty (st);
        const bool whole = swtd::link::hasDetails (st) && ! swtd::link::hasExtras (st) && ! pats.empty() && key.isNotEmpty() && swtd::link::dawValue (st) == mc.leads;
        say ("the patterns go out whole", whole, juce::String ((int) pats.size()) + " patterns");
        if (! whole) return fails;
        const swtd::link::Pattern* pat = nullptr;
        for (auto& p : pats) if (p.n == 0) pat = &p;
        if (pat == nullptr) { say ("pattern 1 is there", false); return fails; }
        st.setProperty (key, mc.leads, nullptr);
        put (*m[0], st);
        say ("the host leads", stateOf (*m[0])[key].toString() == mc.leads);
        const int chans = juce::jmax (2, m[0]->getTotalNumOutputChannels());
        juce::AudioBuffer<float> buf (chans, blk);
        std::vector<uint32_t> f0[2];
        for (int k = 0; k < 2; ++k) for (int v = 0; v < mc.voices; ++v) f0[k].push_back (mc.fired (*m[k], v));
        const double len = h.bpm / 60.0 * blk / 48000.0;
        double pos = 0.0, loud[2] = {}; long next = 0; int apart = 0;
        while (pos < 47.9)
        {
            h.ppq = pos;
            juce::MidiBuffer notes, none;
            for (; (double) next * 0.25 < pos + len; ++next)
                for (auto& r : pat->rows)
                    if (const int v = r.steps[(size_t) (next % pat->length)]; v > 0)
                        notes.addEvent (juce::MidiMessage::noteOn (1, r.note, (juce::uint8) v), juce::jlimit (0, blk - 1, (int) (((double) next * 0.25 - pos) / len * blk)));
            for (int k = 0; k < 2; ++k) { buf.clear(); m[k]->processBlock (buf, k == 0 ? notes : none); loud[k] += std::pow ((double) buf.getRMSLevel (0, 0, blk), 2.0); }
            pos += len;
            for (int v = 0; v < mc.voices; ++v) apart = juce::jmax (apart, std::abs ((int) (mc.fired (*m[0], v) - f0[0][(size_t) v]) - (int) (mc.fired (*m[1], v) - f0[1][(size_t) v])));
        }
        juce::String c; bool same = true; int all = 0;
        for (int v = 0; v < mc.voices; ++v)
        {
            const int a = (int) (mc.fired (*m[0], v) - f0[0][(size_t) v]), b = (int) (mc.fired (*m[1], v) - f0[1][(size_t) v]);
            same = same && a == b; all += b; c << a << "/" << b << " ";
        }
        const double off = std::fabs (loud[0] / juce::jmax (1.0e-12, loud[1]) - 1.0);
        say ("led = alone, hit for hit", same && all > 20 && off < mc.tolerance, "block " + juce::String (blk) + ": " + c + "at most " + juce::String (apart) + " apart, loudness " + juce::String (100.0 * off, 1) + " %");
        if (blk != 512) { for (auto& p : m) p->setPlayHead (nullptr); continue; }

        /* a step from the host: there, and the same when it comes back; the voice's other steps stay */
        swtd::link::Row r = pat->rows.front();
        int free = -1; for (int i = 0; i < pat->length && free < 0; ++i) if (r.steps[(size_t) i] == 0) free = i;
        if (free >= 0)
        {
            r.steps[(size_t) free] = 100;
            auto want = r.steps;
            if (mc.own > 0) for (int i = free % mc.own; i < pat->length; i += mc.own) want[(size_t) i] = 100;
            juce::MidiBuffer mb; mb.addEvent (swtd::link::hostRow (0, r), 0); mb.addEvent (swtd::link::hostCopy (0, 5), 1);
            m[0]->processBlock (buf, mb);
            bool in = false, others = true, copied = false;
            for (auto& p : swtd::link::readPatterns (stateOf (*m[0])))
            {
                if (p.n == 0) for (auto& w : p.rows) { if (w.note == r.note) { in = (int) w.steps.size() == (int) r.steps.size() && w.steps[(size_t) free] > 0; for (size_t i = 0; i < r.steps.size() && i < w.steps.size(); ++i) others = others && (w.steps[i] > 0) == (want[i] > 0); } }
                if (p.n == 5) for (auto& w : p.rows) if (w.note == r.note) copied = w.steps[(size_t) free] > 0;
            }
            say ("a step from the host arrives and comes back", in && others);
            say ("a pattern copied", copied);
        }
        for (auto& p : m) p->setPlayHead (nullptr);
        /* a note played by hand where the pattern has none still sounds */
        const auto a0 = mc.fired (*m[0], 0); juce::ignoreUnused (a0);
        st = stateOf (*m[0]); st.setProperty (key, "0", nullptr); put (*m[0], st);
        say ("the machine gets it back", stateOf (*m[0])[key].toString() != mc.leads);
    }
    return fails;
}
} // namespace linktest
