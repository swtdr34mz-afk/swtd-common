# HANDOFF – Sammel-PR 15.12.2026 (JUCE 8.0.15, mac-load, 0.0.0 guard, app icon, Ko-fi) – IN PROGRESS

- One PR per repo, branch `common/sammel-1215` (no Mac before the merge), label `hold` until Tom OKs the Ko-fi crops.
  Script: `tools/sammel.sh REPO` (clone to /home/claude/r/REPO, sammel_1215.py, common/ on main, CHANGES notes
  `<!-- no-announce -->`, PR + hold). Needs `add_repo REPO access=push` first.
- Ko-fi check: `tools/icon/kshot.py REPO` (Linux artifact -> screenshot, welcome card skipped), `kfind.py REPO...`
  (finds the button by template kofi_tpl.png, crop /tmp/k/REPO.png; the number is rough - LOOK at the crop),
  `kplace.py REPO kx ky d [side]` (nearest free place around the ?). Own place per plugin: `help.kofiSide(-1)`,
  `help.kofiNear(dx, dy)` (in ? diameters), `help.kofiAt(cx, cy)` - right after addAndMakeVisible(help).
- PLACING ? + Ko-fi (Tom 15.12.): with a graphic designer's eye, never just 'somewhere free'. The pair sits level
  with a neighbouring control (its centre line) and centred in the free space it uses (e.g. OASE: level with HOLD,
  midway between HOLD and the right edge). Symmetry first; send the crop, and the whole GUI when the place is new.
- Icon colours: `tools/icon/colours.txt` (one per plugin, add new ones there, no doubles).
- Pilot OBERBUERGERMEISTER #14 (branch sammel-1215, hold+mac): ? moved to 0.690, icon orange.
- Package 1 (PRs open, hold, crops + icons sent to Tom 15.12. evening): CRUISE #57 (kofiSide -1), DR34MLESS #58,
  HARTERMIST #57, HYDRATE #79 (kofiNear 0,1.25), JD-NEIN #66, Konsequent-37 #54, Matratze #25 (kofiAt left of preset),
  OASE #40 (kofiNear 3,0; no mac-load added - check), REEVES #81 (kofiNear 0,1.25).
- PEEK (PIPAPO): push refused for this session (GitHub app access) - do last / ask Tom.
- STAND 15.12. ~22:10: Paket 1-3 gemergt (SOLARIUM-23A #71 by hand: automerge on unlabel had an empty RUN id).
  FIKH-ST/GALA_SH-1T/YR-1998 made no release: sammel.sh had put the notes into the CHANGES intro (it matched the
  "## Unreleased" mention there) - fixed in sammel.sh (regex on the heading line), repos fixed by
  tools/fix_notes_1215.py in PRs FIKH-ST #42, GALA_SH-1T #56, YR-1998 #45 (common/notes-1215, automerge).
  Package 4 open with hold: COLLAPSE-VST #15, DAMPF #41, DRUMFRUIT #51, HD-0815 #30, HEXENKESSEL #46, MF-FRANZB-R #38,
  PILSNER-23 #31, SCHALL-RAUM #26, T000R #38, TIMEZONE #22 (no ?, Ko-fi by hand). Ko-fi fixed by hand (PILSNER kofiSide -1 left of SETUP, T000R 0.867, HEXENKESSEL 0.498,
  DRUMFRUIT bar buttons 50 left + kofiNear(-1.5,0), SCHALL-RAUM got the new SwtdHelp.h); icons remade with short names
  (colours.txt). Crops + icon sheet sent ~23:10. Next: Tom's OK -> unhold -> package 5. TIMEZONE: Ko-fi by hand later.
- Packages 2/3 icons may still carry full names (colours.txt had only package 1) - check with Tom.
- This session type: gh works only after add_repo REPO access=push (do NOT unset GH_TOKEN); branch delete is refused.
- Icon names: Tom wants short names (vowels out, or a short word he picks: SÜD, GEMEIN, LOVA, P6) - propose, show sheet.
- Lesson: an editor that sizes itself before addAndMakeVisible(help) never places the ? (SCHULTZ) - call resized() after.
- Packages left: PROBLEM-12 PROBLEM-6-VST SCHULTZ SUEDPOL-1A SUPER-GEMEIN SUPERLOVA
  TREEGONE ULIS-DMNA UNFASSBAR-M F1VE; 3: DOPPELKOPF DROHNE FIKH-ST GALA_SH-1T HOLYMOLY HOLZWEG SAUNA SOLARIUM-23A
  YR-1998 U-BOOT; 4: COLLAPSE-VST DAMPF DRUMFRUIT HD-0815 HEXENKESSEL MF-FRANZB-R PILSNER-23 SCHALL-RAUM T000R TIMEZONE;
  5: HERZRASEN GELENKBUSFAHRER KIRRE BA-55-VST FR4NKY DAUERWELLE DRECKSCHLEUDER + SWTD tools. 16 have no ? (Ko-fi
  needs a place by hand): BR41NROD CL0N3 D4WN GELENKBUSFAHRER KIRRE M1CR0 PUMP3 R3PL1C4 R3W1ND SL1D3 SUPER-GEMEIN
  SYNC0P T0X1C TIMEZONE V0LN4 V0LT.
- Then by hand: toggle fix (template SUPER GEMEIN #38), resonance whistle (template PROBLEM-6-VST #97; list in the
  Wochenplan item sammel-pr-1215), HEXENKESSEL encoder hitTest. At the end ONE Discord post.

# HANDOFF – plugins use swtd-common as a submodule (14.12.2026)

- All 46 plugin repos have swtd-common as the git submodule `common/` (pinned); their old copies are one-line forwards
  (`#include "../common/..."`), CI checks the submodule out. Pilot F1VE #71, then packages of ~10 on `common/use-submodule`.
- Before: the copies had drifted (SwtdHelp.h 6 versions, SwtdRemote.cpp 4, SwtdMidiLearn.h 3, SwtdLink.h 2). What only lived
  in plugins was brought here first: readable tooltip size (#40), FL Studio close wakes the remote (#40), newest SwtdLink.h (#41).
- Script: tools/use_common.py (idempotent). Lessons: the MPC build flattens dsp/ - there the shared plain-C headers stay real
  copies at common/'s state (SCH1T, HARTERMIST: swtd_vcm.h); PIPAPO's CI copy check now checks the forward; pluginval can
  segfault by itself at the end of its fuzz test (DOPPELKOPF: passed on rerun); H4ND/T0X1C (older auto-merge.yml) need the
  label `mac` to merge.
- From now on: change shared code HERE, then move the submodule in the plugins (`git -C common checkout <commit>`, commit,
  PR on a `common/...` branch, packages of ~10). No more tools/sync.sh copying.
- Open: AnalogOut.h (6 repos, 3 versions) and SwtdHw.* (4 repos) are not in this repo yet; T0X1C sequencer lock (plan only);
  full NaN reset outside F1VE.

# HANDOFF – code review fixes (14.12.2026)

- Source: external code review (Simon). Fixes in this repo: PR #33 (remote `lastSeq` under lock, lockout per address,
  key from std::random_device, server start 2 s after the instance is made; SwtdMidiLearn: host calls on a 30 Hz
  message-thread timer with begin/endChangeGesture).
- Scripts (in the session's /home/claude/tools, lost with it; rebuild from this list if needed):
  common_fix.py (remote + midi learn + deferred start, patches each copy by pattern, idempotent),
  proc_fix.py (applyProgram/applyPatch: params first, pendingSet last; processBlock try-lock; mpeHeld reset at
  allOff/panic/prepare; state: programName + clamp), fx_fix.py (delay lines: O(1) clear via fill counter, 2 variants),
  kbd_fix.py (drop keyboardState.processNextMidiBuffer where no editor uses it), pr.sh (branch fix/review-1412, notes, PR).
- Test repo F1VE #70 (also: NaN recovery in the engine, sequence saved as numbers with version 2, tests/proc_tests.cpp).
  Targeted: REEVES #76 (COMPARE crash), HYDRATE #74 (static qmap -> member, live wave atomics, reverse delay bound),
  TREEGONE #62 (clearImported index), SOLARIUM-23A #68 (split outputs NaN guard).
- Rollout DONE (14.12.2026, 17:50): all 40 PRs merged in 39 repos, releases complete (Win/Mac/Linux); joint Discord
  post announcements/2026-12-14-stability-update.md (homepage #148, channel vst). Lesson: mpe reset after a brace-less
  if/else broke 3 repos (caught before merge) - check braces when inserting lines by script. Next shared fixes: branch
  `common/...` (no Mac before the merge).
- Not done (bigger, own task): swtd-common as submodule/FetchContent instead of copies; editor files split up;
  NaN engine reset and versioned sequence outside F1VE; preset scan still in the constructors.

# HANDOFF – Legacy presets came back (14.12.2026) – DONE

- DONE 14.12. 17:52: all 42 plugins released with the fix (Mac/Win/Linux complete), joint Discord post sent
  (homepage announcements/2026-12-14-legacy-presets.md). Release upload is `gh release upload` in all 42 repos;
  rule common/ = no Mac before merge is in all repos except T000R. New plugin repos: run tools/no_mac_premerge.py
  and tools/plain_release_upload.py once.

- Release Mac upload refused for 7 releases (403 'update a release' from softprops/action-gh-release, which edits the
  whole release before uploading). Fix: `tools/plain_release_upload.py` -> plain `gh release upload` (adds files only).
  Applied in FIKH-ST SCHALL-RAUM TIMEZONE PROBLEM-12 OBERBUERGERMEISTER UNFASSBAR-M HD-0815 (PRs common/mac-download,
  new patch releases). If it works there: roll out to all plugin repos (direct push to main, CI only).

- Bug (zappadave, Discord): moved/deleted presets (Legacy) came back on every start. Cause: `SwtdFolder.h` `of()`
  copied everything the main folder lacked from the old Documents/AppData folder on EVERY start. Fix (#30): once only,
  mark `.old-folders-merged`; a main folder that exists already is just marked (it was filled before).
- Rollout, one PR each, branch `fix/legacy-comes-back`, notes `<!-- no-announce -->`: ALL 42 PRs opened (14.12.):
  F1VE #68 (test); package 1 CRUISE DR34MLESS HARTERMIST HYDRATE JD-NEIN KIRRE Konsequent-37 Matratze OASE PIPAPO;
  package 2 PROBLEM-12 PROBLEM-6-VST REEVES SCHULTZ SUEDPOL-1A SUPER-GEMEIN SUPERLOVA TREEGONE ULIS-DMNA UNFASSBAR-M;
  package 3 DOPPELKOPF DROHNE FIKH-ST GALA_SH-1T HOLYMOLY HOLZWEG OBERBUERGERMEISTER SAUNA SOLARIUM-23A YR-1998;
  package 4 (11:18) COLLAPSE-VST DAMPF DRUMFRUIT HD-0815 HEXENKESSEL MF-FRANZB-R PILSNER-23 SCHALL-RAUM T000R TIMEZONE U-BOOT.
  Open: check that all merged/released; red builds fix on the same branch.
- At the end: ONE joint Discord post (homepage announcements/, workflow "Discord post", channel vst).

# HANDOFF – VCM and CLAP rollout (10.12.2026)

## State
- `swtd_vcm.h` (this repo) is in 10 synths, each as `dsp/swtd_vcm.h` (or in the engine folder):
  TREEGONE, problem-6-vst, JD-NEIN, GALA_SH-1T, KIRRE, HARTERMIST, SUPER-GEMEIN, HYDRATE, OASE, Matratze.
  All merged and released. ULIS-DMNA (HERRIN) has no VCM: VOICE VARIATION already does it.
- How it is wired everywhere: a global APVTS parameter `vcm` (0..100 %, default 0, not part of a patch),
  handed to the engine at the start of every processBlock; menu submenu "VCM (each voice its own character)",
  items 900100..900104. Each engine has a test: off unchanged, on different, repeatable.
- CLAP (clap-juce-extensions, pinned commit 1a1f724153f7fe9960804b045d8d708f3eb29ac3; tag 0.26.0 fails with JUCE 8)
  is in those 10 plus ULIS-DMNA: .clap in the Windows/Linux zips and the Mac pkg (/Library/Audio/Plug-Ins/CLAP).
- One joint Discord post went out on 10.12. (homepage announcements/2026-12-09-vcm-clap.md); all repo notes were
  `<!-- no-announce -->`.

## Lessons
- MPC builds copy a fixed file list (`mpc/build.py`): a new header must be added there too.
- The label `mac` set by automerge with GITHUB_TOKEN starts no new build. Fix: build.yml WANT_MAC also true for
  `github.event.pull_request.head.repo.full_name == github.repository` (done in KIRRE, JD-NEIN, HD-0815, Matratze,
  OASE, SUPER-GEMEIN; p0rt4l PR #25 waits for the label `automerge`). Other repos: check when a PR hangs without Mac.

## Open
- p0rt4l PR #25 (Mac fix): green, needs the label `automerge` or a manual merge.
- Other synths without VCM (PIPAPO, REEVES, F1VE, PROBLEM 12, YR-1998, DR34MLESS, SUPERLOVA, UNFASSBAR M,
  SÜDPOL 1A, ARIA …) only if asked.

# HANDOFF – shared stereo delay (10.12.2026)

- `swtd_delay.h` (plain C, header only): STEREO / PING-PONG / PONG-PING, the right side's time as a ratio of the
  left (R = L, 3/4, 2/3, 1/2, 1/3, 1/4, 4/3, 3/2, 2x), MONO. Per-sample `swtd_delay_tick` gives the wet signal only;
  each plugin keeps its own mix and level. Wish of MichealW (Discord, 2.12.).
- Test repo: KIRRE PR #27 (old patches sound the same; new params `dl_rtime`, `dl_mono`; on the FADERS page).
- KIRRE released with it (10.12.). No separate rollout round: take the delay along whenever one of these synths is opened
  anyway (synth pass, facelift), and only if it has a simple delay: JEIN, SUEDPOL 1A, SUPERLOVA, UNFASSBAR M, HERRIN,
  SUPER GEMEIN, HARTERMIST, DURST, OASE, SCHULTZ (Poly Evolver from the start, if it gets a delay).
  NEVER in: PROBLEM 6, REEVES, PROBLEM 12, F1VE, CRUISE (ARIA), MATRATZE, TREEGONE, DR34MLESS, SOLARIUM-23A,
  KONSEQUENT 73, PIPAPO, SCH1T, YR-1998, FIKH-ST, DROHNE, COLLAPSE (decided 10.12.).
  Panel controls stay; the extra options go to a fader page or a small "DLY" pop-up.
- `tools/sync.sh` now finds the plain-C headers wherever a plugin keeps them.

# HANDOFF – preset folders (11.12.2026)

- `SwtdPresets.h`: `scan()` reads the user preset folder with subfolders (any depth) as categories, loose first,
  Legacy last; `addGrouped()` puts each category in its own submenu. Wish/bug from zappadave (Discord).
- In 25 synths, one PR each ("Preset folders: subfolders show up as categories"): F1VE #49 (test), TREEGONE, PROBLEM 6
  (P6 LIBRARY stays apart), REEVES/PROBLEM 12/SCHULTZ (had one level of banks already, now any depth), PIPAPO, JEIN,
  SCH1T, KIRRE, HARTERMIST, SUPER GEMEIN, DURST, OASE, MATRATZE, HERRIN, YR-1998, DR34MLESS, SUPERLOVA, UNFASSBAR M,
  SÜDPOL 1A, CRUISE, KONSEQUENT 73, SOLARIUM-23A, DROHNE. Notes `<!-- no-announce -->`; one joint post
  (homepage announcements/2026-12-11-preset-folders.md) went out.
- Not done: FIKH-ST (no user presets), HOLYMOLY (repo still empty: build it in from the start), MPC builds (own preset lists).

## CPU pass (11.12.2026)

Measured (cloud core, about half on a desktop PC), engine only:
- Real presets: DURST avg 8 % / max 15 % (8-note chord); SUPER GEMEIN and HERRIN heaviest preset ~25 % at HIGH (2x inside, ECO exists).
  The 79 % for DURST was a stress patch (all four mutants on STACK, 16 voices). REEVES/PIPAPO 25 % = 16-voice full load.
- Idle (no note) before the pass: TIMEZONE 8 %, HERRIN 1.9 %, SUPER GEMEIN 1.6 %, MATRATZE 0.5 %, the others <= 0.2 %.

Done (PRs, one collected Discord post `announcements/2026-12-11-cpu-pass.md`):
- HYDRATE #59: panel redrew the whole window every frame while playing -> only displays/LEDs (pixel-identical; `HydrateShot --perftest`)
- SOLARIUM-23A #58: plate editor repainted 15x/s for nothing
- TIMEZONE #16, SUPER-GEMEIN #32, ULIS-DMNA #44: silence gate (no input/voice/key/arp, output < -120 dB for 0.5 s -> skip) and,
  in the synths, parameter smoothing stops once converged. Demo WAVs bit-identical; each demo has an idle test now.

Checked and fine: GUI repaint pattern in all other plugins; denormal guard everywhere; FX early-outs (KIRRE, SUPERLOVA); compiler
flags (-fno-math-errno etc.) give nothing measurable.

Open:
- MATRATZE idle 0.5 %: no silence gate on purpose (a patched LFO may open the VCA again without a key)
- Bigger engine gains would need SIMD across voices/sisters (DURST evalChain STACK, SUPER GEMEIN SUPER mode) - only if users complain
- The silence gate + smoothing stop are the pattern for every new synth (same idea in other engines with per-sample all-parameter smoothing)

## AnalogOut.h and SwtdHw (14.12.2026)
- `AnalogOut.h` (the output guard: warmth, NaN guard, limiter) is here; F1VE's version holds every change (`warm`
  parameter, `tookNaN()`), both with defaults, so older callers behave as before. In the plugins it sits in `dsp/`, which
  the MPC build flattens: there it stays a real copy, and `tools/use_common.py` keeps it at common's state.
- `swtd-hw/SwtdHw.{h,cpp}` (the hardware link) is here; the plugins forward to it. Each plugin keeps its own
  `swtd-hw/synths/*.json` (the synth it is modelled on).
