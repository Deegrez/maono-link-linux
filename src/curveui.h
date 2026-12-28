namespace deviceBank{
using Curve=array<int,10>;
using Bank=map<S,Curve>;
Bank bank;
S selected;
fs::path eqFile(){return config.parent_path()/("eq-advanced");}
void loadBank(){
 ifstream in(eqFile());S n;Curve c;
 while(in>>quoted(n)){
 for(int&v:c)if(!(in>>v)||abs(long(v))>60)return;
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
 copy_n(draftEQ.gains.begin(),10,next[n].begin());
 }
 if(!commitBank(next)){text(msg,tr("","Save failed"));continue;}
 selected=remove?"":n;break;
 }
 gtk_widget_destroy(d);editingProfile=false;
}
int loaded=0;
void refreshBank(){
 if(loaded==draftEQ.mode)return;
 bank.clear();selected.clear();loaded=draftEQ.mode;if(!demo)loadBank();
}
void customMode(){
 if(draftEQ.mode==4){copy_n(originalEQ.gains.begin(),3,draftEQ.gains.begin());draftEQ.mode=20;}
}
void preset(int x,int y,int w,bool ok){
 refreshBank();
 int n=7,k=3;
 vector<S> titles={tr("","Flat"),tr("","Speech"),tr("","Warm"),tr("","Clarity")};
 vector<Curve> all={Curve{},{-20,10,10,-40,-20,-10,0,20,10,-10},{20,0,-10,0,20,10,0,0,-10,-10},{-30,10,20,-30,-20,-10,0,20,20,0}};
 for(auto &[name,c]:bank){titles.push_back("★ "+name);all.push_back(c);}
 int idx=-1;
 for(int i=0;i<int(all.size());i++)if(equal(all[i].begin()+k,all[i].begin()+k+n,draftEQ.gains.begin()+k)){
 if(idx==-1||titles[i]=="★ "+selected)idx=i;
 }
 if(idx<0){idx=titles.size();titles.push_back(tr("","Custom"));}
 selected=idx>=4&&idx<int(all.size())?titles[idx].substr(S("★ ").size()):"";
 dropdown(x,y,w,titles,idx,[=](int j){if(busy()||!draftEQ.mode||j>=int(all.size()))return;
 customMode();copy_n(all[j].begin()+k,n,draftEQ.gains.begin()+k);selected=j>=4?titles[j].substr(S("★ ").size()):"";},ok);
}
void page(){
 bool ok=!busy()&&(demo||(hidAccess&&active&&active==device));
 if(!draftEQ.mode){
 rect(332,0,598,116,14,panel);
 txt(354,30,tr("","Hardware EQ · DM30 RGB"),16,fg,true);
 txt(354,79,curveMsg.empty()?tr("","Read settings first"):curveMsg,13,mut,false,0,366);
 btn(731,59,180,tr("","Read"),[]{startCurve(false);},true,ok);return;
 }
 txt(350,20,tr("","EQ curve"),16,fg,true);
 txt(911,20,draftEQ.mode==4?tr("","Preset active"):sameEQ(originalEQ,draftEQ)?tr("","Active"):tr("","Pending"),13,mut,false,2);
 rect(332,48,598,310,14,panel);
 preset(350,61,284,ok);
 btn(644,61,147,tr("","+ Save as"),[]{editCurve(false);},false,ok);
 btn(801,61,110,tr("","Delete"),[]{editCurve(true);},false,ok&&!selected.empty());
 int n=7,k=3,step=504/(n-1);
 const char* freq[]={"100","1k","10k","63","160","400","1k","2.5k","6.3k","16k"};
 for(int i=-2;i<=2;i++)line(356,222+i*40,906,222+i*40,i?tile:dim);
 for(int j=0;j<n;j++){
 int x=379+j*step,index=k+j,v=draftEQ.gains[index],y=222-clamp(v,-60,60)*4/3,offset=shift;
 if(ok)hit(x-26,137,52,170,{},[=](double){if(busy())return;customMode();draftEQ.gains[index]=clamp(int(round((222+offset-my)*.75)),-60,60);},[=](int d){customMode();draftEQ.gains[index]=clamp(v+d,-60,60);});
 char str[32];snprintf(str,sizeof str,"%+.1f",v/10.);
 txt(x,121,str,13,gold,true,1);rect(x-2,142,4,160,2,edge);
 if(j)line(x-step,222-clamp(draftEQ.gains[index-1],-60,60)*4/3,x,y,0xb88931,2);
 dot(x,y,7,gold);dot(x,y,3,bg);txt(x,329,freq[index],13,fg,false,1);
 }
 bool changed=draftEQ.mode==4||!sameEQ(originalEQ,draftEQ);
 txt(345,379,draftEQ.mode==4&&!busy()?tr("","Apply your curve to the microphone"):changed&&!busy()?tr("","Pending · ±6 dB"):curveMsg,13,mut,false,0,550);
 btn(332,399,145,tr("","Read"),[]{startCurve(false);},false,ok);
 btn(486,399,151,tr("","Revert"),[]{draftEQ=originalEQ;},false,ok&&changed);
 btn(646,399,284,tr("","Apply to microphone"),[]{customMode();startCurve(true);},true,ok&&changed);
}
}
