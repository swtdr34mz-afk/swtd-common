#!/usr/bin/env python3
"""Night check: the plugin standard's test on a few plugins every night, without a chat (workflow "standard scan").

  night_check.py pick              prints the plugins of tonight as JSON: every public plugin of the account in turn, PER_NIGHT a night
  night_check.py report DIR        DIR/<plugin>/result.txt of tonight -> the issue "Night check" of this repository

The issue lists every plugin with something to look at, one paragraph each. Tonight's plugins are written anew, the others
stay as they were found; a plugin that passes leaves the list. Something new is a comment too, because GitHub mails only
those. An empty list closes the issue. It only measures: no plugin is changed, built for release or posted anywhere.
Needs GH_TOKEN (issues: write)."""
import json, os, re, subprocess, sys, time, urllib.error, urllib.request

OWNER = os.environ.get("OWNER", "swtdr34mz-afk")
REPO = os.environ.get("GITHUB_REPOSITORY", f"{OWNER}/swtd-common")
PER_NIGHT = int(os.environ.get("PER_NIGHT", "14"))
TITLE = "Night check"
# meant to be so, never on the list: plugin -> the beginnings of the lines
MEANT = {
    "SZPIEG": ("nothing played: silence",),   # a cheap keyboard that hums
    "DICHT": ("212 parameters come back with the project: 1 - fill_now",),   # a key that is held, no setting
    "GELENKBUSFAHRER": ("a right click asks for the host's menu: 1 - Knob hall",),   # it has its own: TIME, TONE, SHIMMER, and the host's in it
    # in SEQ a right click on a bar puts that value into the lane (ManualText.h); the same knobs on the panel have the host's menu
    **{n: ("a right click asks for the host's menu",) for n in ("DRUMFRUIT", "ENDEGELAENDE", "HERZRASEN", "HEXENKESSEL")},
}
HEAD = "What the nightly check of the plugin standard (`tools/standard_test.cpp`) found. Written by `tools/night_check.py`.\n"


def gh(path, data=None, method=None):
    r = subprocess.run(["gh", "api", path] + (["-X", method] if method else []) + (["--input", "-"] if data is not None else []),
                       input=json.dumps(data) if data is not None else None, capture_output=True, text=True)
    if r.returncode:
        raise RuntimeError(f"{path}: {r.stderr.strip()[:200]}")
    return json.loads(r.stdout) if r.stdout.strip() else None


def is_plugin(repo, branch):
    try:
        with urllib.request.urlopen(f"https://raw.githubusercontent.com/{OWNER}/{repo}/{branch}/CMakeLists.txt", timeout=30) as r:
            return b"juce_add_plugin" in r.read()
    except urllib.error.HTTPError as e:
        if e.code == 404:
            return False
        raise


def tonight(names, day, n):
    """n plugins a night, the next ones each night, round and round"""
    names = sorted(names)
    if len(names) <= n:
        return names
    start = day * n % len(names)
    return (names + names)[start:start + n]


def pick():
    repos, page = [], 1
    while True:
        got = gh(f"users/{OWNER}/repos?per_page=100&page={page}")
        repos += [(r["name"], r["default_branch"]) for r in got if not (r["archived"] or r["fork"] or r["private"])]
        if len(got) < 100:
            break
        page += 1
    names = [n for n, b in repos if is_plugin(n, b)]
    print(json.dumps(tonight(names, int(time.time() // 86400), PER_NIGHT)))


def verdict(text, meant=()):
    """the lines to look at; empty: passed"""
    if "BUILD FAILED" in text:
        return ["does not build: " + " ".join(text.split("BUILD FAILED", 1)[1].split())[:200]]
    bad = [re.sub(r"^FAIL\s+", "", l)[:200] for l in text.splitlines() if l.startswith("FAIL")]
    if not bad and "standard: passed" not in text:
        return ["gave no result (crashed or took too long)"]
    if re.search(r"knobs found: 0\b", text):
        # (a panel that draws everything itself, or has only buttons: the test sees no knobs there, that is no finding.
        # Such a plugin needs its own test, like DICHT and HERZRASEN in tools/snapshot.cpp)
        meant = (*meant, "knobs answer")
    return [b for b in bad if not b.startswith(tuple(meant))]


def parse(body):
    # (only the list lines: a signature or a remark written under them by hand is no finding)
    return {m[1]: "\n".join(l for l in m[2].splitlines() if l.startswith("- "))
            for m in re.finditer(r"^### (\S+)\n(.*?)(?=^### |\Z)", (body or "").replace("\r", ""), re.M | re.S)}


def merge(old, results):
    """the new list, and what was not in the old one"""
    now, new = dict(old), {}
    for name, text in results.items():
        bad = verdict(text, MEANT.get(name, ()))
        if not bad:
            now.pop(name, None)
            continue
        now[name] = "\n".join("- " + b for b in bad)
        # (numbers change a little from night to night: only the words count as news)
        words = lambda s: re.sub(r"[\d.,]+", "", s)
        if words(now[name]) != words(old.get(name, "")):
            new[name] = now[name]
    return now, new


def show(found):
    return "\n\n".join(f"### {n}\n{t}" for n, t in sorted(found.items()))


def report(folder):
    results = {}
    for name in sorted(os.listdir(folder)):
        f = os.path.join(folder, name, "result.txt")
        results[name] = open(f, encoding="utf-8", errors="replace").read() if os.path.exists(f) else ""
    if not results:
        sys.exit("no results at all: nothing was checked tonight")
    issue = next((i for i in gh(f"repos/{REPO}/issues?state=open&creator=app%2Fgithub-actions&per_page=100") or [] if i["title"] == TITLE), None)
    now, new = merge(parse(issue["body"]) if issue else {}, results)
    print(f"{len(results)} checked, {len(now)} on the list, new: {', '.join(new) or 'nothing'}")
    if not now:
        if issue:
            gh(f"repos/{REPO}/issues/{issue['number']}", {"state": "closed"}, "PATCH")
        return
    body = HEAD + "\n" + show(now)
    if not issue:
        gh(f"repos/{REPO}/issues", {"title": TITLE, "body": body})
        return
    gh(f"repos/{REPO}/issues/{issue['number']}", {"body": body}, "PATCH")
    if new:
        gh(f"repos/{REPO}/issues/{issue['number']}/comments", {"body": "New tonight:\n\n" + show(new)})


if __name__ == "__main__":
    if sys.argv[1:2] == ["pick"]:
        pick()
    elif sys.argv[1:2] == ["report"] and len(sys.argv) == 3:
        report(sys.argv[2])
    else:
        sys.exit(__doc__)
