#include "dsp.cpp"
#include "tasks.h"
#include <cassert>
#include <random>
int main(){
 for(int n=-1;n<taskCount;n++){
 auto p=n<0?profiles[3]:scenarios[n].settings;
 for(int i=0;i<N;i++){assert(p[i]>=low[i]&&p[i]<=high[i]);bus.v[i]=p[i];}
 for(int i=0;i<XN;i++)bus.extra[i]=n<0?0:scenarios[n].eq[i];
 DSP d;std::mt19937 rng(777);
 double energy[4]{},pk=0;
 for(int f=0;f<800;f++){
 int segment=f/200;
 for(int i=0;i<480;i++){
 double phase=2*M_PI*(480*f+i)/48000.;
 double noise=int(rng()%2001)-1000;
 double x=.000001*noise+.0004*sin(phase*100);
 if(segment==1||segment==3){int j=f%20*480+i;x+=noise*.00022*exp(-j/48.);}
 if(segment>=2)x+=.026*(.65+.35*cos(phase*4))*(sin(phase*160)+.75*sin(phase*320)+.32*sin(phase*1440)+.16*sin(phase*2880));
 d.dry[i]=x;
 }
 d.block();
 for(float x:d.out){assert(isfinite(x)&&fabs(x)<=amp(p[LIMIT])+.00001);pk=max(pk,double(abs(x)));if(f%200>=40)energy[segment]+=x*x;}
 }
 printf("%s peak %.1f dB; noise, clicks, speech-like signal, combined RMS:",n<0?"40–50":scenarios[n].title,db(pk));
 for(double e:energy)printf(" %.1f",db(sqrt(e/76800)));puts("");assert(energy[2]>.01);
 bus.mute=1;d.block();for(float x:d.out)assert(x==0);bus.mute=0;
 }
}
