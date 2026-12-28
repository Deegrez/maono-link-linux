#include "api.h"
extern "C" W pw_context_load_spa_handle(W,const char*,const Dict*);
extern "C" int pw_unload_spa_handle(W);
int main(){
 pw_init(nullptr,nullptr);auto l=pw_thread_loop_new("dm30",nullptr);
 W c=pw_context_new(pw_thread_loop_get_loop(l),nullptr,0);if(!c)return 1;
 Item items[]={{"clock.quantum-limit","8192"},{"audio.rate","48000"},{"filter.graph",R"({ nodes = [ { type = ladspa name = voice plugin = voice label = dm30voice } ] })"},{"filter-graph.n_inputs","1"},{"filter-graph.n_outputs","1"}};
 Dict d{0,5,items};
 auto h=pw_context_load_spa_handle(c,"filter.graph",&d);printf("handle=%p error=%s\n",h,strerror(errno));if(h)pw_unload_spa_handle(h);
 pw_context_destroy(c);pw_thread_loop_destroy(l);return !h;
}
