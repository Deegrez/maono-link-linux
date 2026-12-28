const int presets10[][10]={
 {0,0,0,0,0,0,0,0,0,0},
 {-6,-3,1,1,-2,0,2,3,1,0},
 {-8,-4,-1,-2,-1,1,3,3,0,-2},
 {-5,0,3,2,-1,0,1,1,-1,-2},
 {-7,-3,1,-2,-2,1,2,2,2,0}
};
void adjust(int i,int v){extra[profile][i]=v;b.extra[i]=v;save();}
#include "bank.h"
void eqPresets(int x,int y,int width){
 auto e=extra[profile];int idx=5;
 for(int i=0;i<5;i++)if(equal(e,e+10,presets10[i]))idx=i;
 vector<S> choices={tr("","Flat"),tr("","Podcast"),tr("","Clarity"),tr("","Warm voice"),tr("","Stream")};
 if(bank.count(selected)&&!equal(e,e+10,bank.at(selected).begin()))selected.clear();
 for(auto &[n,c]:bank){
 if(equal(e,e+10,c.begin())&&(selected.empty()||selected==n)){idx=choices.size();selected=n;}
 choices.push_back("★ "+n);
 }
 if(idx==5&&selected.empty()){idx=choices.size();choices.push_back(tr("","Custom"));}
 dropdown(x,y,width,choices,idx,[](int n){
 if(n<0||n>=5+int(bank.size()))return;
 selected=n<5?"":next(bank.begin(),n-5)->first;
 adjust(11,0);
 for(int i=0;i<10;i++)b.extra[i]=extra[profile][i]=n<5?presets10[n][i]:bank.at(selected)[i];
 adjust(10,1);
 });
}
void eqSwitch(int x,int y){
 bool on=extra[profile][10];toggle(x,y,on,[on]{if(!on)adjust(11,0);adjust(10,!on);});
}
void eqPage(){
 int* e=extra[profile];bool on=e[10];
 eqSwitch(354,307);
 eqPresets(411,288,245);
 btn(666,288,138,tr("","+ Save as"),[]{editCurve(false);});
 btn(814,288,96,tr("","Delete"),[]{editCurve(true);},false,bank.count(selected));
 const char* freq[]={"31","63","125","250","500",tr("","1k"),tr("","2k"),tr("","4k"),tr("","8k"),tr("","16k")};
 for(int j=-2;j<=2;j++)line(356,441+j*36,906,441+j*36,j?tile:dim);
 for(int j=0;j<10;j++){
 int x=375+j*57,v=e[j],y=441-6*v;
 auto set=[j](int value){b.extra[10]=extra[profile][10]=1;adjust(j,clamp(value,-12,12));};
 int offsetY=shift;bool over=hit(x-20,359,40,164,{},[=](double){set(int(round((441+offsetY-my)/6)));},[=](int n){set(v+n);});
 int k=on?gold:dim;
 txt(x,346,(v>0?S("+"):S(""))+to_string(v),13,k,true,1);
 rect(x-2,369,4,144,2,edge);
 rect(x-2,min(441,y),4,abs(y-441),2,k);
 if(j)line(x-57,441-6*e[j-1],x,y,on?0x987333:edge,2);
 dot(x,y,over?9:7,k);dot(x,y,3,bg);
 txt(x,538,freq[j],13,mut,false,1);
 }
 txt(354,570,stored[profile][BYP]?tr("","Enable PC processing to hear the EQ."):tr("","On this computer  ·  ±12 dB  ·  Select Maono Link Linux as your input"),12,mut);
}
void deviceEQ(){
 constexpr int a=8229;
 bool supported=classic(hw.pid)&&hw.pid!=256;
 bool ok=demo||(!busy()&&hidAccess&&active&&active==device&&!hardwareID.empty());
 rect(332,0,598,144,16,panel);
 txt(354,27,tr("","Hardware"),16,fg,true);
 txt(908,27,hw.model.empty()?tr("","Microphone"):hw.model,13,mut,false,2,300);
 if(!supported){txt(354,77,tr("","EQ controls unavailable for this device."),14,mut);return;}
 if(!demo&&!actual.count(a)){
 txt(354,67,busy()?tr("","Reading…"):eqMessage.empty()?tr("","EQ not read"):eqMessage,14,eqReadOnly?gold:mut,false,0,365);
 btn(759,48,149,tr("","Refresh EQ"),retryEq,false,ok&&!demo);
 txt(354,112,tr("","Check the connection and read again."),13,mut,false,0,550);
 return;
 }
 bool changed=!demo&&getField(a)!=actual.at(a);
 vector<S> titles=hw.pid==257?vector<S>{tr("","EQ 1 · Flat"),tr("","EQ 2 · Low cut"),tr("","EQ 3 · Presence boost"),tr("","EQ 4 · Low cut and presence boost")}:vector<S>{"EQ 1","EQ 2","EQ 3","EQ 4"};
 if(eqReadOnly&&val(a)==4)titles.push_back(tr("","Code 4 · select mode"));
 dropdown(354,48,345,titles,val(a),[](int j){if(j>3)return;putField(8229,j);eqMessage.clear();},ready(a));
 btn(715,48,193,tr("","Apply EQ"),[]{enqueue(true,2);},changed,ok&&(changed||demo));
 txt(354,113,changed?tr("","Pending"):eqMessage.empty()?tr("","On the microphone"):eqMessage,12,changed?gold:mut,false,0,153);
 btn(515,97,96,tr("","Refresh"),retryEq,false,ok,32);
 btn(618,97,95,tr("","Original"),[]{preview(-1,2);},false,ok,32);
 btn(720,97,92,tr("","Load"),[]{preview(slotIds[profile],2);},false,ok,32);
 btn(819,97,89,tr("","Save"),[]{savePart(2);},false,ok,32);
}
