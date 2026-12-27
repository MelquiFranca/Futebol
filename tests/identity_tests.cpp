#include <cmath>
#include <iostream>
#include <map>
#include <utility>
#include "renderer/characters/identity_mesh.hpp"
using namespace futebol::render;
using namespace futebol::render::characters;
#define CHECK(x) do { if(!(x)){std::cerr<<"Failed "<<__LINE__<<" " #x " at "<<total<<"\n";return 1;} } while(false)
int main(){
 static Mannequin body;
 static Portrait portrait{body,{}};
 unsigned total=0,maxCount=0,maxSize=0;
 for(int preset=0;preset<3;preset++){
  Athlete athlete;
  if(preset==1)athlete={1.66f,.93f,.92f,.92f,.88f,.89f,.90f,.96f,.96f};
  if(preset==2)athlete={1.96f,1.08f,1.10f,1.09f,1.13f,1.10f,1.11f,1.04f,1.05f};
  for(unsigned choice=0;choice<64;choice++){
   body.build(athlete);
   unsigned base=body.count;
   float v=preset==0?1:preset==1?.9f:1.1f;
   portrait.f={v,v,v,v,v,v,v,v,choice/16,(choice/4)%4,choice%4};
   portrait.start=0;
   portrait.build();
   CHECK(!body.overflow && body.count>base && body.size%3==0);
   if(maxCount<body.count)maxCount=body.count;
   if(maxSize<body.size)maxSize=body.size;
   std::map<std::pair<int,int>,int> edges;
   for(unsigned i=0;i<body.size;i+=3){
    for(int j=0;j<3;j++){
     unsigned a=body.indices[i+j],b=body.indices[i+(j+1)%3];
     CHECK(a<body.count && b<body.count && a!=b);
     ++edges[std::make_pair(a,b)];
    }
    auto p=body.vertices[body.indices[i]].p;
    auto n=cross(body.vertices[body.indices[i+1]].p-p,body.vertices[body.indices[i+2]].p-p);
    CHECK(dot(n,n)>1e-22f);
   }
   for(auto [e,n]:edges)CHECK(n==1 && edges.count(std::make_pair(e.second,e.first))==1);
   auto p=body_pose(body.shape,4,.3f);
   p.rotations[4]={.18f,.44f,-.16f,1};
   p.evaluate();
   auto palette=skin_palette(p);
   bool hair=false,beard=false,brows=false;
   for(unsigned i=base;i<body.count;i++){
    auto v=body.vertices[i];
    CHECK(v.w.a==4&&v.w.b==4);
    V3 q=skin_point(v.p,v.w,palette);
    CHECK(std::abs(leg_error(q,p.position(4))-leg_error(v.p,body.shape.joint(4)))<1e-6f);
    hair|=portrait.color[i]==Pigment::Hair;
    beard|=portrait.color[i]==Pigment::Beard;
    brows|=portrait.color[i]==Pigment::Brow;
   }
   CHECK(hair==bool(portrait.f.hair)&&beard==bool(portrait.f.beard)&&brows==bool(portrait.f.brow));
   total++;
  }
 }
 std::cout<<total<<" profiles passed, max "<<maxCount<<" vertices and "<<maxSize/3<<" triangles\n";
}
