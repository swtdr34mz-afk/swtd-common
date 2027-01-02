# HANDOFF - MTS-ESP: the plugins follow M1CR0's scale (24.12.2026)
- New: `SwtdTuning.h`, a header-only MTS-ESP client (loads ODDSound's libMTS if it is installed, otherwise nothing happens). In the
  processor: `tuning.update()` once per block, `tuning.skips(note)` at note-on, `tuning.semis[note]` added to the key's pitch, all the time.
- New: `tools/tuning_test.cpp`, target `TuningTest` (built with `-DSWTD_STANDARD=ON`): the test is the master itself, through the real library,
  and measures every preset. CI fetches the Linux library first (see HEILANDZACK `build.yml`).
- In: HEILANDZACK, PUSTEKUCHEN, HEISSE-LUFT, HEILIGS-BLECHLE, FLUEGELSCHLAG, NACHTEULE. Every key keeps its own offset, held notes follow.
- Next: the synths, GRAIN-PIANO-VST and HEULSUSE; KAVIAR, WUESTENWIND, TRAUERKLOSS, ZUPFKUCHEN, SAITENSPRUNG from their first version on.
- Not in: tables per MIDI channel (more than 128 keys), MTS as SysEx.

# HANDOFF – Branch stable (23.12.2026)
- Neu: Branch `stable`, nächtlicher Lauf `common bump`, zentrale Abläufe `plugin-automerge.yml` / `plugin-auto-release.yml`
  (README, "Branch stable"). Pilot: DICHT.
- Offen: die übrigen Plugins auf die zentralen Abläufe umstellen (`tools/flow/`), erst nach Freigabe, Pakete à ~10. T000R mit `mac_always: true`.
- Offen: Repos ohne Submodul common/ (FX-Reihe, D4WN, FR4NKY, DAUERWELLE, DRECKSCHLEUDER, REPLIKANT, SCHALL-RAUM, TIMEZONE).

# HANDOFF – Randprüfung der Klickflächen (22.12.2026)
- `tools/standard_test.cpp`, Gruppe `edge`: liegt die Klickfläche (hitTest) einer Step-, Pad- oder Reglertaste auf der des Nachbarn
  gleicher Art, wird der Test rot (Fall HERZRASEN: der rechte Rand von Step 1 traf Step 2). An HEXENKESSEL geprüft: heil = ok,
  hitTest entfernt = 41 Treffer. Gewollte Überlappung (z. B. schwarze Klaviertasten): `STD_NOEDGE="Klassenname"`.
- Sieht nur echte Komponenten. Panels, die alles selbst zeichnen (DURST), brauchen eine eigene Prüfung wie HERZRASEN `Panel::overlaps`.

# HANDOFF – Standard-Test für jedes Plugin (22.12.2026)
- Neu: `tools/standard_test.cpp` + `tools/standard.cmake`: hängt sich an das fertige Plugin (kein plugin-eigener Code) und prüft Startwerte,
  Stille und Last im Leerlauf, Projekt-Rückkehr, Fenstergröße; findet jeden Regler durch Ausprobieren und prüft: ein Ziehen = eine
  Automations-Geste, Rechtsklick verstellt nichts und fragt nach dem Host-Menü. Dauert ca. 30 s.
- Einbau: `include(common/tools/standard.cmake)` ans Ende der CMakeLists.txt, bauen mit `-DSWTD_STANDARD=ON`, Ziel `StandardTest`,
  starten mit frischem HOME unter xvfb-run. `STD_SKIP` / `STD_NOMENU` für gewollte Ausnahmen, `STD_SHOT="bild.png,breite,programm"` macht ein sauberes Bild.
- `SwtdGesture.h`: gestureTouch vergaß eine Geste nicht, wenn das Fenster in den 350 ms danach zuging - spätere Gesten auf
  diesem Parameter kamen dann nie beim Host an. Kommt beim nächsten Submodul-Schritt in jedes Plugin.
- Drin: die elf Drum-Machines (HERZRASEN und DIGGATONI haben eigene Tests im Snapshot). Nächster Schritt: die Synths.

# HANDOFF – Eingaben-Audit 18.12.2026 (abends) – Gesten/Mausrad/Phone-Remote
- Anlass: Review bei BRUTKASTEN, Leitfaden swtd-eingaben-audit.md (Prüfliste A–G).
- common/: neues `SwtdGesture.h` (#80, #81): gestureBegin/End zählen pro Parameter (nur das äußere Paar geht an den Host,
  ein zusätzliches End wird ignoriert), gestureTouch für Bewegungen ohne Maus-hoch (Ende nach ~350 ms Ruhe), wheelSteps
  (Mausrad: 1 Schritt pro Raste, Trackpad aufsummiert, Trägheit ignoriert). MIDI Learn schließt die Geste eines neu
  gelernten CC (#79); Phone-Remote: seq auch auf default/HOLD, wartendes 35-ms-Paket vorher raus, seq pro Phone (#79).
- Plugins: Branch `common/gestures-1218`, Werkzeug /home/claude/tools/gest.py (nur Sitzung): ersetzt alle
  begin/endChangeGesture in src/ durch swtd::gestureBegin/End, in mouseWheelMove gestureTouch + wheelSteps, K1-Knopf
  `if (target && !stepped)` im mouseUp -> `if (target)`; lokale Remote-Kopien gepatcht. Lokal syntaxgeprüft gegen JUCE 8.0.15.
- NICHT umgestellt (eigene Chats, heute in Arbeit): BRUTKASTEN, PONYHOF, PROBLEM-10, STABLO9000, D4WN – deren Chats
  übernehmen SwtdGesture.h selbst (steht im Plugin-Standard). Ohne Gesten-Code: SZPIEG, PROBLEM-6-VST (Attachments).
- Offen (Bewertung, kein Code): F (Doppelklick nach mouseDown-Aktion) und E (gleicher Wert pro Pixel) nur gemeldet.
- Neue Plugins: Gesten nur über swtd::gestureBegin/End/Touch, Mausrad über swtd::wheelSteps.

# HANDOFF – Sammel-PR 16.12.2026 (late morning) – Ko-fi
- Notes bug (17 repos) fixed and released (packages 1+2). Posts sent (homepage #165): M1CR0+R3PL1C4 1.1.1 joint post
  (as asked), and the Ko-fi post (buttons in 12 plugins + cup with a rim).
- Ko-fi button now in its own header SwtdKofi.h (swtd-common #72; SwtdHelp.h includes it); tools without common/ hold a
  copy. Buttons added + checked in real builds: KIRRE TIMEZONE SUPER-GEMEIN BR41NROD CL0N3 M1CR0 PUMP3 R3PL1C4 R3W1ND SL1D3
  SYNC0P T0X1C V0LN4 V0LT (all released). M1CR0/R3PL1C4 build.yml now skip the Discord post on <!-- no-announce -->.
- DONE 16.12. ~13:30: cup with a rim is in EVERY plugin repo (packages 2-6; local copies SCHALL-RAUM DAUERWELLE
  DRECKSCHLEUDER FR4NKY now include SwtdKofi.h). OPEN only: effect AUs fail mac-load "Component Version -50"
  (TIMEZONE, DRECKSCHLEUDER, SCHALL-RAUM; downloads complete) - Wochenplan 17.12.
- (history) Cup with a rim (common/ -> 637feca) rolled out: packages 2+3 done; package 4 was (branch common/kofi-rim):
  OBERBUERGERMEISTER #15 Konsequent-37 #58 Matratze #26 GALA_SH-1T #57 FIKH-ST #43 YR-1998 #46 U-BOOT #12 HOLZWEG #14
  HOLYMOLY #20 SAUNA #16. NEXT packages 5/6: DROHNE DOPPELKOPF SOLARIUM-23A COLLAPSE-VST DAMPF DRUMFRUIT HD-0815
  HEXENKESSEL MF-FRANZB-R PILSNER-23 T000R HERZRASEN GELENKBUSFAHRER BA-55-VST; local SwtdHelp copies (SCHALL-RAUM
  DAUERWELLE DRECKSCHLEUDER FR4NKY) need SwtdKofi.h copied + SwtdHelp copy updated. No extra Discord post (already said).
- TIMEZONE mac-load (auval "Component Version -50") red since v0.1.13 - not from the Ko-fi change; in the Wochenplan 17.12.
- Scripts: /tmp/kf/prshot.sh (PR Linux artifact -> screenshot), /tmp/kf/kofi.py (cup render) - session only.

# HANDOFF – Sammel-PR 16.12.2026 (morning)

- Notes bug of the 15.12. rollout (notes above "## Unreleased" -> no release) found in 17 repos. Package 1 (HARTERMIST
  HYDRATE CRUISE OASE ULIS-DMNA PROBLEM-12 TREEGONE SCHULTZ SUPERLOVA, branch common/notes-1215) merged + released, all
  files. Package 2 (F1VE #76 PROBLEM-6-VST #100 REEVES #85 SUPER-GEMEIN #45 UNFASSBAR-M #50 SUEDPOL-1A #60 JD-NEIN #67
  DR34MLESS #59, branch common/notes-kofi) open: also moves common/ to main (Ko-fi cup). Check merged + releases complete.
- Ko-fi cup with a rim (variant A chosen): swtd-common #70, tested on F1VE #75 (looks right). OPEN: roll the submodule
  move out to every other plugin repo (packages of ~10, branch common/kofi-rim, note `<!-- no-announce -->`); repos with a
  local SwtdHelp.h copy (SCHALL-RAUM DAUERWELLE DRECKSCHLEUDER FR4NKY) need the copy updated. One Discord post at the end.
- Ko-fi for GUIs without a ?: proposals sent (fresh shots from the current releases; placements in the chat
  "Sammel-PR 3"): KIRRE TIMEZONE SUPER-GEMEIN BR41NROD CL0N3 M1CR0 PUMP3 R3PL1C4 R3W1ND SL1D3 SYNC0P T0X1C V0LN4 V0LT.
  Waiting for the OK; CL0N3 (floats over TEST NOTE) and R3PL1C4 (too close to the edge beside its ?) need a small
  layout change. D4WN left out (own chat). Shots: tools/icon/kofi_tpl.png is now a clean vector render of the new cup.
- PIPAPO #62 fixed (MPC skin: global controls were one index too high since VCM left the MPC) and merged.
- Icons P2/P3: checked, all short names - done. Pfeifton, Kippschalter, HEXENKESSEL encoder: done (16.12. night).

# HANDOFF – Sammel-PR 15.12.2026 (JUCE 8.0.15, mac-load, 0.0.0 guard, app icon, Ko-fi) – PLUGINS DONE 16.12. ~00:15

- All plugin packages 1-5 merged and released (P5: HERZRASEN, GELENKBUSFAHRER, KIRRE, BA-55-VST, FR4NKY, DAUERWELLE,
  DRECKSCHLEUDER). OK for P3/P4 crops; P5 checked by Claude alone - show the P5 crops.
- Open: SOLARIUM-23A #72 (notes under Unreleased -> its release follows). Packages 1/2 were run with the old script
  bug (notes in the CHANGES intro -> no release): check each repo once (latest release date 15.12. evening?) and fix
  with tools/fix_notes_1215.py like FIKH-ST #42.
- Automerge often fails when hold is removed (empty RUN id): check after ~1 min, merge by hand (common/ needs no Mac).
- Old local SwtdHelp.h copies (no common/ submodule) have no Ko-fi: SCHALL-RAUM, DAUERWELLE, DRECKSCHLEUDER, FR4NKY got
  the shared file copied (FR4NKY needed onCode -> swtd-common #61). Better later: move them to the submodule.
- Ko-fi places by hand: PILSNER kofiSide(-1) left of SETUP, T000R 0.867, HERZRASEN 0.8745 d 0.014, HEXENKESSEL 0.498,
  DRUMFRUIT bar 50 left + kofiNear(-1.5,0), DAMPF y 0.016, COLLAPSE ? over the painted ? (0.9704/0.0307/0.034),
  DAUERWELLE 0.9476 + kofiSide(-1), DRECKSCHLEUDER 0.9657 + kofiSide(-1), FR4NKY kofiNear(-1.87,0).
- Icons: short names + own colours in tools/icon/colours.txt (P4/P5). P2/P3 icons may still show full names - ask.
- Discord: the post "Help me check the new looks" (15.12. 22:29) already covers Ko-fi + icons - no extra post made.
- NOT done (need a look / own task): Ko-fi for GUIs without a ? (KIRRE, TIMEZONE and the SWTD tools: BR41NROD CL0N3
  D4WN M1CR0 PUMP3 R3PL1C4 R3W1ND SL1D3 SUPER-GEMEIN SYNC0P T0X1C V0LN4 V0LT); PEEK/PIPAPO (push refused for chats);
  by hand: toggle fix (template SUPER GEMEIN #38), resonance whistle (template PROBLEM-6-VST #97), HEXENKESSEL encoder.
- Tools: sammel.sh (notes regex fixed, Ko-fi note skips SwtdHelp.h), fix_notes_1215.py, icon/kshot.py (keeps GH_TOKEN).
  In this kind of chat gh works only after add_repo REPO access=push; branch delete is refused.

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

- Source: external code review. Fixes in this repo: PR #33 (remote `lastSeq` under lock, lockout per address,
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


- 22.12.2026: `SwtdLink.h` can hand over a whole machine (every pattern, the song, `details`), see the header's comment. First: DICHT 1.1 with D4WN; the other drum machines follow.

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

# From HANDOFF.md, 25.12.2026
- SwtdSlide.h (MPE slide): in all 22 synths that need it. The ids of its menu must be free: 900100 belongs to VCM in some of them, use
  900200 (JEIN, SCH1T, TREEGONE had both on the same ids).
- SwtdTuning.h (MTS-ESP): in the six acoustic instruments. Test: `tools/tuning_test.cpp`, target `TuningTest`.
