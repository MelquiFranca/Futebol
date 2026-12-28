#include "physics/ball.hpp"
#include "core/simulation.hpp"
#include <cmath>
#include <iostream>
using namespace futebol::physics;
int main(){
 int n=0,f=0;auto check=[&](bool b,const char* name){++n;if(!b)++f;std::cout<<(b?"PASS ":"FAIL ")<<name<<'\n';};
 auto close=[](double a,double b,double e=1e-6){return std::abs(a-b)<e;};
 constexpr double dt=1./120.;
 Ball b;for(int i=0;i<240;++i)b.step(dt);check(b.grounded&&close(b.position.y,Ball::radius)&&close(length(b.velocity),0),"rest stability");
 b.kick({12,.1,0});check(b.spin.z<0&&b.spin.y==0,"forward rotation on a low pass");
 b.kick({0,7,10});check(b.spin.x<0&&b.spin.z==0,"backspin follows loft and shot direction");
 b.launch({10,0,0},{});check(close(b.velocity.x,10),"impulse conversion");
 b.configure({9.81,.55,0,0,0,0,.72});b.reset({0,10,0});for(int i=0;i<60;++i)b.step(dt);check(close(b.velocity.y,-4.905)&&close(b.position.y,10-9.81*dt*dt*60*61/2),"semi-implicit free fall");
 b.reset({0,1,0});b.launch({0,-12,0},{});b.step(dt);for(int i=0;i<20&&b.contacts==0;++i)b.step(dt);check(b.contacts>0&&b.velocity.y>0&&b.position.y>=Ball::radius,"ground CCD and rebound");
 b.configure({9.81,.55,1,0,0,0,.72});b.reset();b.launch({3,0,0},{});for(int i=0;i<480;++i)b.step(dt);check(close(length(b.velocity),0)&&b.grounded,"rolling stops");
 b.configure({9.81,.55,0,.015,0,0,.72});b.reset();b.launch({20,10,0},{});for(int i=0;i<60;++i)b.step(dt);check(b.velocity.x<20&&b.velocity.x>0,"air drag");
 b.configure({0,.55,0,0,.004,0,.72});b.reset({0,2,0});b.launch({20,0,0},{0,30,0});for(int i=0;i<60;++i)b.step(dt);double a=b.position.z;b.reset({0,2,0});b.launch({20,0,0},{0,-30,0});for(int i=0;i<60;++i)b.step(dt);check(a<-.1&&b.position.z>.1&&close(a,-b.position.z),"Magnus opposite spin");
 b.configure({0,.55,0,0,0,1,.72});b.reset({0,2,0});b.launch({10,0,0},{0,30,0});for(int i=0;i<120;++i)b.step(dt);check(b.spin.y<30&&b.spin.y>0,"spin decay");
 b.configure({0,.55,0,0,0,0,.72});b.reset({52.1,1,3.715});b.launch({40,0,0},{});for(int i=0;i<3;++i)b.step(dt);check(b.contacts>0&&b.velocity.x<0&&b.position.x<52.5,"swept post collision");
 b.reset({52.1,2.495,0});b.launch({40,0,0},{});for(int i=0;i<3;++i)b.step(dt);check(b.contacts>0&&b.velocity.x<0,"swept crossbar collision");
 b.reset({52.1,1,0});b.launch({40,0,0},{});for(int i=0;i<4;++i)b.step(dt);check(b.contacts==0&&b.position.x>52.5,"open goal mouth");
 b.reset();b.launch({10,0,0},{});for(int i=0;i<60;++i)b.step(dt);check(b.trail_count>2&&b.trail_count<=Ball::trail_capacity,"trajectory sampling");
 b.reset();check(b.trail_count==1&&close(b.position.x,2)&&close(length(b.velocity),0),"reset");
 // Compare oblique contact with and without tangential friction.
 const V3 incoming{8,-4,0};
 const auto smooth=Ball::after_contact(incoming,{0,1,0},.5,0);
 const auto rough=Ball::after_contact(incoming,{0,1,0},.5,.30);
 check(close(smooth.x,8)&&close(rough.x,6.2)&&close(rough.y,2),
       "impact friction removes tangential speed without altering restitution");
 const auto glancing=Ball::after_contact({10,0,5},{-1,0,0},.72,.19);
 check(glancing.x<0&&glancing.z<5&&length(glancing)<length({10,0,5}),
       "post impact dissipates normal and tangential motion");
 b.configure({0,.55,0,0,.004,0,.72});b.reset({0,2,0});
 b.launch({10,0,0},{0,25,0});for(int i=0;i<120;++i)b.step(dt);
 check(close(length(b.velocity),10,1e-5)&&b.position.z<-.1,"Magnus redirects without adding speed");
 double stop[2]{};
 for(int i=0;i<2;++i){
  futebol::Simulation sim;
  sim.set_surface(i?futebol::surface::Kind::Synthetic:futebol::surface::Kind::Grass);
  sim.ball().reset({0,Ball::radius,0});sim.ball().launch({8,0,0},{});
  for(int j=0;j<1440;++j)sim.advance(dt,{});
  stop[i]=sim.ball().position.x;
  check(sim.ball().grounded&&close(length(sim.ball().velocity),0)&&stop[i]>10&&stop[i]<40,
        "a free ball comes to rest under the pitch profile");
  for(int j=0;j<120;++j)sim.advance(dt,{});
  check(close(sim.ball().position.x,stop[i]),"resting ball does not creep");
 }
 check(stop[1]>stop[0]+3,"synthetic turf rolls farther than natural grass");
 // A quarter turn advances the panels by one quarter of the circumference.
 b.configure({0,.55,0,0,0,0,.72});b.reset({0,Ball::radius,0});
 b.launch({3.141592653589793*Ball::radius/(2*dt),0,0},{});
 b.step(dt);
 auto panel=b.visual_rotation(1).rotate({1,0,0});
 auto halfway=b.visual_rotation(.5).rotate({1,0,0});
 check(close(panel.y,-1,.0002)&&std::abs(panel.x)<.0002&&
       close(halfway.x,.70710678,.0002),"ground orientation follows traveled arc and interpolates");
 b.reset({0,2,0});b.launch({0,0,0},{0,12,0});b.step(dt);
 check(b.visual_rotation(1).rotate({1,0,0}).z<-.09,"airborne orientation follows spin");
 b.reset();
 check(close(b.visual_rotation(1).rotate({1,0,0}).x,1),"ball reset clears orientation");
 bool same=true;double expected=0;for(int fps:{30,60,120,144}){futebol::Simulation s;s.ball().launch({12,8,0},{0,20,0});for(int i=0;i<fps;++i)s.advance(1./fps,{});if(fps==30)expected=s.ball().position.x;else same=same&&close(expected,s.ball().position.x);}
 check(same,"ball simulation independent of render FPS");
 futebol::Simulation s;s.ball().launch({10,5,0},{});s.pause(true);auto p=s.ball().position;s.advance(.1,{});check(close(s.ball().position.x,p.x),"pause freezes ball");
 std::cout<<n-f<<'/'<<n<<" passed\n";return f?1:0;
}
