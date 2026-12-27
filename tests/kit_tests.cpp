#include <cmath>
#include <iostream>
#include <map>
#include <utility>
#include "renderer/characters/identity_mesh.hpp"
#include "renderer/characters/kit.hpp"
using namespace futebol::render;
using namespace futebol::render::characters;
#define CHECK(x) do {if(!(x)){std::cerr<<"Failure at "<<__LINE__<<" : " #x "\n";return 1;}}while(false)

int main(){
 static Mannequin m;
 static Kit kit;
 struct Point{V3 xyz;};
 static Point posed[Kit::capacity];
 Athlete profiles[]={{},{1.66f,.93f,.92f,.92f,.88f,.89f,.90f,.96f,.96f},
 {1.96f,1.08f,1.10f,1.09f,1.13f,1.10f,1.11f,1.04f,1.05f}};
 unsigned outfits=0,frames=0,maximum=0;
 for(auto a:profiles){
  m.build(a);
  Portrait face{m,{}};face.f.hair=3;face.f.beard=3;face.build();
  for(unsigned shirt=0;shirt<=1;shirt++)for(unsigned base=0;base<=2;base++)
  for(unsigned shorts=0;shorts<=3;shorts++)for(unsigned socks=0;socks<=3;socks++){
   KitFit f{shirt,base,shorts,socks,socks%3,shorts%3,base,base};
   kit.build(m,f);
   CHECK(!kit.overflow && kit.size%3==0);
   bool found[8]={};
   std::map<std::pair<int,int>,int> edges;
   for(unsigned i=0;i<kit.size;i+=3){
    CHECK(kit.panels[i/3]<8);
    found[kit.panels[i/3]]=true;
    for(unsigned j=0;j<3;j++){
     unsigned u=kit.indices[i+j],v=kit.indices[i+(j+1)%3];
     CHECK(u<kit.count&&v<kit.count&&u!=v);
     ++edges[std::make_pair(u,v)];
    }
   }
   CHECK(found[Chest]==bool(shirt)&&found[Trunks]==bool(shorts)&&found[Sock]==bool(socks));
   CHECK(found[Undershirt]==bool(base&&(!shirt||(base==2&&f.sleeves!=2)||(base==1&&f.sleeves==0))));
   for(auto [e,n]:edges)CHECK(n==1&&edges.count(std::make_pair(e.second,e.first))==1);
   if(!shirt&&!base&&!shorts&&!socks)CHECK(kit.size==m.size&&kit.count==m.count);
   ++outfits;
  }
  for(unsigned fit=0;fit<3;fit++)for(unsigned reveal=0;reveal<2;reveal++){
   kit.build(m,{1,2,fit+1,fit+1,fit,fit,fit,fit,bool(reveal)});
   CHECK(!kit.overflow);
   if(kit.size>maximum)maximum=kit.size;
   for(unsigned clip:{1,4,17,27,44,45})for(int frame=0;frame<=20;frame++){
    auto pose=body_pose(m.shape,clip,frame/20.f);
    auto pal=skin_palette(pose);
    for(unsigned i=0;i<m.count;i++){
     auto v=m.vertices[i];posed[i].xyz=skin_point(v.p,v.w,pal);
    }
    m.shoulders(pose,[](unsigned i,V3 q){posed[i].xyz=q;});
    kit.dress(m,posed);
    for(unsigned i=m.count;i<kit.count;i++){
     auto v=kit.cloth[i];
     CHECK(v.source<m.count);
     auto q=posed[i].xyz;
     CHECK(std::isfinite(dot(q,q))&&q.y>=0);
     if(posed[v.source].xyz.y>v.allowance)
      CHECK(std::abs(leg_error(q,posed[v.source].xyz)-v.allowance*v.allowance)<1e-6f);
    }
    frames++;
   }
  }
 }
 std::cout<<outfits<<" outfits, "<<frames<<" frames, peak "<<maximum<<" indices\n";
}
