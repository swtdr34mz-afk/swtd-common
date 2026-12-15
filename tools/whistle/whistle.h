#include <vector>
#include <cmath>
#include <complex>
/* level (dB) of the strongest component above lo Hz vs the fundamental f0's (both from one 16k window, Hann) */
static void whistle(const std::vector<float>&x,double sr,double f0,double lo,double &ratio,double &fpk){
 int N=16384; size_t st=x.size()-N; std::vector<std::complex<double>> a(N);
 for(int i=0;i<N;i++){double w=0.5-0.5*cos(2*M_PI*i/(N-1));a[i]=x[st+i]*w;}
 // radix-2 fft
 for(int i=1,j=0;i<N;i++){int b=N>>1;for(;j&b;b>>=1)j^=b;j|=b;if(i<j)std::swap(a[i],a[j]);}
 for(int len=2;len<=N;len<<=1){double ang=-2*M_PI/len;std::complex<double> wl(cos(ang),sin(ang));
  for(int i=0;i<N;i+=len){std::complex<double> w(1);for(int j=0;j<len/2;j++){auto u=a[i+j],v=a[i+j+len/2]*w;a[i+j]=u+v;a[i+j+len/2]=u-v;w*=wl;}}}
 auto mag=[&](int k){return std::abs(a[k]);};
 int k0=(int)std::lround(f0*N/sr); double m0=0; for(int k=k0-3;k<=k0+3;k++) m0=std::max(m0,mag(k));
 double mp=0;int kp=0; for(int k=(int)(lo*N/sr);k<N/2;k++) if(mag(k)>mp){mp=mag(k);kp=k;}
 ratio=20*log10((mp+1e-12)/(m0+1e-12)); fpk=kp*sr/N;}
