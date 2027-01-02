# swtd-common

Shared code for all swtdr34mz / SWTD AUDIO plugins. This repo is the one place where it is changed.

| File | What it is |
|---|---|
| `SwtdHelp.h` | Tooltips (`swtd::Tips`), the `?` button (`swtd::HelpButton`), `swtd::fitToScreen` and `swtd::ParamWatch` (display follows controller/automation moves), `swtd::ValueEntry` (Cmd/Ctrl-click a control and type its value) – the same in every plugin |
| `SwtdPicture.h` | Windows' CPU load: the window in software (`swtd::SoftWindow`, a member of the editor) together with kept pictures in main memory (`swtd::picture`, `swtd::soft`); `swtd::Settle`: a panel's picture made anew only once a resize has come to rest |
| `SwtdFolder.h` | Where a plugin keeps the player's files: `swtd::folder::of("NAME")` = Documents/swtdr34mz/NAME (AppData when Documents is blocked); an old Documents/NAME moves in by itself, once |
| `SwtdDrag.h` | The pattern out of a sequencer into the DAW: two keys, WAV and MIDI (`swtd::drag::Key`), the plugin fills a `Take`. Files in Music/swtdr34mz/NAME/Drags. In PONYHOF and U-BOOT; DAMPF and DRUMFRUIT have older copies of their own |
| `SwtdWelcome.h` | The first start of a synth (`welcome::firstRun`, `welcome::Card`): a new player gets a one-time welcome card (an instrument to learn: INIT PATCH, three SIGNATURE sounds, share on Discord); a player who had the plugin before gets the old factory bank kept as their own programs. Template: F1VE 1.10 |
| `SwtdToggle.h` | The miniature toggle switch (`swtd::ToggleSheet`): one modelled 3D lever for all plugins, up / down / left / right / middle, in two finishes (`toggle/toggle-dark.png`, `toggle/toggle-chrome.png` go into the plugin's binary data; model: `toggle/toggle.c`) |
| `SwtdBreath.h` | BREATH for wind instruments: what blows (`swtd::Breath`): AUTO, aftertouch, or one CC that alone goes from silence to full, with Learn; kept with the project, no parameter. The switch on the panel: `swtd::BreathKey`, the plugin only draws it. The wiring stands at the top of the file, the test is `tools/breath_test.h`. In the eight wind instruments from 1.1.2027 on; TRAUERKLOSS, where it comes from, still has its own |
| `SwtdLink.h` | SWTD Link: a drum machine writes its voices (name, MIDI note, knob names) and the playing pattern into its saved state; a host (D4WN) reads them and plays the machine from its own step rack (`swtd::link::write` / `read`). Which patterns are free for a host: `taken()`; StandardTest checks it on every machine (group `link`) |
| `card/` | The plugin's card (`swtd-card.json`): what a plugin is, read by D4WN - shelf, colours, code, pitch bend, tip. Format and template: `card/README.md`; `tools/card.cmake` checks it and puts it into the VST3, by itself through `standard.cmake` |
| `swtd_vcm.h` | VCM (Voice Component Modeling): every voice its own small, fixed deviations (pitch, cutoff, resonance, envelope times, level), one amount 0..1 (0 = off), plain C – for C engines and C++ alike |

## How the plugins use it

Plugins use this repo as the git submodule `common/`. A few still keep copies in `src/` (`tools/sync.sh`); those must
always equal the files here. Never change one plugin's copy on its own.

## Changing shared code

1. Change it here (PR in this repo, it lands on `main`).
2. Try it on **one** plugin: move its `common/` to that commit, see the build green, look at the picture if the GUI changed.
3. Move the branch `stable` to it: `git push origin <commit>:stable` (only forward, never forced).
4. Done. `common bump` moves up to 10 plugins a night to `stable`, each as a small PR that its build checks.

## Branch stable

What every plugin may take without a person looking at it. Two things follow it:

- **common/ in the plugins** (`tools/common_bump.py`, workflow `common bump`): no release of its own, the step travels with
  the plugin's next update. Urgent fix: run the workflow by hand with `repos` and `note` (a line for CHANGES.md, with
  `<!-- no-announce -->`), then those plugins get a release. It stops when 3 of its PRs are red.
  Off switch: disable the workflow `common bump`.
- **automerge and auto release** (`plugin-automerge.yml`, `plugin-auto-release.yml`): a plugin's own two files only call
  these, so a fix in the flow needs no PR per plugin. Callers: `tools/flow/`.

## Quick builds and Linux packages (`.github/actions`)

One place for all plugins, used by their build.yml at `@stable`:

- `quick` before configure and `quick-keep` after the build, in pull requests and test versions only: what was compiled once is
  taken over from the newest pull request build (30 days), and there is no link-time optimisation. A release is built as always.
  DICHT: Windows 2 minutes instead of 8, the Mac 1 instead of 5.
- `apt`: the Linux packages, with a time limit and three tries.
- `linux-box`: the Linux builds run in a container with Ubuntu 22.04 (`container: ubuntu:22.04`, first step of the job), so the files keep
  working on older systems whatever machine GitHub has. `tools/linux_box.py <plugin-folder>` puts it into a build.yml.

A new plugin gets both with the workflow `quick rollout` (`repos`: its name). It leaves a build.yml of another form alone and says so.

## Check a plugin

`tools/sync.sh --check <plugin-folder>` prints `ok` or `differs`.

## VCM in a synth (the template: DR34MLESS 2.0)

1. `tools/sync.sh <plugin-folder>` copies `swtd_vcm.h` to `src/`.
2. The engine: a parameter `VCM` (0..1, default 0, saved with the patch), cards `swtd_vcm_card_t vcm[voices][parts]`,
   `swtd_vcm_make(...)` with `swtd_vcm_seed("<slug>")` whenever the amount changes; per voice and part add `cents` to
   the pitch, `cutoff`/`cutoff2` (octaves) to the filters, `reso` to the resonance, run the envelopes with
   `dt / env`, multiply the level by `level`.
3. The control: a knob where the voice settings are (or the settings menu), text `0 %` .. `100 %`, `0 % = OFF`.
4. The SIGNATURE patches use it; old patches and sessions load with 0 (they sound as before).

## The filter envelope's reach (`SwtdReach.h`, `SwtdReachXml.h`)

First the original: does ENV AMOUNT at its end open a shut filter there? If it does not, the plugin does not either (the
Minimoog's contour is 4 octaves wide by its data sheet: PONYHOF stays as it is; BRUTKASTEN, HARTERMIST and DOPPELKOPF are
tuned to recordings and stay until a recording says otherwise). Only where the original opens all the way: a new synth gives
the envelope the cutoff's whole range plus a little. An existing one: `dsp/EnvReach.h` with its numbers, `swtd_reach_more()`
where the envelope meets the cutoff, and the project and preset hooks. Measure: `tools/env_reach/`. Old projects:
`tools/reach_test.cpp` (`-DSWTD_REACH=ON`).

## The `?` button in a plugin

`help.withZoom()` (plugins with section zoom), `help.onChange = [...]` to show or hide the zoom tabs at once, and in
`resized()` `help.placeBesidePhone(phoneBoundsInPanel, panelW, panelH)` - or `help.placeCorner()` without PHONE.

## Stems (SwtdStems.h)

The STEMS key of the drum machines: every track as its own WAV, all the same length from the first beat on, plus the whole mix, in
`Documents/swtdr34mz/<PLUGIN>/Stems`. A second, unseen copy of the plugin plays the pattern (at least 8 bars, or the song once); the
open one stays as it is. The processor is a `swtd::stems::Host` (`stemJob`, `stemSetup`), the panel holds a `swtd::stems::Key` -
after the member `proc`, never before it. Model: HEXENKESSEL. Test: `-DSWTD_STEMS=ON`, target `StemsTest`; `STEMS_SHOT=x.png` only
draws the window.
