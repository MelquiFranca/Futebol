#pragma once
#include "renderer/characters/rest_rig.hpp"
namespace futebol::render::characters {
struct Quat {float x=0,y=0,z=0,w=1;};
inline float quat_dot(Quat a,Quat b){return a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;}
inline Quat normalized(Quat q){float n=root(quat_dot(q,q));if(n<.000001f)return {};return {q.x/n,q.y/n,q.z/n,q.w/n};}
inline Quat compose(Quat a,Quat b){return normalized({a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z});}
// Shortest-arc normalized linear interpolation, no platform trig dependency.
inline Quat nlerp(Quat a,Quat b,float t){a=normalized(a);b=normalized(b);t=clamp(t,0,1);if(quat_dot(a,b)<0)b={-b.x,-b.y,-b.z,-b.w};return normalized({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t,a.w+(b.w-a.w)*t});}
inline Mat4 joint_matrix(V3 p,Quat q){q=normalized(q);float x=q.x,y=q.y,z=q.z,w=q.w;return {{1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w),0,2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w),0,2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y),0,p.x,p.y,p.z,1}};}
inline V3 transform_point(const Mat4& m,V3 p){return {m.m[0]*p.x+m.m[4]*p.y+m.m[8]*p.z+m.m[12],m.m[1]*p.x+m.m[5]*p.y+m.m[9]*p.z+m.m[13],m.m[2]*p.x+m.m[6]*p.y+m.m[10]*p.z+m.m[14]};}
inline constexpr unsigned joint_count=unsigned(Joint::Count);
// Local rotation limits in the rest coordinate frame. Values are tangent
// of half angles; the Z axis is sagittal flexion (X forward, Y up).
struct JointLimit {V3 low,high;};
inline constexpr JointLimit joint_limits[]={
 {{-1,-1,-1},{1,1,1}}, // pelvis
 {{-.18f,-.27f,-.27f},{.18f,.27f,.36f}}, // spine
 {{-.27f,-.36f,-.27f},{.27f,.36f,.36f}}, // chest
 {{-.27f,-.58f,-.36f},{.27f,.58f,.36f}}, // neck
 {{-.36f,-.84f,-.47f},{.36f,.84f,.47f}}, // head
 {{-1.73f,-1,-.84f},{1.73f,1,2.75f}}, // shoulder L
 {{-.10f,-.18f,-.035f},{.10f,.18f,2.75f}}, // elbow L
 {{-.47f,-.58f,-.70f},{.47f,.58f,.70f}}, // wrist L
 {{-1.73f,-1,-.84f},{1.73f,1,2.75f}}, // shoulder R
 {{-.10f,-.18f,-.035f},{.10f,.18f,2.75f}}, // elbow R
 {{-.47f,-.58f,-.70f},{.47f,.58f,.70f}}, // wrist R
 {{-.58f,-.47f,-.36f},{.58f,.47f,1.73f}}, // hip L
 {{-.035f,-.035f,-2.75f},{.035f,.035f,.035f}}, // knee L
 {{-.27f,-.18f,-.36f},{.27f,.18f,.47f}}, // ankle L
 {{-.58f,-.47f,-.36f},{.58f,.47f,1.73f}}, // hip R
 {{-.035f,-.035f,-2.75f},{.035f,.035f,.035f}}, // knee R
 {{-.27f,-.18f,-.36f},{.27f,.18f,.47f}}, // ankle R
 {{-.18f,-.18f,-.18f},{.18f,.18f,.18f}}, // palm L
 {{-.18f,-.18f,-.18f},{.18f,.18f,.18f}}, // palm R
 {{-.47f,-.47f,-.58f},{.47f,.47f,.58f}}, // thumb L
 {{-.47f,-.47f,-.58f},{.47f,.47f,.58f}}, // thumb R
 {{-.18f,-.18f,-.18f},{.18f,.18f,1.f}}, // fingers L
 {{-.18f,-.18f,-.18f},{.18f,.18f,1.f}}, // fingers R
 {{-.035f,-.035f,-.18f},{.035f,.035f,.70f}}, // toe L
 {{-.035f,-.035f,-.18f},{.035f,.035f,.70f}} // toe R
};
static_assert(sizeof(joint_limits)/sizeof(joint_limits[0])==joint_count);
inline Quat constrain_rotation(unsigned i,Quat q){
 q=normalized(q);if(i>=joint_count)return {};
 if(i==unsigned(Joint::Pelvis))return q; // root orientation is unrestricted
 if(q.w<0)q={-q.x,-q.y,-q.z,-q.w};
 auto l=joint_limits[i];float w=q.w>.000001f?q.w:.000001f;
 return normalized({clamp(q.x/w,l.low.x,l.high.x),clamp(q.y/w,l.low.y,l.high.y),clamp(q.z/w,l.low.z,l.high.z),1});
}
// A value type so copying a pose never borrows an editor profile.
struct BindShape {
 float scale=1, shoulders=1, legScale=1, armScale=1;
 // A shorter cervical span on the procedural model only.
 float shoulderLift=0;
 V3 point(V3 p,unsigned i) const {
  bool arm=(i>=5&&i<=10)||(i>=17&&i<=22);
  if(arm){
   float side=p.z>0?1.f:-1.f;
   p.z=side*.256f*shoulders+(p.z-side*.256f)*armScale;
   p.y=1.32f+(p.y-1.32f)*armScale+shoulderLift;
  }
  if((i>=11&&i<=16)||i>=23) p.y+=(p.y>.09f?p.y-.09f:0)*(legScale-1);
  else p.y+=.85f*(legScale-1);
  return p*scale;
 }
 V3 skullCenter()const{return point(rest_rig[4].position,4);}
 V3 joint(unsigned i)const{
  auto p=rest_rig[i].position;
  if(i==2)p.y+=shoulderLift;
  // Rotate the skull near its base, below the cranial centre.
  if(i==4)p.y-=shoulderLift;
  return point(p,i);
 }
};
// Elevation of the shoulder girdle when reaching above chest level.
// The original rig has zero lift and keeps its authored translations.
inline float shoulderRise(BindShape shape,Quat q){
 float t=clamp((2*(q.x*q.x+q.z*q.z)-.55f)/1.2f,0,1);
 return shape.shoulderLift*shape.scale*t*t*(3-2*t);
}
struct RigPose {
 BindShape bind{};
 Quat rotations[joint_count]{};
 V3 rootOffset{};
 Mat4 local[joint_count]{},global[joint_count]{};
 void evaluate(){
  for(unsigned i=0;i<joint_count;++i){
   auto a=rest_rig[i];
   V3 p=a.parent<0?bind.joint(i)+rootOffset:bind.joint(i)-bind.joint(a.parent);
   auto q=constrain_rotation(i,rotations[i]);
   if(i==unsigned(Joint::ShoulderL)||i==unsigned(Joint::ShoulderR))p.y+=shoulderRise(bind,q);
   local[i]=joint_matrix(p,q);
   global[i]=a.parent<0?local[i]:multiply(global[a.parent],local[i]);
  }
 }
 V3 position(unsigned i)const{return transform_point(global[i],{});}
};
inline RigPose diagnostic_pose(float blend){RigPose p; p.rotations[unsigned(Joint::ShoulderL)]=nlerp({}, {0,0,.70710678f,.70710678f},blend);p.rotations[unsigned(Joint::ElbowL)]=nlerp({}, {0,0,.5f,.8660254f},blend);p.rotations[unsigned(Joint::HipR)]=nlerp({}, {0,0,.38268343f,.92387953f},blend);p.rotations[unsigned(Joint::KneeR)]=nlerp({}, {0,0,-.5f,.8660254f},blend);p.evaluate();return p;}
}
