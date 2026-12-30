#include "core/simulation.hpp"
#include <iostream>
#include <cmath>
using namespace futebol;
using namespace futebol::gameplay;
int main(){
 int n=0,f=0;auto check=[&](bool ok,const char* name){++n;if(!ok)++f;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';};
 Simulation s;auto tick=[&](int count){for(int i=0;i<count;++i)s.advance(Simulation::step,{});};
 auto fresh=[&](){s.set_match(true);s.reset();s.match().configure(30);};
 auto start=[&](){fresh();s.match_begin();tick(120);};
 fresh();tick(100);check(s.match().phase==MatchPhase::Ready&&s.match().played==0,"ready freezes clock");
 s.match_begin();check(s.match().phase==MatchPhase::Restart&&s.match().restart.kind==RestartKind::Kickoff&&s.match().restart.side==0,"first kickoff");
 tick(119);check(s.match().played==0&&s.match().phase==MatchPhase::Restart,"restart stops clock");
 tick(1);check(s.match().playing()&&s.ball().velocity.x>0,"kickoff release");
 tick(120);check(s.match().elapsed_seconds()==1,"fixed match clock");
 auto clock=s.match().played;s.pause(true);tick(120);check(s.match().played==clock,"pause stops clock");s.pause(false);
 s.match().played=3599;tick(1);check(s.match().phase==MatchPhase::Interval&&s.match().half==1,"halftime");
 auto goals=s.team().blue_goals;s.match_begin();check(s.match().half==2&&s.match().restart.side==1&&s.team().blue_goals==goals,"second kickoff preserves score");
 tick(120);s.match().played=3599;tick(1);check(s.match().phase==MatchPhase::Finished,"full time");
 clock=s.match().played;tick(120);check(s.match().played==clock,"full time freezes play");
 s.match_begin();check(s.match().half==1&&s.team().blue_goals==0&&s.match().played==0,"new match");
 const auto& c=s.config();
 auto r=Match::classify({2,.11,34.11},false,4,c);check(r.kind==RestartKind::Touchline&&r.side==1&&r.aim.z<0,"touchline last touch");
 r=Match::classify({52.61,.11,8},false,21,c);check(r.kind==RestartKind::Corner&&r.side==0,"corner after defender");
 r=Match::classify({52.61,3,0},false,4,c);check(r.kind==RestartKind::GoalKick&&r.side==1,"goal kick after attacker");
 r=Match::classify({-52.61,.11,8},false,2,c);check(r.kind==RestartKind::Corner&&r.side==1,"opposite end corner");
 start();s.team().owner=-1;s.team().last_touch=4;s.ball().reset({52.45,.11,1.8});s.ball().launch({24,0,0},{});tick(4);
 check(s.team().blue_goals==1&&s.match().restart.kind==RestartKind::Goal&&s.match().restart.side==1&&s.match().phase==MatchPhase::Restart,"goal automatic kickoff");
 tick(240);check(s.match().playing()&&s.team().blue_goals==1,"goal counted once and resumed");
 start();s.team().owner=-1;s.team().last_touch=4;s.ball().reset({0,.11,33.95});s.ball().launch({0,0,24},{});tick(4);check(s.match().phase==MatchPhase::Restart&&s.match().restart.kind==RestartKind::Touchline&&s.match().restart.side==1,"live touchline restart");
 check(magnitude(s.team().players[s.match().taker].position-s.match().restart.spot)>=.55,"kick-in taker clearance");
 tick(120);check(s.match().playing()&&s.ball().velocity.z<0,"automatic kick-in");
 tick(4);check(s.match().playing()&&s.ball().velocity.z<0,"kick-in clears taker after release");
 start();s.team().owner=4;s.team().players[4].position={-1,0};s.ball().reset({-.32,.11,0});tick(1);check(s.match().possession_ticks[0]>0,"possession statistic");
 for(int side=0;side<2;side++){
    start();
    double sign=side?-1:1;
    auto& team=s.team();
    int receiver=side*11+8;
    team.players[receiver].position={sign*44,0};
    s.match().snapshot(team,side*11+9,0);
    check(s.match().flagged[receiver],"runner beyond penultimate defender");
    s.match().snapshot(team,side*11+9,sign*46);
    check(!s.match().flagged[receiver],"behind ball at pass");
    auto call=Match::foul(side,{sign*46,2},c);
    check(call.kind==RestartKind::Penalty&&call.spot.x==sign*41.5,"penalty spot");
    check(Match::foul(side,{sign*28,2},c).kind==RestartKind::FreeKick,"outside area");
 }
 start();s.match().played=1800;
 check(s.match().official_seconds()==1350,"scaled first half");
 s.match().stopped=120;s.match().played=3600;
 check(s.match().official_seconds()==2790,"added time");
 s.set_team(true);check(!s.match().enabled&&s.team().enabled,"team practice preserved");
 s.set_match(true);s.set_sandbox(false);check(!s.match().enabled&&!s.team().enabled,"isolated lab");
 std::cout<<n-f<<'/'<<n<<" passed\n";return f?1:0;
}
