# How far does the filter envelope reach?

Measures every synth's engine without JUCE: CUTOFF shut, ENV AMOUNT and SUSTAIN at the end, against the wide open filter
(`hz`: from where it is 6 dB darker, 20000: fully open). `dirs.py`: the other way (open filter, amount negative), a short
pluck's peak, and whether the filter is shut again after the decay. About 20 seconds for all of them once they are built.

    export SYNTHS=/folder/with/the/plugin/repos        (each with its common/)
    python3 gen.py F1VE REEVES                         (writes work/jobs; no names: all)
    cd work && xargs -0 -P 2 -I{} bash -c '{}' < jobs && cd ..
    python3 meas.py F1VE; python3 dirs.py F1VE

A new synth: its adapter in `gen.py` (list `A`), its knobs in `meas.py` (`CFG`). PROBLEM 6 is built by hand (its engine
sits in `src/P67Engine.cpp`, `problem6.txt` is the adapter's body). Old projects: `../reach_test.cpp`.
