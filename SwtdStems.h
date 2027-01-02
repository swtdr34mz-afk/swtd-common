/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz */
/* SwtdStems.h: one click, and every track of a drum machine lies in a folder as its own WAV, the whole mix beside them.
 *
 * How: a second, unseen copy of the plugin gets the state of the one on the screen, a transport that runs from zero, and
 * plays twice: once with every drum on its own output (the stems, and what stays on the main out: FX), once as it is
 * (MIX). Nothing of the engine is touched, the open plugin plays on. All files start at the same point and are equally long.
 *
 *   class MyProcessor : public juce::AudioProcessor, public swtd::stems::Host {
 *       swtd::stems::Job stemJob() override;                                 // what: name, tempo, length
 *       void stemSetup(juce::AudioProcessor &copy, bool split) override;     // the copy: follows the host, outs SPLIT or MIX,
 *                                                                            // and what the state does not hold (mutes)
 *   };
 *   swtd::stems::Key key{proc, proc};                                        // the key for the panel
 *
 * The files: Documents/swtdr34mz/<product>/Stems/<name> <bpm>bpm/, 32 bit float (an own output has no limiter: nothing
 * clips). A track that is silent all the way gets no file. Test: tools/stems_test.cpp (-DSWTD_STEMS=ON, target StemsTest). */
#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "SwtdFolder.h"
#include <array>
#include <atomic>
#include <cmath>
#include <functional>
#include <memory>
#include <thread>
#include <vector>

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter();

namespace swtd::stems
{
struct Job {
    juce::String product;        /* the folder's name */
    juce::String name;           /* the pattern's, the song's */
    double bpm = 120.0;
    double beats = 4.0;          /* one round, in quarter notes */
    bool song = false;           /* a song: once through. A pattern: as many whole rounds as fill eight bars */
    juce::StringArray tracks;    /* the own outputs in order (bus 1, 2 ...); empty: the names of the busses */
    bool mainIsMix = false;      /* the main out keeps every drum although it has its own output: no FX file */
    double tail = 4.0;           /* seconds after the end: what rings on */
    double length() const { return song ? juce::jmax(1.0, beats) : juce::jmax(1.0, beats) * std::ceil(32.0 / juce::jmax(1.0, beats) - 1e-9); }
};

struct Export;
struct Host {
    virtual ~Host();                                                  /* (closed while it runs: it stops first) */
    virtual Job stemJob() = 0;
    virtual void stemSetup(juce::AudioProcessor &copy, bool split) = 0;
    virtual bool stemReady(juce::AudioProcessor &) { return true; }   /* (a copy that loads its sounds in the background) */
    std::shared_ptr<Export> stems;                                    /* the one that runs, or the last */
};

/* the transport the copy hears */
struct Head : juce::AudioPlayHead {
    double ppq = 0.0, bpm = 120.0, sr = 48000.0;
    bool playing = false;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setBpm(bpm);
        p.setPpqPosition(ppq);
        p.setTimeInSamples((juce::int64)std::llround(ppq * 60.0 / bpm * sr));
        p.setTimeInSeconds(ppq * 60.0 / bpm);
        p.setTimeSignature(TimeSignature{4, 4});
        p.setPpqPositionOfLastBarStart(std::floor(ppq / 4.0) * 4.0);
        p.setIsPlaying(playing);
        return p;
    }
};

struct Export : std::enable_shared_from_this<Export>, private juce::AsyncUpdater {
    std::atomic<float> progress{0.0f};
    std::atomic<int> state{0};                    /* 0 runs, 1 done, 2 done but nothing to hear (no files), -1 failed */
    juce::File folder;
    juce::Array<juce::File> files;                /* (read when it is done) */
    std::atomic<bool> stop{false};

    /* on the message thread: makes the copies, then plays them in the background. done: on the message thread */
    static std::shared_ptr<Export> start(juce::AudioProcessor &own, Host &host, std::function<void(Export &)> done = {})
    {
        auto x = std::make_shared<Export>();
        x->job = host.stemJob();
        x->job.bpm = juce::jlimit(20.0, 400.0, x->job.bpm);
        x->sr = own.getSampleRate() > 8000.0 ? own.getSampleRate() : 48000.0;
        juce::MemoryBlock mem;
        own.getStateInformation(mem);
        for (int k = 0; k < 2; ++k) {
            juce::AudioProcessor::setTypeOfNextNewPlugin(own.wrapperType == juce::AudioProcessor::wrapperType_Standalone
                                                             ? juce::AudioProcessor::wrapperType_Undefined : own.wrapperType);
            x->copy[k].reset(::createPluginFilter());
            juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Undefined);
            auto &c = *x->copy[k];
            x->head[k].bpm = x->job.bpm;
            x->head[k].sr = x->sr;
            c.setPlayHead(&x->head[k]);
            c.setNonRealtime(true);
            if (k == 0)
                c.enableAllBuses();
            c.setRateAndBufferSizeDetails(x->sr, BLOCK);
            c.setStateInformation(mem.getData(), (int)mem.getSize());
            host.stemSetup(c, k == 0);
            c.prepareToPlay(x->sr, BLOCK);
        }
        juce::String base = x->job.name.trim();
        if (base.isEmpty()) base = x->job.song ? "Song" : "Pattern";
        x->base = juce::File::createLegalFileName(base + " " + juce::String(x->job.bpm, std::abs(x->job.bpm - std::round(x->job.bpm)) < 0.05 ? 0 : 1) + "bpm");
        x->folder = root(x->job.product).getChildFile(x->base).getNonexistentSibling(true);
        host.stems = x;
        x->done = done;
        x->worker = std::thread([e = x.get()] { e->good = e->run(); e->triggerAsyncUpdate(); });
        return x;
    }
    /* the plugin goes: nothing of it may run or wait in the queue any more (the DAW unloads its code) */
    void halt()
    {
        stop = true;
        if (worker.joinable()) worker.join();
        cancelPendingUpdate();
    }
    ~Export() override { halt(); }
    static juce::File root(const juce::String &product) { return swtd::folder::of(product).getChildFile("Stems"); }

private:
    /* back on the message thread: the copies die where they were made */
    void handleAsyncUpdate() override
    {
        if (worker.joinable()) worker.join();
        const auto keep = shared_from_this();
        for (auto &c : copy) c.reset();
        state = !good ? -1 : files.isEmpty() ? 2 : 1;
        if (done) done(*this);
    }
    static constexpr int BLOCK = 256;
    std::thread worker;
    std::function<void(Export &)> done;
    bool good = false;
    Job job;
    double sr = 48000.0;
    juce::String base;
    std::unique_ptr<juce::AudioProcessor> copy[2];
    Head head[2];

    struct Out {
        juce::File file;
        std::unique_ptr<juce::AudioFormatWriter> w;
        float peak = 0.0f;
        int ch = 0, n = 2;
    };
    std::unique_ptr<Out> open(const juce::String &name, int ch, int n)
    {
        auto o = std::make_unique<Out>();
        o->file = folder.getChildFile(juce::File::createLegalFileName(base + " " + name + ".wav"));
        o->ch = ch;
        o->n = juce::jlimit(1, 2, n);
        o->file.deleteFile();
        auto os = o->file.createOutputStream();
        if (!os) return {};
        juce::WavAudioFormat wav;
        juce::StringPairArray meta;
        meta.set("bpm", juce::String(job.bpm));
        o->w.reset(wav.createWriterFor(os.get(), sr, (unsigned)o->n, 32, meta, 0));
        if (!o->w) return {};
        os.release();   /* (the writer owns it now) */
        return o;
    }
    bool run()
    {
        if (!folder.createDirectory()) return false;
        for (int k = 0; k < 2; ++k)
            if (!pass(k)) { files.clear(); folder.deleteRecursively(); return false; }
        files.sort();
        if (files.isEmpty()) folder.deleteRecursively();   /* (nothing on the steps: no empty folder either) */
        return true;
    }
    bool pass(int k)
    {
        auto &p = *copy[k];
        auto &h = head[k];
        juce::AudioBuffer<float> b(juce::jmax(2, p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), BLOCK);
        juce::MidiBuffer midi;
        auto play = [&](int n) {
            juce::AudioBuffer<float> part(b.getArrayOfWritePointers(), b.getNumChannels(), n);
            part.clear();
            midi.clear();
            const juce::ScopedLock l(p.getCallbackLock());
            p.processBlock(part, midi);
        };
        /* standing still first: the knobs arrive, sounds load */
        auto *host = dynamic_cast<Host *>(&p);
        for (int i = 0; i < 60; ++i) play(BLOCK);
        for (int i = 0; i < 1500 && host != nullptr && !host->stemReady(p); ++i) {
            if (stop) return false;
            juce::Thread::sleep(10);
            play(BLOCK);
        }
        for (int i = 0; i < 20; ++i) play(BLOCK);

        std::vector<std::unique_ptr<Out>> outs;
        if (k == 1) outs.push_back(open("MIX", p.getChannelIndexInProcessBlockBuffer(false, 0, 0), p.getChannelCountOfBus(false, 0)));
        else
            for (int bus = 0; bus < p.getBusCount(false); ++bus) {
                auto *o = p.getBus(false, bus);
                if (o == nullptr || !o->isEnabled() || o->getNumberOfChannels() < 1 || (bus == 0 && job.mainIsMix)) continue;
                const auto name = bus == 0 ? juce::String("FX") : juce::isPositiveAndBelow(bus - 1, job.tracks.size()) ? job.tracks[bus - 1] : o->getName().endsWith(" Out") ? o->getName().dropLastCharacters(4) : o->getName();
                outs.push_back(open(bus == 0 ? name : juce::String(bus).paddedLeft('0', 2) + " " + name, p.getChannelIndexInProcessBlockBuffer(false, bus, 0), o->getNumberOfChannels()));
            }
        for (auto &o : outs) if (!o) return false;

        const double spb = job.bpm / 60.0 / sr;
        const auto body = (juce::int64)std::llround(job.length() / spb), len = body + (juce::int64)(job.tail * sr), fade = (juce::int64)(0.2 * sr);
        const juce::int64 lat = juce::jmax(0, p.getLatencySamples());
        h.playing = true;
        for (juce::int64 at = 0; at < len + lat;) {
            if (stop) return false;
            const int n = (int)juce::jmin((juce::int64)BLOCK, at < body ? body - at : len + lat - at);
            h.playing = at < body;
            h.ppq = (double)at * spb;
            play(n);
            const int skip = (int)juce::jlimit((juce::int64)0, (juce::int64)n, lat - at);
            if (n > skip) {
                const auto t = at + skip - lat;
                if (t + n - skip > len - fade)
                    for (int c = 0; c < b.getNumChannels(); ++c)
                        for (int i = skip; i < n; ++i) b.getWritePointer(c)[i] *= juce::jlimit(0.0f, 1.0f, (float)(len - (at + i - lat)) / (float)fade);
                for (auto &o : outs) {
                    juce::AudioBuffer<float> part(b.getArrayOfWritePointers() + o->ch, o->n, skip, n - skip);
                    o->peak = juce::jmax(o->peak, part.getMagnitude(0, n - skip));
                    if (!o->w->writeFromAudioSampleBuffer(part, 0, n - skip)) return false;
                }
            }
            at += n;
            progress = ((float)k + (float)at / (float)(len + lat)) * 0.5f;
        }
        for (auto &o : outs) {
            o->w.reset();
            if (o->peak > 1.0e-4f) files.add(o->file); else o->file.deleteFile();
        }
        return true;
    }
};

inline Host::~Host() { if (stems) stems->halt(); }

/* a key as most of the bars above the panels have them: the colours top to bottom, at rest and under the mouse */
inline auto barLook(std::function<juce::Font(float)> font, float size, juce::uint32 text, juce::uint32 lit, juce::uint32 rim,
                    std::array<juce::uint32, 2> rest, std::array<juce::uint32, 2> over)
{
    return [=](juce::Graphics &g, juce::Rectangle<float> r, const juce::String &w, bool hot, bool, bool at) {
        const auto &c = at ? over : rest;
        g.setGradientFill({juce::Colour(c[0]), r.getX(), r.getY(), juce::Colour(c[1]), r.getX(), r.getBottom(), false});
        r = r.reduced(0.6f);
        g.fillRoundedRectangle(r, 5.0f);
        g.setColour(juce::Colour(0x30ffffff));
        g.drawHorizontalLine((int)r.getY() + 1, r.getX() + 4, r.getRight() - 4);
        g.setColour(juce::Colour(rim));
        g.drawRoundedRectangle(r, 5.0f, 1.2f);
        g.setColour(juce::Colour(hot ? lit : text));
        g.setFont(font(size));
        g.drawFittedText(w, r.toNearestInt(), juce::Justification::centred, 1, 0.8f);
    };
}

/* the key for the panel: a click makes the stems and opens their folder, a right click opens it. While it works it says how far */
class Key : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    Key(juce::AudioProcessor &p, Host &h) : proc(p), host(h)
    {
        setTooltip("STEMS: every track as its own WAV, and the mix, in one folder. Right click: open the folder");
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setTitle("Stems");
        if (host.stems && host.stems->state == 0) startTimerHz(15);
    }
    juce::Colour body{0xff2b2e33}, text{0xffc0c5cb}, lit{0xffff8a1f};
    std::function<juce::Font(float)> fontFn;
    std::function<void(juce::Graphics &, juce::Rectangle<float>, const juce::String &, bool hot, bool down, bool over)> paintFn;   /* a panel with keys of its own look */
    bool open = true;                                              /* (tests: no window of the file manager) */
    juce::String word() const
    {
        if (host.stems && host.stems->state == 0) return juce::String((int)(host.stems->progress * 100.0f)) + " %";
        return shown != 0 && juce::Time::getMillisecondCounter() - shown < 2500 ? (host.stems == nullptr || host.stems->state < 0 ? "FAILED" : host.stems->state == 2 ? "EMPTY" : "DONE") : "STEMS";
    }
    void click()
    {
        if (host.stems && host.stems->state == 0) return;
        Export::start(proc, host, [self = juce::Component::SafePointer<Key>(this)](Export &x) {
            if (self == nullptr) return;
            self->shown = juce::jmax<juce::uint32>(1, juce::Time::getMillisecondCounter());
            self->repaint();
            if (self->open && x.state > 0 && !x.files.isEmpty()) x.files.getReference(0).revealToUser();
        });
        startTimerHz(15);
        repaint();
    }
    void paint(juce::Graphics &g) override
    {
        const auto w = word();
        const bool hot = w != "STEMS", down = isMouseButtonDown();
        auto r = getLocalBounds().toFloat();
        if (paintFn) { paintFn(g, r, w, hot, down, isMouseOver()); return; }
        r = r.reduced(0.5f);
        const float rad = r.getHeight() * 0.22f;
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillRoundedRectangle(r.translated(0.0f, 1.2f), rad);
        const auto c = r.translated(0.0f, down ? 0.8f : 0.0f);
        g.setGradientFill({body.brighter(down ? 0.05f : 0.28f), r.getX(), r.getY(), body.darker(down ? 0.1f : 0.25f), r.getX(), r.getBottom(), false});
        g.fillRoundedRectangle(c, rad);
        g.setColour(juce::Colours::white.withAlpha(down ? 0.05f : 0.13f));
        g.drawRoundedRectangle(c.reduced(0.6f), rad, 0.8f);
        g.setColour(hot ? lit : text);
        float fh = juce::jmin(c.getHeight() * 0.62f, 15.0f);
        auto mk = [&](float s) { return fontFn ? fontFn(s) : juce::Font(juce::FontOptions(s, juce::Font::bold)); };
        auto f = mk(fh);
        for (int i = 0; i < 12 && juce::GlyphArrangement::getStringWidth(f, w) > c.getWidth() - 8.0f; ++i) f = mk(fh *= 0.94f);
        g.setFont(f);
        g.drawText(w, c, juce::Justification::centred, false);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) {
            auto d = Export::root(host.stemJob().product);
            if (d.isDirectory() || d.createDirectory()) { if (open) d.startAsProcess(); }
            return;
        }
        repaint();
    }
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    void mouseUp(const juce::MouseEvent &e) override
    {
        if (!e.mods.isPopupMenu() && contains(e.getPosition())) click();
        repaint();
    }

private:
    void timerCallback() override
    {
        repaint();
        if (!(host.stems && host.stems->state == 0) && (shown == 0 || juce::Time::getMillisecondCounter() - shown > 2600)) { shown = 0; stopTimer(); repaint(); }
    }
    juce::AudioProcessor &proc;
    Host &host;
    juce::uint32 shown = 0;
};
} // namespace swtd::stems
