extern "C"{
W gtk_dialog_new_with_buttons(const char*,W,int,const char*,...);
W gtk_dialog_get_content_area(W);void gtk_dialog_set_default_response(W,int);
W gtk_entry_new();void gtk_entry_set_text(W,const char*);const char*gtk_entry_get_text(W);
void gtk_entry_set_max_length(W,int);void gtk_entry_set_activates_default(W,int);void gtk_editable_select_region(W,int,int);
}
void selectProfile(int index){
 if(index<0||index>=int(names.size()))return;
 apply(index);
 if(!busy()&&!hardwareID.empty())statusBoth(tr("","Click Load in the relevant section to preview settings."));
}
void editProfile(int action){
 // 0 copy, 1 rename, 2 remove, 3 reset built-in DSP
 if(editingProfile||protectedConfig||(builtIn(profile)&&(action==1||action==2))||(!builtIn(profile)&&action==3))return;
 editingProfile=true;
 int src=profile;
 const char*title[]={tr("","New profile"),tr("","Rename profile"),tr("","Delete profile?"),tr("","Reset processing?")};
 const char*confirm[]={tr("","Create"),tr("","Save"),tr("","Delete"),tr("","Reset")};
 W d=gtk_dialog_new_with_buttons(title[action],win,3,tr("","Cancel"),-6,confirm[action],-3,(const char*)nullptr);
 W content=gtk_dialog_get_content_area(d);gtk_container_set_border_width(content,18);
 W area=box(content,1);gtk_widget_set_size_request(area,365,-1);
 S msg=action==0?tr("","Copy settings from · ")+profileName(src):action==1?tr("","New name"):action==2?tr("","Remove “")+profileName(src)+tr("","” from profiles?"):tr("","Reset processing for “")+profileName(src)+tr("","”?");
 label(area,msg);W entry=nullptr;
 if(action<=1){
 entry=put(area,gtk_entry_new());gtk_entry_set_max_length(entry,32);gtk_entry_set_activates_default(entry,1);
 gtk_entry_set_text(entry,action==1?names[src].c_str():"");gtk_editable_select_region(entry,0,-1);
 gtk_dialog_set_default_response(d,-3);}
 W warning=label(area,action==0?tr("","Copies device settings for the current microphone."):tr("","Microphone settings will stay unchanged."));
 gtk_widget_show_all(d);
 while(gtk_dialog_run(d)==-3){
 S n=entry?gtk_entry_get_text(entry):"";
 auto pos=n.find_first_not_of(' ');if(pos!=S::npos)n=n.substr(pos,n.find_last_not_of(' ')-pos+1);
 if(entry&&!validName(n,action==1?src:-1)){text(warning,tr("","Choose a unique, nonempty name."));continue;}
 if(action==0){
 int index=cloneProfile(n,src);if(index<0){text(warning,tr("","Profile limit reached."));continue;}
 bool copied=true;
 if(!hardwareID.empty()){
 Values v=readValues(slotIds[src]);
 if(!busy())for(auto [a,z]:actual)v[a]=getField(a);
 if(!v.empty())copied=persist(slotIds[index],v);
 }
 selectProfile(index);if(!copied){say(tr("","Device settings not saved. Try saving again."));statusBoth(tr("","Could not copy device settings."));}
 }else if(action==1){names[src]=n;apply(src);}
 else if(action==2){removeProfile(src);selectProfile(profile);}
 else{restorePreset(src);apply(src);}
 break;
 }
 gtk_widget_destroy(d);editingProfile=false;focus=-1;
}
