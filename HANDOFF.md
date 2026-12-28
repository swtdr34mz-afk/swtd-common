# HANDOFF - swtd-common (25.12.2026)

Older rounds, with their lessons: `HANDOFF-history.md`. Read it only when you touch the same thing.

## What runs by itself
- `common bump` (nightly): moves `common/` in up to 10 plugins to the branch `stable`. Skips a plugin somebody works on.
- `standard scan` (nightly, "Night check"): the standard's test on the next 14 plugins, everyone about once a week. Findings: issue
  "Night check". What is meant to be so: `MEANT` in `tools/night_check.py`. A plugin that does not build is red (until 25.12. it was
  green and nobody saw that nothing had been checked).
- `pr guard` (every hour on paper, GitHub leaves out more than half; the morning message starts it itself): stuck pull requests, issue "PR guard". The owner gets both issues in the morning message.
- `.github/actions/quick`, `quick-keep`, `apt` at `@stable`, used by the plugins' build.yml: README, "Quick builds".

## State
- The plugin's card (25.12.): `card/README.md`, `tools/card.cmake` (through `standard.cmake`), test `tools/card_test.sh`. D4WN reads it from 10.5 on. A plugin's pull request without
  a card goes red as soon as its `common/` has this; branches `common/...`, releases and the night check only warn. No round: each plugin with its next normal update.
- Quick builds: put into the plugins on 25.12. by the workflow `quick rollout` (branch `common/quick-build`, no release, no post).
  Which ones lack it: run it again, it leaves the others alone and names the rest.
- D4WN, R3PL1C4, M1CR0 and CL0N3 have a build.yml of another form: done by hand on 25.12. D4WN keeps its own cache step (700 MB, 7 days)
  and compiles with /Z7 instead of /Zi in a quick build (ccache cannot keep /Zi).
- SwtdSlide.h (MPE slide): in all 22 synths that need it. The ids of its menu must be free: 900100 belongs to VCM in some of them, use
  900200 (JEIN, SCH1T, TREEGONE had both on the same ids).
- SwtdTuning.h (MTS-ESP): in the six acoustic instruments. Test: `tools/tuning_test.cpp`, target `TuningTest`.

## Open
- Filter envelope's reach (28.12., README): 16 synths have the longer reach ready on the branch `common/env-reach`, not merged,
  TREEGONE #89 with `hold`. Merge one only when its original is known to open all the way. Not to be changed: PONYHOF,
  BRUTKASTEN, HARTERMIST, DOPPELKOPF. ReachTest (old projects) was run on TREEGONE and SCH1T only: run it before each merge.
- MTS-ESP into the synths, GRAIN-PIANO-VST and HEULSUSE, REEVES first. New instruments from their first version on.
- Screen reader: #46 (hold), tried on HYDRATE.
- The plugins' automerge.yml / auto-release.yml: only DICHT calls the central ones (`tools/flow/`). The others after a clear yes,
  packages of about 10, T000R with `mac_always: true`.
- No submodule `common/` yet: the D4WN COLLECTION effects, D4WN, FR4NKY, DRECKSCHLEUDER, REPLIKANT, SCHALL-RAUM, TIMEZONE.

## Good to know
- GitHub's own token often cannot merge a pull request that changes a workflow ("without workflows permission"): merge it with the
  owner's access, after a yes.
- The scan needs every `tools/*_test.cpp` that `standard.cmake` names.
- Windows runners have no `unzip` once the compiler's environment is set: fetch artifacts with `gh run download`.
- Link-time optimisation is most of a build's time, not compiling. A compile cache alone saved a quarter.
- Never `brew install` in an action: for the Intel Macs Homebrew has no ready-made programs any more and compiles them, 90 minutes long
  (25.12.: four plugins stood). A change to `.github/actions/quick`: the workflow `quick test` tries it on every runner.
- GitHub starts daily schedules up to six hours late.
