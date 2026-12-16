Resonance whistle check (16.12.2026): whistle.h measures the strongest component above 9 kHz against the note's
(INIT, C4, CUTOFF + RESONANCE max, drive/distortion off and full). Target: under -20 dB.
Fix pattern (PROBLEM-6-VST #97): resonance *= 1 - CUT * t * (2 - t), t = clamp((log2(cutoffHz) - 13.29) / 0.81, 0, 1).
Done: TREEGONE #67 (ladder 0.7), GELENKBUSFAHRER #7 (0.75), SCHULTZ #53, SUPERLOVA #56, KIRRE #44, PROBLEM-12 #62 (0.4).
Second round 16.12.: fixed OASE #41 (0 dB -> -36.5), CRUISE #59 (0.5; -1.7 -> -24), HYDRATE #81 (LP types up to -0.9 ->
-26.5), SOLARIUM-23A #73 (-17 -> -28), FR4NKY #16 (the donors' copies). OK as they were: JD-NEIN, Matratze,
DR34MLESS, SUEDPOL-1A, ULIS-DMNA, BA-55-VST, DROHNE; FIKH-ST has no such filter (its 9-10 kHz parts are the
algorithms' own, the same with FUSE at 0); SAUNA has no resonant filter. Note: with a high-pass in the path the note
itself is filtered away at the top - measure with the resonance at 0 too before calling it a whistle.
