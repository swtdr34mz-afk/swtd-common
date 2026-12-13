#!/usr/bin/env bash
# Copy the shared files into a plugin checkout, or with --check only compare them.
#   tools/sync.sh [--check] <plugin-folder> [<plugin-folder> ...]
set -euo pipefail
here="$(cd "$(dirname "$0")/.." && pwd)"
check=0; [ "${1:-}" = "--check" ] && { check=1; shift; }
[ $# -gt 0 ] || { echo "usage: $0 [--check] <plugin-folder>..."; exit 2; }
rc=0
for p in "$@"; do
  # SwtdHelp.h and SwtdFolder.h live in src/ (SwtdPresets.h only where a plugin already has it - copy it into src/ the first time); the plain-C headers wherever the plugin keeps its engine (dsp/, src/ ...)
  for f in SwtdHelp.h SwtdFolder.h swtd_vcm.h swtd_delay.h SwtdWelcome.h SwtdPresets.h SwtdMidiLearn.h; do
    if [ $f = SwtdHelp.h ] || [ $f = SwtdFolder.h ] || [ $f = SwtdMidiLearn.h ]; then dst="$p/src/$f"
    else dst="$(find "$p" -name "$f" -not -path '*/build*' -not -path '*/.git/*' | head -1)"; fi
    if [ -z "$dst" ]; then echo "none     $p/.../$f (not used there yet)"; continue; fi
    if [ $check = 1 ]; then
      if cmp -s "$here/$f" "$dst"; then echo "ok       $dst"; else echo "differs  $dst"; rc=1; fi
    else
      mkdir -p "$(dirname "$dst")"; cp "$here/$f" "$dst"; echo "updated  $dst"
    fi
  done
  # the phone remote: only into plugins that already have it
  if [ -d "$p/swtd-remote" ]; then
    for f in SwtdRemote.cpp SwtdRemote.h SwtdRemotePage.inc RemotePage.html; do
      dst="$p/swtd-remote/$f"
      if [ $check = 1 ]; then
        if cmp -s "$here/swtd-remote/$f" "$dst"; then echo "ok       $dst"; else echo "differs  $dst"; rc=1; fi
      else
        cp "$here/swtd-remote/$f" "$dst"; echo "updated  $dst"
      fi
    done
  fi
done
exit $rc
