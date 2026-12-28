#pragma once
#include <iomanip>
extern "C" int g_utf8_validate(const char*,long,const char**);
extern "C" char*g_utf8_casefold(const char*,long);
#include "tasks.h"
const int maxProfiles=106+taskCount;
int extra[maxProfiles][XN]{};
int slotIds[maxProfiles]={1,2,4,5,6,7},nextSlot=8;
bool editingProfile=false,protectedConfig=false;
S folded(S s){char*p=g_utf8_casefold(s.c_str(),-1);S t=p;g_free(p);return t;}
bool validName(const S&s,int skip=-1){
 if(s.empty()||s.size()>128||s.find_first_not_of(" ")==S::npos||!g_utf8_validate(s.data(),s.size(),nullptr))return false;
 for(unsigned char c:s)if(c<32)return false;
 for(int i=0;i<int(names.size());i++)if(i!=skip&&folded(names[i])==folded(s))return false;
 return true;
}
int cloneProfile(S name,int from,int id=0){
 if(names.size()>=maxProfiles||from<0||from>=int(names.size())||!validName(name))return -1;
 int i=names.size();names.push_back(name);
 copy_n(stored[from],N,stored[i]);copy_n(extra[from],XN,extra[i]);
 slotIds[i]=id?id:nextSlot++;
 return i;
}
bool removeProfile(int i){
 if(i<6||i>=int(names.size())||isTaskId(slotIds[i]))return false;
 names.erase(names.begin()+i);
 for(int j=i;j<int(names.size());j++){
 copy_n(stored[j+1],N,stored[j]);copy_n(extra[j+1],XN,extra[j]);slotIds[j]=slotIds[j+1];}
 for(int*p:{&before,&profile})if(*p==i)*p=0;else if(*p>i)--*p;
 return true;
}
bool readExtra(istream&in,int *p){
 int v[XN];
 for(int i=0;i<XN;i++)if(!(in>>v[i])||v[i]<(i<10?-12:0)||v[i]>(i<10?12:i==10?1:i==11?4:100))return false;
 copy(v,v+XN,p);return true;
}
fs::path database(){return config.string()+".profiles25";}
bool save(){
 if(protectedConfig)return false;
 auto path=database();S temp=path.string()+".tmp";
 ofstream o(temp);o<< "MS25 "<<profile<<" "<<autoStream<<" "<<nextSlot<<" "<<names.size()<<"\n";
 for(int i=0;i<int(names.size());i++){
 o<<slotIds[i]<<" "<<quoted(names[i])<<" ";
 for(int x:stored[i])o<<x<<" ";
 for(int x:extra[i])o<<x<<" ";
 o<<"\n";
 }
 o.close();return o&&rename(temp.c_str(),path.c_str())==0;
}
bool readDatabase(istream&in){
 S tag;int p,count,seq;bool a;
 if(!(in>>tag>>p>>a>>seq>>count)||(tag!="MS24"&&tag!="MS25")||count<6||count>maxProfiles||p<0||p>=count||seq<8||seq>100000000)return false;
 for(int i=0;i<count;i++){
 int id;S n;
 if(!(in>>id>>quoted(n))||id<=0||(id>=seq&&!isTaskId(id))||find(slotIds,slotIds+i,id)!=slotIds+i)return false;
 if(i<6){if(slotIds[i]!=id||names[i]!=n)return false;}
 else if(cloneProfile(n,0,id)!=i)return false;
 for(int j=0;j<N;j++){int x;if(!(in>>x)||x<low[j]||x>high[j])return false;stored[i][j]=x;}
 if(!readExtra(in,extra[i]))return false;
 }
 profile=p;autoStream=a;nextSlot=seq;return true;
}
void load(){
 names.resize(6);nextSlot=8;protectedConfig=false;
 memset(extra,0,sizeof extra);for(auto&r:extra)r[12]=60;
 memcpy(stored,profiles,sizeof profiles);
 auto path=database();if(!fs::exists(path))path=config.string()+".profiles24";
 if(fs::exists(path)){
 ifstream input(path);if(readDatabase(input))return;
 protectedConfig=true;names.resize(6);memcpy(stored,profiles,sizeof profiles);memset(extra,0,sizeof extra);for(auto&r:extra)r[12]=60;
 }
 ifstream inp(config);int i;bool a;
 if(inp>>i>>a&&i>=0&&i<6){
 profile=i;autoStream=a;
 for(int n=0;n<6;n++)for(int j=0;j<N;j++){int v;if(inp>>v)stored[n][j]=clamp(v,low[j],high[j]);}
 S tag;if(inp>>tag&&tag=="MS23")for(int n=0;n<6;n++)if(!readExtra(inp,extra[n]))break;
 }
 error_code ec;
 for(auto&entry:fs::directory_iterator(config.parent_path(),ec)){
 S f=entry.path().filename().string();
 if(f.rfind("usb-",0)==0&&f.size()>10&&f.substr(f.size()-6)=="-3.txt"){cloneProfile("Custom",profile,3);break;}
 }
}
bool builtIn(int i){return i<6||isTaskId(slotIds[i]);}
int taskIndex(int j){
 auto last=slotIds+names.size();
 auto it=find(slotIds,last,taskBase+j);return it==last?-1:it-slotIds;
}
void restorePreset(int i){
 if(i<6){copy_n(profiles[i],N,stored[i]);fill_n(extra[i],XN,0);extra[i][12]=60;}
 else if(isTaskId(slotIds[i])){
 const auto&s=scenarios[slotIds[i]-taskBase];
 copy_n(s.settings,N,stored[i]);copy_n(s.eq,XN,extra[i]);
 }
}
void installScenarios(){
 for(int j=0;j<taskCount;j++)if(taskIndex(j)<0){
 S base=scenarios[j].title,n=base;
 for(int k=2;!validName(n);k++)n=base+" "+to_string(k);
 int i=cloneProfile(n,0,taskBase+j);if(i>=0)restorePreset(i);
 }
}
