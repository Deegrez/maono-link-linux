#include "api.h"
W win,combo,sl[N],meter[2],num[2],mic,hp,muteb,mon,tip,dev,graph,tray,info,test,savebtn,autostart,autoobs,spkb,notebook,levels[5];
bool changing=false,recording=false,obs=false,autoStream=false;
int profile=0,before=0,stored[114][N],samples=0,hwMute=-1,spkMute=-1,proposed=-50;
atomic<bool> playing{false},cancel{false},playerr{false};
float trace[256]{},peaks[2]{};
fs::path config,boot;
// Legacy on-disk identifiers. English labels are provided by profileName().
vector<S> names={"Конференция","Стрим","Клавиатура","Дальний голос","Тихий голос","Оригинал"};
const char*controlName(int j){const char*titles[]={tr("","Noise reduction · dB"),tr("","Keyboard clicks · %"),tr("","Expander · dB"),tr("","Low cut · Hz"),tr("","155 Hz · body"),tr("","320 Hz · boom"),tr("","1.45 kHz · speech"),tr("","3.2 kHz · articulation"),tr("","9.5 kHz · air"),tr("","De-esser · dB"),tr("","Threshold · dB"),tr("","Ratio · N : 1"),tr("","Attack · ms"),tr("","Release · ms"),tr("","Volume · dB"),tr("","Limiter · dB"),tr("","Auto gain"),tr("","Disable PC filters")};return titles[j];}
void text(W w,const S&s){gtk_label_set_text(w,s.c_str());}
void say(S s){text(tip,s);}
template<class F> void signalTo(W w,const char*sig,F f){g_signal_connect_data(w,sig,(void(*)())+f,nullptr,nullptr,0);}
void on(W w,const char*sig,function<void()>f){
 auto cb=[](W,W data){(*static_cast<function<void()>*>(data))();};
 g_signal_connect_data(w,sig,(void(*)())+cb,new function<void()>(f),nullptr,0);
}
W put(W p,W w,bool grow=false){gtk_box_pack_start(p,w,grow,grow,0);return w;}
W box(W p,int dir=0,bool grow=false){return put(p,gtk_box_new(dir,9),grow);}
W label(W p,S s,bool grow=false,const char*style="line"){
 auto w=put(p,gtk_label_new(s.c_str()),grow);gtk_label_set_xalign(w,0);gtk_widget_set_name(w,style);return w;
}
W button(W p,S s,function<void()>f,bool hot=false){auto w=put(p,gtk_button_new_with_label(s.c_str()));if(hot)gtk_widget_set_name(w,"hot");on(w,"clicked",f);return w;}
W page(const char*title){auto p=gtk_box_new(1,6);gtk_container_set_border_width(p,14);gtk_notebook_append_page(notebook,p,gtk_label_new(title));return p;}
W scale(W p,S name,int lo,int hi,function<void(int)>f){
 auto row=box(p);gtk_widget_set_size_request(label(row,name),194,-1);
 W w=put(row,gtk_scale_new_with_range(0,lo,hi,1),true);gtk_scale_set_digits(w,0);
 on(w,"value-changed",[=]{if(!changing)f(lround(gtk_range_get_value(w)));});return w;
}
#include "profiles.h"
S profileName(int i){
 if(!builtIn(i))return names[i];
 const char*base[]={"Conference","Stream","Keyboard","Distant voice","Quiet voice","Original"};
 const char*task[]={"Call + typing","Game streaming","Discord","Podcast","Video narration","Late-night call","Noisy office","Recording for editing"};
 return i<6?base[i]:task[slotIds[i]-taskBase];
}
vector<S> profileNames(){vector<S> result;for(int i=0;i<int(names.size());i++)result.push_back(profileName(i));return result;}
void apply(int n){
 if(n<0||n>=int(names.size()))return;
 changing=true;profile=n;for(int j=0;j<XN;j++)b.extra[j]=extra[n][j];
 for(int j=0;j<N;j++){int z=stored[n][j];b.v[j]=z;if(j<AUTO)gtk_range_set_value(sl[j],z);else gtk_toggle_button_set_active(sl[j],z);}
 changing=false;if(!save()){say(tr("","Cannot save profiles. Check settings.profiles25."));return;}if(b.nativeEq){say(b.cleanup?tr("","Post-processing profile selected"):tr("","Post-processing off"));return;}say(stored[n][BYP]?tr("","Processing off. Sending original audio."):tr("","Profile saved automatically."));
}
void param(W p,int j){
 if(j<AUTO)sl[j]=scale(p,controlName(j),low[j],high[j],[=](int z){b.v[j]=stored[profile][j]=z;save();});
 else {sl[j]=put(p,gtk_check_button_new_with_label(controlName(j)));on(sl[j],"toggled",[=]{if(!changing){b.v[j]=stored[profile][j]=gtk_toggle_button_get_active(sl[j]);save();}});}
}
S choose(bool write,S title,S filename){
 W dlg=gtk_file_chooser_dialog_new(title.c_str(),win,write?1:0,tr("","Cancel"),-6,write?tr("","Save"):tr("","Open"),-3,(const char*)nullptr);
 if(write){gtk_file_chooser_set_current_name(dlg,filename.c_str());gtk_file_chooser_set_do_overwrite_confirmation(dlg,1);}
 S file;if(gtk_dialog_run(dlg)==-3){char*p=gtk_file_chooser_get_filename(dlg);if(p){file=p;g_free(p);}}
 gtk_widget_destroy(dlg);return file;
}
void transfer(bool writing){
 S file=choose(writing,tr("","Current profile settings"),"maono.profile");if(file.empty())return;
 if(writing){ofstream o(file);o<<"MS23\n";for(int x:stored[profile])o<<x<<' ';for(int x:extra[profile])o<<x<<' ';o.flush();say(o?tr("","Profile saved."):tr("","Could not save profile."));}
 else{ifstream in(file);S id;int tmp[N];in>>id;if(id!="DM30v1"&&id!="MS23"){say(tr("","Invalid format."));return;}
 for(int i=0;i<N;i++)if(!(in>>tmp[i])||tmp[i]<low[i]||tmp[i]>high[i]){say(tr("","Invalid parameters."));return;}
 int tail[XN]{};tail[12]=60;
 if(id=="MS23"&&!readExtra(in,tail)){say(tr("","Invalid EQ or profile data."));return;}
 copy(tail,tail+XN,extra[profile]);copy(tmp,tmp+N,stored[profile]);apply(profile);}
}
void refresh(){
 changing=true;
 int a=control("Mic Capture Volume"),h=control("Speaker Playback Volume");hwMute=control("Mic Capture Switch");spkMute=control("Speaker Playback Switch");
 gtk_widget_set_sensitive(mic,a>=0);gtk_widget_set_sensitive(hp,h>=0);gtk_widget_set_sensitive(spkb,spkMute>=0);
 if(a>=0)gtk_range_set_value(mic,a);
 if(h>=0)gtk_range_set_value(hp,h);
 gtk_button_set_label(spkb,spkMute==0?tr("","Enable headphones"):tr("","Mute headphones"));
 gtk_button_set_label(muteb,(!hwMute||b.mute)?tr("","Unmute microphone"):hwMute<0?tr("","Mute virtual input"):tr("","Mute microphone"));
 changing=false;
}
void mute(){
 bool newmute=hwMute!=0&&!b.mute;
 if(!device)return; if(hwMute>=0&&control("Mic Capture Switch",!newmute)>=0)b.mute=0;else b.mute=newmute;
 refresh();say(b.mute?tr("","Software mute only affects Maono Link Linux."):hwMute==0?tr("","Microphone muted."):tr("","Check the input level."));
}
void playback(bool wet){
 if(playing||recording||samples<=0){say(tr("","Record a test or stop playback first."));return;}
 vector<short> clip(wet?b.wet:b.raw,(wet?b.wet:b.raw)+samples);cancel=false;playing=true;
 thread([v=move(clip)]{
 struct {int format;unsigned rate;unsigned char channels;} fmt{3,48000,1};
 unsigned attr[]={~0u,4800,~0u,~0u,~0u};int error=0;
 W pa=pa_simple_new(nullptr,"Maono Link Linux",1,nullptr,tr("","Voice test"),&fmt,nullptr,attr,&error);
 if(pa){
 for(size_t j=0;j<v.size()&&!cancel;j+=960)if(pa_simple_write(pa,&v[j],2*min<size_t>(960,v.size()-j),&error)<0){playerr=true;break;}
 if(!cancel)pa_simple_drain(pa,&error);
 pa_simple_free(pa);
 }else playerr=true;
 playing=false;}).detach();
}
void listen(){
 if(playing){cancel=true;return;}
 if(!active){say(tr("","Connect your USB microphone first."));return;}
 cancel=false;playing=true; say(tr("","Monitoring through system output. Use headphones only."));
 thread([]{
 struct{int format;unsigned rate;unsigned char channels;} fmt{3,48000,1};
 unsigned attr[]={~0u,3840,~0u,~0u,~0u};int err=0;
 W pa=pa_simple_new(nullptr,"Maono Link Linux",1,nullptr,tr("","Monitoring"),&fmt,nullptr,attr,&err);
 if(pa){
 b.rd=b.wr.load();b.listen=true;
 while(!cancel){
 unsigned r=b.rd.load(),available=b.wr.load()-r;
 if(available<480){usleep(2500);continue;}
 if(available>4800){b.rd=r+available-960;continue;}
 short data[480];for(int j=0;j<480;j++)data[j]=b.monitor[(r+j)%32768];b.rd=r+480;
 if(pa_simple_write(pa,data,sizeof data,&err)<0){playerr=true;break;}
 }
 b.listen=false;pa_simple_free(pa);
 }else playerr=true;
 playing=false;
 }).detach();
}
void exportWav(bool wet){
 if(recording||!samples){say(tr("","Record a test first."));return;}
 auto f=choose(true,tr("","Save WAV"),wet?"maono-voice.wav":"maono-raw.wav");if(f.empty()||recording)return;
 ofstream o(f,ios::binary);auto le=[&](int x,int n=4){o.write((char*)&x,n);};
 o<<"RIFF";le(36+samples*2);o<<"WAVEfmt ";le(16);le(1,2);le(1,2);le(48000);le(96000);le(2,2);le(16,2);o<<"data";le(samples*2);o.write((char*)(wet?b.wet:b.raw),samples*2);o.flush();say(o?tr("","Recording saved."):tr("","Could not write file."));
}
float rms95(short*a){
 float x[100];for(int j=0;j<100;j++){double q=0;for(int k=0;k<2400;k++){double y=*a++/32768.;q+=y*y;}x[j]=db(sqrt(q/2400));}
 sort(x,x+100);return x[94];
}
void analyze(){
 float n=rms95(b.raw),k=rms95(b.raw+240000),v=rms95(b.raw+480000),w=rms95(b.wet+480000),l=rms95(b.wet+240000);
 proposed=clamp(int(round(min(v-7,max(n+7,k+2)))),-65,-25);
 char s[480];snprintf(s,sizeof s,tr("","Room %.0f  ·  keys %.0f  ·  voice %.0f dBFS\nVoice over keys   %+.1f dB before   /   %+.1f dB after\nSuggested expander threshold   %d dB"),n,k,v,v-k,w-l,proposed);
 text(test,s);gtk_widget_set_sensitive(savebtn,v>-65&&v>n+3);
 say(v<=n+3||v< -65?tr("","Voice too quiet. Check input and try again."):v-k<6?tr("","Typing is nearly as loud as speech. Move the mic closer."):tr("","Compare both versions, especially the ends of words."));
}
void stopTest(){cancel=true;if(recording){recording=false;b.pos=-1;samples=0;text(test,tr("","Test stopped. Recording discarded."));}}
void startTest(){
 if(playing||recording)return;
 if(!active||!published||hwMute==0||b.mute){say(tr("","Check the connection and unmute the microphone."));return;}
 gtk_widget_set_sensitive(savebtn,0);samples=0;recording=true;b.pos=0;
}
int draw(W w,W c,W){
 float h=gtk_widget_get_allocated_height(w),a=gtk_widget_get_allocated_width(w);
 cairo_set_source_rgb(c,.14,.18,.22);cairo_set_line_width(c,1);
 for(int j=1;j<4;j++){cairo_move_to(c,0,h*j/4);cairo_line_to(c,a,h*j/4);}cairo_stroke(c);
 cairo_set_source_rgb(c,.26,.84,.73);cairo_set_line_width(c,2);
 for(int j=0;j<256;j++){float y=trace[j]*h*.46;cairo_move_to(c,j*a/256,h/2-y);cairo_line_to(c,j*a/256,h/2+y+.8);}cairo_stroke(c);return 0;
}
extern "C" {
 W XOpenDisplay(const char*);unsigned long XDefaultRootWindow(W);int XGrabKey(W,int,unsigned,unsigned long,int,int,int);
 int XPending(W);int XNextEvent(W,W);unsigned char XKeysymToKeycode(W,unsigned long);
 int XSync(W,int);using Handler=int(*)(W,W);Handler XSetErrorHandler(Handler);
}
W display;bool hotErr=false;
bool hotkey(){
 if(getenv("WAYLAND_DISPLAY"))return false;
 display=XOpenDisplay(nullptr);if(!display)return false;
 int key=XKeysymToKeycode(display,'m');if(!key)return false;
 auto prev=XSetErrorHandler([](W,W){hotErr=true;return 0;});
 for(int mod:{0,2,16,18})XGrabKey(display,key,12|mod,XDefaultRootWindow(display),0,1,1);
 XSync(display,0);XSetErrorHandler(prev);return !hotErr;
}
bool hasObs(){
 error_code ec;
 for(auto&e:fs::directory_iterator("/proc",ec)){
 auto f=e.path().filename().string();if(!isdigit(f[0]))continue;
 S name;ifstream(e.path()/"comm")>>name;if(name=="obs")return true;}
 return false;
}
#include "panel.h"
namespace dock{void quit();void minimize();}
#include "studio.h"
#include "tray.h"
int tick(W){
 static int t=0,last=0,idle=0,retry=0;
 if(display){long event[32];while(XPending(display)){XNextEvent(display,event);if(*(int*)event==2&&t-last>5){mute();last=t;}}}
 if(t%20==0){
 syncSources();
 if(!reg||(active&&active!=device)){stopTest();connectAudio();retry=0;}
 if(device&&!active&&retry<=t){if(!createSource())say(tr("","Filter chain failed to start. Check diagnostics."));retry=t+100;}
 refresh();
 if(autoStream&&!editingProfile&&t%60==0){bool now=hasObs();if(now&&!obs){before=profile;apply(1);}if(!now&&obs&&profile==1)apply(before);obs=now;}
 }
 pump();
 if(playerr.exchange(false))say(tr("","Cannot play through system output."));
 static int prev=0;int ticks=b.ticks;idle=ticks==prev?idle+1:0;prev=ticks;
 if(t%6==0){
 dock::tick();
 text(dev,!reg?tr("","PipeWire disconnected"):!device?tr("","Select input"):!active?tr("","Connecting filter"):!published?tr("","Creating input"):idle>32?tr("","Input ready • no stream"):hwMute==0||b.mute?tr("","Muted"):tr("","Active   /   48 kHz • mono"));
 char st[384];snprintf(st,sizeof st,tr("","ALSA   %s     •     PipeWire ID   %u     •     Virtual input   %u\nFilter rate   %d Hz     •     Blocks processed   %d"),card<0?"—":to_string(card).c_str(),device.load(),published.load(),b.rate.load(),ticks);text(info,st);
 }
 if(active&&idle>150&&t%160==0){stopTest();connectAudio();retry=0;idle=0;}
 if(recording){
 int z=b.pos;
 if(z==countMax){b.pos=-1;recording=false;samples=countMax;analyze();}
 else if(idle>45){stopTest();say(tr("","No audio stream. Check your input and USB connection."));}
 else if(z>=0){
 const char*steps[]={tr("","Stay silent"),tr("","Type without speaking"),tr("","Speak without typing"),tr("","Speak and type")};
 text(test,S(steps[z/240000])+"   ·   "+to_string(5-z/48000%5)+tr(""," s\nStep ")+to_string(1+z/240000)+tr(""," of 4"));}
 }
 float m[]={b.in.exchange(0),b.out.exchange(0)};
 for(int i=0;i<2;i++){
 peaks[i]=max(m[i],peaks[i]*.85f);float d=db(peaks[i]);char s[48];snprintf(s,sizeof s,tr("","%+.1f dB"),d);text(num[i],d< -75?"—":s);
 gtk_progress_bar_set_fraction(meter[i],clamp((d+60.)/60.,0.,1.));
 }
 if(m[0]>.995f) say(tr("","Clipping. Reduce microphone gain."));
 memmove(trace,trace+1,255*sizeof(float));trace[255]=sqrtf(min(m[1],1.f));gtk_widget_queue_draw(graph);
 for(int j=0;j<5;j++)gtk_progress_bar_set_fraction(levels[j],clamp((db(b.bands[j].exchange(0))+72.)/72.,0.,1.));
 if(t%4==0)text(mon,b.listen?tr("","Monitoring"):tr("","Reduction   ")+to_string(int(round(b.reduction.load())))+tr(""," dB"));
 gtk_widget_queue_draw(studio::canvas);t++;return 1;
}
void ui(){
 W css=gtk_css_provider_new();
 gtk_css_provider_load_from_data(css,R"(
 window#base, #base notebook, #base stack, #base header {background:#141a21;color:#e9eff4;}
 #base label {color:#dae4ed;font:14px Sans;}
 #base #title {color:#ffad72;font:bold 22px Sans;}
 #base #note {color:#92a9bf;font:13px Sans;}
 #base #status {color:#62deca;font:bold 14px Sans;}
 #base button {background:#26323e;border:1px solid #384757;border-radius:7px;padding:6px 10px;box-shadow:none;text-shadow:none;}
 #base combobox button, #base combobox cellview, #base combobox button *, #base combobox arrow {color:#f3f7fc;text-shadow:none;}
 #base combobox button {background:#283849;}
 #base combobox button:disabled, #base combobox button:disabled * {color:#b4c3d3;}
 #base tab, #base tab:checked {background:#1c2531;border:0;text-shadow:none;}
 #base tab:checked {background:#303943;}
 #base tab:hover {background:#364152;}
 #base button:hover {background:#37495b;}
 #base button:disabled label {color:#758598;}
 #base button#hot {background:#ffad72;border-color:#ffad72;}
 #base button#hot label {color:#161c22;font-weight:bold;}
 #base notebook {border:1px solid #35404e;border-radius:9px;}
 #base tab {padding:10px 12px;}
 #base tab:checked {box-shadow:inset 3px 0 #ffad72;}
 #base tab:checked label {color:#ffad72;}
 #base button#color0 {background:#f1f3f5;border-radius:22px;border-width:2px;padding:3px;}
 #base button#color1 {background:#fb525c;border-radius:22px;border-width:2px;padding:3px;}
 #base button#color2 {background:#ff8045;border-radius:22px;border-width:2px;padding:3px;}
 #base button#color3 {background:#ffda61;border-radius:22px;border-width:2px;padding:3px;}
 #base button#color4 {background:#55dd90;border-radius:22px;border-width:2px;padding:3px;}
 #base button#color5 {background:#35d8dc;border-radius:22px;border-width:2px;padding:3px;}
 #base button#color6 {background:#508dfb;border-radius:22px;border-width:2px;padding:3px;}
 #base button#color7 {background:#cf76ff;border-radius:22px;border-width:2px;padding:3px;}
 #base button#color8 {background:linear-gradient(115deg,#ff7272,#ffdf71,#60ddb2,#719dff,#dc72ff);border-radius:22px;border-width:2px;padding:3px;}
#base button#color0 label, #base button#color1 label, #base button#color2 label, #base button#color3 label, #base button#color4 label, #base button#color5 label, #base button#color6 label, #base button#color7 label, #base button#color8 label {color:#121820;font:bold 20px Sans;}
 #base scale {padding:1px 9px;}
 #base scale value {color:#ffbc8b;font:bold 13px Sans;}
 #base scale highlight {background:#ffad72;}
 #base scale trough, #base progressbar trough {background:#303c49;border:0;min-height:6px;}
 #base progressbar progress {background:#52cfbc;min-height:7px;border:0;}
 )",-1,nullptr);
 gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),css,700);
 win=gtk_window_new(0);gtk_widget_set_name(win,"base");gtk_window_set_title(win,"Maono Link Linux");gtk_window_set_default_size(win,950,650);gtk_window_set_icon_name(win,"maono-link-linux");
 W root=gtk_box_new(1,11);
 W row=box(root);label(row,"Maono Link Linux",true,"title");dev=label(row,tr("","Connecting…"),false,"status");muteb=button(row,tr("","Mute microphone"),mute,true);
 row=box(root);label(row,tr("","Input"));sourceBox=put(row,gtk_combo_box_text_new(),true);on(sourceBox,"changed",selectSource);
 row=box(root);param(row,BYP);
 for(int j=0;j<2;j++){row=box(root);gtk_widget_set_size_request(label(row,j?tr("","Output"):tr("","Input")),65,-1);meter[j]=put(row,gtk_progress_bar_new(),true);num[j]=label(row,"—");gtk_widget_set_size_request(num[j],83,-1);}
 notebook=put(root,gtk_notebook_new(),true);gtk_notebook_set_tab_pos(notebook,0);
 W p=page(tr("","Microphone"));graph=put(p,gtk_drawing_area_new(),true);gtk_widget_set_size_request(graph,-1,60);signalTo(graph,"draw",draw);
 mic=scale(p,tr("","Microphone gain · %"),0,100,[](int x){if(control("Mic Capture Volume",x)<0)say(tr("","Cannot access input volume."));});
 hp=scale(p,tr("","Headphone volume · %"),0,100,[](int x){if(control("Speaker Playback Volume",x)<0)say(tr("","Cannot access output."));});
 row=box(p);spkb=button(row,tr("","Mute headphones"),[]{control("Speaker Playback Switch",!spkMute);refresh();});mon=label(row,"",true,"note");
 button(row,tr("","Listen / stop"),listen);
 button(row,tr("","Calibrate"),[]{gtk_notebook_set_current_page(notebook,4);},true);
 label(p,tr("","Select Maono Link Linux as the microphone in OBS and calling apps."),false,"status");
 label(p,tr("","Headphone volume controls the jack on the mic. Other outputs stay unchanged."),false,"note");
 p=page(tr("","Cleanup"));for(int j=NS;j<=HP;j++)param(p,j);param(p,ESS);
 label(p,tr("","SpeexDSP reduces steady noise. The click filter softens short peaks."),false,"note");
 label(p,tr("","Set to zero to disable the filter. Set expander to −80 dB to disable it."),false,"note");
 p=page(tr("","Tone"));row=box(p);
 for(int j=0;j<5;j++){W col=box(row,1,true);const char*f[]={tr("","155 Hz"),tr("","320 Hz"),tr("","1.45 kHz"),tr("","3.2 kHz"),tr("","9.5 kHz")};label(col,f[j],false,"note");levels[j]=put(col,gtk_progress_bar_new());}
 for(int j=BASS;j<=AIR;j++)param(p,j);
 label(p,tr("","Gain in dB. Reduce 3.2 kHz if your voice sounds harsh."),false,"note");
 p=page(tr("","Dynamics"));for(int j=THR;j<=LIMIT;j++)param(p,j);param(p,AUTO);
 p=page(tr("","Test"));label(p,tr("","Single take   /   20 seconds"),false,"status");
 label(p,tr("","5 seconds each for silence, typing, speech and both."),false,"note");
 row=box(p);button(row,tr("","Record test"),startTest,true);button(row,tr("","Stop"),stopTest);
 savebtn=button(row,tr("","Apply threshold"),[]{stored[profile][GATE]=proposed;apply(profile);});gtk_widget_set_sensitive(savebtn,0);
 test=label(p,tr("","Recording stays in memory until the next test or exit."),true);
 row=box(p);button(row,tr("","Play original"),[]{playback(false);});button(row,tr("","Play processed"),[]{playback(true);});button(row,tr("","Raw WAV"),[]{exportWav(false);});button(row,tr("","Processed WAV"),[]{exportWav(true);});
 label(p,tr("","Others can hear the test during calls. Use headphones and test before going live."),false,"note");
 hardwarePages();
 p=page(tr("","System"));
 row=box(p);autostart=put(row,gtk_check_button_new_with_label(tr("","Start at login")));gtk_toggle_button_set_active(autostart,fs::exists(boot));
 if(getenv("APPIMAGE"))gtk_widget_set_sensitive(autostart,0);
 on(autostart,"toggled",[]{if(getenv("APPIMAGE"))return;error_code ec;if(gtk_toggle_button_get_active(autostart)){fs::create_directories(boot.parent_path(),ec);ofstream f(boot);f<<"[Desktop Entry]\nType=Application\nName=Maono Link Linux\nExec=/usr/bin/maono-link-linux\n";if(!f)say(tr("","Could not enable start at login."));}else fs::remove(boot,ec);});
 autoobs=put(row,gtk_check_button_new_with_label(tr("","Use Stream profile when OBS starts")));gtk_toggle_button_set_active(autoobs,autoStream);
 on(autoobs,"toggled",[]{autoStream=gtk_toggle_button_get_active(autoobs);obs=false;save();});
 row=box(p);button(row,tr("","Import"),[]{transfer(false);});button(row,tr("","Export"),[]{transfer(true);});
 button(row,tr("","Reconnect"),[]{stopTest();connectAudio();});button(row,tr("","Hide to tray"),dock::minimize);
 studio::hot=hotkey();label(p,studio::hot?tr("","Ctrl + Alt + M    •    Toggle microphone mute"):tr("","Global shortcut unavailable in this session."),false,"status");
 info=label(p,"",true);label(p,tr("","Terminal diagnostics   •   maono-link-linux --probe"),false,"note");
 label(p,tr("","Choose Quit to close the app."),false,"note");
 tip=label(root,"",false,"note");gtk_widget_set_size_request(tip,660,-1);gtk_label_set_line_wrap(tip,1);
 tray=gtk_status_icon_new_from_icon_name("maono-link-linux");gtk_status_icon_set_tooltip_text(tray,"Maono Link Linux");
 dock::attach();on(win,"destroy",[]{gtk_main_quit();});
 apply(profile);refresh();studio::attach();showHardware();gtk_widget_show_all(win);
}
int main(int argc,char**argv){
 setenv("LANGUAGE","en",1);
 if(argc==4&&S(argv[1])=="--preview")return studio::screenshot(atoi(argv[2]),argv[3]);
 const auto plugins=fs::canonical("/proc/self/exe").parent_path().parent_path()/"lib"/"maono-link-linux";
 setenv("LADSPA_PATH",plugins.c_str(),1);
 if(argc>1&&S(argv[1])=="--probe"){pw_init(nullptr,nullptr);bool ok=connectAudio();usleep(950000);probe();disconnectAudio();return !ok;}
 gtk_init(&argc,&argv);pw_init(nullptr,nullptr);
 fs::path dir=getenv("XDG_CONFIG_HOME")?fs::path(getenv("XDG_CONFIG_HOME")):fs::path(getenv("HOME"))/".config";
 config=dir/"maono-link-linux"/"settings";boot=dir/"autostart"/"maono-link-linux.desktop";
 error_code ec;fs::create_directories(config.parent_path(),ec);
 int lock=open((config.parent_path()/"instance").c_str(),O_CREAT|O_RDWR|O_CLOEXEC,0600);
 if(lock>=0&&flock(lock,LOCK_EX|LOCK_NB)<0){int fd=open((config.parent_path()/"show-window").c_str(),O_CREAT|O_EXCL|O_WRONLY|O_CLOEXEC,0600);if(fd>=0)close(fd);return 0;}

 b.cleanup=read1(config.parent_path()/"pc-cleanup")=="on";
 prefs=config.parent_path()/"source";wanted=read1(prefs);load();studio::loadBank();installScenarios();ui();connectAudio();g_timeout_add(50,tick,nullptr);gtk_main();cancel=true;disconnectAudio();return 0;
}
