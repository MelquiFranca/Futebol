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
inline constexpr unsigned lab_clip_count=44;
inline const AnimationClip& lab_clip(unsigned i){
 switch(i){case 1:return rest_clip();case 2:return idle_clip();case 3:return walk_clip();case 4:return run_clip();case 5:return sprint_clip();case 6:return brake_clip();case 7:return strafe_clip(true);case 8:return strafe_clip(false);case 9:return backward_clip();case 10:return dribble_clip();case 11:return reception_clip(true);case 12:return reception_clip(false);case 13:return strike_clip(true,false);case 14:return strike_clip(false,false);case 15:return strike_clip(true,true);case 16:return strike_clip(false,true);case 17:return power_shot_clip(true);case 18:return power_shot_clip(false);case 19:return tackle_clip(true,false);case 20:return tackle_clip(false,false);case 21:return tackle_clip(true,true);case 22:return tackle_clip(false,true);case 23:return keeper_variant<KeeperMove::Ready,true>();case 24:return keeper_variant<KeeperMove::Shuffle,true>();case 25:return keeper_variant<KeeperMove::Shuffle,false>();case 26:return keeper_variant<KeeperMove::Low,true>();case 27:return keeper_variant<KeeperMove::High,true>();case 28:return keeper_variant<KeeperMove::Dive,true>();case 29:return keeper_variant<KeeperMove::Dive,false>();case 30:return duel_variant<DuelMove::Shield,true>();case 31:return duel_variant<DuelMove::Shield,false>();case 32:return duel_variant<DuelMove::Shoulder,true>();case 33:return duel_variant<DuelMove::Shoulder,false>();case 34:return duel_variant<DuelMove::Absorb,true>();case 35:return duel_variant<DuelMove::Absorb,false>();case 36:return duel_variant<DuelMove::Orient,true>();case 37:return duel_variant<DuelMove::Orient,false>();case 38:return reaction_variant<ReactionMove::Stagger,true>();case 39:return reaction_variant<ReactionMove::Stagger,false>();case 40:return reaction_variant<ReactionMove::Stumble,true>();case 41:return reaction_variant<ReactionMove::Stumble,false>();case 42:return reaction_variant<ReactionMove::Fall,true>();case 43:return reaction_variant<ReactionMove::Fall,false>();default:return diagnostic_clip();}
}
inline const AnimationClip& next_lab_clip(const AnimationClip* current){
 for(unsigned i=0;i<lab_clip_count;++i)if(current==&lab_clip(i))return lab_clip((i+1)%lab_clip_count);
 return lab_clip(0);
}
// Shared independent ball target for keeper catches. Reach is measured from
// the chest, not from the hands, so the hands must actively seek the ball.
inline bool keeper_catch(const AnimationClip& c){return &c==&lab_clip(26)||&c==&lab_clip(27)||&c==&lab_clip(28)||&c==&lab_clip(29);}
inline V3 keeper_ball_target(const AnimationClip& c,float time){
 float u=clamp(time/c.duration,0,1);
 auto pose=sample_clip(c,time);
 auto chest=pose.position(unsigned(Joint::Chest));
 bool low=&c==&lab_clip(26),high=&c==&lab_clip(27);
 float side=&c==&lab_clip(28)?1.f:-1.f;
 auto contact=sample_clip(c,c.duration*.5f).position(unsigned(Joint::Chest));
 V3 hit=contact+(low?V3{.40f,-.30f,0}:high?V3{.32f,.39f,0}:V3{.35f,.10f,side*.18f});
 if(hit.y<.11f)hit.y=.11f;
 if(u<.5f)return hit+V3{1.45f*(1-2*u),(low?-.05f:.18f)*(1-2*u),0};
 float f=clamp((u-.5f)*3,0,1);f=f*f*(3-2*f);
 V3 carry=chest+V3{.32f,-.16f,0};
 V3 q=hit*(1-f)+carry*f;if(q.y<.11f)q.y=.11f;return q;
}
inline void reach_keeper_hand(RigPose& p,bool left,V3 target,float weight){
 unsigned shoulder=unsigned(left?Joint::ShoulderL:Joint::ShoulderR),elbow=shoulder+1,wrist=shoulder+2,palm=unsigned(left?Joint::PalmL:Joint::PalmR);
 // Constrained coordinate descent on the actual palm, retaining the best pose.
 // Local rotations are composed with the current orientation rather than reset.
 RigPose best=p;
 for(unsigned iteration=0;iteration<10;++iteration){
  if(leg_error(best.position(palm),target)<.000025f)break;
  const unsigned chain[]={wrist,elbow,shoulder};for(unsigned j:chain){
   auto origin=best.position(j);V3 from=best.position(palm)-origin,to=target-origin;
   if(dot(from,from)<1e-8f||dot(to,to)<1e-8f)continue;
   unsigned parent=unsigned(rest_rig[j].parent);
   Quat delta=aim_rotation(inverse_direction(best.global[parent],from),inverse_direction(best.global[parent],to));
   RigPose candidate=best;
   candidate.rotations[j]=constrain_rotation(j,compose(nlerp({},delta,.75f),best.rotations[j]));
   candidate.evaluate();
   if(leg_error(candidate.position(palm),target)<leg_error(best.position(palm),target))best=candidate;
  }
 }
 const unsigned chain[]={shoulder,elbow,wrist};for(unsigned j:chain)p.rotations[j]=nlerp(p.rotations[j],best.rotations[j],weight);
 p.evaluate();
}
inline void keeper_reach(RigPose& p,const AnimationClip& c,float time){
 if(!keeper_catch(c))return;
 float u=clamp(time/c.duration,0,1),w=clamp(u/.28f,0,1);w=w*w*(3-2*w);
 V3 ball=keeper_ball_target(c,time);
 for(unsigned side=0;side<2;++side){
  bool left=side==0;V3 target=ball+V3{-.035f,0,left?.095f:-.095f};
  reach_keeper_hand(p,left,target,w);
 }
}
enum class AnimationLOD { Full, Medium, Far };
inline AnimationLOD animation_lod(float distance,bool priority=false){
 return priority||distance<12?AnimationLOD::Full:distance<25?AnimationLOD::Medium:AnimationLOD::Far;
}
inline float animation_sample_time(float time,float duration,AnimationLOD lod){
 if(lod==AnimationLOD::Full||time>=duration||time<=0)return time;
 float hz=lod==AnimationLOD::Medium?30.f:15.f;
 return float(unsigned(time*hz))/hz;
}
enum class PlaybackState : unsigned { Stopped, Playing, Paused, Finished };
struct AnimationPlayer {
 const AnimationClip* clip=&diagnostic_clip();
 float time=0,speed=1;
 bool loop=true;
 PlaybackState state=PlaybackState::Stopped;
 RigPose source{};float fadeTime=0,fadeDuration=0;
 void select(const AnimationClip& c){clip=&c;stop();}
 void transition(const AnimationClip& c,float duration){if(!valid_clip(c)||c.duration<=0)return;source=pose();cachedClip=nullptr;reducedClip=nullptr;clip=&c;time=0;fadeTime=0;fadeDuration=duration>0?duration:0;play();}
 void stop(){cachedClip=nullptr;reducedClip=nullptr;fadeDuration=0;time=0;state=PlaybackState::Stopped;}
 void play(){if(!valid_clip(*clip)||clip->duration<=0){state=PlaybackState::Finished;return;}if(state==PlaybackState::Finished||time>=clip->duration)time=0;state=PlaybackState::Playing;}
 void pause(){if(state==PlaybackState::Playing)state=PlaybackState::Paused;}
 void seek(float seconds){fadeDuration=0;time=clamp(seconds>=0?seconds:0,0,clip->duration);state=PlaybackState::Paused;}
 void step(int direction){seek(time+float(direction)/60);}
 void set_speed(float s){speed=clamp(s>=0?s:1,.25f,2.f);}
 void advance(float dt){
 if(state!=PlaybackState::Playing||!(dt>0))return;
 // Bound suspension gaps; normal frames use elapsed seconds.
 float delta=clamp(dt,0,.25f);if(fadeDuration>0)fadeTime=clamp(fadeTime+delta,0,fadeDuration);time+=delta*speed;
 if(time>=clip->duration){if(loop&&clip->cyclic){while(time>=clip->duration)time-=clip->duration;}else{time=clip->duration;fadeDuration=0;state=PlaybackState::Finished;}}
 }
 // Deterministic lab contact anchors sampled at the start of each stance.
 // No persistent state: seeking, looping and pause produce the same pose.
 RigPose evaluate_pose()const{
  auto target=sample_clip(*clip,time);
  keeper_reach(target,*clip,time);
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
 // Exact cache keys also cover direct public timeline edits and transitions.
 mutable RigPose cachedPose{};
 mutable const AnimationClip* cachedClip=nullptr;
 mutable float cachedTime=-1,cachedFade=-1,cachedDuration=-1;
 mutable unsigned poseEvaluations=0;
 RigPose pose()const{
  if(cachedClip!=clip||cachedTime!=time||cachedFade!=fadeTime||cachedDuration!=fadeDuration){
   cachedPose=evaluate_pose();cachedClip=clip;cachedTime=time;cachedFade=fadeTime;cachedDuration=fadeDuration;++poseEvaluations;
  }
  return cachedPose;
 }
 // Distant actors use authored poses at reduced sampling frequency.
 // Priority actors and the lab retain full IK and exact timeline sampling.
 RigPose pose_for_distance(float distance,bool priority=false)const{
  auto lod=animation_lod(distance,priority);
  if(lod==AnimationLOD::Full||fadeDuration>0&&fadeTime<fadeDuration)return pose();
  float at=animation_sample_time(time,clip->duration,lod);
  if(reducedClip!=clip||reducedTime!=at){
   reducedPose=sample_clip(*clip,at);reducedClip=clip;reducedTime=at;++reducedEvaluations;
  }
  return reducedPose;
 }
 mutable RigPose reducedPose{};
 mutable const AnimationClip* reducedClip=nullptr;
 mutable float reducedTime=-1;
 mutable unsigned reducedEvaluations=0;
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
