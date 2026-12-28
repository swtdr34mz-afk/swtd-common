/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SWTD AUDIO) */
/* SwtdReach.h for projects and preset files: whatever was saved before the envelope reached further is converted once,
 * right after it was read, so it sounds as it did. What is saved now carries a mark and is left alone.
 *
 *     reading:  auto xml = swtd::reach::upgraded(getXmlFromBinary(data, size), ENV_REACH, isEnv);     (or a preset file's)
 *     writing:  swtd::reach::mark(*xml);                                                              (its outermost element)
 *
 * isEnv(id): is this the id of an ENV AMOUNT knob? Found both ways the plugins save a knob: <PARAM id= value=> and id="value". */
#pragma once
#include "SwtdReach.h"

namespace swtd::reach
{
constexpr const char *MARK = "envReach";

inline void mark(juce::XmlElement &x) { x.setAttribute(MARK, 2); }
inline bool isMarked(const juce::XmlElement &x) { return x.hasAttribute(MARK); }

template <class IsEnv>
void convert(juce::XmlElement &x, const swtd_reach_t &r, IsEnv &&isEnv)
{
    auto put = [&](const juce::String &name) {
        const double v = x.getDoubleAttribute(name);
        const float to = swtd_reach_upgrade(&r, (float)v);
        if (std::abs((double)to - v) < 1e-6)
            return;
        if (r.step >= 1.0f) x.setAttribute(name, juce::roundToInt(to));
        else x.setAttribute(name, (double)to);
    };
    if (x.hasTagName("PARAM")) {
        if (x.hasAttribute("value") && isEnv(x.getStringAttribute("id")))
            put("value");
    } else {
        juce::StringArray names;
        for (int i = 0; i < x.getNumAttributes(); i++)
            if (isEnv(x.getAttributeName(i)))
                names.add(x.getAttributeName(i));
        for (auto &n : names)
            put(n);
    }
    for (auto *c : x.getChildIterator())
        convert(*c, r, isEnv);
}

template <class IsEnv>
std::unique_ptr<juce::XmlElement> upgraded(std::unique_ptr<juce::XmlElement> x, const swtd_reach_t &r, IsEnv &&isEnv)
{
    if (x && !isMarked(*x)) {
        convert(*x, r, isEnv);
        mark(*x);
    }
    return x;
}
} // namespace swtd::reach
