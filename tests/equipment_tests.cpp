#include <cmath>
#include <iostream>
#include "renderer/characters/identity_mesh.hpp"
#include "renderer/characters/kit.hpp"
using namespace futebol::render;
using namespace futebol::render::characters;
#define CHECK(x) do {if(!(x)){std::cerr<<"Failure at "<<__LINE__<<" : " #x "\n";return 1;}}while(false)
#include "renderer/characters/equipment.hpp"
int main(){
 static Mannequin m;
 static Kit kit;
 static Equipment gear{kit};
 struct Point{V3 xyz;float a,b,t;};
 static Point points[Kit::capacity];
 Athlete profiles[]={{},{1.66f,.93f,.92f,.92f,.88f,.89f,.90f,.96f,.96f},
 {1.96f,1.08f,1.10f,1.09f,1.13f,1.10f,1.11f,1.04f,1.05f}};
 for(auto a:profiles){
  m.build(a);
  Portrait face{m,{}};face.f.hair=3;face.f.beard=3;face.build();
  for(unsigned arm=0;arm<=2;arm++)for(unsigned boot=0;boot<=2;boot++)
  for(unsigned sleeve=0;sleeve<=4;sleeve++)for(unsigned width=0;width<=2;width++){
   KitFit cut{unsigned(sleeve<3),unsigned(sleeve==4?0:2),3,3,sleeve%3,2,2,2,true};
   kit.build(m,cut,boot!=0);
   gear.build(m,{boot,1+width%2,width%2,arm,width,sleeve%3,width?1.10f:.94f});
   CHECK(!kit.overflow&&kit.count<=Kit::capacity);
   CHECK((gear.start<gear.bandStart)==bool(boot));
   CHECK((gear.bandStart<kit.count)==bool(arm));
   for(unsigned i=0;i<kit.size;i++)CHECK(kit.indices[i]<kit.count);
   unsigned studs=0,laces=0;
   for(unsigned i=0;i<kit.size/3;i++){
    studs+=kit.panels[i]==Stud;
    laces+=kit.panels[i]==Lace;
   }
   // Each octagonal stud has 16 side triangles and 6 on each cap.
   CHECK(studs==(boot?2*28*(width%2?14:10):0));
   CHECK(bool(laces)==bool(boot&&width%2));
   for(unsigned clip:{1,4,18,27,44,46}){
    auto pose=body_pose(m.shape,clip,.5f);
    auto palette=skin_palette(pose);
    for(unsigned i=0;i<m.count;i++){
     auto v=m.vertices[i];points[i].xyz=skin_point(v.p,v.w,palette);
    }
    m.shoulders(pose,[](unsigned i,V3 v){points[i].xyz=v;});
    kit.dress(m,points);gear.pose(m,palette,points);
    for(unsigned i=gear.start;i<kit.count;i++){
     V3 v=points[i].xyz;CHECK(std::isfinite(v.x+v.y+v.z));
    }
    if(boot&&clip==46){
     float heel=points[gear.start+2*12+10].xyz.y;
     float toe=points[gear.start+10*12+10].xyz.y;
     CHECK(heel>toe+.035f);
    }
    for(unsigned i=gear.bandStart;i<kit.count;i+=17){
     V3 d=points[i].xyz-points[i+16].xyz;CHECK(dot(d,d)<1e-10f);
    }
   }
  }
 }
}
