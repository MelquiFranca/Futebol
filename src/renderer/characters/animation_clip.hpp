#pragma once
#include "renderer/characters/rig_pose.hpp"
namespace futebol::render::characters {
// Immutable, non-owning clip view; keys use seconds and local rotations.
// Key storage must outlive the clip. No allocation or platform clock.
struct AnimationKey {float time=0;Quat rotations[joint_count]{};V3 rootOffset{};};
struct AnimationClip {const char* name;float duration;const AnimationKey* keys;unsigned count;bool cyclic=true;};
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
// In-place walk, X forward. Each half cycle exchanges stance and swing.
inline AnimationKey walk_key(unsigned frame){
 constexpr float hip[]={.20f,.10f,0,-.10f,-.20f,-.12f,.04f,.18f};
 constexpr float knee[]={-.035f,-.12f,-.045f,-.055f,-.18f,-.36f,-.29f,-.09f};
 constexpr float ankle[]={-.08f,.025f,.045f,.12f,.13f,.05f,-.04f,-.09f};
 unsigned l=frame%8,r=(l+4)%8;
 AnimationKey k;k.time=float(frame)*.15f;
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 set(Joint::HipL,0,0,hip[l]);set(Joint::HipR,0,0,hip[r]);
 set(Joint::KneeL,0,0,knee[l]);set(Joint::KneeR,0,0,knee[r]);
 set(Joint::AnkleL,0,0,ankle[l]);set(Joint::AnkleR,0,0,ankle[r]);
 set(Joint::ShoulderL,-.025f,0,-hip[l]*.65f);set(Joint::ShoulderR,.025f,0,-hip[r]*.65f);
 set(Joint::ElbowL,0,0,.09f);set(Joint::ElbowR,0,0,.09f);
 set(Joint::Pelvis,0,.025f*hip[l]/.20f,0);
 set(Joint::Chest,0,-.045f*hip[l]/.20f,.015f);
 set(Joint::Head,0,.015f*hip[l]/.20f,-.01f);
 k.rootOffset={0,(l%4==0?-.025f:l%4==2?.005f:-.01f),0};
 return k;
}
inline const AnimationClip& walk_clip(){
 static const AnimationKey keys[]={walk_key(0),walk_key(1),walk_key(2),walk_key(3),walk_key(4),walk_key(5),walk_key(6),walk_key(7),walk_key(8)};
 static const AnimationClip c{"Walk",keys[8].time,keys,9};return c;
}
// Running cycle, in place, X forward; stance followed by airborne recovery.
inline AnimationKey run_key(unsigned frame){
 constexpr float hip[]={.32f,.12f,-.18f,-.30f,-.19f,.04f,.28f,.40f};
 constexpr float knee[]={-.12f,-.20f,-.12f,-.38f,-.65f,-.75f,-.48f,-.20f};
 constexpr float ankle[]={-.10f,.08f,.22f,.20f,.08f,-.08f,-.12f,-.12f};
 constexpr float height[]={-.025f,-.045f,.015f,.065f};
 unsigned l=frame%8,r=(l+4)%8;
 AnimationKey k;k.time=float(frame)*.10f;
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 set(Joint::HipL,0,0,hip[l]);set(Joint::HipR,0,0,hip[r]);
 set(Joint::KneeL,0,0,knee[l]);set(Joint::KneeR,0,0,knee[r]);
 set(Joint::AnkleL,0,0,ankle[l]);set(Joint::AnkleR,0,0,ankle[r]);
 set(Joint::ShoulderL,-.035f,0,-hip[l]*.85f);set(Joint::ShoulderR,.035f,0,-hip[r]*.85f);
 set(Joint::ElbowL,0,0,.65f);set(Joint::ElbowR,0,0,.65f);
 float twist=(hip[l]-hip[r])*.06f;
 set(Joint::Pelvis,0,twist,0);set(Joint::Spine,0,0,-.065f);
 set(Joint::Chest,0,-twist*1.5f,-.035f);set(Joint::Head,0,0,.045f);
 k.rootOffset={0,height[l%4],0};return k;
}
inline const AnimationClip& run_clip(){
 static const AnimationKey keys[]={run_key(0),run_key(1),run_key(2),run_key(3),run_key(4),run_key(5),run_key(6),run_key(7),run_key(8)};
 static const AnimationClip c{"Run",keys[8].time,keys,9};return c;
}
// Sprint: short stance, strong recovery, opposite arm drive, in-place.
inline AnimationKey sprint_key(unsigned frame){
 constexpr float hip[]={.46f,.18f,-.23f,-.34f,-.24f,.15f,.48f,.57f};
 constexpr float knee[]={-.14f,-.23f,-.09f,-.48f,-.95f,-1.05f,-.62f,-.25f};
 constexpr float ankle[]={-.12f,.09f,.32f,.25f,.10f,-.09f,-.16f,-.13f};
 constexpr float height[]={-.02f,-.035f,.035f,.085f};
 unsigned l=frame%8,r=(l+4)%8;
 AnimationKey k;k.time=float(frame)*.08f;
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 set(Joint::HipL,0,0,hip[l]);set(Joint::HipR,0,0,hip[r]);
 set(Joint::KneeL,0,0,knee[l]);set(Joint::KneeR,0,0,knee[r]);
 set(Joint::AnkleL,0,0,ankle[l]);set(Joint::AnkleR,0,0,ankle[r]);
 set(Joint::ShoulderL,-.045f,0,-hip[l]*.95f);set(Joint::ShoulderR,.045f,0,-hip[r]*.95f);
 set(Joint::ElbowL,0,0,.78f+.12f*hip[l]);set(Joint::ElbowR,0,0,.78f+.12f*hip[r]);
 float twist=(hip[l]-hip[r])*.065f;
 set(Joint::Pelvis,0,twist,-.025f);set(Joint::Spine,0,0,-.10f);
 set(Joint::Chest,0,-twist*1.5f,-.055f);set(Joint::Head,0,0,.075f);
 k.rootOffset={0,height[l%4],0};return k;
}
inline const AnimationClip& sprint_clip(){
 static const AnimationKey keys[]={sprint_key(0),sprint_key(1),sprint_key(2),sprint_key(3),sprint_key(4),sprint_key(5),sprint_key(6),sprint_key(7),sprint_key(8)};
 static const AnimationClip c{"Sprint",keys[8].time,keys,9};return c;
}
// Finite braking sequence: reach, absorb, gather, recover to idle.
inline AnimationKey brake_key(unsigned frame){
 constexpr float times[]={0,.12f,.26f,.42f,.62f,.82f,1};
 constexpr float left[]={.38f,.30f,.12f,-.06f,.05f,.015f,0};
 constexpr float right[]={-.24f,-.14f,.08f,.25f,.08f,-.015f,0};
 constexpr float bend[]={-.12f,-.28f,-.40f,-.27f,-.14f,-.04f,0};
 constexpr float lean[]={-.06f,.06f,.13f,.09f,.045f,.015f,0};
 constexpr float height[]={0,-.045f,-.10f,-.065f,-.035f,-.01f,0};
 if(frame>=6)return idle_key(1,0,0);
 AnimationKey k;k.time=times[frame];
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 set(Joint::HipL,0,0,left[frame]);set(Joint::HipR,0,0,right[frame]);
 set(Joint::KneeL,0,0,bend[frame]);set(Joint::KneeR,0,0,bend[frame]*.85f);
 set(Joint::AnkleL,0,0,-left[frame]-bend[frame]);set(Joint::AnkleR,0,0,-right[frame]-bend[frame]*.85f);
 set(Joint::Spine,0,0,lean[frame]);set(Joint::Chest,0,0,lean[frame]*.45f);
 set(Joint::Head,0,0,-lean[frame]*.5f);
 float arm=(1-times[frame]);
 set(Joint::ShoulderL,-.06f*arm,0,-left[frame]*.7f);set(Joint::ShoulderR,.06f*arm,0,-right[frame]*.7f);
 set(Joint::ElbowL,0,0,.025f+.55f*arm);set(Joint::ElbowR,0,0,.025f+.55f*arm);
 k.rootOffset={0,height[frame],0};return k;
}
inline const AnimationClip& brake_clip(){
 static const AnimationKey keys[]={brake_key(0),brake_key(1),brake_key(2),brake_key(3),brake_key(4),brake_key(5),brake_key(6)};
 static const AnimationClip c{"Brake",1,keys,7,false};return c;
}
// Defensive shuffle: Z is lateral, X remains forward. Mirror across Z.
inline AnimationKey strafe_key(unsigned frame,bool left){
 constexpr float lead[]={-.015f,-.12f,-.23f,-.20f,-.13f,-.075f,-.035f,-.015f};
 // Gather the support foot under the torso before the next lateral push.
 constexpr float trail[]={.015f,.045f,.095f,.15f,.19f,.13f,.055f,.015f};
 constexpr float liftLead[]={0,.12f,.22f,.10f,0,0,0,0};
 constexpr float liftTrail[]={0,0,0,0,0,.12f,.22f,.10f};
 constexpr float sway[]={0,.045f,.105f,.16f,.19f,.145f,.075f,.025f};
 unsigned i=frame%8;float sign=left?1.f:-1.f;
 AnimationKey k;k.time=float(frame)*.125f;
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 auto leg=[&](Joint hip,Joint knee,Joint ankle,float spread,float lift){
  set(hip,spread,0,.12f+lift*.35f);set(knee,0,0,-.22f-lift);set(ankle,-spread*.7f,0,.10f+lift*.65f);
 };
 if(left){leg(Joint::HipL,Joint::KneeL,Joint::AnkleL,lead[i],liftLead[i]);leg(Joint::HipR,Joint::KneeR,Joint::AnkleR,trail[i],liftTrail[i]);}
 else{leg(Joint::HipR,Joint::KneeR,Joint::AnkleR,-lead[i],liftLead[i]);leg(Joint::HipL,Joint::KneeL,Joint::AnkleL,-trail[i],liftTrail[i]);}
 float lean=sway[i]*.24f;
 set(Joint::Spine,-sign*lean,0,-.055f);set(Joint::Chest,sign*lean*.35f,0,-.025f);
 set(Joint::ShoulderL,-.12f,0,.08f);set(Joint::ShoulderR,.12f,0,.08f);
 set(Joint::ElbowL,0,0,.28f);set(Joint::ElbowR,0,0,.28f);
 k.rootOffset={0,-.055f+(i%4==2?.015f:0),sign*sway[i]};return k;
}
inline const AnimationClip& strafe_clip(bool left){
 static const AnimationKey l[]={strafe_key(0,true),strafe_key(1,true),strafe_key(2,true),strafe_key(3,true),strafe_key(4,true),strafe_key(5,true),strafe_key(6,true),strafe_key(7,true),strafe_key(8,true)};
 static const AnimationKey r[]={strafe_key(0,false),strafe_key(1,false),strafe_key(2,false),strafe_key(3,false),strafe_key(4,false),strafe_key(5,false),strafe_key(6,false),strafe_key(7,false),strafe_key(8,false)};
 static const AnimationClip a{"Strafe left",1,l,9},b{"Strafe right",1,r,9};return left?a:b;
}
inline AnimationKey backward_key(unsigned frame){
 constexpr float hip[]={-.19f,-.12f,.02f,.14f,.20f,.12f,-.04f,-.16f};
 constexpr float knee[]={-.20f,-.32f,-.26f,-.16f,-.12f,-.18f,-.28f,-.25f};
 unsigned l=frame%8,r=(l+4)%8;AnimationKey k;k.time=float(frame)*.15f;
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 set(Joint::HipL,0,0,hip[l]);set(Joint::HipR,0,0,hip[r]);
 set(Joint::KneeL,0,0,knee[l]);set(Joint::KneeR,0,0,knee[r]);
 set(Joint::AnkleL,0,0,-hip[l]-knee[l]);set(Joint::AnkleR,0,0,-hip[r]-knee[r]);
 set(Joint::Spine,0,0,.035f);set(Joint::Chest,0,.03f*hip[l]/.2f,-.015f);
 set(Joint::ShoulderL,-.07f,0,-hip[l]*.5f);set(Joint::ShoulderR,.07f,0,-hip[r]*.5f);
 set(Joint::ElbowL,0,0,.25f);set(Joint::ElbowR,0,0,.25f);
 k.rootOffset={0,-.04f+(l%4==2?.02f:0),0};return k;
}
inline const AnimationClip& backward_clip(){
 static const AnimationKey keys[]={backward_key(0),backward_key(1),backward_key(2),backward_key(3),backward_key(4),backward_key(5),backward_key(6),backward_key(7),backward_key(8)};
 static const AnimationClip c{"Backward",keys[8].time,keys,9};return c;
}
// Close-control dribble: short alternating steps, gentle inside-foot
// presentation during recovery, forward gaze and balanced arms.
inline AnimationKey dribble_key(unsigned frame){
 constexpr float hip[]={.19f,.08f,-.10f,-.17f,-.12f,.04f,.22f,.25f};
 constexpr float knee[]={-.10f,-.18f,-.12f,-.23f,-.43f,-.48f,-.27f,-.12f};
 constexpr float ankle[]={-.04f,.08f,.15f,.12f,.02f,-.08f,-.08f,-.03f};
 constexpr float touch[]={0,0,0,0,.025f,.055f,.09f,.035f};
 unsigned l=frame%8,r=(l+4)%8;AnimationKey k;k.time=float(frame)*.125f;
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 set(Joint::HipL,-touch[l]*.5f,touch[l],hip[l]);set(Joint::HipR,touch[r]*.5f,-touch[r],hip[r]);
 set(Joint::KneeL,0,0,knee[l]);set(Joint::KneeR,0,0,knee[r]);
 set(Joint::AnkleL,0,touch[l]*.6f,ankle[l]);set(Joint::AnkleR,0,-touch[r]*.6f,ankle[r]);
 set(Joint::ShoulderL,-.08f,0,-hip[l]*.55f);set(Joint::ShoulderR,.08f,0,-hip[r]*.55f);
 set(Joint::ElbowL,0,0,.32f);set(Joint::ElbowR,0,0,.32f);
 set(Joint::Spine,0,0,-.055f);set(Joint::Chest,0,(hip[r]-hip[l])*.08f,-.02f);
 set(Joint::Head,0,0,.025f);
 k.rootOffset={0,-.025f+(l%4==3?.025f:0),0};return k;
}
inline const AnimationClip& dribble_clip(){
 static const AnimationKey keys[]={dribble_key(0),dribble_key(1),dribble_key(2),dribble_key(3),dribble_key(4),dribble_key(5),dribble_key(6),dribble_key(7),dribble_key(8)};
 static const AnimationClip c{"Dribble",1,keys,9};return c;
}
// Inside-foot reception: present, cushion by withdrawing, then recover.
// Contact marker is a preview timing cue, not a physics event.
inline constexpr float reception_contact_time=.32f;
inline AnimationKey reception_key(unsigned frame,bool left){
 constexpr float times[]={0,.14f,reception_contact_time,.46f,.62f,.8f,1};
 constexpr float reach[]={0,.18f,.30f,.17f,.08f,.025f,0};
 constexpr float flex[]={0,-.18f,-.24f,-.34f,-.20f,-.08f,0};
 constexpr float turn[]={0,.13f,.25f,.22f,.12f,.04f,0};
 constexpr float shift[]={0,.035f,.065f,.075f,.045f,.015f,0};
 if(frame==0||frame==6)return idle_key(times[frame],0,0);
 AnimationKey k=idle_key(times[frame],0,0);
 float sign=left?1.f:-1.f;
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 set(left?Joint::HipL:Joint::HipR,-sign*.035f,sign*turn[frame],reach[frame]);
 set(left?Joint::KneeL:Joint::KneeR,0,0,flex[frame]);
 set(left?Joint::AnkleL:Joint::AnkleR,0,sign*turn[frame]*.35f,-reach[frame]-flex[frame]);
 set(left?Joint::HipR:Joint::HipL,sign*.025f,0,.065f);
 set(left?Joint::KneeR:Joint::KneeL,0,0,-.13f);
 set(left?Joint::AnkleR:Joint::AnkleL,0,0,.065f);
 set(Joint::Spine,sign*shift[frame]*.35f,0,-.045f);
 set(Joint::Chest,0,-sign*turn[frame]*.15f,-.02f);
 set(Joint::ShoulderL,-.12f,0,.06f);set(Joint::ShoulderR,.12f,0,.06f);
 set(Joint::ElbowL,0,0,.22f);set(Joint::ElbowR,0,0,.22f);
 k.rootOffset={0,-shift[frame]*.5f,-sign*shift[frame]};return k;
}
inline const AnimationClip& reception_clip(bool left){
 static const AnimationKey l[]={reception_key(0,true),reception_key(1,true),reception_key(2,true),reception_key(3,true),reception_key(4,true),reception_key(5,true),reception_key(6,true)};
 static const AnimationKey r[]={reception_key(0,false),reception_key(1,false),reception_key(2,false),reception_key(3,false),reception_key(4,false),reception_key(5,false),reception_key(6,false)};
 static const AnimationClip a{"Receive left",1,l,7,false},b{"Receive right",1,r,7,false};return left?a:b;
}
// Inside-foot pass and instep shot share a mirrored, finite action structure.
inline constexpr float pass_contact_time=.40f,shot_contact_time=.48f;
inline AnimationKey strike_key(unsigned frame,bool left,bool shot){
 constexpr float times[]={0,.16f,.30f,.40f,.53f,.72f,1};
 constexpr float shotTimes[]={0,.18f,.34f,.48f,.62f,.88f,1.2f};
 constexpr float passHip[]={0,-.14f,-.24f,.16f,.29f,.12f,0};
 constexpr float shotHip[]={0,-.24f,-.40f,.24f,.55f,.18f,0};
 constexpr float passKnee[]={0,-.18f,-.40f,-.07f,-.15f,-.20f,0};
 constexpr float shotKnee[]={0,-.35f,-.85f,-.10f,-.24f,-.35f,0};
 constexpr float transfer[]={0,.035f,.07f,.08f,.06f,.025f,0};
 float time=shot?shotTimes[frame]:times[frame];
 AnimationKey k=idle_key(time,0,0);
 if(frame==0||frame==6)return k;
 float sign=left?1.f:-1.f,hip=shot?shotHip[frame]:passHip[frame],knee=shot?shotKnee[frame]:passKnee[frame];
 constexpr float passTurn[]={0,.25f,.42f,.47f,.42f,.18f,0};
 float turn=shot?.035f:-passTurn[frame],amount=transfer[frame];
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 set(left?Joint::HipL:Joint::HipR,-sign*.035f,sign*turn,hip);
 set(left?Joint::KneeL:Joint::KneeR,0,0,knee);
 set(left?Joint::AnkleL:Joint::AnkleR,0,sign*(shot?turn*.3f:-.18f*passTurn[frame]/.47f),shot?-.16f:-hip-knee);
 set(left?Joint::HipR:Joint::HipL,sign*.025f,0,.07f);
 set(left?Joint::KneeR:Joint::KneeL,0,0,-.14f);
 set(left?Joint::AnkleR:Joint::AnkleL,0,0,.07f);
 set(Joint::Pelvis,0,shot?sign*hip*.20f:-sign*passTurn[frame]*.38f,0);
 set(Joint::Spine,sign*amount*.4f,0,-(shot?.10f:.045f));
 set(Joint::Chest,0,-sign*hip*.28f,-.025f);
 set(Joint::ShoulderL,-.12f,0,-sign*hip*.55f);
 set(Joint::ShoulderR,.12f,0,sign*hip*.55f);
 set(Joint::ElbowL,0,0,.28f);set(Joint::ElbowR,0,0,.28f);
 k.rootOffset={amount*.45f,-amount*.35f,-sign*amount};return k;
}
inline const AnimationClip& strike_clip(bool left,bool shot){
 static const AnimationKey pl[]={strike_key(0,true,false),strike_key(1,true,false),strike_key(2,true,false),strike_key(3,true,false),strike_key(4,true,false),strike_key(5,true,false),strike_key(6,true,false)};
 static const AnimationKey pr[]={strike_key(0,false,false),strike_key(1,false,false),strike_key(2,false,false),strike_key(3,false,false),strike_key(4,false,false),strike_key(5,false,false),strike_key(6,false,false)};
 static const AnimationKey sl[]={strike_key(0,true,true),strike_key(1,true,true),strike_key(2,true,true),strike_key(3,true,true),strike_key(4,true,true),strike_key(5,true,true),strike_key(6,true,true)};
 static const AnimationKey sr[]={strike_key(0,false,true),strike_key(1,false,true),strike_key(2,false,true),strike_key(3,false,true),strike_key(4,false,true),strike_key(5,false,true),strike_key(6,false,true)};
 static const AnimationClip a{"Pass left",1,pl,7,false},b{"Pass right",1,pr,7,false},c{"Shot left",1.2f,sl,7,false},d{"Shot right",1.2f,sr,7,false};
 return shot?(left?c:d):(left?a:b);
}
// Exaggerated power shot, separate from the ordinary shot.
inline constexpr float power_shot_contact_time=.54f;
inline AnimationKey power_shot_key(unsigned frame,bool left){
 constexpr float times[]={0,.20f,.38f,power_shot_contact_time,.70f,1.02f,1.4f};
 constexpr float hip[]={0,-.30f,-.36f,.36f,.85f,.24f,0};
 constexpr float knee[]={0,-.55f,-1.35f,-.045f,-.30f,-.48f,0};
 constexpr float shift[]={0,.05f,.10f,.12f,.09f,.035f,0};
 AnimationKey k=idle_key(times[frame],0,0);
 if(frame==0||frame==6)return k;
 float sign=left?1.f:-1.f,v=hip[frame],s=shift[frame];
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 set(left?Joint::HipL:Joint::HipR,-sign*.055f,sign*.045f,v);
 set(left?Joint::KneeL:Joint::KneeR,0,0,knee[frame]);
 set(left?Joint::AnkleL:Joint::AnkleR,0,0,-.28f);
 set(left?Joint::HipR:Joint::HipL,sign*.04f,0,.10f);
 set(left?Joint::KneeR:Joint::KneeL,0,0,-.20f);
 set(left?Joint::AnkleR:Joint::AnkleL,0,0,.10f);
 set(Joint::Pelvis,0,sign*v*.48f,frame==2?.10f:-.04f);
 set(Joint::Spine,sign*s*.5f,0,frame==2?.08f:-.18f);
 set(Joint::Chest,0,-sign*v*.38f,-.045f);
 set(Joint::ShoulderL,-.24f,0,-sign*v*.80f);
 set(Joint::ShoulderR,.24f,0,sign*v*.80f);
 set(Joint::ElbowL,0,0,.42f);set(Joint::ElbowR,0,0,.42f);
 k.rootOffset={s*.85f,-s*.40f,-sign*s};return k;
}
inline const AnimationClip& power_shot_clip(bool left){
 static const AnimationKey l[]={power_shot_key(0,true),power_shot_key(1,true),power_shot_key(2,true),power_shot_key(3,true),power_shot_key(4,true),power_shot_key(5,true),power_shot_key(6,true)};
 static const AnimationKey r[]={power_shot_key(0,false),power_shot_key(1,false),power_shot_key(2,false),power_shot_key(3,false),power_shot_key(4,false),power_shot_key(5,false),power_shot_key(6,false)};
 static const AnimationClip a{"Power shot left",1.4f,l,7,false},b{"Power shot right",1.4f,r,7,false};return left?a:b;
}
inline constexpr float standing_tackle_contact_time=.30f, sliding_tackle_contact_time=.55f;
inline AnimationKey tackle_key(unsigned frame,bool left,bool slide){
 constexpr float standTimes[]={0,.12f,.22f,.30f,.43f,.65f,.9f};
 constexpr float slideTimes[]={0,.18f,.36f,.55f,.78f,1.15f,1.6f};
 constexpr float standHip[]={0,.10f,.24f,.46f,.30f,.12f,0};
 constexpr float slideHip[]={0,.18f,.60f,1.25f,1.10f,.45f,0};
 constexpr float standKnee[]={0,-.22f,-.30f,-.04f,-.16f,-.20f,0};
 constexpr float slideKnee[]={0,-.40f,-.60f,-.06f,-.10f,-.65f,0};
 constexpr float drop[]={0,.10f,.36f,.67f,.64f,.29f,0};
 constexpr float shift[]={0,.03f,.07f,.10f,.08f,.04f,0};
 AnimationKey k=idle_key(slide?slideTimes[frame]:standTimes[frame],0,0);
 if(frame==0||frame==6)return k;
 float sign=left?1.f:-1.f,hip=slide?slideHip[frame]:standHip[frame],knee=slide?slideKnee[frame]:standKnee[frame],s=shift[frame];
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 set(left?Joint::HipL:Joint::HipR,-sign*.045f,0,hip);
 set(left?Joint::KneeL:Joint::KneeR,0,0,knee);
 set(left?Joint::AnkleL:Joint::AnkleR,0,0,slide?-.27f:-.16f);
 set(left?Joint::HipR:Joint::HipL,sign*.12f,0,slide?.65f:.12f);
 set(left?Joint::KneeR:Joint::KneeL,0,0,slide?-1.25f:-.24f);
 set(left?Joint::AnkleR:Joint::AnkleL,0,0,slide?.18f:.12f);
 set(Joint::Pelvis,slide?sign*.12f:0,0,slide?.12f:0);
 set(Joint::Spine,sign*.08f,0,slide?.20f:-.09f);
 set(Joint::Chest,0,-sign*.10f,slide?.12f:-.04f);
 set(Joint::ShoulderL,-.28f,0,-sign*.25f);set(Joint::ShoulderR,.28f,0,sign*.25f);
 set(Joint::ElbowL,0,0,.38f);set(Joint::ElbowR,0,0,.38f);
 k.rootOffset={slide?s*2.5f:s*.5f,slide?-drop[frame]:-s*.45f,-sign*s};return k;
}
inline const AnimationClip& tackle_clip(bool left,bool slide){
 static const AnimationKey l[]={tackle_key(0,true,false),tackle_key(1,true,false),tackle_key(2,true,false),tackle_key(3,true,false),tackle_key(4,true,false),tackle_key(5,true,false),tackle_key(6,true,false)};
 static const AnimationKey r[]={tackle_key(0,false,false),tackle_key(1,false,false),tackle_key(2,false,false),tackle_key(3,false,false),tackle_key(4,false,false),tackle_key(5,false,false),tackle_key(6,false,false)};
 static const AnimationKey sl[]={tackle_key(0,true,true),tackle_key(1,true,true),tackle_key(2,true,true),tackle_key(3,true,true),tackle_key(4,true,true),tackle_key(5,true,true),tackle_key(6,true,true)};
 static const AnimationKey sr[]={tackle_key(0,false,true),tackle_key(1,false,true),tackle_key(2,false,true),tackle_key(3,false,true),tackle_key(4,false,true),tackle_key(5,false,true),tackle_key(6,false,true)};
 static const AnimationClip a{"Standing tackle left",.9f,l,7,false},b{"Standing tackle right",.9f,r,7,false},c{"Sliding tackle left",1.6f,sl,7,false},d{"Sliding tackle right",1.6f,sr,7,false};
 return slide?(left?c:d):(left?a:b);
}
// Independent keeper choreography, 13 poses per move. Values are
// local half-angle tangents, with +X forward and +Z left.
enum class KeeperMove { Ready, Shuffle, Low, High, Dive };
inline AnimationKey keeper_key(unsigned f,KeeperMove move,bool left){
 constexpr float sway[]={0,.35f,.8f,1,.7f,.25f,0,-.35f,-.8f,-1,-.7f,-.25f,0};
 constexpr float pulse[]={0,.15f,.45f,.8f,1,.85f,.65f,.4f,.2f,.1f,.04f,.01f,0};
 float duration=move==KeeperMove::Ready?2:move==KeeperMove::Shuffle?1:move==KeeperMove::Dive?1.6f:1.2f;
 float sign=left?1.f:-1.f;
 AnimationKey k=idle_key(float(f)/12*duration,0,0);
 float hl=.17f,hr=.17f,kl=-.34f,kr=-.34f,al=.17f,ar=.17f;
 float spreadL=.11f,spreadR=.11f,armL=.32f,armR=.32f,el=.58f,er=.58f;
 float hipRoll=0,hipYaw=0,spine=-.13f,chest=-.035f,roll=0,head=0;
 float x=0,y=-.065f,z=0;
 if(move==KeeperMove::Ready){
  float s=sway[f];z=.027f*s;y-=.012f*pulse[f];hl+=.025f*s;hr-=.025f*s;
  kl-=.05f*s;kr+=.05f*s;armL+=.045f*s;armR-=.045f*s;
  el+=.06f*s;er-=.06f*s;hipRoll=-.025f*s;roll=.035f*s;head=-.035f*s;
 }else if(move==KeeperMove::Shuffle){
  constexpr float travel[]={0,.025f,.065f,.12f,.16f,.19f,.20f,.17f,.12f,.065f,.025f,.01f,0};
  constexpr float lead[]={0,.08f,.22f,.34f,.28f,.14f,.04f,0,.02f,.06f,.04f,.01f,0};
  constexpr float trail[]={0,0,.02f,.04f,.10f,.24f,.32f,.25f,.12f,.04f,.01f,0,0};
  float l=left?lead[f]:trail[f],r=left?trail[f]:lead[f];
  z=sign*travel[f];y+=.025f*(l+r)-.015f*pulse[f];
  spreadL+=l;spreadR+=r;kl-=l*.9f;kr-=r*.9f;hl+=l*.25f;hr+=r*.25f;
  al+=l*.15f;ar+=r*.15f;hipRoll=-sign*.06f*pulse[f];roll=-hipRoll*.7f;
  armL+=r*.5f;armR+=l*.5f;el-=l*.4f;er-=r*.4f;
 }else if(move==KeeperMove::Low){
  constexpr float bend[]={0,.08f,.24f,.48f,.66f,.72f,.70f,.62f,.46f,.27f,.12f,.04f,0};
  constexpr float hands[]={0,.05f,.18f,.38f,.60f,.75f,.70f,.48f,.25f,.10f,.03f,.01f,0};
  float b=bend[f],h=hands[f];hl+=b*.65f;hr+=b*.55f;kl-=b*1.8f;kr-=b*1.65f;
  al+=b*.45f;ar+=b*.40f;y-=b*.46f;x+=b*.16f;z=.025f*b;
  spine-=b*.30f;chest-=b*.12f;head=b*.18f;armL-=h*.35f;armR-=h*.30f;
  el-=h*.65f;er-=h*.60f;spreadL+=b*.12f;spreadR+=b*.08f;
 }else if(move==KeeperMove::High){
  constexpr float lift[]={0,-.07f,-.11f,-.03f,.15f,.30f,.34f,.27f,.10f,-.08f,-.05f,-.02f,0};
  constexpr float reach[]={0,.02f,.12f,.45f,1.15f,2.1f,2.5f,1.9f,1.1f,.45f,.12f,.03f,0};
  constexpr float load[]={0,.18f,.32f,.12f,-.12f,-.15f,-.10f,.02f,.14f,.35f,.22f,.08f,0};
  float b=load[f],r=reach[f];y+=lift[f];hl+=b*.65f;hr+=b*.55f;kl-=b*1.6f;kr-=b*1.4f;
  al+=b*.55f;ar+=b*.5f;armL+=r;armR+=r*.94f;el-=r*.19f;er-=r*.18f;
  spine+=r*.045f;head=r*.055f;spreadL-=r*.025f;spreadR-=r*.025f;
 }else{
  constexpr float travel[]={0,.015f,.07f,.20f,.42f,.65f,.78f,.82f,.70f,.48f,.24f,.07f,0};
  constexpr float height[]={0,-.07f,-.12f,.02f,.16f,.04f,-.30f,-.43f,-.42f,-.30f,-.16f,-.04f,0};
  constexpr float tilt[]={0,.04f,.12f,.30f,.58f,.85f,1.05f,1.12f,.90f,.60f,.28f,.08f,0};
  constexpr float reach[]={0,.05f,.15f,.55f,1.15f,1.7f,1.9f,1.55f,.95f,.48f,.15f,.03f,0};
  constexpr float tuck[]={0,.16f,.32f,.10f,-.10f,.04f,.18f,.40f,.55f,.42f,.20f,.06f,0};
  float b=tuck[f],r=reach[f];z=sign*travel[f];y+=height[f];hipRoll=-sign*tilt[f];roll=-sign*tilt[f]*.12f;
  hl+=b*(left?.35f:.85f);hr+=b*(left?.85f:.35f);kl-=b*(left?.65f:1.7f);kr-=b*(left?1.7f:.65f);
  spreadL+=left?r*.18f:r*.04f;spreadR+=left?r*.04f:r*.18f;
  armL+=r*(left?1:.72f);armR+=r*(left?.72f:1);el-=r*(left?.24f:.12f);er-=r*(left?.12f:.24f);
  hipYaw=-sign*.08f*pulse[f];head=sign*.08f*pulse[f];spine+=.08f*pulse[f];
 }
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 set(Joint::Pelvis,hipRoll,hipYaw,0);
 set(Joint::HipL,-spreadL*.65f,0,hl);set(Joint::HipR,spreadR*.65f,0,hr);
 set(Joint::KneeL,0,0,kl);set(Joint::KneeR,0,0,kr);
 set(Joint::AnkleL,0,0,al);set(Joint::AnkleR,0,0,ar);
 set(Joint::ShoulderL,-spreadL,0,armL);set(Joint::ShoulderR,spreadR,0,armR);
 set(Joint::ElbowL,0,0,el);set(Joint::ElbowR,0,0,er);
 set(Joint::WristL,0,.08f*pulse[f],-.08f*pulse[f]);set(Joint::WristR,0,-.08f*pulse[f],-.08f*pulse[f]);
 set(Joint::Spine,roll,0,spine);set(Joint::Chest,roll*.4f,0,chest);
 set(Joint::Head,-roll*.7f,0,head);
 k.rootOffset={x,y,z};return k;
}
template<KeeperMove M,bool L> inline const AnimationClip& keeper_variant(){
 static const AnimationKey keys[]={keeper_key(0,M,L),keeper_key(1,M,L),keeper_key(2,M,L),keeper_key(3,M,L),keeper_key(4,M,L),keeper_key(5,M,L),keeper_key(6,M,L),keeper_key(7,M,L),keeper_key(8,M,L),keeper_key(9,M,L),keeper_key(10,M,L),keeper_key(11,M,L),keeper_key(12,M,L)};
 static const AnimationClip c{M==KeeperMove::Ready?"Keeper ready":M==KeeperMove::Shuffle?(L?"Keeper shuffle left":"Keeper shuffle right"):M==KeeperMove::Low?"Keeper low catch":M==KeeperMove::High?"Keeper high catch":L?"Keeper dive left":"Keeper dive right",keys[12].time,keys,13,M==KeeperMove::Ready||M==KeeperMove::Shuffle};return c;
}
// Layered upper-body orientation relative to the actor's forward (+X).
// Input is a horizontal direction in model coordinates, not a world angle.
inline void orient_body(RigPose& p,V3 direction,float weight=1){
 float length=direction.x*direction.x+direction.z*direction.z;
 if(!(length>1e-8f))return;
 float x=direction.x/root(length),z=direction.z/root(length);
 // Saturate behind the actor; turning the actor itself belongs to locomotion.
 float yaw=x>0?clamp(-z/(1+x),-.65f,.65f):(z>0?-.65f:z<0?.65f:0);
 weight=clamp(weight,0,1);
 const Joint joints[]={Joint::Pelvis,Joint::Spine,Joint::Chest,Joint::Neck,Joint::Head};
 const float shares[]={.15f,.20f,.25f,.20f,.20f};
 for(unsigned i=0;i<5;++i){
  unsigned j=unsigned(joints[i]);
  p.rotations[j]=constrain_rotation(j,compose(normalized({0,yaw*shares[i]*weight,0,1}),p.rotations[j]));
 }
 p.evaluate();
}
enum class DuelMove { Shield, Shoulder, Absorb, Orient };
inline AnimationKey duel_key(unsigned frame,DuelMove move,bool left){
 constexpr float phases[]={0,.16f,.32f,.5f,.68f,.84f,1};
 constexpr float envelope[]={0,.35f,.8f,1,.65f,.25f,0};
 float duration=move==DuelMove::Shield?1.2f:move==DuelMove::Absorb?.8f:1.f;
 float e=envelope[frame],sign=left?1.f:-1.f;
 AnimationKey k=idle_key(phases[frame]*duration,0,0);
 if(move==DuelMove::Orient){
  RigPose pose;for(unsigned j=0;j<joint_count;++j)pose.rotations[j]=k.rotations[j];
  pose.rootOffset=k.rootOffset;pose.evaluate();orient_body(pose,{.35f,0,sign},e);
  for(unsigned j=0;j<joint_count;++j)k.rotations[j]=pose.rotations[j];return k;
 }
 if(frame==0||frame==6)return k;
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 float crouch=.12f*e,lean=(move==DuelMove::Absorb?sign:-sign)*.15f*e;
 set(Joint::HipL,-.09f*e,0,crouch);set(Joint::HipR,.09f*e,0,crouch);
 set(Joint::KneeL,0,0,-2*crouch);set(Joint::KneeR,0,0,-2*crouch);
 set(Joint::AnkleL,0,0,crouch);set(Joint::AnkleR,0,0,crouch);
 set(Joint::Pelvis,lean*.5f,move==DuelMove::Shield?sign*.22f*e:0,0);
 set(Joint::Spine,lean,0,-.06f*e);set(Joint::Chest,lean*.5f,-sign*.12f*e,0);
 set(Joint::ShoulderL,-.20f*e,0,.18f*e);set(Joint::ShoulderR,.20f*e,0,.18f*e);
 set(Joint::ElbowL,0,0,.35f*e);set(Joint::ElbowR,0,0,.35f*e);
 k.rootOffset={0,-.045f*e,sign*(move==DuelMove::Absorb?-.12f:.08f)*e};return k;
}
template<DuelMove M,bool L> inline const AnimationClip& duel_variant(){
 static const AnimationKey keys[]={duel_key(0,M,L),duel_key(1,M,L),duel_key(2,M,L),duel_key(3,M,L),duel_key(4,M,L),duel_key(5,M,L),duel_key(6,M,L)};
 static const AnimationClip c{M==DuelMove::Shield?(L?"Shield left":"Shield right"):M==DuelMove::Shoulder?(L?"Shoulder duel left":"Shoulder duel right"):M==DuelMove::Absorb?(L?"Absorb left":"Absorb right"):(L?"Orient left":"Orient right"),keys[6].time,keys,7,M==DuelMove::Shield};return c;
}
// Finite reactions, mirrored in model space. Recovery is authored, not ragdoll.
enum class ReactionMove { Stagger, Stumble, Fall };
inline AnimationKey reaction_key(unsigned f,ReactionMove move,bool left){
 constexpr float phase[]={0,.08f,.18f,.30f,.44f,.58f,.72f,.86f,1};
 constexpr float impact[]={0,.65f,1,.85f,.50f,.28f,.12f,.03f,0};
 constexpr float fallDrop[]={0,.04f,.18f,.42f,.68f,.65f,.38f,.12f,0};
 constexpr float fallRoll[]={0,.12f,.35f,.72f,1.1f,1.05f,.65f,.18f,0};
 constexpr float step[]={0,.08f,.34f,.55f,.24f,-.12f,-.06f,.03f,0};
 constexpr float recover[]={0,.10f,.28f,.55f,.70f,.48f,.30f,.12f,0};
 float duration=move==ReactionMove::Stagger?.8f:move==ReactionMove::Stumble?1.2f:2.f;
 AnimationKey k=idle_key(phase[f]*duration,0,0);
 if(f==0||f==8)return k;
 float sign=left?1.f:-1.f,e=impact[f],b=recover[f],s=step[f];
 bool fall=move==ReactionMove::Fall,trip=move==ReactionMove::Stumble;
 auto set=[&](Joint j,float x,float y,float z){k.rotations[unsigned(j)]=normalized({x,y,z,1});};
 float lean=fall?-sign*fallRoll[f]:-sign*.22f*e;
 set(Joint::Pelvis,lean,sign*.10f*e,trip?-.22f*e:0);
 set(Joint::Spine,fall?-.08f*sign*e:-lean*.35f,0,trip?-.30f*e:-.08f*b);
 set(Joint::Chest,sign*.07f*e,-sign*.12f*e,trip?-.12f*e:0);
 set(Joint::Head,sign*.10f*e,0,.08f*e);
 set(left?Joint::HipL:Joint::HipR,-sign*.12f*e,0,trip?s:fall?.35f*b:.16f*b);
 set(left?Joint::HipR:Joint::HipL,sign*.08f*b,0,trip?-s*.45f:.28f*b);
 set(left?Joint::KneeL:Joint::KneeR,0,0,-(trip?.65f: .40f)*b);
 set(left?Joint::KneeR:Joint::KneeL,0,0,-(fall?1.4f:.55f)*b);
 set(left?Joint::AnkleL:Joint::AnkleR,0,0,.18f*b);
 set(left?Joint::AnkleR:Joint::AnkleL,0,0,.22f*b);
 set(left?Joint::ShoulderL:Joint::ShoulderR,-sign*.45f*e,0,(trip?.95f:.55f)*e);
 set(left?Joint::ShoulderR:Joint::ShoulderL,sign*.22f*b,0,(fall?.65f:.25f)*b);
 set(left?Joint::ElbowL:Joint::ElbowR,0,0,.18f*e);
 set(left?Joint::ElbowR:Joint::ElbowL,0,0,.65f*b);
 k.rootOffset={trip?.23f*b:0,fall?-fallDrop[f]:-.09f*b,sign*(fall?.38f*b:trip?.06f*e:.14f*e)};
 return k;
}
template<ReactionMove M,bool L> inline const AnimationClip& reaction_variant(){
 static const AnimationKey keys[]={reaction_key(0,M,L),reaction_key(1,M,L),reaction_key(2,M,L),reaction_key(3,M,L),reaction_key(4,M,L),reaction_key(5,M,L),reaction_key(6,M,L),reaction_key(7,M,L),reaction_key(8,M,L)};
 static const AnimationClip c{M==ReactionMove::Stagger?(L?"Stagger left":"Stagger right"):M==ReactionMove::Stumble?(L?"Stumble left":"Stumble right"):(L?"Fall left":"Fall right"),keys[8].time,keys,9,false};return c;
}
inline RigPose animation_lab_pose(float seconds){return sample_clip(diagnostic_clip(),seconds);}
}
