#pragma once
#include "renderer/characters/silhouette.hpp"
#include "renderer/characters/skinning.hpp"
#include "renderer/characters/animation_player.hpp"
#include "renderer/characters/match_lod.hpp"
#include "renderer/characters/boot_contact.hpp"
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
 characters::FootLock feet[2]{};
 float clock=-1,fade=0,x=0,z=0,actionStart=0;
 Pose action{};
 MatchPoseCache cache{};
};
inline Vec2 turn_contact_facing(Pose motion,float x,float z,Vec2 facing){
 const auto& touch=motion.turnTouch;
 if(!motion.carrying||!touch.remaining||motion.ballMotion!=BallMotion::None)return facing;
 const float elapsed=float(TurningTouch::impact)-touch.remaining;
 const float weight=clamp(elapsed<0?1+elapsed/6:1-elapsed/16,0,1);
 const Vec2 ball=unit(touch.ball-Vec2{x,z});
 if(magnitude(ball)<.5)return facing;
 const Vec2 tangent{-ball.z,ball.x};
 const double side=dot(facing,tangent)<0?-1:1;
 return unit(facing*(1-weight)+ball*weight+tangent*(side*weight*(1-weight)*.18));
}
inline characters::RigPose match_motion(MatchMotionState& state,Pose motion,bool keeper,float depth,bool priority,float x,float z,Vec2 facing,characters::BindShape shape={}){
 using namespace characters;
 const AnimationClip* clip=&match_locomotion(motion,keeper);
 
 if(auto action=match_ball_clip(motion))clip=action;else if(motion.strike>0)clip=&strike_clip(false,true);
 float dt=motion.clock-state.clock,dx=x-state.x,dz=z-state.z;
 bool reset=!state.clip||dt<0||dt>.25f||dx*dx+dz*dz>2.25f;
 if(reset){state=MatchMotionState{};state.clip=clip;dt=0;}
 if(auto action=match_ball_clip(motion)){if(motion.ballMotion!=BallMotion::Shield){state.action=motion;state.actionStart=motion.clock-motion.ballElapsed;}}else if(state.action.ballMotion!=BallMotion::None){auto saved=match_ball_clip(state.action);float elapsed=motion.clock-state.actionStart;state.action.ballElapsed=elapsed;if(saved&&match_ball_time(state.action,*saved)<saved->duration&&motion.strike<=0){motion.ballMotion=state.action.ballMotion;motion.ballLeft=state.action.ballLeft;motion.ballElapsed=elapsed;clip=saved;}else state.action=Pose{};}
 if(state.clip!=clip){state.source=state.previous;state.fade=match_ball_clip(motion)&&motion.ballMotion!=BallMotion::Shield&&motion.ballMotion!=BallMotion::Shoulder&&motion.ballMotion!=BallMotion::Absorb&&motion.ballMotion!=BallMotion::Stagger&&motion.ballMotion!=BallMotion::Stumble&&motion.ballMotion!=BallMotion::Fall?0:.18f;state.clip=clip;if(motion.ballMotion!=BallMotion::None||motion.strike>0)for(auto& f:state.feet)f.reset();}
 // Deceleration uses the same stride clips as acceleration. Direction
 // changes never select a full-body braking pose.
 auto target=match_pose(motion,keeper,depth,priority||state.fade>0,&state.cache,shape);
 if(motion.speed<=.15f&&motion.strike<=0&&motion.ballMotion==BallMotion::None){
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
 float movingActionWeight=1;
 if(motion.speed>.65f&&(strike||motion.ballMotion==BallMotion::Receive)){
  const float elapsed=motion.ballElapsed;
  movingActionWeight=motion.ballMotion==BallMotion::Receive?
      .34f*(1-clamp(elapsed/.14f,0,1)):
      elapsed<0?clamp(1+elapsed/.10f,0,1):1-clamp((elapsed-.035f)/.16f,0,1);
  Pose gait=motion;
  gait.ballMotion=BallMotion::None;gait.strike=0;
  const auto stride=match_pose(gait,keeper,depth,priority,nullptr,shape);
  target=blend_poses(stride,target,movingActionWeight);
  target.bind=shape;target.evaluate();
 }
 if(strike&&motion.speed>.65f&&motion.ballElapsed>-.095f&&motion.ballElapsed<.13f){
  const float plant=clamp((motion.ballElapsed+.095f)/.07f,0,1)*
                    clamp((.13f-motion.ballElapsed)/.10f,0,1);
  auto support=target.position(leg_chain(!motion.ballLeft).ankle);
  support.y=.095f*shape.scale;
  target.rootOffset.y-=.028f*shape.scale*plant;
  target.evaluate();
  solve_foot(target,!motion.ballLeft,support,plant,true,true);
 }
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
 if(animation_lod(depth,priority)==AnimationLOD::Full&&motion.strike<=0&&(motion.ballMotion==BallMotion::None||movingActionWeight<.01f)){
  float fx=float(facing.x),fz=float(facing.z);
  bool stationary=motion.speed<=.15f;
  float support[2]{};
  for(unsigned i=0;i<2;++i){float phase=motion.phase+(i?.5f:0);if(phase>=1)phase-=1;bool strafe=clip==&strafe_clip(true)||clip==&strafe_clip(false);if(strafe){phase=motion.phase+(((i==0)==(clip==&strafe_clip(true)))?.5f:0);if(phase>=1)phase-=1;}float stance=strafe?.50f:motion.speed>=2.5f?.25f:.42f;support[i]=stationary?1:clamp(phase/.08f,0,1)*clamp((stance-phase)/.12f,0,1);}
  adjust_pelvis(target,0,support[0],support[1]);
  for(unsigned i=0;i<2;++i){
   bool left=i==0;auto ankle=target.position(leg_chain(left).ankle);
   V3 world{x+ankle.x*fx-ankle.z*fz,ankle.y,z+ankle.x*fz+ankle.z*fx};
   auto& lock=state.feet[i];bool contact=support[i]>.05f;
   if(lock.active&&leg_error(world,lock.anchor)>.16f)lock.reset();
   // Ease out near the reach limit instead of snapping a planted foot.
   float anchorWeight=lock.active?1-clamp((leg_error(world,lock.anchor)-.04f)/.12f,0,1):1;
   V3 anchor=lock.update(world,contact,0);
   FootLock local;local.active=contact;float ax=anchor.x-x,az=anchor.z-z;
   local.anchor={ax*fx+az*fz,anchor.y,-ax*fz+az*fx};
   ground_foot(target,left,0,local,contact,support[i]*.85f*anchorWeight);
  }
  float l=foot_clearance(target,true),r=foot_clearance(target,false),low=l<r?l:r;
  if(low<0){target.rootOffset.y+=-low;target.evaluate();}
 }else for(auto& f:state.feet)f.reset();
 if(motion.carrying&&motion.turnTouch.remaining&&motion.ballMotion==BallMotion::None&&motion.strike<=0){
  const auto& cut=motion.turnTouch;
  const float age=float(TurningTouch::impact)-cut.remaining;
  const float ramp=age<=0?1+age/6:1-age/float(TurningTouch::impact);
  const float weight=age>0&&!cut.applied?0:clamp(ramp,0,1);
  const float fx=float(facing.x),fz=float(facing.z);
  const V3 direction{float(cut.direction.x)*fx+float(cut.direction.z)*fz,0,
                     -float(cut.direction.x)*fz+float(cut.direction.z)*fx};
  const V3 delta{float(cut.ball.x)-x,float(cut.ball_y),float(cut.ball.z)-z};
  const V3 center{delta.x*fx+delta.z*fz,delta.y,-delta.x*fz+delta.z*fx};
  // A reversal pulls the ball with the sole. Lateral cuts contact the side.
  const V3 contact=cut.around?center+V3{0,float(pitch::ballRadius),0}:
      center-direction*float(pitch::ballRadius);
  const float side=cut.left?1.f:-1.f;
  const V3 bootSide=(cut.around?V3{.15f,-.10f,0}:
      V3{cut.outside?.13f:.095f,-.034f,side*(cut.outside?.052f:-.052f)})*shape.scale;
  const auto leg=leg_chain(cut.left),plant=leg_chain(!cut.left);
  auto fitted=target;
  fitted.rootOffset.y-=.10f*shape.scale;
  fitted.rotations[2]=compose({direction.z*.07f,direction.z*.10f,0,1},fitted.rotations[2]);
  fitted.evaluate();
  V3 support=fitted.position(plant.ankle);
  support.y=.095f*shape.scale;
  solve_foot(fitted,!cut.left,support,.78f,true,true);
  const float follow=clamp(age/10,0,1);
  V3 desired=contact+direction*(follow*(cut.around?.24f:.15f));
  desired.y+=follow*(cut.around?-.10f:.045f);
  auto reachContact=[&](RigPose& pose){
   for(int iteration=0;iteration<3;++iteration){
    const V3 boot=transform_point(pose.global[leg.ankle],bootSide);
    solve_foot(pose,cut.left,pose.position(leg.ankle)+desired-boot,1,true,true);
   }
   return leg_error(transform_point(pose.global[leg.ankle],bootSide),desired);
  };
  const float initialError=reachContact(fitted);
  if(initialError>.0016f){
   // A high swing pose can resist the constrained solve. Try a shorter
   // reach with more knee bend and keep whichever boot better meets the ball.
   auto low=fitted;
   low.rootOffset.x+=.055f*shape.scale;
   low.rootOffset.y-=.045f*shape.scale;
   low.rotations[leg.hip]=low.rotations[leg.knee]=low.rotations[leg.ankle]={};
   low.evaluate();
   solve_foot(low,!cut.left,support,.82f,true,true);
   if(reachContact(low)<initialError)fitted=low;
  }
  target=blend_poses(target,fitted,weight*weight*(3-2*weight));
  target.bind=shape;target.evaluate();
 }
 if(motion.ballMotion==BallMotion::None&&motion.strike<=0){float l=foot_clearance(target,true),r=foot_clearance(target,false),low=l<r?l:r;if(low<0){target.rootOffset.y-=low;target.evaluate();}}
 state.previous=target;state.clock=motion.clock;state.x=x;state.z=z;return target;
}
// Cached bind meshes, CPU skinning for the existing shared match vertex stream.
using MatchActorMesh=MeshBuffer<500000>;
inline Mat4 matchView{};
struct MatchSkinBatch {unsigned first,count,key;const Vertex* vertices;characters::SkinPalette palette;};
inline MatchSkinBatch matchSkinBatches[24]{};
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
 unsigned id=motion.actorId<24?motion.actorId:(blue?22:23);
 static MatchMotionState states[24];
 static MatchBuilder builder;
 static MatchClusters clusters;
 static MeshBuffer<Kit::limit> resident[24];
 static unsigned versions[24];
 static CharacterLOD detail[24];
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
 facing=turn_contact_facing(motion,x,z,facing);
 auto animated=match_motion(states[id],motion,keeper,depth,active,x,z,facing,shape);
 // Correct moving shoulders on the controlled player and in high arm poses.
 const bool cutting=motion.carrying&&motion.turnTouch.remaining&&motion.hasBallTarget&&motion.ballMotion==BallMotion::None;
 if(cutting){
  builder.prepare(id);
  fit_turn_contact(animated,builder.gear,motion,x,z,facing);
 }
 bool corrected=cutting||(active&&lod==CharacterLOD::Full)||animated.position(6).y>animated.position(5).y||
                animated.position(9).y>animated.position(8).y;
 bool gpu=matchGpuSkin&&!corrected&&matchSkinCount<24;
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
