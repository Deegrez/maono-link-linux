#pragma once
#include <sstream>
extern "C" {
void cairo_new_path(W);
W cairo_image_surface_create(int,int,int);W cairo_create(W);void cairo_destroy(W);void cairo_surface_destroy(W);int cairo_surface_write_to_png(W,const char*);
void cairo_save(W);void cairo_restore(W);void cairo_scale(W,double,double);void cairo_translate(W,double,double);
void cairo_set_source_rgba(W,double,double,double,double);void cairo_arc(W,double,double,double,double,double);void cairo_fill(W);void cairo_paint(W);void cairo_set_line_cap(W,int);void cairo_close_path(W);
void cairo_select_font_face(W,const char*,int,int);void cairo_set_font_size(W,double);void cairo_show_text(W,const char*);void cairo_text_extents(W,const char*,double*);
W cairo_pattern_create_linear(double,double,double,double);W cairo_pattern_create_radial(double,double,double,double,double,double);
void cairo_pattern_add_color_stop_rgba(W,double,double,double,double,double);void cairo_set_source(W,W);void cairo_pattern_destroy(W);
void gtk_widget_add_events(W,int);int gdk_event_get_coords(W,double*,double*);int gdk_event_get_button(W,unsigned*);int gdk_event_get_keyval(W,unsigned*);int gdk_event_get_state(W,unsigned*);
int gtk_widget_get_sensitive(W);const char*gtk_label_get_text(W);double gtk_progress_bar_get_fraction(W);
}
namespace studio{
using Fn=function<void()>;using Drag=function<void(double)>;
W c,canvas;
bool demo=false,hot=false;
int focus=-1,shift=0,scrollY=0,scrollMax=0;
bool opened[8]{},inSheet=false;
constexpr int top=78,bottom=603;
extern "C" void cairo_rectangle(W,double,double,double,double);
extern "C" void cairo_clip(W);
extern "C" int gdk_event_get_scroll_deltas(W,double*,double*);
double mx=-1,my=-1,zoom=1,ox,oy;
const int bg=0x101113,panel=0x1c1e22,tile=0x282b30,edge=0x373a40,fg=0xf5f6f7,mut=0xa8adb6,gold=0xffbc38,mint=0x55e1ad,dim=0x757983;
constexpr double pi=M_PI;
struct Target{double x,y,w,h;Fn click;Drag drag;function<void(int)> step;
 bool over(){return mx>=x&&my>=y&&mx<x+w&&my<y+h;}};
vector<Target> targets;
Drag dragging;
void ink(int k,double a=1){cairo_set_source_rgba(c,(k>>16&255)/255.,(k>>8&255)/255.,(k&255)/255.,a);}
void gradient(double x,double y,double x2,double y2,initializer_list<int> cols){
 auto p=cairo_pattern_create_linear(x,y,x2,y2);int i=0;
 for(int k:cols)cairo_pattern_add_color_stop_rgba(p,i++/(cols.size()-1.),(k>>16&255)/255.,(k>>8&255)/255.,(k&255)/255.,1);
 cairo_set_source(c,p);cairo_pattern_destroy(p);
}
void glow(double x,double y,double w,double h,int k,double a){
 cairo_save(c);cairo_translate(c,x,y);cairo_scale(c,w,h);
 W p=cairo_pattern_create_radial(0,0,0,0,0,1);
 cairo_pattern_add_color_stop_rgba(p,0,(k>>16&255)/255.,(k>>8&255)/255.,(k&255)/255.,a);
 cairo_pattern_add_color_stop_rgba(p,1,0,0,0,0);
 cairo_set_source(c,p);cairo_arc(c,0,0,1,0,2*pi);cairo_fill(c);cairo_pattern_destroy(p);cairo_restore(c);
}
void rect(double x,double y,double w,double h,double r,int k,double pen=0){
 if(w<=0||h<=0)return;
 if(k>=0)ink(k);r=min({r,w*.5,h*.5});
 cairo_arc(c,x+w-r,y+r,r,-pi/2,0);cairo_arc(c,x+w-r,y+h-r,r,0,pi/2);cairo_arc(c,x+r,y+h-r,r,pi/2,pi);cairo_arc(c,x+r,y+r,r,pi,pi*1.5);cairo_close_path(c);
 if(pen){cairo_set_line_width(c,pen);cairo_stroke(c);}else cairo_fill(c);
}
void dot(double x,double y,double r,int k,double pen=0){rect(x-r,y-r,2*r,2*r,r,k,pen);}
void line(double x,double y,double u,double v,int k,double pen=1){ink(k);cairo_set_line_width(c,pen);cairo_move_to(c,x,y);cairo_line_to(c,u,v);cairo_stroke(c);}
void txt(double x,double y,S s,double size=14,int k=fg,bool bold=false,int align=0,double width=600){
 cairo_select_font_face(c,"DejaVu Sans",0,bold);cairo_set_font_size(c,size);
 double e[6];cairo_text_extents(c,s.c_str(),e);if(e[4]>width)cairo_set_font_size(c,size*width/e[4]);
 cairo_text_extents(c,s.c_str(),e);ink(k);cairo_move_to(c,x-e[4]*align/2,y+size*.35);cairo_show_text(c,s.c_str());cairo_new_path(c);
}
void lines(double x,double y,S s){istringstream ss(s);while(getline(ss,s)){txt(x,y,s,13,mut,false,0,550);y+=22;}}
bool hit(double x,double y,double w,double h,Fn f,Drag d={},function<void(int)> step={}){
 if(!f&&!d)return false;
 double localY=y;
 if(inSheet){
   y+=shift;
   double end=min(double(bottom),y+h);
   y=max(y,double(top));h=end-y;
   if(h<=0)return false;
 }
 if(focus==int(targets.size()))rect(x-2,localY-2,w+4,h+4,9,fg,1);
 targets.push_back({x,y,w,h,f,d,step});return targets.back().over();
}
void icon(double x,double y,int id,int k){
 auto l=[=](double a,double b,double u,double v){line(x+a,y+b,x+u,y+v,k,1.8);};
 switch(id){
 case 0:for(int i=-1;i<=1;i++){int a=i*7,b=i?3:-3;l(a,-8,a,b-3);l(a,b+3,a,8);dot(x+a,y+b,2.4,k,1.6);}break;
 case 1:case 4:dot(x,y,id==1?4.5:6.8,k,1.8);if(id==4)dot(x,y,2.4,k,1.6);
 for(int j=0;j<8;j++){double a=cos(j*pi/4),b=sin(j*pi/4);l(7.5*a,7.5*b,9.5*a,9.5*b);}break;
 case 2:for(int j=-2;j<=2;j++){int h=j==0?9:j==-1?5:j==1?6:2;l(j*4,-h,j*4,h);}break;
 case 3:dot(x,y,9,k,1.7);dot(x,y,4,k);break;
 case 5:l(-5,-2,0,3);l(0,3,5,-2);break;
 case 6:rect(x-3.5,y-10,7,13,4,k,1.7);ink(k);cairo_arc(c,x,y-1,7,0,pi);cairo_stroke(c);l(0,6,0,9);l(-3,9,3,9);break;
 case 7:ink(k);cairo_set_line_width(c,1.7);cairo_arc(c,x,y,8,pi,pi*2);cairo_stroke(c);for(int i:{-8,5})rect(x+i,y,3,7,1,k,1.6);break;
 case 9:for(int j=-1;j<=1;j++){double p=j*6;l(p,-7,p,7);dot(x+p,y+(j?3:-3),2.6,k);}break;
 case 8:l(-5,0,-1,4);l(-1,4,6,-4);break;
 }
}
void btn(int x,int y,int w,S name,Fn f,bool primary=false,bool enabled=true,int h=38){
 bool hover=enabled&&hit(x,y,w,h,f);
 rect(x,y,w,h,9,!enabled?0x23252a:primary?(hover?0xffcf66:gold):(hover?0x3c4047:tile));
 txt(x+w*.5,y+h*.5,name,13,!enabled?dim:primary?bg:fg,primary,1,w-14);
}
void toggle(int x,int y,bool val,Fn f,bool ok=true){
 bool hover=ok&&hit(x-4,y-15,50,30,f);
 rect(x,y-11,41,22,11,!ok?tile:val?gold:hover?dim:0x484c55);
 dot(x+(val?30:11),y,8,!ok?edge:val?bg:fg);
}
void slider(int x,int y,int w,int v,int lo,int hi,function<void(int)> set,bool ok=true){
 double a=x+w*clamp((v-lo)/double(hi-lo),0.,1.);
 bool hover=ok&&hit(x-7,y-12,w+14,24,{},[=](double p){set(clamp(int(round(lo+(hi-lo)*(p-x)/w)),lo,hi));},[=](int n){set(clamp(v+n,lo,hi));});
 rect(x,y-2.5,w,5,3,edge);if(ok){rect(x,y-2.5,a-x,5,3,gold);dot(a,y,hover?8:6.5,gold);dot(a,y,2.5,0x684207);}
}
struct Menu{int x,y,w,index;vector<S> options;function<void(int)> select;int offset=0;};
Menu menu;
void dropdown(int x,int y,int w,vector<S> items,int idx,function<void(int)> select,bool ok=true){
 idx=clamp(idx,0,int(items.size())-1);
 int anchor=y+shift;bool hover=ok&&hit(x,y,w,38,[=]{menu={x,anchor,w,idx,items,select,min(max(0,idx-5),max(0,int(items.size())-15))};});
 rect(x,y,w,38,9,hover?edge:tile);txt(x+13,y+19,items[idx],14,ok?fg:dim,false,0,w-45);icon(x+w-18,y+19,5,mut);
}
void popup(){
 if(menu.options.empty())return;
 targets.clear();int n=menu.options.size(),x=menu.x,w=menu.w,m=min(n,15),y=menu.y+42; if(y+m*36>638)y=max(10,menu.y-m*36-5);
 ink(bg,.46);cairo_paint(c);hit(0,0,950,650,[]{menu={};});
 rect(x-4,y-4,w+8,m*36+8,11,edge);
 for(int i=0;i<m;i++){
 int j=menu.offset+i;
 auto go=[j]{auto fn=menu.select;menu={};fn(j);};
 bool hover=hit(x,y,w,36,go);
 rect(x,y,w,36,6,hover?0x464951:j==menu.index?0x51412a:tile);
 txt(x+10,y+18,menu.options[j],13,j==menu.index?gold:fg,false,0,w-20);
 y+=36;
 }
 if(n>m)rect(x+w-3,y-m*36+menu.offset*m*36./n,3,m*m*36./n,1,gold);
}
Values sample{{8246,1},{8247,65},{8248,3},{8227,96},{8242,1},{8229,0},{8230,1},{8236,1},{8231,-18},{8237,-3},{8250,0},{8251,35}};
int val(int a){return demo?sample.at(a):getField(a);}
bool ready(int a){return demo||gtk_widget_get_sensitive(fields.at(a).w);}
S labelOf(W w,S fake=""){return demo?fake:gtk_label_get_text(w);}
int colors[]={0xe9f3ff,0xff5564,0xff8842,0xffcf46,0x46e397,0x3ddfe2,0x5790ff,0xc677ff,0x8c74ff};
int colorId(int i){return hw.pid==257?i+1:hw.pid==262&&i==0?8:i;}
void rainbow(double x,double y,double w){gradient(x,y,x+w,y,{0xff5066,0xffc635,0x66eb9f,0x47cfff,0x996afa,0xff68da});}
void product(){
 int n=colorId(val(8248)),k=colors[n];
 double power=(demo||actual.count(8246))&&val(8246)?val(8247)*.01:0;
 cairo_save(c);cairo_translate(c,164,137);
 glow(0,105,141,127,0x68707c,.44);
 glow(0,201,112,21,k,power*.59);
 glow(0,195,91,55,k,power*.33);
 gradient(-54,0,54,0,{0x0a0a0c,0x595b60,0x17181a,0x080809,0x303134});rect(-54,106,108,18,8,-1);
 for(int s:{-1,1}){
 gradient(46*s,0,60*s,0,{0x090a0d,0x494c50,0x151619,0x090909});rect(s>0?46:-60,102,14,25,4,-1);}
 gradient(-46,0,46,0,{0x17181b,0x73767a,0x393a3c,0x26272a,0x101115,0x08090a,0x343539});rect(-46,0,92,190,20,-1);
 gradient(-45,0,45,0,{0x111215,0x515459,0x393a3d,0x212327,0x121314,0x080809,0x242527});rect(-45,2,90,103,19,-1);
 for(int j=0;j<26;j++)for(int i=-14;i<=14;i++){
 double x=i*3+(j%2)*1.5,y=5+j*2.85+.0016*x*x;
 if(y<21&&pow(max(0.,abs(x)-24),2)+pow(y-21,2)>290)continue;
 dot(x,y,1.12,0x090a0b);}
 gradient(-46,0,46,0,{0x0b0c0e,0x424449,0x202226,0x17181a,0x101113,0x08090b,0x2d2e31});
 rect(-46,81,92,113,9,-1);rect(-46,82,92,3,1,0x08090a);
 txt(0,99,"maono",11,0xc7c8ca,true,1);
 dot(0,131,20,0x08090a);gradient(-15,114,10,150,{0x82858a,0x17191b,0x454648});dot(0,131,18,-1);
 gradient(-12,117,15,144,{0x4e5053,0x191b1d,0x111215});dot(0,131,15,-1);
 line(0,118,0,122,fg,1.5);
 int led=hwMute==0||b.mute?0xff5961:mint;glow(0,162,9,9,led,.5);dot(0,162,2.2,led);
 rect(-44,183,88,11,5,0x08090b);
 if(power){glow(0,186,73,14,k,power);if(n==8)rainbow(-45,186,90);else ink(k,.25+.75*power);rect(-45,183,90,6,3,-1);}
 cairo_restore(c);
}
#include "profileui.h"
bool advanced=false;
void setMode(bool full){
 if(advanced==full)return;
 advanced=full;focus=-1;scrollY=0;fill_n(opened,8,false);menu={};dragging={};
 if(!demo){
 auto dest=config.parent_path()/"interface-mode";
 ofstream out(dest);out<<(advanced?"advanced":"basic")<<endl;
 if(!out)say(tr("","Could not save interface mode."));
 }
}
void profileBar(){
 txt(354,83,tr("","Profile"),12,mut);
 dropdown(445,64,256,profileNames(),profile,selectProfile);
 btn(711,64,39,"+",[]{editProfile(0);},false,!busy()&&!protectedConfig&&names.size()<maxProfiles);
 bool custom=!builtIn(profile);
 btn(760,64,148,tr("","Actions  ▾"),[custom,anchor=64+shift]{
 vector<S> acts=custom?vector<S>{tr("","Rename"),tr("","Delete profile"),tr("","Import"),tr("","Export")}:vector<S>{tr("","Reset processing"),tr("","Import"),tr("","Export")};
 acts.insert(acts.begin(),tr("","Duplicate"));
 menu={670,anchor,238,0,acts,[custom](int j){
 if(j==0){editProfile(0);return;}--j;
 if(custom&&j<2)editProfile(j+1);
 else if(!custom&&j==0)editProfile(3);
 else transfer(j==(custom?3:2));}};
 },false,!busy()&&!protectedConfig);
}
void frame(){
 ink(bg);cairo_paint(c);cairo_set_line_cap(c,1);
 for(int i=0;i<5;i++){int a[]={5,11,7,13,5};line(24+i*6,33-a[i],24+i*6,33+a[i],gold,3.8);}
 txt(59,33,"Maono",17,fg,true);txt(126,33,"Link Linux",16,gold,true,0,98);
 rect(670,12,260,42,11,panel);
 for(int j=0;j<2;j++){
 int x=674+j*109,w=j?143:105;
 bool over=hit(x,16,w,34,[j]{setMode(j);});
 if(advanced==j||over)rect(x,16,w,34,8,advanced==j?gold:edge);
 txt(x+w/2,33,j?tr("","Advanced"):tr("","Basic"),13,advanced==j?bg:fg,true,1);
 }
 line(0,65,950,65,0x26282c);
 rect(20,83,288,548,18,panel);
 S name=hw.model.empty()?hw.desc:hw.model;
 if(hw.pid==257)name="DM30 RGB";if(name.empty())name=tr("","No microphone");
 vector<S> input={tr("","No input")};for(auto&s:shown)input.push_back(s.desc+"  #"+to_string(s.id));
 int idx=demo?0:max(0,gtk_combo_box_get_active(sourceBox));
 bool hov=!busy()&&hit(33,91,262,42,[=]{menu={32,92,420,idx,input,[](int i){if(!busy())gtk_combo_box_set_active(sourceBox,i);},min(max(0,idx-5),max(0,int(input.size())-15))};});
 txt(41,111,name,19,hov?gold:fg,true,0,219);icon(273,111,5,mut);
 if(hw.pid==257||hw.pid==262)product();
 else{glow(164,235,134,116,0x565960,.45);cairo_save(c);cairo_translate(c,164,235);cairo_scale(c,4,4);icon(0,0,6,mut);cairo_restore(c);txt(164,314,hw.id,13,mut,false,1);}
 if(offlineInput()){
 txt(164,365,tr("","Disconnected"),16,fg,true,1);
 txt(164,398,tr("","Select an input above"),13,mut,false,1);
 txt(164,420,tr("","or connect a microphone."),13,mut,false,1);
 return;
 }
 bool off=hwMute==0||b.mute;
 bool mh=hit(41,354,246,38,mute);rect(41,354,246,38,10,off?0x542a30:mh?edge:tile);
 icon(65,373,6,off?0xff7179:fg);if(off)line(57,365,73,381,0xff7179,2);
 txt(178,373,off?tr("","Unmute microphone"):hwMute<0&&!demo?tr("","Mute virtual input"):tr("","Mute microphone"),13,off?0xff9399:fg,true,1,202);
 for(int i=0;i<2;i++){
 int y=420+i*24;txt(41,y,i?tr("","Output"):tr("","Input"),12,mut);
 double p=demo?.55+i*.12:clamp((db(peaks[i])+60.)/60.,0.,1.);
 for(int j=0;j<28;j++)rect(95+j*4.5,y-4,3,8,1,j>=28*p?edge:j<21?mint:j<26?gold:0xff6666);
 txt(287,y,labelOf(num[i],i?tr("","−19 dB"):tr("","−27 dB")),12,fg,false,2,63);
 }
 line(41,467,287,467,edge);
 for(int i=0;i<2;i++){
 W w=i?hp:mic;int v=demo?(i?53:100):int(gtk_range_get_value(w)),y=492+i*67;
 bool ok=demo||gtk_widget_get_sensitive(w);
 bool can=i&&spkMute>=0&&hit(34,y-15,205,30,[]{control("Speaker Playback Switch",!spkMute);refresh();});
 icon(51,y,6+i,can?gold:mut);if(i&&spkMute==0)line(42,y-8,59,y+8,0xff7777,2);
 txt(68,y,i?tr("","Headphone volume"):tr("","Microphone gain"),13,can?gold:fg,false,0,137);
 if(i&&(demo||spkMute>=0)){rect(211,y-7,28,14,7,spkMute==0?edge:gold);dot(spkMute==0?218:232,y,5,spkMute==0?mut:bg);}
 txt(287,y,ok?to_string(v)+" %":"—",13,mut,false,2,43);
 slider(44,y+27,240,v,0,100,[w](int a){gtk_range_set_value(w,a);},ok);
 }
}
void hwSwitch(int x,int y,int a){toggle(x,y,val(a),[a]{putField(a,!getField(a));},ready(a));}
void hwSlide(int x,int y,int w,int a,int lo,int hi,S title){
 bool ok=ready(a);txt(x,y,title,14,lo<0?mut:fg);
 txt(x+w,y,ok?to_string(val(a))+(a==8251?" / 40":lo<0?tr(""," dB"):" %"):"—",14,ok?gold:dim,true,2);
 slider(x,y+28,w,val(a),lo,hi,[a](int v){putField(a,v);},ok);
}
void tones(int y){
 for(int j=0;j<4;j++){
 int w=advanced?131:68,x=advanced?354+j*141:430+j*74;bool on=val(8242)==j&&ready(8242);
 int h=advanced?40:36;
 bool over=ready(8242)&&hit(x,y,w,h,[j]{putField(8242,j);});
 rect(x,y,w,h,8,on?0x3c3221:over?edge:tile);
 if(on)rect(x+.5,y+.5,w-1,h-1,8,gold,1);
 int k=on?gold:ready(8242)?fg:dim;
 const int bars[4][7]={{4,9,13,16,13,9,4},{13,17,14,9,6,4,3},{4,10,5,14,7,17,5},{3,5,7,9,13,17,12}};
 for(int u=0;u<7;u++){
 int size=(bars[j][u]+1)/2,cx=x+w/2-9+3*u,cy=y+h/2;
 line(cx,cy-size,cx,cy+size,k,1.8);
 }
 if(over)txt(x+w/2,y+h+10,tr("","Preset ")+to_string(j+1),11,gold,false,1);

 }
}
void hardware(){
 constexpr bool light=false;
 bool ok=demo||(!busy()&&hidAccess&&active&&active==device&&!hardwareID.empty());
 {
 rect(332,155,598,190,16,panel);
 txt(354,182,"Tone",16,fg,true);
 txt(908,183,tr("","Device settings"),13,mut,false,2);
 tones(216);
 hwSlide(354,291,554,8227,0,100,tr("","Base gain"));
 for(int j=0;j<2;j++){
 int x=332+j*307;rect(x,359,291,129,16,panel);txt(x+21,388,j?tr("","Limiter"):tr("","Compressor"),16,fg,true);hwSwitch(x+229,388,j?8236:8230);
 hwSlide(x+22,427,247,j?8237:8231,j?-40:-80,0,tr("","Threshold"));
 }
 }
 txt(333,530,tr("","Audio  ·  ")+profileName(profile),13,mut,false,0,270);
 btn(618,511,151,tr("","Save"),[]{savePart(false);},false,ok&&(demo||!actual.empty()));
 btn(779,511,151,tr("","Load"),[]{preview(slotIds[profile],0);},false,ok);
 line(332,569,930,569,edge);
 btn(332,586,117,tr("","Refresh"),[]{enqueue(false,false,true);},false,ok);
 btn(459,586,119,tr("","Revert"),[]{preview(-1,0);},false,ok);
 btn(735,586,195,tr("","Apply audio"),[]{enqueue(true,false);},true,ok);
 bool changed=false;for(auto [a,v]:actual)if(partOf(a)==0&&getField(a)!=v)changed=true;
 S msg=labelOf(light?lightMsg:chipMsg,tr("","Read: 10 of 10 • USB"));
 if(changed&&!busy()&&(msg.find(tr("","Read:"))==0||msg.find(tr("","Changes"))==0))msg=tr("","Unsaved changes");
 if(msg.find(tr("","Read:"))==0&&!failures)msg=tr("","Synced");
 if(msg.find(tr("","Changes verified"))==0)msg=tr("","Verified");
 S note=labelOf(tip);
 if(note.find(tr("","Clipping"))==0||note.find(tr("","Access denied"))==0||note.find(tr("","Software mute"))==0)txt(332,640,note,12,gold,false,0,594);
 if(msg.size()<46)txt(656,605,msg,12,changed?gold:mut,false,1,143);
 else txt(332,562,msg,12,mut,false,0,598);
}
void softSwitch(int x,int y,W w){toggle(x,y,!demo&&gtk_toggle_button_get_active(w),[w]{gtk_toggle_button_set_active(w,!gtk_toggle_button_get_active(w));});}
#include "extras.h"
#include "curveui.h"
void testing(){
 rect(332,155,598,298,16,panel);txt(354,187,tr("","Voice calibration"),18,fg,true);txt(906,187,tr("","20 seconds"),14,gold,true,2);
 txt(354,221,tr("","5 seconds each for silence, typing, speech and both."),13,mut);
 for(int j=0;j<256;j++){double h=demo?abs(sin(j*.07)*cos(j*.25))*34:trace[j]*38;line(355+2.15*j,284-h,355+2.15*j,285+h,mint,1.3);}
 lines(354,349,labelOf(test,tr("","Use headphones. Others can hear the test during calls.")));
 btn(332,467,178,tr("","Record test"),startTest,true,!playing&&!recording);
 btn(522,467,106,tr("","Stop"),stopTest);btn(640,467,290,tr("","Apply threshold"),[]{stored[profile][GATE]=proposed;apply(profile);},false,!demo&&gtk_widget_get_sensitive(savebtn));
 for(int i=0;i<2;i++){int x=332+307*i;btn(x,519,178,i?tr("","Play processed"):tr("","Play original"),[i]{playback(i);},false,samples&&!playing&&!recording);
 btn(x+187,519,104,"WAV",[i]{exportWav(i);},false,samples&&!recording);}
 btn(332,571,226,playing?tr("","Stop playback"):tr("","Headphone monitoring"),listen,false,!recording);
 txt(579,590,tr("","Check your audio before joining a call."),13,mut);
}
void systemPage(){
 rect(332,395,598,147,16,panel);
 txt(354,420,labelOf(chipModel,"DM30 RGB   •   352f:0101   •   /dev/hidraw0"),14,fg,true,0,550);lines(354,450,labelOf(info,tr("","ALSA   1     •     PipeWire ID   47     •     Virtual input   92\nFilter rate   48000 Hz")));
 txt(354,511,hot?tr("","Ctrl + Alt + M    •    Toggle microphone mute"):tr("","Global shortcut unavailable"),13,mut);
 btn(332,564,215,tr("","Reconnect"),[]{stopTest();connectAudio();});
 btn(561,564,194,tr("","Hide to tray"),dock::minimize);
 btn(769,564,161,tr("","Quit"),dock::quit,false,!busy());
}
#include "single.h"
void coords(W e){double x=0,y=0;gdk_event_get_coords(e,&x,&y);mx=(x-ox)/zoom;my=(y-oy)/zoom;}
void scrollMenu(int n){menu.offset=clamp(menu.offset+n,0,max(0,int(menu.options.size())-15));}
void attach(){
 advanced=read1(config.parent_path()/"interface-mode")=="advanced";
 canvas=gtk_drawing_area_new();gtk_widget_set_size_request(canvas,760,520);
 gtk_container_add(win,canvas);gtk_widget_add_events(canvas,(1<<8)|(1<<9)|(1<<2)|(1<<21)|(1<<13));
 signalTo(canvas,"draw",[](W w,W ctx,W){render(ctx,gtk_widget_get_allocated_width(w),gtk_widget_get_allocated_height(w));return 1;});
 signalTo(canvas,"button-press-event",[](W,W e,W){
 unsigned button=0;gdk_event_get_button(e,&button);if(button!=1)return 0;
 coords(e);focus=-1;dragging={};
 for(auto i=targets.rbegin();i!=targets.rend();i++)if(i->over()){
 auto t=*i;dragging=t.drag;if(dragging)dragging(mx);else if(t.click)t.click();break;}
 gtk_widget_queue_draw(canvas);return 1;});
 signalTo(canvas,"motion-notify-event",[](W,W e,W){coords(e);unsigned mods=0;gdk_event_get_state(e,&mods);if(!(mods&256))dragging={};if(dragging)dragging(mx);gtk_widget_queue_draw(canvas);return 1;});
 signalTo(canvas,"leave-notify-event",[](W,W,W){mx=my=-1;return 0;});
 signalTo(canvas,"button-release-event",[](W,W,W){dragging={};return 1;});
 signalTo(canvas,"scroll-event",[](W,W e,W){coords(e);int dir=0;
 extern int scrollDir(W,int*);if(!scrollDir(e,&dir)||dir>1){
 double dx=0,dy=0;if(!gdk_event_get_scroll_deltas(e,&dx,&dy)||!dy)return 0;
 if(menu.options.empty()){scrollBy(lround(dy*54));gtk_widget_queue_draw(canvas);return 1;}dir=dy>0;
 }
 if(!menu.options.empty())scrollMenu(dir?1:-1);
 else scrollBy(dir?57:-57);
 gtk_widget_queue_draw(canvas);return 1;});
 signalTo(win,"key-press-event",[](W,W e,W){unsigned k=0,state=0;gdk_event_get_keyval(e,&k);gdk_event_get_state(e,&state);
 int n=targets.size();if(!n)return 0;
 if(k==0xff1b){if(menu.options.empty()){fill_n(opened,8,false);scrollY=0;}menu={};focus=-1;}
 else if(!menu.options.empty()){
 if(k==0xff52||k==0xff54){menu.index=clamp(menu.index+(k==0xff52?-1:1),0,int(menu.options.size())-1);menu.offset=clamp(menu.offset,max(0,menu.index-14),menu.index);}
 else if(k==0xff0d||k==32){auto tmp=menu;menu={};tmp.select(tmp.index);}else return 0;
 }else if(k==0xff55||k==0xff56||k==0xff50||k==0xff57||((k==0xff54||k==0xff52)&&focus<0))
 scrollBy(k==0xff55?-420:k==0xff56?420:k==0xff50?-10000:k==0xff57?10000:k==0xff52?-50:50);
 else if(k==0xff09||k==0xfe20)focus=(focus+n+(state&1?-1:1))%n;
 else if(focus>=0&&focus<n){auto t=targets[focus];if((k==0xff0d||k==32)&&t.click)t.click();else if(k>=0xff51&&k<=0xff54&&t.step)t.step(k==0xff51||k==0xff54?-1:1);else return 0;}
 else return 0;
 gtk_widget_queue_draw(canvas);return 1;});
}
extern "C" int gdk_event_get_scroll_direction(W,int*);
int scrollDir(W e,int*d){return gdk_event_get_scroll_direction(e,d);}
int screenshot(int page,S file){
 demo=true;hw.pid=257;hw.model="DM30";
 originalEQ=draftEQ={20,{0,0,0,-40,-20,-10,0,20,10,-10}};
 if(page==12||page==13){hw={};draftEQ={};opened[page==12?2:1]=true;}
 installScenarios();
 advanced=page!=0&&page!=9;
 if(page>=1&&page<=6){int k[]={3,1,0,4,0,5};opened[page-1]=true;scrollY=73*k[page-1];}
 if(page==10){opened[1]=true;scrollY=73;extra[0][11]=1;eqReadOnly=true;sample[8229]=4;}

 if(page==8){opened[6]=true;scrollY=146;}
 if(page==9){advanced=true;opened[0]=true;scrollY=219;}
 copy(presets10[1],presets10[1]+10,extra[0]);extra[0][10]=1;
 W s=cairo_image_surface_create(0,950,650);W ctx=cairo_create(s);
 render(ctx,950,650);int result=cairo_surface_write_to_png(s,file.c_str());cairo_destroy(ctx);cairo_surface_destroy(s);return result;
}
}
