#pragma once
#include "renderer/characters/rig_pose.hpp"
namespace futebol::render::characters {
// Immutable, non-owning clip view; keys use seconds and local rotations.
// Key storage must outlive the clip. No allocation or platform clock.
struct AnimationKey {float time=0;Quat rotations[joint_count]{};V3 rootOffset{};};
struct AnimationClip {const char* name;float duration;const AnimationKey* keys;unsigned count;};
inline bool valid_clip(const AnimationClip& c){
 if(!c.keys||!c.count||!(c.duration>=0)||c.keys[0].time!=0||c.keys[c.count-1].time!=c.duration)return false;
 for(unsigned i=1;i<c.count;++i)if(!(c.keys[i].time>c.keys[i-1].time))return false;
 return true;
}
inline RigPose sample_clip(const AnimationClip& c,float time){
 RigPose p;
 if(!valid_clip(c)){p.evaluate();return p;}
 if(!(time>=0))time=0;
 time=clamp(time,0,c.duration);
 unsigned lo=0,hi=c.count-1;
 while(hi-lo>1){unsigned mid=lo+(hi-lo)/2;if(c.keys[mid].time<=time)lo=mid;else hi=mid;}
 const auto& a=c.keys[lo];const auto& b=c.keys[hi];
 float f=hi==lo?0:(time-a.time)/(b.time-a.time);
 for(unsigned i=0;i<joint_count;++i)p.rotations[i]=nlerp(a.rotations[i],b.rotations[i],f);
 p.rootOffset=a.rootOffset*(1-f)+b.rootOffset*f;
 p.evaluate();return p;
}
inline AnimationKey diagnostic_key(float time,float amount){
 AnimationKey k;k.time=time;
 auto p=diagnostic_pose(amount);
 for(unsigned i=0;i<joint_count;++i)k.rotations[i]=p.rotations[i];
 return k;
}
inline const AnimationClip& diagnostic_clip(){
 static const AnimationKey keys[]={diagnostic_key(0,0),diagnostic_key(.5f,.5f),diagnostic_key(1,1)};
 static const AnimationClip clip{"Diagnostic",1,keys,3};return clip;
}
// In-place breathing cycle: lower body stays planted, upper body shifts
// subtly over the support base. Half-angle tangent avoids platform trig.
inline AnimationKey idle_key(float time,float breath,float sway){
 AnimationKey k;k.time=time;
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 set(Joint::Spine,.008f*sway,0,.008f+.006f*breath);
 set(Joint::Chest,.005f*sway,.006f*sway,-.006f-.012f*breath);
 set(Joint::Neck,-.005f*sway,-.004f*sway,.003f*breath);
 set(Joint::Head,-.006f*sway,-.003f*sway,-.004f*breath);
 set(Joint::ShoulderL,-.012f-.006f*breath,0,.009f*sway);
 set(Joint::ShoulderR,.012f+.006f*breath,0,-.009f*sway);
 set(Joint::ElbowL,0,0,.025f+.006f*breath);
 set(Joint::ElbowR,0,0,.025f+.006f*breath);
 return k;
}
inline const AnimationClip& idle_clip(){
 static const AnimationKey keys[]={idle_key(0,0,0),idle_key(.5f,.15f,.7f),idle_key(1,.5f,1),idle_key(1.5f,.85f,.7f),idle_key(2,1,0),idle_key(2.5f,.85f,-.7f),idle_key(3,.5f,-1),idle_key(3.5f,.15f,-.7f),idle_key(4,0,0)};
 static const AnimationClip c{"Idle",4,keys,9};return c;
}
inline RigPose animation_lab_pose(float seconds){return sample_clip(diagnostic_clip(),seconds);}
}
