#include <atomic>

inline const char* tr(const char*,const char*en){return en;}
#include "dsp.h"
#include <unistd.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sound/asound.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <thread>
#include <functional>
#include <cstring>
using W=void*;
using S=string;
namespace fs=std::filesystem;
struct Item{const char*k,*v;}; struct Dict{unsigned flags,n;const Item*items;};
struct Events{unsigned version;void(*add)(W,unsigned,unsigned,const char*,unsigned,const Dict*);void(*del)(W,unsigned);};
extern "C" {
int pw_context_add_spa_lib(W,const char*,const char*);
void pw_init(int*,char***); W pw_thread_loop_new(const char*,W); W pw_thread_loop_get_loop(W);
int pw_thread_loop_start(W);void pw_thread_loop_stop(W);void pw_thread_loop_destroy(W);
void pw_thread_loop_lock(W);void pw_thread_loop_unlock(W);W pw_context_new(W,W,size_t);void pw_context_destroy(W);
W pw_context_connect(W,W,size_t);W pw_core_get_registry(W,unsigned,size_t);int pw_registry_add_listener(W,W,const Events*,W);
W pw_context_load_module(W,const char*,const char*,W);
W pa_simple_new(const char*,const char*,int,const char*,const char*,W,W,W,int*);
int pa_simple_write(W,const void*,size_t,int*);int pa_simple_drain(W,int*);void pa_simple_free(W);
void gtk_init(int*,char***);W gtk_window_new(int);void gtk_window_set_title(W,const char*);void gtk_window_present(W);
void gtk_window_set_default_size(W,int,int);void gtk_window_set_icon_name(W,const char*);
W gtk_box_new(int,int);void gtk_box_pack_start(W,W,int,int,unsigned);void gtk_container_add(W,W);void gtk_container_set_border_width(W,unsigned);
W gtk_label_new(const char*);void gtk_label_set_text(W,const char*);void gtk_label_set_xalign(W,float);void gtk_label_set_line_wrap(W,int);
W gtk_button_new_with_label(const char*);void gtk_button_set_label(W,const char*); W gtk_check_button_new_with_label(const char*);
int gtk_toggle_button_get_active(W);void gtk_toggle_button_set_active(W,int);
W gtk_scale_new_with_range(int,double,double,double);void gtk_scale_set_digits(W,int);void gtk_range_set_value(W,double);double gtk_range_get_value(W);
W gtk_combo_box_text_new();void gtk_combo_box_text_append_text(W,const char*);int gtk_combo_box_get_active(W);void gtk_combo_box_set_active(W,int);
W gtk_notebook_new();int gtk_notebook_append_page(W,W,W);void gtk_notebook_set_current_page(W,int);
W gtk_progress_bar_new();void gtk_progress_bar_set_fraction(W,double);
void gtk_widget_show_all(W);void gtk_widget_hide(W);int gtk_widget_get_visible(W);void gtk_widget_set_size_request(W,int,int);
void gtk_widget_set_name(W,const char*);void gtk_widget_set_sensitive(W,int);void gtk_widget_set_tooltip_text(W,const char*);
W gtk_css_provider_new();int gtk_css_provider_load_from_data(W,const char*,long,W);void gtk_style_context_add_provider_for_screen(W,W,unsigned);
W gdk_screen_get_default();unsigned long g_signal_connect_data(W,const char*,void(*)(),W,W,int);
unsigned g_timeout_add(unsigned,int(*)(W),W);void gtk_main();void gtk_main_quit();
W gtk_status_icon_new_from_icon_name(const char*);void gtk_status_icon_set_tooltip_text(W,const char*);int gtk_status_icon_is_embedded(W);
W gtk_drawing_area_new();int gtk_widget_get_allocated_width(W);int gtk_widget_get_allocated_height(W);void gtk_widget_queue_draw(W);
void cairo_set_source_rgb(W,double,double,double);void cairo_move_to(W,double,double);void cairo_line_to(W,double,double);void cairo_stroke(W);void cairo_set_line_width(W,double);
W gtk_file_chooser_dialog_new(const char*,W,int,const char*,...);int gtk_dialog_run(W);void gtk_widget_destroy(W);
char*gtk_file_chooser_get_filename(W);void gtk_file_chooser_set_current_name(W,const char*);void gtk_file_chooser_set_do_overwrite_confirmation(W,int);void g_free(W);
}
Bus&b=*studio_bus();
atomic<unsigned> device{0},published{0};atomic<unsigned long long> serial{0};
#include "models.h"
#include "nodes.h"
Events ev{0,add,del};
alignas(16) char hook[256];

unsigned active=0;
void disconnectAudio(){
 if(loop){pw_thread_loop_stop(loop);if(ctx)pw_context_destroy(ctx);pw_thread_loop_destroy(loop);}
 nodes.clear();ctx=loop=core=reg=nullptr;serial=0;device=0;active=0;published=0;b.rate=0;
}
bool connectAudio(){
 disconnectAudio();memset(hook,0,sizeof hook);
 loop=pw_thread_loop_new("Maono",nullptr);
 if(!loop)return false;
 ctx=pw_context_new(pw_thread_loop_get_loop(loop),nullptr,0);
 if(ctx) pw_context_add_spa_lib(ctx,"^filter[.]graph$","filter-graph/libspa-filter-graph");
 if(ctx)core=pw_context_connect(ctx,nullptr,0);
 if(core)reg=pw_core_get_registry(core,3,0);
 if(!reg||pw_registry_add_listener(reg,hook,&ev,nullptr)<0||pw_thread_loop_start(loop)<0){disconnectAudio();return false;}
 return true;
}
bool createSource(){
 pw_thread_loop_lock(loop);
 S args=R"(node.description = "Maono Link Linux"
 media.name = "Maono Link Linux"
 audio.rate = 48000
 audio.channels = 1
 audio.position = [ MONO ]
 filter.graph = { nodes = [ { type = ladspa name = voice plugin = voice label = dm30voice } ] }
 capture.props = { node.name = "capture.maono_link_linux" node.dont-fallback = true node.dont-reconnect = true
 node.always-process = true node.latency = 480/48000 target.object = ")" + to_string(serial.load()) + R"(" }
 playback.props = { node.name = "maono_link_linux" node.description = "Maono Link Linux" node.virtual = true
 media.class = Audio/Source priority.session = 1 node.always-process = true }
 )";
 bool ok=device&&nodes.count(device.load())&&nodes.at(device.load()).item.serial==serial.load()&&pw_context_load_module(ctx,"libpipewire-module-filter-chain",args.c_str(),nullptr);
 if(ok)active=device.load();
 pw_thread_loop_unlock(loop);return ok;
}
