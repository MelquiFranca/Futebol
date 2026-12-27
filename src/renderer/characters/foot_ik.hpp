#pragma once
#include "renderer/characters/two_bone_ik.hpp"
namespace futebol::render::characters {
inline V3 inverse_direction(const Mat4& m,V3 v){
 return {m.m[0]*v.x+m.m[1]*v.y+m.m[2]*v.z,m.m[4]*v.x+m.m[5]*v.y+m.m[6]*v.z,m.m[8]*v.x+m.m[9]*v.y+m.m[10]*v.z};
}
inline Quat aim_rotation(V3 a,V3 b){
 a=unit(a);b=unit(b);float c=dot(a,b);
 if(c<-.9999f){V3 axis=unit(cross(a,a.x*a.x<.8f?V3{1,0,0}:V3{0,0,1}));return {axis.x,axis.y,axis.z,0};}
 V3 axis=cross(a,b);return normalized({axis.x,axis.y,axis.z,1+c});
}
struct LegChain {unsigned hip,knee,ankle,toe;};
inline LegChain leg_chain(bool left){return left?LegChain{11,12,13,23}:LegChain{14,15,16,24};}
inline float leg_error(V3 a,V3 b){V3 d=a-b;return dot(d,d);}
inline void aim_joint(RigPose& p,unsigned joint,unsigned child,V3 direction){
 auto parent=unsigned(rest_rig[joint].parent);
 V3 local=inverse_direction(p.global[parent],direction);
 V3 rest=p.bind.joint(child)-p.bind.joint(joint);
 p.rotations[joint]=constrain_rotation(joint,aim_rotation(rest,local));p.evaluate();
}
// Preserve the authored knee plane where possible; never accept a worse target.
inline bool solve_foot(RigPose& p,bool left,V3 target,float weight=1,bool level=true,bool forwardKnee=false){
 auto l=leg_chain(left);RigPose candidate=p;
 V3 hip=p.position(l.hip),knee=p.position(l.knee),ankle=p.position(l.ankle);
 V3 axis=unit(target-hip),pole=knee-hip;pole=pole-axis*dot(pole,axis);
 if(forwardKnee||dot(pole,pole)<1e-6f)pole={1,0,0};
 auto s=solve_two_bone(hip,target,hip+pole,root(leg_error(p.bind.joint(l.hip),p.bind.joint(l.knee))),root(leg_error(p.bind.joint(l.knee),p.bind.joint(l.ankle))));if(!s.valid)return false;
 if(forwardKnee){
  // Orient the thigh's hinge axis to the solved knee plane. A shortest
  // arc alone leaves arbitrary twist and makes lateral steps discontinuous.
  const V3 thigh=unit(s.middle-hip),shin=unit(s.end-s.middle);
  const auto& parent=candidate.global[unsigned(rest_rig[l.hip].parent)];
  V3 normal=unit(cross(shin,thigh));
  if(dot(normal,normal)<.5f)normal={0,0,1};
  const Quat swing=aim_rotation({0,-1,0},inverse_direction(parent,thigh));
  const auto swungNormal=transform_point(joint_matrix({},swing),{0,0,1});
  const Quat twist=aim_rotation(swungNormal,inverse_direction(parent,normal));
  candidate.rotations[l.hip]=constrain_rotation(l.hip,compose(twist,swing));
  const float cosine=clamp(dot(thigh,shin),-1,1);
  candidate.rotations[l.knee]=constrain_rotation(l.knee,{0,0,-root((1-cosine)*.5f),root((1+cosine)*.5f)});
  candidate.evaluate();
 }else{
  aim_joint(candidate,l.hip,l.knee,s.middle-hip);
  aim_joint(candidate,l.knee,l.ankle,s.end-candidate.position(l.knee));
 }
 // Level the foot in the model frame, respecting ankle limits.
 V3 forward=inverse_direction(candidate.global[l.knee],{1,0,0});
 V3 up=inverse_direction(candidate.global[l.knee],{0,1,0});
 Quat q=aim_rotation({1,0,0},forward);
 V3 rotatedUp=transform_point(joint_matrix({},q),{0,1,0});
 q=compose(aim_rotation(rotatedUp,up),q);
 if(level)candidate.rotations[l.ankle]=constrain_rotation(l.ankle,q);
 candidate.evaluate();
 if(leg_error(candidate.position(l.ankle),target)>leg_error(ankle,target)+1e-7f)return false;
 const unsigned joints[]={l.hip,l.knee,l.ankle};for(unsigned j:joints)candidate.rotations[j]=nlerp(p.rotations[j],candidate.rotations[j],weight);
 candidate.evaluate();if(leg_error(candidate.position(l.ankle),target)>leg_error(ankle,target)+1e-7f)return false;
 p=candidate;return true;
}
// Anchors are in the caller's coordinate frame; reset on discontinuities.
struct FootLock {
 bool active=false;V3 anchor{};
 void reset(){active=false;}
 V3 update(V3 current,bool contact,float ground){
  if(!contact){reset();return current;}
  if(!active){anchor={current.x,ground+.09f,current.z};active=true;}
  return anchor;
 }
};
inline float foot_clearance(const RigPose& p,bool left){
 auto l=leg_chain(left);
 // Conservative sole samples in ankle-local coordinates, including toe tip.
 const V3 points[]={{-.065f,-.09f,0},{.15f,-.09f,0},{.20f,-.065f,0}};
 float y=p.position(l.toe).y-.035f*p.bind.scale;
 for(auto v:points){float h=transform_point(p.global[l.ankle],v*p.bind.scale).y;if(h<y)y=h;}
 return y;
}
// Bounded vertical compensation before leg IK. Only lower for a planted
// foot that is floating; never sacrifice clearance of the opposite foot.
inline float adjust_pelvis(RigPose& p,float ground,float leftSupport,float rightSupport){
 float l=foot_clearance(p,true)-ground,r=foot_clearance(p,false)-ground;
 float lowest=l<r?l:r;
 float support=leftSupport>rightSupport?leftSupport:rightSupport;
 float delta=0;
 if(lowest<0)delta=clamp(-lowest,0,.045f);
 else if(support>0){
  float gap=leftSupport>=rightSupport?l:r;
  delta=-clamp(gap,0,.035f)*support;
  if(-delta>lowest)delta=-lowest;
 }
 p.rootOffset.y+=delta;p.evaluate();return delta;
}
inline void ground_foot(RigPose& p,bool left,float ground,FootLock& lock,bool contact,float weight=1){
 auto l=leg_chain(left);V3 ankle=p.position(l.ankle);
 V3 target=lock.update(ankle,contact,ground);
 // Do not flatten or anchor a swinging foot. Preserve its authored ankle.
 if(contact&&weight>0){
  RigPose candidate=p;
  if(solve_foot(candidate,left,target,weight,true)&&foot_clearance(candidate,left)>=foot_clearance(p,left)-.005f)p=candidate;
 }
 float deficit=ground+(contact?0:.015f)-foot_clearance(p,left);
 if(deficit>0){
  RigPose candidate=p;target=p.position(l.ankle);target.y+=deficit;
  if(solve_foot(candidate,left,target,1,false)&&foot_clearance(candidate,left)>foot_clearance(p,left))p=candidate;
 }
}
}
