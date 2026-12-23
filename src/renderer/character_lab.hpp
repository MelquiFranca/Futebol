#pragma once
#include "renderer/characters/silhouette.hpp"
#include "renderer/characters/skinning.hpp"
#include "renderer/characters/animation_player.hpp"
namespace futebol::render {
using CharacterMesh=MeshBuffer<32768>;
inline void build_character_model(CharacterMesh& m,characters::HairStyle hair=characters::HairStyle::Classic,characters::Identity id={},characters::CharacterLOD lod=characters::CharacterLOD::Full){unsigned playerStart=m.count;characters::build_silhouette(m,id,lod);unsigned start=m.count;characters::build_hair(m,lod==characters::CharacterLOD::Far?characters::HairStyle::Buzz:hair,characters::hair_colors[id.hair<5?id.hair:0]);characters::tag_material(m,start,characters::CharacterMaterial::Hair);
 constexpr float heights[]={1.f,1.70f/1.80f,1.90f/1.80f};float scale=heights[id.height<3?id.height:0];
 for(unsigned i=playerStart;i<m.count;++i){auto& v=m.data[i];float weight=clamp((1.52f-v.y)/.14f,0,1);float width=id.body==1?.92f:id.body==2?1.08f:1.f;float depth=id.body==1?.94f:id.body==2?1.06f:1.f;v.z*=1+(width-1)*weight;v.x*=1+(depth-1)*weight;v.y*=scale;}
}
inline void build_character_lab(CharacterMesh& m,characters::HairStyle hair=characters::HairStyle::Classic,characters::Identity id={}){m.clear();characters::IndexedMesh<256,768> platform;characters::pedestal(platform);platform.append(m,{.42f,.45f,.49f});for(unsigned i=0;i<m.count;++i)m.data[i].material=20.f;build_character_model(m,hair,id);}
// Cached static match models; per-frame work is limited to placement and team tint.
using MatchActorMesh=MeshBuffer<340000>;
inline Mat4 matchView{};
inline void match_actor(MatchActorMesh& m,float x,float z,bool blue,bool active,Vec2 facing,Pose,bool keeper){
 m.ring(x,z,.48f,.48f,.025f,{.24f,.18f,.12f});
 if(active)m.ring(x,z,.72f,.085f,.035f,{1,.85f,.24f});
 // Clip W is camera-space depth for the perspective projection.
 float depth=matchView.m[3]*x+matchView.m[7]*.9f+matchView.m[11]*z+matchView.m[15];
 auto lod=characters::character_lod(depth);
 static CharacterMesh cache[2][3];
 auto& src=cache[keeper?1:0][unsigned(lod)];
 if(!src.count){characters::Identity id{};id.keeper=keeper?1:0;build_character_model(src,characters::HairStyle::Classic,id,lod);}
 if(src.overflow||m.count+src.count>m.capacity){m.overflow=true;return;}
 for(unsigned i=0;i<src.count;++i){auto v=src.data[i];float dx=v.x,dz=v.z;
 v.x=x+dx*float(facing.x)-dz*float(facing.z);v.z=z+dx*float(facing.z)+dz*float(facing.x);
 if(v.material==16.f||v.material==19.f){
 // Recolor jersey and its matching sock accents, retaining neutral shorts and prints.
 bool jersey=keeper?(v.g>v.r*1.5f&&v.g>v.b*1.3f):(v.b>v.r*2.f&&v.g>v.r*1.5f);
 if(jersey){float shade=keeper?v.g/.48f:v.b/.72f;RGB c=keeper?(blue?RGB{.95f,.67f,.15f}:RGB{.65f,.28f,.85f}):(blue?RGB{.18f,.55f,.95f}:RGB{.91f,.23f,.20f});v.r=clamp(c.r*shade,0,1);v.g=clamp(c.g*shade,0,1);v.b=clamp(c.b*shade,0,1);}
 }
 m.data[m.count++]=v;
 }
}
// UV is unused by the cartoon material branch; pack two joint indices and blend
// only in the dedicated animation model, leaving ordinary meshes unchanged.
inline void build_skinned_model(CharacterMesh& m){m.clear();characters::build_silhouette(m,{},characters::CharacterLOD::Full,characters::bind_region<32768>);unsigned start=m.count;characters::build_hair(m,characters::HairStyle::Classic,characters::hair_colors[0]);characters::tag_material(m,start,characters::CharacterMaterial::Hair);characters::bind_region(m,start,characters::SkinRegion::Head,0);}
inline void build_animation_lab(CharacterMesh& m,bool skeletonOnly=true,float blend=0,const characters::RigPose* overridePose=nullptr){
 m.clear();if(!skeletonOnly)build_character_model(m);auto pose=overridePose?*overridePose:characters::animation_lab_pose(skeletonOnly?blend:0);
 for(unsigned i=0;i<unsigned(characters::Joint::Count);++i){auto a=characters::rest_rig[i];a.position=pose.position(i);m.box(a.position,{.018f,.018f,.018f},{1.f,.72f,.12f});if(a.parent<0)continue;auto b=pose.position(unsigned(a.parent));V3 d=a.position-b;V3 side=unit(cross(d,{1,0,0}))*.009f;if(dot(side,side)<.000001f)side={0,.009f,0};V3 other=unit(cross(d,side))*.009f;m.quad(b-side,b+side,a.position+side,a.position-side,{.12f,.78f,.95f});m.quad(b-other,b+other,a.position+other,a.position-other,{.12f,.78f,.95f});}
}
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
