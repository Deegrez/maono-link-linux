#include "api.h"
#include <cassert>
#include <cstdio>
int main(){
 for(int pid:{256,257,260,262}){
 int n=0;
 for(auto s:settings(pid))if(s.addr==8250||s.addr==8251){
 assert(pid==257 && s.low==0 && s.high==(s.addr==8251?40:1) && s.scaled==(s.addr==8251));
 n++;
 for(int i=0;i<=s.high;i++){
 auto p=packet(3,s.addr,s.scaled?1200+10*i:i);
 fwrite(p.data(),1,64,stdout);
 }
 }
 assert(n==(pid==257?2:0));
 }
}
