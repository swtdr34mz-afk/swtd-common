import re,sys,glob,os,shutil
HDR=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','SwtdMidiLearn.h')
NOTE='- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->\n'
def addinc(s):
    if '"SwtdMidiLearn.h"' in s: return s
    return re.sub(r'(#include "[^"]+"\n)', r'\1#include "SwtdMidiLearn.h"\n', s, count=1)
def run(r):
    log=[]
    if 'midiLearn' in open(f'{r}/src/PluginProcessor.cpp').read():
        print(r,'SKIP already wired'); return
    shutil.copy(HDR,f'{r}/src/SwtdMidiLearn.h')
    # processor header
    hf=f'{r}/src/PluginProcessor.h'; h=open(hf).read()
    m=re.search(r'class (\w+)\s*:\s*public juce::AudioProcessor([^\n{]*)\n\{\npublic:\n',h)
    assert m,'class'
    h=h[:m.start()]+f'class {m.group(1)} : public juce::AudioProcessor{m.group(2)}, public swtd::MidiLearnHost\n{{\npublic:\n    swtd::MidiLearn midiLearn;                   /* the plugin\'s own MIDI learn (saved with the project) */\n    swtd::MidiLearn &getMidiLearn() override {{ return midiLearn; }}\n'+h[m.end():]
    h=addinc(h); open(hf,'w').write(h)
    # processor cpp
    cf=f'{r}/src/PluginProcessor.cpp'; s=open(cf).read()
    mpe='mpeOn && m.getChannel() >= 2' if 'mpeOn' in s else 'false'
    m=re.search(r'^void \w+::handleMidi\(const juce::MidiMessage &m\)\n\{\n',s,re.M); assert m,'handleMidi'
    s=s[:m.end()]+f'    /* a learned CC comes first (the fixed CCs below skip it); an MPE note\'s own CCs stay the note\'s */\n    if (midiLearn.handle(m, *this, {mpe}))\n        return;\n'+s[m.end():]
    g=[x for x in ('    std::unique_ptr<juce::XmlElement> xml(state.createXml());','    if (auto xml = state.createXml())') if s.count(x)==1]
    assert g,'get'
    s=s.replace(g[0],'    midiLearn.save(state, *this);\n'+g[0])
    if 'apvts.replaceState(state);' in s:
        assert s.count('apvts.replaceState(state);')==1
        s=s.replace('apvts.replaceState(state);','midiLearn.load(state, *this);\n    apvts.replaceState(state);')
        # fix indentation of inserted line to match
        s=re.sub(r'\n(\s*)midiLearn\.load\(state, \*this\);\n    apvts\.replaceState\(state\);', lambda mm:f'\n{mm.group(1)}midiLearn.load(state, *this);\n{mm.group(1)}apvts.replaceState(state);', s)
    elif s.count('apvts.replaceState(juce::ValueTree::fromXml(copy));')==1:
        s=re.sub(r'(\n(\s*))apvts\.replaceState\(juce::ValueTree::fromXml\(copy\)\);', lambda mm:f'{mm.group(1)}auto mlState = juce::ValueTree::fromXml(copy);{mm.group(1)}midiLearn.load(mlState, *this);{mm.group(1)}apvts.replaceState(mlState);', s)
    else:
        old='apvts.replaceState(juce::ValueTree::fromXml(*xml));'; assert s.count(old)==1,'set'
        s=re.sub(r'(\n(\s*))apvts\.replaceState\(juce::ValueTree::fromXml\(\*xml\)\);', lambda mm:f'{mm.group(1)}auto mlState = juce::ValueTree::fromXml(*xml);{mm.group(1)}midiLearn.load(mlState, *this);{mm.group(1)}apvts.replaceState(mlState);', s)
    open(cf,'w').write(s)
    # editor side
    pat=re.compile(r'if \(auto \*ed = (\w+\.)?findParentComponentOfClass<juce::AudioProcessorEditor>\(\)\)\s*\n\s*if \(auto \*(\w+) = ed->getHostContext\(\)\)\s*\n\s*if \(auto (\w+) = \2->getContextMenuForParameter\((.+?)\)\)\s*\n\s*\3->showNativeMenu\(ed->getMouseXYRelative\(\)\);')
    hits=0
    for f in glob.glob(f'{r}/src/**/*.cpp',recursive=True):
        t=open(f).read()
        t2,k=pat.subn(lambda mm:f'swtd::MidiLearn::showMenuFor({mm.group(1)[:-1] if mm.group(1) else "*this"}, {mm.group(4)});   /* MIDI Learn / Forget MIDI, then the host\'s menu */',t)
        if k: open(f,'w').write(addinc(t2)); hits+=k; log.append(f'{os.path.relpath(f,r)}:{k}')
    assert hits,'editor'
    ch=f'{r}/CHANGES.md'; c=open(ch).read()
    assert '## Unreleased\n' in c
    c=c.replace('## Unreleased\n','## Unreleased\n'+NOTE,1); open(ch,'w').write(c)
    print(r,'ok',' '.join(log))
for r in sys.argv[1:]:
    try: run(r)
    except AssertionError as e: print(r,'FAIL',e)
