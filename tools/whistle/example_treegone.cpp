#include "Engine.h"
#include "Presets.h"
#include "/tmp/wh/fft.h"
#include <cstdio>
using namespace tg;
int main(){ double sr=48000;
 for(int ft=0;ft<NFILTERTYPE;ft++) for(int dist: {0,127}){
  Engine e; e.prepare(sr); e.setProgram(FACTORY[0]); e.setParam(P_F_TYPE,ft); e.setParam(P_CUTOFF,164); e.setParam(P_RESO,255); e.setParam(P_DISTORTION,dist);
  e.noteOn(60,0.8f); std::vector<float> L(256),R(256),out;
  for(int b=0;b<(int)(1.5*sr/256);b++){e.render(L.data(),R.data(),256); for(int i=0;i<256;i++) out.push_back(L[i]+R[i]);}
  double r,f; whistle(out,sr,261.63,9000,r,f); printf("ft%d dist%3d: %.0f Hz %+.1f dB\n",ft,dist,f,r);}
}
