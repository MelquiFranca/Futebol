#include <initializer_list>
#include "renderer/scale_lab.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace futebol::render;
static ScaleLab lab;
static MatchActorMesh mesh;
static float liveBootHeight=0;
static void monitor_actor(MatchActorMesh& out,float x,float z,bool blue,bool active,
                          futebol::Vec2 facing,Pose motion,bool keeper){
 const unsigned start=out.count;
 match_actor(out,x,z,blue,active,facing,motion,keeper);
 if(!active)return;
 float low[2]={1,1};
 for(unsigned v=start;v<out.count;++v){
  const auto vertex=out.data[v];
  if(vertex.material==18.f){
   const unsigned foot=vertex.z<z?1:0;
   low[foot]=std::fmin(low[foot],vertex.y);
  }
 }
 assert(low[0]<1&&low[1]<1);
 liveBootHeight=std::fmax(liveBootHeight,std::fmax(low[0],low[1]));
}
int main(){
 for(unsigned h:{155u,180u,210u})for(unsigned a=0;a<=13;a++){
  lab.prepare(a,h);
  assert((lab.hit!=0)==(a==5||a==6));
  float peak=0,gap=0,leading[2]{};
  unsigned lifted[2]{},flight=0;
  for(unsigned t=0;t<=240;t+=1){
   lab.draw(mesh,t);
   auto r=lab.report;
   assert(!mesh.overflow && r[20]==52.5f && r[21]==34 && r[22]==7.32f && r[23]==2.44f && r[24]==.11f);
   for(int i=0;i<39;i++)assert(std::isfinite(r[i]));
   for(int i:{0,4})if(r[i+1]<=.02f && r[i+3]>peak)peak=r[i+3];
   if(t==lab.hit)gap=r[9];
   if(a>=9&&r[31]>0)assert(r[38]>=-.001f);
   if(a>=9&&t==lab.turnImpact)assert(r[38]<.012f);

   if(a==2&&t>=65&&t<=170){
    const float separation=r[0]-r[4];
    leading[0]=std::fmax(leading[0],separation);
    leading[1]=std::fmax(leading[1],-separation);
    for(int foot=0;foot<2;++foot)if(r[4*foot+1]>.12f)++lifted[foot];
    if(r[1]>.02f&&r[5]>.02f)++flight;
   }
  }
  if(a==2){
   assert(leading[0]>.40f&&leading[1]>.40f);
   assert(lifted[0]>10&&lifted[1]>10&&flight>0);
  }
  if(a==5||a==6){
   assert(lab.hit==(a==5?115u:111u));
   assert(std::fabs(gap)<.02f);
   // Compare the boot to the ball before integration at the impulse.
   const auto& frame=lab.samples[lab.hit];
   assert(frame.ball.x>frame.measurementBall.x);
  }
  if(a>=9){
   const unsigned frame=lab.turnImpact;
   assert(frame==(a==9?113u:96u));
   const auto& contact=lab.samples[frame];
   assert(contact.turn.applied&&contact.lastTap==frame);
   assert(contact.turn.around==(a==9));
   if(a>=10){
    assert(contact.turn.outside==(a<=11));
    assert(contact.turn.left==(a==10||a==13));
    assert(contact.turn.direction.z==(a==10||a==12?1.:-1.));
   }
   // At the end of the cut, the ball leads along the new direction.
   assert(lab.report[36]>.25f);
  }
  printf("%u %u peak %.1f mm hit %u gap %.1f cm\n",h,a,peak*1000,lab.hit,gap*100);
 }
 // The carrying flag cannot change any joint of a locomotion pose.
 for(float speed:{1.55f,4.f,8.f}){
  MatchMotionState freeState,carryState;
  for(int step=0;step<120;++step){
   Pose motion{};
   motion.clock=float(step)/120;motion.speed=motion.forwardSpeed=speed;
   const float x=motion.clock*speed;
   motion.phase=x/1.65f-int(x/1.65f);
   auto plain=match_motion(freeState,motion,false,5,true,x,0,{1,0});
   motion.carrying=true;
   auto carrying=match_motion(carryState,motion,false,5,true,x,0,{1,0});
   for(unsigned joint=0;joint<characters::joint_count;++joint)
    for(unsigned col=0;col<16;++col)
     assert(plain.global[joint].m[col]==carrying.global[joint].m[col]);
  }
 }
 // Hold the movement input through a pass or shot. The athlete must
 // slow at the strike and regain their previous speed on the follow-through.
 for(unsigned action:{15u,16u}){
  lab.prepare(action,180);
  const unsigned impact=lab.hit;
  assert(impact>20&&impact+65<=lab.duration);
  const float approach=lab.samples[impact-15].speed;
  assert(lab.samples[impact].speed<approach*.64f);
  assert(lab.samples[impact+6].speed<approach*.75f);
  assert(lab.samples[impact+65].speed>=approach*.98f);
 }
 // A completed receive/release follows the stride at that instant,
 // even while its simulation event remains in the action history.
 for(auto action:{futebol::BallMotion::Receive,futebol::BallMotion::Pass}){
  MatchMotionState moving,reference;
  for(int t=0;t<=36;++t){
   Pose motion{};
   motion.clock=float(t)/120;motion.speed=motion.forwardSpeed=3.6f;
   const float x=motion.clock*motion.speed;
   motion.phase=x/1.65f;
   auto normal=match_motion(reference,motion,false,5,true,x,0,{1,0});
   motion.ballMotion=action;
   motion.ballElapsed=motion.clock;
   auto blend=match_motion(moving,motion,false,5,true,x,0,{1,0});
   if(t>=28)for(unsigned j=11;j<=16;++j)
    assert(characters::leg_error(normal.position(j),blend.position(j))<.00001f);
  }
 }
 // A reversal slows the player down without selecting the old brake clip.
 {
  futebol::Simulation sim;
  MatchMotionState state;
  for(unsigned tick=0;tick<180;++tick){
   sim.advance(1./120,{tick<90?1.:-1.,0,false});
   const auto& player=sim.state();
   auto motion=pose(player,1);
   match_motion(state,motion,false,5,true,float(player.position.x),
                float(player.position.z),player.facing);
   assert(state.clip==&match_locomotion(motion,false));
   assert(state.clip!=&characters::brake_clip());
  }
 }
 for(unsigned mode=0;mode<3;++mode){
  futebol::Simulation sim;
  sim.set_sandbox(mode==2);
  liveBootHeight=0;
  for(unsigned frame=0;frame<110;++frame){
   sim.advance(1./60,{mode==0?.45:1,0,mode==1});
   const auto p=sim.interpolated();
   matchView={};
   build_dynamic(mesh,float(p.x),float(p.z),{},&sim.ball(),sim.alpha(),false,
                 sim.facing(),sim.state().velocity,false,sim.sandbox().controlled(),
                 &sim.duel(),&sim.team(),&sim.state(),monitor_actor);
   assert(!mesh.overflow);
  }
  assert(liveBootHeight>(mode==1?.12f:.04f));
 }
}
