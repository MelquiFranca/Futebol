#pragma once
#include "renderer/characters/indexed_mesh.hpp"
namespace futebol::render::characters {
// Metres; +X forward, Y up, Z lateral. Static A-pose, not collision geometry.
struct Proportions {
 float height=1.80f,head=.29f,shoulderY=1.43f,shoulderHalf=.2244f,waistHalf=.13775f,hipHalf=.1786f;
 float hipY=.97f,kneeY=.52f,ankleY=.105f,elbowY=1.15f,wristY=.88f;
 float elbowSide=.34f,wristSide=.46f,legSide=.115f;
};
inline constexpr Proportions adult{};
// Smooth ellipsoidal measuring volumes, intentionally not final anatomy.
template<unsigned C> void proportion_volume(MeshBuffer<C>& out,V3 p,V3 radius,RGB color){
 IndexedMesh<256,1200> mesh;
 constexpr float cs[]={0,.38268343f,.70710678f,.92387953f,1,.92387953f,.70710678f,.38268343f,0};
 constexpr float sn[]={-1,-.92387953f,-.70710678f,-.38268343f,0,.38268343f,.70710678f,.92387953f,1};
 for(unsigned j=0;j<9;++j){float x=1,z=0;for(unsigned i=0;i<16;++i){mesh.add(p+V3{x*cs[j]*radius.x,sn[j]*radius.y,z*cs[j]*radius.z},float(i)/16,float(j)/8);float nx=x*.92387953f-z*.38268343f;z=x*.38268343f+z*.92387953f;x=nx;}}
 for(unsigned j=0;j<8;++j)for(unsigned i=0;i<16;++i){unsigned a=j*16+i,b=j*16+(i+1)%16,c=b+16,d=a+16;if(j!=7)mesh.triangle(a,d,c);if(j!=0)mesh.triangle(a,c,b);}
 mesh.normals();mesh.append(out,color);
}
inline void build_proportion_study(Mesh& m,const Proportions& p=adult){
 RGB clay{.76f,.68f,.56f},shirt{.22f,.48f,.72f},shorts{.24f,.29f,.36f},sock{.78f,.81f,.83f},boot{.16f,.18f,.21f};
 auto v=[&](V3 c,V3 r,RGB tint){proportion_volume(m,c,r,tint);};
 v({0,p.height-p.head*.5f,0},{.125f,p.head*.5f,.115f},clay);
 v({0,1.48f,0},{.085f,.09f,.085f},clay);
 v({0,1.29f,0},{.145f,.19f,p.shoulderHalf},shirt);
 v({0,1.08f,0},{.115f,.19f,p.waistHalf},shirt);
 v({0,p.hipY,0},{.13f,.13f,p.hipHalf},shorts);
 for(int side=0;side<2;++side){float s=side?1.f:-1.f;
  v({0,p.shoulderY-.035f,s*(p.shoulderHalf-.025f)},{.095f,.10f,.09f},shirt);
  v({0,(p.shoulderY+p.elbowY)*.5f-.02f,s*(p.shoulderHalf+p.elbowSide)*.5f},{.075f,.17f,.085f},clay);
  v({0,(p.elbowY+p.wristY)*.5f,s*(p.elbowSide+p.wristSide)*.5f},{.063f,.16f,.075f},clay);
  v({0,p.wristY-.055f,s*p.wristSide},{.045f,.085f,.055f},clay);
  v({0,(p.hipY+p.kneeY)*.5f,s*p.legSide},{.105f,.245f,.105f},clay);
  v({0,p.hipY-.09f,s*p.legSide},{.115f,.145f,.115f},shorts);
  v({0,(p.kneeY+p.ankleY)*.5f,s*p.legSide},{.078f,.22f,.075f},sock);
  v({.065f,.065f,s*p.legSide},{.155f,.065f,.085f},boot);
 }
}
}
