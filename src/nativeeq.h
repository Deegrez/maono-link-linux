using Levels=array<int,10>;
struct NativeEq{int mode=0;Levels gains{};};
bool sameEQ(NativeEq a,NativeEq b){return a.mode==b.mode&&a.gains==b.gains;}
int enabledBand(int m,int j){return m==(j<3?4:20);}
Buf eqPacket(NativeEq e,bool flags){
 Buf p{};p[0]=75;p[1]=196;p[2]=51;p[5]=3;
 put16(p,6,8229);put16(p,8,e.mode);
 int sum=0;
 for(int j=0;j<10;j++){
 put16(p,10+4*j,0x203e +5*j+(flags?0:3));
 put16(p,12+4*j,flags?enabledBand(e.mode,j):2000+e.gains[j]);
 }
 for(int i=1;i<50;i++)sum+=p[i];put16(p,50,(-sum)&65535);return p;
}
NativeEq eqRead(int fd){
 auto readWord=[fd](int a){usleep(65000);return queryOnce(fd,a);};
 int m=readWord(8229);if(m!=4&&m!=20)return {};
 usleep(65000);if(queryOnce(fd,8229,true)!=m)return {};
 NativeEq e{m};int hz[]={100,1000,10000,63,160,400,1000,2500,6300,16000};
 for(int j=0;j<10;j++){
 int a=0x203e +5*j;
 if(readWord(a)!=enabledBand(m,j)||readWord(a+2)!=hz[j])return {};
 int v=readWord(a+3);if(v<1880||v>2120)return {};e.gains[j]=v-2000;
 }
 return readWord(8229)==m?e:NativeEq{};
}
