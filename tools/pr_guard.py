#!/usr/bin/env python3
"""PR guard: finds pull requests that got stuck in any repository of the account, fixes what is safe to fix, and
writes the rest into one issue ("PR guard") in swtd-common, for the morning check.

  stuck = a conflict with main, a red build, or green and clean but still open after GRACE hours.

What it fixes by itself:
  - a conflict only in CHANGES.md and/or VERSION (two pull requests wrote notes at the same place): main is merged
    into the branch, both sides' notes are kept, VERSION takes the higher number. The push starts the build again and
    the repository's automerge takes it from there.
  - green, clean, older than GRACE hours and not merged (a repository without automerge, or a missed event): merged,
    unless the pull request changes .github/workflows (those wait for a person) or carries the label 'hold'.

  pr_guard.py [--dry]   (--dry: only report, change nothing)
Needs GH_TOKEN with contents, pull requests and issues (read/write) on the account's repositories.
"""
import json, os, re, subprocess, sys, tempfile, time
from datetime import datetime, timezone

OWNER = os.environ.get("OWNER", "swtdr34mz-afk")
HOME_REPO = os.environ.get("REPORT_REPO", f"{OWNER}/swtd-common")
GRACE_H = float(os.environ.get("GRACE_HOURS", "2"))
DRY = "--dry" in sys.argv
EASY = {"CHANGES.md", "VERSION"}


def gh(*args, check=True):
    r = subprocess.run(["gh", "api", *args], capture_output=True, text=True)
    if check and r.returncode:
        raise RuntimeError(f"gh api {' '.join(args)}: {r.stderr.strip()[:300]}")
    return json.loads(r.stdout) if r.stdout.strip() else None


def pages(path):
    out, page = [], 1
    while True:
        sep = "&" if "?" in path else "?"
        got = gh(f"{path}{sep}per_page=100&page={page}")
        out += got
        if len(got) < 100:
            return out
        page += 1


def age_h(ts):
    return (datetime.now(timezone.utc) - datetime.fromisoformat(ts.replace("Z", "+00:00"))).total_seconds() / 3600


def checks(repo, sha):
    runs = gh(f"repos/{repo}/commits/{sha}/check-runs?per_page=100")["check_runs"]
    red = sorted({r["name"] for r in runs if r["conclusion"] in ("failure", "timed_out", "cancelled", "action_required")})
    busy = any(r["status"] != "completed" for r in runs)
    return red, busy, len(runs)


def vnum(s):
    return tuple(int(x) for x in re.findall(r"\d+", s)[:3]) or (0,)


def union_changes(text):
    """Keeps both sides of every conflict in CHANGES.md: the branch's lines first, then main's, no line twice."""
    out, mine, theirs, state = [], [], [], 0
    for line in text.splitlines(keepends=True):
        if line.startswith("<<<<<<<"):
            state, mine, theirs = 1, [], []
        elif line.startswith("=======") and state == 1:
            state = 2
        elif line.startswith(">>>>>>>") and state == 2:
            seen = set()
            for l in mine + theirs:
                key = l.strip()
                if key and key in seen:
                    continue
                seen.add(key)
                out.append(l)
            state = 0
        elif state == 1:
            mine.append(line)
        elif state == 2:
            theirs.append(line)
        else:
            out.append(line)
    return "".join(out)


def git(cwd, *args):
    r = subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True)
    return r.returncode, (r.stdout + r.stderr).strip()


def resolve(repo, pr):
    """main into the branch; only CHANGES.md / VERSION may conflict. Returns (done, note)."""
    head, base = pr["head"]["ref"], pr["base"]["ref"]
    tok = os.environ.get("GH_TOKEN", "")
    url = f"https://x-access-token:{tok}@github.com/{repo}.git" if tok else f"https://github.com/{repo}.git"
    with tempfile.TemporaryDirectory() as d:
        rc, out = git(d, "clone", "-q", "--filter=blob:none", "--no-tags", "-b", head, url, "r")
        if rc:
            return False, "could not clone: " + out[-200:]
        w = os.path.join(d, "r")
        git(w, "config", "user.name", "pr-guard")
        git(w, "config", "user.email", "41898282+github-actions[bot]@users.noreply.github.com")
        git(w, "fetch", "-q", "origin", base)
        rc, out = git(w, "merge", "--no-edit", f"origin/{base}")
        files = set()
        if rc:
            _, names = git(w, "diff", "--name-only", "--diff-filter=U")
            files = set(names.split())
            if not files or not files <= EASY:
                git(w, "merge", "--abort")
                return False, "conflict in " + ", ".join(sorted(files - EASY) or files)
        if "VERSION" in files:
            _, ours = git(w, "show", ":2:VERSION")
            _, theirs = git(w, "show", ":3:VERSION")
            v = max(ours.strip(), theirs.strip(), key=vnum)
            open(os.path.join(w, "VERSION"), "w").write(v + "\n")
        if "CHANGES.md" in files:
            p = os.path.join(w, "CHANGES.md")
            text = union_changes(open(p).read())  # read first: open(p, "w") empties the file
            if "## " not in text or "<<<<<<<" in text:
                git(w, "merge", "--abort")
                return False, "CHANGES.md could not be joined"
            open(p, "w").write(text)
        if files:
            git(w, "add", *files)
            rc, out = git(w, "commit", "-q", "-m", f"Merge {base}: both notes kept (pr-guard)")
            if rc:
                return False, "commit failed: " + out[-200:]
        if DRY:
            return True, "would merge main in (dry run)"
        rc, out = git(w, "push", "-q", "origin", f"HEAD:{head}")
        return (rc == 0), ("main merged in, notes kept - building again" if rc == 0 else "push failed: " + out[-200:])


def main():
    if os.environ.get("REPOS"):   # (only these, e.g. for a test)
        repos = [f"{OWNER}/{x}" for x in os.environ["REPOS"].split()]
    else:
        repos = [r["full_name"] for r in pages("user/repos?affiliation=owner") if not r["archived"] and r["owner"]["login"] == OWNER]
    rows = []   # (kind, repo, number, title, note)
    for repo in repos:
        # (one repository that cannot be read must not blind the guard for all the others: from 28 Dec 2026 to 2 Jan 2027 every
        # run died at SANDMAN, a private one whose checks the token may not read, and the issue stood still)
        try:
            look(repo, rows)
        except Exception as e:
            rows.append(("unread", repo, 0, "could not be looked at", " ".join(str(e).split())[:200]))
    report(rows)
    if len(repos) and sum(r[0] == "unread" for r in rows) > len(repos) // 2:
        sys.exit("most repositories could not be read: is the token still good?")


def look(repo, rows):
    prs = gh(f"repos/{repo}/pulls?state=open&per_page=100", check=False) or []
    for p in prs:
        if p["head"]["repo"] is None or p["head"]["repo"]["full_name"] != repo:
            continue   # (forks: not ours to touch)
        n, title = p["number"], p["title"]
        labels = {l["name"] for l in p["labels"]}
        if p["draft"]:
            continue
        if "hold" in labels:
            rows.append(("held", repo, n, title, "label hold"))
            continue
        full = gh(f"repos/{repo}/pulls/{n}")
        for _ in range(3):   # (GitHub computes mergeability lazily)
            if full["mergeable"] is not None:
                break
            time.sleep(3)
            full = gh(f"repos/{repo}/pulls/{n}")
        hours = age_h(full["updated_at"])
        if full["mergeable"] is False:
            done, note = resolve(repo, full)
            rows.append(("fixed" if done else "conflict", repo, n, title, note))
            continue
        red, busy, nchecks = checks(repo, full["head"]["sha"])
        if red:
            rows.append(("red", repo, n, title, "red: " + ", ".join(red)))
            continue
        if busy or hours < GRACE_H:
            continue
        files = [f["filename"] for f in pages(f"repos/{repo}/pulls/{n}/files")]
        if any(f.startswith(".github/workflows/") for f in files):
            rows.append(("you", repo, n, title, "green, changes workflows: merge it yourself"))
            continue
        if full["mergeable_state"] not in ("clean", "unstable", "has_hooks") or nchecks == 0:
            rows.append(("stale", repo, n, title, f"open {hours:.0f} h, state {full['mergeable_state']}, {nchecks} checks"))
            continue
        if DRY:
            rows.append(("merged", repo, n, title, "would merge (dry run)"))
            continue
        r = gh("-X", "PUT", f"repos/{repo}/pulls/{n}/merge", "-f", "merge_method=merge", "-f", f"sha={full['head']['sha']}", check=False)
        ok = bool(r and r.get("merged"))
        rows.append(("merged" if ok else "stale", repo, n, title, "green, merged by the guard" if ok else "green, but the merge was refused"))


ORDER = ["red", "conflict", "you", "stale", "unread", "held", "fixed", "merged"]
WORDS = {"red": "Red build", "conflict": "Conflict that needs a hand", "you": "Waiting for you",
         "stale": "Open too long", "unread": "Could not be read", "held": "On hold (label)", "fixed": "Conflict fixed by the guard",
         "merged": "Merged by the guard"}


def report(rows):
    stamp = datetime.now(timezone.utc).strftime("%Y-%m-%d %H:%M UTC")
    todo = [r for r in rows if r[0] in ("red", "conflict", "you", "stale")]
    lines = [f"Last run: {stamp}. **{len(todo)} to look at.**", ""]
    for kind in ORDER:
        part = [r for r in rows if r[0] == kind]
        if not part:
            continue
        lines.append(f"### {WORDS[kind]}")
        for _, repo, n, title, note in part:
            link = f"[{repo.split('/')[1]} #{n}](https://github.com/{repo}/pull/{n})" if n else repo.split("/")[1]
            lines.append(f"- {link} {title} - {note}")
        lines.append("")
    if not rows:
        lines.append("Nothing stuck.")
    body = "\n".join(lines)
    print(body)
    if DRY:
        return
    found = gh(f"repos/{HOME_REPO}/issues?state=all&per_page=100", check=False) or []
    iss = next((i for i in sorted(found, key=lambda i: i["state"] != "open") if i["title"] == "PR guard" and "pull_request" not in i), None)
    if iss:
        gh("-X", "PATCH", f"repos/{HOME_REPO}/issues/{iss['number']}", "-f", f"body={body}", "-f", "state=open")
    else:
        gh("-X", "POST", f"repos/{HOME_REPO}/issues", "-f", "title=PR guard", "-f", f"body={body}")


if __name__ == "__main__":
    main()
