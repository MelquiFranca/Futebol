#include "core/simulation.hpp"
#include "renderer/character_lab.hpp"
#include <iostream>
#include <cmath>
#include <chrono>
using namespace futebol;
using namespace futebol::gameplay;
using namespace futebol::render;
#define REQUIRE(x) do {if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<"\n";return 1;}}while(false)
int main(){
 Simulation sim;sim.set_team(true);
 auto tick=[&](int n){while(n--)sim.advance(Simulation::step,{});};
 auto& t=sim.team();auto& b=sim.ball();auto& s=sim.sandbox();
 for(int sign:{-1,1}){
  sim.reset();tick(1);t.curve_command=sign;
  sim.football_action(Action::Lob);tick(16);
  REQUIRE(sign*b.spin.y>0);
 }
 t.curve_command=0;
 sim.reset();t.players[21].position={48,0};b.reset({48,1.9,0});
 t.kick(21,Action::Pass,s,b,sim.config());
 REQUIRE(t.attempts[21].action==Action::Lob);
 sim.reset();t.players[21].position={-46,0};b.reset({-46,1.9,0});
 t.kick(21,Action::Pass,s,b,sim.config());
 REQUIRE(t.attempts[21].action==Action::ShootRelease);
 double neutral=t.tackle_range(1,12,1);
 t.bodies[1].strength=1.3;
 REQUIRE(t.tackle_range(1,12,1)>neutral);
 t.bodies[1].strength=1;
 sim.reset();tick(1);sim.football_action(Action::Pass);tick(1);
 REQUIRE(t.attempts[Team::striker].busy()&&s.passes==0);
 REQUIRE(pose(t.players[Team::striker],1).ballElapsed<0);
 auto serial=b.launch_serial;tick(9);REQUIRE(b.launch_serial==serial);
 tick(1);REQUIRE(s.passes==1&&b.launch_serial==serial+1);
 tick(5);REQUIRE(b.launch_serial==serial+1);
 sim.reset();tick(1);sim.football_action(Action::Pass);tick(2);
 t.acquire(21,s,b);tick(12);REQUIRE(!s.passes);
 sim.reset();tick(1);sim.football_action(Action::Pass);tick(1);
 b.reset({10,.11,2});tick(15);REQUIRE(!s.passes);
 REQUIRE(sweep({-1,0,0},{1,0,0},.2)<.41);
 REQUIRE(sweep({-1,1,0},{1,1,0},.2)>1);
 sim.reset();t.owner=-1;
 for(int i:{2,21}){
  t.players[i].position={0,0};t.bodies[i].height=1.8;
  b.reset({.12,2.10,0});
  t.kick(i,Action::Pass,s,b,sim.config());
  REQUIRE(t.attempts[i].aerial&&t.players[i].jump>.2);
 }
 serial=b.launch_serial;
 for(int i=1;i<=24;i++){
  b.position.y=2.10-4.905*i*i/14400.;
  t.contacts(s,b,sim.config());
 }
 REQUIRE(t.last_touch==2&&b.launch_serial==serial+1);
 t.owner=-1;b.reset({0,4,0});t.kick(Team::striker,Action::Pass,s,b,sim.config());
 REQUIRE(!t.attempts[Team::striker].busy());
 State a{},d{};Physique strong{},normal{};strong.strength=1.3;
 auto displacement=[&](Physique body){
  a={};d={};d.position.x=.35;
  Duel::separate(a,d,sim.config(),body,normal);return -a.position.x;
 };
 REQUIRE(strong.mass()==normal.mass()&&displacement(strong)<displacement(normal));
 strong.strength=1;strong.balance=1.4;REQUIRE(displacement(strong)<displacement(normal));
 // Render cadence must leave the fixed-step impact and resulting path unchanged.
 physics::V3 reference{};
 for(int fps:{30,60,120}){
  Simulation replay;replay.set_team(true);replay.reset();
  for(int frame=0;frame<fps;frame++){
   if(frame==fps/10)replay.football_action(Action::Pass);
   replay.advance(1./fps,{});
  }
  REQUIRE(replay.state().ticks==120&&replay.sandbox().passes==1);
  if(fps==30)reference=replay.ball().position;
  REQUIRE(physics::length(replay.ball().position-reference)<1e-8);
 }
 sim.reset();auto g=t.players[0].position;
 b.reset({g.x+.6,1.8,g.z});b.velocity={-9,0,0};
 REQUIRE(t.can_receive(0,b,s));b.reset({g.x+.6,2.6,g.z});
 REQUIRE(!t.can_receive(0,b,s));
 Pose header{};header.jump=.32f;header.ballMotion=BallMotion::HeaderShot;
 MatchMotionState action{};
 auto apex=match_motion(action,header,false,5,true,0,0,{1,0});
 header.clock=.4f;header.ballElapsed=.4f;
 auto recovery=match_motion(action,header,false,5,true,0,0,{1,0});
 REQUIRE(apex.position(4).y>recovery.position(4).y+.2f);
 auto& roster=characters::roster;
 auto athlete=roster.players[4];athlete.number=7;athlete.body.height=1.95f;
 roster.assign(4,athlete,roster.teams[0]);
 REQUIRE(roster.captain(4)&&!roster.captain(8)&&roster.captain(19));
 REQUIRE(roster.players[8].number==5);
 static MatchActorMesh actors;
 unsigned counts[7]{};
 constexpr float distances[]={11.99f,12.01f,13,25.01f,26.1f,24.99f,11.99f};
 for(int i=0;i<7;i++){
  matchView={};matchView.m[15]=distances[i];
  Pose p{};p.actorId=2;actors.clear();begin_match_skin();
  match_actor(actors,0,0,true,false,{1,0},p,false);
  end_match_skin();REQUIRE(matchSkinCount==1);
  counts[i]=matchSkinBatches[0].count;
 }
 REQUIRE(counts[0]==counts[1]&&counts[2]==counts[3]);
 REQUIRE(counts[0]>counts[2]&&counts[2]>counts[4]);
 REQUIRE(counts[4]*2<counts[0]);
 REQUIRE(counts[5]==counts[2]&&counts[6]==counts[0]);
 std::cout<<"Full, medium, far "<<counts[0]<<" "<<counts[2]<<" "<<counts[4]<<"\n";
 sim.reset();tick(1);
 auto start=std::chrono::steady_clock::now();
 for(unsigned i=0;i<121;i++){
  matchView=camera(1.6f,i%7,0,0,1);
  begin_match_skin();
  build_dynamic(actors,0,0,{},&b,1,false,{1,0},{},false,false,nullptr,&t,&sim.state(),match_actor);
  end_match_skin();
  REQUIRE(matchSkinCount>=21&&matchSkinCount<=22&&!actors.overflow);
  bool seen[22]{};
  for(unsigned j=0;j<matchSkinCount;j++){
   auto& batch=matchSkinBatches[j];
   REQUIRE(batch.key<22&&!seen[batch.key]&&batch.vertices!=nullptr);
   seen[batch.key]=true;
   REQUIRE(batch.count>5000&&batch.count%3==0&&batch.count<=characters::Kit::limit);
   if(i<7)for(unsigned k=0;k<batch.count;k++){
    auto& v=batch.vertices[k];
    REQUIRE(std::isfinite(v.x+v.y+v.z)&&v.u>=0&&v.u<32*characters::joint_count);
    REQUIRE(v.v>=0&&v.v<=1);
   }
  }
  if(i==0)start=std::chrono::steady_clock::now();
 }
 std::cout<<"Native mesh preparation ms "<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/120<<"\n";
}
