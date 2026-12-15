Resonance whistle check (16.12.2026): whistle.h measures the strongest component above 9 kHz against the note's
(INIT, C4, CUTOFF + RESONANCE max, drive/distortion off and full). Target: under -20 dB.
Fix pattern (PROBLEM-6-VST #97): resonance *= 1 - CUT * t * (2 - t), t = clamp((log2(cutoffHz) - 13.29) / 0.81, 0, 1).
Done: TREEGONE #67 (ladder 0.7), GELENKBUSFAHRER #7 (0.75), SCHULTZ #53, SUPERLOVA #56, KIRRE #44, PROBLEM-12 #62 (0.4).
Still to measure: JD-NEIN, OASE, Matratze, CRUISE, ULIS-DMNA, HYDRATE, SUEDPOL-1A, DR34MLESS, FIKH-ST, BA-55-VST,
DROHNE, SOLARIUM-23A, SAUNA, FR4NKY.
