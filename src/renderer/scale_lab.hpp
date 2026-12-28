#pragma once
#include "core/simulation.hpp"
#include "renderer/character_lab.hpp"

namespace futebol::render {
// The inspector runs in a separate WASM instance. Samples are generated in
// chronological order even when the viewer seeks backwards or skips frames.
struct ScaleLab {
 static constexpr unsigned duration=240;
 struct Sample {
  characters::RigPose rig;
  V3 origin,ball,measurementBall;
  float fx,fz,speed;
  unsigned taps,lastTap,turnHit;
  TurningTouch turn;
  physics::BallRotation ballRotation;
  bool cutting;
  float ballSpeed;
  bool grounded;
  unsigned collisions;
 };
 Sample samples[duration+1];
 characters::MatchBuilder builder;
 unsigned clip=99,cm=0,hit=0,turnImpact=0;
 float report[44]{};
 float shadows[92]{};
 void prepare(unsigned action,unsigned height){
  using namespace characters;
  if(action==clip&&height==cm)return;
  clip=action;cm=height;hit=0;turnImpact=0;
  roster.players[4].body.height=cm*.01f;
  ++roster.revision;builder.prepare(4);
  Simulation sim;sim.set_sandbox(action>=4&&action<=16);
  Config cfg{};cfg.static_roster=false;cfg.response_curve=0;
  sim.configure(cfg);sim.set_surface(surface::Kind::Grass);sim.reset();
  if(action<4)sim.ball().reset({action==0?.68:2.,physics::Ball::radius,action==0?0.:1.});
  // Compare gaits with possession already established. Receiving an
  // incoming ball is a separate action from dribbling.
  if(action==4||(action>=7&&action<=16&&action!=14))
   sim.sandbox().possession=gameplay::Possession::Controlled;
  if(action>=10&&action<=13){
   const bool left=action==10||action==12;
   const bool outside=action<=11;
   sim.ball().reset({.66,physics::Ball::radius,left==outside?.19:-.19});
  }
  if(action==14){
   sim.ball().reset({1.4,physics::Ball::radius,0});
   sim.ball().velocity={-1.6,0,0};
  }
  if(action>=17){
   sim.ball().reset({.85,physics::Ball::radius,0});
   if(action==17)sim.ball().launch({1.75,0,0},{});
   else if(action==18)sim.ball().launch({3.5,3,0},{0,17,8});
   else if(action==19){
    sim.ball().reset({.85,.60,0});
    sim.ball().launch({1.65,0,0},{});
   }else{
    sim.ball().reset({51.3,.4,3.28});
    sim.ball().launch({7,0,2.48},{});
   }
  }
  MatchMotionState state{};
  unsigned lastTap=0,turnHit=0;
  for(unsigned i=0;i<=duration;i++){
   Input in{};
   if(action==1)in={.31,0,false};
   if(action==2&&i<172)in={1,0,true};
   if(action==3)in={i<107?1.:-1.,0,false};
   if(action==4)in={.72,0,false};
   if(action==7)in={.31,0,false};
   if(action==8&&i<172)in={1,0,true};
   if(action==9&&i<187)in={i<107?1.:-1.,0,false};
   if(action>=10&&action<=13)in=i<90?Input{.72,0,false}:Input{0,action==10||action==12?1.:-1.,false};
   if(action==5){
    if(i==25)sim.football_action(gameplay::Action::ShootBegin);
    if(i==101)sim.football_action(gameplay::Action::ShootRelease);
   }
   if(action==14||action==15)in={.68,0,false};
   if(action==16)in={1,0,true};
   if(action==16&&i==35)sim.football_action(gameplay::Action::ShootBegin);
   if(action==16&&i==100)sim.football_action(gameplay::Action::ShootRelease);
   if(action==15&&i==100)sim.football_action(gameplay::Action::Pass);
   if(action==6&&i==101)sim.football_action(gameplay::Action::Pass);
   auto serial=sim.ball().launch_serial;
   auto taps=sim.ball().dribble_serial;
   if(i)sim.advance(Simulation::step,in);
   if(sim.ball().dribble_serial!=taps)lastTap=i;
   if(sim.ball().launch_serial!=serial)hit=i;
   auto& s=sim.state();auto p=pose(s,1);
   if(s.turn_touch.applied&&s.turn_touch.remaining==TurningTouch::impact){
    turnHit=i;
    if(!turnImpact)turnImpact=i;
   }
   auto q=sim.ball().position;
   float x=float(s.position.x),z=float(s.position.z),fx=float(s.facing.x),fz=float(s.facing.z);
   p.carrying=sim.sandbox().controlled();p.hasBallTarget=true;
   p.ballTarget={float((q.x-x)*fx+(q.z-z)*fz),float(q.y),float((q.z-z)*fx-(q.x-x)*fz)};
   p.ballWorld={float(q.x),float(q.y),float(q.z)};
   auto visualHeading=turn_contact_facing(p,x,z,s.facing);
   fx=float(visualHeading.x);fz=float(visualHeading.z);
   auto rig=match_motion(state,p,false,4,true,x,z,visualHeading,builder.body.shape);
   fit_turn_contact(rig,builder.gear,p,x,z,visualHeading);
   if(!action){x=float(pitch::halfLength)-1.25f;fx=-1;q.x=x-.68;}
   const V3 ball{float(q.x),float(q.y),float(q.z)};
   auto measured=ball;
   if(i&&hit==i&&p.hasKickContact)measured=p.contactWorld;

   samples[i]={rig,{x,0,z},ball,measured,fx,fz,p.speed,sim.ball().dribble_serial,lastTap,turnHit,s.turn_touch,sim.ball().rotation,p.carrying&&p.turnTouch.remaining&&p.ballMotion==BallMotion::None,
               float(physics::length(sim.ball().velocity)),sim.ball().grounded,sim.ball().contacts};
  }
 }
 static V3 world(const Sample& s,V3 p){
  return s.origin+V3{s.fx*p.x-s.fz*p.z,p.y,s.fz*p.x+s.fx*p.z};
 }
 Mat4 cameraAt(unsigned tick,unsigned mode,float aspect){
  auto p=samples[tick].origin;
  if(mode==0)return camera(aspect,2,0,0,.94f);
  if(mode==1)return camera(aspect,3,p.x,p.z,1);
  V3 target=p+V3{0,1.04f,0},offset{0,.55f,3.7f};
  if(mode==2){target={float(pitch::halfLength),1.15f,0};offset={-12,1.1f,0};}
  if(mode==3)offset={0,.46f,4.1f};
  if(mode==4){target.y=.38f;offset={.36f,.30f,2.3f};}
  if(mode==5)offset={-3.4f,.7f,2.4f};
  if(clip>=17){target=samples[tick].ball;offset={-.80f,.36f,.70f};}
  float fit=aspect<1.5f?1.5f/aspect:1;
  V3 eye=target+offset*fit,f=unit(target-eye),r=unit(cross(f,{0,1,0})),u=cross(r,f);
  Mat4 view{{r.x,u.x,-f.x,0,r.y,u.y,-f.y,0,r.z,u.z,-f.z,0,-dot(r,eye),-dot(u,eye),dot(f,eye),1}};
  Mat4 projection{{2.4142f/aspect,0,0,0,0,2.4142f,0,0,0,0,-1.0002f,-1,0,0,-.08f,0}};
  return multiply(projection,view);
 }
 void draw(MatchActorMesh& out,unsigned tick,const Mat4* view=nullptr){
  using namespace characters;
  const auto& s=samples[tick];const auto& last=samples[tick?tick-1:0];
  const auto visual=ball_presentation(s.ball,view);
  auto rig=s.rig;
  if(s.cutting&&visual.radius>float(pitch::ballRadius)){
   Pose contact{};
   contact.carrying=true;contact.hasBallTarget=true;
   contact.ballWorld=visual.center;contact.ballVisualRadius=visual.radius;contact.turnTouch=s.turn;
   fit_turn_contact(rig,builder.gear,contact,s.origin.x,s.origin.z,{s.fx,s.fz});
  }
  out.clear();builder.deform(rig,true);builder.emit(out,true,false);
  float lift=0;
  for(unsigned i=0;i<out.count;i++)lift=clamp(-out.data[i].y,lift,100);
  for(unsigned i=0;i<out.count;i++){
   auto& v=out.data[i];auto p=world(s,{v.x,v.y,v.z});
   v.x=p.x;v.y=p.y+lift;v.z=p.z;
  }
  auto& gear=builder.gear;
  float low[2]={100,100},gap=100;
  auto previous=skin_palette(last.rig);
  for(unsigned i=gear.start;i<gear.bandStart;i++){
   auto v=gear.bootPoints[i-gear.start];
   auto p=world(s,builder.points[i].xyz);p.y+=lift;
   auto d=p-s.measurementBall;
   gap=clamp(dot(d,d),0,gap);
   unsigned foot=v.p.z>0?0:1;
   if(p.y<low[foot]){
    low[foot]=p.y;
    V3 delta=p-world(last,skin_point(v.p,v.w,previous));
    auto a=report+4*foot;
    a[0]=p.x;a[1]=p.y;a[2]=p.z;a[3]=root(delta.x*delta.x+delta.z*delta.z);
   }
  }
  report[8]=s.speed;report[9]=root(gap)-float(pitch::ballRadius);
  report[10]=s.ball.x;report[11]=s.ball.y;report[12]=s.ball.z;
  report[13]=s.origin.x;report[14]=s.origin.z;report[15]=hit;
  auto hip=world(s,rig.position(0));report[16]=hip.x;report[17]=hip.y+lift;report[18]=hip.z;
  report[19]=lift;
  report[20]=pitch::halfLength;report[21]=pitch::halfWidth;
  report[22]=pitch::goalWidth;report[23]=pitch::goalHeight;report[24]=pitch::ballRadius;
  report[25]=s.measurementBall.x;report[26]=s.measurementBall.y;report[27]=s.measurementBall.z;
  report[28]=s.taps;report[29]=s.lastTap;
  report[30]=turnImpact;
  report[31]=s.turn.remaining;
  report[32]=s.turn.left?1:0;report[33]=s.turn.outside?1:0;
  report[34]=s.turn.direction.x;report[35]=s.turn.direction.z;
  report[36]=(s.ball.x-s.origin.x)*s.turn.direction.x+(s.ball.z-s.origin.z)*s.turn.direction.z;
  report[37]=s.turn.around?1:0;
  report[38]=report[9];
  if(s.cutting&&gear.start!=gear.bandStart){
   const V3 offset=visual.center-s.origin;
   const V3 center{offset.x*s.fx+offset.z*s.fz,offset.y-lift,-offset.x*s.fz+offset.z*s.fx};
   BootContactMesh boot(gear,rig,s.turn.left);
   report[38]=root(leg_error(boot.closest(gear,center,s.turn.left),center))-visual.radius;
  }
  report[39]=visual.radius;report[40]=visual.center.y;
  report[41]=s.ballSpeed;report[42]=s.grounded?1:0;report[43]=s.collisions;
  shadows[0]=s.origin.x;shadows[1]=s.origin.z;shadows[2]=cm*.01f;shadows[3]=.27f;
  shadows[4]=s.ball.x;shadows[5]=s.ball.z;shadows[6]=s.ball.y;shadows[7]=.11f;
  out.sphere(visual.center,visual.radius,{1,.99f,.93f},true,false,&s.ballRotation);
 }
};
}
