#!/usr/bin/env python3
"""kshot.py REPO : newest Linux artifact of common/sammel-1215 (or the branch given as 2nd arg) -> screenshot ->
   /tmp/k/REPO.png (crop around ? + Ko-fi) and a verdict: the ring around the Ko-fi button (0.4 x d) must hold no edges"""
import sys,os,re,subprocess,json,glob,pathlib,shutil
from PIL import Image,ImageFilter
R=sys.argv[1]; br=sys.argv[2] if len(sys.argv)>2 else "common/sammel-1215"; O="swtdr34mz-afk"
env=dict(os.environ); env.pop("GH_TOKEN",None)
def gh(*a): return subprocess.check_output(["gh","api",*a],text=True,env=env)
runs=json.loads(gh(f"repos/{O}/{R}/actions/runs?branch={br}&per_page=10"))["workflow_runs"]
art=None
for r in runs:
    for a in json.loads(gh(f"repos/{O}/{R}/actions/runs/{r['id']}/artifacts"))["artifacts"]:
        if a["name"].endswith("-Linux"): art=a; break
    if art: break
if not art: print(R,"NO-LINUX-ARTIFACT"); sys.exit()
w=f"/tmp/k/{R}"; shutil.rmtree(w,True); os.makedirs(w)
open(f"{w}/a.zip","wb").write(subprocess.check_output(["gh","api",f"repos/{O}/{R}/actions/artifacts/{art['id']}/zip"],env=env))
subprocess.run(f"cd {w} && unzip -oq a.zip && for t in *.tar.gz; do tar xzf $t; done; for z in *.zip; do [ $z = a.zip ] || unzip -oq $z; done",shell=True)
bins=[f for f in glob.glob(f"{w}/**/*",recursive=True) if os.path.isfile(f) and os.access(f,os.X_OK) and ".so" not in f and ".vst3" not in f and ".lv2" not in f and ".clap" not in f]
if not bins: print(R,"NO-STANDALONE"); sys.exit()
shot=f"/tmp/k/{R}_full.png"
if os.path.exists(shot) and '--keep' in sys.argv: pass
if "--keep" in sys.argv and os.path.exists(shot): o=""
else:
    wn=re.search(r'welcome::(?:pending|firstRun)\("([^"]+)"',"".join(open(f,errors="ignore").read() for f in glob.glob(f"/home/claude/r/{R}/src/**/*.cpp",recursive=True)))
    o=subprocess.run(["bash","/home/claude/swtd-common/tools/icon/shot.sh",bins[0],shot,"15",wn.group(1) if wn else R.upper()],capture_output=True,text=True).stdout
if "EMPTY" in o or not os.path.exists(shot): print(R,"EMPTY-SHOT"); sys.exit()
im=Image.open(shot).convert("RGB"); W,H=im.size
src="".join(open(f,errors="ignore").read() for f in glob.glob(f"/home/claude/r/{R}/src/**/*.cpp",recursive=True))
m=re.search(r"help\.place\(\s*([\d.]+)f?\s*,\s*(-?[\d.]+)f?\s*,\s*([\d.]+)f?",src)
if m: cx,cy,d=map(float,m.groups())
elif "placeCorner" in src: cx,cy,d=0.982,-0.018,0.022
else: print(R,"PLACE-UNKNOWN"); im.save(f"/tmp/k/{R}.png"); sys.exit()
s=max(16,d*W); hx=cx*W; hy=-cy*W if cy<0 else cy*H; gap=max(4,round(s*0.3))
kx=hx+s+gap
side=re.search(r"kofiSide\(\s*(-?1)",src); at=re.search(r"kofiAt\(\s*([\d.]+)f?\s*,\s*(-?[\d.]+)f?",src)
if (side and side.group(1)=="-1") or (not side and kx+s/2>W-2): kx=hx-s-gap
ky=hy
if at: kx=float(at.group(1))*W; c=float(at.group(2)); ky=-c*W if c<0 else c*H
# ring check: edges in the band from 0.55 d to 0.55 d + 0.4 d around the Ko-fi centre
g=im.convert("L").filter(ImageFilter.FIND_EDGES); px=g.load(); bad=0; n=0
r0=s*0.56; ax=s*0.5+0.4*s; ay=s*0.5+0.15*s   # sideways the full 0.4 d, up/down 0.15 d (bars hug the ? too)
for y in range(int(ky-ay),int(ky+ay)+1):
    for x in range(int(kx-ax),int(kx+ax)+1):
        if 0<=x<W and 0<=y<H and ((x-kx)**2+(y-ky)**2)**.5>=r0: n+=1; bad+= px[x,y]>40
frac=bad/max(1,n)
x0=int(min(hx,kx)-3*s); x1=int(max(hx,kx)+3*s); y0=int(ky-1.6*s); y1=int(ky+1.6*s)
c=im.crop((max(0,x0),max(0,y0),min(W,x1),min(H,y1))); c=c.resize((c.width*2,c.height*2)); c.save(f"/tmp/k/{R}.png")
print(R,"OK" if frac<0.02 else "TOUCHES",f"{frac:.3f}")
