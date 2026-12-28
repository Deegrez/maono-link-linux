#define main maono_main
#include "main.cpp"
#undef main
#include <cassert>
// Run real GLib idle and timer callbacks with a simulated window manager.
extern "C" int g_main_context_iteration(W,int);
static bool visible=true,mapped=true,icon=false,embedded=true;
static int refused=0,presents=0;static unsigned stamp=0;
extern "C" {
unsigned gtk_get_current_event_time(){return 12345;}
int gtk_status_icon_is_embedded(W){return embedded;}
void gtk_status_icon_set_tooltip_text(W,const char*){}
void gtk_window_iconify(W){icon=true;}
void gtk_window_deiconify(W){if(refused==0)icon=false;}
void gtk_widget_hide(W){visible=mapped=false;}
void gtk_widget_show(W){visible=true;if(!refused)mapped=true;}
void gtk_widget_queue_draw(W){}
void gtk_window_present_with_time(W,unsigned t){stamp=t;presents++;if(refused>0)refused--;}
int gtk_widget_get_visible(W){return visible;}
int gtk_widget_get_mapped(W){return mapped;}
W gtk_widget_get_window(W w){return w;}
unsigned gdk_window_get_state(W){return icon?2:0;}
}
void waitms(int ms){
 auto end=chrono::steady_clock::now()+chrono::milliseconds(ms);
 do {while(g_main_context_iteration(nullptr,0)){}usleep(1000);}while(chrono::steady_clock::now()<end);
}
void visibleNow(){assert(visible&&mapped&&!icon&&!dock::hidden);}
int main(){
 win=(W)1;tray=(W)2;using namespace dock;
 config=fs::current_path()/"tmp"/"settings";
 minimize();assert(hidden&&!visible);
 restore();stateChanged(2,2);waitms(130);visibleNow();assert(stamp==12345);
 // Late minimize notification after activation. New state is already normal.
 stateChanged(2,2);waitms(90);visibleNow();
 icon=true;stateChanged(2,2);restore();waitms(130);visibleNow();
 icon=true;stateChanged(2,2);waitms(85);assert(hidden&&!visible);
 refused=2;command(nullptr,(W)(intptr_t)OPEN);waitms(590);visibleNow();
 int original=presents;
 for(int i=0;i<100;i++){minimize();restore();restore();waitms(2);visibleNow();}
 assert(presents-original==100);
 minimize();restore();minimize();waitms(140);assert(hidden&&!visible);
 ofstream(config.parent_path()/"show-window")<<"";
 dock::tick();waitms(125);visibleNow();assert(!fs::exists(config.parent_path()/"show-window"));
 embedded=false;minimize();assert(icon&&!hidden);restore();waitms(135);visibleNow();
 embedded=true;minimize();refused=20;original=presents;restore();waitms(650);
 assert(presents-original==4&&!restoreSource);
 refused=0;restore();waitms(140);visibleNow();
 puts("Tray OK: 100 cycles, stale events, focus timestamp, delayed mapping, cancellation, second launch, absent tray, bounded retries");
}
