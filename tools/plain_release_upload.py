#!/usr/bin/env python3
"""Replace the softprops/action-gh-release step in build.yml by a plain `gh release upload` (adds the files only).
softprops first edits the whole release (name, body, target) and GitHub refused that edit for some releases on
14.12.2026 ("Resource not accessible by integration - update a release"); adding a file needs no edit. Idempotent.
  tools/plain_release_upload.py <plugin-folder>...   -> patched / already / SKIP"""
import sys, re, pathlib
for p in sys.argv[1:]:
    f = pathlib.Path(p, ".github/workflows/build.yml")
    s = f.read_text() if f.exists() else ""
    if "gh release upload" in s: print(p, "already"); continue
    m = re.search(r"(?P<ind> +)uses: softprops/action-gh-release@v2\n(?P=ind)with:\n(?P=ind)  tag_name: (?P<tag>.+)\n(?P=ind)  files: \|\n(?P<files>(?:(?P=ind)    .+\n)+)", s)
    if not m: print(p, "SKIP layout differs"); continue
    ind = m["ind"]; files = " ".join(l.strip() for l in m["files"].splitlines() if l.strip())
    new = (f"{ind}shell: bash\n{ind}env:\n{ind}  GH_TOKEN: ${{{{ secrets.GITHUB_TOKEN }}}}\n{ind}  TAG: {m['tag'].strip()}\n"
           f"{ind}run: |\n{ind}  shopt -s nullglob; set -- {files}\n"
           f"{ind}  [ $# -gt 0 ] || {{ echo \"no files to upload\"; exit 0; }}\n"
           f"{ind}  gh release upload \"$TAG\" \"$@\" --clobber -R \"$GITHUB_REPOSITORY\"\n")
    f.write_text(s[:m.start()] + new + s[m.end():]); print(p, "patched")
