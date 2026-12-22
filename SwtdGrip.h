/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (swtd-common) */
/* A control in the hand: take() at the press opens the host's gesture of every parameter it moves, letGo() at the release
 * closes them, however long the hand rests or how often the values move (a setter's own begin / end inside it never
 * reaches the host: SwtdGesture.h counts). It also closes when the control goes away in mid-drag. */
#pragma once
#include "SwtdGesture.h"
#include <vector>

namespace swtd
{
struct Grip {
    Grip() = default;
    Grip(const Grip &) = delete;
    Grip &operator=(const Grip &) = delete;
    ~Grip() { letGo(); }
    void take(juce::AudioProcessorParameter *p) { letGo(); add(p); }
    void add(juce::AudioProcessorParameter *p)
    {
        if (p == nullptr) return;
        held.push_back(p);
        gestureBegin(p);
    }
    void letGo()
    {
        for (auto *p : held) gestureEnd(p);
        held.clear();
    }

private:
    std::vector<juce::AudioProcessorParameter *> held;
};
} // namespace swtd
