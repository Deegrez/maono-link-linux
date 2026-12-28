#define main maono_main
#include "main.cpp"
#undef main
// Headless test only. No GTK widgets are constructed.
void gtk_label_set_text(W,const char*){}
void gtk_widget_set_sensitive(W,int){}
#include <cassert>
int main(){
 using namespace studio;
 demo=true;hw.pid=260;hw.model="PD200X";installScenarios();
 W surf=cairo_image_surface_create(0,950,650);W ctx=cairo_create(surf);
 auto draw=[&]{render(ctx,950,650);};
 auto clickAt=[&](int x,int y){mx=x;my=y;draw();for(auto it=targets.rbegin();it!=targets.rend();it++)if(it->over()){auto fn=it->click;assert(fn);fn();return;}abort();};
 draw();assert(!scrollMax&&!advanced);
 config=fs::current_path()/"tmp"/"test-eq";
 for(auto t:targets)assert(!(t.x==559&&t.w==271));extra[profile][10]=1;copy_n(presets10[2],10,extra[profile]);
 clickAt(500,502);draw();assert(opened[3]);clickAt(825,625);draw();
 clickAt(840,32);draw();assert(advanced&&!scrollMax);
 int row=0;
 for(int i:{0,1,2,6,3,5}){
 clickAt(500,117+row++*73);draw();assert(opened[i]);assert(scrollMax>0);if(i==0){clickAt(530,238);draw();assert(menu.options.size()>=14);menu={};}
 for(int j=0;j<=scrollMax;j+=72){scrollY=j;draw();for(auto&t:targets)if(t.x>=330&&t.y>=70&&t.y<603)assert(t.y+t.h<=603);}
 clickAt(825,625);draw();assert(!opened[i]&&scrollMax==0);
 }
 clickAt(500,191);draw();clickAt(530,260);draw();assert(menu.options.size()==5&&menu.index==2);menu={};
 clickAt(710,176);draw();assert(hardwareMode()&&!extra[profile][10]);clickAt(600,297);draw();assert(menu.options.size()==4);menu={};
 eqReadOnly=true;studio::sample[8229]=4;draw();clickAt(600,297);assert(menu.options.size()==5);menu={};eqReadOnly=false;chooseMode(false);Bank curves;for(int k=0;k<50;k++)curves[to_string(k)][0]=k%10;assert(commitBank(curves));bank.clear();loadBank();assert(bank==curves);bank.clear();fs::remove(eqFile());
 clickAt(825,625);draw();clickAt(500,480);draw();assert(opened[5]);assert(profileName(0)=="Conference"&&menu.options.empty());clickAt(825,625);draw();
 clickAt(720,30);draw();assert(!advanced&&!scrollMax);
 hw.pid=257;originalEQ=draftEQ={20};setMode(true);opened[1]=true;scrollY=73;draw();assert(draftEQ.mode==20);clickAt(480,234);assert(menu.options.size()>=4);auto choose=menu.select;menu={};choose(1);assert(draftEQ.gains[3]==-40&&originalEQ.gains[3]==0);
 setMode(false);draw();assert(draftEQ.mode==20&&draftEQ.gains[3]==-40);assert(menu.options.empty());setMode(true);opened[1]=true;scrollY=73;draw();assert(draftEQ.mode==20&&draftEQ.gains[3]==-40);setMode(false);draw();
 auto old=config;
 config=fs::path("tmp")/"upgrade";fs::remove(database());load();installScenarios();int custom=cloneProfile("My voice",0);assert(custom>=6);profile=custom;extra[profile][11]=2;extra[profile][12]=77;assert(save());load();assert(!protectedConfig&&profile==custom&&profileName(profile)=="My voice"&&profileName(1)=="Stream"&&extra[profile][12]==77);fs::remove(database());
 config=fs::path("tmp")/"settings";
 setMode(false);demo=false;setMode(true);assert(read1("tmp/interface-mode")=="advanced");setMode(false);assert(read1("tmp/interface-mode")=="basic");config=old;
 demo=true;hw.pid=257;active=device=1;hardwareID="test";hidAccess=true;hw.report=true;
 enqueue(false,3,true);assert(jobs.size()==1&&settings(257)[jobs.front().index].addr==8242);jobs.clear();enqueue(false,4,true);assert(jobs.size()==6);for(auto j:jobs)assert(dynamicsAddr(settings(257)[j.index].addr));jobs.clear();
 enqueue(false,true,true);assert(jobs.size()==3);for(auto j:jobs)assert(settings(257)[j.index].addr>=8246);jobs.clear();
 enqueue(false,false,true);assert(jobs.size()==8);for(auto j:jobs)assert(partOf(settings(257)[j.index].addr)==0);jobs.clear();
 enqueue(false,2,true);assert(jobs.size()==1&&settings(257)[jobs.front().index].addr==8229);jobs.clear();
 enqueue(false,false);assert(jobs.size()==12);jobs.clear();
 actual={{8229,0},{8227,98},{8246,1}};mode=1;
 for(auto [addr,value]:actual)fields[addr]={nullptr,3};
 enqueue(true,2);assert(jobs.size()==1&&settings(257)[jobs.front().index].addr==8229);jobs.clear();
 enqueue(true,0);assert(jobs.size()==1&&settings(257)[jobs.front().index].addr==8227);jobs.clear();
 actual.erase(8229);eqReadOnly=true;enqueue(true,2);assert(jobs.empty());
 cairo_destroy(ctx);cairo_surface_destroy(surf);puts("single page OK");
}
