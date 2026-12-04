# swtd-common – rules

- This repo is the source of the shared plugin code (`SwtdHelp.h`, the phone remote `swtd-remote/`). Plugins hold copies in `src/`.
- Change it here first, then try it on one plugin repo (build green), then roll out with `tools/sync.sh`.
- Keep it header-only and free of plugin-specific names; a plugin passes its slug/texts in.
- Pull requests merge by themselves (.github/workflows/automerge.yml); the label `hold` stops that.
- Save tokens: short outputs, nothing checked twice.
