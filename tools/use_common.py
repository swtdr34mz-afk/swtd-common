#!/usr/bin/env python3
"""Switch a plugin repo from copies of the shared code to this repo as a git submodule (common/).

  tools/use_common.py <plugin-checkout> [<commit>]

- adds swtd-common as the submodule common/ (pinned to <commit>, default: origin/main)
- every copy of a shared file in the plugin becomes a one-line forward to common/ (so the plugin's CMake, its tests and
  its MPC build keep finding the file where they always did); a copy the MPC build copies by itself stays a copy
- every actions/checkout in the plugin's workflows that is not a sparse checkout gets `submodules: true`
Prints what it did. Run it again: nothing changes twice.
To take a newer swtd-common later: `git -C common fetch && git -C common checkout <commit>`, commit, PR on a
`common/...` branch.
"""
import os, re, subprocess, sys, pathlib

URL = "https://github.com/swtdr34mz-afk/swtd-common.git"
HERE = pathlib.Path(__file__).resolve().parent.parent
# the shared files: name -> path inside swtd-common
SHARED = {
    "SwtdHelp.h": "SwtdHelp.h", "SwtdFolder.h": "SwtdFolder.h", "SwtdPresets.h": "SwtdPresets.h",
    "SwtdMidiLearn.h": "SwtdMidiLearn.h", "SwtdGesture.h": "SwtdGesture.h", "SwtdWelcome.h": "SwtdWelcome.h", "SwtdLink.h": "SwtdLink.h",
    "SwtdGlass.h": "SwtdGlass.h", "swtd_vcm.h": "swtd_vcm.h", "swtd_delay.h": "swtd_delay.h", "swtd_hall.h": "swtd_hall.h",
    "SwtdRemote.cpp": "swtd-remote/SwtdRemote.cpp", "SwtdRemote.h": "swtd-remote/SwtdRemote.h",
    "SwtdRemotePage.inc": "swtd-remote/SwtdRemotePage.inc",
    "AnalogOut.h": "AnalogOut.h", "SwtdHw.h": "swtd-hw/SwtdHw.h", "SwtdHw.cpp": "swtd-hw/SwtdHw.cpp",
}
FWD = "/* shared code: the real file is swtd-common's (the submodule common/) */\n"


def run(*a, cwd):
    return subprocess.run(a, cwd=cwd, capture_output=True, text=True, check=True).stdout.strip()


def main():
    root = pathlib.Path(sys.argv[1]).resolve()
    out = []
    if not (root / "common" / ".git").exists() and not (root / "common" / "SwtdHelp.h").exists():
        commit = sys.argv[2] if len(sys.argv) > 2 else run("git", "rev-parse", "origin/main", cwd=HERE)
        run("git", "submodule", "add", "-q", URL, "common", cwd=root)
        run("git", "-C", "common", "checkout", "-q", commit, cwd=root)
        run("git", "add", ".gitmodules", "common", cwd=root)
        out.append(f"submodule common/ at {commit[:7]}")
    # what the MPC build copies by itself (it flattens files into one folder: a forward would point nowhere)
    mpc = (root / "mpc" / "build.py").read_text(errors="ignore") if (root / "mpc" / "build.py").exists() else ""
    n = kept = 0
    for p in root.rglob("*"):
        if p.name not in SHARED or not p.is_file():
            continue
        rel = p.relative_to(root)
        if rel.parts[0] in ("common", ".git") or "build" in rel.parts[0]:
            continue
        if p.read_text(errors="ignore").startswith(FWD):
            continue
        if p.name in mpc or (mpc and rel.parts[0] in ("dsp", "engine")):
            # the MPC build copies it (by name or its whole engine folder, flattened): a real copy, at common/'s state
            src = root / "common" / SHARED[p.name]
            if src.exists() and p.read_bytes() != src.read_bytes():
                p.write_bytes(src.read_bytes())
            kept += 1
            out.append(f"kept (MPC build copies it): {rel}")
            continue
        target = os.path.relpath(root / "common" / SHARED[p.name], p.parent).replace(os.sep, "/")
        if p.suffix == ".inc":   # included by SwtdRemote.cpp from its own folder: the forward is never read
            p.write_text(FWD + f'#include "{target}"\n')
        else:
            p.write_text(FWD + f'#include "{target}"\n')
        n += 1
    out.append(f"{n} copies now forward to common/" + (f", {kept} kept" if kept else ""))
    # the remote page and the QR code library: only the .cpp needs them, and it now lives in common/
    for extra in ("swtd-remote/RemotePage.html", "swtd-remote/make_page_inc.py", "swtd-remote/qrcodegen"):
        q = root / extra
        if q.exists():
            run("git", "rm", "-rq", extra, cwd=root)
            out.append(f"removed {extra} (in common/)")
    # workflows: check out the submodule
    w = 0
    for y in (root / ".github" / "workflows").glob("*.yml"):
        s = y.read_text()
        lines, res, i = s.split("\n"), [], 0
        while i < len(lines):
            l = lines[i]
            res.append(l)
            m = re.match(r"^(\s*)- uses: actions/checkout@v\d+\s*$", l)
            if m:
                ind = m.group(1) + "  "
                block, j = [], i + 1
                while j < len(lines) and (lines[j].startswith(ind) and not lines[j].strip().startswith("- ")):
                    block.append(lines[j]); j += 1
                text = "\n".join(block)
                if "sparse-checkout" not in text and "submodules" not in text:
                    if any(b.strip() == "with:" for b in block):
                        k = next(t for t, b in enumerate(block) if b.strip() == "with:")
                        block.insert(k + 1, ind + "  submodules: true")
                    else:
                        block = [ind + "with:", ind + "  submodules: true"] + block
                    w += 1
                res.extend(block)
                i = j
                continue
            i += 1
        y.write_text("\n".join(res))
    out.append(f"{w} checkouts get the submodule")
    print(f"{root.name}: " + "; ".join(out))


if __name__ == "__main__":
    main()
