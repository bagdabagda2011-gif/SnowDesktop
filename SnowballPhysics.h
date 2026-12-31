#pragma once
#include "SnowAccumulation.h"
struct Ball{
 float x,y,m,vx=0,vy=0,angle=0,squash=0;
 bool grounded=false;int level=0;
};
struct SnowballPhysics:SnowAccumulation{
 using SnowAccumulation::SnowAccumulation;
 vector<Ball> balls;
 int held=-1;
 float radius(const Ball& b)const{return sqrtf(b.m/(3.141593f*density()*1.15f));}
 int ballAt(float x,float y)const{
 for(int i=int(balls.size())-1;i>=0;i--){auto& b=balls[i];if(hypotf(x-b.x,y-b.y)<radius(b)+4)return i;}return -1;}
 Shelf* at(float x,float y,float pad=0){
 for(auto& b:shelves)if(b.contains(x,y,pad))return &b;return nullptr;}
 bool canGrab(float x,float y){
 if(ballAt(x,y)>=0)return true;
 auto b=at(x,y,5);return b&&y<=b->y+5&&b->heights[b->cell(x)]>.35f&&balls.size()<48;}
 float dig(float x,float y,float rad,float amount,bool scatter){
 float gained=0;
 for(auto& b:shelves){
 if(x+rad<b.x||x-rad>b.x+b.w||y-rad>b.y)continue;
 for(int i=b.cell(x-rad);i<=b.cell(x+rad);i++){
 float dx=b.x+(i+.5f)*b.pitch-x;float chord=sqrtf(max(0.f,rad*rad-dx*dx));
 float& h=b.heights[i];if(h<=0||!b.visible[i]||y+chord<b.y-h)continue;
 float cut=clamp(y+chord-(b.y-h),0.f,h)*amount;
 h-=cut;float m=cut*b.pitch*density();gained+=m;
 if(scatter&&m>0)spill(x+dx,b.y-h-2,m,(dx>0?1:-1)*(60+randf()*100),-40-randf()*100);
 }}
 return gained;
 }
 bool grab(float x,float y){
 held=ballAt(x,y);if(held>=0)return true;
 if(!canGrab(x,y))return false;
 float m=dig(x,y,12,1,false);if(m<=0)return false;
 held=balls.size();balls.push_back({x,y,m});return true;}
 void drag(float x,float y){
 if(held<0)return;auto& b=balls[held];float dx=x-b.x,dy=y-b.y;
 int n=clamp(int(hypotf(dx,dy)/4)+1,1,1000);
 for(int i=0;i<n;i++){
 float r=radius(b);b.x+=dx/n;b.y+=dy/n;b.angle+=dx/n/max(2.f,r);
 b.m+=dig(b.x,b.y,max(9.f,r),1,false);
 }b.vx=b.vy=0;b.grounded=false;
 }
 void release(float vx,float vy){
 if(held<0)return;auto& b=balls[held];float k=cfg[Throw]*.01f/(1+b.m/52000);
 b.vx=clamp(vx*k,-4600.f,4600.f);b.vy=clamp(vy*k,-4600.f,4600.f);held=-1;}
 void burst(Ball& b,float m){
 int n=clamp(int(sqrtf(m)*1.6f),5,88);
 for(int i=0;i<n;i++){float t=randf()*6.283f,s=randf()*235;
 spill(b.x,b.y-2,m/n,cosf(t)*s+b.vx*.12f,sinf(t)*s-95+b.vy*.06f);}
 }
 void impact(Ball& b,Shelf& s,float power){
 b.squash=.28f;
 if(power>590){burst(b,b.m);b.m=0;}
 else if(power>255&&cfg[Stick]>20){
 int n=max(1,int(radius(b)));for(int i=-n;i<=n;i++)deposit(s,b.x+i,b.m/(2*n+1));b.m=0;}
 else{b.vy=power>85?-abs(b.vy)*.32f:0;b.vx*=power>85?.78f:.978f;b.grounded=b.vy==0;}
 }
 void flight(Ball& b,float dt){
 float r=radius(b);b.grounded=false;b.squash*=1-7*dt;
 b.vy+=cfg[Gravity]*9.8f*dt;float damp=1-dt*.15f;b.vx*=damp;b.vy*=damp;
 float speed=hypotf(b.vx,b.vy);
 if(speed>500&&b.m>10&&randf()<.38f){spill(b.x,b.y,.32f,b.vx*.1f,b.vy*.1f);b.m-=.32f;}
 int steps=max(1,int(ceilf(speed*dt/1.5f)));
 for(int j=0;j<steps;j++){
 float px=b.x,py=b.y;b.x+=b.vx*dt/steps;b.y+=b.vy*dt/steps;b.angle+=(b.x-px)/max(r,1.f);
 if(b.x<area.left+r||b.x>area.right-r){b.x=clamp(b.x,area.left+r,area.right-r);b.vx*=-.5f;}
 if(b.y<area.top+r){b.y=area.top+r;b.vy=abs(b.vy)*.45f;}
 for(auto& s:shelves){
 if(b.x+r<s.x||b.x-r>s.x+s.w||!s.visible[s.cell(b.x)])continue;
 float top=s.top(b.x);
 bool down=b.vy>=0&&b.y+r>=top&&(py+r<=top+max(3.f,r*.25f)||!s.kind);
 if(down){b.y=top-r;impact(b,s,abs(b.vy)*(1+r*.004f));return;}
 }
 if(b.y>area.bottom+r){b.y=area.top+r;b.vy=0;}
 }
 }
 void pairs(){
 for(int i=0;i<int(balls.size());i++)for(int j=0;j<i;j++){
 Ball& a=balls[i];Ball& b=balls[j];if(!a.m||!b.m||i==held||j==held)continue;
 float x=a.x-b.x,y=a.y-b.y,d=max(.001f,hypotf(x,y)),sep=radius(a)+radius(b)-d;if(sep<0)continue;
 x/=d;y/=d;float v=(a.vx-b.vx)*x+(a.vy-b.vy)*y;
 float fa=b.m/(a.m+b.m),fb=1-fa;
 if(v<0){a.vx-=1.48f*v*x*fa;a.vy-=1.48f*v*y*fa;b.vx+=1.48f*v*x*fb;b.vy+=1.48f*v*y*fb;}
 a.x+=sep*x*fa;a.y+=sep*y*fa;b.x-=sep*x*fb;b.y-=sep*y*fb;
 }}
 void physics(float dt){
 int sub=1;for(auto& b:balls)if(b.m>0)sub=max(sub,int(hypotf(b.vx,b.vy)*dt/max(1.f,radius(b)*.55f))+1);
 sub=min(64,sub);
 for(int k=0;k<sub;k++){for(int i=0;i<int(balls.size());i++)if(i!=held&&balls[i].m>0)flight(balls[i],dt/sub);pairs();}
 for(int i=int(balls.size())-1;i>=0;i--)if(!balls[i].m){balls.erase(balls.begin()+i);if(held>i)held--;}
 }
 void spheres(Renderer& r,float lead){
 for(auto& b:balls){float rad=radius(b),x=b.x+lead*b.vx,y=b.y+lead*b.vy;
 if(b.grounded)r.add(x,y+rad,rad*1.32f,rad*.26f,6,.32f,0,0,.13,.25,.39);
 r.add(x,y,rad*(1+b.squash),rad*(1-b.squash),4,1,b.angle,b.m);}
 }
};
