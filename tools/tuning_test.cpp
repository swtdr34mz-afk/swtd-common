/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (swtd-common) */
/* Does the plugin follow an MTS-ESP master (SwtdTuning.h)? On any plugin, which it knows nothing about: the test itself is
 * the master, through ODDSound's real library, plays keys and measures by how many cents the sound has moved against the
 * same keys in equal temperament. Every key gets an offset of its own, so a plugin that moves all keys alike fails.
 * Needs /usr/local/lib/libMTS.so (without it: "left out", no error). TUNE_KEYS="40,52,60" other keys, TUNE_CENTS="12" the
 * tolerance (a player's own unrest), TUNE_HOLD=0: a plugin that takes the scale at the start of a note only. */
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <cstdio>
#include <vector>

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter();
namespace {
int bad = 0;
void ok(bool good, const juce::String &what) { std::printf("%s  %s\n", good ? "ok  " : "FAIL", what.toRawUTF8()); std::fflush(stdout); bad += !good; }
constexpr double SR = 48000; constexpr int BLK = 256;
struct Master {
    juce::DynamicLibrary dll; void (*in)() = nullptr, (*out)() = nullptr; void (*set)(const double *) = nullptr; void (*filter)(bool, char, signed char) = nullptr; void (*clear)() = nullptr;
    template <typename F> bool get(F &f, const char *n) { f = reinterpret_cast<F>(dll.getFunction(n)); return f != nullptr; }
    bool open() { return dll.open("/usr/local/lib/libMTS.so") && get(in, "MTS_RegisterMaster") && get(out, "MTS_DeregisterMaster") && get(set, "MTS_SetNoteTunings") && (get(filter, "MTS_FilterNote") || get(filter, "MTS_SetNoteFilter")) && get(clear, "MTS_ClearNoteFilter"); }
    void scale(const std::vector<double> &off) { double f[128]; for (int i = 0; i < 128; i++) f[i] = 440 * std::pow(2.0, (i - 69 + off[(size_t)i]) / 12); set(f); }
};
using Sound = std::vector<float>;
/* fresh plugin state, keys down at 0 s; `later` is called at `when` seconds */
Sound play(juce::AudioProcessor &p, std::vector<int> keys, double secs, double when = -1, std::function<void()> later = {})
{
    p.releaseResources(); p.setRateAndBufferSizeDetails(SR, BLK); p.prepareToPlay(SR, BLK); Sound s; juce::AudioBuffer<float> b(juce::jmax(2, p.getTotalNumOutputChannels()), BLK);
    for (int i = 0; i * BLK < secs * SR; i++) {
        juce::MidiBuffer m; if (i == 2) for (int k : keys) m.addEvent(juce::MidiMessage::noteOn(1, k, .7f), 0);
        if (when >= 0 && i == (int)(when * SR / BLK)) later();
        b.clear(); p.processBlock(b, m); for (int q = 0; q < BLK; q++) s.push_back(.5f * (b.getSample(0, q) + b.getSample(1, q)));
    }
    return s;
}
double rms(const Sound &s, double from, double to) { double e = 0; size_t a = (size_t)(from * SR), z = juce::jmin(s.size(), (size_t)(to * SR)); for (size_t i = a; i < z; i++) e += (double)s[i] * s[i]; return std::sqrt(e / (double)juce::jmax<size_t>(1, z - a)); }
/* the spectrum on a scale of 1 cent, compressed, its slow slope taken out */
std::vector<float> cents(const Sound &s, double from, double to, double key)
{
    constexpr int ORD = 18; static juce::dsp::FFT fft(ORD); const int N = 1 << ORD; std::vector<float> x((size_t)N * 2); const size_t a = (size_t)(from * SR), n = (size_t)((to - from) * SR);
    for (size_t i = 0; i < n && a + i < s.size(); i++) x[i] = s[a + i] * (float)(.5 - .5 * std::cos(juce::MathConstants<double>::twoPi * (double)i / (double)n));
    fft.performFrequencyOnlyForwardTransform(x.data()); const double f0 = 440 * std::pow(2.0, (key - 69) / 12); std::vector<float> c;
    for (int k = -700; k < 3700; k++) { const double f = f0 * std::pow(2.0, k / 1200.0) * N / SR; const int i = (int)f; c.push_back(i + 1 < N / 2 ? (float)std::pow(x[(size_t)i] + (f - i) * (x[(size_t)i + 1] - x[(size_t)i]), .5) : 0.f); }
    return c;
}
/* by how many cents b lies above a, looked for within +-width around `about` */
double moved(const std::vector<float> &a, const std::vector<float> &b, double about, int width = 90)
{
    double best = -9; int at = 0; const int n = (int)a.size(), mid = juce::roundToInt(about);
    for (int d = mid - width; d <= mid + width; d++) { double xy = 0, xx = 1e-12, yy = 1e-12; for (int i = juce::jmax(0, -d); i < juce::jmin(n, n - d); i++) { xy += (double)a[(size_t)i] * b[(size_t)(i + d)]; xx += (double)a[(size_t)i] * a[(size_t)i]; yy += (double)b[(size_t)(i + d)] * b[(size_t)(i + d)]; } const double r = xy / std::sqrt(xx * yy); if (r > best) { best = r; at = d; } }
    return at;
}
juce::String c1(double v) { return juce::String(v, 0) + " ct"; }
}
int main()
{
    juce::ScopedJuceInitialiser_GUI gui; Master m; if (!m.open()) { std::printf("left out: no /usr/local/lib/libMTS.so\n"); return 0; }
    auto env = [](const char *n, const char *d) { return juce::SystemStats::getEnvironmentVariable(n, d); };
    std::vector<int> keys; for (auto &t : juce::StringArray::fromTokens(env("TUNE_KEYS", "43,52,60,67,76"), ",", "")) keys.push_back(t.getIntValue());
    const double tol = env("TUNE_CENTS", "9").getDoubleValue(); const bool hold = env("TUNE_HOLD", "1") != "0"; const int mid = keys[keys.size() / 2];
    std::unique_ptr<juce::AudioProcessor> pp(createPluginFilter()); auto &p = *pp; p.setNonRealtime(true);   /* a plugin with recordings waits for them */ const std::vector<double> none(128); std::printf("%s\n", p.getName().toRawUTF8());
    std::vector<double> odd(128), wide(128); for (int i = 0; i < 128; i++) { static const double O[12] = { 0, .43, -.31, .5, -.14, .27, -.49, .36, -.22, .11, -.4, .19 }; odd[(size_t)i] = O[(i * 5) % 12]; wide[(size_t)i] = (i - 60) * (12.0 / 19 - 1); }
    const Sound rest = play(p, {}, .3); std::vector<Sound> even; for (int k : keys) even.push_back(play(p, { k }, 1.6)); const double level = rms(even[keys.size() / 2], .4, 1.5);
    ok(level > 1e-4, "it plays: " + juce::String(juce::Decibels::gainToDecibels(level), 1) + " dB");
    auto check = [&](const std::vector<double> &off, const char *name) { for (size_t i = 0; i < keys.size(); i++) { const double want = 100 * off[(size_t)keys[i]]; const Sound s = play(p, { keys[i] }, 1.6); bool fin = true; for (float x : s) fin &= std::isfinite(x);
        const double got = moved(cents(even[i], .4, 1.5, keys[i]), cents(s, .4, 1.5, keys[i]), want); ok(fin && std::abs(got - want) <= tol && rms(s, .4, 1.5) > 1e-4, juce::String(name) + ", key " + juce::String(keys[i]) + ": asked " + c1(want) + ", moved " + c1(got)); } };
    m.in(); m.scale(none); check(none, "a master in equal temperament");
    m.scale(odd); check(odd, "every key its own offset"); m.scale(wide); check(wide, "19 steps to the octave");
    if (hold) { m.scale(none); auto turn = none; turn[(size_t)mid] = .6; const Sound s = play(p, { mid }, 3.2, 1.6, [&] { m.scale(turn); }); m.scale(none); const Sound e = play(p, { mid }, 3.2);
        const double a = moved(cents(e, .4, 1.5, mid), cents(s, .4, 1.5, mid), 0), z = moved(cents(e, 2, 3.1, mid), cents(s, 2, 3.1, mid), 60); ok(std::abs(a) <= tol && std::abs(z - 60) <= tol, "the scale changes under a held key: " + c1(a) + ", then " + c1(z) + " of 60 ct");
        float j0 = 0, j1 = 0; auto jump = [](const Sound &x, double f, double t) { float j = 0; for (size_t i = (size_t)(f * SR); i < (size_t)(t * SR); i++) j = juce::jmax(j, std::abs(x[i + 1] - 2 * x[i] + x[i - 1])); return j; }; j0 = jump(e, 1.55, 1.75); j1 = jump(s, 1.55, 1.75); ok(j1 < 3 * j0 + 1e-3f, "without a click: " + juce::String(j1, 5) + " against " + juce::String(j0, 5)); }
    m.scale(none); m.filter(true, (char)mid, -1); { const double r = rms(play(p, { mid }, 1), .3, .9), o = rms(play(p, { mid + 1 }, 1), .3, .9); ok(r < .02 * level + 1e-5 && o > .02 * level, "a key the scale leaves out stays silent, its neighbour plays"); } m.clear();
    m.scale(odd); { auto s = play(p, { mid }, .2); } m.out(); check(none, "the master has gone");
    /* the other sounds may come from another engine: two keys each, far off their place */
    m.in(); for (int i = 1; i < p.getNumPrograms() && i <= 12; i++) { p.setCurrentProgram(i); for (int k : { keys[1], keys[3] }) { m.scale(none); const Sound a = play(p, { k }, 1.6); m.scale(wide); const Sound b = play(p, { k }, 1.6); if (rms(a, .4, 1.5) < 1e-4) continue;
        const double want = 100 * wide[(size_t)k], got = moved(cents(a, .4, 1.5, k), cents(b, .4, 1.5, k), want); ok(std::abs(got - want) <= tol, p.getProgramName(i) + ", key " + juce::String(k) + ": asked " + c1(want) + ", moved " + c1(got)); } } m.out();
    std::printf(bad ? "FAILED %d\n" : "all well\n", bad); pp.reset(); return bad ? 1 : 0;
}
