// Right side is a single document. Header, input and meters remain fixed.
void scrollBy(int d){
 if(dragging)return;
 focus=-1;scrollY=clamp(scrollY+d,0,scrollMax);
}
void sectionAt(int y,int original,Fn paint){
 shift=y-original;inSheet=true;
 cairo_save(c);cairo_translate(c,0,shift);paint();cairo_restore(c);
 shift=0;inSheet=false;
}
void voiceRow(int y,int j,S title,S unit=""){
 int v=demo?profiles[0][j]:stored[profile][j];
 txt(354,y,title,14,fg,false,0,191);
 slider(559,y,260,v,low[j],high[j],[j](int z){gtk_range_set_value(sl[j],z);});
 txt(908,y,((j==PRES||j==GAIN)&&v>0?S("+"):S(""))+to_string(v)+unit,14,gold,true,2,76);
}
void cleanupSwitch(int y){
 bool on=b.cleanup;
 txt(354,y,tr("","PC processing"),15,fg,true);
 txt(847,y,on?tr("","On"):tr("","Off"),13,on?mint:mut,false,2);
 toggle(867,y,on,[on]{
 if(!demo){ofstream f(config.parent_path()/"pc-cleanup");f<<(!on?"on":"off")<<endl;
 if(!f){say(tr("","Save failed"));return;}}
 b.cleanup=!on;});
}
void offlineCard(int h){
 rect(332,0,598,h-10,15,panel);
 txt(355,30,tr("","Microphone disconnected"),15,fg,true);
 txt(355,55,tr("","Connect a microphone or select an input on the left."),13,mut);
}
bool deviceSection(int i){return i==1||i==2||i==6;}
void voice(){
 if(offlineInput()){offlineCard(nativeLayout()?100:198);return;}
 if(nativeLayout()){
 rect(332,0,598,88,16,panel);
 txt(354,40,"Tone",16,fg,true);
 bool ok=demo||(!busy()&&active&&active==device&&hidAccess&&!hardwareID.empty());
 bool changed=false;for(auto [a,v]:actual)if(a==8242&&getField(a)!=v)changed=true;
 btn(757,23,150,changed?tr("","Apply"):tr("","Refresh"),[changed]{enqueue(changed,3,true);},changed,ok,34);
 tones(22);
 return;
 }
 rect(332,0,598,186,16,panel);
 txt(354,29,tr("","PC processing"),19,fg,true);
 bool bypass=demo?false:stored[profile][BYP];
 txt(853,29,bypass?tr("","Off"):tr("","On"),13,bypass?gold:mut,false,2);
 toggle(867,29,!bypass,[=]{gtk_toggle_button_set_active(sl[BYP],!bypass);});
 line(354,54,908,54,edge);
 voiceRow(93,PRES,tr("","Speech clarity"),tr(""," dB"));
 voiceRow(146,GAIN,tr("","Voice volume"),tr(""," dB"));
}
void details(){
 int y=0;
 auto group=[&](S title,vector<int> fields,int extra){
 int h=55+int(fields.size())*39+extra;
 rect(332,y,598,h,14,panel);txt(354,y+25,title,15,fg,true);int pos=y+65;
 for(int j:fields){voiceRow(pos,j,controlName(j));pos+=39;}
 if(extra==40){txt(354,pos,tr("","Auto gain"));softSwitch(519,pos,sl[AUTO]);txt(905,pos,labelOf(mon,tr("","Reduction   2 dB")),13,mut,false,2);}
 if(extra==24)for(int j=0;j<5;j++){double p=demo?.55:gtk_progress_bar_get_fraction(levels[j]);rect(355+j*112,pos-6,100,5,2,edge);rect(355+j*112,pos-6,100*p,5,2,mint);}
 y+=h+10;
 };
 if(nativeLayout()){
 group(tr("","Voice filters · PC"),{NS,CLICK,GATE,HP,ESS},0);
 return;
 }
 group(tr("","Cleanup"),{NS,CLICK,GATE,HP,ESS},0);
 group(tr("","Tone"),{BASS,MUD,MID,PRES,AIR},24);
 group(tr("","Dynamics"),{THR,RATIO,ATT,REL,GAIN,LIMIT},40);
}
void lighting(){
 if(offlineInput()){offlineCard(189);return;}
 bool supported=demo||(classic(hw.pid)&&hw.pid!=256);
 bool ok=demo||(supported&&!busy()&&active&&active==device&&hidAccess&&!hardwareID.empty());
 bool changed=false;for(auto [a,v]:actual)if(partOf(a)==1&&getField(a)!=v)changed=true;
 rect(332,0,598,advanced?263:181,16,panel);
 if(!advanced)icon(364,29,1,ready(8246)&&val(8246)?gold:mut);
 if(advanced)txt(354,29,"RGB",15,fg,true);else txt(388,29,tr("","Lighting"),16,fg,true);
 txt(849,29,ready(8246)?val(8246)?tr("","On"):tr("","Off"):tr("","Unavailable"),13,mut,false,2);
 hwSwitch(867,29,8246);
 txt(354,71,tr("","Brightness"),14);
 slider(495,71,345,val(8247),0,100,[](int n){putField(8247,n);},ready(8247));
 txt(908,71,ready(8247)?to_string(val(8247))+" %":"—",14,gold,true,2);
 int count=hw.pid==260?9:8;
 txt(354,114,ready(8248)?paletteName(val(8248)):tr("","Color"),13,mut,false,0,110);
 for(int j=0;j<count;j++){
 int x=496+j*393/(count-1),k=colorId(j);
 bool over=ready(8248)&&hit(x-21,93,42,41,[j]{selectColor(j);});
 if(k==8)rainbow(x-13,101,26);
 dot(x,114,over?15:13,k==8?-1:colors[k]);
 if(j==val(8248)&&ready(8248)){dot(x,114,17,fg,1.5);icon(x,114,8,bg);}
 }
 S msg=labelOf(lightMsg,"");
 if(!supported)msg=tr("","Lighting controls unavailable for this model");
 else if(changed&&!busy())msg=tr("","Preview on the left");
 else if(msg.find(tr("","Read:"))==0||msg.find(tr("","Preview"))==0)msg="";
 else if(msg.find(tr("","Changes verified"))==0)msg=tr("","Lighting applied");
 if(advanced){
 line(354,146,908,146,edge);
 btn(354,158,126,tr("","Save"),[]{savePart(true);},false,ok,32);
 btn(489,158,126,tr("","Load"),[]{preview(slotIds[profile],1);},false,ok,32);
 btn(624,158,135,tr("","Revert"),[]{preview(-1,1);},false,ok,32);
 btn(769,158,139,tr("","Refresh"),[]{enqueue(false,true,true);},false,ok,32);
 }
 int y=advanced?224:156;
 txt(354,y,msg,12,mut,false,0,advanced?348:300);
 if(ok&&!ready(8246)&&!advanced)btn(740,y-15,168,tr("","Read"),[]{enqueue(false,true,true);},false,true,30);
 else btn(740,y-15,168,tr("","Apply"),[]{enqueue(true,true);},changed,ok&&(changed||demo),30);
}
void sheet(){
 const char* labels[]={tr("","Post-processing"),tr("","Equalizer"),tr("","Microphone settings"),tr("","Voice test"),"",tr("","App settings"),tr("","Lighting")};
 if(nativeLayout()){labels[2]=tr("","Dynamics and noise reduction");if(draftEQ.mode==20)labels[1]=tr("","Equalizer · Custom");}
 int icons[]={0,2,6,3,7,4,1,9};
 int heights[]={nativeLayout()?391:1014,nativeLayout()?(draftEQ.mode?450:125):hardwareMode()?252:392,nativeLayout()?350:495,472,490,336,275,325};
 vector<int> order=advanced?vector<int>{0,1,2,6,3,5}:vector<int>{3,5};
 if(advanced&&nativeLayout())order={2,1,6,0,3,5};
 int row=advanced?73:66;
 if(offlineInput())for(int i:{1,2,6})heights[i]=94;
 int total=(advanced?5:offlineInput()?0:185)+int(order.size())*row+(advanced?0:nativeLayout()?109:207);
 for(int i:order)if(opened[i])total+=heights[i];
 scrollMax=max(0,total-(bottom-top));scrollY=clamp(scrollY,0,scrollMax);
 cairo_save(c);cairo_rectangle(c,319,top,617,bottom-top);cairo_clip(c);
 int y=83-scrollY;
 if(!advanced){sectionAt(y,0,voice);y+=nativeLayout()?100:198;}
 if(!advanced&&!offlineInput()){sectionAt(y,0,lighting);y+=189;}
 for(int i:order){
 int pos=y+scrollY-83;
 sectionAt(y,0,[=]{
 bool over=hit(332,0,598,row-1,[i,pos]{
 opened[i]=!opened[i];focus=-1;
 if(opened[i])scrollY=pos;
 else scrollY=min(scrollY,pos);
 });
 if(over||opened[i])rect(332,1,598,row-2,10,over?tile:panel);
 int k=opened[i]?gold:over?fg:mut;
 icon(355,row/2,icons[i],k);txt(382,row/2,labels[i],14,opened[i]?gold:fg,opened[i]);
 if(i==0)txt(881,row/2,(nativeLayout()?bool(b.cleanup):!stored[profile][BYP])?tr("","On"):tr("","Off"),13,mut,false,2);
 if(offlineInput()&&deviceSection(i))txt(881,row/2,tr("","Offline"),13,mut,false,2);
 if(i==3&&(recording||playing))txt(881,row/2,recording?tr("","Recording"):tr("","Playing"),12,mint,false,2);
 if((i==1||i==2||i==6)&&!busy())for(auto [a,v]:actual)if((nativeLayout()&&i==2?dynamicsAddr(a):partOf(a)==(i==1?2:i==6?1:0))&&getField(a)!=v){txt(881,row/2,tr("","Pending"),12,gold,false,2);break;}
 int d=opened[i]?-1:1;
 line(898,row/2-2*d,903,row/2+3*d,k,1.7);line(903,row/2+3*d,908,row/2-2*d,k,1.7);
 if(!over&&!opened[i]&&i!=5)line(353,row,908,row,0x27292d);
 });
 y+=row;
 if(!opened[i])continue;
 if(offlineInput()&&deviceSection(i)){
 sectionAt(y,0,[]{offlineCard(94);});y+=heights[i];continue;
 }
 if(i==0){
 sectionAt(y,0,[]{
 rect(332,0,598,117,15,panel);
 if(nativeLayout())cleanupSwitch(30);
 else{
 bool off=stored[profile][BYP];
 txt(354,30,tr("","PC processing"),15,fg,true);
 txt(847,30,off?tr("","Off"):tr("","On"),13,mut,false,2);
 toggle(867,30,!off,[off]{gtk_toggle_button_set_active(sl[BYP],!off);});
 }
 profileBar();
 });
 sectionAt(y+127,0,details);
 }
 if(i==1&&nativeLayout())sectionAt(y,0,deviceBank::page);
 else if(i==1){
 sectionAt(y,0,[]{
 btn(332,3,294,tr("","Software"),[]{chooseMode(false);},!hardwareMode());
 btn(636,3,294,tr("","Hardware"),[]{chooseMode(true);},hardwareMode());
 txt(354,59,hardwareMode()?tr("","Software EQ off. Only Apply EQ writes to the device."):tr("","Device settings stay unchanged. Choose flat hardware EQ for a neutral input."),12,mut,false,0,560);
 });
 if(!hardwareMode())sectionAt(y+74,276,[]{rect(332,276,598,314,16,panel);eqPage();});
 else sectionAt(y+74,0,deviceEQ);
 }
 if(i==2&&nativeLayout())sectionAt(y,359,[]{
 for(int j=0;j<2;j++){
 int x=332+j*307;rect(x,359,291,129,16,panel);txt(x+21,388,j?tr("","Limiter"):tr("","Compressor"),16,fg,true);hwSwitch(x+229,388,j?8236:8230);
 hwSlide(x+22,427,247,j?8237:8231,j?-40:-80,0,tr("","Threshold"));
 }
 rect(332,501,598,129,16,panel);
 txt(354,530,tr("","Microphone noise reduction"),16,fg,true);
 hwSwitch(868,530,8250);
 hwSlide(354,569,554,8251,0,40,tr("","Strength"));
  btn(332,645,185,tr("","Refresh"),[]{enqueue(false,4,true);},false,!busy());
 btn(530,645,185,tr("","Revert"),[]{for(auto [a,v]:actual)if(dynamicsAddr(a))putField(a,v);},false,!busy());
 btn(728,645,202,tr("","Apply audio"),[]{enqueue(true,4);},true,!busy()&&(ready(8230)||ready(8236)||ready(8250)||ready(8251)));
 });
 else if(i==2)sectionAt(y,155,hardware);
 if(i==6)sectionAt(y,0,lighting);
 if(i==3)sectionAt(y,155,testing);
 if(i==5){
 sectionAt(y,155,[]{rect(332,155,598,111,16,panel);txt(354,182,tr("","Start at login"));if(getenv("APPIMAGE"))txt(900,182,"DEB only",13,mut,false,2);else softSwitch(867,182,autostart);
 txt(354,231,tr("","Use Stream profile when OBS starts"));softSwitch(867,231,autoobs);
 });
 sectionAt(y+125,395,systemPage);
 }
 y+=heights[i];
 }
 cairo_restore(c);
 if(scrollMax>0){
 int range=bottom-top,th=max(50,range*range/total);
 int py=top+scrollY*(range-th)/scrollMax;
 bool hover=hit(936,top,14,range,{},[=](double){scrollY=clamp(int((my-top-th/2)*scrollMax/(range-th)),0,scrollMax);});
 rect(941,top,4,range,2,panel);rect(941,py,4,th,2,hover?mut:0x575a63);
 }
 S state=offlineInput()?tr("","No microphone"):labelOf(dev,tr("","Active   /   48 kHz • mono"));
 dot(338,625,4,state.find(tr("","Active"))==0?mint:gold);
 txt(352,625,state,12,mut,false,0,202);
 bool expanded=any_of(opened,opened+8,[](bool v){return v;});
 if(expanded)btn(767,609,163,tr("","Collapse all"),[]{fill_n(opened,8,false);scrollY=0;focus=-1;},false,true,32);
 S hint=protectedConfig?tr("","Saving disabled"):labelOf(tip,tr("","Profile saved automatically."));
 txt(expanded?754:927,625,hint,12,mut,false,2,expanded?195:363);
}
void render(W ctx,int w,int h){
 static unsigned seen=generation;
 if(seen!=generation){seen=generation;menu={};focus=-1;dragging={};}
 c=ctx;targets.clear();zoom=min(w/950.,h/650.);ox=(w-950*zoom)/2;oy=(h-650*zoom)/2;
 cairo_save(c);cairo_translate(c,ox,oy);cairo_scale(c,zoom,zoom);
 frame();sheet();popup();cairo_restore(c);
}
