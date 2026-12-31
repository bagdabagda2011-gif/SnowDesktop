#include "SnowSimulation.h"
#include <cstdlib>
void verify(bool ok,const char* name){if(!ok){printf("FAIL %s\n",name);exit(1);}printf("OK %s\n",name);}
float total(SnowAccumulation& s){float m=0;for(auto& b:s.shelves){for(float h:b.heights)m+=h*b.pitch*s.density();for(auto& p:b.stains)m+=p.m;}for(auto& p:s.dust)m+=p.mass;return m;}
int main(){
 Settings cfg;cfg[Melt]=0;
 Box floorBox{L"floor",0,600,800,1,0},icon{L"icon",120,200,48,48,1};
 SnowAccumulation s(cfg,{0,0,800,620});s.sync({icon,floorBox});
 s.deposit(s.shelves[0],144,60);for(int i=0;i<80;i++)s.settle(.025f);
 verify(abs(total(s)-60)<.01&&s.shelves[0].heights[5]>0,"slope and mass");
 s.sync({floorBox});verify(!s.dust.empty(),"release");for(int i=0;i<240;i++)s.snowfall(1.f/120);
 verify(abs(total(s)-60)<.01&&s.dust.empty(),"collapse and redeposit");
cfg[Rate]=0;
 SnowSimulation a(cfg,{0,0,800,620});a.sync({floorBox});
 for(int i=0;i<200;i++)a.deposit(a.shelves[0],4.f*i,80);
 verify(a.grab(100,593),"grab");a.drag(240,590);
 verify(a.shelves[0].heights[40]<1&&abs(total(a)+a.balls[0].m-16000)<.1,"track and mass");
 a.drag(240,350);a.release(410,-350);a.advance(.2);verify(a.balls[0].y<350,"launch");
 for(int fps:{20,30,60,144}){
 SnowSimulation b(cfg,{0,0,800,620});b.sync({floorBox});b.balls.push_back({240,350,200,410,-350});
 for(int i=0;i<fps;i++)b.advance(1./fps);
 verify(b.ticks==120&&abs(b.balls[0].x-620.5)<2,"fixed dt");
 }
SnowSimulation c(cfg,{0,0,800,620});c.sync({icon,floorBox});
 c.balls.push_back({144,263,90,0,-4500});c.advance(.025);
 verify(c.balls.empty()&&!c.shelves[0].stains.empty()&&abs(total(c)-90)<.02,"high speed icon and fragments");
 icon.x+=140;c.sync({icon,floorBox});verify(!c.shelves[0].stains.empty()&&abs(total(c)-90)<.02,"moving icon");
 c.clean(c.shelves[0]);verify(c.shelves[0].stains.empty()&&abs(total(c)-90)<.02,"clean");
SnowSimulation man(cfg,{0,0,800,620});man.sync({floorBox});
 man.balls={{400,570,3251},{400,518,1749},{400,481,813}};man.advance(.5);
 verify(man.balls[2].level==3,"stack three balls");
 man.sync({});man.advance(.1);verify(man.balls[2].level==0,"lose support");
}
