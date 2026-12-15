#!/usr/bin/env python3
"""Collective update 15.12.2026 for one plugin checkout (run from its folder):
   JUCE 8.0.15, the Mac load test (mac-load) in build.yml, the 0.0.0 guard in auto-release.yml,
   the app icon (res/icon.png in the panel's light colour, ICON_BIG), a CHANGES.md note.
   usage: sammel_1215.py <plugin-folder> [--colour #rrggbb]     prints what it changed"""
import re, sys, os, pathlib, subprocess
HERE = pathlib.Path(__file__).resolve().parent
p = pathlib.Path(sys.argv[1]); os.chdir(p)
done = []
cm = pathlib.Path("CMakeLists.txt"); c = cm.read_text()
# 1 JUCE
c2 = re.sub(r"(GIT_REPOSITORY\s+https://github.com/juce-framework/JUCE(?:\.git)?\s+GIT_TAG\s+)8\.0\.\d+", r"\g<1>8.0.15", c)
if c2 != c: done.append("JUCE 8.0.15"); c = c2
# 2 icon
m = re.search(r'juce_add_plugin\((\w+)', c); prod = re.search(r'PRODUCT_NAME\s+"([^"]+)"', c)
name = prod.group(1) if prod else p.name
if m and "ICON_BIG" not in c[m.start():m.start() + 4000]:
    colour = sys.argv[sys.argv.index("--colour") + 1] if "--colour" in sys.argv else None
    if colour is None:   # the table first: one colour per plugin
        for ln in (HERE / "icon/colours.txt").read_text().splitlines():
            if ln.split()[:1] == [p.resolve().name]:
                colour = ln.split()[1]
                if len(ln.split()) > 2: name = ln.split(maxsplit=2)[2]
    if colour is None:
        for cand in ("docs/panel.png", "docs/screenshot.png", "panel.png"):
            if os.path.exists(cand):
                colour = subprocess.check_output([sys.executable, str(HERE / "icon/make_icon.py"), "--colour", cand], text=True).strip(); break
    colour = colour or "#00f6ff"
    os.makedirs("res", exist_ok=True)
    subprocess.check_call([sys.executable, str(HERE / "icon/make_icon.py"), name, colour, "res/icon.png"])
    i = c.index("\n", m.end()) + 1
    c = c[:i] + '    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/res/icon.png"    # the app icon (tools/icon/make_icon.py in swtd-common)\n' + c[i:]
    done.append(f"icon {colour}")
cm.write_text(c)
# 3 mac-load
b = pathlib.Path(".github/workflows/build.yml")
if b.exists():
    y = b.read_text()
    art = re.search(r"o=([A-Za-z0-9_.-]+)-macOS", y)
    vst = re.search(r'\$a/VST3/([^"/]+)\.vst3', y)
    if "mac-load:" not in y and art and vst and "^  plan:" and re.search(r"^  plan:", y, re.M):
        code = re.search(r"PLUGIN_CODE\s+(\w{4})", c); manu = re.search(r"PLUGIN_MANUFACTURER_CODE\s+(\w{4})", c)
        synth = re.search(r"IS_SYNTH\s+TRUE", c); midi = re.search(r"IS_MIDI_EFFECT\s+TRUE", c)
        autype = "aumi" if midi else ("aumu" if synth else "aufx")
        au = f'            auval -v {autype} {code.group(1)} {manu.group(1)}\n' if code and manu else ""
        A, V = art.group(1), vst.group(1)
        job = f'''  # the Mac download as a player gets it, on an Apple Silicon Mac: VST3 loaded twice (pluginval), the AU (auval)
  mac-load:
    needs: [plan, build]
    if: ${{{{ needs.plan.outputs.mac == 'true' && !inputs.only_mac }}}}
    runs-on: macos-15
    timeout-minutes: 30
    steps:
      - uses: actions/download-artifact@v4
        with:
          name: {A}-macOS
      - name: load like a player
        shell: bash
        run: |
          set -e
          z=$(ls {A}-*macOS.zip | head -1); ditto -x -k "$z" .
          d={A}-macOS
          uname -m; lipo -info "$d/{V}.vst3/Contents/MacOS/{V}"
          codesign --verify --deep --strict "$d/{V}.vst3"
          curl -fsSL --retry 6 --retry-all-errors --retry-delay 10 -o pv.zip https://github.com/Tracktion/pluginval/releases/download/v1.0.4/pluginval_macOS.zip
          ditto -x -k pv.zip .
          pv=pluginval.app/Contents/MacOS/pluginval
          for start in 1 2; do echo "--- VST3, start $start"; $pv --strictness-level 5 --timeout-ms 300000 --validate "$d/{V}.vst3"; done
          if [ -d "$d/{V}.component" ]; then
            echo "--- AU"
            mkdir -p ~/Library/Audio/Plug-Ins/Components
            cp -R "$d/{V}.component" ~/Library/Audio/Plug-Ins/Components/
            killall -9 AudioComponentRegistrar 2>/dev/null || true
{au}          fi

'''
        if "  mac-fallback:" in y:
            k = y.index("  # a release whose Mac build") if "  # a release whose Mac build" in y else y.index("  mac-fallback:")
            y = y[:k] + job + y[k:]
        else:
            y = y.rstrip("\n") + "\n\n" + job
        b.write_text(y); done.append(f"mac-load ({autype})")
# 4 0.0.0 guard
a = pathlib.Path(".github/workflows/auto-release.yml")
if a.exists():
    t = a.read_text()
    anchor = '[ -n "$v" ] || { echo "VERSION is empty"; exit 1; }'
    if '"0.0.0"' not in t and anchor in t:
        ind = t[:t.index(anchor)].rsplit("\n", 1)[1]
        t = t.replace(anchor, anchor + "\n" + ind + "# (the placeholder of a new repo is never released)\n" + ind +
                      '[ "$v" = "0.0.0" ] && { echo "0.0.0 is the placeholder - no release"; exit 0; }', 1)
        a.write_text(t); done.append("0.0.0 guard")
print(", ".join(done) or "nothing")
