# swtd-common – rules

- This repo is the source of the shared plugin code (`SwtdHelp.h`, the phone remote `swtd-remote/`). Plugins hold copies in `src/`.
- Change it here, try it on one plugin (build green, picture looked at), then move the branch `stable` to it
  (`git push origin <commit>:stable`). The nightly `common bump` brings it into the plugins: no rollout by hand.
  Details: README, "Branch stable".
- Rollout PRs of such a tested change: branch name `common/...` -> build and merge WITHOUT the Mac (scarce runners); the
  Mac still builds on every release. Label `mac` forces it. Set up in all plugin repos by `tools/no_mac_premerge.py`
  (14.12.2026; T000R not: it builds the Mac always). New plugin repos: run it once.
- Plugins use this repo as the git submodule `common/` (tools/use_common.py, 14.12.2026): their old copies are one-line
  forwards. A fix here reaches a plugin by moving its submodule (`git -C common checkout <commit>`) in a `common/...` PR.
- Keep it header-only and free of plugin-specific names; a plugin passes its slug/texts in.
- Pull requests merge by themselves (.github/workflows/automerge.yml); the label `hold` stops that.
- PR guard (16.12.2026): `.github/workflows/pr-guard.yml` + `tools/pr_guard.py` look at every repo's open PRs
  several times a day: CHANGES.md/VERSION conflicts fixed (main merged in, both notes kept), green ones open > 2 h merged, the rest
  listed in the issue "PR guard" here. Read that issue at the morning check instead of polling PRs.
- `.github/actions/*` is used by every plugin's build.yml at `@stable`: try a change on DICHT with `@<branch>` first, then move `stable`.
- HANDOFF.md: written anew, at most 40 lines. What is done goes to HANDOFF-history.md.
- Save tokens: short outputs, nothing checked twice.
