#include "api.h"
#include <cassert>
int main(){
 vector<unsigned char> d={0x05,0x0c,0x09,0x01,0xa1,0x01,0x85,0x01,0x15,0x00,0x25,0x01,0x75,0x01,0x95,0x02,
 0x09,0xe9,0x09,0xea,0x81,0x02,0x95,0x02,0x09,0xcd,0x09,0xcf,0x81,0x02,0x95,0x04,
 0x81,0x01,0x06,0x01,0xff,0x85,0x4b,0x75,0x08,0x95,0x3f,0x09,0x00,0x81,0x03,0x95,
 0x3f,0x09,0x00,0x91,0x02,0x85,0x54,0x75,0x08,0x95,0x0a,0x09,0x00,0x81,0x03,0x95,
 0x0a,0x09,0x00,0x91,0x02,0xc0};
 assert(descriptor(d));d[48]=62;assert(!descriptor(d));d[48]=63;d[38]=0x54;assert(!descriptor(d));
 assert(!descriptor({}));assert(!descriptor({0x75}));
 int total=0;
 for(auto&[id,n]:products){
 char usb[16];snprintf(usb,16,"352f:%04x",id);
 assert(parseID(usb)==id&&productName(id,"")==n);
 total+=!settings(id).empty();
 }
 assert(total==4&&settings(-1).empty()&&settings(1031).empty()&&settings(1041).empty()&&settings(1056).empty());
 assert(parseID("ffff:0101")==-1);
 auto q=packet(3,8227,10);
 Buf ref={0x4b,0xc4,11,0,0,3,0x23,0x20,10,0,0xe1,0xfe};assert(q==ref);
 auto make=[](Buf&data){int n=data[2],sum=0;for(int i=1;i<n-1;i++)sum+=data[i];put16(data,n-1,(65536-sum)%65536);};
 Buf reply={0x4b,0xc4,11,0,0,4,0x23,0x20,15,0};make(reply);
 assert(decode(reply,8227)==15&&decode(reply,8228)<0);reply[8]++;assert(decode(reply,8227)<0);
 Buf led={0x4b,0xc4,17,0,0,6,0x36,0x20,3,0,1,0,55,0,7,0};make(led);
 assert(ledDecode(led,8246)==1&&ledDecode(led,8247)==55&&ledDecode(led,8248)==7);led[10]++;assert(ledDecode(led,8246)<0);
 Buf eq={75,196,31,0,0,6,0x22,0x20,10,0};put16(eq,14,92);put16(eq,18,1);
 for(int value:{0,1,2,3,4,42}){put16(eq,16,value);make(eq);assert(eqBlock(eq)==value);}
 eq[16]++;assert(eqBlock(eq)==-1);eq[8]=9;make(eq);assert(eqBlock(eq)==-1);
 eq[8]=10;eq[6]++;make(eq);assert(eqBlock(eq)==-1&&eqBlock(led)==-1);
 assert(chooseEq(4,4)==4 && chooseEq(4,2)==-2 && chooseEq(-1,4)==4 && chooseEq(4,-1)==4);
 Buf single={75,196,11,0,0,4,0x25,0x20,4,0};make(single);assert(decode(single,8229)==4);
 for(auto f:settings(257))if(f.addr==8229)assert(f.high==3);
 Item items[]={{"media.class","Audio/Source"},{"node.name","alsa_input.usb-maono"},{"node.description","USB"},{"object.serial","89"},{"api.alsa.pcm.card","7"}};Dict props{0,5,items};
 add(nullptr,22,0,"PipeWire:Interface:Node",3,&props);assert(nodes.at(22).item.card==7);
 add(nullptr,23,0,"PipeWire:Interface:Node",3,&props);assert(nodes.size()==2);device=22;del(nullptr,22);assert(!device&&nodes.size()==1);
 printf("OK: %zu PID, %d HID models, report descriptor, readbacks, wrong IDs, corrupted packets, dual PipeWire nodes\n",products.size(),total);
}
