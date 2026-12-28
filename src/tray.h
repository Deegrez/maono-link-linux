#pragma once
struct WindowChange{int type;W window;signed char send;unsigned changed,state;};
extern "C"{
W gtk_menu_new();W gtk_menu_item_new_with_label(const char*);W gtk_separator_menu_item_new();
void gtk_menu_item_set_submenu(W,W);void gtk_menu_shell_append(W,W);
void gtk_status_icon_position_menu(W,int*,int*,int*,W);
void gtk_menu_popup(W,W,W,void(*)(W,int*,int*,int*,W),W,unsigned,unsigned);
void gtk_window_iconify(W);void gtk_window_deiconify(W);
W g_object_ref_sink(W);void g_object_unref(W);
W gtk_window_get_transient_for(W);W gtk_grab_get_current();
}
namespace dock{
W popupMenu=nullptr;
bool hidden=false;
extern "C"{
unsigned gtk_get_current_event_time();
void gtk_window_present_with_time(W,unsigned);
int gtk_widget_get_mapped(W);
W gtk_widget_get_window(W);
unsigned gdk_window_get_state(W);
unsigned g_idle_add(int(*)(W),W);
int g_source_remove(unsigned);
}
unsigned restoreSource=0,hideSource=0,activationTime=0;
int attempts=0;
void cancelSource(unsigned &id){
 if(id){g_source_remove(id);id=0;}
}
bool iconic(){
 W native=gtk_widget_get_window(win);
 return native&&(gdk_window_get_state(native)&2);
}
void present(){
 // Clear the initial iconic state before mapping an already hidden window.
 gtk_window_deiconify(win);
 gtk_widget_show(win);
 gtk_window_present_with_time(win,activationTime);
 gtk_widget_queue_draw(win);
}
int ensureVisible(W){
 restoreSource=0;
 if(hidden)return 0;
 bool missing=!gtk_widget_get_visible(win)||!gtk_widget_get_mapped(win)||iconic();
 if(!attempts||missing){
   ++attempts;
   present();
   if(!hidden&&!restoreSource&&attempts<4)
       restoreSource=g_timeout_add(attempts==1?100:220,ensureVisible,nullptr);
 }
 return 0;
}
void restore(){
 cancelSource(hideSource);cancelSource(restoreSource);
 hidden=false;attempts=0;activationTime=gtk_get_current_event_time();
 // Release the tray popup's grab before asking the desktop for focus.
 restoreSource=g_idle_add(ensureVisible,nullptr);
}
void minimize(){
 cancelSource(restoreSource);cancelSource(hideSource);
 if(gtk_status_icon_is_embedded(tray)){
 hidden=true;studio::menu={};studio::dragging={};studio::mx=studio::my=-1;gtk_widget_hide(win);
 }else{hidden=false;gtk_window_iconify(win);}
}
int confirmMinimized(W){
 hideSource=0;
 if(!hidden&&!restoreSource&&iconic()&&gtk_status_icon_is_embedded(tray))minimize();
 return 0;
}
void stateChanged(unsigned changed,unsigned state){
 if(!(changed&2))return;
 cancelSource(hideSource);
 if(!hidden&&!restoreSource&&(state&2)&&gtk_status_icon_is_embedded(tray))
    hideSource=g_timeout_add(65,confirmMinimized,nullptr);
}
void quit(){
 if(busy()||editingProfile){restore();say(tr("","Wait for the operation to finish."));return;}
 gtk_main_quit();
}
enum {OPEN=-1,MUTE=-2,EXIT=-3};
void command(W,W data){
 int id=int((intptr_t)data);
 if(id==OPEN)restore();
 else if(id==MUTE)mute();
 else if(id==EXIT)quit();
 else if(!editingProfile)for(int i=0;i<int(names.size());i++)if(slotIds[i]==id){studio::selectProfile(i);break;}
}
W add(W parent,const S&name,int id=0,bool enabled=true){
 W item=gtk_menu_item_new_with_label(name.c_str());gtk_menu_shell_append(parent,item);
 if(id)g_signal_connect_data(item,"activate",(void(*)())command,(W)(intptr_t)id,nullptr,0);
 gtk_widget_set_sensitive(item,enabled);return item;
}
void popup(W,unsigned button,unsigned time,W){
 if(popupMenu){gtk_widget_destroy(popupMenu);g_object_unref(popupMenu);}
 W m=popupMenu=g_object_ref_sink(gtk_menu_new());
 add(m,tr("","Open Maono Link Linux"),OPEN);
 add(m,hwMute==0||b.mute?tr("","Unmute microphone"):hwMute<0?tr("","Mute virtual input"):tr("","Mute microphone"),MUTE,device!=0);
 W list=gtk_menu_new();
 gtk_menu_item_set_submenu(add(m,tr("","Profile · ")+profileName(profile),0,!editingProfile),list);
 for(int i=0;i<int(names.size());i++){
 if(i==6)gtk_menu_shell_append(list,gtk_separator_menu_item_new());
 add(list,S(i==profile?"✓  ":"    ")+profileName(i),slotIds[i]);
 }
 gtk_widget_show_all(list);
 gtk_menu_shell_append(m,gtk_separator_menu_item_new());
 add(m,tr("","Quit"),EXIT,!busy()&&!editingProfile);
 gtk_widget_show_all(m);
 gtk_menu_popup(m,nullptr,nullptr,gtk_status_icon_position_menu,tray,button,time);
}
bool shouldHide(unsigned changed,unsigned state,bool embedded){return (changed&2)&&(state&2)&&embedded;}
void attach(){
 on(tray,"activate",restore);
 signalTo(tray,"popup-menu",popup);
 signalTo(win,"delete-event",[](W,W,W){minimize();return 1;});
 signalTo(win,"window-state-event",[](W,WindowChange*ev,W){
 stateChanged(ev->changed,ev->state);
 return 0;});
 signalTo(tray,"notify::embedded",[](W,W,W){if(hidden&&!gtk_status_icon_is_embedded(tray))restore();});
}
void tick(){
 error_code ec;
 if(fs::remove(config.parent_path()/"show-window",ec))restore();
 S title="Maono Link Linux · "+profileName(profile)+(hwMute==0||b.mute?tr(""," · Muted"):"");
 gtk_status_icon_set_tooltip_text(tray,title.c_str());
}
}
