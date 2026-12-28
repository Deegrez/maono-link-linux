#include <future>
#include <deque>
extern "C" void gtk_notebook_set_tab_pos(W,int);
extern "C" void gtk_widget_show(W);
using Values=map<int,int>;
struct Widget{W w=nullptr; int kind=0;};
map<int,Widget> fields;
W lightPage,chipPage,lightModel,chipModel,lightMsg,chipMsg,swatches[9],modeName,eqRow,slots;
vector<W> hardwareButtons;
bool pendingAuto=false,edited=false,loading=false;
int mode=0;
unsigned generation=0,failures=0;
Values actual,baseline;
S hardwareID,eqMessage;bool eqReadOnly=false;
struct Job{int index,value,old;unsigned gen;};
deque<Job> jobs;
future<Result> pending;
Job current{};
bool busy(){return !jobs.empty()||pending.valid();}
S identity(const Hardware&h){
 if(h.usb.empty()||!classic(h.pid))return "";
 S key=read1(h.usb/"serial");if(key.empty())key=h.usb.filename().string();
 if(key.empty())return "";
 S id=to_string(h.pid)+"-";
 for(unsigned char c:key.substr(0,96)){const char*digits="0123456789abcdef";id+=digits[c>>4];id+=digits[c&15];}
 return id;
}
fs::path slotPath(int slot){return config.parent_path()/("usb-"+hardwareID+"-"+to_string(slot)+".txt");}
bool persist(int slot,const Values&v){
 if(hardwareID.empty()||v.empty())return false;
 auto path=slotPath(slot);S tmp=path.string()+".tmp";
 ofstream out(tmp);out<<"MS21 "<<hardwareID<<"\n";
 for(auto [addr,val]:v)out<<addr<<" "<<val<<"\n";
 out.close();return out&&rename(tmp.c_str(),path.c_str())==0;
}
Values readValues(int slot){
 Values v;S tag,key;ifstream in(slotPath(slot));if(!(in>>tag>>key)||tag!="MS21"||key!=hardwareID)return {};
 int a,z;while(in>>a>>z)for(auto&s:settings(hw.pid))if(a==s.addr&&z>=s.low&&z<=s.high)v[a]=z;
 return v;
}
void statusBoth(S s){text(lightMsg,s);text(chipMsg,s);}
S paletteName(int i){
 const char*names[]={tr("","White"),tr("","Red"),tr("","Orange"),tr("","Yellow"),tr("","Green"),tr("","Cyan"),tr("","Blue"),tr("","Purple"),tr("","Cycle")};
 if(hw.pid==257)i++;else if(hw.pid==262&&i==0)i=8;
 return i>=0&&i<9?names[i]:"—";
}
void selectColor(int n){
 mode=n;
 for(int i=0;i<9;i++)gtk_button_set_label(swatches[i],n==i?"✓":" ");
 text(modeName,paletteName(n));
}
int getField(int a){
 auto f=fields.at(a);
 switch(f.kind){case 1:return gtk_toggle_button_get_active(f.w);case 2:return gtk_combo_box_get_active(f.w);case 3:return mode;default:return lround(gtk_range_get_value(f.w));}
}
void putField(int a,int val){
 auto f=fields.at(a);loading=true;
 switch(f.kind){case 1:gtk_toggle_button_set_active(f.w,val);break;case 2:gtk_combo_box_set_active(f.w,val);break;case 3:selectColor(val);break;default:gtk_range_set_value(f.w,val);}
 loading=false;
}
void lockFields(){
 bool ready=!busy()&&hw.report&&hidAccess&&active&&active==device;
 for(auto [a,f]:fields)gtk_widget_set_sensitive(f.w,ready&&actual.count(a));
 for(auto w:hardwareButtons)gtk_widget_set_sensitive(w,ready);
 gtk_widget_set_sensitive(sourceBox,!busy());
}
int partOf(int a){return a==8229?2:(a>=8246&&a<=8248)?1:0;}
void preview(int slot,int part=-1){
 if(busy())return;
 auto vals=slot<0?baseline:readValues(slot);
 int count=0;for(auto [a,z]:vals)if(actual.count(a)&&(part<0||partOf(a)==part)){putField(a,z);count++;}
 if(part==2){eqMessage=count?tr("","Loaded from profile"):tr("","No saved EQ");return;}
 statusBoth(count?tr("","Preview. Click Apply in the relevant section."):tr("","No saved values for this device."));
}
void storeProfile(){
 if(busy()||actual.empty())return;
 Values v=readValues(slotIds[profile]);for(auto [a,z]:actual)v[a]=getField(a);
 statusBoth(persist(slotIds[profile],v)?tr("","Audio and lighting saved to device profile."):tr("","Save failed."));
}
void savePart(int part){
 if(busy()||actual.empty())return;
 Values v=readValues(slotIds[profile]);int count=0;
 for(auto [a,z]:actual)if(partOf(a)==part){v[a]=getField(a);count++;}
 if(part==2){eqMessage=!count?tr("","No data"):persist(slotIds[profile],v)?tr("","Saved to profile"):tr("","Save failed");return;}
 text(part?lightMsg:chipMsg,!count?tr("","No available values"):persist(slotIds[profile],v)?tr("","Saved to profile"):tr("","Save failed"));
}
bool dynamicsAddr(int a){return a==8230||a==8231||a==8236||a==8237||a==8250||a==8251;}
void enqueue(bool write,int section,bool part=false){
 if(busy()||!active||device!=active||!hidAccess||hardwareID.empty())return;
 auto list=settings(hw.pid);failures=0;
 for(unsigned i=0;i<list.size();i++){
 int a=list[i].addr;
 if(section==3){if(a!=8242)continue;}else if(section==4){if(!dynamicsAddr(a))continue;}else if((part||write)&&partOf(a)!=section)continue;
 if(!write)jobs.push_back({int(i),INT_MIN,INT_MIN,generation});
 else if(actual.count(a)&&actual.at(a)!=getField(a))
 jobs.push_back({int(i),getField(a),actual.at(a),generation});
 }
 statusBoth(jobs.empty()?tr("","No changes."):write?tr("","Writing and verifying…"):tr("","Reading microphone…"));lockFields();
}
void retryEq(){
 if(busy()||!active||active!=device||!hidAccess||hardwareID.empty())return;
 auto opts=settings(hw.pid);
 for(int i=0;i<int(opts.size());i++)if(opts[i].addr==8229){
 jobs.push_back({i,INT_MIN,INT_MIN,generation});eqMessage.clear();statusBoth(tr("","Reading EQ…"));lockFields();return;}
}
NativeEq originalEQ,draftEQ;
S curveMsg;
void startCurve(bool apply){
 if(busy()||hw.pid!=257||!hidAccess||!active||active!=device||!hw.report)return;
 current={-1,0,0,generation};curveMsg=apply?tr("","Checking and saving…"):tr("","Reading…");
 pending=async(launch::async,transferCurve,hw,originalEQ,apply?draftEQ:NativeEq{});lockFields();
}
void pump(){
 if(pending.valid()){
 if(pending.wait_for(chrono::milliseconds(0))!=future_status::ready)return;
 Result r=pending.get();
 if(current.gen==generation){
 if(current.index==-1){curveMsg=r.message;originalEQ=draftEQ=r.curve;lockFields();return;}
 auto opts=settings(hw.pid);auto a=opts.at(current.index).addr;
 if(a==8229){eqReadOnly=r.eqReadOnly;eqMessage=r.val==INT_MIN?r.message:current.value!=INT_MIN?tr("","Mode verified"):"";}
 if(r.val!=INT_MIN){
 actual[a]=r.val;putField(a,r.val);
 if(!r.eqReadOnly&&!baseline.count(a)){baseline[a]=r.val;persist(0,baseline);}
 }else{
 if(!r.eqReadOnly)failures++;actual.erase(a);
 if(current.value!=INT_MIN){jobs.clear();statusBoth(r.message);lockFields();return;}
 }
 if(jobs.empty()){
 statusBoth(current.value==INT_MIN?tr("","Read: ")+to_string(actual.size()+(eqReadOnly?1:0))+tr(""," of ")+to_string(opts.size())+(eqReadOnly?tr(""," • EQ 4?"):"")+(failures?tr("",". Some settings unavailable."):" • USB"):tr("","Changes verified by reading back."));
 lockFields();}
 }else lockFields();
 return;
 }
 if(!active||active!=device||!hidAccess){jobs.clear();lockFields();return;}
 if(pendingAuto){pendingAuto=false;enqueue(false,false);}
 if(jobs.empty()){if(hw.pid==257&&curveMsg.empty()&&!draftEQ.mode&&!hardwareID.empty()&&hw.report){startCurve(false);return;}lockFields();return;}
 current=jobs.front();jobs.pop_front();
 pending=async(launch::async,exchangeHid,hw,current.index,current.value,current.old);
}
// Retain only the presentation, never a disconnected device or HID path.
bool lastNativeLayout=true;
bool offlineInput(){return hw.pid<0 && ((hw.desc.empty() && hw.card<0)||hw.model.rfind("DM30",0)==0);}
bool nativeLayout(){return offlineInput()?lastNativeLayout:hw.pid==257;}
void showHardware(){
 if(!offlineInput())lastNativeLayout=hw.pid==257;
 b.nativeEq=hw.pid==257;
 originalEQ=draftEQ={};curveMsg.clear(); ++generation;jobs.clear();actual.clear();eqReadOnly=false;eqMessage.clear();pendingAuto=false;
 hardwareID=identity(hw);baseline=hardwareID.empty()?Values{}:readValues(0);
 S title=hw.model.empty()?tr("","Microphone"):hw.model;
 if(!hw.id.empty())title+="   •   "+hw.id;
 if(!hw.hid.empty())title+="   •   "+hw.hid;
 text(lightModel,title);text(chipModel,title);
 for(int i=0;i<9;i++){
 int k=hw.pid==257?i+1:(hw.pid==262&&i==0?8:i);
 S id="color"+to_string(k);gtk_widget_set_name(swatches[i],id.c_str());
 gtk_widget_set_tooltip_text(swatches[i],paletteName(i).c_str());
 if(i==8&&hw.pid!=260)gtk_widget_hide(swatches[i]);else gtk_widget_show(swatches[i]);
 }
 if(hw.pid==256)gtk_widget_hide(eqRow);else gtk_widget_show(eqRow);
 for(auto [a,f]:fields)putField(a,0);
 text(modeName,"—");
 bool available=classic(hw.pid)&&hw.report&&!hardwareID.empty();
 if(!available)statusBoth(tr("","No compatible HID. Software filters work independently."));
 else if(!hidAccess)statusBoth(tr("","No access to ")+hw.hid+tr("",". Reconnect your device."));
 else if(hw.pid==257){pendingAuto=true;statusBoth(tr("","Waiting for device…"));}
 else statusBoth(tr("","Experimental mode. Click Refresh to read."));
 if(hw.pid==256)text(lightMsg,tr("","PD400X has no lighting controls."));
 lockFields();
}
void hardwarePages(){
 auto toggle=[](W p,int a,const char*t){fields[a]={put(p,gtk_check_button_new_with_label(t)),1};};
 auto slider=[](W p,int a,const char*t,int lo,int hi){fields[a]={scale(p,t,lo,hi,[](int){}),0};};
 auto choices=[](W p,int a,vector<S>opts){W w=put(p,gtk_combo_box_text_new(),true);for(auto&t:opts)gtk_combo_box_text_append_text(w,t.c_str());fields[a]={w,2};};
 auto footer=[](W p,bool light){
 W r=box(p);
 hardwareButtons.push_back(button(r,tr("","Refresh"),[]{enqueue(false,false);}));
 hardwareButtons.push_back(button(r,tr("","Revert"),[]{preview(-1);}));
 hardwareButtons.push_back(button(r,tr("","Apply"),[light]{enqueue(true,light);},true));
 return label(p,"",false,"note");};
 chipPage=page(tr("","Microphone settings"));chipModel=label(chipPage,"",false,"status");
 W r=box(chipPage);label(r,tr("","Tone"));choices(r,8242,{tr("","Preset 1"),tr("","Preset 2"),tr("","Preset 3"),tr("","Preset 4")});
 eqRow=box(r);label(eqRow,"EQ");choices(eqRow,8229,{"EQ 1","EQ 2","EQ 3","EQ 4","?"});
 slider(chipPage,8227,tr("","Base gain"),0,100);
 r=box(chipPage);W left=box(r,1,true),right=box(r,1,true);
 toggle(left,8230,tr("","Compressor"));toggle(right,8236,tr("","Limiter"));
 auto small=[](W p,int a,int lo){label(p,tr("","Threshold, dB"),false,"note");fields[a]={put(p,gtk_scale_new_with_range(0,lo,0,1)),0};};
 small(left,8231,-80);small(right,8237,-40);
 toggle(chipPage,8250,tr("","Noise reduction"));slider(chipPage,8251,tr("","Strength"),0,40);
 chipMsg=footer(chipPage,false);
 lightPage=page(tr("","Lighting"));lightModel=label(lightPage,"",false,"status");
 r=box(lightPage);toggle(r,8246,tr("","Enable lighting"));modeName=label(r,"",true,"status");
 W colors=box(lightPage);fields[8248]={colors,3};
 for(int i=0;i<9;i++){swatches[i]=button(colors," ",[i]{selectColor(i);});gtk_widget_set_size_request(swatches[i],49,46);}
 slider(lightPage,8247,tr("","Brightness · %"),0,100);
 label(lightPage,tr("","Available colors depend on the model. Firmware controls the last mode."),true,"note");
 lightMsg=footer(lightPage,true);
}
