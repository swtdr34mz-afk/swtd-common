#!/usr/bin/env python3
"""kplace.py REPO kx ky d [side] : find the nearest free Ko-fi place around the ? (Ko-fi now at kx,ky; side -1 if it sits left)"""
import sys,cv2,numpy as np
R=sys.argv[1]; kx,ky,d=map(float,sys.argv[2:5]); side=int(sys.argv[5]) if len(sys.argv)>5 else 1
im=cv2.imread(f'/tmp/k/{R}_full.png'); g=cv2.Canny(cv2.cvtColor(im,cv2.COLOR_BGR2GRAY),60,140); H,W=g.shape
gap=max(4,round(d*.3)); hx=kx-side*(d+gap); hy=ky
yy,xx=np.mgrid[0:H,0:W]
for cx in (hx,kx): g[((xx-cx)**2+(yy-hy)**2)<(d*.62)**2]=0   # the ? and the old Ko-fi
best=[]
for dy in np.arange(-3,3.01,0.1):
    for dx in np.arange(-4,4.01,0.1):
        if abs(dx)<1.15 and abs(dy)<1.15: continue
        cx,cy=hx+dx*d,hy+dy*d
        x0,x1,y0,y1=int(cx-.9*d),int(cx+.9*d),int(cy-.65*d),int(cy+.65*d)
        if x0<0 or y0<34 or x1>=W or y1>=H: continue
        if g[y0:y1+1,x0:x1+1].any(): continue
        best.append((dx*dx+dy*dy,round(dx,1),round(dy,1)))
best.sort(); print(R,"free:",[(b[1],b[2]) for b in best[:6]])
if best:
    _,dx,dy=best[0]; c=im.copy(); cv2.circle(c,(int(hx+dx*d),int(hy+dy*d)),int(d/2),(0,200,255),2)
    cv2.imwrite(f'/tmp/k/{R}_cand.png',cv2.resize(c[max(0,int(hy-5*d)):int(hy+5*d),max(0,int(hx-6*d)):int(hx+6*d)],None,fx=2,fy=2))
