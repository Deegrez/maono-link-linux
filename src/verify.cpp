#include "dsp.cpp"
#include <cassert>
#include <random>
int main(){
 std::mt19937 rng(11);
 for(int j=0;j<8;j++){
 for(int i=0;i<N;i++)bus.v[i]=j<6?profiles[j][i]:j==6?low[i]:high[i];
 if(j==7)bus.v[BYP]=0;
 float input[512],output[512];auto h=desc.create(&desc,48000);
 desc.connect(h,0,input);desc.connect(h,1,output);
 bus.pos=0;bus.mute=0;
 float maxval=0;double en=0;float gain=amp(bus.v[LIMIT]);
 for(int n=0;n<2000;n++){
 for(int i=0;i<512;i++){
 int t=n*512+i;input[i]=n<50?0:n>1700?1.0f:0.07*sin(t*2*M_PI*180/48000)+0.002*(int(rng()%1000)-500)/500.+(t%13579==0?.5:0);}
 desc.run(h,512);
 for(int i=0;i<512;i++){float x=output[i];assert(isfinite(x)&&fabs(x)<=gain+.0001f);en+=x*x;maxval=max(maxval,fabs(x));}}
 assert(bus.pos==countMax);assert(en>1);
 bus.mute=1;desc.run(h,512);for(auto s:output)assert(!s);
 if(j==5)assert(equal(bus.raw,bus.raw+countMax,bus.wet));
 printf("test %d max %.3f RMS %.3f\n",j,maxval,sqrt(en/1024000));desc.cleanup(h);}
}
