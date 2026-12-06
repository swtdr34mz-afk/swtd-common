# swtd-common

Shared code for all swtdr34mz / SWTD AUDIO plugins. This repo is the one place where it is changed.

| File | What it is |
|---|---|
| `SwtdHelp.h` | Tooltips (`swtd::Tips`), the `?` button (`swtd::HelpButton`), `swtd::fitToScreen` and `swtd::ParamWatch` (display follows controller/automation moves), `swtd::ValueEntry` (Cmd/Ctrl-click a control and type its value) – the same in every plugin |

## How the plugins use it

Every plugin keeps a copy at `src/SwtdHelp.h`, so it builds on its own (no network, no submodule).
That copy must always equal the file here.

## Changing shared code

1. Change it here (PR in this repo).
2. Try it on **one** plugin first: copy the file over with `tools/sync.sh <plugin-folder>`, build, see it green.
3. Then roll it out to the other plugins the same way (one PR per plugin, note under `## Unreleased` in its CHANGES.md).

Never change one plugin's copy on its own.

## Check a plugin

`tools/sync.sh --check <plugin-folder>` prints `ok` or `differs`.
