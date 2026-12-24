/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz
 *
 * MTS-ESP client: the plugin follows the tuning that M1CR0 (or any other MTS-ESP master) sends to the session.
 * Header-only, no windows.h. It talks to ODDSound's free library libMTS, which the master brings along; without the
 * library or without a master every key stays where it is and nothing is computed.
 *
 *   swtd::Tuning tuning;                      a member of the processor
 *   tuning.update();                          first thing in processBlock (cheap, no locks, no memory)
 *   if (tuning.skips(note)) return;           at note-on: a key the scale leaves out
 *   tuning.semis[note]                        what to add to the key, in semitones; read it while the note sounds too,
 *                                             so that held notes follow the master
 */
#pragma once
#include <juce_core/juce_core.h>
#include <cmath>

namespace swtd {
class Tuning
{
public:
    Tuning() { if (lib->join != nullptr) lib->join(); }
    ~Tuning() { if (lib->leave != nullptr) lib->leave(); }

    float semis[128] {};                                    /* offset of every key from equal temperament at 440 Hz */

    /* audio thread, once per block. true: something has changed */
    bool update()
    {
        const double *t = lib->ready() && lib->hasMaster() ? lib->table() : nullptr;
        if (t == nullptr) {
            if (! on) return false;
            on = false; for (int i = 0; i < 128; i++) { semis[i] = 0; seen[i] = 0; }
            return true;
        }
        bool moved = ! on; on = true;
        for (int i = 0; i < 128; i++) {
            const double f = t[i];
            if (f == seen[i]) continue;
            seen[i] = f; moved = true;
            const double s = f > 1.0 && f < 30000.0 ? 69.0 + 12.0 * std::log2(f / 440.0) - i : 0.0;
            semis[i] = std::abs(s) < 1e-4 ? 0.0f : (float) s;
        }
        return moved;
    }
    bool connected() const { return on; }
    bool skips(int note) const { return on && lib->filter != nullptr && lib->filter((char) (note & 127), (signed char) -1); }

    static juce::File libraryFile()
    {
       #if JUCE_WINDOWS
        return juce::File::getSpecialLocation(juce::File::globalApplicationsDirectory).getChildFile("Common Files/MTS-ESP/LIBMTS.dll");
       #elif JUCE_MAC
        return juce::File("/Library/Application Support/MTS-ESP/libMTS.dylib");
       #else
        return juce::File("/usr/local/lib/libMTS.so");
       #endif
    }

private:
    /* the library, once for all instances of a plugin; it goes with the last one */
    struct Lib
    {
        Lib()
        {
            const auto f = libraryFile();
            if (! f.existsAsFile() || ! dll.open(f.getFullPathName())) return;
            get(join, "MTS_RegisterClient"); get(leave, "MTS_DeregisterClient"); get(hasMaster, "MTS_HasMaster");
            get(table, "MTS_GetTuningTable"); get(filter, "MTS_ShouldFilterNote");
        }
        template <typename F> void get(F &f, const char *name) { f = reinterpret_cast<F>(dll.getFunction(name)); }
        bool ready() const { return hasMaster != nullptr && table != nullptr; }
        juce::DynamicLibrary dll;
        void (*join)() = nullptr; void (*leave)() = nullptr; bool (*hasMaster)() = nullptr;
        const double *(*table)() = nullptr; bool (*filter)(char, signed char) = nullptr;
    };
    juce::SharedResourcePointer<Lib> lib;
    double seen[128] {}; bool on = false;
    JUCE_DECLARE_NON_COPYABLE(Tuning)
};
}
