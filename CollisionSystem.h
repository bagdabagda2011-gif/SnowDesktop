#pragma once
#include "ParticleSystem.h"
struct Stain{float x,y,m,t,seed;};
struct Shelf:Box{
 vector<float> heights;vector<unsigned char> visible;
 vector<Stain> stains;
 bool active=false;
 float pitch=4;
 Shelf(const Box& b):Box(b){int n=max(1,int(ceilf(w/4)));pitch=w/n;heights.resize(n);visible.resize(n,1);}
 int cell(float X)const{return clamp(int((X-x)/pitch),0,int(heights.size())-1);}
 float top(float X)const{return y-heights[cell(X)];}
 bool contains(float X,float Y,float radius=0)const{return X>=x-radius&&X<x+w+radius&&Y>=top(X)-radius&&Y<=y+h+radius&&visible[cell(X)];}
};
struct CollisionSystem:ParticleSystem{
 using ParticleSystem::ParticleSystem;
 vector<Shelf> shelves;
 vector<vector<int>> bins;
 int bin(float x)const{return clamp(int((x-area.left)/96),0,int(bins.size())-1);}
 void index(){
 bins.assign(1+(area.right-area.left)/96,{});
 for(int i=0;i<int(shelves.size());i++){auto& b=shelves[i];for(int j=bin(b.x);j<=bin(b.x+b.w);j++)bins[j].push_back(i);}
 }
 Shelf* landing(float x,float prev,float y){
 if(bins.empty())return nullptr;
 Shelf* hit=nullptr;float best=1e8;
 for(int i:bins[bin(x)]){auto& b=shelves[i];if(x<b.x||x>=b.x+b.w||!b.visible[b.cell(x)])continue;
 float t=b.top(x);if(prev<=t+1&&y>=t&&t<best){best=t;hit=&b;}}
 return hit;
 }
};
