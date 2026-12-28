#pragma once
#include <climits>
#include <map>
#include <array>
#include <set>
#include <sstream>
#include <linux/hidraw.h>
#include <poll.h>
#include <chrono>
#include <mutex>
#include <fcntl.h>
#include <dirent.h>
#include <cctype>
#include <cerrno>
#include <cstdint>
using U64=unsigned long long;
using Buf=array<unsigned char,64>;
const map<int,S> products{
{256,"PD400X"},{257,"DM30"},{260,"PD200X"},{262,"DM30 RGB"},
{1025,"Wave T5 · Lightning"},{1026,"Wave T5 · USB-C"},{1027,"Wave T5 · Camera"},
{1031,"Wave T1 mini · USB-C"},{1032,"Wave T1 mini · Camera"},
{1033,"Wave T1 · USB-C"},{1034,"Wave T1 · Lightning"},{1035,"Wave T1 · Camera"},
{1038,"PD200W / T1 Plus · USB-C"},{1039,"PD200W / T1 Plus · Lightning"},{1040,"PD200W / T1 Plus · Camera"},{1041,"PD200W"},
{1042,"DM40 Live"},{1043,"DM40 Live"},{1044,"PD100W / T1 Plus · USB-C"},{1045,"PD100W / T1 Plus · Lightning"},
{1046,"PD100W / T1 Plus · Camera"},{1047,"PD100W"},{1048,"Wave T1 Mini Pro"},{1049,"Wave T1 Mini Pro · Lightning"},
{1050,"DGM20W / T1 Plus · USB-C"},{1051,"DGM20W / T1 Plus · Lightning"},{1052,"DGM20W / T1 Plus · Camera"},{1053,"DGM20W"},
{1056,"DM40 Live"},{1057,"DM40 Live"},{1058,"DM40 Live"}};
bool classic(int p){return p==256||p==257||p==260||p==262;}
S read1(fs::path p){ifstream f(p);S s;getline(f,s);return s;}
S productName(int pid,S desc){
 if(products.count(pid))return products.at(pid);
 S z;for(unsigned char c:desc)if(isalnum(c))z+=toupper(c);
 for(S k:{"PD100XRGB","PD100X","PD300X","PM450","DM40PRO","DM40LIVE","DM40","DM50","WAVET1PLUS","WAVET1MINI","WAVET5","A04GEN2","A04E","MBS400","DM30RGB","DM30","PD400X","PD200X","PD100W","PD200W","DGM20W","MAONO"})if(z.find(k)!=S::npos)return k;
 return "";
}
int parseID(const S&id){
 if(id.size()!=9||id.substr(0,5)!="352f:")return -1;
 for(int i=5;i<9;i++)if(!isxdigit((unsigned char)id[i]))return -1;
 return stoi(id.substr(5),nullptr,16);
}
fs::path parentUsb(fs::path p){
 error_code ec;p=fs::canonical(p,ec);if(ec)return {};
 while(!p.empty()&&p!=p.root_path()){
 if(fs::exists(p/"idVendor",ec)&&fs::exists(p/"idProduct",ec))return p;
 p=p.parent_path();}
 return {};
}
struct Hardware{
 int card=-1,pid=-1;S id,model,hid,desc;fs::path usb;bool report=false;
};
bool descriptor(const vector<unsigned char>&v){
 // Require vendor usage page and exactly one 63-byte output on report 0x4b.
 unsigned page=0,report=0,size=0,count=0,outs=0,ins=0;
 for(size_t i=0;i<v.size();){
 unsigned tag=v[i++];if(tag==254||tag==164||tag==180)return false;
 unsigned len=tag&3;if(len==3)len=4;if(i+len>v.size())return false;
 unsigned value=0;for(unsigned j=0;j<len;j++)value|=unsigned(v[i++])<<(8*j);
 switch(tag&252){
 case 4:page=value;break;case 132:report=value;break;case 116:size=value;break;case 148:count=value;break;
 case 128:case 144:if(report==75){
 if(page<0xff00||size!=8||count!=63)return false;
 if((tag&252)==144){if(value&1)return false;outs++;}else ins++;
 }break;}
 }
 return outs==1&&ins==1;
}
Hardware detect(int c,S desc){
 Hardware h;h.card=c;h.desc=desc;
 if(c>=0){
 h.id=read1("/proc/asound/card"+to_string(c)+"/usbid");
 h.pid=parseID(h.id);h.usb=parentUsb("/sys/class/sound/card"+to_string(c)+"/device");
 if(!h.usb.empty())h.desc+=" "+read1(h.usb/"product");
 }
 h.model=productName(h.pid,h.desc);
 if(h.pid<0||h.usb.empty())return h;
 error_code ec;
 for(auto&e:fs::directory_iterator("/sys/class/hidraw",ec)){
 auto p=e.path()/"device";
 if(parentUsb(p)!=h.usb)continue;
 ifstream f(p/"report_descriptor",ios::binary);
 vector<unsigned char>d((istreambuf_iterator<char>(f)),{});
 if(descriptor(d)){
 if(h.report){h.hid="";h.report=false;return h;}
 h.hid="/dev/"+e.path().filename().string();h.report=true;
 }else if(!h.report)h.hid="/dev/"+e.path().filename().string();
 }
 return h;
}
Hardware hw;
int control(const char*name,int value=-1){
 if(hw.card<0||hw.id.empty()||read1("/proc/asound/card"+to_string(hw.card)+"/usbid")!=hw.id)return -1;
 int fd=open(("/dev/snd/controlC"+to_string(hw.card)).c_str(),(value<0?O_RDONLY:O_RDWR)|O_CLOEXEC);
 if(fd<0)return -1;
 const bool cap=strstr(name,"Capture"),sw=strstr(name,"Switch");
 vector<S> choices={name};
 for(S base:cap?vector<S>{"Capture","Microphone Capture","PCM Capture","Headset Mic Capture"}:vector<S>{"Headphone Playback","PCM Playback","Headset Playback","Master Playback"})choices.push_back(base+(sw?" Switch":" Volume"));
 int result=-1;
 for(auto &key:choices){
 snd_ctl_elem_info a{};a.id.iface=SNDRV_CTL_ELEM_IFACE_MIXER;strncpy((char*)a.id.name,key.c_str(),sizeof a.id.name-1);
 if(ioctl(fd,SNDRV_CTL_IOCTL_ELEM_INFO,&a)<0||a.type!=(sw?SNDRV_CTL_ELEM_TYPE_BOOLEAN:SNDRV_CTL_ELEM_TYPE_INTEGER)||a.count<1||a.count>8)continue;
 long lo=sw?0:a.value.integer.min,hi=sw?1:a.value.integer.max;
 if(hi<=lo)continue;
 snd_ctl_elem_value e{};e.id=a.id;if(ioctl(fd,SNDRV_CTL_IOCTL_ELEM_READ,&e)<0)continue;
 if(value>=0){
 if(hw.usb.empty()||parentUsb("/sys/class/sound/card"+to_string(hw.card)+"/device")!=hw.usb)break;
 if(value>(sw?1:100))break;
 long raw=sw?value:lo+lround((hi-lo)*value/100.);
 for(unsigned n=0;n<a.count;n++)e.value.integer.value[n]=raw;
 if(ioctl(fd,SNDRV_CTL_IOCTL_ELEM_WRITE,&e)<0)break;}
 result=sw?e.value.integer.value[0]:lround(100.*(e.value.integer.value[0]-lo)/(hi-lo));break;}
 close(fd);return result;
}
struct Setting{int addr;const char* title;int low,high;bool scaled=false;};
vector<Setting> settings(int pid){
 if(!classic(pid))return {};
 vector<Setting> v;
 if(pid!=256){
 v.push_back({8246,tr("","Lighting   ·   0 off / 1 on"),0,1});
 v.push_back({8247,tr("","Brightness"),0,100});
 v.push_back({8248,tr("","Lighting mode"),0,pid==260?8:7});
 v.push_back({8229,tr("","EQ mode"),0,3});}
 for(Setting f:vector<Setting>{
 {8242,tr("","Tone"),0,3},{8227,tr("","Gain · base"),0,100},
 {8230,tr("","Compressor   ·   0 off / 1 on"),0,1},{8231,tr("","Compressor threshold · dB"),-80,0,true},
 {8236,tr("","Limiter   ·   0 off / 1 on"),0,1},{8237,tr("","Limiter threshold · dB"),-40,0,true}
 })v.push_back(f);
 if(pid==257){
 v.push_back({8251,tr("","Strength"),0,40,true});
 v.push_back({8250,tr("","Noise reduction"),0,1});
 }
 return v;
}
void put16(Buf&v,int off,int n){v[off]=n&255;v[off+1]=(n>>8)&255;}
int get16(const Buf&v,int off){return v[off]+256*v[off+1];}
Buf packet(int op,int addr,int val){
 Buf v{};v[0]=75;v[1]=196;int len=op==4?9:11;put16(v,2,len);v[5]=op;put16(v,6,addr);
 if(op!=4)put16(v,8,val);
 unsigned sum=0;for(int i=1;i<len-1;i++)sum+=v[i];
 put16(v,len-1,(-sum)&65535);return v;
}
int decode(const Buf&v,int addr){
 if(v[0]!=75||v[1]!=196||get16(v,2)!=11||v[4]!=0||v[5]!=4||get16(v,6)!=addr)return -1;
 unsigned sum=get16(v,10);for(int i=1;i<10;i++)sum+=v[i];return sum%65536?-1:get16(v,8);
}
int ledDecode(const Buf&v,int addr){
 if(addr<8246||addr>8248||v[0]!=75||v[1]!=196||get16(v,2)!=17||v[4]!=0||v[5]!=6||get16(v,6)!=8246||get16(v,8)!=3)return -1;
 unsigned sum=get16(v,16);for(int i=1;i<16;i++)sum+=v[i];
 return sum%65536?-1:get16(v,10+2*(addr-8246));
}
// DM30: fourth word of 0x2022..0x202b, as in DActivity.init2022_202BData.
int eqBlock(const Buf&v){
 if(v[0]!=75||v[1]!=196||get16(v,2)!=31||v[4]!=0||v[5]!=6||get16(v,6)!=8226||get16(v,8)!=10)return -1;
 unsigned sum=get16(v,30);for(int i=1;i<30;i++)sum+=v[i];
 return sum%65536?-1:get16(v,16);
}
int queryOnce(int fd,int addr,bool group=false){
 bool led=addr>=8246&&addr<=8248;
 auto req=group?packet(6,8226,10):led?packet(6,8246,3):packet(4,addr,0);if(write(fd,req.data(),64)!=64)return -1;
 auto end=chrono::steady_clock::now()+chrono::milliseconds(420);
 pollfd f{fd,POLLIN,0};
 while(chrono::steady_clock::now()<end){
 if(poll(&f,1,25)<0||f.revents&(POLLERR|POLLHUP|POLLNVAL))break;
 if(!(f.revents&POLLIN))continue;
 Buf data{};if(read(fd,data.data(),64)!=64)continue;
 int z=group?eqBlock(data):led?ledDecode(data,addr):decode(data,addr);if(z>=0)return z;
 }return -1;
}
int chooseEq(int single,int block){
 if(single>=0 && block>=0 && single!=block)return -2;
 return block<0?single:block;
}
int query(int fd,int addr,int pid){
 int z=queryOnce(fd,addr);
 if(addr!=8229||pid!=257||(z>=0&&z<=3))return z;
 usleep(80000);
 int grouped=queryOnce(fd,addr,true);
 return chooseEq(z,grouped);
}
#include "nativeeq.h"
struct Result{S message;int val=INT_MIN;bool eqReadOnly=false;NativeEq curve{};};
Result exchangeHid(Hardware h,int index,int val,int expected){
 vector<Setting> v=settings(h.pid);
 if(!h.report||h.hid.empty()||index<0||index>=int(v.size()))return {tr("","No compatible HID for this model.")};
 Setting s=v[index];
 if(val!=INT_MIN&&(val<s.low||val>s.high))return {tr("","Value out of range.")};
 int fd=open(h.hid.c_str(),O_RDWR|O_CLOEXEC|O_NONBLOCK|O_NOFOLLOW);
 if(fd<0)return {tr("","No access to ")+h.hid+tr("",". See Permissions in README.")};
 struct Guard{int fd;~Guard(){close(fd);}}g{fd};
 hidraw_devinfo info{};hidraw_report_descriptor d{};int size=0;
 if(ioctl(fd,HIDIOCGRAWINFO,&info)<0||info.bustype!=3||info.vendor!=0x352f||info.product!=h.pid||
 ioctl(fd,HIDIOCGRDESCSIZE,&size)<0||size<=0||size>int(sizeof d.value))return {tr("","Device changed.")};
 d.size=size;
 if(ioctl(fd,HIDIOCGRDESC,&d)<0||d.size>sizeof(d.value)||!descriptor(vector<unsigned char>(d.value,d.value+d.size))||
 parentUsb("/sys/class/hidraw/"+fs::path(h.hid).filename().string()+"/device")!=h.usb)return {tr("","Descriptor changed. Operation cancelled.")};
 int before=query(fd,s.addr,h.pid);
 if(s.addr==8229&&before==-2)return {tr("","EQ replies differ")};
 bool unknownEQ=s.addr==8229&&h.pid==257&&before==4; if(unknownEQ&&val==INT_MIN)return {"EQ 4?",4,true};
 if(s.addr==8229&&before<0)return {tr("","EQ did not respond")};
 if(s.addr==8229&&!unknownEQ&&before>3)return {tr("","EQ returned ")+to_string(before)+tr(""," (expected 0–3)")};
 if(before<0)return {tr("","No verified reply. Write blocked.")};
 int offset=s.addr==8251?1200:2000;
 int z=s.scaled?(before-offset)/10:before;
 if(!unknownEQ&&(z<s.low||z>s.high||(s.scaled&&before!=offset+10*z)))return {tr("","Reply out of range. Write blocked.")};
 if(val==INT_MIN)return {tr("","Read from device: ")+to_string(z),z};
 if(expected!=z)return {tr("","Value changed. Read again.")};
 auto p=packet(3,s.addr,s.scaled?offset+10*val:val);
 usleep(80000);
 if(write(fd,p.data(),64)!=64)return {tr("","Transfer error. Read again.")};
 usleep(120000);
 if(query(fd,s.addr,h.pid)!=(s.scaled?offset+10*val:val))return {tr("","Command sent, result unconfirmed.")};
 return {tr("","Verified by reading back: ")+to_string(val),val};
}

Result transferCurve(Hardware h,NativeEq old,NativeEq next){
 if(h.pid!=257||!h.report||h.hid.empty())return {"DM30 only"};
 int fd=open(h.hid.c_str(),O_RDWR|O_CLOEXEC|O_NONBLOCK|O_NOFOLLOW);
 if(fd<0)return {tr("","No access to ")+h.hid+tr("",". See Permissions in README.")};
 struct Guard{int fd;~Guard(){close(fd);}}g{fd};
 hidraw_devinfo info{};hidraw_report_descriptor d{};int size=0;
 if(ioctl(fd,HIDIOCGRAWINFO,&info)<0||info.bustype!=3||info.vendor!=0x352f||info.product!=h.pid||
 ioctl(fd,HIDIOCGRDESCSIZE,&size)<0||size<=0||size>int(sizeof d.value))return {tr("","Device changed.")};
 d.size=size;
 if(ioctl(fd,HIDIOCGRDESC,&d)<0||d.size>sizeof(d.value)||!descriptor(vector<unsigned char>(d.value,d.value+d.size))||
 parentUsb("/sys/class/hidraw/"+fs::path(h.hid).filename().string()+"/device")!=h.usb)return {tr("","Descriptor changed. Operation cancelled.")};

 auto now=eqRead(fd);
 if(!now.mode)return {tr("","Check EQ mode 4/20 and layout")};
 if(!next.mode)return {tr("","Read"),0,false,now};
 if(!sameEQ(old,now)|| (next.mode!=4&&next.mode!=20))return {tr("","Refresh EQ")};
 for(int j=0;j<10;j++)if(next.gains[j]!=old.gains[j]&&(!enabledBand(next.mode,j)||next.gains[j]<-60||next.gains[j]>60))return {"EQ range"};
 for(bool flags:{false,true}){
 if(flags&&old.mode==next.mode)continue;
 auto buf=eqPacket(next,flags);usleep(150000);
 if(write(fd,buf.data(),64)!=64)return {tr("","Write failed. Refresh EQ")};
 }
 usleep(400000);auto after=eqRead(fd);
 if(!sameEQ(after,next))return {tr("","Possible partial write. Refresh EQ")};
 return {tr("","Verified"),0,false,after};
}
