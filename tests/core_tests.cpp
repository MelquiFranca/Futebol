#include "core/simulation.hpp"
#include <cmath>
#include <iostream>
#include <limits>
using futebol::Simulation;
int main(){int failures=0, count=0;auto test=[&](bool ok,const char* name){++count;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';if(!ok)++failures;};auto near=[](double a,double b){return std::abs(a-b)<1e-8;};
for(int fps:{30,60,120,144}){Simulation s;for(int i=0;i<fps;++i)s.advance(1.0/fps,{1,0,false});test(s.state().ticks==120&&near(s.state().position.x,5-5*29/240.0),fps==30?"30 FPS":fps==60?"60 FPS":fps==120?"120 FPS":"144 FPS");}
Simulation s;s.advance(Simulation::step/2,{1,0,false});test(s.state().ticks==0&&near(s.alpha(),.5),"accumulator");s.advance(Simulation::step/2,{1,0,false});test(s.state().ticks==1&&near(s.interpolated().x,0),"interpolation boundary");s.advance(Simulation::step/2,{});test(near(s.interpolated().x,10*Simulation::step*Simulation::step),"interpolation midpoint");
s.reset();for(int i=0;i<120;++i)s.advance(Simulation::step,{1,1,false});test(near(std::hypot(s.state().position.x,s.state().position.z),5-5*29/240.0),"diagonal normalized");
s.reset();for(int i=0;i<120;++i)s.advance(Simulation::step,{1,0,true});test(near(s.state().position.x,8-8*47/240.0),"sprint");
s.pause(true);auto old=s.state().ticks;s.advance(10,{1,0,false});test(s.state().ticks==old&&near(s.alpha(),0),"pause");s.pause(false);s.advance(Simulation::step,{});test(s.state().ticks==old+1,"resume");
s.reset();test(s.advance(1,{})==8&&s.dropped()==22&&near(s.discarded_seconds(),1-8*Simulation::step),"overload cap and discarded time");test(s.alpha()>=0&&s.alpha()<1,"alpha range");
s.reset();auto boundary=s.config();boundary.collisions=false;s.configure(boundary);for(int i=0;i<1000;++i)s.advance(Simulation::step,{1,-1,true});test(near(s.state().position.x,19.65)&&near(s.state().position.z,-11.65),"bounds");
s.reset();s.configure({3,2,20,12});for(int i=0;i<120;++i)s.advance(Simulation::step,{1,0,true});test(near(s.state().position.x,6-6*35/240.0),"configuration");
s.reset();test(s.state().ticks==0&&s.dropped()==0&&near(s.state().position.x,0)&&!s.paused(),"reset");test(s.advance(-1,{})==0&&s.advance(std::numeric_limits<double>::quiet_NaN(),{})==0,"invalid time");s.advance(Simulation::step,{std::numeric_limits<double>::quiet_NaN(),0,false});test(near(s.state().position.x,0),"invalid input");std::cout<<count-failures<<'/'<<count<<" passed\n";return failures?1:0;}
