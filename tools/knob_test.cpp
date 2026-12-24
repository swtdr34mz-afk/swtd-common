/* Do the knobs glide? Each continuous parameter jumps back and forth between two places, once per block of 512 samples, while
 * two notes are held - a host's automation, only coarser. A value taken as it comes makes a corner or a click right at the
 * block's start: the sound's sharpest changes gather in its first 32 samples. A gliding one spreads them. The number: how
 * much sharper the block's start is than the block's usual, against the same notes left alone.
 *   KnobTest still: the sound with every knob at rest, as a number per program (the same before and after a change?)
 *   KnobTest [threshold] [program]      build: -DSWTD_KNOBS=ON (tools/standard.cmake) */
#include <juce_audio_processors/juce_audio_processors.h>
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <memory>
#include <vector>
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter();
static constexpr int BLK = 512, BINS = 16, W = BLK / BINS;
struct Head : juce::AudioPlayHead { juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm(120.0); i.setPpqPosition(0.0); i.setIsPlaying(false); return i; } };
int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 1 && juce::String(argv[1]) == "still") {
        std::printf("knobs still:");
        for (int pr = 0; pr < 4; ++pr) {
            std::unique_ptr<juce::AudioProcessor> q(createPluginFilter());
            q->setRateAndBufferSizeDetails(48000.0, BLK);
            q->setCurrentProgram(pr);
            q->prepareToPlay(48000.0, BLK);
            juce::AudioBuffer<float> b(juce::jmax(2, q->getTotalNumInputChannels(), q->getTotalNumOutputChannels()), BLK);
            juce::uint64 h = 1469598103934665603ull;
            double e = 0;
            for (int i = 0; i < 300; ++i) {
                juce::MidiBuffer m;
                if (i == 4) { m.addEvent(juce::MidiMessage::noteOn(1, 45, (juce::uint8)100), 0); m.addEvent(juce::MidiMessage::noteOn(1, 57, (juce::uint8)70), 100); }
                if (i == 200) { m.addEvent(juce::MidiMessage::noteOff(1, 45), 0); m.addEvent(juce::MidiMessage::noteOff(1, 57), 100); }
                b.clear();
                q->processBlock(b, m);
                for (int k = 0; k < BLK; ++k) { const float x = b.getSample(0, k); juce::uint32 u; std::memcpy(&u, &x, 4); h = (h ^ u) * 1099511628211ull; e += (double)x * x; }
            }
            std::printf(" %d %s %.4f", pr, juce::String::toHexString((juce::int64)h).toRawUTF8(), std::sqrt(e / (300.0 * BLK)));
        }
        std::printf("\n");
        return 0;
    }
    const double limit = argc > 1 ? std::atof(argv[1]) : 2.0;
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    Head head;
    p->setPlayHead(&head);
    p->setRateAndBufferSizeDetails(48000.0, BLK);
    p->prepareToPlay(48000.0, BLK);
    if (argc > 2) p->setCurrentProgram(std::atoi(argv[2]));
    juce::AudioBuffer<float> buf(juce::jmax(2, p->getTotalNumInputChannels(), p->getTotalNumOutputChannels()), BLK);
    float x1 = 0, x2 = 0;
    std::vector<double> bin((size_t)BINS);
    auto run = [&](bool on, bool count) {
        juce::MidiBuffer m;
        if (on) { m.addEvent(juce::MidiMessage::noteOn(1, 45, (juce::uint8)100), 0); m.addEvent(juce::MidiMessage::noteOn(1, 57, (juce::uint8)100), 0); }
        buf.clear();
        p->processBlock(buf, m);
        std::vector<double> e((size_t)BINS);
        double all = 1.0e-14;
        for (int i = 0; i < BLK; ++i) {
            const float x = buf.getSample(0, i), d = x - 2 * x1 + x2;
            x2 = x1, x1 = x;
            e[(size_t)(i / W)] += (double)d * d;
        }
        for (double v : e) all += v;
        if (count) for (int b = 0; b < BINS; ++b) bin[(size_t)b] += e[(size_t)b] / all;     /* (each block counts the same) */
    };
    auto sharp = [&] { auto s = bin; std::sort(s.begin(), s.end()); return bin[0] / juce::jmax(1.0e-9, s[BINS / 2]); };
    int bad = 0, tried = 0;
    std::vector<std::pair<double, juce::String>> list;
    const auto &ps = p->getParameters();
    std::vector<float> keep;
    for (auto *q : ps) keep.push_back(q->getValue());
    for (int k = 0; k < ps.size(); ++k) {
        auto *q = ps[k];
        if (q->isBoolean() || q->isDiscrete() || (q->getNumSteps() > 1 && q->getNumSteps() < 60)) continue;
        ++tried;
        p->reset();
        for (int i = 0; i < 24; ++i) run(i == 0, false);
        double r[2];
        for (int move = 0; move < 2; ++move) {
            std::fill(bin.begin(), bin.end(), 0.0);
            for (int i = 0; i < 80; ++i) {
                if (move) q->setValueNotifyingHost((i & 1) ? 0.35f : 0.65f);
                run(false, i > 0);
            }
            r[move] = sharp();
        }
        const double v = r[1] / r[0];
        list.push_back({v, q->getName(40)});
        if (v > limit) ++bad;
        q->setValueNotifyingHost(keep[(size_t)k]);
        juce::MidiBuffer off;
        off.addEvent(juce::MidiMessage::allNotesOff(1), 0);
        off.addEvent(juce::MidiMessage::noteOff(1, 45), 1); off.addEvent(juce::MidiMessage::noteOff(1, 57), 1);
        p->processBlock(buf, off);
    }
    std::sort(list.begin(), list.end(), [](auto &a, auto &b) { return a.first > b.first; });
    std::printf("knobs %s: %d of %d heard as steps:", argc > 2 ? argv[2] : "0", bad, tried);
    for (size_t i = 0; i < list.size() && (i < 3 || (i < 14 && list[i].first > limit * 0.6)); ++i) std::printf(" %s %.1f,", list[i].second.toRawUTF8(), list[i].first);
    std::printf("\n");
    return bad ? 1 : 0;
}
