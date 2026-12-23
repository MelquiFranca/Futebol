#pragma once
#include "renderer/characters/rig_pose.hpp"
#include "renderer/characters/silhouette.hpp"
namespace futebol::render::characters {
struct SkinWeight {unsigned a,b;float blend;};
inline float skin_smooth(float x){x=clamp(x,0,1);return x*x*(3-2*x);}
inline SkinWeight transition(Joint a,Joint b,float x){return {unsigned(a),unsigned(b),skin_smooth(x)};}
inline SkinWeight rigid(Joint a){return transition(a,a,0);}
// Explicit anatomical ownership, continuous transitions along each chain.
inline SkinWeight region_weight(V3 p,SkinRegion region,float side=0){
 bool left=side==0?p.z>=0:side>0;
 Joint shoulder=left?Joint::ShoulderL:Joint::ShoulderR,elbow=left?Joint::ElbowL:Joint::ElbowR,wrist=left?Joint::WristL:Joint::WristR,palm=left?Joint::PalmL:Joint::PalmR;
 Joint hip=left?Joint::HipL:Joint::HipR,knee=left?Joint::KneeL:Joint::KneeR,ankle=left?Joint::AnkleL:Joint::AnkleR,toe=left?Joint::ToeL:Joint::ToeR;
 switch(region){
 case SkinRegion::Head: return transition(Joint::Neck,Joint::Head,(p.y-1.52f)/.06f);
 case SkinRegion::Torso: if(p.y>1.23f)return transition(Joint::Spine,Joint::Chest,(p.y-1.23f)/.13f);return transition(Joint::Pelvis,Joint::Spine,(p.y-1.02f)/.21f);
 case SkinRegion::Waist: return rigid(Joint::Pelvis);
 case SkinRegion::Accessory: 
 case SkinRegion::Arm:
 if(p.y>=1.25f)return transition(Joint::Chest,shoulder,(1.36f-p.y)/.11f);
 if(p.y>=1.05f)return transition(shoulder,elbow,(1.23f-p.y)/.18f);
 if(p.y>=.84f)return transition(elbow,wrist,(.96f-p.y)/.12f);
 return transition(wrist,palm,(.84f-p.y)/.06f);
 case SkinRegion::Shorts: return transition(Joint::Pelvis,hip,(.915f-p.y)/.15f);
 case SkinRegion::Leg:
 if(p.y>=.43f)return transition(hip,knee,(.61f-p.y)/.18f);
 return transition(knee,ankle,(.15f-p.y)/.105f);
 case SkinRegion::Foot: return transition(ankle,toe,(p.x-.08f)/.09f);
 }
 return rigid(Joint::Pelvis);
}
inline SkinWeight skin_weight(V3 p){return region_weight(p,SkinRegion::Leg);}
template<unsigned C> void bind_region(MeshBuffer<C>& m,unsigned start,SkinRegion region,float side){for(unsigned i=start;i<m.count;++i){auto& v=m.data[i];auto w=region_weight({v.x,v.y,v.z},region,side);v.u=float(w.a*32+w.b);v.v=w.blend;}}
struct SkinPalette {Mat4 bones[joint_count];};
inline SkinPalette skin_palette(const RigPose& pose){SkinPalette p{};for(unsigned i=0;i<joint_count;++i){auto inv=joint_matrix(rest_rig[i].position*(-1.f),{});p.bones[i]=multiply(pose.global[i],inv);}return p;}
inline V3 skin_point(V3 p,SkinWeight w,const SkinPalette& s){return transform_point(s.bones[w.a],p)*(1-w.blend)+transform_point(s.bones[w.b],p)*w.blend;}
}
