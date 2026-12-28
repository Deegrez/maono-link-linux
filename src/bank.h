using Curve=array<int,10>;
using Bank=map<S,Curve>;
Bank bank;
S selected;
fs::path eqFile(){return config.parent_path()/"equalizers";}
void loadBank(){
 ifstream in(eqFile());S n;Curve c;
 while(in>>quoted(n)){
 for(int&v:c)if(!(in>>v)||abs(long(v))>12)return;
 if(!n.empty()&&n.size()<=128&&g_utf8_validate(n.c_str(),-1,nullptr))bank[n]=c;
 }
}
bool commitBank(const Bank& next){
 auto path=eqFile();S tmp=path.string()+".tmp";
 ofstream out(tmp);
 for(auto &[n,c]:next){out<<quoted(n);for(int v:c)out<<" "<<v;out<<"\n";}
 out.close();if(!out||rename(tmp.c_str(),path.c_str()))return false;
 bank=next;return true;
}
void editCurve(bool remove){
 if(editingProfile)return;
 editingProfile=true;
 W d=gtk_dialog_new_with_buttons(remove?tr("","Delete EQ preset?"):tr("","New EQ preset"),win,3,tr("","Cancel"),-6,remove?tr("","Delete"):tr("","Save"),-3,(const char*)nullptr);
 W area=gtk_dialog_get_content_area(d);gtk_container_set_border_width(area,18);
 W entry=put(area,gtk_entry_new());gtk_entry_set_max_length(entry,32);gtk_widget_set_size_request(entry,320,-1);
 if(remove){gtk_entry_set_text(entry,selected.c_str());gtk_widget_set_sensitive(entry,0);}
 W msg=label(area,remove?"":tr("","Enter a unique name"));
 gtk_widget_show_all(d);
 while(gtk_dialog_run(d)==-3){
 S n=gtk_entry_get_text(entry);auto i=n.find_first_not_of(' ');
 if(i==S::npos)continue;
 n=n.substr(i,n.find_last_not_of(' ')-i+1);
 Bank next=bank;
 if(remove)next.erase(n);
 else{
 if(next.count(n)){text(msg,tr("","Name already used"));continue;}
 copy_n(extra[profile],10,next[n].begin());
 }
 if(!commitBank(next)){text(msg,tr("","Save failed"));continue;}
 selected=remove?"":n;break;
 }
 gtk_widget_destroy(d);editingProfile=false;
}
bool hardwareMode(){return extra[profile][11]==1;}
void chooseMode(bool h){
 if(h)adjust(10,0);
 adjust(11,h);
 if(!h)adjust(10,1);
}
