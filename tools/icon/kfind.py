#!/usr/bin/env python3
"""kfind.py REPO... : find the Ko-fi button in /tmp/k/REPO_full.png by template, check its surroundings, crop /tmp/k/REPO.png"""
import sys,cv2,numpy as np
tpl=cv2.imread('/home/claude/kofi_tpl.png')
for R in sys.argv[1:]:
    im=cv2.imread(f'/tmp/k/{R}_full.png')
    if im is None: print(R,"NO-SHOT"); continue
    best=(-1,0,0,0)
    for sc in np.arange(0.5,2.6,0.05):
        t=cv2.resize(tpl,None,fx=sc,fy=sc,interpolation=cv2.INTER_AREA)
        if t.shape[0]>=im.shape[0] or t.shape[1]>=im.shape[1]: continue
        r=cv2.matchTemplate(im,t,cv2.TM_CCOEFF_NORMED); _,v,_,loc=cv2.minMaxLoc(r)
        if v>best[0]: best=(v,loc[0]+t.shape[1]/2,loc[1]+t.shape[0]/2,t.shape[0])
    v,kx,ky,s=best
    if v<0.55: print(R,"NOT-FOUND",round(v,2)); continue
    g=cv2.Canny(cv2.cvtColor(im,cv2.COLOR_BGR2GRAY),60,140)
    H,W=g.shape; ax=s*.9; ay=s*.65; bad=n=0
    for y in range(int(ky-ay),int(ky+ay)+1):
        for x in range(int(kx-ax),int(kx+ax)+1):
            if 0<=x<W and 0<=y<H and ((x-kx)**2+(y-ky)**2)**.5>=s*.56: n+=1; bad+=g[y,x]>0
    f=bad/max(1,n)
    c=im[max(0,int(ky-1.6*s)):int(ky+1.6*s),max(0,int(kx-5*s)):int(kx+4*s)]
    cv2.imwrite(f'/tmp/k/{R}.png',cv2.resize(c,None,fx=2,fy=2))
    print(R,"OK" if f<0.02 else "TOUCHES",f"{f:.3f} match={v:.2f} at={kx:.0f},{ky:.0f} d={s} img={W}x{H}")
