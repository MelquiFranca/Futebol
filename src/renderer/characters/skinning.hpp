#pragma once
#include "renderer/characters/rig_pose.hpp"
namespace futebol::render::characters {
struct SkinWeight {unsigned a,b;float blend;};
inline float skin_smooth(float x){x=clamp(x,0,1);return x*x*(3-2*x);}
inline SkinWeight transition(Joint a,Joint b,float x){return {unsigned(a),unsigned(b),skin_smooth(x)};}
inline SkinWeight rigid(Joint a){return transition(a,a,0);}
 // Shared spatial weights keep coincident vertices of clothing and skin together.
inline SkinWeight skin_weight(V3 p){
 float z=p.z<0?-p.z:p.z;bool left=p.z>=0;
 Joint shoulder=left?Joint::ShoulderL:Joint::ShoulderR,elbow=left?Joint::ElbowL:Joint::ElbowR,wrist=left?Joint::WristL:Joint::WristR,palm=left?Joint::PalmL:Joint::PalmR;
 Joint hip=left?Joint::HipL:Joint::HipR,knee=left?Joint::KneeL:Joint::KneeR,ankle=left?Joint::AnkleL:Joint::AnkleR,toe=left?Joint::ToeL:Joint::ToeR;
 if(p.y>1.52f)return transition(Joint::Neck,Joint::Head,(p.y-1.52f)/.06f);
 if(p.y>1.43f)return transition(Joint::Chest,Joint::Neck,(p.y-1.43f)/.09f);
 if(z>.21f&&p.y>.73f&&p.y<1.43f){
 if(p.y<.86f)return transition(wrist,palm,(.86f-p.y)/.055f);
 if(p.y<.94f)return transition(elbow,wrist,(.94f-p.y)/.08f);
 if(p.y<1.21f)return transition(shoulder,elbow,(1.21f-p.y)/.12f);
 return transition(Joint::Chest,shoulder,(z-.21f)/.10f);
 }
 if(p.y>=1.23f)return transition(Joint::Spine,Joint::Chest,(p.y-1.23f)/.13f);
 if(p.y>=1.02f)return transition(Joint::Pelvis,Joint::Spine,(p.y-1.02f)/.15f);
 if(p.y>=.86f)return transition(Joint::Pelvis,hip,(1.02f-p.y)/.16f);
 if(p.y>=.43f)return transition(hip,knee,(.61f-p.y)/.18f);
 if(p.y>=.045f)return transition(knee,ankle,(.15f-p.y)/.105f);
 return transition(ankle,toe,(p.x-.08f)/.09f);
}
struct SkinPalette {Mat4 bones[joint_count];};
inline SkinPalette skin_palette(const RigPose& pose){SkinPalette p{};for(unsigned i=0;i<joint_count;++i){auto inv=joint_matrix(rest_rig[i].position*(-1.f),{});p.bones[i]=multiply(pose.global[i],inv);}return p;}
inline V3 skin_point(V3 p,SkinWeight w,const SkinPalette& s){return transform_point(s.bones[w.a],p)*(1-w.blend)+transform_point(s.bones[w.b],p)*w.blend;}
}
