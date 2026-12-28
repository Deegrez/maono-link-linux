#include <sys/sysmacros.h>
W sourceBox;
int card=-1;
S wanted,lastList;
vector<Source> shown;
bool filling=false,hidAccess=false;
fs::path prefs;
#include "hardware.h"
void selectSource(){
 if(filling)return;
 int i=gtk_combo_box_get_active(sourceBox)-1;
 if(i>=int(shown.size()))return;
 wanted=i<0?"-":shown[i].name;
 ofstream(prefs)<<wanted<<"\n";
 stopTest();lastList.clear();card=-1;hw={};hidAccess=false;showHardware();refresh();connectAudio();
}
int pick(const vector<Source>&v,const S&choice){
 int best=-1,n=0;
 for(unsigned i=0;i<v.size();i++){
 if(!choice.empty()&&v[i].name==choice)return i;
 if(choice.empty()&&(parseID(read1("/proc/asound/card"+to_string(v[i].card)+"/usbid"))>=0||!productName(-1,v[i].name+" "+v[i].desc).empty())){n++;best=i;}
 }
 return n==1?best:-1;
}
void syncSources(){
 auto v=snapshot();int pos=pick(v,wanted);
 S key="!"+wanted;for(auto&x:v)key+="|"+x.name+":"+to_string(x.card)+":"+to_string(x.serial);
 if(key!=lastList){
 filling=true;shown=v;gtk_combo_box_text_remove_all(sourceBox);
 gtk_combo_box_text_append_text(sourceBox,(!wanted.empty()&&wanted!="-"&&pos<0)?tr("","Waiting for selected input"):tr("","Select an input to process"));
 for(auto&x:v){
 S line=x.desc;if(line.size()>75){size_t end=75;while(end&&(line[end]&192)==128)end--;line=line.substr(0,end)+"…";}
 line+="  •  #"+to_string(x.id);gtk_combo_box_text_append_text(sourceBox,line.c_str());}
 gtk_combo_box_set_active(sourceBox,pos+1);filling=false;lastList=key;
 }
 if(pos<0){device=0;serial=0;if(!offlineInput()||hidAccess||card>=0||!hw.desc.empty()){card=-1;hw={};hidAccess=false;showHardware();}return;}
 auto x=v[pos];if(wanted.empty())wanted=x.name;
 auto h=detect(x.card,x.desc);
 bool rw=h.report&&access(h.hid.c_str(),R_OK|W_OK)==0;
 if(hidAccess!=rw||hw.card!=h.card||hw.id!=h.id||hw.hid!=h.hid||hw.report!=h.report||hw.desc!=h.desc||hw.usb!=h.usb||identity(h)!=hardwareID){
 hw=h;hidAccess=rw;card=h.card;showHardware();}
 serial=x.serial;device=x.id;
}
#include <sys/stat.h>
void probe(){
 printf("Maono Link Linux 1.0.0 | uid=%u | rule=%d\n",getuid(),access("/usr/lib/udev/rules.d/70-maono-link-linux.rules",R_OK)==0);

 auto v=snapshot();printf("PipeWire: %s | capture sources: %zu\n",reg?"connected":"unavailable",v.size());
 for(auto&x:v){
 auto h=detect(x.card,x.desc);printf("node=%u ALSA=%d USB=%s model=%s hid=%s report4B=%d access_rw=%d settings=%zu\n",x.id,h.card,h.id.c_str(),h.model.c_str(),h.hid.c_str(),h.report,!h.hid.empty()&&access(h.hid.c_str(),R_OK|W_OK)==0,h.report?settings(h.pid).size():0);
 }
 for(int j=0;j<64;j++){
 auto u=read1("/proc/asound/card"+to_string(j)+"/usbid");
 if(u.empty())continue;
 auto h=detect(j,"");
 if(h.report){
 struct stat st{};
 if(!stat(h.hid.c_str(),&st)){
 S file="/run/udev/data/c"+to_string(major(st.st_rdev))+":"+to_string(minor(st.st_rdev));
 ifstream db(file);S line;int tag=db?0:-1;
 while(getline(db,line))if(line=="G:uaccess"||line=="Q:uaccess")tag=1;
 printf("%s mode=%04o owner=%u group=%u read=%d write=%d uaccess=%d\n",h.hid.c_str(),unsigned(st.st_mode&0777),st.st_uid,st.st_gid,access(h.hid.c_str(),R_OK)==0,access(h.hid.c_str(),W_OK)==0,tag);
 }}

 printf("card=%d USB=%s model=%s hid=%s report4B=%d access_rw=%d\n",j,u.c_str(),h.model.c_str(),h.hid.c_str(),h.report,!h.hid.empty()&&access(h.hid.c_str(),R_OK|W_OK)==0);
 }
 error_code ec;for(auto&ent:fs::directory_iterator("/sys/bus/usb/devices",ec)){
 auto p=ent.path();if(read1(p/"idVendor")!="352f")continue;
 S pid=read1(p/"idProduct");printf("USB 352f:%s model=%s\n",pid.c_str(),productName(parseID("352f:"+pid),read1(p/"product")).c_str());}
}
