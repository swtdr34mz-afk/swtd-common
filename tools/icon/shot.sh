#!/bin/bash
# shot.sh <standalone-binary> <out.png> [wait-s] [welcome-name] : (the welcome card is marked seen first) start it in a virtual screen, wait, take the whole screen
b="$1"; out="$2"; n=$((RANDOM % 400 + 100))
Xvfb :$n -screen 0 2560x1440x24 >/dev/null 2>&1 & xp=$!
h=$(mktemp -d); nm=$(basename "$b"); for x in "$nm" "${nm^^}" "${4:-}"; do [ -n "$x" ] && mkdir -p "$h/.config/$x" && echo seen > "$h/.config/$x/welcome.txt"; done
sleep 1; HOME=$h DISPLAY=:$n timeout 40 "$b" >/dev/null 2>&1 & ap=$!
sleep ${3:-12}; DISPLAY=:$n import -window root "$out" 2>/dev/null
kill $ap $xp 2>/dev/null; wait 2>/dev/null
python3 - "$out" <<'PY'
import sys; from PIL import Image
im=Image.open(sys.argv[1]).convert("RGB"); bb=im.point(lambda v: 255 if v>8 else 0).getbbox()
if bb: im.crop(bb).save(sys.argv[1]); print(sys.argv[1], im.crop(bb).size)
else: print("EMPTY")
PY
