#!/bin/bash
# sammel.sh REPO : branch common/sammel-1215 with JUCE 8.0.15, mac-load, 0.0.0 guard, icon, common/ on main (Ko-fi), PR with hold
set -e; R=$1; O=swtdr34mz-afk; d=/home/claude/r/$R
cd /home/claude/r; [ -d $d ] || git clone -q --depth 1 https://github.com/$O/$R $d
cd $d
open=$(gh api "repos/$O/$R/pulls?state=open" --jq '.[]|select(.head.ref|test("sammel"))|.number')
[ -n "$open" ] && { echo "$R: PR #$open exists"; exit 0; }
git checkout -q -B common/sammel-1215
if [ -f .gitmodules ] && grep -q swtd-common .gitmodules; then
  git submodule update -q --init --depth 1 common 2>/dev/null || true
  git -C common fetch -q --depth 1 origin main && git -C common checkout -q FETCH_HEAD; git add common
fi
out=$(python3 /home/claude/swtd-common/tools/sammel_1215.py . 2>&1 | tail -1)
python3 - "$out" <<'PY'
import sys,re,pathlib
p=pathlib.Path("CHANGES.md")
if not p.exists(): sys.exit()
t=p.read_text(); out=sys.argv[1]; lines=[]
src=" ".join(open(f).read() for f in pathlib.Path("src").rglob("*") if f.suffix in (".h",".cpp") and f.name!="SwtdHelp.h") if pathlib.Path("src").exists() else ""
if "HelpButton" in src: lines.append('- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->')
if "icon" in out: lines.append("- New: the Mac app has its own icon. <!-- no-announce -->")
if "JUCE" in out: lines.append("- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->")
lines=[l for l in lines if l.split(". <!--")[0] not in t]
if not lines: sys.exit()
u=re.search(r"^## Unreleased[^\n]*\n",t,re.M)   # the heading line, not a mention in the intro text
if not u:
    m=re.search(r"^## ",t,re.M); i=m.start() if m else len(t); t=t[:i]+"## Unreleased\n\n"+t[i:]
    u=re.search(r"^## Unreleased[^\n]*\n",t,re.M)
i=u.end()
t=t[:i]+"\n".join(lines)+"\n"+t[i:]; p.write_text(t)
PY
git add -A; git diff --cached --quiet && { echo "$R: nothing to do"; exit 0; }
git commit -qm "Collective update: JUCE 8.0.15, Mac load test, 0.0.0 guard, app icon, Ko-fi button"
git -c push.negotiate=true push -q -u origin common/sammel-1215 2>&1 | grep -iE "^error|rejected" || true
n=$(gh api repos/$O/$R/pulls -f title="Collective update: JUCE 8.0.15, Mac load test, app icon, Ko-fi button" -f head=common/sammel-1215 -f base=main -f body="Collective fix from the collective chat (15.12.2026): $out. Ko-fi button via the common/ submodule. Held until the Ko-fi place is checked on a screenshot." --jq .number)
gh api repos/$O/$R/issues/$n/labels -f "labels[]=hold" >/dev/null
echo "$R: PR #$n ($out)"
