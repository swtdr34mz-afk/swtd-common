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
