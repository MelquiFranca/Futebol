#pragma once
#include "renderer/characters/animation_clip.hpp"
namespace futebol::render::characters {
enum class PlaybackState : unsigned { Stopped, Playing, Paused, Finished };
struct AnimationPlayer {
 const AnimationClip* clip=&diagnostic_clip();
 float time=0,speed=1;
 bool loop=true;
 PlaybackState state=PlaybackState::Stopped;
 void select(const AnimationClip& c){clip=&c;stop();}
 void stop(){time=0;state=PlaybackState::Stopped;}
 void play(){if(!valid_clip(*clip)||clip->duration<=0){state=PlaybackState::Finished;return;}if(state==PlaybackState::Finished||time>=clip->duration)time=0;state=PlaybackState::Playing;}
 void pause(){if(state==PlaybackState::Playing)state=PlaybackState::Paused;}
 void seek(float seconds){time=clamp(seconds>=0?seconds:0,0,clip->duration);state=PlaybackState::Paused;}
 void step(int direction){seek(time+float(direction)/60);}
 void set_speed(float s){speed=clamp(s>=0?s:1,.25f,2.f);}
 void advance(float dt){
 if(state!=PlaybackState::Playing||!(dt>0))return;
 // Bound suspension gaps; normal frames use elapsed seconds.
 time+=clamp(dt,0,.25f)*speed;
 if(time>=clip->duration){if(loop){while(time>=clip->duration)time-=clip->duration;}else{time=clip->duration;state=PlaybackState::Finished;}}
 }
 RigPose pose()const{return sample_clip(*clip,time);}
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
