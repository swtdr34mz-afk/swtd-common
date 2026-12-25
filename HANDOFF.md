# HANDOFF - swtd-common (25.12.2026)

Older rounds, with their lessons: `HANDOFF-history.md`. Read it only when you touch the same thing.

## What runs by itself
- `common bump` (nightly): moves `common/` in up to 10 plugins to the branch `stable`. Skips a plugin somebody works on.
- `standard scan` (nightly, "Night check"): the standard's test on the next 14 plugins, everyone about once a week. Findings: issue
  "Night check". What is meant to be so: `MEANT` in `tools/night_check.py`. A plugin that does not build is red (until 25.12. it was
  green and nobody saw that nothing had been checked).
- `pr guard` (every 3 hours): stuck pull requests, issue "PR guard". The owner gets both issues in the morning message.
- `.github/actions/quick`, `quick-keep`, `apt` at `@stable`, used by the plugins' build.yml: README, "Quick builds".

## State
- Quick builds: put into the plugins on 25.12. by the workflow `quick rollout` (branch `common/quick-build`, no release, no post).
  Which ones lack it: run it again, it leaves the others alone and names the rest.
- R3PL1C4, M1CR0 and CL0N3 have a build.yml of another form: by hand, with their next update. D4WN too (its Mac part takes 19 min).
- SwtdTuning.h (MTS-ESP): in the six acoustic instruments. Test: `tools/tuning_test.cpp`, target `TuningTest`.

## Open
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
