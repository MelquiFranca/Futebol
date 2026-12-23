#include "core/simulation.hpp"
#include <cmath>
#include <iostream>
using namespace futebol;
int main(){
 int n=0,f=0;auto check=[&](bool ok,const char* name){++n;if(!ok)++f;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';};
 auto close=[](double a,double b,double e=1e-7){return std::abs(a-b)<e;};
 constexpr auto dt=Simulation::step;Simulation s;auto tick=[&](int count,Input in){for(int i=0;i<count;++i)s.advance(dt,in);};
 tick(1,{1,0,false});check(close(s.state().velocity.x,20*dt)&&close(s.state().position.x,20*dt*dt),"acceleration from rest");
 tick(29,{1,0,false});check(close(magnitude(s.state().velocity),5),"normal speed cap");
 tick(30,{});check(close(magnitude(s.state().velocity),0),"braking stops");
 auto p=s.state().position;tick(120,{});check(close(s.state().position.x,p.x),"no drift at rest");
 s.reset();tick(48,{1,0,true});check(close(magnitude(s.state().velocity),8),"sprint cap");tick(40,{1,0,false});check(close(magnitude(s.state().velocity),5),"sprint release");
 s.reset();tick(30,{1,0,false});tick(1,{-1,0,false});check(s.state().velocity.x>0&&s.state().velocity.x<5&&s.state().facing.x>0,"reversal inertia");
// Reversal uses agility until velocity crosses zero, then normal acceleration.
// 19 ticks at 32 m/s² plus 30 ticks at 20 m/s² reach -5 m/s.
 tick(18,{-1,0,false});bool reversed=close(s.state().velocity.x,-1.0/15.0);
 tick(29,{-1,0,false});bool approaching=close(s.state().velocity.x,-4.9)&&s.state().facing.x<-.999;
 tick(1,{-1,0,false});check(reversed&&approaching&&close(s.state().velocity.x,-5)&&s.state().facing.x<-.999,"reversal completion");
 s.reset();tick(1,{0,1,false});check(s.state().facing.x>.99&&s.state().facing.z>0&&close(magnitude(s.state().facing),1),"bounded rotation");
 s.reset();tick(1,{0,1,true});check(s.state().facing.z<.08,"sprint turning reduced");
 s.reset();tick(90,{.5,0,false});check(close(magnitude(s.state().velocity),1.25),"quadratic analog response");
 s.reset();tick(90,{1,1,false});check(close(magnitude(s.state().velocity),5),"diagonal speed cap");
 s.reset();tick(600,{1,0,true});check(s.state().contacts>0&&s.state().position.x<=17.3001&&std::abs(s.state().velocity.x)<1e-7,"keeper collision");
 tick(120,{0,1,false});check(s.state().position.z>1&&magnitude(s.state().velocity)>0,"slide away from contact");
 s.reset();tick(600,{0,-1,true});check(close(s.state().position.z,-11.65)&&close(s.state().velocity.z,0),"field boundary");
 State fast;Config c;fast.position={16,0};fast.velocity={60,0};PlayerController::move(fast,c,.05);check(fast.contacts>0&&fast.position.x<17.31,"swept circle high speed");
 s.reset();tick(20,{1,1,false});auto old=s.state().position;s.pause(true);tick(20,{0,-1,true});check(close(s.state().position.x,old.x)&&close(s.state().position.z,old.z),"pause preserves player");
 s.reset();check(close(magnitude(s.state().velocity),0)&&close(s.state().facing.x,1)&&s.state().contacts==0,"reset motion");
 double reference=0;bool same=true;for(int fps:{30,60,120,144}){Simulation sim;for(int i=0;i<fps;++i)sim.advance(1./fps,{1,0,false});if(fps==30)reference=sim.state().position.x;else same=same&&close(reference,sim.state().position.x);}check(same,"FPS independence");
 std::cout<<n-f<<'/'<<n<<" passed\n";return f?1:0;
}
