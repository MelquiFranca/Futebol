#include "core/simulation.hpp"
#include "platform/preferences.hpp"
#include <chrono>
#include <cmath>
#include <iostream>
#include <sstream>
using namespace futebol;
using namespace futebol::gameplay;
int main(){
 int n=0,f=0;auto check=[&](bool ok,const char* name){++n;if(!ok)++f;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';};
 Preferences p;p.camera=2;p.duration=60;p.sound=false;p.zoom=1.2;p.automatic=false;p.formation=2;
 std::stringstream serialized;p.write(serialized);auto q=Preferences::read(serialized);
 check(q.camera==2&&q.duration==60&&!q.sound&&q.zoom==1.2&&!q.automatic&&q.formation==2,"preferences round trip");
 std::stringstream broken("camera=900\nduration=-1\nzoom=nan\nformation=broken\ndifficulty=2\nunknown=42\n");
 q=Preferences::read(broken);check(q.camera==4&&q.duration==30&&q.zoom==1&&q.formation==0&&q.difficulty==2,"invalid settings fallback");
 std::stringstream empty;check(Preferences::read(empty).duration==180,"missing settings defaults");
 auto start=std::chrono::steady_clock::now();
 unsigned total=0;
 for(int run=0;run<3;++run){
    Simulation s;s.set_match(true);s.match().configure(30);s.team().formation=static_cast<Formation>(run);s.match_begin();
    bool valid=true,saw_interval=false;unsigned steps=0,previous_clock=0,previous_half=1,previous_blue=0,previous_red=0;
    for(;steps<30000&&s.match().phase!=MatchPhase::Finished;++steps){
        if(s.match().phase==MatchPhase::Interval){saw_interval=true;s.match_begin();}
        unsigned pattern=(steps/96+unsigned(run))%4;
        Input in=pattern==0?Input{1,0,true}:pattern==1?Input{0,1,false}:pattern==2?Input{-1,0,false}:Input{0,-1,false};
        if(steps%113==0)s.football_action(Action::Pass);
        if(steps%197==0)s.football_action(Action::Lob);
        if(steps%251==0)s.duel_tackle();
        if(steps%307==0)s.team_switch();
        if(steps%389==0)s.football_action(Action::ShootBegin);
        if(steps%389==24)s.football_action(Action::ShootRelease);
        s.advance(Simulation::step,in);
        auto& b=s.ball();auto& t=s.team();auto& m=s.match();
        valid=valid&&std::isfinite(b.position.x)&&std::isfinite(b.position.y)&&std::isfinite(b.position.z)
          &&b.position.y>=physics::Ball::radius-1e-6&&physics::length(b.velocity)<=50.001
          &&t.owner>=-1&&t.owner<Team::count&&t.active>=0&&t.active<Team::per_side&&t.receiver>=-1&&t.receiver<Team::count
          &&m.played<=3600&&t.blue_goals>=previous_blue&&t.red_goals>=previous_red
          &&(m.half!=previous_half||m.played>=previous_clock);
        for(auto& a:t.players)valid=valid&&std::isfinite(a.position.x)&&std::isfinite(a.position.z)
          &&std::abs(a.position.x)<=s.config().half_length+1e-6&&std::abs(a.position.z)<=s.config().half_width+1e-6
          &&magnitude(a.velocity)<=16;
        previous_clock=m.played;previous_half=m.half;previous_blue=t.blue_goals;previous_red=t.red_goals;
        if(!valid)break;
    }
    total+=steps;
    check(valid&&saw_interval&&s.match().phase==MatchPhase::Finished&&s.match().half==2&&s.match().played==3600,"complete match stress, formation");
    check(s.match().possession_ticks[0]+s.match().possession_ticks[1]<=7200,"possession accounting");
    s.match_begin();check(s.match().half==1&&s.team().blue_goals==0&&s.team().red_goals==0,"replay clean state");
 }
 double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 std::cout<<"Headless benchmark: "<<total<<" ticks in "<<ms<<" ms (runner only; not GPU FPS)\n";
 std::cout<<n-f<<'/'<<n<<" passed\n";return f?1:0;
}
