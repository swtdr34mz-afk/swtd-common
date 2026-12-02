# swtd-common – rules

- This repo is the source of the shared plugin code (`SwtdHelp.h`). Plugins hold copies in `src/`.
- Change it here first, then try it on one plugin repo (build green), then roll out with `tools/sync.sh`.
- Keep it header-only and free of plugin-specific names; a plugin passes its slug/texts in.
- Save tokens: short outputs, nothing checked twice.
