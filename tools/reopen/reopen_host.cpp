/* A small VST3 host that does what a DAW such as Ableton Live does with a project: load, play, save, close, open again,
 * in several orders (state before the audio is set up, while it runs, with the window ...). Its program file is named
 * "Ableton Live 12", so JUCE takes its Ableton paths. Runs on built plugins: reopen_host A.vst3 [B.vst3 ...] */
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivsthostapplication.h"
#include "pluginterfaces/vst/ivstmessage.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "pluginterfaces/vst/ivstunits.h"
#include "pluginterfaces/vst/ivstnoteexpression.h"
#if defined(_WIN32)
 #define NOMINMAX
 #include <windows.h>
 #include <objbase.h>
#elif defined(__APPLE__)
 #import <Cocoa/Cocoa.h>
 #include <unistd.h>
#else
 #include <X11/Xlib.h>
 #include <dlfcn.h>
 #include <poll.h>
 #include <unistd.h>
#endif
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <thread>
#include <vector>
using namespace Steinberg; using namespace Steinberg::Vst;
#define IIDDEF(X) DEF_CLASS_IID(X)
namespace Steinberg { IIDDEF(FUnknown) IIDDEF(IPluginBase) IIDDEF(IPluginFactory) IIDDEF(IPluginFactory2) IIDDEF(IPluginFactory3) IIDDEF(IBStream) IIDDEF(IPlugView) IIDDEF(IPlugFrame)
#ifdef __linux__
namespace Linux { IIDDEF(IEventHandler) IIDDEF(ITimerHandler) IIDDEF(IRunLoop) }
#endif
namespace Vst { IIDDEF(IComponent) IIDDEF(IAudioProcessor) IIDDEF(IEditController) IIDDEF(IComponentHandler) IIDDEF(IConnectionPoint) IIDDEF(IHostApplication) IIDDEF(IUnitInfo) IIDDEF(IMidiMapping) IIDDEF(IParameterChanges) IIDDEF(IParamValueQueue) IIDDEF(IEventList) IIDDEF(INoteExpressionController) } }
static long restarts = 0, edits = 0; static int lastFlags = 0;
#ifdef __linux__
 #define RUNLOOP if (FUnknownPrivate::iidEqual(i, Linux::IRunLoop::iid)) { *o = &loop; return kResultOk; }
#else
 #define RUNLOOP
#endif
#define NOREF uint32 PLUGIN_API addRef() override { return 1000; } uint32 PLUGIN_API release() override { return 1000; }
#ifdef __linux__
struct Loop : Linux::IRunLoop {
    struct T { Linux::ITimerHandler *h; uint64 ms; std::chrono::steady_clock::time_point next; };
    std::vector<std::pair<Linux::IEventHandler*, int>> fds; std::vector<T> ts;
    NOREF
    tresult PLUGIN_API queryInterface(const TUID i, void **o) override { QUERY_INTERFACE(i, o, Linux::IRunLoop::iid, Linux::IRunLoop) *o = nullptr; return kNoInterface; }
    tresult PLUGIN_API registerEventHandler(Linux::IEventHandler *h, Linux::FileDescriptor fd) override { fds.push_back({h, fd}); return kResultOk; }
    tresult PLUGIN_API unregisterEventHandler(Linux::IEventHandler *h) override { std::erase_if(fds, [&](auto &x) { return x.first == h; }); return kResultOk; }
    tresult PLUGIN_API registerTimer(Linux::ITimerHandler *h, Linux::TimerInterval ms) override { ts.push_back({h, ms, std::chrono::steady_clock::now()}); return kResultOk; }
    tresult PLUGIN_API unregisterTimer(Linux::ITimerHandler *h) override { std::erase_if(ts, [&](auto &x) { return x.h == h; }); return kResultOk; }
    void run(int ms) {
        auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
        while (std::chrono::steady_clock::now() < end) {
            auto c = fds; std::vector<pollfd> p; for (auto &f : c) p.push_back({f.second, POLLIN, 0});
            poll(p.data(), p.size(), 2);
            for (size_t i = 0; i < p.size(); i++) if (p[i].revents) c[i].first->onFDIsSet(c[i].second);
            auto t = ts; for (auto &x : t) x.h->onTimer();
        }
    }
} loop;
#elif defined(_WIN32)
struct Loop { void run(int ms) { auto end = GetTickCount64() + (ULONGLONG)ms; MSG m; do { while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } Sleep(2); } while (GetTickCount64() < end); } } loop;
#else
struct Loop { void run(int ms) { @autoreleasepool { NSDate *end = [NSDate dateWithTimeIntervalSinceNow: ms / 1000.0]; do { NSEvent *e = [NSApp nextEventMatchingMask: NSEventMaskAny untilDate: [NSDate dateWithTimeIntervalSinceNow: 0.002] inMode: NSDefaultRunLoopMode dequeue: YES]; if (e) [NSApp sendEvent: e]; } while ([end timeIntervalSinceNow] > 0); } } } loop;
#endif
struct App : IHostApplication {
    NOREF
    tresult PLUGIN_API queryInterface(const TUID i, void **o) override {
        QUERY_INTERFACE(i, o, FUnknown::iid, IHostApplication) QUERY_INTERFACE(i, o, IHostApplication::iid, IHostApplication)
        RUNLOOP *o = nullptr; return kNoInterface; }
    tresult PLUGIN_API getName(String128 n) override { const char *s = "Live"; int i = 0; for (; s[i]; i++) n[i] = s[i]; n[i] = 0; return kResultOk; }
    tresult PLUGIN_API createInstance(TUID, TUID, void **o) override { *o = nullptr; return kNotImplemented; }
} app;
struct Handler : IComponentHandler {
    std::vector<std::pair<ParamID, double>> *out = nullptr; IEditController *c = nullptr;
    NOREF
    tresult PLUGIN_API queryInterface(const TUID i, void **o) override { QUERY_INTERFACE(i, o, FUnknown::iid, IComponentHandler) QUERY_INTERFACE(i, o, IComponentHandler::iid, IComponentHandler) *o = nullptr; return kNoInterface; }
    tresult PLUGIN_API beginEdit(ParamID) override { return kResultOk; }
    tresult PLUGIN_API performEdit(ParamID, ParamValue) override { edits++; return kResultOk; }
    tresult PLUGIN_API endEdit(ParamID) override { return kResultOk; }
    tresult PLUGIN_API restartComponent(int32 f) override { restarts++; lastFlags |= f; if (c) { int n = c->getParameterCount(); for (int i = 0; i < n; i++) { ParameterInfo pi; c->getParameterInfo(i, pi); c->getParamNormalized(pi.id); } } return kResultOk; }
};
struct Mem : IBStream {
    std::vector<char> d; int64 p = 0;
    NOREF
    tresult PLUGIN_API queryInterface(const TUID i, void **o) override { QUERY_INTERFACE(i, o, FUnknown::iid, IBStream) QUERY_INTERFACE(i, o, IBStream::iid, IBStream) *o = nullptr; return kNoInterface; }
    tresult PLUGIN_API read(void *b, int32 n, int32 *r) override { int64 k = std::min<int64>(n, (int64)d.size() - p); if (k < 0) k = 0; memcpy(b, d.data() + p, k); p += k; if (r) *r = (int32)k; return kResultOk; }
    tresult PLUGIN_API write(void *b, int32 n, int32 *r) override { if ((int64)d.size() < p + n) d.resize(p + n); memcpy(d.data() + p, b, n); p += n; if (r) *r = n; return kResultOk; }
    tresult PLUGIN_API seek(int64 o, int32 m, int64 *r) override { p = m == kIBSeekSet ? o : m == kIBSeekCur ? p + o : (int64)d.size() + o; if (r) *r = p; return kResultOk; }
    tresult PLUGIN_API tell(int64 *r) override { *r = p; return kResultOk; }
};
struct Q : IParamValueQueue { ParamID id; double v; NOREF
    tresult PLUGIN_API queryInterface(const TUID, void **o) override { *o = nullptr; return kNoInterface; }
    ParamID PLUGIN_API getParameterId() override { return id; } int32 PLUGIN_API getPointCount() override { return 1; }
    tresult PLUGIN_API getPoint(int32, int32 &o, ParamValue &x) override { o = 0; x = v; return kResultOk; } tresult PLUGIN_API addPoint(int32, ParamValue, int32 &) override { return kResultOk; } };
struct Changes : IParameterChanges { std::vector<Q> q; NOREF
    tresult PLUGIN_API queryInterface(const TUID, void **o) override { *o = nullptr; return kNoInterface; }
    int32 PLUGIN_API getParameterCount() override { return (int32)q.size(); } IParamValueQueue *PLUGIN_API getParameterData(int32 i) override { return &q[i]; }
    IParamValueQueue *PLUGIN_API addParameterData(const ParamID &id, int32 &i) override { Q x; x.id = id; q.reserve(20000); q.push_back(x); i = (int32)q.size() - 1; return &q.back(); } };
struct Events : IEventList { std::vector<Event> e; NOREF
    tresult PLUGIN_API queryInterface(const TUID, void **o) override { *o = nullptr; return kNoInterface; }
    int32 PLUGIN_API getEventCount() override { return (int32)e.size(); } tresult PLUGIN_API getEvent(int32 i, Event &x) override { x = e[i]; return kResultOk; } tresult PLUGIN_API addEvent(Event &x) override { e.push_back(x); return kResultOk; } };
struct Plug {
    IComponent *comp = nullptr; IEditController *ctl = nullptr; IAudioProcessor *ap = nullptr; Handler h; double sr = 0; int bs = 0; int ins = 0, outs = 0; std::vector<int> inCh, outCh;
    int64 pos = 0; ParamID prog = kNoParamId; double progV = 0;
    bool open(IPluginFactory *f) {
        PClassInfo ci; bool ok = false;
        for (int i = 0; i < f->countClasses(); i++) { f->getClassInfo(i, &ci); if (!strcmp(ci.category, kVstAudioEffectClass)) { ok = f->createInstance(ci.cid, IComponent::iid, (void **)&comp) == kResultOk; break; } }
        if (!ok) return false;
        comp->initialize(&app);
        if (comp->queryInterface(IEditController::iid, (void **)&ctl) != kResultOk) { TUID cid; comp->getControllerClassId(cid); f->createInstance(cid, IEditController::iid, (void **)&ctl); ctl->initialize(&app);
            IConnectionPoint *a = nullptr, *b = nullptr; comp->queryInterface(IConnectionPoint::iid, (void **)&a); ctl->queryInterface(IConnectionPoint::iid, (void **)&b); if (a && b) { a->connect(b); b->connect(a); } if (a) a->release(); if (b) b->release(); }
        h.c = ctl; ctl->setComponentHandler(&h);
        comp->queryInterface(IAudioProcessor::iid, (void **)&ap);
        ins = comp->getBusCount(kAudio, kInput); outs = comp->getBusCount(kAudio, kOutput);
        for (int i = 0; i < ins; i++) { BusInfo b; comp->getBusInfo(kAudio, kInput, i, b); inCh.push_back(b.channelCount); }
        for (int i = 0; i < outs; i++) { BusInfo b; comp->getBusInfo(kAudio, kOutput, i, b); outCh.push_back(b.channelCount); }
        return true; }
    // everything Live asks about the parameters and programs of a device
    void ask() {
        int n = ctl->getParameterCount(); std::map<ParamID, int> seen; int dup = 0; String128 s;
        for (int i = 0; i < n; i++) { ParameterInfo pi{}; ctl->getParameterInfo(i, pi); if (seen[pi.id]++) dup++;
            if (pi.flags & ParameterInfo::kIsProgramChange) { prog = pi.id; }
            double v = ctl->getParamNormalized(pi.id); if (!(v >= 0 && v <= 1)) printf("  param %d (%u) value %g\n", i, pi.id, v);
            if (!(pi.defaultNormalizedValue >= 0 && pi.defaultNormalizedValue <= 1)) printf("  param %d default %g\n", i, pi.defaultNormalizedValue);
            if (pi.flags & ParameterInfo::kIsHidden) continue;
            for (double x : {0.0, 0.5, 1.0, v}) ctl->getParamStringByValue(pi.id, x, s); }
        if (dup) printf("  %d parameters share an id\n", dup);
        IUnitInfo *u = nullptr; if (ctl->queryInterface(IUnitInfo::iid, (void **)&u) == kResultOk && u) { int k = u->getProgramListCount(); for (int i = 0; i < k; i++) { ProgramListInfo pl{}; if (u->getProgramListInfo(i, pl) == kResultOk) for (int j = 0; j < pl.programCount; j++) u->getProgramName(pl.id, j, s); } int un = u->getUnitCount(); for (int i = 0; i < un; i++) { UnitInfo ui{}; u->getUnitInfo(i, ui); } u->release(); }
        IMidiMapping *m = nullptr; if (ctl->queryInterface(IMidiMapping::iid, (void **)&m) == kResultOk && m) { ParamID id; for (int c = 0; c < 16; c++) for (int k = 0; k < kCountCtrlNumber; k++) m->getMidiControllerAssignment(0, c, k, id); m->release(); } }
    void setup(double r, int b) { sr = r; bs = b; ProcessSetup ps{kRealtime, kSample32, b, r}; std::vector<SpeakerArrangement> ia, oa; for (int i = 0; i < ins; i++) { SpeakerArrangement x; ap->getBusArrangement(kInput, i, x); ia.push_back(x); } for (int i = 0; i < outs; i++) { SpeakerArrangement x; ap->getBusArrangement(kOutput, i, x); oa.push_back(x); }
        ap->setBusArrangements(ia.data(), ins, oa.data(), outs); ap->setupProcessing(ps); comp->activateBus(kAudio, kOutput, 0, true); if (comp->getBusCount(kEvent, kInput)) comp->activateBus(kEvent, kInput, 0, true); }
    void active(bool on) { if (!on) ap->setProcessing(false); comp->setActive(on); if (on) { ap->getLatencySamples(); ap->getTailSamples(); ap->setProcessing(true); } }
    double process(int n, Changes *ch = nullptr, int note = -1, bool on = true, bool play = true, bool nullOut = false) {
        ProcessData d; d.processMode = kRealtime; d.symbolicSampleSize = kSample32; d.numSamples = n; d.numInputs = ins; d.numOutputs = outs;
        std::vector<std::vector<float>> mem; std::vector<std::vector<float *>> ptr; std::vector<AudioBusBuffers> ib(ins), ob(outs); mem.reserve(400); ptr.reserve(100);
        auto fill = [&](std::vector<AudioBusBuffers> &v, std::vector<int> &c, bool nul) { for (size_t i = 0; i < v.size(); i++) { ptr.emplace_back(); for (int k = 0; k < c[i]; k++) { if (nul && i > 0) ptr.back().push_back(nullptr); else { mem.emplace_back(std::max(1, n), 0.0f); ptr.back().push_back(mem.back().data()); } } v[i].numChannels = c[i]; v[i].channelBuffers32 = ptr.back().data(); } };
        fill(ib, inCh, false); fill(ob, outCh, nullOut); d.inputs = ins ? ib.data() : nullptr; d.outputs = outs ? ob.data() : nullptr;
        Changes none; Changes outc; d.inputParameterChanges = ch ? ch : &none; d.outputParameterChanges = &outc; Events ev; if (note >= 0) { Event e{}; e.type = on ? Event::kNoteOnEvent : Event::kNoteOffEvent; if (on) { e.noteOn.pitch = note; e.noteOn.velocity = 0.8f; e.noteOn.noteId = -1; } else { e.noteOff.pitch = note; e.noteOff.noteId = -1; } ev.e.push_back(e); } d.inputEvents = &ev; Events oe; d.outputEvents = &oe;
        ProcessContext pc{}; pc.state = ProcessContext::kTempoValid | ProcessContext::kTimeSigValid | ProcessContext::kProjectTimeMusicValid | (play ? ProcessContext::kPlaying : 0); pc.sampleRate = sr; pc.tempo = 120; pc.timeSigNumerator = pc.timeSigDenominator = 4; pc.projectTimeSamples = pos; pc.projectTimeMusic = pos / sr * 2; d.processContext = &pc; pos += play ? n : 0;
        ap->process(d); double pk = 0; for (auto &m : mem) for (float x : m) { if (!std::isfinite(x)) { printf("  NaN/inf in the output\n"); return 1e9; } pk = std::max(pk, (double)std::fabs(x)); } return pk; }
    void close() { if (ap) ap->release(); ctl->setComponentHandler(nullptr); IConnectionPoint *a = nullptr, *b = nullptr; comp->queryInterface(IConnectionPoint::iid, (void **)&a); ctl->queryInterface(IConnectionPoint::iid, (void **)&b); if (a && b) { a->disconnect(b); b->disconnect(a); } if (a) a->release(); if (b) b->release(); ctl->terminate(); ctl->release(); comp->terminate(); comp->release(); comp = nullptr; ctl = nullptr; ap = nullptr; }
};
#ifdef __linux__
struct Frame : IPlugFrame { Display *d; Window w; NOREF
    tresult PLUGIN_API queryInterface(const TUID i, void **o) override { QUERY_INTERFACE(i, o, FUnknown::iid, IPlugFrame) QUERY_INTERFACE(i, o, IPlugFrame::iid, IPlugFrame) RUNLOOP *o = nullptr; return kNoInterface; }
    tresult PLUGIN_API resizeView(IPlugView *v, ViewRect *r) override { XResizeWindow(d, w, r->getWidth(), r->getHeight()); XFlush(d); return v->onSize(r); } };
static Display *dpy;
struct Win { IPlugView *v = nullptr; Frame f; bool open(Plug &p) { v = p.ctl->createView("editor"); if (!v) return false; ViewRect r; v->getSize(&r); f.d = dpy; f.w = XCreateSimpleWindow(dpy, DefaultRootWindow(dpy), 0, 0, std::max(1, r.getWidth()), std::max(1, r.getHeight()), 0, 0, 0); XMapWindow(dpy, f.w); XSync(dpy, False); v->setFrame(&f); v->attached((void *)f.w, kPlatformTypeX11EmbedWindowID); return true; }
    void close() { v->setFrame(nullptr); v->removed(); v->release(); v = nullptr; XDestroyWindow(dpy, f.w); XSync(dpy, False); } };
#else
#ifdef _WIN32
struct Frame : IPlugFrame { HWND w = nullptr; NOREF
    tresult PLUGIN_API queryInterface(const TUID i, void **o) override { QUERY_INTERFACE(i, o, FUnknown::iid, IPlugFrame) QUERY_INTERFACE(i, o, IPlugFrame::iid, IPlugFrame) *o = nullptr; return kNoInterface; }
    tresult PLUGIN_API resizeView(IPlugView *v, ViewRect *r) override { SetWindowPos(w, nullptr, 0, 0, r->getWidth(), r->getHeight(), SWP_NOMOVE | SWP_NOZORDER); return v->onSize(r); } };
struct Win { IPlugView *v = nullptr; Frame f; bool open(Plug &p) { v = p.ctl->createView("editor"); if (!v) return false; ViewRect r; v->getSize(&r);
        static bool reg = false; if (!reg) { WNDCLASSW c{}; c.lpfnWndProc = DefWindowProcW; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"reopen"; RegisterClassW(&c); reg = true; }
        f.w = CreateWindowExW(0, L"reopen", L"reopen", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VISIBLE, 0, 0, std::max(1, r.getWidth()), std::max(1, r.getHeight()), nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        v->setFrame(&f); return v->attached((void *)f.w, kPlatformTypeHWND) == kResultOk; }
    void close() { v->setFrame(nullptr); v->removed(); v->release(); v = nullptr; DestroyWindow(f.w); loop.run(10); } };
#else
struct Frame : IPlugFrame { NSWindow *w = nil; NOREF
    tresult PLUGIN_API queryInterface(const TUID i, void **o) override { QUERY_INTERFACE(i, o, FUnknown::iid, IPlugFrame) QUERY_INTERFACE(i, o, IPlugFrame::iid, IPlugFrame) *o = nullptr; return kNoInterface; }
    tresult PLUGIN_API resizeView(IPlugView *v, ViewRect *r) override { [w setContentSize: NSMakeSize(r->getWidth(), r->getHeight())]; return v->onSize(r); } };
struct Win { IPlugView *v = nullptr; Frame f; bool open(Plug &p) { v = p.ctl->createView("editor"); if (!v) return false; ViewRect r; v->getSize(&r);
        f.w = [[NSWindow alloc] initWithContentRect: NSMakeRect(50, 50, std::max(1, (int)r.getWidth()), std::max(1, (int)r.getHeight())) styleMask: NSWindowStyleMaskTitled backing: NSBackingStoreBuffered defer: NO]; [f.w setReleasedWhenClosed: NO]; [f.w makeKeyAndOrderFront: nil];
        v->setFrame(&f); return v->attached((void *)[f.w contentView], kPlatformTypeNSView) == kResultOk; }
    void close() { v->setFrame(nullptr); v->removed(); v->release(); v = nullptr; [f.w close]; [f.w release]; f.w = nil; loop.run(10); } };
#endif
#endif
static void step(const char *s) { printf("  - %s\n", s); fflush(stdout); }
#ifdef _WIN32
static LONG WINAPI crashed(EXCEPTION_POINTERS *e) {   /* where: module + offset, the return addresses on the stack too */
    auto show = [](void *q) { HMODULE m = nullptr; char n[MAX_PATH] = "?"; if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)q, &m)) GetModuleFileNameA(m, n, MAX_PATH); printf("    %s + 0x%llx\n", n, (unsigned long long)((char *)q - (char *)m)); };
    printf("CRASH code %lx\n", e->ExceptionRecord->ExceptionCode); show(e->ExceptionRecord->ExceptionAddress); void *st[40]; int n = CaptureStackBackTrace(0, 40, st, nullptr); for (int i = 0; i < n; i++) show(st[i]); fflush(stdout); _exit(9); return 0; }
#endif
static IPluginFactory *loadPlugin(const char *path) {
#ifdef _WIN32
    HMODULE h = LoadLibraryA(path); if (!h) { printf("cannot load %s: %lu\n", path, GetLastError()); return nullptr; } if (auto f = (bool(PLUGIN_API *)())GetProcAddress(h, "InitDll")) f(); return ((IPluginFactory * (PLUGIN_API *)()) GetProcAddress(h, "GetPluginFactory"))();
#elif defined(__APPLE__)
    CFURLRef u = CFURLCreateFromFileSystemRepresentation(nullptr, (const UInt8 *)path, strlen(path), true); CFBundleRef b = CFBundleCreate(nullptr, u); if (!b || !CFBundleLoadExecutable(b)) { printf("cannot load %s\n", path); return nullptr; } ((bool (*)(CFBundleRef))CFBundleGetFunctionPointerForName(b, CFSTR("bundleEntry")))(b); return ((IPluginFactory * (*)()) CFBundleGetFunctionPointerForName(b, CFSTR("GetPluginFactory")))();
#else
    void *h = dlopen(path, RTLD_NOW | RTLD_LOCAL); if (!h) { printf("%s\n", dlerror()); return nullptr; } ((bool (*)(void *))dlsym(h, "ModuleEntry"))(h); return ((IPluginFactory * (*)()) dlsym(h, "GetPluginFactory"))();
#endif
}
int main(int c, char **a) {
    setvbuf(stdout, nullptr, _IONBF, 0);
#if defined(_WIN32)
    OleInitialize(nullptr); SetUnhandledExceptionFilter(crashed);
#elif defined(__APPLE__)
    [NSApplication sharedApplication]; [NSApp setActivationPolicy: NSApplicationActivationPolicyRegular]; [NSApp finishLaunching];
#else
    dpy = XOpenDisplay(nullptr); XSetErrorHandler([](Display *, XErrorEvent *) { return 0; });
#endif
    bool ui = getenv("NOUI") == nullptr;
    std::vector<IPluginFactory *> fs; std::vector<std::string> names;
    for (int i = 1; i < c; i++) { auto *f = loadPlugin(a[i]); if (!f) return 2; fs.push_back(f); names.push_back(a[i]); }
    struct Saved { Mem comp, ctl; std::vector<std::pair<ParamID, double>> par; ParamID prog; double progV; }; std::vector<Saved> sv(fs.size());
    for (size_t i = 0; i < fs.size(); i++) {
        printf("%s\n", names[i].c_str()); step("first project: load, window, play, record, save");
        Plug p; if (!p.open(fs[i])) return 3; p.ask(); p.setup(44100, 512); p.active(true); loop.run(100); for (int k = 0; k < 20; k++) p.process(512, nullptr, -1, true, false);
        Win w; if (ui) { w.open(p); loop.run(600); }
        double pk = 0; for (int k = 0; k < 100; k++) { pk = std::max(pk, p.process(512, nullptr, k % 20 == 0 ? 36 + k % 24 : k % 20 == 10 ? 26 + k % 24 : -1, k % 20 == 0)); if (k % 10 == 0) loop.run(5); }
        printf("  peak %.3f, %d params, buses in %d out %d\n", pk, p.ctl->getParameterCount(), p.ins, p.outs);
        p.comp->getState(&sv[i].comp); p.ctl->getState(&sv[i].ctl); int n = p.ctl->getParameterCount(); for (int k = 0; k < n; k++) { ParameterInfo pi{}; p.ctl->getParameterInfo(k, pi); if (!(pi.flags & ParameterInfo::kIsHidden)) sv[i].par.push_back({pi.id, p.ctl->getParamNormalized(pi.id)}); } sv[i].prog = p.prog; sv[i].progV = p.prog != kNoParamId ? p.ctl->getParamNormalized(p.prog) : 0;
        if (ui) { w.close(); loop.run(50); } p.active(false); p.close(); loop.run(50); }
    auto load = [&](Plug &p, Saved &s) { s.comp.p = 0; p.comp->setState(&s.comp); s.comp.p = 0; p.ctl->setComponentState(&s.comp); s.ctl.p = 0; if (!s.ctl.d.empty()) p.ctl->setState(&s.ctl); };
    for (size_t i = 0; i < fs.size(); i++) { auto &s = sv[i]; printf("%s\n", names[i].c_str()); const int R = getenv("ROUNDS") ? atoi(getenv("ROUNDS")) : 2;
        for (int r = 0; r < R; r++) {
            step("open: state before the audio is set up"); { Plug p; p.open(fs[i]); load(p, s); p.ask(); p.setup(48000, 256); p.active(true); for (int k = 0; k < 50; k++) p.process(256, nullptr, k == 5 ? 48 : -1); loop.run(60); p.active(false); p.close(); loop.run(20); }
            step("open: state at once after creating, no questions, blocks of 0, 1 and odd sizes"); { Plug p; p.open(fs[i]); load(p, s); p.setup(44100, 512); p.active(true); for (int k : {0, 1, 17, 512, 0, 64, 3, 511}) p.process(k, nullptr, k == 17 ? 60 : -1); loop.run(30); p.active(false); p.close(); }
            step("open: state while the audio runs in its own thread"); { Plug p; p.open(fs[i]); p.setup(44100, 128); p.active(true); std::atomic<bool> stop{false}; std::thread t([&] { int k = 0; while (!stop) { p.process(128, nullptr, k % 40 == 0 ? 50 : -1); k++; std::this_thread::sleep_for(std::chrono::microseconds(300)); } }); for (int k = 0; k < 8; k++) { load(p, s); loop.run(20); } p.ask(); stop = true; t.join(); p.active(false); p.close(); }
            step("open: all parameters and the program sent into the first blocks"); { Plug p; p.open(fs[i]); load(p, s); p.setup(44100, 512); p.active(true); Changes ch; for (auto &q : s.par) { Q x; x.id = q.first; x.v = q.second; ch.q.push_back(x); } p.process(512, &ch); Changes pc; if (s.prog != kNoParamId) for (double v : {0.0, 1.0, s.progV, 0.001, 0.5}) { pc.q.clear(); Q x; x.id = s.prog; x.v = v; pc.q.push_back(x); p.process(512, &pc); } std::thread t([&] { p.process(512, &ch); if (s.prog != kNoParamId) p.process(512, &pc); }); t.join(); loop.run(150); for (auto &q : s.par) p.ctl->setParamNormalized(q.first, q.second); loop.run(50); p.active(false); p.close(); }
            step("open: only the main output has memory"); { Plug p; p.open(fs[i]); load(p, s); p.setup(44100, 512); p.active(true); for (int k = 0; k < 20; k++) p.process(512, nullptr, k == 2 ? 48 : -1, true, true, true); p.active(false); p.close(); }
            if (ui) { step("open: with its window, closed with the project"); { Plug p; p.open(fs[i]); load(p, s); Win w; w.open(p); p.setup(44100, 512); p.active(true); for (int k = 0; k < 20; k++) { p.process(512, nullptr, k == 2 ? 48 : -1); loop.run(15); } load(p, s); loop.run(100); p.active(false); w.close(); p.close(); loop.run(50); } }
#ifdef __linux__   /* (no DAW does this on Windows or the Mac) */
            step("open: made on another thread"); { Plug p; std::thread t([&] { p.open(fs[i]); load(p, s); }); while (true) { loop.run(30); if (t.joinable()) { t.join(); break; } } p.setup(44100, 512); p.active(true); p.process(512); loop.run(50); p.active(false); p.close(); loop.run(30); }
#endif
        } }
    step("a project with all of them, four of each"); { std::vector<Plug> v(fs.size() * 4); for (size_t k = 0; k < v.size(); k++) { v[k].open(fs[k % fs.size()]); load(v[k], sv[k % fs.size()]); v[k].setup(44100, 512); v[k].active(true); } for (int k = 0; k < 30; k++) for (auto &p : v) p.process(512, nullptr, k == 3 ? 48 : -1); loop.run(200); for (auto &p : v) { p.active(false); p.close(); } loop.run(50); }
    printf("restartComponent %ld (flags %x), performEdit %ld\nALL PASSED\n", restarts, lastFlags, edits); fflush(stdout); _exit(0);
}
