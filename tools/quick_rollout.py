#!/usr/bin/env python3
"""Puts the quick build into the plugins' .github/workflows/build.yml (see .github/actions/quick), a pull request each.

What changes in the file, and nothing else:
  - pull requests: a step "quick build" before configure, $QUICK on the configure line, "keep what was compiled" after the
    build; the same in a test job of the form "cmake -B build ... && cmake --build build --target ..."
  - "permissions" gets "actions: read" (to take over what an earlier build compiled)
  - the Linux packages come through .github/actions/apt: a download that hangs is stopped and tried again
A release is built with the same commands as before. A file that does not have the usual form is left alone and named.

  quick_rollout.py change FILE [REF]     prints the changed file (REF of swtd-common: stable)
  quick_rollout.py run                   the rollout (workflow "quick rollout"); env: REPOS="A B" (only these), MAX=8
At most MAX pull requests are open at once. Each is merged when its build is green, without a release and without a
second build. It stops opening new ones when RED are red. Needs GH_TOKEN with contents, pull requests and workflows."""
import base64, json, os, re, subprocess, sys, time, urllib.error, urllib.request

OWNER = os.environ.get("OWNER", "swtdr34mz-afk")
FILE = ".github/workflows/build.yml"
BRANCH = "common/quick-build"
MAX, RED = int(os.environ.get("MAX") or 8), 3
HOURS = 5.3
USE = "swtdr34mz-afk/swtd-common/.github/actions/"
PR = "github.event_name == 'pull_request'"
TITLE = "Build: quicker pull requests, Linux packages that do not hang"
BODY = """Only the build changes, nothing in the plugin, and no release comes from this.

- Pull requests and test versions: what was compiled once is not compiled again, and there is no link-time optimisation. A release is built exactly as before
- The Linux packages: a download that hangs is stopped after a few minutes and tried again

Both live in one place for all plugins (swtd-common, `.github/actions`). Tried on DICHT first: Windows about 2 minutes instead of 8, the Mac 1 instead of 5."""


def step_of(lines, i):
    """first and last+1 line of the step that line i belongs to, and its indent"""
    a = i
    while not re.match(r"^ +- ", lines[a]):
        a -= 1
    ind = len(lines[a]) - len(lines[a].lstrip())
    b = a + 1
    while b < len(lines) and (lines[b].strip() == "" or len(lines[b]) - len(lines[b].lstrip()) > ind):
        b += 1
    while lines[b - 1].strip() == "" or lines[b - 1].lstrip().startswith("#") and len(lines[b - 1]) - len(lines[b - 1].lstrip()) <= ind:
        b -= 1
    return a, b, " " * ind


def around(lines, first, last, ref):
    """the quick step before line first's step, the keeping after line last's step (first <= last)"""
    _, end, ind = step_of(lines, last)
    lines[end:end] = ["", f"{ind}- name: keep what was compiled", f"{ind}  if: {PR}", f"{ind}  uses: {USE}quick-keep@{ref}"]
    a, _, ind = step_of(lines, first)
    lines[a:a] = [f"{ind}- name: quick build (pull requests; a release is built as always)", f"{ind}  if: {PR}", f"{ind}  uses: {USE}quick@{ref}", ""]


def change(text, ref="stable"):
    """the changed file; None: it has not the usual form"""
    if USE + "quick@" in text:
        return text
    m = re.search(r"^permissions:\n((?:  \S.*\n)+)", text, re.M)
    if not m:
        return None
    if not re.search(r"^  actions:", m[1], re.M):
        text = text[:m.end()] + "  actions: read       # (the quick build takes over what an earlier one compiled)\n" + text[m.end():]
    lines = text.split("\n")
    build = [i for i, l in enumerate(lines) if re.match(r"^ +run: cmake --build build --config Release --parallel 4$", l)]
    if len(build) != 1:
        return None
    # the step before it that configures: one line, or one for Linux and one for the others
    conf = [i for i, l in enumerate(lines[:build[0]]) if re.match(r"^ +(?:run: )?cmake -B build -DCMAKE_BUILD_TYPE=Release(?: |$)", l) and "cmake --build" not in l]
    conf = [i for i in conf if step_of(lines, i)[0] == step_of(lines, conf[-1])[0]]
    if not conf:
        return None
    a, b, _ = step_of(lines, conf[0])
    if not any(re.match(r"^ +shell: bash$", l) for l in lines[a:b]):
        return None
    # (nothing that starts another job between the two)
    if any(re.match(r"^  \S", l) for l in lines[conf[0]:build[0]]):
        return None
    for i in conf:
        lines[i] = lines[i].replace("-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_BUILD_TYPE=Release $QUICK", 1)
    around(lines, conf[0], build[0], ref)
    # test jobs: configure and build in one line
    i = 0
    while i < len(lines):
        if re.match(r"^ +run: cmake -B build -DCMAKE_BUILD_TYPE=Release (?:-D\S+ )+&& cmake --build build --target .* --parallel 4$", lines[i]):
            lines[i] = lines[i].replace(" && cmake --build", " $QUICK && cmake --build", 1)
            around(lines, i, i, ref)
            i += 8
        i += 1
    if "LINUX_DEPS:" in text:
        i = 0
        while i < len(lines):
            m = re.match(r"^( +)run: sudo apt-get update -qq && sudo apt-get install -y -qq (\$LINUX_DEPS[\w -]*)$", lines[i])
            if m:
                a, b, _ = step_of(lines, i)
                lines[i:i + 1] = [f"{m[1]}uses: {USE}apt@{ref}", f"{m[1]}with:", f"{m[1]}  packages: {m[2].replace('$LINUX_DEPS', '${{ env.LINUX_DEPS }}')}"]
                for j in range(b + 1, a, -1):     # (a step with 'uses' has no shell)
                    if re.match(r"^ +shell: bash$", lines[j]):
                        del lines[j]
            i += 1
    return "\n".join(lines)


def gh(path, data=None, method=None, ok404=False):
    for t in range(3):
        r = subprocess.run(["gh", "api", path] + (["-X", method] if method else []) + (["--input", "-"] if data is not None else []),
                           input=json.dumps(data) if data is not None else None, capture_output=True, text=True)
        if not r.returncode:
            return json.loads(r.stdout) if r.stdout.strip() else None
        if ok404 and "404" in r.stderr:
            return None
        if not re.search(r"HTTP 5\d\d|timeout|rate limit", r.stderr):
            break
        time.sleep(20 * (t + 1))
    raise RuntimeError(f"{path}: {r.stderr.strip()[:200]}")


def raw(repo, branch, path):
    try:
        with urllib.request.urlopen(f"https://raw.githubusercontent.com/{OWNER}/{repo}/{branch}/{path}", timeout=30) as r:
            return r.read().decode("utf-8", "replace")
    except urllib.error.HTTPError as e:
        if e.code == 404:
            return ""
        raise


def plugins():
    only, out, page = (os.environ.get("REPOS") or "").replace(",", " ").split(), [], 1
    while True:
        got = gh(f"users/{OWNER}/repos?per_page=100&page={page}")
        out += [(r["name"], r["default_branch"]) for r in got if not (r["archived"] or r["fork"] or r["private"])]
        if len(got) < 100:
            break
        page += 1
    if only:
        return [x for x in out if x[0].lower() in [o.lower() for o in only]]
    return [x for x in sorted(out) if "juce_add_plugin" in raw(*x, "CMakeLists.txt")]


def start(repo, main):
    """its pull request: (number, commit); a text: why there is none"""
    path = f"repos/{OWNER}/{repo}"
    f = gh(f"{path}/contents/{FILE}?ref={main}", ok404=True)
    if not f:
        return "no build.yml"
    old = base64.b64decode(f["content"]).decode("utf-8")
    new = change(old)
    if new is None:
        return "build.yml has another form"
    if new == old:
        return "has it already"
    mine = gh(f"{path}/pulls?state=open&head={OWNER}:{BRANCH}")
    if mine:
        return mine[0]["number"], mine[0]["head"]["sha"]
    if gh(f"{path}/git/ref/heads/{BRANCH}", ok404=True):
        gh(f"{path}/git/refs/heads/{BRANCH}", method="DELETE")
    gh(f"{path}/git/refs", {"ref": f"refs/heads/{BRANCH}", "sha": gh(f"{path}/commits/{main}")["sha"]})
    c = gh(f"{path}/contents/{FILE}", {"message": TITLE, "branch": BRANCH, "sha": f["sha"], "content": base64.b64encode(new.encode()).decode()}, "PUT")
    p = gh(f"{path}/pulls", {"title": TITLE, "head": BRANCH, "base": main, "body": BODY})
    return p["number"], c["commit"]["sha"]


def look(repo, number, sha):
    """merged, red: ..., or running; merges when the build is green"""
    path = f"repos/{OWNER}/{repo}"
    p = gh(f"{path}/pulls/{number}")
    if p["merged"]:
        return "merged"
    if p["state"] != "open":
        return "red: closed by someone"
    runs = [r for r in gh(f"{path}/actions/runs?head_sha={sha}&event=pull_request&per_page=30")["workflow_runs"] if r["path"].endswith("/build.yml")]
    if not runs or runs[0]["status"] != "completed":
        return "running"
    if runs[0]["conclusion"] != "success":
        return f"red: {runs[0]['html_url']}"
    if "hold" in [l["name"] for l in p["labels"]]:
        return "red: green, but somebody put 'hold' on it"
    # ([skip ci]: nothing was changed that the build of main would have to look at again)
    gh(f"{path}/pulls/{number}/merge", {"merge_method": "merge", "sha": sha, "commit_title": f"Merge pull request #{number}: {TITLE} [skip ci]"}, "PUT")
    try:
        gh(f"{path}/git/refs/heads/{BRANCH}", method="DELETE")
    except RuntimeError:
        pass
    return "merged"


def run():
    todo, going, done, t0 = plugins(), {}, {}, time.time()
    print(f"{len(todo)} plugins", flush=True)
    while (todo or going) and time.time() - t0 < HOURS * 3600:
        for repo, (n, sha) in list(going.items()):
            try:
                s = look(repo, n, sha)
            except RuntimeError as e:
                s = "running" if time.time() - t0 < 600 or "rate limit" in str(e) else f"red: {e}"
            if s != "running":
                done[repo] = f"#{n} {s}"
                del going[repo]
                print(f"{repo} #{n}: {s}", flush=True)
        red = [r for r, s in done.items() if " red" in s or s.startswith("red")]
        if len(red) >= RED:
            todo = []
        while todo and len(going) < MAX:
            repo, main = todo.pop(0)
            try:
                s = start(repo, main)
            except RuntimeError as e:
                s = f"red: {e}"
            if isinstance(s, str):
                done[repo] = s
                print(f"{repo}: {s}", flush=True)
            else:
                going[repo] = s
                print(f"{repo} #{s[0]}: open", flush=True)
            time.sleep(2)
        if going:
            time.sleep(45)
    out = [f"{sum('merged' in s for s in done.values())} merged, {len(todo)} not begun, {len(going)} still running"]
    out += [f"- {r}: {s}" for r, s in sorted(done.items()) if "merged" not in s and s != "has it already"]
    print("\n".join(out))
    with open(os.environ.get("GITHUB_STEP_SUMMARY", os.devnull), "a", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")
    if any("red" in s for s in done.values()):
        sys.exit(1)


if __name__ == "__main__":
    if sys.argv[1:2] == ["change"]:
        new = change(open(sys.argv[2], encoding="utf-8").read(), *sys.argv[3:4])
        sys.exit("it has another form") if new is None else sys.stdout.write(new)
    elif sys.argv[1:] == ["run"]:
        run()
    else:
        sys.exit(__doc__)
