import sys,numpy as np
from lib import Eng
from meas import CFG,NEUTRAL
key=sys.argv[1];k=key.split('/')[0];cut,env,st=CFG[key];e=Eng(k)
ix=lambda q:e.ids.index(q) if q in e.ids else e.names.index(q) if q in e.names else None
ci,ei=ix(cut),ix(env);neu=NEUTRAL.get(k,max(0,e.lo[ei]) if e.lo[ei]<0 else e.lo[ei])
S=[q for q in st if any(w in q.lower() for w in('sus','fs','_s','s1','m1env_sus','es','env ls','l2')) and st[q] in('M',1,127)]
FS={'AR5CH':['fs'],'CRUISE':['FILTER ENV SUSTAIN'],'DOPPELKOPF':['c1_sus'],'F1VE':['e1_sus'],'GALA_SH-1T':['fenv_s'],'GELENKBUSFAHRER':['s1'],'HARTERMIST':['fe_s'],'HOLYMOLY':['lp_sus'],'HYDRATE':['env1_sustain'],'JD-NEIN':['A F-ENV L2','A F-ENV LS'],'KIRRE':['e2_s'],'Konsequent-37':['FILTER EG SUSTAIN'],'Matratze':['eg1Sustain'],'OASE':['e2_s','e2_d2l'],'BRUTKASTEN':['fe_sus'],'OBERBUERGERMEISTER':['fe_sus'],'PIPAPO':['m1env_sus'],'PONYHOF':['fe_sus'],'PROBLEM-10':['fs'],'PROBLEM-12':['fsus'],'REEVES':['fsus'],'SCHULTZ':['ENV 1 SUSTAIN'],'SUPER-GEMEIN':['UPPER ENV 1 SUSTAIN'],'SUPERLOVA':['e2_s'],'TREEGONE':['f_sus'],'ULIS-DMNA':['ULIS 1 ENV 1 SUSTAIN'],'UNFASSBAR-M':['vcfenv_s'],'VORSPIEL':['es'],'YR-1998':['f_env_s'],'PROBLEM-6-VST':['#22']}
DEC={'OASE':['e2_d1','e2_d2'],'JD-NEIN':['A F-ENV T2','A F-ENV T3']}
def snd(cv,ev,ovr={},sec=.75):
    e.L.reset()
    for q,v in {**st,**ovr}.items():
        i=ix(q)
        if i is None or v in('D','KF0'):continue
        e.L.setp(i,e.hi[i] if v=='M' else e.lo[i]+v[0]*(e.hi[i]-e.lo[i]) if isinstance(v,tuple) else v)
    if k=='GALA_SH-1T':e.L.setp(41,0);e.L.setp(82,0)
    e.L.setp(ci,e.lo[ci]+cv*(e.hi[ci]-e.lo[ci]));e.L.setp(ei,ev);e.render(.25);e.L.on(36,1.0);return e.render(sec)
def lev(x,a,b):
    x=x[int(a*48000):int(b*48000)];X=np.abs(np.fft.rfft(x*np.hanning(len(x))))**2;f=np.fft.rfftfreq(len(x),1/48000)
    return 10*np.log10(X[(f>400)&(f<12000)].sum()/len(x)+1e-9)
o=lev(snd(1,neu),.4,.7);c=lev(snd(0,neu),.4,.7);out=[f'{key:22}']
if e.lo[ei]<0 or neu>e.lo[ei]:
    d=lev(snd(1,e.lo[ei]),.4,.7);out.append(f'DOWN {d-o:6.0f} dB (knob shut {c-o:.0f})')
else:out.append('DOWN -- (amount only positive)      ')
if k in FS:
    decs=[q for q in st if st[q] in('M',1,127,20) and any(w in q.lower() for w in('dec','fd','d1','_d','ed')) and not any(w in q.lower() for w in('aenv','ae_','a_dec','adec','vca','track','amp'))]
    sus={q:(0,) for q in FS[k]};
    if k=='PROBLEM-6-VST':decs=['#21']
    short={**sus,**{q:(.45,) for q in (DEC.get(k) or decs)}}
    if k=='HYDRATE':short['env1_decay']=.4
    x=snd(0,e.hi[ei],short,8);pk=max(lev(x,a,a+.02) for a in(.0005,.004,.01,.02))
    y=snd(1,neu,{},.3);py=max(lev(y,a,a+.02) for a in(.0005,.004,.01,.02))
    out.append(f'PLUCK {pk-py:5.1f} dB  END {lev(x,7.4,7.9)-o:5.0f}')
print(' | '.join(out))
