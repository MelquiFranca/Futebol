#pragma once
#include "renderer/characters/proportions.hpp"
namespace futebol::render::characters {
struct ProfileRing {float y,x,z,depth,width;};
// Ascending horizontal rings; closed ends, shared interior vertices, UV seam.
template<unsigned N> void loft(Mesh& out,const ProfileRing (&rings)[N],RGB color){
 constexpr unsigned S=24;IndexedMesh<N*(S+1)+2,N*S*6> mesh;
 for(unsigned j=0;j<N;++j){auto r=rings[j];float x=1,z=0;for(unsigned i=0;i<=S;++i){if(i==S){x=1;z=0;}mesh.add({r.x+x*r.depth,r.y,r.z+z*r.width},float(i)/S,float(j)/(N-1));float nx=x*.965925826f-z*.258819045f;z=x*.258819045f+z*.965925826f;x=nx;}}
 for(unsigned j=0;j+1<N;++j)for(unsigned i=0;i<S;++i){unsigned a=j*(S+1)+i,b=a+1,c=b+S+1,e=a+S+1;mesh.triangle(a,e,c);mesh.triangle(a,c,b);}
 unsigned bottom=mesh.add({rings[0].x,rings[0].y,rings[0].z},.5f,0),top=mesh.add({rings[N-1].x,rings[N-1].y,rings[N-1].z},.5f,1);
 for(unsigned i=0;i<S;++i){mesh.triangle(bottom,i,i+1);unsigned a=(N-1)*(S+1)+i;mesh.triangle(top,a+1,a);}
 mesh.normals();for(unsigned j=0;j<N;++j){unsigned a=j*(S+1),b=a+S;auto n=unit(mesh.vertices[a].normal+mesh.vertices[b].normal);mesh.vertices[a].normal=mesh.vertices[b].normal=n;}mesh.append(out,color);
}
inline void build_silhouette(Mesh& m){
 const auto p=adult;RGB skin{.76f,.68f,.56f},shirt{.22f,.48f,.72f},shorts{.24f,.29f,.36f},sock{.78f,.81f,.83f},boot{.16f,.18f,.21f};
 const ProfileRing torso[]={{p.hipY-.015f,0,0,.12f,.17f},{1.02f,0,0,.12f,.16f},{1.10f,0,0,.115f,p.waistHalf},{1.20f,.008f,0,.14f,.19f},{1.32f,.012f,0,.155f,.235f},{1.40f,0,0,.13f,p.shoulderHalf},{1.45f,0,0,.095f,.19f},{1.48f,0,0,.075f,.085f}};loft(m,torso,shirt);
 const ProfileRing pelvis[]={{.88f,0,0,.10f,.16f},{.94f,0,0,.13f,.19f},{1.02f,0,0,.13f,.175f}};loft(m,pelvis,shorts);
 const ProfileRing neck[]={{1.44f,0,0,.08f,.08f},{1.53f,0,0,.075f,.075f},{1.57f,0,0,.08f,.08f}};loft(m,neck,skin);
 proportion_volume(m,{0,p.height-p.head*.5f,0},{.125f,p.head*.5f,.115f},skin);
 for(int side=0;side<2;++side){float s=side?1.f:-1.f;
 const ProfileRing sleeve[]={{1.28f,0,s*.30f,.085f,.085f},{1.36f,0,s*.275f,.10f,.10f},{1.43f,0,s*.23f,.09f,.085f}};loft(m,sleeve,shirt);
 const ProfileRing arm[]={{.88f,0,s*.46f,.043f,.045f},{.98f,0,s*.425f,.055f,.06f},{1.08f,0,s*.39f,.073f,.073f},{1.15f,0,s*.36f,.06f,.06f},{1.23f,0,s*.33f,.08f,.08f},{1.32f,0,s*.29f,.082f,.08f}};loft(m,arm,skin);
 proportion_volume(m,{0,.83f,s*.46f},{.045f,.085f,.055f},skin);
 const ProfileRing leg[]={{.09f,0,s*p.legSide,.048f,.05f},{.18f,-.012f,s*p.legSide,.06f,.06f},{.31f,-.025f,s*p.legSide,.087f,.077f},{.43f,0,s*p.legSide,.07f,.07f},{p.kneeY,.012f,s*p.legSide,.075f,.075f},{.62f,0,s*p.legSide,.09f,.09f},{.76f,0,s*p.legSide,.112f,.105f},{.94f,0,s*p.legSide,.105f,.10f}};loft(m,leg,skin);
 const ProfileRing socks[]={{.09f,0,s*p.legSide,.05f,.052f},{.18f,-.012f,s*p.legSide,.062f,.062f},{.31f,-.025f,s*p.legSide,.089f,.079f},{.43f,0,s*p.legSide,.072f,.072f}};loft(m,socks,sock);
 const ProfileRing pants[]={{.73f,0,s*p.legSide,.116f,.11f},{.82f,0,s*p.legSide,.12f,.115f},{.96f,0,s*p.legSide,.11f,.105f}};loft(m,pants,shorts);
 proportion_volume(m,{.065f,.065f,s*p.legSide},{.155f,.065f,.085f},boot);
 }
}
}
