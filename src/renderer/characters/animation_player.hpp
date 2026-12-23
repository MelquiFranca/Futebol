#pragma once
#include "renderer/characters/animation_clip.hpp"
#include "renderer/characters/foot_ik.hpp"
namespace futebol::render::characters {
inline RigPose blend_poses(const RigPose& a,const RigPose& b,float weight){
 RigPose p;float f=clamp(weight,0,1);
 for(unsigned i=0;i<joint_count;++i)p.rotations[i]=nlerp(a.rotations[i],b.rotations[i],f);
 p.rootOffset=a.rootOffset*(1-f)+b.rootOffset*f;p.evaluate();return p;
}
inline const AnimationClip& rest_clip(){static const AnimationKey keys[]={AnimationKey{},diagnostic_key(1,0)};static const AnimationClip c{"Rest",1,keys,2};return c;}
inline constexpr unsigned lab_clip_count=38;
inline const AnimationClip& lab_clip(unsigned i){
 switch(i){case 1:return rest_clip();case 2:return idle_clip();case 3:return walk_clip();case 4:return run_clip();case 5:return sprint_clip();case 6:return brake_clip();case 7:return strafe_clip(true);case 8:return strafe_clip(false);case 9:return backward_clip();case 10:return dribble_clip();case 11:return reception_clip(true);case 12:return reception_clip(false);case 13:return strike_clip(true,false);case 14:return strike_clip(false,false);case 15:return strike_clip(true,true);case 16:return strike_clip(false,true);case 17:return power_shot_clip(true);case 18:return power_shot_clip(false);case 19:return tackle_clip(true,false);case 20:return tackle_clip(false,false);case 21:return tackle_clip(true,true);case 22:return tackle_clip(false,true);case 23:return keeper_variant<KeeperMove::Ready,true>();case 24:return keeper_variant<KeeperMove::Shuffle,true>();case 25:return keeper_variant<KeeperMove::Shuffle,false>();case 26:return keeper_variant<KeeperMove::Low,true>();case 27:return keeper_variant<KeeperMove::High,true>();case 28:return keeper_variant<KeeperMove::Dive,true>();case 29:return keeper_variant<KeeperMove::Dive,false>();case 30:return duel_variant<DuelMove::Shield,true>();case 31:return duel_variant<DuelMove::Shield,false>();case 32:return duel_variant<DuelMove::Shoulder,true>();case 33:return duel_variant<DuelMove::Shoulder,false>();case 34:return duel_variant<DuelMove::Absorb,true>();case 35:return duel_variant<DuelMove::Absorb,false>();case 36:return duel_variant<DuelMove::Orient,true>();case 37:return duel_variant<DuelMove::Orient,false>();default:return diagnostic_clip();}
}
inline const AnimationClip& next_lab_clip(const AnimationClip* current){
 for(unsigned i=0;i<lab_clip_count;++i)if(current==&lab_clip(i))return lab_clip((i+1)%lab_clip_count);
 return lab_clip(0);
}
enum class PlaybackState : unsigned { Stopped, Playing, Paused, Finished };
struct AnimationPlayer {
 const AnimationClip* clip=&diagnostic_clip();
 float time=0,speed=1;
 bool loop=true;
 PlaybackState state=PlaybackState::Stopped;
 RigPose source{};float fadeTime=0,fadeDuration=0;
 void select(const AnimationClip& c){clip=&c;stop();}
 void transition(const AnimationClip& c,float duration){if(!valid_clip(c)||c.duration<=0)return;source=pose();clip=&c;time=0;fadeTime=0;fadeDuration=duration>0?duration:0;play();}
 void stop(){fadeDuration=0;time=0;state=PlaybackState::Stopped;}
 void play(){if(!valid_clip(*clip)||clip->duration<=0){state=PlaybackState::Finished;return;}if(state==PlaybackState::Finished||time>=clip->duration)time=0;state=PlaybackState::Playing;}
 void pause(){if(state==PlaybackState::Playing)state=PlaybackState::Paused;}
 void seek(float seconds){fadeDuration=0;time=clamp(seconds>=0?seconds:0,0,clip->duration);state=PlaybackState::Paused;}
 void step(int direction){seek(time+float(direction)/60);}
 void set_speed(float s){speed=clamp(s>=0?s:1,.25f,2.f);}
 void advance(float dt){
 if(state!=PlaybackState::Playing||!(dt>0))return;
 // Bound suspension gaps; normal frames use elapsed seconds.
 float delta=clamp(dt,0,.25f);fadeTime+=delta;time+=delta*speed;
 if(time>=clip->duration){if(loop&&clip->cyclic){while(time>=clip->duration)time-=clip->duration;}else{time=clip->duration;fadeDuration=0;state=PlaybackState::Finished;}}
 }
 // Deterministic lab contact anchors sampled at the start of each stance.
 // No persistent state: seeking, looping and pause produce the same pose.
 RigPose pose()const{
  auto target=sample_clip(*clip,time);
  if(fadeDuration>0&&fadeTime<fadeDuration)return blend_poses(source,target,fadeTime/fadeDuration);
  bool walk=clip==&walk_clip()||clip==&dribble_clip(),run=clip==&run_clip()||clip==&sprint_clip(),back=clip==&backward_clip();
  bool strafe=clip==&strafe_clip(true)||clip==&strafe_clip(false);
  if(!(walk||run||back||strafe||clip==&idle_clip()||clip==&brake_clip()))return target;
  float support[2]={};
  for(unsigned side=0;side<2;++side){
   float phase=time/clip->duration;
   float offset=side==0?0:.5f;
   if(strafe)offset=((side==0)==(clip==&strafe_clip(true)))?.5f:0;
   float local=phase+offset;if(local>=1)local-=1;
   float stance=run?.25f:strafe?.50f:.42f;
   support[side]=clip==&idle_clip()?1:clip==&brake_clip()?0:clamp(local/.08f,0,1)*clamp((stance-local)/.12f,0,1);
  }
  adjust_pelvis(target,0,support[0],support[1]);
  for(unsigned side=0;side<2;++side){
   bool left=side==0;float phase=time/clip->duration;
   float offset=left?0:.5f;
   if(strafe)offset=(left==(clip==&strafe_clip(true)))?.5f:0;
   float local=phase+offset;if(local>=1)local-=1;
   float stance=run?.25f:strafe?.50f:.42f;
   bool stationary=clip==&idle_clip(),brake=clip==&brake_clip();
   bool contact=stationary||(!brake&&local<stance);
   
   FootLock lock;
   if(contact){
    float start=stationary?0:(offset==0?0:.5f)*clip->duration;
    auto anchor=sample_clip(*clip,start);
    lock.update(anchor.position(leg_chain(left).ankle),true,0);
   }
   float weight=stationary?1:clamp(local/.08f,0,1)*clamp((stance-local)/.12f,0,1);
   // Local anchors are not world-space plants: avoid dragging in-place cycles.
   ground_foot(target,left,0,lock,contact,weight*.25f);
  }
  return target;
 }
};
enum class AnimationState : unsigned { Idle, Walk, Run, Sprint, Action };
struct AnimationStateMachine {
 AnimationState state=AnimationState::Idle;
 float elapsed=0;
 bool update(float dt,float speed,bool sprint,bool action){
 AnimationState next=action?AnimationState::Action:speed<.15f?AnimationState::Idle:sprint?AnimationState::Sprint:speed<2.5f?AnimationState::Walk:AnimationState::Run;
 if(next!=state){state=next;elapsed=0;return true;}
 if(dt>0)elapsed+=dt;return false;
 }
};
}
