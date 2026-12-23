#include <cmath>
#include <iostream>
#include "core/simulation.hpp"
#include "renderer/playground.hpp"
using namespace futebol;
using namespace futebol::render;
int main(){
 int n=0,f=0;auto check=[&](bool ok,const char* name){++n;if(!ok)++f;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';};
 State s;auto p=pose(s,.5);check(p.swing==0&&p.bob==0&&p.kick==0,"idle pose");
 s.velocity={5,0};s.stride=s.previous_stride=.4125;p=pose(s,1);check(p.swing>.9&&p.lift>0,"running pose");
 s.kick_ticks=12;check(pose(s,1).kick>.99,"kick follow-through");
 s.kick_ticks=0;s.previous_stride=1023.99;s.stride=1023.99;PlayerController::step(s,{1,0,false},Config{},1./120);
 check(s.stride<1024&&std::abs(s.stride-s.previous_stride)<.1,"stride wrap");
 CameraRig rig;rig.update(1.6f,3,0,0,0,0,1,0);rig.update(1.6f,3,10,0,10,0,1,.016f);check(rig.x>0&&rig.x<2,"camera damped movement");
 auto mat=rig.update(1.6f,3,10,0,10,0,1,.016f);bool finite=true;for(auto v:mat.m)finite=finite&&std::isfinite(v);check(finite,"camera finite");
 static Mesh m;Simulation sim;sim.set_team(true);build_dynamic(m,-1.2f,0,{},&sim.ball(),1,true,{1,0},{},true,true,&sim.duel(),&sim.team(),&sim.state());check(!m.overflow&&m.count>0&&m.count%3==0,"full team mesh budget");
 physics::Ball b;b.launch({10,0,0},{});check(b.launch_serial==1,"kick event");b.reset({0,1,0});b.launch({0,-12,0},{});for(int i=0;i<30;++i)b.step(1./120);check(b.impact_serial>0&&b.launch_serial==2,"impact event survives reset");
 std::cout<<n-f<<'/'<<n<<" passed\n";return f?1:0;
}
