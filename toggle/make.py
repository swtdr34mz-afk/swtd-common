#!/usr/bin/env python3
"""toggle-dark.png and toggle-chrome.png from toggle.c (python3 toggle/make.py)"""
import os, subprocess, tempfile
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__)); t = tempfile.mkdtemp()
subprocess.check_call(["cc", "-O3", "-ffast-math", "-march=native", f"{here}/toggle.c", "-o", f"{t}/toggle", "-lm"])
for name, args in (("dark", []), ("chrome", ["chrome"])):
    subprocess.check_call([f"{t}/toggle", f"{t}/t.raw", *args])
    Image.frombytes("RGBA", (1040, 832), open(f"{t}/t.raw", "rb").read()).save(f"{here}/toggle-{name}.png")
