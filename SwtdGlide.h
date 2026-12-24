/* SwtdGlide.h - knobs that glide.
 *
 * A host hands over a knob's place once per block; an engine that takes it as it comes makes a corner or a click there
 * (a zipper). swtd::Glide stands between the two: a knob that moves is led to its new place in two stages of 10 ms (an
 * S-curve), and while one is on its way the block is rendered in slices of 16 samples (at 48 kHz). With every knob at rest
 * nothing happens at all: the engine gets the same values and the same blocks as before, bit for bit.
 *
 *   swtd::Glide glide;
 *   prepareToPlay:   glide.prepare(sampleRate, params);                       which knobs glide: see glides()
 *   processBlock:    if (all || v != sent[i]) if (!glide.to(i, v, all)) engine.setParam(i, v);
 *                    glide.settle([&](int i, float v) { engine.setParam(i, v); });      after that loop: a new program jumps
 *                    glide.render(n, [&](int i, float v) { engine.setParam(i, v); },
 *                                    [&](int at, int len) { engine.render(L + at, R + at, len); });
 *                                                                              (in place of every engine.render)
 * Nothing here allocates once prepared. */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <vector>

namespace swtd {

class Glide {
public:
    /* a switch, a choice, a semitone jumps; a knob with a hundred places or more glides */
    static bool glides(const juce::AudioProcessorParameter *p)
    {
        if (p == nullptr || p->isBoolean() || p->isDiscrete()) return false;
        if (auto *r = dynamic_cast<const juce::RangedAudioParameter *>(p)) {
            const auto &g = r->getNormalisableRange();
            if (g.interval > 0 && (g.end - g.start) / g.interval < 99.0f) return false;
            return !(g.interval >= 1.0f && isList(*p));
        }
        return p->getNumSteps() >= 100;
    }
    /* a long list is no knob: what lies between two of its entries is a third one (a mod destination, a note, a preset) */
    static bool isList(const juce::AudioProcessorParameter &p)
    {
        const auto name = p.getName(100);
        for (auto *w : { "Dest", "Source", "Preset", "Note", "Xpose", "Transpose", "Seed", "Split", "Scale", "Table", "Tuning" })
            if (name.containsIgnoreCase(w)) return true;
        for (float x : { 0.2f, 0.45f, 0.8f })
            if (p.getText(x, 32).containsAnyOf("0123456789")) return false;
        return true;
    }
    template <typename Params> void prepare(double sampleRate, const Params &params)
    {
        const size_t n = (size_t)std::size(params);
        if (k.size() != n) k.assign(n, {});
        moving.clear();
        moving.reserve(n);
        size_t i = 0;
        for (auto *p : params) { k[i].on = glides(p); k[i].known = false; ++i; }
        slice = sampleRate > 150000.0 ? 64 : sampleRate > 70000.0 ? 32 : 16;
        rate = sampleRate;
        full = coef(slice);
    }
    void stay(int i) { if (ok(i)) k[(size_t)i].on = false; }      /* this one jumps after all */

    /* a new place for knob i; false: it doesn't glide (or it has no place yet, or everything changes): give it on now */
    bool to(int i, float v, bool jump = false)
    {
        if (!ok(i)) return false;
        auto &q = k[(size_t)i];
        q.target = v;
        if (!q.on || !q.known || jump) {
            q.known = true;
            q.a = q.b = v;
            if (q.moves) { q.moves = false; for (size_t m = 0; m < moving.size(); ++m) if (moving[m] == i) { moving[m] = moving.back(); moving.pop_back(); break; } }
            return false;
        }
        ++fresh;
        if (!q.moves) { q.moves = true; q.eps = juce::jmax(1.0e-7f, std::abs(v - q.b) * 0.002f); moving.push_back(i); }
        else q.eps = juce::jmax(1.0e-7f, juce::jmin(q.eps, std::abs(v - q.b) * 0.002f));
        return true;
    }
    /* more than a dozen knobs at once is no hand and no automation, it is another program: that one is there at once */
    template <typename Set> void settle(Set &&set)
    {
        if (fresh > 12) {
            for (int i : moving) { auto &q = k[(size_t)i]; q.moves = false; q.a = q.b = q.target; set(i, q.b); }
            moving.clear();
        }
        fresh = 0;
    }
    float at(int i) const { return ok(i) ? k[(size_t)i].b : 0.0f; }      /* where knob i is now */
    bool isMoving() const { return !moving.empty(); }

    /* n samples: whole while nothing moves, in slices while something does */
    template <typename Set, typename Render> void render(int n, Set &&set, Render &&rend)
    {
        int at = 0;
        while (at < n && !moving.empty()) {
            const int len = juce::jmin(slice, n - at);
            const float c = len == slice ? full : coef(len);
            for (size_t m = 0; m < moving.size();) {
                const int i = moving[m];
                auto &q = k[(size_t)i];
                q.a += (q.target - q.a) * c;
                q.b += (q.a - q.b) * c;
                if (std::abs(q.target - q.b) <= q.eps && std::abs(q.target - q.a) <= q.eps) {
                    q.a = q.b = q.target;
                    q.moves = false;
                    moving[m] = moving.back();
                    moving.pop_back();
                } else ++m;
                set(i, q.b);
            }
            rend(at, len);
            at += len;
        }
        if (at < n) rend(at, n - at);
    }

private:
    struct Knob { float target = 0, a = 0, b = 0, eps = 0; bool on = false, known = false, moves = false; };
    bool ok(int i) const { return i >= 0 && (size_t)i < k.size(); }
    float coef(int len) const { return 1.0f - (float)std::exp(-(double)len / (0.010 * rate)); }
    std::vector<Knob> k;
    std::vector<int> moving;
    double rate = 48000.0;
    int slice = 16, fresh = 0;
    float full = 0;
};

} // namespace swtd
