#pragma once
#include "renderer/characters/silhouette.hpp"
namespace futebol::render {
using CharacterMesh=MeshBuffer<32768>;
inline void build_character_lab(CharacterMesh& m,characters::HairStyle hair=characters::HairStyle::Classic,characters::Identity id={}){m.clear();characters::IndexedMesh<256,768> platform;characters::pedestal(platform);platform.append(m,{.42f,.45f,.49f});for(unsigned i=0;i<m.count;++i)m.data[i].material=20.f;characters::build_silhouette(m,id);unsigned start=m.count;characters::build_hair(m,hair,characters::hair_colors[id.hair<5?id.hair:0]);characters::tag_material(m,start,characters::CharacterMaterial::Hair);}
inline Mat4 character_camera(float aspect,float orbit,float elevation,float zoom){
 aspect=clamp(aspect,.4f,4.f);zoom=clamp(zoom,.65f,2.2f);elevation=clamp(elevation,-.35f,.85f);
 V3 target{0,.90f,0};float fit=aspect<1.f?1.f/aspect:1.f;
 V3 eye=target+unit(V3{wave(orbit+.25f),elevation,wave(orbit)})*(3.8f*fit/zoom);
 V3 f=unit(target-eye),r=unit(cross(f,{0,1,0})),u=cross(r,f);
 Mat4 view{{r.x,u.x,-f.x,0,r.y,u.y,-f.y,0,r.z,u.z,-f.z,0,-dot(r,eye),-dot(u,eye),dot(f,eye),1}};
 constexpr float n=.05f,F=40.f,k=2.41421356f;
 Mat4 proj{{k/aspect,0,0,0,0,k,0,0,0,0,-(F+n)/(F-n),-1,0,0,-2*F*n/(F-n),0}};
 return multiply(proj,view);
}
}
