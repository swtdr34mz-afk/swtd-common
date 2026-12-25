/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (swtd-common) */
/* The measurable part of the plugin standard, on any plugin: it links the plugin itself and knows nothing about it.
 *   - just opened = the program it shows; silence and no load while nothing plays; every parameter comes back with the project
 *   - the window: at most 100 % and ~70 % of the screen the first time; its size kept, also for a new instance
 *   - the click areas: a step, pad or key never lies on its neighbour (a click on step 1's right edge once went to step 2,
 *     whose shadow margin lay above it): each part's hitTest is its visible outline, not its box with the shadow
 *   - every knob, found by trying (each spot of every component is dragged once): a drag is one host gesture from the
 *     press to the release; a right click moves nothing and asks the host for that knob's menu (MIDI learn)
 *   - a drum machine D4WN's BEAT can lead (SWTD Link): every pattern it calls free takes what the host writes, and nothing else is in it
 * Run on Linux with a fresh HOME under xvfb-run; tools/standard.cmake builds it. The same file in every repository: the
 * original is in swtd-common/tools. STD_SKIP="a,b": checks a plugin leaves out on purpose (init, idle, state, window,
 * menu, right, gesture, edge, link), STD_NOEDGE="PianoKey": kinds of parts that overlap on purpose, STD_NOMENU="id,Studio": parameters, or whole views,
 * whose right click does something else on purpose. */
#include <juce_audio_processors/juce_audio_processors.h>
#include "../SwtdLink.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cxxabi.h>
#include <dlfcn.h>
#include <map>
#include <set>
#include <vector>

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter();
namespace juce { namespace detail { bool dispatchNextMessageOnSystemQueue(bool returnIfNoPendingMessages); } }

namespace
{
int bad = 0;
juce::StringArray skip, noMenu, noEdge;
void say(bool good, const juce::String &group, const juce::String &what)
{
    const bool left = !good && skip.contains(group);
    std::printf("%s  %s\n", good ? "ok  " : left ? "left" : "FAIL", what.toRawUTF8());
    std::fflush(stdout);
    if (!good && !left) ++bad;
}
juce::String some(const juce::StringArray &a, int n = 9999)
{
    if (a.isEmpty()) return {};
    juce::StringArray b(a);
    if (b.size() > n) b.removeRange(n, b.size() - n);
    return ": " + juce::String(a.size()) + " - " + b.joinIntoString(", ") + (a.size() > n ? " ..." : "");
}
void pump(int ms)
{
    const auto end = juce::Time::getMillisecondCounterHiRes() + ms;
    do {
        while (juce::detail::dispatchNextMessageOnSystemQueue(true)) if (juce::Time::getMillisecondCounterHiRes() > end + 200) return;
        if (ms > 1) juce::Thread::sleep(1);
    } while (juce::Time::getMillisecondCounterHiRes() < end);
}
constexpr int BLOCK = 512;
struct Host : juce::AudioProcessorEditorHostContext {   /* a host that notes which menu it was asked for */
    std::set<const juce::AudioProcessorParameter *> asked;
    std::unique_ptr<juce::HostProvidedContextMenu> getContextMenuForParameter(const juce::AudioProcessorParameter *p) const override
    {
        const_cast<Host *>(this)->asked.insert(p);
        return {};
    }
};
struct Stopped : juce::AudioPlayHead {   /* a DAW that stands still */
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setBpm(120.0), i.setPpqPosition(0.0), i.setTimeInSamples(0), i.setIsPlaying(false);
        return i;
    }
};
struct Plugin {
    Stopped daw;
    std::unique_ptr<juce::AudioProcessor> p;
    Host host;
    std::unique_ptr<juce::AudioProcessorEditor> ed;
    juce::AudioBuffer<float> b;
    juce::MidiBuffer m;
    Plugin()
    {
        juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
        p.reset(createPluginFilter());
        juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Undefined);
        p->setPlayHead(&daw);
        p->enableAllBuses();
        p->setRateAndBufferSizeDetails(48000.0, BLOCK);
        p->prepareToPlay(48000.0, BLOCK);
        b.setSize(juce::jmax(2, p->getTotalNumInputChannels(), p->getTotalNumOutputChannels()), BLOCK);
        run(4);
        pump(60);
        run(4);
    }
    ~Plugin() { close(); }
    float run(int n) { float pk = 0; for (int i = 0; i < n; ++i) { b.clear(); m.clear(); p->processBlock(b, m); pk = juce::jmax(pk, b.getMagnitude(0, BLOCK)); } return pk; }
    juce::AudioProcessorEditor &open() { close(); ed.reset(p->createEditorIfNeeded()); ed->setHostContext(&host); return *ed; }
    void close() { if (ed != nullptr) { p->editorBeingDeleted(ed.get()); ed.reset(); } }
};
juce::String nameOf(const juce::AudioProcessorParameter *p)
{
    if (auto *w = dynamic_cast<const juce::AudioProcessorParameterWithID *>(p)) return w->paramID;
    return p->getName(32);
}
juce::String typeName(const juce::Component &c)
{
    int st = 0;
    char *n = abi::__cxa_demangle(typeid(c).name(), nullptr, nullptr, &st);
    juce::String s(n != nullptr ? n : typeid(c).name());
    std::free(n);
    return s;
}
using Path = std::vector<int>;
void collect(juce::Component &c, const Path &at, std::vector<Path> &out)
{
    const auto t = typeName(c);
    for (const char *no : { "Kofi", "KoFi", "HelpButton", "welcome", "Welcome", "Resizable", "Manual", "Tooltip", "Tips", "AlertWindow", "FileBrowser", "Remote" })
        if (t.contains(no)) return;
    if (!at.empty() && c.getWidth() > 3 && c.getHeight() > 3) out.push_back(at);
    for (int i = 0; i < c.getNumChildComponents(); ++i) { Path q(at); q.push_back(i); collect(*c.getChildComponent(i), q, out); }
}
juce::Component *find(juce::Component &root, const Path &at)
{
    auto *c = &root;
    for (int i : at) { c = c->getChildComponent(i); if (c == nullptr) return nullptr; }
    return c;
}
struct Watch : juce::AudioProcessorParameter::Listener {
    struct N { std::set<int> values; int begun = 0, ended = 0; };
    std::map<int, N> n;
    void parameterValueChanged(int i, float v) override { n[i].values.insert((int)std::lround(v * 100000.0f)); }
    void parameterGestureChanged(int i, bool g) override { ++(g ? n[i].begun : n[i].ended); }
};
void quietX();
void calm()
{
    quietX();
    juce::PopupMenu::dismissAllActiveMenus();
    juce::ModalComponentManager::getInstance()->cancelAllModalComponents();
}
void drag(juce::Component &on, juce::Point<float> at, int button, bool all = true)
{
    juce::Component::SafePointer<juce::Component> c(&on);
    const auto src = juce::Desktop::getInstance().getMainMouseSource();
    auto ev = [&](juce::Point<float> p, bool moved) {
        const auto now = juce::Time::getCurrentTime();
        return juce::MouseEvent(src, p, juce::ModifierKeys(button), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, c, c, now, at, now, 1, moved);
    };
    if (c) c->mouseDown(ev(at, false));
    for (int k = 1; k <= 6 && c && all; ++k) c->mouseDrag(ev(at.translated(9.0f * (float)k, -9.0f * (float)k), true));
    if (c) c->mouseUp(ev(all ? at.translated(54.0f, -54.0f) : at, all));
    calm();
}
/* a click may open a drag image or a dialog the bare X server knows nothing of: noted, not fatal */
void quietX()
{
    if (void *x = dlopen("libX11.so.6", RTLD_LAZY))
        if (auto *set = (void *(*)(int (*)(void *, void *)))dlsym(x, "XSetErrorHandler")) set([](void *, void *) { return 0; });
}
/* neighbours of one kind (steps, pads, keys) whose click areas lie on each other: the upper one takes the lower one's edge */
void edges(juce::Component &c, juce::StringArray &out, int &pairs)
{
    std::vector<juce::Component *> k;
    for (auto *x : c.getChildren()) if (x->isVisible() && x->getWidth() > 5 && x->getHeight() > 5) k.push_back(x);
    for (size_t i = 0; i < k.size(); ++i)
        for (size_t j = i + 1; j < k.size(); ++j) {
            if (typeid(*k[i]) != typeid(*k[j])) continue;
            const auto kind = typeName(*k[i]).fromLastOccurrenceOf("::", false, false);
            if (noEdge.contains(kind)) continue;
            const auto both = k[i]->getBoundsInParent().getIntersection(k[j]->getBoundsInParent());
            if (both.isEmpty()) continue;
            ++pairs;
            juce::Rectangle<int> on;
            for (int y = both.getY(); y < both.getBottom(); ++y)
                for (int x = both.getX(); x < both.getRight(); ++x) {
                    const juce::Point<int> p(x, y), a = k[i]->getLocalPoint(&c, p), b = k[j]->getLocalPoint(&c, p);
                    if (k[i]->getLocalBounds().contains(a) && k[j]->getLocalBounds().contains(b) && k[i]->hitTest(a.x, a.y) && k[j]->hitTest(b.x, b.y)) { const juce::Rectangle<int> q(x, y, 1, 1); on = on.isEmpty() ? q : on.getUnion(q); }
                }
            if (juce::jmin(on.getWidth(), on.getHeight()) > 3)   /* (a shared line or a rounded outline: nothing to click there) */
                out.add(kind + " at " + juce::String(k[i]->getX()) + "," + juce::String(k[i]->getY()) + " under the next by " + juce::String(on.getWidth()) + " x " + juce::String(on.getHeight()));
        }
    for (auto *x : k) edges(*x, out, pairs);
}
struct Spot { Path path; juce::Point<float> at; int param; juce::String where; };
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    quietX();
    skip.addTokens(juce::SystemStats::getEnvironmentVariable("STD_SKIP", {}), ",", "");
    noMenu.addTokens(juce::SystemStats::getEnvironmentVariable("STD_NOMENU", {}), ",", "");
    noEdge.addTokens(juce::SystemStats::getEnvironmentVariable("STD_NOEDGE", {}), ",", "");
    if (const auto shot = juce::StringArray::fromTokens(juce::SystemStats::getEnvironmentVariable("STD_SHOT", {}), ",", ""); shot.size() > 0) {
        Plugin a;   /* STD_SHOT="file.png,width,program": a clean picture of the editor, and nothing else */
        if (shot.size() > 2) { a.p->setCurrentProgram(shot[2].getIntValue()); pump(200); a.run(20); }
        auto &e = a.open();
        if (shot.size() > 1) { const int w = shot[1].getIntValue(); e.setBoundsConstrained({ 0, 0, w, (int)std::lround((double)w * e.getHeight() / e.getWidth()) }); if (e.getWidth() != w) e.setSize(w, (int)std::lround((double)w * e.getHeight() / e.getWidth())); }
        for (auto *c : e.getChildren()) if (typeName(*c).containsIgnoreCase("welcome")) c->setVisible(false);
        pump(1500);
        const auto img = e.createComponentSnapshot(e.getLocalBounds(), true, 1.0f);
        auto f = juce::File::getCurrentWorkingDirectory().getChildFile(shot[0]);
        f.deleteFile();
        juce::FileOutputStream os(f);
        return juce::PNGImageFormat().writeImageToStream(img, os) ? 0 : 1;
    }
    {   /* just opened, idle */
        Plugin a;
        const auto &ps = a.p->getParameters();
        std::vector<float> was;
        for (auto *q : ps) was.push_back(q->getValue());
        const float pk = a.run(300);
        say(pk < 2.0e-4f, "idle", "nothing played: silence (peak " + juce::String(pk, 6) + ")");
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        a.run(1500);
        const double pc = (juce::Time::getMillisecondCounterHiRes() - t0) / (1500.0 * BLOCK / 48.0) * 100.0;
        say(pc < 4.0, "idle", "nothing played: " + juce::String(pc, 2) + " % of a core");
        if (a.p->getNumPrograms() > 1) {
            const int cur = juce::jmax(0, a.p->getCurrentProgram());   /* (the one it says it opens with) */
            a.p->setCurrentProgram(cur);
            pump(80); a.run(8); pump(80);
            juce::StringArray d;
            for (int i = 0; i < ps.size(); ++i) if (std::abs(ps[i]->getValue() - was[(size_t)i]) > 1e-3f) d.add(nameOf(ps[i]) + " " + juce::String(was[(size_t)i], 2) + "/" + juce::String(ps[i]->getValue(), 2));
            say(d.isEmpty(), "init", "just opened = its program " + juce::String(cur + 1) + " (" + a.p->getProgramName(cur) + ")" + some(d));
        }
    }
    {   /* the project */
        Plugin a, c;
        juce::Random r(7);
        const auto &ps = a.p->getParameters();
        for (auto *q : ps) { const int st = q->getNumSteps(); q->setValueNotifyingHost(q->isDiscrete() && st > 1 && st < 2000 ? (float)r.nextInt(st) / (float)(st - 1) : r.nextFloat()); }
        a.run(8); pump(100); a.run(8);
        juce::MemoryBlock mb;
        a.p->getStateInformation(mb);
        c.p->setStateInformation(mb.getData(), (int)mb.getSize());
        c.run(8); pump(100); c.run(8);
        juce::StringArray d;
        for (int i = 0; i < ps.size(); ++i) { const float x = ps[i]->getValue(), y = c.p->getParameters()[i]->getValue(); if (std::abs(x - y) > 2e-3f) d.add(nameOf(ps[i]) + " " + juce::String(x, 3) + "/" + juce::String(y, 3)); }
        say(d.isEmpty(), "state", juce::String(ps.size()) + " parameters come back with the project" + some(d));
    }
    {   /* SWTD Link: the patterns a host may take */
        Plugin a;
        auto link = [&] {
            juce::MemoryBlock mb; a.p->getStateInformation(mb);
            auto x = juce::AudioProcessor::getXmlFromBinary(mb.getData(), (int)mb.getSize());
            return x != nullptr ? juce::ValueTree::fromXml(*x) : juce::ValueTree::readFromData(mb.getData(), mb.getSize());
        };
        a.run(8); pump(50);
        const auto st = link();
        const auto voices = swtd::link::read(st);
        if (swtd::link::hasDetails(st) && !voices.empty()) {
            const int note = voices[0].note;
            const auto taken = swtd::link::readTaken(st);
            std::set<int> listed;
            for (auto &p : swtd::link::readPatterns(st)) listed.insert(p.n);
            juce::StringArray lost, rest;
            int freeOnes = 0;
            for (int n = 0; n < 16; ++n) {
                if (listed.count(n) > 0 || std::find(taken.begin(), taken.end(), n) != taken.end()) continue;
                ++freeOnes;
                swtd::link::Row row;
                row.note = note; row.steps.assign(16, 0); row.chance.assign(16, 100); row.steps[0] = 100;
                a.b.clear(); a.m.clear(); a.m.addEvent(swtd::link::hostRow(n, row), 0);
                a.p->processBlock(a.b, a.m);
                a.run(4); pump(20); a.run(4);
                bool there = false; int more = 0;
                for (auto &p : swtd::link::readPatterns(link()))
                    if (p.n == n) for (auto &r : p.rows) { if (r.note == note) there = !r.steps.empty() && r.steps[0] > 0; else for (int v : r.steps) more += v > 0; }
                if (!there) lost.add(juce::String(n + 1));
                if (more > 0) rest.add(juce::String(n + 1));
            }
            say(lost.isEmpty(), "link", "a host's steps arrive in every free pattern (" + juce::String(freeOnes) + " free, " + juce::String((int)taken.size()) + " taken)" + some(lost));
            say(rest.isEmpty(), "link", "... and nothing else is in it" + some(rest));
            say(freeOnes > 0, "link", "there is a free pattern for a host");
        }
    }
    {   /* the window */
        auto area = juce::Rectangle<int>(0, 0, 1920, 1080);
        if (auto *s = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) area = s->userArea;
        Plugin a;
        auto *e = &a.open();
        const int w = e->getWidth(), h = e->getHeight(), w2 = (int)(w * 0.8), h2 = (int)std::lround(h * 0.8);
        say(w <= area.getWidth() * 0.8 && h <= area.getHeight() * 0.75, "window", "first window " + juce::String(w) + " x " + juce::String(h) + " on " + juce::String(area.getWidth()) + " x " + juce::String(area.getHeight()));
        e->setSize(w2, h2);
        pump(300);
        const int got = e->getWidth();
        e = &a.open();
        say(std::abs(e->getWidth() - got) <= 2 && got < w, "window", "the size is kept after closing: " + juce::String(got) + " / " + juce::String(e->getWidth()));
        a.close();
        Plugin c;
        e = &c.open();
        say(std::abs(e->getWidth() - got) <= 2, "window", "... and for a new instance: " + juce::String(e->getWidth()));
        e->setSize(w, h);
        pump(300);
    }
    {   /* the click areas */
        Plugin a;
        juce::StringArray o;
        int pairs = 0;
        auto &e = a.open();
        pump(200);
        edges(e, o, pairs);
        say(o.isEmpty(), "edge", "steps, pads and keys: no click area on the neighbour's (" + juce::String(pairs) + " pairs touch)" + some(o, 8));
    }
    /* every knob: found by trying */
    std::vector<Spot> spots;
    {
        std::vector<Path> all;
        { Plugin a; collect(a.open(), {}, all); }
        std::set<std::pair<juce::String, int>> seen;
        std::unique_ptr<Plugin> a;
        std::unique_ptr<Watch> w;
        int used = 0;
        auto renew = [&] {
            if (a != nullptr) for (auto *q : a->p->getParameters()) q->removeListener(w.get());
            a = std::make_unique<Plugin>();
            w = std::make_unique<Watch>();
            for (auto *q : a->p->getParameters()) { if (!q->isDiscrete() && !q->isBoolean()) q->setValueNotifyingHost(0.45f); q->addListener(w.get()); }
            a->open();
            pump(60);
            used = 0;
        };
        for (const auto &path : all) {
            if (a == nullptr || used > 400) renew();
            auto *c = find(*a->ed, path);
            if (c == nullptr) continue;
            const int cw = c->getWidth(), ch = c->getHeight();
            const bool big = cw > 160 && ch > 100;
            if (big && used > 0) { renew(); c = find(*a->ed, path); if (c == nullptr) continue; }
            const int step = big ? 18 : 0;
            juce::Component::SafePointer<juce::Component> sp(c);
            const auto type = typeName(*c).fromLastOccurrenceOf("::", false, false);
            for (int y = step ? step / 2 : ch / 2; y < ch; y += step ? step : ch)
                for (int x = step ? step / 2 : cw / 2; x < cw; x += step ? step : cw) {
                    if (sp == nullptr) { renew(); sp = find(*a->ed, path); if (sp == nullptr) break; }
                    if (!sp->hitTest(x, y)) continue;
                    w->n.clear();
                    drag(*sp, { (float)x, (float)y }, juce::ModifierKeys::leftButtonModifier);
                    ++used;
                    if (used % 16 == 0) pump(1);
                    int hit = -1, moved = 0;
                    for (auto &q : w->n) if (q.second.values.size() >= 3) { ++moved; if (hit < 0) hit = q.first; }
                    if (moved != 1) continue;   /* (a morph pad or a preset: not one knob) */
                    if (seen.insert({ juce::String(std::to_string(std::hash<std::string>{}([&] { std::string s; for (int i : path) s += std::to_string(i) + "."; return s; }()))), hit }).second)
                        spots.push_back({ path, { (float)x, (float)y }, hit, type });
                    a->p->getParameters()[hit]->setValueNotifyingHost(0.45f);
                }
        }
        if (a != nullptr) for (auto *q : a->p->getParameters()) q->removeListener(w.get());
    }
    {
        std::map<juce::String, int> per;
        for (auto &s : spots) ++per[s.where];
        juce::StringArray l;
        for (auto &x : per) l.add(x.first + " " + juce::String(x.second));
        std::printf("      knobs found: %d (%s)\n", (int)spots.size(), l.joinIntoString(", ").toRawUTF8());
        say(spots.size() >= 3, "found", "knobs answer to the mouse");
    }
    {   /* ... and tried again on an untouched plugin: in rounds, each parameter once a round */
        juce::StringArray gest, right, menu;
        std::vector<bool> done(spots.size(), false);
        int tried = 0;
        for (size_t left = spots.size(); left > 0;) {
            Plugin a;
            Watch w;
            auto &ed = a.open();
            const auto &ps = a.p->getParameters();
            for (auto *q : ps) { if (!q->isDiscrete() && !q->isBoolean()) q->setValueNotifyingHost(0.45f); q->addListener(&w); }
            pump(400);
            std::set<int> round;
            std::vector<size_t> now;
            for (size_t i = 0; i < spots.size(); ++i) if (!done[i] && round.insert(spots[i].param).second) now.push_back(i);
            w.n.clear();
            /* right clicks first, on knobs nobody has moved yet (a point in an envelope drawing wanders off when dragged) */
            std::map<size_t, std::set<const juce::AudioProcessorParameter *>> menuOf, moved;
            std::set<size_t> rightMoved;
            for (size_t i : now)
                if (auto *c = find(ed, spots[i].path)) {
                    w.n.clear();
                    a.host.asked.clear();
                    drag(*c, spots[i].at, juce::ModifierKeys::rightButtonModifier);
                    if (w.n[spots[i].param].values.size() > 0) rightMoved.insert(i);
                    for (const auto *q : a.host.asked) menuOf[i].insert(q);
                }
            pump(600);
            w.n.clear();
            std::map<size_t, int> began;   /* (another spot may reach the same parameter by another way: each drag's own count) */
            std::set<size_t> there;        /* (a knob on another page is not there on a plugin just opened) */
            for (size_t i : now)
                if (auto *c = find(ed, spots[i].path)) {
                    const int b0 = w.n[spots[i].param].begun;
                    const auto v0 = w.n[spots[i].param].values.size();
                    std::map<int, size_t> had;
                    for (auto &[k, x] : w.n) had[k] = x.values.size();
                    drag(*c, spots[i].at, juce::ModifierKeys::leftButtonModifier);
                    for (auto &[k, x] : w.n) if (x.values.size() > had[k]) moved[i].insert(ps[k]);
                    began[i] = w.n[spots[i].param].begun - b0;
                    if (w.n[spots[i].param].values.size() >= v0 + 2) there.insert(i);
                    a.host.asked.clear();   /* (and once more after the drag: a knob or a point that only came here with it) */
                    { Watch::N &x = w.n[spots[i].param]; const Watch::N keep = x; drag(*c, spots[i].at, juce::ModifierKeys::rightButtonModifier); x = keep; }
                    for (const auto *q : a.host.asked) menuOf[i].insert(q);
                }
            pump(600);
            for (size_t i : now) {
                const auto &q = w.n[spots[i].param];
                const auto id = spots[i].where + " " + nameOf(ps[spots[i].param]);
                if (there.count(i) > 0 && (began[i] != 1 || q.begun != q.ended)) gest.add(id + " " + juce::String(began[i]) + " (" + juce::String(q.begun) + " begun, " + juce::String(q.ended) + " ended)");
            }
            for (size_t i : now) {
                if (there.count(i) > 0) {   /* (the menu of any parameter that this knob moves: linked ones move together) */
                    ++tried;
                    const auto *q = ps[spots[i].param];
                    const auto id = spots[i].where + " " + nameOf(q);
                    bool asked = false;
                    for (auto *m : moved[i]) asked = asked || menuOf[i].count(m) > 0;
                    if (rightMoved.count(i) > 0) right.add(id);
                    if (!asked && !noMenu.contains(nameOf(q)) && !noMenu.contains(spots[i].where)) menu.add(id);
                }
                done[i] = true;
                --left;
            }
            for (auto *q : ps) q->removeListener(&w);
        }
        std::printf("      knobs tried again on an untouched plugin: %d\n", tried);
        say(gest.isEmpty(), "gesture", "a drag is one gesture" + some(gest));
        say(right.isEmpty(), "right", "a right click moves nothing" + some(right));
        say(menu.isEmpty(), "menu", "a right click asks for the host's menu" + some(menu));
    }
    std::printf("standard: %s\n", bad ? "FAILED" : "passed");
    return bad ? 1 : 0;
}
