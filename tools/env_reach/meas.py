import sys,json,numpy as np
from lib import Eng
# cut, env amount (max value used), settings: 'M' = max, 0 = min
def adsr(p,s): return p
CFG={
'AR5CH':('cut','lpamt',dict(res=0,lpkey=0,fa=0,fd='M',fs='M',aa=0,ad='M',**{'as':'M'},mix1=800,mix2=0,avel=0)),
'BRUTKASTEN':('l_cut','l_env',dict(ktrack=0,fe_att=0,fe_dec='M',fe_sus='M',fe_vel=0,ae_sus='M',ae_vel=0,vintage=0,vcm=0,s_level=0,s_cut='M')),
'BRUTKASTEN/Steiner':('s_cut','s_env',dict(ktrack=0,fe_att=0,fe_dec='M',fe_sus='M',fe_vel=0,ae_sus='M',ae_vel=0,vintage=0,vcm=0,l_level=0)),
'CRUISE':('FILTER 1 CUTOFF','FILTER 1 ENV AMT',{'FILTER 2 CUTOFF':1,'FILTER ENV SUSTAIN':1,'FILTER ENV DECAY':1,'FILTER ENV ATTACK':0,'FILTER ENV VELOCITY':0,'FILTER ORDER':0}),
'CRUISE/Filter 2':('FILTER 2 CUTOFF','FILTER 2 ENV AMT',{'FILTER 1 CUTOFF':1,'FILTER ENV SUSTAIN':1,'FILTER ENV DECAY':1,'FILTER ENV ATTACK':0,'FILTER ENV VELOCITY':0,'FILTER ORDER':0}),
'DOPPELKOPF':('c1_cut','c1_feg',dict(c1_res=0,c1_track=0,c1_att=0,c1_dec='M',c1_sus='M',c2_vol=0,c3_vol=0,c4_vol=0,c1_vmode=2)),
'DR34MLESS':('I LPF','I AL',{'I VCF ATTACK':0,'I VCF DECAY':1,'I VCF RELEASE':1,'MIX I/II':0,'I SAW':1,'I SQUARE':0,'DRIFT':0,'I LEVEL':1}),
'F1VE':('cutoff','e1_amt',dict(e1_att=0,e1_dec='M',e1_sus='M',o1_shape='D',keyamt=0)),
'GALA_SH-1T':('cutoff','fenv_depth',dict(fenv_a=0,fenv_d='M',fenv_s='M',level_vel=0)),
'GELENKBUSFAHRER':('cut','fenv',dict(res=0,track=0,a1=0,d1='M',s1='M',s2='M',drive=0)),
'HARTERMIST':('cut','f_env',dict(track=0,fe_a=0,fe_d='M',fe_s='M',drive=0,amp_vel=0)),
'HOLYMOLY':('lp_freq','lp_env',dict(lp_att=0,lp_dec='M',lp_sus='M')),
'HOLZWEG':('cutoff','vcf_eg1',dict(res=0,order=1,fold='M',eg1_dec='M',eg2_dec='M',vco_eg1=0)),
'HYDRATE':('f1_cutoff','f1_env1',dict(env1_attack=0,env1_decay=20,env1_sustain='M',filter1='D')),
'JD-NEIN':('A CUTOFF FREQ','A TVF ENV DEPTH',{'B TONE SW':0,'C TONE SW':0,'D TONE SW':0,'A F-ENV T1':0,'A F-ENV L1':1,'A F-ENV L2':1,'A F-ENV LS':1,'A CUTOFF KEY FOLLOW':'KF0','A TVF VELO SENS':0.5}),
'KIRRE':('f1_cutoff','f1_env',dict(e2_a=0,e2_d='M',e2_s='M',f1_key=0,drive=0,f_vel=0)),
'Konsequent-37':('FILTER CUTOFF','FILTER EG AMT',{'FILTER EG SUSTAIN':1,'FILTER EG DECAY':1,'FILTER EG ATTACK':0,'FILTER KB TRACK':0,'FILTER EG VEL AMT':0.5}),
'Matratze':('cutoff','envAmt',dict(res1=0,res2=0,kbTrack=0,eg1Attack=0,eg1Decay='M',eg1Sustain='M',eg2Attack=0,eg2Sustain='M',drift=0,velocity=0,filterMode=1,mix2=0)),
'OASE':('f2_freq','f2_env',dict(e2_a=0,e2_d1='M',e2_d2l='M',e2_s='M',f2_key=0,e2_dyn=0,mx_o2=0)),
'OBERBUERGERMEISTER':('cutoff','fe_amt',dict(fe_att=0,fe_dec='M',fe_sus='M',vcm=0)),
'PAPAGEI':('cut','fenv',dict(res=0,attack=0,decay='M',adecay='M',avel=0)),
'PIPAPO':('freq','fenv1',dict(keytrk=0,m1env_att=0,m1env_dec='M',m1env_sus='M',aenv_att=0,vcm=0)),
'PONYHOF':('cutoff','contour',dict(fe_att=0,fe_dec='M',fe_sus='M',ae_sus='M',vcm=0,drift=0)),
'PROBLEM-10':('cutoff','envamt',dict(kbd=0,fa=0,fd='M',fs='M')),
'PROBLEM-12':('cutoff','fenv_amt',dict(fatt=0,fdec='M',fsus='M',vcm=0)),
'REEVES':('cutoff','fenv_amt',dict(fatt=0,fdec='M',fsus='M',vcm=0)),
'SCHULTZ':('CUTOFF','ENV 1 SENS',{'ENV 1 SUSTAIN':127,'ENV 1 DECAY':127,'FILTER KEYTRACK':0}),
'SUPER-GEMEIN':('UPPER LPF','UPPER VCF ENV',{'UPPER ENV 1 SUSTAIN':1,'UPPER ENV 1 DECAY':1,'UPPER VCF KEYTRACK':0,'UPPER DYNAMICS':0}),
'SUPERLOVA':('f_freq','f_freq_env2',dict(e2_a=0,e2_s='M',e2_d='M',f_track=0)),
'TREEGONE':('cutoff','f_env_amt',dict(f_att=0,f_dec='M',f_sus='M',f_key=0,f_vel=0)),
'U-BOOT':('cutoff','vcf_eg',dict(res=0,vcf_atk=0,vcf_dec='M',vca_dec='M',vca_atk=0)),
'ULIS-DMNA':('ULIS 1 CUTOFF','ULIS 1 VCF MOD ENV 1',{'ULIS 1 ENV 1 SUSTAIN':1,'ULIS 1 ENV 1 DECAY':1,'ULIS 1 KEYTRACK':0,'ULIS 1 VELOCITY > ENV 1':0,'ULIS 1 VCF TYPE STEREO':'D'}),
'UNFASSBAR-M':('vcf_cutoff','vcf_envamt',dict(vcfenv_a=0,vcfenv_d='M',vcfenv_s='M',vcf_key=0,vca_velo=0)),
'VORSPIEL':('cutoff','egint',dict(ea=0,ed='M',es='M',vintage=0)),
'SUEDPOL-1A':('flt_freq','flt_menv',dict(flt_res=0,flt_kb=0,menv_a=0,menv_d='M',menv_r='M',menv_vel=0,flt_type=1)),
'PROBLEM-6-VST':('#12','#14',{}),
'OASE/F1':('f1_freq','f1_env',dict(e2_a=0,e2_d1='M',e2_d2l='M',e2_s='M',f1_key=0,f2_key=0,e2_dyn=0,mx_o2=0)),
'YR-1998':('f_cutoff','f_env',dict(f_env_a=0,f_env_s='M',f_env_d='M',f_key=0.503937)),
}
NEUTRAL={'PROBLEM-6-VST':64,'AR5CH':0,'BRUTKASTEN':64,'CRUISE':.5,'DOPPELKOPF':0,'JD-NEIN':.5,'KIRRE':.503937,'Konsequent-37':.5,'OASE':.503937,'SUPERLOVA':.503937,'TREEGONE':127,'ULIS-DMNA':.5,'VORSPIEL':512,'YR-1998':.503937}
NOTE=36
def run(key,verbose=False):
    k=key.split('/')[0];e=Eng(k);cut,env,st=CFG[key]
    def ix(q):
        if q in e.ids:return e.ids.index(q)
        if q in e.names:return e.names.index(q)
        return None
    ci,ei=ix(cut),ix(env);miss=[q for q in st if ix(q) is None and st[q]!='D']
    if ci is None or ei is None:return dict(key=key,err=f'param? {cut} {env}',ids=[x for x in e.ids if 'env' in x or 'cont' in x][:40])
    neu=NEUTRAL.get(k,max(0,e.lo[ei]) if e.lo[ei]<0 else e.lo[ei])
    def spec(cv,ev,extra=None):
        e.L.reset()
        for q,v in {**st,**(extra or {})}.items():
            i=ix(q)
            if i is None or v=='D':continue
            if v=='KF0':v=e.df[i]
            e.L.setp(i,e.hi[i] if v=='M' else v)
        if k=='GALA_SH-1T':e.L.setp(41,0);e.L.setp(82,0)
        e.L.setp(ci,e.lo[ci]+cv*(e.hi[ci]-e.lo[ci]));e.L.setp(ei,ev)
        e.render(.25);e.L.on(NOTE,1.0);x=e.render(.75)
        best=None;w=np.hanning(4096)
        for s in range(960,len(x)-4096,1024):
            X=np.abs(np.fft.rfft(x[s:s+4096]*w))**2;f=np.fft.rfftfreq(4096,1/48000)
            h=X[(f>1000)&(f<18000)].sum()
            if best is None or h>best[0]:best=(h,X)
        X=best[1];fc=1000*2**(np.arange(-6,13)/3)
        b=np.array([10*np.log10(X[(f>=c/2**(1/6))&(f<c*2**(1/6))].sum()+1e-9) for c in fc]);return fc,b
    fc,op=spec(1,neu);_,cl=spec(0,neu);_,en=spec(0,e.hi[ei])
    sw=[(c,spec(c,neu)[1]) for c in np.linspace(0,1,21)]
    hf=(fc>=500)
    m=lambda b:np.clip(b[hf],op[hf]-60,op[hf]+6).mean()
    ms=np.maximum.accumulate([m(b) for _,b in sw]);me=m(en)
    eq=100.0 if me>=ms[-1]-.5 else float(np.interp(me,ms+np.arange(21)*1e-6,[100*c for c,_ in sw]))
    at=lambda b,h:float(b[np.argmin(abs(fc-h))]-op[np.argmin(abs(fc-h))])
    d=np.minimum.accumulate((en-op)[fc>=300]);F=fc[fc>=300];j=np.argmax(d<-6) if (d<-6).any() else -1
    hz=20000 if j<0 else (F[0] if j==0 else F[j-1]*(F[j]/F[j-1])**((-6-d[j-1])/(d[j]-d[j-1])))
    return dict(key=key,hz=int(hz),miss=miss,op=float(op.max()),closed=[round(at(cl,h),1) for h in(1000,5000,10000,16000)],env=[round(at(en,h),1) for h in(1000,5000,10000,16000)],eq=round(eq))
if __name__=='__main__':
    print(json.dumps(run(sys.argv[1])),flush=True)
