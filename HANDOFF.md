# HANDOFF - swtd-common (2.1.2027)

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
- SwtdSlide.h (MPE slide) and SwtdTuning.h (MTS-ESP): HANDOFF-history.md, 25.12.2026.

## Open
- **ubuntu-22.04 ends on 17 April 2027** (GitHub, actions/runner-images#14254; trial outages 23 and 30 March, 6 and 13 April, 14:00 to 24:00 UTC).
  Nearly every plugin builds its Linux files on it, and without them no pull request turns green and no release is complete. To do before
  the middle of March: the Linux job on ubuntu-latest inside the container `ubuntu:22.04` (the files keep running on older systems;
  built on 24.04 they would want glibc 2.38). Try on DICHT, then packages of about 10; it changes workflows, so merging needs the owner's access.
- Deep scan (2.1.2027, homepage `tools/cpu/host/deep.cpp`, workflow `deep scan`): all 119 plugins, no crash. Found and open: see its README.
- Filter envelope's reach (28.12., README): released in 16 synths by the owner's decision, ReachTest ok on all of them. Not
  changed: PONYHOF, BRUTKASTEN, HARTERMIST, DOPPELKOPF, and every MPC version. The originals were not measured: when a
  recording shows that one does not open all the way, lower `more` in its dsp/EnvReach.h (saved sounds need a new conversion).
- MTS-ESP into the synths, GRAIN-PIANO-VST and HEULSUSE, REEVES first. New instruments from their first version on.
- Screen reader: #46 (hold), tried on HYDRATE.
- The plugins' automerge.yml / auto-release.yml: only DICHT calls the central ones (`tools/flow/`). The others after a clear yes,
  packages of about 10, T000R with `mac_always: true`.
- No submodule `common/` yet: the D4WN COLLECTION effects, D4WN, FR4NKY, DRECKSCHLEUDER, REPLIKANT, SCHALL-RAUM, TIMEZONE.

## Good to know
- GitHub's own token often cannot merge a pull request that changes a workflow ("without workflows permission"): merge it with the
  owner's access, after a yes.
- Windows runners have no `unzip` once the compiler's environment is set: fetch artifacts with `gh run download`.
- Link-time optimisation is most of a build's time, not compiling. A compile cache alone saved a quarter.
- Never `brew install` in an action: for the Intel Macs Homebrew has no ready-made programs any more and compiles them, 90 minutes long
  (25.12.: four plugins stood). A change to `.github/actions/quick`: the workflow `quick test` tries it on every runner.
- GitHub starts daily schedules up to six hours late.
