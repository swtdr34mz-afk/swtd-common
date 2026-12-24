/* SwtdLead.h - SWTD Link, the machine's side when a host leads (D4WN's BEAT): the host says with a note when a step of a
 * pattern plays (MIDI channel = pattern + 1), the machine adds what it knows about that step. No JUCE in here: engines use it.
 *
 *   LeadGrid   which position of the pattern a note means, also when the clip begins off the pattern's own grid
 *   LeadQueue  the hits a note brings (late ones, ratchets), kept until their time. No allocation, fit for the audio thread */
#pragma once
#include <cmath>

namespace swtd
{
/* the length a host shows for tracks that go round at their own lengths: whole bars, at most 64 steps; 0: no such length */
inline int leadRound (int all, int len)
{
    if (all <= 0 || len <= 0) return 0;
    int a = all, b = len;
    while (b != 0) { const int c = a % b; a = b; b = c; }
    const long l = (long) all / a * len;
    return l <= 64 ? (int) l : 0;
}

struct LeadGrid
{
    int shift[16] = {};
    static long sixteenth (double beats) { return (long) std::floor (beats * 4.0 + 0.06); }
    int pos (int pattern, int all, long k) const { const long n = all > 0 ? all : 1; const long s = (k - shift[pattern & 15]) % n; return (int) (s < 0 ? s + n : s); }
    /* the position (0 .. all-1) a note at this place means, -1: the pattern has no hit there. plays(p): is there one at p */
    template <class Plays> int place (int pattern, int all, double beats, Plays plays)
    {
        const long k = sixteenth (beats);
        const int p = pos (pattern, all, k);
        if (plays (p)) return p;
        for (int b = 16; b < all; b += 16)          /* the clip was moved by some bars */
        {
            const int q = (p + b) % all;
            if (plays (q)) { shift[pattern & 15] = (int) (((k - q) % all + all) % all); return q; }
        }
        return -1;
    }
};

template <class Hit, int N = 128> struct LeadQueue
{
    struct Item { double at; int track; Hit hit; };
    Item items[N];
    int n = 0;
    void clear() { n = 0; }
    void push (double at, int track, const Hit& h) { if (n < N) items[n++] = { at, track, h }; }
    /* what is due before "to" (a late one too); fn (at, track, hit). What a jump in the song left behind is dropped: a
       step's repeats and shift never reach further than a beat (reach: a machine with slow tracks needs more). Clear it when the song STOPS, not when it starts: the first
       note is already in here by then */
    template <class Fn> void take (double to, Fn fn, double reach = 1.0)
    {
        int keep = 0;
        for (int i = 0; i < n; ++i)
            if (items[i].at > to + reach || items[i].at < to - 2.0) continue;
            else if (items[i].at < to) fn (items[i].at, items[i].track, items[i].hit);
            else items[keep++] = items[i];
        n = keep;
    }
};
} // namespace swtd
