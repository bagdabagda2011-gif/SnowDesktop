#include "SnowAccumulation.h"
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
}
