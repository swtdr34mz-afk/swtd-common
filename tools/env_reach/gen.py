import os,subprocess,glob,sys
R=os.path.abspath(os.environ.get('SYNTHS','synths'))
HERE=os.path.dirname(os.path.abspath(__file__));os.makedirs(HERE+'/work/ad',exist_ok=True);os.makedirs(HERE+'/work/so',exist_ok=True)
HEAD='''#include <cstring>
#include <cstdio>
#define X extern "C" __attribute__((visibility("default")))
'''
def c(h,p,N,new=None,on=None,render=None,info=None,lo='0.0f',idn='i->name',hi=None,pre='',label=None):
    new=new or f'{p}_new(48000.0f)'
    on=on or f'{p}_note_on(U,n,v)'
    render=render or f'{p}_render(U,l,r,n)'
    hi=hi or f'{p}_param_max(p)'
    return HEAD+f'''extern "C" {{
#include "{h}"
}}
static {p}_t *U;
X int np(){{return {N};}}
X const char*pid(int p){{auto i={p}_param_info(p);return {idn};}}
X const char*pname(int p){{auto i={p}_param_info(p);return i->name;}}
X float plo(int p){{return {lo};}}
X float phi(int p){{return {hi};}}
X float xdef(int p){{return (float){p}_param_info(p)->def;}}
X void reset(){{{pre} if(U){p}_free(U); U={new}; for(int p=0;p<{N};p++){p}_param(U,p,xdef(p));}}
X void setp(int p,float v){{{p}_param(U,p,v);}}
X void on(int n,float v){{{on};}}
X void render(float*l,float*r,int n){{{render};}}
'''
def cpp(ns,arr='PARAMS',on='E->noteOn(n,v)',setp='E->setParam(p,(decltype(argt(&Engine::setParam)))v)',N='NPARAM',init='static Program P; P=Program(); programInit(P); E->setProgram(P);',render='E->render(l,r,n)',d=None,post=''):
    d=d or f'{arr}[p]'
    return HEAD+f'''#include "Engine.h"
#include "Params.h"
using namespace {ns};
static Engine *E;
X int np(){{return {N};}}
X const char*pid(int p){{return {d}.id;}}
X const char*pname(int p){{return {d}.name;}}
X float plo(int p){{return {d}.lo;}}
X float phi(int p){{return {d}.hi;}}
X float xdef(int p){{return {d}.def;}}
X void reset(){{delete E; E=new Engine(); E->prepare(48000.0); {init} {post}}}
X void setp(int p,float v){{{setp};}}
X void on(int n,float v){{{on};}}
X void render(float*l,float*r,int n){{{render};}}
'''
S='E->setParam(p,v)'
A={
'DR34MLESS':c('dd.h','dd','DD_NPARAM',on='dd_note_on(U,n,v,0)'),
'CRUISE':c('aria.h','aria','ARIA_NPARAM',on='aria_note_on(U,n,n,v)'),
'Konsequent-37':c('konsequent.h','ks','KS_NPARAM'),
'ULIS-DMNA':c('ulis.h','ud','UD_NPARAM',render='static float z[4096];ud_render(U,z,z,l,r,n)'),
'SUPER-GEMEIN':c('gemein.h','sg','SG_NPARAM'),
'JD-NEIN':c('jdn.h','jn','JN_NPARAM',pre='static int w; if(!w){w=1;jn_waves_build();}'),
'UNFASSBAR-M':c('um.h','um','UM_NPARAM',lo='um_param_min(p)',idn='i->id',pre='um_tables_init();'),
'YR-1998':c('jp.h','jp','JP_NPARAM',idn='i->id'),
'SUPERLOVA':c('sn.h','sn','SN_NPARAM',idn='i->id'),
'SCHULTZ':c('schultz.h','sz','SZ_NPARAM',lo='sz_param_min(p)'),
'OASE':c('dr.h','dr','DR_NPARAM',idn='i->id'),
'KIRRE':c('kr.h','kr','KR_NPARAM',idn='i->id'),
'BRUTKASTEN':cpp('f5',setp=S),'F1VE':cpp('f5',setp=S),'PONYHOF':cpp('f5',setp=S),'OBERBUERGERMEISTER':cpp('f5',setp=S),
'STABLO9000':cpp('f5',setp=S),
'PROBLEM-10':cpp('p10',setp='E->setParam(0,p,(int)v)',init='static Program P; P=Program(); programInit(P); E->setProgram(0,P);'),
'VORSPIEL':cpp('vs',setp='E->setParam(0,p,(int)v)',init='static Program P; P=Program(); programInit(P); E->setProgram(0,P);'),
'PAPAGEI':cpp('pap',setp='E->setParam(p,(int)v)',on='E->noteOn(0,n,v)'),
'AR5CH':cpp('ar5',setp='E->setParam(p,(int)v)',on='E->noteOn(0,n,v)'),
'HOLZWEG':cpp('hw',setp='E->setParam(p,(int)v)'),
'U-BOOT':cpp('ub',setp='E->setParam(p,(int)v)'),
'HARTERMIST':cpp('hm',setp=S,on='E->noteOn(0,n,v)'),
'TREEGONE':cpp('tg',setp=S),
'HOLYMOLY':cpp('hm',setp=S,render='static float z[4096];E->render(z,z,l,r,n)'),
'GELENKBUSFAHRER':cpp('gb',setp=S,on='E->noteOn(0,n,v)',render='static float z[4096];E->render(z,z,l,r,n)'),
'DOPPELKOPF':cpp('dk',setp=S,on='E->noteOn(0,n,v)',render='static float z[4096];E->render(z,z,l,r,n)'),
'PROBLEM-12':cpp('pt',arr='LAYER',N='NLAYER',setp='E->setParam(0,p,v)'),
'REEVES':cpp('rv',arr='LAYER',N='NLAYER',setp='E->setParam(0,p,v)'),
'HYDRATE':cpp('hy',setp=S,d='params()[(size_t)p]',init='for(int p=0;p<NPARAM;p++)E->setParam(p,xdef(p));'),
'PIPAPO':cpp('pk',arr='PARAM',setp=S,init='for(int p=0;p<NPARAM;p++)E->setParam(p,xdef(p));'),
'GALA_SH-1T':cpp('gl',N='NPATCH',d='patchDef(p)',setp='E->setParam(p,(int)v)',init='for(int p=0;p<NPATCH;p++)E->setParam(p,(int)xdef(p));'),
}
A['Matratze']=HEAD+'''#include "matratze.h"
static mz_t*U;
X int np(){return MZ_NPARAM;}
X const char*pid(int p){return mz_params[p].id;}
X const char*pname(int p){return mz_params[p].name;}
X float plo(int p){return mz_params[p].lo;}
X float phi(int p){return mz_params[p].hi;}
X float xdef(int p){return mz_params[p].def;}
X void reset(){if(U)mz_free(U);U=mz_new(48000.0f);for(int p=0;p<MZ_NPARAM;p++)mz_set_param(U,p,xdef(p));}
X void setp(int p,float v){mz_set_param(U,p,v);}
X void on(int n,float v){mz_note_on(U,n,(int)(v*127));}
X void render(float*l,float*r,int n){mz_render(U,l,r,n);}
'''
P6=open(HERE+'/problem6.txt').read()

A['SUEDPOL-1A']=HEAD+"""#include "nique.h"
using namespace nq;
static Engine*E;
X int np(){return NPARAMS;}
X const char*pid(int p){return PARAMS[p].id;}
X const char*pname(int p){return PARAMS[p].name;}
X float plo(int p){return 0;}
X float phi(int p){return paramMax(p);}
static float V[NPARAMS];
X float xdef(int p){initSound(V);return V[p];}
X void reset(){delete E;E=new Engine();E->prepare(48000.0);initSound(V);for(int p=0;p<NPARAMS;p++)E->set(p,V[p]);}
X void setp(int p,float v){E->set(p,v);}
X void on(int n,float v){E->noteOn(n,v);}
X void render(float*l,float*r,int n){E->render(l,r,n);}
"""
A['PROBLEM-6-VST']=HEAD+"""#include "P67Engine.h"
#include <cstdint>
extern "C" {
#include "engine.h"
}
"""+P6
if __name__=='__main__':
    os.chdir(HERE+'/work')
    want=sys.argv[1:] or list(A)
    jobs=[]
    for k in want:
        open(f'ad/{k}.cpp','w').write(A[k])
        src=[f for f in glob.glob(f'{R}/{k}/dsp/*') if f.endswith(('.c','.cpp'))]
        jobs.append(f'''mkdir -p o/{k}; cd o/{k}; rm -f *.o; (for s in {' '.join(src)}; do case $s in *.c) gcc -std=gnu11 -O2 -fPIC -w -D_GNU_SOURCE -I{R}/{k}/dsp -I{R}/swtd-common -c $s -o $(basename $s).o || exit 1;; *) g++ -std=c++20 -O2 -fPIC -w -I{R}/{k}/dsp -I{R}/swtd-common -c $s -o $(basename $s).o || exit 1;; esac; done; g++ -std=c++20 -O2 -fPIC -w -I{R}/{k}/dsp -I{R}/swtd-common -c ../../ad/{k}.cpp -o ad.o && g++ -shared -Wl,-Bsymbolic -Wl,--no-undefined -o ../../so/{k}.so *.o -lm -lpthread) > log 2>&1 && echo OK {k} || echo FAIL {k}''')
    open('jobs','w').write('\0'.join(jobs))
