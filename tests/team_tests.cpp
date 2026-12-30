#include "core/simulation.hpp"
#include "gameplay/football/formation11.hpp"
#include <iostream>
#include <cmath>
using namespace futebol;
using namespace futebol::gameplay;
int main(){
 int n=0,f=0;auto check=[&](bool ok,const char* name){++n;if(!ok)++f;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';};
 Simulation s;auto fresh=[&](){s.set_team(true);s.reset();};auto tick=[&](int n,Input in=Input{}){for(int i=0;i<n;++i)s.advance(Simulation::step,in);};
 fresh();
 auto& squad=s.team();
 for(int i=0;i<Team::per_side;i++)squad.players[i].position={-10,0};
 squad.players[9].position={0,0};
 squad.players[1].position={6,0};squad.players[2].position={22,0};
 squad.players[3].position={37,0};squad.players[4].position={41,0};
 squad.players[5].position={1,39};
 check(squad.pass_target(9,{1,0},0)==1&&squad.pass_target(9,{1,0},.52)==2&&
       squad.pass_target(9,{1,0},1)==3,"charge selects near, medium and far inside vision");
 for(bool slide:{false,true}){
    State runner{};runner.velocity={6,0};runner.facing={1,0};
    if(slide)mark_tackle(runner,{1,0});else mark_body_contact(runner,{1,0},7,true);
    unsigned duration=runner.recovery_ticks;
    Config field;field.static_roster=false;
    for(unsigned i=0;i<duration;i++)PlayerController::step(runner,{0,1,true},field,Simulation::step);
    check(duration==(slide?126:240)&&runner.facing.x==1&&runner.position.z==0,slide?"slide holds course":"fall holds course");
    PlayerController::step(runner,{0,1,true},field,Simulation::step);
    check(runner.velocity.z>0,"recovery returns control");
 }
 fresh();tick(1);s.football_action(Action::PassBegin);tick(54);
 check(s.sandbox().power==.5&&s.sandbox().passes==0,"hold pass");
 s.football_action(Action::PassRelease);tick(11);
 check(s.sandbox().passes==1&&s.sandbox().last_power==.5,"release once at half power");
 bool validFormation=true;
 for(int i=0;i<Formation11::per_side;++i){
    auto home=Formation11::home(i,false,s.config()),away=Formation11::home(i,true,s.config());
    validFormation &= home.x==-away.x && home.z==-away.z
        && std::abs(home.x)<s.config().half_length && std::abs(home.z)<s.config().half_width;
    for(int j=0;j<i;++j)validFormation &= magnitude(home-Formation11::home(j,false,s.config()))>1.;
 }
 check(validFormation,"11 distinct mirrored tactical slots inside pitch");
 fresh();check(s.team().active==Team::striker&&s.team().players[0].position.x< -15&&s.team().players[Team::per_side].position.x>15,"roster and keepers");
 tick(1);check(s.team().owner==Team::striker&&s.sandbox().controlled(),"initial possession");
 auto p=s.team().players[2].position;tick(120);check(magnitude(s.team().players[2].position-p)>.1,"off-ball movement");
 fresh();s.team_switch();check(s.team().active!=4&&s.team().switches==1,"manual switching");
 fresh();s.team().formation=Formation::Attacking;auto a=s.team().home(2,s.config());s.team().formation=Formation::Defensive;auto d=s.team().home(2,s.config());check(a.x>d.x,"formation shifts");s.team().formation=Formation::Balanced;
 fresh();tick(1);s.team().players[Team::striker].facing={-1,0};s.football_action(Action::Pass);tick(11);check(s.team().owner==-1&&s.team().receiver>=0&&s.team().receiver<Team::per_side,"pass chooses teammate");
 fresh();s.team().owner=-1;s.team().receiver=2;s.team().last_passer=Team::striker;auto q=s.team().players[2].position;s.ball().reset({q.x+.3,.11,q.z});tick(1);check(s.team().owner==2&&s.team().active==2&&s.team().completed==1,"reception and auto selection");
 fresh();s.team().auto_select=false;s.team().receiver=2;s.team().last_passer=Team::striker;q=s.team().players[2].position;s.ball().reset({q.x+.3,.11,q.z});tick(1);check(s.team().owner==2&&s.team().active==Team::striker,"manual selection option");s.team().auto_select=true;
 fresh();s.team().last_passer=Team::striker;q=s.team().players[21].position;s.ball().reset({q.x-.25,.11,q.z});tick(1);check(s.team().owner==21&&s.team().interceptions==1,"opponent interception");
 fresh();q=s.team().players[0].position;s.ball().reset({q.x+.4,.8,q.z});s.ball().velocity={-9,0,0};tick(1);check(s.team().owner==0&&s.team().saves==1,"keeper low save");
 fresh();s.team().owner=20;s.team().players[20].position={0,0};s.team().players[Team::striker].position={-.9,0};s.team().players[Team::striker].facing={1,0};s.ball().reset({-.25,.11,0});s.duel_tackle();tick(1);check(s.team().owner==Team::striker&&s.team().tackles==1,"human tackle");
 fresh();s.ball().reset({52.4,.11,1});s.ball().launch({20,0,0},{});tick(6);check(s.team().blue_goals==1&&s.team().red_goals==0,"goal direction");
 tick(30);check(s.team().blue_goals==1,"goal once");s.restart_drill();check(s.team().blue_goals==1&&s.team().active==Team::striker,"restart score");
 fresh();s.ball().reset({-52.4,.11,1});s.ball().launch({-20,0,0},{});tick(6);check(s.team().red_goals==1,"red goal");
 fresh();tick(30);auto old=s.team().players[21].position;s.pause(true);tick(120);check(magnitude(s.team().players[21].position-old)<1e-9,"pause freezes team");
 fresh();s.set_duel(true);check(!s.team().enabled&&s.duel().enabled,"duel isolated");
 fresh();s.set_sandbox(false);check(!s.team().enabled&&!s.sandbox().enabled,"lab isolated");
 double ref=0;bool same=true;for(int fps:{30,60,120,144}){Simulation t;t.set_team(true);for(int i=0;i<fps;++i)t.advance(1./fps,{});if(fps==30)ref=t.team().players[21].position.x;else same=same&&std::abs(ref-t.team().players[21].position.x)<1e-8;}check(same,"fixed step collective AI");
 for(auto action:{Action::Pass,Action::Lob}){
     fresh();tick(1);tick(20,{1,0,true});int active=s.team().active;auto before=s.team().players[active].position;
     check(s.team().owner==active&&magnitude(s.team().players[active].velocity)>2,"team moving action precondition");
     s.football_action(action);tick(action==Action::Pass?11:15,{1,0,true});
     check(s.team().passes_by_side[0]==1&&s.team().owner==-1&&s.team().players[active].position.x>before.x&&physics::length(s.ball().velocity)>5&&(action==Action::Pass||s.ball().velocity.y>5),action==Action::Pass?"team moving pass":"team moving lob");
 }
 // The passer may be between the ball and a backwards pass target.
 fresh();auto& t=s.team();t.owner=t.active=Team::striker;t.players[Team::striker].position={0,0};t.players[Team::striker].facing={-1,0};s.ball().reset({.2,.11,0});
 auto cfg=s.sandbox().config;cfg.pass_assist=0;s.sandbox().configure(cfg);
 t.kick(Team::striker,Action::Pass,s.sandbox(),s.ball(),s.config());tick(13);
 check(t.release_player==Team::striker&&t.release_ticks>0&&s.ball().velocity.x< -5,"pass clears own collision capsule");
 // Compare both tactical plans at the same game state without moving any athlete.
 fresh();t.formation=Formation::Balanced;t.configure_tactics(0,{});t.configure_tactics(1,{});
 bool shapes=true;
 for(auto shape:{Shape11::F433,Shape11::F442,Shape11::F4231,Shape11::F352}){
     for(int i=0;i<Team::per_side;++i){
         auto h=Formation11::home(i,false,s.config(),shape),a=Formation11::home(i,true,s.config(),shape);
         shapes &= h.x==-a.x&&h.z==-a.z;
         for(int j=0;j<i;++j)shapes &= magnitude(h-Formation11::home(j,false,s.config(),shape))>1.;
     }
 }
 check(shapes,"four mirrored formations");
 auto red=t.home(16,s.config());
 t.configure_tactics(0,{Shape11::F442,1,0,.5,.5,.5});
 check(t.position_role(10)==PositionRole::Striker&&magnitude(t.home(16,s.config())-red)<1e-9,"independent team plans and roles");
 t.configure_tactics(0,{Shape11::F4231,1,0,.5,.5,.5});
 check(t.position_role(5)==PositionRole::Holding&&t.position_role(10)==PositionRole::Midfield,"double pivot and attacking midfielder");
 t.owner=Team::striker;s.ball().reset({0,.11,0});
 t.configure_tactics(0,{Shape11::F433,.65,-.5,.2,.8,.2});t.plan(s.ball(),s.config());
 auto narrow=t.targets[1];auto deep=t.home(2,s.config());
 t.configure_tactics(0,{Shape11::F433,1.2,.5,.8,.2,.8});t.plan(s.ball(),s.config());
 check(std::abs(t.targets[1].z)>std::abs(narrow.z)&&t.home(2,s.config()).x>deep.x,"width and depth affect tactical targets");
 auto beforePlan=t.players[2].position;auto oldOwner=t.owner;auto oldGoals=t.blue_goals;
 t.configure_tactics(0,{Shape11::F442,5,5,-1,2,2});
 check(t.plans[0].width==1.2&&t.plans[0].depth==1&&t.plans[0].pressure==0&&t.plans[0].compactness==1&&t.plans[0].transition==1,"tactical bounds");
 check(magnitude(t.players[2].position-beforePlan)<1e-9&&t.owner==oldOwner&&t.blue_goals==oldGoals&&t.decision==0,"live replan preserves game state");
 t.configure_tactics(1,{Shape11::F433,1,0,.1,1,.5});t.plan(s.ball(),s.config());
 auto compact=std::abs(t.targets[15].z);
 t.configure_tactics(1,{Shape11::F433,1,0,.1,0,.5});t.plan(s.ball(),s.config());
 check(std::abs(t.targets[15].z)>compact,"defensive compactness changes lateral spacing");
 t.configure_tactics(0,{});t.configure_tactics(1,{});
 std::cout<<n-f<<'/'<<n<<" passed\n";return f?1:0;
}
