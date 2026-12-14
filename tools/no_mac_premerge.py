#!/usr/bin/env python3
"""Rule (14.12.2026): a pull request from a branch named common/... (a shared-code fix already tested on one plugin)
builds and merges without the Mac; the Mac still builds on every release. The label 'mac' still forces it.
Patches .github/workflows/build.yml and automerge.yml of a plugin checkout. Idempotent.
  tools/no_mac_premerge.py <plugin-folder>...   -> prints: patched / already / SKIP <why>"""
import sys, pathlib
B_OLD = "github.event.pull_request.head.repo.full_name == github.repository) && 'true'"
B_NEW = "(github.event.pull_request.head.repo.full_name == github.repository && !startsWith(github.head_ref, 'common/'))) && 'true'"
L_OLD = "github.event.pull_request.head.repo.full_name == github.repository\n    runs-on"
L_NEW = "github.event.pull_request.head.repo.full_name == github.repository && !startsWith(github.head_ref, 'common/')\n    runs-on"
M_OLD = "[ \"$mac\" -gt 0 ] ||"
M_NEW = "[ \"$mac\" -gt 0 ] || [[ \"$branch\" == common/* ]] ||"
for p in sys.argv[1:]:
    w = pathlib.Path(p, ".github/workflows")
    b, a = w / "build.yml", w / "automerge.yml"
    if not (b.exists() and a.exists()):
        print(p, "SKIP no build/automerge"); continue
    bs, as_ = b.read_text(), a.read_text()
    if "startsWith(github.head_ref, 'common/')" in bs and "common/*" in as_:
        print(p, "already"); continue
    if B_OLD not in bs or M_OLD not in as_ or "hold branch" not in as_:
        print(p, "SKIP layout differs"); continue
    b.write_text(bs.replace(B_OLD, B_NEW, 1))
    a.write_text(as_.replace(L_OLD, L_NEW, 1)  # (no label job in some repos: then nothing to change there)
                 .replace(M_OLD, M_NEW, 1))
    print(p, "patched")
