#include "dsp.h"
#include <cstdint>
extern "C" {
void *speex_preprocess_state_init(int,int);
int speex_preprocess_ctl(void*,int,void*);
void speex_preprocess_state_destroy(void*);
int speex_preprocess_run(void*,short*);
}
static Bus bus;
extern "C" Bus *studio_bus(){return &bus;}
struct BQ {
 float b0=1,b1=0,b2=0,a1=0,a2=0,u=0,v=0;
 void set(float f,float gain,bool hp=false){
  float w=6.2831853f*f/48000,c=cosf(w),s=sinf(w)/(hp?1.414214f:2.1f),A=amp(gain/2);
  float a=1+s/A; a1=-2*c/a; a2=(1-s/A)/a;
  if(hp){b0=b2=(1+c)/(2*a); b1=-2*b0;}
  else {b0=(1+s*A)/a;b1=a1;b2=(1-s*A)/a;}
 }
 float step(float x){float y=b0*x+u;u=b1*x-a1*y+v;v=b2*x-a2*y;return y;}
};
static short pcm(float x){return short(clamp(x,-1.f,1.f)*32767);}
static void peak(atomic<float>&d,float x){if(x>d.load())d=x;}
struct DSP{
 float *src=nullptr,*dst=nullptr;
 BQ graphic[10];
 int last[10]{};
 BQ filters[6];int k=0,old[N]{},hold=0;
 float dry[480]{},out[480]{},prev=0,floorHF=.001f,duck=1,ge=1,slow=.001f,comp=0,agc=0,ds=1,lp=0;
 short frame[480]{};
 void *sp=speex_preprocess_state_init(480,48000);
 DSP(){fill(old,old+N,999);}
 ~DSP(){if(sp)speex_preprocess_state_destroy(sp);}
 void block(){
 int p[N];for(int j=0;j<N;j++)p[j]=bus.v[j];
 bool native=bus.nativeEq;
 if(native&&!bus.cleanup){
 float pk=0,op=0;
 for(int i=0;i<480;i++){
 pk=max(pk,fabs(dry[i]));out[i]=bus.mute?0:dry[i];op=max(op,fabs(out[i]));
 }
 peak(bus.in,pk);peak(bus.out,op);bus.reduction=0;finish();return;
 }
 if(native)p[BYP]=0;
 bool eq=!native&&bus.extra[10]&&bus.extra[11]!=1&&!p[BYP];
 for(int j=0;j<10;j++){
 int gain=eq?bus.extra[j].load():0;
 if(last[j]!=gain){graphic[j].set(hz10[j],gain);graphic[j].u=graphic[j].v=0;last[j]=gain;}
 }
 if(old[HP]!=p[HP])filters[0].set(max(30,p[HP]),0,true);
 const int fs[]={155,320,1450,3200,9500};
 for(int j=0;j<5;j++)if(p[BASS+j]!=old[BASS+j])filters[j+1].set(fs[j],p[BASS+j]);
 if(p[NS]!=old[NS]&&sp){int n=-p[NS];speex_preprocess_ctl(sp,18,&n);}
 copy(p,p+N,old);
 float power=0,diff=0,pk=0,top=0,lastHF=prev;
 for(int i=0;i<480;i++){
  float x=dry[i];pk=max(pk,fabs(x));float z=x-lastHF;lastHF=x;
  diff+=z*z;top=max(top,fabs(z));power+=x*x;
  if(p[HP])x=filters[0].step(x);
  frame[i]=pcm(x);
 }
 prev=lastHF;
 float rms=sqrtf(power/480),hf=sqrtf(diff/480),level=db(rms);
 float trans=clamp((hf/(.00015f+floorHF)-2)/6,0.f,1.f)*clamp((top/(hf+.00001f)-3)/5,0.f,1.f)*clamp(hf/(rms+.00001f)*2,0.f,1.f);
 floorHF+=.08f*(hf-floorHF);
 duck=min(duck+.23f,1-trans*p[CLICK]*.009f);
 if(p[NS]&&sp)speex_preprocess_run(sp,frame);
 if(level>p[GATE])hold=14;else if(hold)hold--;
 float target=(hold||p[GATE]<=-80)?1:amp(max(-22.f,(level-p[GATE])*1.65f));
 if(p[AUTO]&&level>max(-55,p[GATE]+3))agc+=.008f*(clamp(-21-level,-9.f,9.f)-agc);
 float make=amp(p[GAIN]+(p[AUTO]?agc:0)),lim=amp(p[LIMIT]),op=0;
 float attack=expf(-1.f/(48*p[ATT])),release=expf(-1.f/(48*p[REL]));
 float re[5]{},im[5]{},sn[5],cs[5],co[5]={1,1,1,1,1},si[5]{};
 for(int j=0;j<5;j++){sn[j]=sinf(fs[j]*6.2831853f/48000);cs[j]=cosf(fs[j]*6.2831853f/48000);}
 for(int i=0;i<480;i++){
  ge+=(target-ge)*(target>ge?.015f:.00021f);
  float x=frame[i]/32768.f*ge*duck;
  if(!native)for(int j=1;j<=5;j++)x=filters[j].step(x);
  if(eq)for(int j=0;j<10;j++)if(last[j])x=graphic[j].step(x);
  lp+=.54f*(x-lp);
  float h=x-lp;
  float goal=fabs(h)>.025f+fabs(lp)*.42f?amp(-p[ESS]):1.f;
  ds+=(goal-ds)*(goal<ds?.08f:.00045f);
  if(p[ESS])x=lp+ds*h;
  if(!native){
  slow+=.003f*(x*x-slow);
  float want=max(0.f,db(sqrtf(max(slow,0.f)))-p[THR])*(1-1.f/p[RATIO]);
  float a=want>comp?attack:release;comp=a*comp+(1-a)*want;
  x*=amp(-comp)*make;
  float ax=fabs(x);
  if(ax>.86f*lim)x=copysignf(lim*(.86f+.14f*tanhf((ax/lim-.86f)/.14f)),x);
  }else x=clamp(x,-1.f,1.f);
  if(p[BYP])x=dry[i];
  if(bus.mute)x=0;
  out[i]=x;op=max(op,fabs(x));
  for(int j=0;j<5;j++){
   re[j]+=x*co[j];im[j]+=x*si[j];
   float c=co[j]*cs[j]-si[j]*sn[j];si[j]=si[j]*cs[j]+co[j]*sn[j];co[j]=c;
  }
 }
 for(int j=0;j<5;j++)peak(bus.bands[j],hypotf(re[j],im[j])/240);
 peak(bus.in,pk);peak(bus.out,op);bus.reduction=(native||p[BYP])?0:comp;finish();
 }
 void finish(){
 if(bus.listen){
  unsigned start=bus.wr;
  if(start-bus.rd<32768-480){
   for(int i=0;i<480;i++)bus.monitor[(start+i)%32768]=pcm(out[i]*.5f);
   bus.wr=start+480;
  }
 }
 int pos=bus.pos;
 if(pos>=0&&pos+480<=countMax){
  for(int i=0;i<480;i++){bus.raw[pos+i]=pcm(dry[i]);bus.wet[pos+i]=pcm(out[i]);}
  bus.pos.compare_exchange_strong(pos,pos+480);
 }
 bus.ticks++;
 }
 void render(unsigned long n){
 for(unsigned long i=0;i<n;i++){float x=src?src[i]:0;dry[k]=isfinite(x)?clamp(x,-1.f,1.f):0;if(dst)dst[i]=bus.mute?0:out[k];if(++k==480){k=0;block();}}
 }
};
using U=unsigned long;using V=void*;
struct Descriptor{
 U id;const char*label;int props;const char *name,*maker,*copyright;
 U ports;const int*flags;const char*const*names;const void*hints;V data;
 V(*create)(const Descriptor*,U);void(*connect)(V,U,float*);void(*activate)(V);void(*run)(V,U);
 void(*add)(V,U);void(*gain)(V,float);void(*deactivate)(V);void(*cleanup)(V);
};
static const int flags[]={9,10};static const char*names[]={"Input","Output"};
static struct Hint{int flags;float lo,hi;} hints[2]{};
static const Descriptor desc={574381,"dm30voice",0,"DM30 Voice","Maono Link Linux","MIT",2,flags,names,hints,nullptr,
 [](const Descriptor*,U rate)->V{bus.rate=rate;return rate==48000?new DSP:nullptr;},
 [](V h,U i,float*d){(i?((DSP*)h)->dst:((DSP*)h)->src)=d;},nullptr,
 [](V h,U n){((DSP*)h)->render(n);},nullptr,nullptr,nullptr,[](V h){delete (DSP*)h;}};
extern "C" const Descriptor*ladspa_descriptor(U i){return i?nullptr:&desc;}
