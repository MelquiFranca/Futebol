#include "core/simulation.hpp"
#include <iostream>
#include <cmath>
using namespace futebol;
using namespace futebol::gameplay;
int main(){
 int n=0,f=0;auto check=[&](bool ok,const char* name){++n;if(!ok)++f;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';};
 Simulation s;constexpr auto dt=Simulation::step;auto tick=[&](int count,Input in=Input{}){for(int i=0;i<count;++i)s.advance(dt,in);};
 auto fresh=[&](){s.set_duel(true);s.reset();};
 fresh();tick(1);check(s.duel().enabled&&s.sandbox().controlled()&&s.duel().rival.position.x==4.2,"duel initial and reaction delay");
 tick(90);check(s.duel().rival.position.x<4.0&&magnitude(s.duel().rival.velocity)<=8.00001,"AI pursuit uses bounded controller");
 fresh();tick(1);s.duel().rival.position={1.4,0};s.duel().rival.facing={-1,0};tick(1);check(s.duel().rival_has_ball&&s.duel().lost==1&&!s.sandbox().controlled(),"rival tackle transfers possession");
 fresh();tick(1);s.duel().rival.position={-1.1,0};s.duel().rival.facing={1,0};s.duel_shield(true);tick(1);check(s.sandbox().controlled()&&Duel::protected_ball(s.state(),s.duel().rival,s.ball(),true),"shield geometry");
 tick(60,{1,0,false});check(magnitude(s.state().velocity)<=5*s.sandbox().config.possession_speed*.65+1e-6,"shield speed penalty");
 fresh();s.duel().rival.position={.9,0};s.duel().rival.facing={-1,0};s.duel().rival_has_ball=true;s.ball().reset({.25,.11,0});s.duel_tackle();tick(1);
 check(s.duel().won==1&&!s.duel().rival_has_ball&&s.sandbox().controlled(),"player tackle");
 fresh();s.duel_tackle();tick(12);check(s.duel().attempts==1&&s.duel().event==DuelEvent::Miss&&s.duel().player_cooldown>0,"missed tackle cooldown");
 s.duel_tackle();check(s.duel().attempts==1,"no tackle spam");
 fresh();s.ball().reset({3.5,.11,0});tick(1);check(s.duel().rival_has_ball&&s.duel().interceptions==1,"rival intercepts loose ball");
 fresh();s.duel().rival.position={-47.5,0};s.duel().rival.facing={-1,0};s.duel().rival_has_ball=true;s.ball().reset({-48.18,.11,0});tick(1);check(s.duel().rival_shots==1&&!s.duel().rival_has_ball&&s.ball().velocity.x<0,"AI shoots toward blue goal");
 State a,b;a.position={0,0};b.position={.3,0};a.velocity={2,0};b.velocity={-2,0};Duel::separate(a,b,s.config());
 check(magnitude(a.position-b.position)>=.69999&&dot(a.velocity-b.velocity,Vec2{1,0})<1e-8,"moving player separation");
 fresh();s.ball().reset({52.4,.11,1});s.ball().launch({20,0,0},{});tick(6);check(s.duel().blue_goals==1&&s.duel().red_goals==0,"blue goal");
 tick(60);check(s.duel().blue_goals==1,"goal counted once");s.restart_drill();check(s.duel().blue_goals==1&&s.duel().rival.position.x==4.2,"restart preserves score");
 s.ball().reset({-52.4,.11,1});s.ball().launch({-20,0,0},{});tick(6);check(s.duel().red_goals==1,"red goal");
 fresh();tick(15);s.duel_shield(true);s.duel_tackle();auto rp=s.duel().rival.position;s.pause(true);tick(120);check(magnitude(s.duel().rival.position-rp)<1e-9&&!s.duel().shield&&!s.duel().tackle_buffer,"pause cancels duel input");
 fresh();s.set_sandbox(true);tick(120);check(!s.duel().enabled&&s.sandbox().controlled(),"solo mode isolated");
 double ref=0;bool same=true;for(int fps:{30,60,120,144}){Simulation t;t.set_duel(true);for(int i=0;i<fps;++i)t.advance(1./fps,{});if(fps==30)ref=t.duel().rival.position.x;else same=same&&std::abs(ref-t.duel().rival.position.x)<1e-8;}check(same,"AI fixed timestep");
 std::cout<<n-f<<'/'<<n<<" passed\n";return f?1:0;
}
