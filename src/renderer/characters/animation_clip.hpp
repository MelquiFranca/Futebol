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
inline RigPose animation_lab_pose(float seconds){return sample_clip(diagnostic_clip(),seconds);}
}
