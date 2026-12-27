#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <utility>
#include "renderer/characters/mannequin.hpp"

using namespace futebol::render;
using namespace futebol::render::characters;
#define REQUIRE(x) do { if(!(x)){std::cerr<<"Failed at "<<__LINE__<<" : " #x "\n";return 1;} } while(false)
int main(){
 static Mannequin m;
 Athlete profiles[]={{},{1.66f,.93f,.92f,.92f,.88f,.89f,.90f,.96f,.96f},
 {1.96f,1.08f,1.10f,1.09f,1.13f,1.10f,1.11f,1.04f,1.05f},
 {1.55f,.9f,1.12f,.88f,1.15f,.85f,1.15f,1.08f,.92f},
 {2.10f,1.1f,.88f,1.12f,.85f,1.12f,.85f,.92f,1.08f}};
 for(auto a:profiles){
  m.build(a);
  REQUIRE(!m.overflow && m.size>0 && m.size%3==0);
  std::map<std::pair<int,int>,int> edges;
  bool seen[4096]={};
  for(unsigned i=0;i<m.size;i+=3){
   for(unsigned j=0;j<3;j++){
    int u=m.indices[i+j],v=m.indices[i+(j+1)%3];
    REQUIRE(unsigned(u)<m.count && u!=v);
    ++edges[std::make_pair(u,v)];seen[u]=true;
   }
   auto p=m.vertices[m.indices[i]].p;
   auto normal=cross(m.vertices[m.indices[i+1]].p-p,m.vertices[m.indices[i+2]].p-p);
   REQUIRE(dot(normal,normal)>1e-14f);
  }
  for(auto [e,n]:edges){
   REQUIRE(n==1 && edges.count(std::make_pair(e.second,e.first))==1);
  }
  auto rest=skin_palette(body_pose(m.shape,1,0));
  float bottom=10,top=0;
  for(unsigned i=0;i<m.count;i++){
   auto v=m.vertices[i];
   REQUIRE(seen[i] && v.w.a<joint_count && v.w.b<joint_count && v.w.blend>=0 && v.w.blend<=1);
   REQUIRE(leg_error(v.p,skin_point(v.p,v.w,rest))<1e-9f);
   bottom=std::min(bottom,v.p.y);top=std::max(top,v.p.y);
  }
  REQUIRE(bottom==0 && std::abs(top-a.height)<1e-5f);
  for(unsigned clip=0;clip<=lab_clip_count+1;clip++)for(int frame=0;frame<=20;frame++){
   auto p=body_pose(m.shape,clip,frame/20.f);
   if(clip==44)for(int j:{13,16,23,24})REQUIRE(leg_error(p.position(j),m.shape.joint(j))<1e-6f);
   auto palette=skin_palette(p);
   // Inspect the corrected geometry, including the keeper's overhead reach.
   V3 posed[4096];
   for(unsigned i=0;i<m.count;i++){
    auto v=m.vertices[i];posed[i]=skin_point(v.p,v.w,palette);
   }
   m.shoulders(p,[&](unsigned i,V3 q){posed[i]=q;});
   for(auto& arm:m.upperArms){
    for(unsigned row=0;row<m.capRows;row++)for(unsigned j=0;j<8;j++){
     unsigned idx=arm.first+16*row+j;
     auto d=posed[idx]-posed[idx+8];
     auto original=m.vertices[idx].p-m.vertices[idx+8].p;
     REQUIRE(dot(d,d)>.70f*dot(original,original) && dot(d,d)<1.30f*dot(original,original));
     if(clip==1)REQUIRE(leg_error(posed[idx],m.vertices[idx].p)<1e-9f);
     if(row){
      auto prev=posed[idx-16]-posed[idx-8];
      REQUIRE(dot(unit(d),unit(prev))>.83f);
     }
    }
   }
   if(clip==45){
    // Monitor the diameters across the throat during a complete turn.
    auto point=[&](unsigned i){auto v=m.vertices[i];return skin_point(v.p,v.w,palette);};
    for(unsigned row=6;row<=14;row++){
     for(unsigned j=0;j<12;j++){
      unsigned a=24*row+j,b=a+12;
      float restWidth=leg_error(m.vertices[a].p,m.vertices[b].p);
      float width=leg_error(point(a),point(b));
      REQUIRE(width>.90f*restWidth && width<1.10f*restWidth);
      if(row>6){
       auto lower=unit(point(a)-point(b));
       auto upper=unit(point(a-24)-point(b-24));
       REQUIRE(dot(lower,upper)>.97f);
      }
     }
    }
    if(frame==0 || frame==20)REQUIRE(leg_error(p.position(4),m.shape.joint(4))<1e-8f);
   }
   for(unsigned i=0;i<m.count;i++){
    auto q=posed[i];
    REQUIRE(std::isfinite(dot(q,q)) && dot(q,q)<64.f);
   }
  }
  std::cout<<"PASS "<<a.height<<" m / "<<m.count<<" vertices / "<<m.size/3<<" triangles / 966 poses\n";
 }
}
