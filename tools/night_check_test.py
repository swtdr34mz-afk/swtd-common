#!/usr/bin/env python3
"""Tests of tools/night_check.py: python3 tools/night_check_test.py (asks GitHub nothing)."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import night_check as n

names, seen = [f"P{i:03}" for i in range(102)], set()
for d in range(8):
    seen |= set(n.tonight(names, 1000 + d, 14))
assert len(seen) == 102, "everyone has a turn within 8 nights"
assert n.tonight(["B", "A"], 5, 14) == ["A", "B"]
ok, bad = "ok    x\nstandard: passed\nexit 0\n", "ok x\nFAIL  first window 1344 x 836 on 1920 x 1080\nstandard: FAILED\n"
assert n.verdict(ok) == [] and n.verdict(bad) == ["first window 1344 x 836 on 1920 x 1080"]
assert n.verdict("")[0].startswith("gave no result")                       # a crash is not "all well"
assert n.verdict("BUILD FAILED\nCMake Error\n")[0].startswith("does not build")
assert n.verdict(bad, ("first window",)) == [] and n.verdict(bad, ("silence",))   # what is meant to be so
assert n.parse("### A\n- x\n- y\n\n### B\n- z\n\n---\n_signed_") == {"A": "- x\n- y", "B": "- z"}
drawn = "      knobs found: 0 ()\nFAIL  knobs answer to the mouse\nstandard: FAILED\n"
assert n.verdict(drawn) == [] and n.verdict(drawn.replace("0 ()", "10 (Knob 10)")) == ["knobs answer to the mouse"]
now, new = n.merge({}, {"A": ok, "B": bad})
assert list(now) == ["B"] == list(new)
again = n.parse(n.HEAD + "\n" + n.show(now))
assert again == now, "the issue's text is read back as it was written"
now, new = n.merge(again, {"B": bad.replace("836", "838"), "C": ok})
assert list(now) == ["B"] and not new, "the same finding is no news"
now, new = n.merge(again, {"B": ok})
assert not now and not new, "a plugin that passes leaves the list"
print("night check: all fine")
