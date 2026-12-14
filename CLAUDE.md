# swtd-common – rules

- This repo is the source of the shared plugin code (`SwtdHelp.h`, the phone remote `swtd-remote/`). Plugins hold copies in `src/`.
- Change it here first, then try it on one plugin repo (build green), then roll out with `tools/sync.sh`.
- Rollout PRs of such a tested change: branch name `common/...` -> build and merge WITHOUT the Mac (scarce runners); the
  Mac still builds on every release. Label `mac` forces it. Set up in all plugin repos by `tools/no_mac_premerge.py`
  (14.12.2026; T000R not: it builds the Mac always). New plugin repos: run it once.
- Plugins use this repo as the git submodule `common/` (tools/use_common.py, 14.12.2026): their old copies are one-line
  forwards. A fix here reaches a plugin by moving its submodule (`git -C common checkout <commit>`) in a `common/...` PR.
- Keep it header-only and free of plugin-specific names; a plugin passes its slug/texts in.
- Pull requests merge by themselves (.github/workflows/automerge.yml); the label `hold` stops that.
- Save tokens: short outputs, nothing checked twice.
