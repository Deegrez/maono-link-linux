#include "dsp.cpp"
#include <cassert>
int main(){
 DSP fx;for(int j=0;j<N;j++)bus.v[j]=profiles[0][j];
 bus.nativeEq=true;bus.extra[10]=1;bus.extra[1]=12;
 for(int i=0;i<480;i++)fx.dry[i]=.98f*sinf(i*.031f);
 bus.pos=0;fx.block();
 for(int i=0;i<480;i++){assert(fx.dry[i]==fx.out[i]);assert(bus.raw[i]==bus.wet[i]);}
 bus.mute=1;fx.block();for(float x:fx.out)assert(x==0);
 bus.mute=0;bus.cleanup=true;fx.block();assert(bus.reduction==0);
 bus.cleanup=false;fx.block();for(int i=0;i<480;i++)assert(fx.dry[i]==fx.out[i]);
 puts("native path OK");
}
