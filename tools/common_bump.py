#!/usr/bin/env python3
"""Moves the submodule common/ of the plugin repositories to the branch 'stable' of this repository, without a chat.

One small pull request per plugin (branch common/stable-<commit>); its build checks it, the plugin's automerge merges
it. Without NOTE nothing is released: the step travels with the plugin's next update. With NOTE the line goes under
'## Unreleased' in CHANGES.md, so every plugin gets a release (for a fix users need now).

Left alone: a plugin that is up to date or lacks only workflows, notes and scripts, one whose common/ is not an ancestor of
stable (a branch under test), one with a pull request touched in the last 24 hours (somebody works there), an archived one.
Brake: no new pull requests while RED or more of the earlier ones are red - then stable itself is broken.

  common_bump.py [--dry]     env: REPOS="DICHT F1VE" (only these), MAX=10 (per run), NOTE="- Fix: ..."
Needs GH_TOKEN with contents and pull requests (read/write) on the plugin repositories."""
import base64, json, os, re, subprocess, sys
from datetime import datetime, timezone

OWNER = os.environ.get("OWNER", "swtdr34mz-afk")
COMMON = f"{OWNER}/swtd-common"
MAX = int(os.environ.get("MAX") or 10)
RED = 3
NOTE = (os.environ.get("NOTE") or "").strip()
DRY = "--dry" in sys.argv


def gh(path, data=None, method=None, ok404=False):
    cmd = ["gh", "api", path] + (["-X", method] if method else [])
    if data is not None:
        cmd += ["--input", "-"]
    r = subprocess.run(cmd, input=json.dumps(data) if data is not None else None, capture_output=True, text=True)
    if r.returncode:
        if ok404 and "404" in r.stderr:
            return None
        raise RuntimeError(f"{path}: {r.stderr.strip()[:200]}")
    return json.loads(r.stdout) if r.stdout.strip() else None


def repos():
    if (os.environ.get("REPOS") or "").strip():
        return [f"{OWNER}/{x}" for x in os.environ["REPOS"].replace(",", " ").split()]
    out, page = [], 1
    while True:
        got = gh(f"user/repos?affiliation=owner&per_page=100&page={page}")
        out += [r["full_name"] for r in got if not r["archived"] and r["owner"]["login"] == OWNER]
        if len(got) < 100:
            return out
        page += 1


def age_h(ts):
    return (datetime.now(timezone.utc) - datetime.fromisoformat(ts.replace("Z", "+00:00"))).total_seconds() / 3600


def matters(name):
    """a file a plugin takes out of common/; not the workflows and actions (they are used at @stable), notes and scripts"""
    return not name.startswith(".github/") and not name.endswith((".md", ".py", ".sh"))


def with_note(text, note):
    """the note as the first line under '## Unreleased'; None when the heading is missing"""
    m = re.search(r"^## Unreleased[^\n]*\n", text, re.M)
    if not m:
        return None
    line = note if note.startswith("- ") else "- " + note
    rest = text[m.end():].lstrip("\n")
    return text[:m.end()] + "\n" + line + "\n" + ("" if rest.startswith("- ") else "\n") + rest


def main():
    stable = gh(f"repos/{COMMON}/commits/stable")["sha"]
    todo, red = [], []
    for repo in repos():
        try:
            sub = gh(f"repos/{repo}/contents/common", ok404=True)
            if not isinstance(sub, dict) or sub.get("type") != "submodule":
                continue
            prs = gh(f"repos/{repo}/pulls?state=open&per_page=100")
            mine = [p for p in prs if p["head"]["ref"].startswith("common/stable-")]
            for p in mine:
                runs = gh(f"repos/{repo}/commits/{p['head']['sha']}/check-runs?per_page=100")["check_runs"]
                if any(r["conclusion"] in ("failure", "timed_out") for r in runs):
                    red.append(f"{repo}#{p['number']}")
            if sub["sha"] == stable or mine:
                continue
            if any(age_h(p["updated_at"]) < 24 for p in prs):
                print(f"skip {repo}: a pull request is in work")
                continue
            between = gh(f"repos/{COMMON}/compare/{sub['sha']}...{stable}")
            if between["status"] != "ahead":
                print(f"skip {repo}: common/ is on another branch ({sub['sha'][:7]})")
                continue
            if not any(matters(f["filename"]) for f in between.get("files") or [{"filename": "?"}]):
                print(f"skip {repo}: nothing in between that a plugin builds")
                continue
            todo.append(repo)
        except RuntimeError as e:
            print("skip", e)
    print(f"stable {stable[:7]}: {len(todo)} to move, red: {', '.join(red) or 'none'}")
    if len(red) >= RED:
        sys.exit("stopped: earlier steps are red, look at stable first")
    failed = 0
    for repo in todo[:MAX]:
        if DRY:
            print("would move", repo)
            continue
        try:
            print(move(repo, stable))
        except RuntimeError as e:
            failed += 1
            print("failed", e)
    if failed:
        sys.exit(f"{failed} failed")


def move(repo, stable):
    base = gh(f"repos/{repo}")["default_branch"]
    head = gh(f"repos/{repo}/commits/{base}")
    tree = [{"path": "common", "mode": "160000", "type": "commit", "sha": stable}]
    if NOTE:
        text = base64.b64decode(gh(f"repos/{repo}/contents/CHANGES.md?ref={base}")["content"]).decode()
        new = with_note(text, NOTE)
        if new is None:
            raise RuntimeError(f"{repo}: CHANGES.md has no '## Unreleased'")
        tree.append({"path": "CHANGES.md", "mode": "100644", "type": "blob", "content": new})
    t = gh(f"repos/{repo}/git/trees", {"base_tree": head["commit"]["tree"]["sha"], "tree": tree})
    title = "Shared code: common/ to stable"
    c = gh(f"repos/{repo}/git/commits", {"message": title, "tree": t["sha"], "parents": [head["sha"]]})
    branch = f"common/stable-{stable[:7]}"
    gh(f"repos/{repo}/git/refs", {"ref": f"refs/heads/{branch}", "sha": c["sha"]})
    body = f"Moves the shared code to `stable` ({stable[:7]}), made by tools/common_bump.py in swtd-common."
    p = gh(f"repos/{repo}/pulls", {"title": title, "head": branch, "base": base, "body": body})
    return f"{repo}#{p['number']}"


if __name__ == "__main__":
    main()
