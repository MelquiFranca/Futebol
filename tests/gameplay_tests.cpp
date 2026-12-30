#include "core/simulation.hpp"
#include <iostream>
#include <cmath>
using namespace futebol;
using namespace futebol::gameplay;
int main(){
 int n=0,f=0;auto check=[&](bool ok,const char* name){++n;if(!ok)++f;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';};
 auto near=[](double a,double b){return std::abs(a-b)<1e-6;};
 Simulation s;auto tick=[&](int count,Input in=Input{}){for(int i=0;i<count;++i)s.advance(Simulation::step,in);};
 auto solo=[&](){s.set_sandbox(true);s.reset();};
 solo();tick(1);s.football_action(Action::Pass);tick(1,{0,1,false});
 check(s.sandbox().strike.busy()&&s.sandbox().passes==0&&s.state().facing.x>.9,"wind-up starts while body turns");
 tick(10);
 check(s.ball().velocity.z>10&&std::abs(s.ball().velocity.x)<.1,"lateral aim survives wind-up");
 solo();tick(1);s.football_action(Action::Lob);tick(1,{-1,0,false});tick(14);
 check(s.ball().velocity.x<-10&&s.ball().velocity.y>8,"reverse lob without waiting for rotation");
 solo();tick(1);s.football_action(Action::Pass);tick(11);
 check(s.ball().velocity.x>10&&std::abs(s.ball().velocity.z)<.1&&s.sandbox().last_latency==0,"neutral direction fallback and first-tick acceptance");
 Sandbox sb;sb.enabled=true;sb.command(Action::Pass);sb.sample_aim({0,1,false},{1,0});sb.age_pending();sb.sample_aim({-1,0,false},{1,0});
 check(near(sb.pending_aim.z,1)&&sb.command_ticks==1,"buffer latches original direction");
 sb.command(Action::Lob);sb.sample_aim({-1,0,false},{1,0});check(near(sb.pending_aim.x,-1)&&sb.command_ticks==0,"new command replaces intent");
 sb.cancel();check(!sb.aim_ready&&sb.pending==Action::None&&sb.buffer==0,"cancel clears aim and buffer");
 State p;p.position={0,0};p.velocity={3,0};physics::Ball b;b.reset({.7,.11,0});b.velocity={8,2,0};control::cushion(p,b);
 check(near(b.velocity.x,4)&&near(b.velocity.y,.4),"first touch cushions relative velocity");
 b.velocity={2,0,0};const auto pos=b.position;
 check(control::dribble(p,b,s.config(),.68,10)&&b.velocity.x>3&&
       near(b.position.x,pos.x)&&b.dribble_serial==1,"discrete forward touch without teleport");
 const auto after=b.velocity;
 check(!control::dribble(p,b,s.config(),.68,10)&&near(b.velocity.x,after.x)&&
       b.dribble_serial==1,"ball coasts during touch cooldown");
 auto bound=control::inside({100,-100},s.config(),.15);check(near(bound.x,52.35)&&near(bound.z,-33.85),"dribble target stays within field");
 State receiver;receiver.position={10,0};receiver.velocity={0,5};auto lead=control::lead({0,0},receiver,s.config());check(lead.z>1&&lead.z<3.26,"moving receiver lead");
 check(near(control::lane_clearance({0,0},{10,0},{5,0}),0)&&near(control::lane_clearance({0,0},{10,0},{5,3}),3),"pass lane clearance");
 s.set_team(true);s.reset();auto& t=s.team();
 t.players[4].position={0,0};t.players[1].position={8,1};t.players[2].position={8,-1};t.players[3].position={-9,0};t.players[0].position={-15,0};
 for(int i=5;i<Team::per_side;++i)t.players[i].position={-18,9};
 for(int i=Team::per_side;i<Team::count;++i)t.players[i].position={18,9};
 t.players[Team::per_side].position={4,.5};
 check(t.pass_target(4,{1,0})==2,"pass prefers unobstructed lane");
 auto cfg=s.sandbox().config;cfg.pass_assist=0;s.sandbox().configure(cfg);t.owner=4;t.active=4;t.players[4].facing={1,0};s.ball().reset({.68,.11,0});
 s.sandbox().command(Action::Pass);s.sandbox().sample_aim({0,1,false},{1,0});t.kick(4,Action::Pass,s.sandbox(),s.ball(),s.config());
 for(int i=0;i<10;i++)t.contacts(s.sandbox(),s.ball(),s.config());
 check(t.receiver==-1&&s.ball().velocity.z>7&&std::abs(s.ball().velocity.x)<1e-6,"manual pass has no assisted receiver");
 s.reset();t.receiver=2;t.last_passer=4;t.pass_ticks=1;t.lock=30;tick(1);check(t.receiver==-1&&t.last_passer==-1,"stale receiver expires");
 solo();tick(1);s.football_action(Action::Pass);s.pause(true);s.pause(false);tick(1,{0,1,false});check(s.sandbox().passes==0&&!s.sandbox().aim_ready,"pause cancels command");
 s.set_duel(true);s.reset();s.duel().rival_has_ball=true;s.duel().rival.position={4,0};s.ball().reset({3.32,.11,0});s.football_action(Action::Pass);tick(25);
 check(s.sandbox().pending==Action::None&&s.sandbox().buffer==0,"commands expire during rival possession");
 std::cout<<n-f<<'/'<<n<<" passed\n";return f?1:0;
}
