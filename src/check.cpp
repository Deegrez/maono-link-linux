#include "api.h"
extern "C" NodeInfo*pw_node_info_update(NodeInfo*,NodeInfo*);
extern "C" void pw_node_info_free(NodeInfo*);
int main(){
 Item item{"alsa.card","2"};Dict d{0,1,&item};NodeInfo t{};t.props=&d;t.change=8;
 auto *n=pw_node_info_update(nullptr,&t);printf("info prop=%p\n",n->props);Node x;details(&x,n);printf("card=%d\n",x.item.card);pw_node_info_free(n);return x.item.card!=2;}
