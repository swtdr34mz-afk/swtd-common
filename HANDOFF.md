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
- Next: when KIRRE is green, roll out to the synths with a simple delay. NOT ARIA (diffusion delay) and NOT MATRATZE
  (own delays). Panel controls stay; the extra options go to a fader page or a small "DLY" pop-up.
- `tools/sync.sh` now finds the plain-C headers wherever a plugin keeps them.
- GUI rule for the rollout (asked 10.12.): on every fader page/pop-up touched, a lit LED's glow must fade out round,
  never be cut at its component's edge (KIRRE: PLeds got a PAD of room + hitTest), and no list window may stand over
  its section's edge. Check every synth's fader page for both while adding the delay options.
