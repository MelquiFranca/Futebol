#pragma once
#include "renderer/characters/silhouette.hpp"
#include "renderer/characters/skinning.hpp"
#include "renderer/characters/animation_player.hpp"
#include "renderer/characters/match_lod.hpp"
namespace futebol::render {
using CharacterMesh=MeshBuffer<32768>;
inline void build_character_model(CharacterMesh& m,characters::HairStyle hair=characters::HairStyle::Classic,characters::Identity id={},characters::CharacterLOD lod=characters::CharacterLOD::Full){unsigned playerStart=m.count;characters::build_silhouette(m,id,lod);unsigned start=m.count;characters::build_hair(m,lod==characters::CharacterLOD::Far?characters::HairStyle::Buzz:hair,characters::hair_colors[id.hair<5?id.hair:0]);characters::tag_material(m,start,characters::CharacterMaterial::Hair);
 constexpr float heights[]={1.f,1.70f/1.80f,1.90f/1.80f};float scale=heights[id.height<3?id.height:0];
 for(unsigned i=playerStart;i<m.count;++i){auto& v=m.data[i];float weight=clamp((1.52f-v.y)/.14f,0,1);float width=id.body==1?.92f:id.body==2?1.08f:1.f;float depth=id.body==1?.94f:id.body==2?1.06f:1.f;v.z*=1+(width-1)*weight;v.x*=1+(depth-1)*weight;v.y*=scale;}
}
inline void build_character_lab(CharacterMesh& m,characters::HairStyle hair=characters::HairStyle::Classic,characters::Identity id={}){m.clear();characters::IndexedMesh<256,768> platform;characters::pedestal(platform);platform.append(m,{.42f,.45f,.49f});for(unsigned i=0;i<m.count;++i)m.data[i].material=20.f;build_character_model(m,hair,id);}
// Match animation is driven by simulation stride and kick clock, not render dt.
inline const characters::AnimationClip* match_ball_clip(Pose m){
 using namespace characters;
 switch(m.ballMotion){
 case BallMotion::Pass:return &strike_clip(m.ballLeft,false);
 case BallMotion::Shot:return &strike_clip(m.ballLeft,true);
 case BallMotion::PowerShot:case BallMotion::Lob:return &power_shot_clip(m.ballLeft);
 case BallMotion::Receive:return &reception_clip(m.ballLeft);
 case BallMotion::StandingTackle:return &tackle_clip(m.ballLeft,false);
 case BallMotion::SlidingTackle:return &tackle_clip(m.ballLeft,true);
 case BallMotion::KeeperLow:return &lab_clip(26);
 case BallMotion::KeeperHigh:return &lab_clip(27);
 case BallMotion::KeeperDive:return &lab_clip(m.ballLeft?28:29);
 case BallMotion::Shield:return &lab_clip(m.ballLeft?30:31);
 case BallMotion::Shoulder:return &lab_clip(m.ballLeft?32:33);
 case BallMotion::Absorb:return &lab_clip(m.ballLeft?34:35);
 case BallMotion::Stagger:return &lab_clip(m.ballLeft?38:39);
 case BallMotion::Stumble:return &lab_clip(m.ballLeft?40:41);
 case BallMotion::Fall:return &lab_clip(m.ballLeft?42:43);
 default:return nullptr;
 }
}
inline bool match_body_action(BallMotion m){return m==BallMotion::Shoulder||m==BallMotion::Absorb||m==BallMotion::Stagger||m==BallMotion::Stumble||m==BallMotion::Fall;}
inline float match_ball_time(Pose m,const characters::AnimationClip& c){
 using namespace characters;
 if(m.ballMotion==BallMotion::Shield){float phase=m.ballElapsed/c.duration;return (phase-float(int(phase)))*c.duration;}
 // Both participants use the same elapsed collision clock and authored seconds.
 if(match_body_action(m.ballMotion))return clamp(m.ballElapsed,0,c.duration);
 float contact=keeper_catch(c)?c.duration*.5f:m.ballMotion==BallMotion::StandingTackle?standing_tackle_contact_time:m.ballMotion==BallMotion::SlidingTackle?sliding_tackle_contact_time:m.ballMotion==BallMotion::Pass?pass_contact_time:m.ballMotion==BallMotion::Receive?reception_contact_time:m.ballMotion==BallMotion::Shot?shot_contact_time:power_shot_contact_time;
 return clamp(contact+m.ballElapsed,0,c.duration);
}
inline const characters::AnimationClip& match_locomotion(Pose motion,bool keeper){
 using namespace characters;
 if(motion.speed<=.15f)return keeper?lab_clip(23):idle_clip();
 float lateral=motion.lateralSpeed<0?-motion.lateralSpeed:motion.lateralSpeed;
 float forward=motion.forwardSpeed<0?-motion.forwardSpeed:motion.forwardSpeed;
 if(lateral>.2f&&lateral>forward)return keeper?lab_clip(motion.lateralSpeed>0?24:25):strafe_clip(motion.lateralSpeed>0);
 if(motion.forwardSpeed<-.2f)return backward_clip();
 return motion.speed<2.5f?walk_clip():motion.speed<5.f?run_clip():sprint_clip();
}
struct MatchPoseCache {const characters::AnimationClip* clip=nullptr;float time=-1;characters::RigPose pose{};unsigned evaluations=0;};
inline characters::RigPose match_sample(const characters::AnimationClip& clip,float time,characters::AnimationLOD lod,MatchPoseCache* cache=nullptr){using namespace characters;float at=animation_sample_time(time,clip.duration,lod);if(!cache||lod==AnimationLOD::Full)return sample_clip(clip,at);if(cache->clip!=&clip||cache->time!=at){cache->clip=&clip;cache->time=at;cache->pose=sample_clip(clip,at);++cache->evaluations;}return cache->pose;}
inline characters::RigPose match_pose(Pose motion,bool keeper,float depth,bool priority,MatchPoseCache* cache=nullptr,characters::BindShape shape={}){
 using namespace characters;
 const AnimationClip* clip=&match_locomotion(motion,keeper);
 float phase=motion.phase;
 
 float at=clamp(phase,0,1)*clip->duration;
 if(auto action=match_ball_clip(motion)){clip=action;at=match_ball_time(motion,*clip);}else if(motion.strike>0){clip=&strike_clip(false,true);at=shot_contact_time+motion.strike*(clip->duration-shot_contact_time);}
 auto lod=animation_lod(depth,priority);
 auto pose=match_sample(*clip,at,lod,cache);
 pose.bind=shape;pose.evaluate();
 if(keeper&&keeper_catch(*clip)&&lod==AnimationLOD::Full){auto b=keeper_ball_target(*clip,at);float weight=0;if(motion.hasBallTarget){auto delta=motion.ballTarget-pose.position(unsigned(Joint::Chest));float reach=1-clamp((dot(delta,delta)-.64f)/.80f,0,1);weight=reach*(1-clamp((motion.ballElapsed-.18f)/.42f,0,1));}b=b*(1-weight)+motion.ballTarget*weight;for(unsigned side=0;side<2;++side){bool left=side==0;reach_keeper_hand(pose,left,b+V3{-.035f,0,left?.095f:-.095f},1);}}
 // Root motion is visual only; horizontal placement belongs to simulation.
 pose.rootOffset.x=0;pose.rootOffset.z=0;pose.evaluate();
 return pose;
}
// Persistent per-actor visual state. World anchors never modify simulation.
struct MatchMotionState {
 const characters::AnimationClip* clip=nullptr;
 characters::RigPose previous{},source{};
 struct StepFoot {
  V3 anchor{};
  bool ready=false, planted=false;
 } feet[2];
 Vec2 facing{1,0};
 float gaitPhase=0, strideLength=.86f, stance=.55f, pivotTime=0;
 bool inAction=false, recoveringAction=false;
 float clock=-1,fade=0,x=0,z=0,speed=0,brake=-1,actionStart=0;
 Pose action{};
 MatchPoseCache cache{};
};
inline characters::RigPose match_motion(MatchMotionState& state,Pose motion,bool keeper,float depth,bool priority,float x,float z,Vec2 facing,characters::BindShape shape={}){
 using namespace characters;
 const AnimationClip* clip=&match_locomotion(motion,keeper);
 
 if(auto action=match_ball_clip(motion))clip=action;else if(motion.strike>0)clip=&strike_clip(false,true);
 float dt=motion.clock-state.clock,dx=x-state.x,dz=z-state.z;
 bool reset=!state.clip||dt<0||dt>.25f||dx*dx+dz*dz>2.25f;
 if(reset){state=MatchMotionState{};state.clip=clip;dt=0;}
 if(!reset&&dt>0){if(!keeper&&motion.ballMotion==BallMotion::None&&motion.strike<=0&&state.speed>2.5f&&motion.speed<state.speed-.12f&&state.brake<0)state.brake=0;else if(state.brake>=0)state.brake+=dt;if(state.brake>=brake_clip().duration||motion.speed>state.speed+.12f||motion.ballMotion!=BallMotion::None||motion.strike>0)state.brake=-1;}
 if(dt>0){
  const float desired=(.79f+.23f*motion.speed)*shape.scale;
  const float run=clamp((motion.speed-2.2f)/4.2f,0,1);
  state.stance+=(.55f-.16f*run-state.stance)*clamp(dt*8,0,1);
  state.strideLength+=(desired-state.strideLength)*clamp(dt*7,0,1);
  const float distance=root(dx*dx+dz*dz);
  const float headingChange=float(magnitude(facing-state.facing));
  const float pivot=headingChange*.15f;
  state.pivotTime=headingChange>dt*2.6f?.16f:clamp(state.pivotTime-dt,0,.16f);
  state.gaitPhase+=(distance+pivot)/state.strideLength;
  state.gaitPhase-=int(state.gaitPhase);
 }
 motion.phase=state.gaitPhase;
 if(auto action=match_ball_clip(motion)){if(motion.ballMotion!=BallMotion::Shield){state.action=motion;state.actionStart=motion.clock-motion.ballElapsed;}}else if(state.action.ballMotion!=BallMotion::None){auto saved=match_ball_clip(state.action);float elapsed=motion.clock-state.actionStart;state.action.ballElapsed=elapsed;if(saved&&match_ball_time(state.action,*saved)<saved->duration&&motion.strike<=0){motion.ballMotion=state.action.ballMotion;motion.ballLeft=state.action.ballLeft;motion.ballElapsed=elapsed;clip=saved;}else state.action=Pose{};}
 if(state.brake>=0&&motion.ballMotion==BallMotion::None)clip=&brake_clip();
 if(state.clip!=clip){state.recoveringAction=state.inAction;state.source=state.previous;state.fade=match_ball_clip(motion)&&motion.ballMotion!=BallMotion::Shield&&motion.ballMotion!=BallMotion::Shoulder&&motion.ballMotion!=BallMotion::Absorb&&motion.ballMotion!=BallMotion::Stagger&&motion.ballMotion!=BallMotion::Stumble&&motion.ballMotion!=BallMotion::Fall?0:.18f;state.clip=clip;if(motion.ballMotion!=BallMotion::None||motion.strike>0)for(auto& f:state.feet)f={};}
 auto target=match_pose(motion,keeper,depth,priority||state.fade>0,&state.cache,shape);
 if(clip==&brake_clip()){target=sample_clip(*clip,state.brake);target.rootOffset.x=0;target.rootOffset.z=0;target.evaluate();}
 else if(motion.speed<=.15f&&motion.strike<=0&&motion.ballMotion==BallMotion::None){
  float phase=motion.clock/clip->duration;phase-=float(int(phase));
  target=match_sample(*clip,phase*clip->duration,animation_lod(depth,priority||state.fade>0),&state.cache);
  target.rootOffset.x=0;target.rootOffset.z=0;target.evaluate();
 }
 if(state.fade>0){state.fade=clamp(state.fade-dt,0,.18f);float w=1-state.fade/.18f;target=blend_poses(state.source,target,w*w*(3-2*w));}
 target.bind=shape;target.rootOffset.y*=shape.scale;target.evaluate();
 if(motion.ballMotion==BallMotion::HeaderPass||motion.ballMotion==BallMotion::HeaderShot){
  float u=motion.ballElapsed*6;
  float airborne=clamp(1-u*u,0,1),land=clamp(1-(u-1.25f)*(u-1.25f)*10,0,1);
  float effort=motion.ballMotion==BallMotion::HeaderShot?1:.65f;
  target.rootOffset.y+=motion.jump*airborne-.032f*land;
  target.rotations[2]={0,0,-.16f*effort*airborne*(1+u),1};
  target.rotations[4]={0,0,-.09f*effort*airborne,1};
  for(unsigned side=0;side<2;side++){
   target.rotations[5+3*side]={0,0,.39f*airborne,1};
   target.rotations[11+3*side]={0,0,.14f*land,1};
   target.rotations[12+3*side]={0,0,-.30f*land-.22f*airborne,1};
  }
  target.evaluate();
 }
 if(motion.hasKickContact){
  const V3 d=motion.contactWorld-V3{x,0,z};
  motion.ballTarget={d.x*float(facing.x)+d.z*float(facing.z),d.y,
                     -d.x*float(facing.z)+d.z*float(facing.x)};
  motion.hasBallTarget=true;
 }
 const bool reception=motion.ballMotion==BallMotion::Receive||
                      motion.ballMotion==BallMotion::StandingTackle||
                      motion.ballMotion==BallMotion::SlidingTackle;
 if(reception&&motion.hasBallTarget&&motion.ballElapsed>=0&&motion.ballElapsed<.12f&&
    animation_lod(depth,priority)==AnimationLOD::Full){
  const auto leg=leg_chain(motion.ballLeft);
  const V3 boot=transform_point(target.global[leg.ankle],V3{.20f,-.035f,0}*shape.scale);
  const V3 delta=motion.ballTarget-boot;
  auto candidate=target;
  if(dot(delta,delta)<.16f&&solve_foot(candidate,motion.ballLeft,
       target.position(leg.ankle)+delta,1-motion.ballElapsed/.12f,false)&&
     foot_clearance(candidate,motion.ballLeft)>=-.025f)target=candidate;
 }
 const bool strike=motion.ballMotion==BallMotion::Pass||motion.ballMotion==BallMotion::Shot||
                   motion.ballMotion==BallMotion::PowerShot||motion.ballMotion==BallMotion::Lob;
 if(strike&&motion.hasBallTarget&&motion.ballElapsed>=-.075f&&motion.ballElapsed<.10f){
  const bool left=motion.ballLeft;
  const auto leg=leg_chain(left);
  const float weight=1-clamp((motion.ballElapsed<0?-motion.ballElapsed:motion.ballElapsed)/
                             (motion.ballElapsed<0?.075f:.10f),0,1);
  const V3 forward=unit(V3{motion.ballTarget.x,0,motion.ballTarget.z});
  const V3 touch=motion.ballTarget-forward*float(pitch::ballRadius);
  // Fit the front of the boot to the ball surface and retain the authored
  // kicking knee and follow-through as the contact weight fades.
  const V3 tip=V3{.21f,-.055f,0}*shape.scale;
  auto fitted=target;
  fitted.rootOffset.y-=.022f*weight;
  fitted.evaluate();
  for(int iteration=0;iteration<3;++iteration){
   const V3 boot=transform_point(fitted.global[leg.ankle],tip);
   solve_foot(fitted,left,fitted.position(leg.ankle)+touch-boot,1,true,true);
  }
  if(leg_error(transform_point(fitted.global[leg.ankle],tip),touch)<
     leg_error(transform_point(target.global[leg.ankle],tip),touch)){
   target=blend_poses(target,fitted,weight);
   target.bind=shape;target.evaluate();
  }
 }
 const bool locomoting=motion.ballMotion==BallMotion::None&&motion.strike<=0;
 state.inAction=!locomoting;
 if(locomoting){
  const float speed=motion.speed;
  const float stance=state.stance;
  const float scale=shape.scale;
  const float ankleHeight=.09f*scale;
  const float moving=clamp(speed/.65f,0,1);
  const float fx=float(facing.x),fz=float(facing.z);
  const Vec2 direction=unit(Vec2{motion.forwardSpeed,motion.lateralSpeed});
  // Give the knees room to bend while the player moves over a planted foot.
  const float run=clamp((speed-2.f)/5.f,0,1);
  const float bob=wave(state.gaitPhase*2+.25f)*.018f*run;
  target.rootOffset.y=(-.024f-.039f*moving+bob)*scale;
  for(unsigned j=11;j<=16;++j)target.rotations[j]={};
  target.rotations[23]=target.rotations[24]={};
  target.rotations[0]=nlerp({},target.rotations[0],.25f);
  target.evaluate();
  const bool recovering=state.recoveringAction&&state.fade>0;
  for(unsigned i=0;i<2;++i){
   const bool left=i==0;
   float u=state.gaitPhase+.5f*i;
   if(u>=1)u-=1;
   const float swing=clamp((u-stance)/(1-stance),0,1);
   const float ease=swing*swing*(3-2*swing);
   const bool planted=u<stance||speed<.12f;
   auto& foot=state.feet[i];
   const V3 rest=shape.joint(leg_chain(left).ankle);
   const V3 home{x+rest.x*fx-rest.z*fz,ankleHeight,z+rest.x*fz+rest.z*fx};
   const V3 travel{float(direction.x)*fx-float(direction.z)*fz,0,
                   float(direction.x)*fz+float(direction.z)*fx};
   const float reach=clamp(state.strideLength*stance*.5f,0,.41f*scale)*moving;
   const float offset=planted?reach*(1-2*clamp(u/stance,0,1)):reach*(2*ease-1);
   V3 desired=home+travel*offset;
   if(planted){
    if(!foot.ready||!foot.planted)foot.anchor=desired;
    const V3 difference=foot.anchor-desired;
    // Let the support yield only if the player moves outside the reach of
    // the nominal stride. During a turn, allow the ankle to follow the hip.
    const float tolerance=(.085f+.035f*run)*scale;
    const float distance=root(dot(difference,difference));
    if(distance>tolerance)foot.anchor=desired+difference*(tolerance/distance);
    const float support=clamp((stance-u)/.14f,0,1);
    desired=desired+(foot.anchor-desired)*support;
   }else{
    // Swing is defined relative to the moving body. Limiting swing by a
    // world speed let the pelvis outrun the boot in a sprint.
    desired.y+=scale*(.082f+.145f*run)*4*swing*(1-swing)*moving;
   }
   foot.ready=true;foot.planted=planted;
   const V3 delta=desired-V3{x,0,z};
   // During a pivot release the outside edge of the plant before the
   // ankles cross. Keep the foot under its own hip as the body turns.
   const float sign=left?1.f:-1.f;
   const float across=sign*clamp((-delta.x*fz+delta.z*fx)*sign,.048f*scale,.28f*scale);
   const V3 local{clamp(delta.x*fx+delta.z*fz,-.44f*scale,.44f*scale),desired.y,across};
   const bool solved=solve_foot(target,left,local,1,true,true);
   const auto chain=leg_chain(left);
   if(!reset&&dt>0){
    for(unsigned joint=chain.hip;joint<=chain.ankle;++joint){
     const Quat previous=state.previous.rotations[joint];
     const Quat desired=target.rotations[joint];
     float agreement=quat_dot(previous,desired);
     if(agreement<0)agreement=-agreement;
     const float distance=root(clamp(2*(1-agreement),0,2));
     const float maxChange=(state.pivotTime>0?7.f:solved?22.f:6.f)*dt;
     const float blend=clamp(maxChange/(distance+.00001f),0,1);
     const float recovery=recovering?1-state.fade/.18f:1;
     target.rotations[joint]=nlerp(previous,desired,blend*recovery);
    }
    target.evaluate();
   }else if(!reset&&dt==0){
    for(unsigned joint=chain.hip;joint<=chain.ankle;++joint)
     target.rotations[joint]=state.previous.rotations[joint];
    target.evaluate();
   }
  }
 }else for(auto& foot:state.feet)foot={};
 float low=foot_clearance(target,true),other=foot_clearance(target,false);
 if(other<low)low=other;
 if(low<0){target.rootOffset.y-=low;target.evaluate();}
 state.facing=facing;
 state.previous=target;state.speed=motion.speed;state.clock=motion.clock;state.x=x;state.z=z;return target;
}
// Cached bind meshes, CPU skinning for the existing shared match vertex stream.
using MatchActorMesh=MeshBuffer<500000>;
inline Mat4 matchView{};
struct MatchSkinBatch {unsigned first,count,key;const Vertex* vertices;characters::SkinPalette palette;};
inline MatchSkinBatch matchSkinBatches[12]{};
inline unsigned matchSkinCount=0;
inline bool matchGpuSkin=false;
inline void begin_match_skin(){matchSkinCount=0;matchGpuSkin=true;}
inline void end_match_skin(){matchGpuSkin=false;}

inline void match_actor(MatchActorMesh& m,float x,float z,bool blue,bool active,Vec2 facing,Pose motion,bool keeper){
 m.ring(x,z,.48f,.48f,.025f,{.24f,.18f,.12f});
 if(active)m.ring(x,z,.72f,.085f,.035f,{1,.85f,.24f});
 // Clip W is camera-space depth for the perspective projection.
 float depth=matchView.m[3]*x+matchView.m[7]*.9f+matchView.m[11]*z+matchView.m[15];
 using namespace characters;
 unsigned id=motion.actorId<12?motion.actorId:(blue?10:11);
 static MatchMotionState states[12];
 static MatchBuilder builder;
 static MatchClusters clusters;
 static MeshBuffer<Kit::limit> resident[12];
 static unsigned versions[12];
 static CharacterLOD detail[12];
 auto lod=character_lod(depth);
 auto& cached=resident[id];
 // Keep the finer mesh slightly longer while moving away. Never defer
 // restoring full detail on the way back toward the camera.
 if(cached.count&&detail[id]==CharacterLOD::Full&&depth<12.65f)lod=CharacterLOD::Full;
 if(cached.count&&detail[id]==CharacterLOD::Medium&&depth>=25&&depth<26)lod=CharacterLOD::Medium;
 if(versions[id]!=roster.revision){
  states[id]={};cached.clear();versions[id]=roster.revision;
 }
 auto shape=roster.players[id].body.shape();
 auto animated=match_motion(states[id],motion,keeper,depth,active,x,z,facing,shape);
 // Correct moving shoulders on the controlled player and in high arm poses.
 bool corrected=(active&&lod==CharacterLOD::Full)||animated.position(6).y>animated.position(5).y||
                animated.position(9).y>animated.position(8).y;
 bool gpu=matchGpuSkin&&!corrected&&matchSkinCount<12;
 if(gpu&&detail[id]!=lod){cached.clear();detail[id]=lod;}
 if(gpu&&!cached.count){
  builder.prepare(id,lod==CharacterLOD::Far);
  RigPose rest{};rest.bind=shape;rest.evaluate();
  builder.deform(rest,false);builder.emit(cached,blue,keeper,lod!=CharacterLOD::Full);
  if(lod!=CharacterLOD::Full)clusters.reduce(builder,cached);
 }
 if(cached.overflow){m.overflow=true;return;}
 if(gpu){
  auto palette=skin_palette(animated);
  float lift=0;
  // Test the studs against the ground without skinning the entire mesh.
  for(unsigned i=cached.count;i>0;i-=3){
   auto v=cached.data[i-1];
   if(v.material==17||!roster.players[id].gear.boot)break;
   if(v.material!=18)continue;
   unsigned w=unsigned(v.u);
   float y=skin_point({v.x,v.y,v.z},{w/32,w%32,v.v},palette).y;
   if(y< -lift)lift=-y;
  }
  Mat4 placement{{float(facing.x),0,float(facing.z),0,0,1,0,0,-float(facing.z),0,float(facing.x),0,x,lift,z,1}};
  auto& batch=matchSkinBatches[matchSkinCount++];
  batch.first=m.count;batch.count=cached.count;batch.key=id;batch.vertices=cached.data;
  for(unsigned k=0;k<joint_count;++k)batch.palette.bones[k]=multiply(placement,palette.bones[k]);
 }else{
  builder.prepare(id);builder.deform(animated,true);
  unsigned start=m.count;builder.emit(m,blue,keeper);
  float lift=0;
  for(unsigned i=start;i<m.count;i++)if(m.data[i].y< -lift)lift=-m.data[i].y;
  for(unsigned i=start;i<m.count;i++){
   auto& v=m.data[i];float dx=v.x,dz=v.z;
   v.x=x+dx*float(facing.x)-dz*float(facing.z);
   v.z=z+dx*float(facing.z)+dz*float(facing.x);v.y+=lift;
  }
 }
}
// UV is unused by the cartoon material branch; pack two joint indices and blend
// only in the dedicated animation model, leaving ordinary meshes unchanged.
inline void build_skinned_model(CharacterMesh& m){m.clear();characters::build_silhouette(m,{},characters::CharacterLOD::Full,characters::bind_region<32768>);unsigned start=m.count;characters::build_hair(m,characters::HairStyle::Classic,characters::hair_colors[0]);characters::tag_material(m,start,characters::CharacterMaterial::Hair);characters::bind_region(m,start,characters::SkinRegion::Head,0);}
// Timeline-only ball preview, separate from the skinned character mesh.
struct LabBall {bool visible=false;V3 center{};};
inline LabBall lab_ball(const characters::AnimationClip& clip,float time){
 using namespace characters;
 unsigned i=0;while(i<lab_clip_count&& &lab_clip(i)!=&clip)++i;
 if(!((i>=10&&i<=22)||(i>=26&&i<=33)))return {};
 constexpr float radius=.11f;
 float u=clamp(time/clip.duration,0,1);
 auto mix=[](V3 a,V3 b,float t){return a*(1-t)+b*t;};
 auto foot=[&](float at,bool left,bool medial){
  auto p=sample_clip(clip,at);unsigned ankle=unsigned(left?Joint::AnkleL:Joint::AnkleR);
  V3 q=transform_point(p.global[ankle],medial?V3{.07f,-.035f,left?-.15f:.15f}:V3{.23f,-.035f,0});
  q.y=radius;return q;
 };
 if(i==10){
  bool left=u<.5f;float phase=left?u*2:(u-.5f)*2;
  V3 p=foot(left?.25f:.75f,left,false);
  // continuous alternating close-control path, ahead of the feet.
  return {true,{.45f+.13f*(1-(2*phase-1)*(2*phase-1)),radius,p.z*.35f*(1-(2*phase-1)*(2*phase-1))}};
 }
 if(i>=26&&i<=29)return {true,keeper_ball_target(clip,time)};
 if(i>=30)return {true,{.42f,radius,i%2==0?-.16f:.16f}};
 bool receive=i<=12,pass=i==13||i==14,slide=i>=21;
 bool left=i%2==1;
 float hit=receive?reception_contact_time:pass?pass_contact_time:i<=16?shot_contact_time:i<=18?power_shot_contact_time:slide?sliding_tackle_contact_time:standing_tackle_contact_time;
 V3 contact=foot(hit,left,receive||pass);
 if(receive){
  V3 start=contact+V3{1.6f,0,0},stop=contact+V3{-.16f,0,0};
  return {true,time<hit?mix(start,contact,clamp(time/hit,0,1)):mix(contact,stop,clamp((time-hit)/.25f,0,1))};
 }
 float after=clamp((time-hit)/(clip.duration-hit),0,1);
 V3 q=contact+V3{(pass?1.35f:i<=16?2.0f:i<=18?2.6f:1.0f)*after,0,0};
 if(i>=15&&i<=18)q.y+= (i>=17?.65f:.38f)*4*after*(1-after);
 return {true,q};
}
inline void build_lab_ball(CharacterMesh& m,const characters::AnimationClip& clip,float time){
 m.clear();auto b=lab_ball(clip,time);if(b.visible)m.sphere(b.center,.11f,{.94f,.94f,.92f},true);
}
inline void build_animation_lab(CharacterMesh& m,bool skeletonOnly=true,float blend=0,const characters::RigPose* overridePose=nullptr){
 m.clear();if(!skeletonOnly)build_character_model(m);auto pose=overridePose?*overridePose:characters::animation_lab_pose(skeletonOnly?blend:0);
 for(unsigned i=0;i<unsigned(characters::Joint::Count);++i){auto a=characters::rest_rig[i];a.position=pose.position(i);m.box(a.position,{.018f,.018f,.018f},{1.f,.72f,.12f});if(a.parent<0)continue;auto b=pose.position(unsigned(a.parent));V3 d=a.position-b;V3 side=unit(cross(d,{1,0,0}))*.009f;if(dot(side,side)<.000001f)side={0,.009f,0};V3 other=unit(cross(d,side))*.009f;m.quad(b-side,b+side,a.position+side,a.position-side,{.12f,.78f,.95f});m.quad(b-other,b+other,a.position+other,a.position-other,{.12f,.78f,.95f});}
}
inline Mat4 character_camera(float aspect,float orbit,float elevation,float zoom){
 aspect=clamp(aspect,.4f,4.f);zoom=clamp(zoom,.65f,2.2f);elevation=clamp(elevation,-.35f,.85f);
 V3 target{0,.90f,0};float fit=aspect<1.f?1.f/aspect:1.f;
 V3 eye=target+unit(V3{wave(orbit+.25f),elevation,wave(orbit)})*(3.8f*fit/zoom);
 V3 f=unit(target-eye),r=unit(cross(f,{0,1,0})),u=cross(r,f);
 Mat4 view{{r.x,u.x,-f.x,0,r.y,u.y,-f.y,0,r.z,u.z,-f.z,0,-dot(r,eye),-dot(u,eye),dot(f,eye),1}};
 constexpr float n=.05f,F=40.f,k=2.41421356f;
 Mat4 proj{{k/aspect,0,0,0,0,k,0,0,0,0,-(F+n)/(F-n),-1,0,0,-2*F*n/(F-n),0}};
 return multiply(proj,view);
}
}
