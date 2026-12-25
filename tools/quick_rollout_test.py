#!/usr/bin/env python3
"""Tests of tools/quick_rollout.py: python3 tools/quick_rollout_test.py (asks GitHub nothing)."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import quick_rollout as q

SAMPLE = """name: build
on:
  pull_request:
permissions:
  contents: write
env:
  LINUX_DEPS: a-dev b-dev
jobs:
  standard:
    runs-on: ubuntu-22.04
    steps:
      - uses: actions/checkout@v4
      - name: dependencies
        shell: bash
        run: sudo apt-get update -qq && sudo apt-get install -y -qq $LINUX_DEPS xvfb
      - name: build
        run: cmake -B build -DCMAKE_BUILD_TYPE=Release -DX_SHOT=ON && cmake --build build --target Shot --parallel 4
      - name: run
        run: ./shot
  build:
    runs-on: ${{ matrix.os }}
    steps:
      - name: dependencies (Linux)
        if: runner.os == 'Linux'
        run: sudo apt-get update -qq && sudo apt-get install -y -qq $LINUX_DEPS

      # what comes next
      - name: configure
        shell: bash
        run: cmake -B build -DCMAKE_BUILD_TYPE=Release

      - name: build
        shell: bash
        run: cmake --build build --config Release --parallel 4

      # packed
      - name: package
        run: ./pack
"""
new = q.change(SAMPLE)
assert new.count("actions/quick@stable") == 2 and new.count("actions/quick-keep@stable") == 2 and new.count("actions/apt@stable") == 2
assert new.count(q.PR) == 4 and new.count("$QUICK") == 2 and "\n  actions: read" in new
assert "packages: ${{ env.LINUX_DEPS }} xvfb" in new
order = [new.index(x) for x in ("name: dependencies (Linux)", "quick build (pull", "run: cmake -B build -DCMAKE_BUILD_TYPE=Release $QUICK\n", "run: cmake --build build --config", "name: package")]
order[1] = new.index("quick build (pull", order[0])
assert order == sorted(order), order
assert order[3] < new.index("keep what was compiled", order[3]) < order[4]
# without the new lines it is the old file again: a release runs the same commands
gone = [l for l in new.split("\n") if "actions: read" not in l]
assert "run: cmake --build build --config Release --parallel 4" in gone[[i for i, l in enumerate(gone) if "--config Release" in l][0]]
assert q.change(new) == new, "a second time changes nothing"
assert q.change(new.replace("@stable", "@x")) is not None
assert q.change(SAMPLE.replace("permissions:\n  contents: write\n", "")) is None
assert q.change(SAMPLE.replace("--config Release --parallel 4", "--config Release")) is None
assert q.change(SAMPLE.replace("      - name: configure\n        shell: bash\n", "      - name: configure\n")) is None, "PowerShell would not know $QUICK"
assert q.change(SAMPLE, "quick").count("@quick") == 6
two = SAMPLE.replace("        run: cmake -B build -DCMAKE_BUILD_TYPE=Release\n", """        run: |
          if [ "${{ runner.os }}" = "Linux" ]; then
            cmake -B build -DCMAKE_BUILD_TYPE=Release -DX=ON
          else
            cmake -B build -DCMAKE_BUILD_TYPE=Release
          fi
""")
assert q.change(two).count("$QUICK") == 3 and q.change(two).count("actions/quick@stable") == 2
try:
    import yaml
    step = yaml.safe_load(new)["jobs"]["standard"]["steps"][1]
    assert "shell" not in step and step["with"]["packages"].endswith("xvfb"), step
except ImportError:
    pass
print("quick rollout: all fine")
