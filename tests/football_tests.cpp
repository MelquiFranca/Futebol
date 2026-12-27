#include "core/simulation.hpp"
#include <cmath>
#include <iostream>
using namespace futebol;
using namespace futebol::gameplay;
int main(){
 int n=0,f=0;auto check=[&](bool ok,const char* name){++n;if(!ok)++f;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';};
 constexpr double dt=Simulation::step;Simulation s;
 auto tick=[&](int count,Input in=Input{}){for(int i=0;i<count;++i)s.advance(dt,in);};
 auto fresh=[&](){s.set_sandbox(true);s.reset();};
 fresh();tick(1);check(s.sandbox().controlled()&&s.sandbox().controls==1,"initial first touch");
 tick(120,{1,0,false});check(s.sandbox().controlled()&&s.state().position.x>3&&magnitude(Sandbox::flat(s.ball().position)-s.state().position)<1.1,"dribble follows moving player");
 tick(60);check(s.sandbox().controlled()&&magnitude(Sandbox::flat(s.ball().position)-s.state().position)<1,"dribble braking");
 fresh();s.ball().reset({3,.11,0});tick(1);check(!s.sandbox().controlled(),"no remote possession");
 fresh();s.ball().reset({.8,2,0});tick(1);check(!s.sandbox().controlled(),"no airborne capture");
 fresh();s.ball().launch({15,0,0},{});tick(1);check(!s.sandbox().controlled(),"reject fast incoming ball");
 fresh();tick(1);s.football_action(Action::Pass);tick(11);check(!s.sandbox().controlled()&&s.sandbox().passes==1&&s.ball().velocity.x>10&&s.sandbox().lock>0,"contextual pass and cooldown");
 tick(5);check(!s.sandbox().controlled(),"no instant recapture");
 fresh();tick(1);s.football_action(Action::ShootBegin);tick(10);s.football_action(Action::ShootRelease);tick(15);double low=physics::length(s.ball().velocity);
 check(s.sandbox().shots==1&&low>8&&s.ball().velocity.y>0,"short charged shot");
 fresh();tick(1);s.football_action(Action::ShootBegin);tick(120);s.football_action(Action::ShootRelease);tick(15);
 check(s.sandbox().shots==1&&physics::length(s.ball().velocity)>low+10&&s.sandbox().last_power==1,"full charged shot");
 fresh();tick(1);s.football_action(Action::Lob);tick(15);check(s.ball().velocity.y>8&&s.sandbox().passes==1,"lofted pass");
 fresh();s.ball().reset({3,.11,0});s.football_action(Action::Pass);tick(25);check(s.sandbox().event==Event::Miss&&s.sandbox().passes==0,"buffer expires without ball");
 fresh();tick(1);s.football_action(Action::ShootBegin);tick(12);s.pause(true);s.football_action(Action::ShootRelease);s.pause(false);tick(1);check(!s.sandbox().charging&&s.sandbox().shots==0,"pause cancels charge");
 fresh();s.ball().reset({52.3,.11,1.5});s.ball().launch({18,0,0},{});tick(6);check(s.sandbox().possession==Possession::Goal&&s.sandbox().goals==1,"full ball crossing goal");
 tick(60);check(s.sandbox().goals==1,"goal counted once");
 s.restart_drill();tick(1);check(s.sandbox().controlled()&&s.sandbox().goals==1,"restart preserves score");
 fresh();s.ball().reset({0,.11,33.9});s.ball().launch({0,0,15},{});tick(6);check(s.sandbox().possession==Possession::Out&&s.sandbox().outs==1,"touchline out");
 fresh();s.ball().reset({52.3,3.0,1});s.ball().launch({18,0,0},{});tick(6);check(s.sandbox().possession==Possession::Out&&s.sandbox().goals==0,"over crossbar not goal");
 fresh();s.ball().reset({46.25,.11,0});s.ball().launch({18,0,0},{});tick(12);check(s.ball().contacts>0&&s.ball().velocity.x<0,"static keeper blocks shot");
 fresh();s.set_sandbox(false);tick(120,{1,0,false});check(!s.sandbox().enabled&&s.sandbox().controls==0&&s.state().position.x>4.3,"diagnostics isolated");
 // Sustained sprint, alternating hard turns and a stop on each surface.
 for(auto surface:{surface::Kind::Grass,surface::Kind::Dirt}){
     fresh();s.set_surface(surface);auto movement=s.config();
     movement.static_roster=false;movement.response_curve=0;s.configure(movement);
     s.ball().reset({.68,.11,0});
     bool retained=true;double farthest=0;
     const Input sequence[]={{1,0,true},{-1,0,true},{0,1,true},{0,-1,true},{},{1,0,false},{}};
     for(auto command:sequence)for(int i=0;i<140;++i){
         tick(1,command);
         retained=retained&&s.sandbox().controlled();
         double gap=magnitude(Sandbox::flat(s.ball().position)-s.state().position);
         if(gap>farthest)farthest=gap;
     }
     check(retained&&farthest<1.55&&s.ball().dribble_serial>10,
           "keeps possession through sprints, reversals and stops");
 }
 // Moving actions: keep input asserted on the same tick as the command.
 for(auto action:{Action::Pass,Action::Lob}){
     fresh();tick(1);tick(36,{1,0,true});auto before=s.state().position;
     check(s.sandbox().controlled()&&magnitude(s.state().velocity)>2,"moving action precondition");
     s.football_action(action);tick(action==Action::Pass?11:15,{1,0,true});
     check(s.sandbox().passes==1&&!s.sandbox().controlled()&&s.state().position.x>before.x&&s.ball().velocity.x>8&&(action==Action::Pass||s.ball().velocity.y>8),action==Action::Pass?"sprint and pass":"sprint and lob");
 }
 std::cout<<n-f<<'/'<<n<<" passed\n";return f?1:0;
}
