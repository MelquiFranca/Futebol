#pragma once
#include "gameplay/player/controller.hpp"
namespace futebol::surface {
enum class Kind : unsigned { Dirt, Grass, Synthetic, Sand, Hard };
struct Profile {
 double rolling, bounce, player_grip;
 float red,green,blue, rate, ball_rate, impact, life, size, gravity, drag;
};
inline constexpr Profile profile(Kind k){
 switch(k){
 case Kind::Grass:return {.45,.55,1,.39f,.49f,.22f,2.8f,.65f,2,.48f,.055f,3.8f,2.6f};
 case Kind::Synthetic:return {.40,.58,1,.23f,.28f,.22f,1.8f,.45f,1,.40f,.038f,4.5f,2.8f};
 case Kind::Sand:return {1.15,.38,.83,.78f,.64f,.43f,12,4,6,1.0f,.16f,1.8f,2.0f};
 case Kind::Hard:return {.24,.67,1,.55f,.56f,.55f,0,0,0,.4f,.05f,3,3};
 default:return {.45,.55,.96,.70f,.49f,.30f,9,2.8f,5,1.05f,.13f,.65f,2.1f};
 }
}
inline bool contains(physics::V3 p,const futebol::Config& c){return physics::absolute(p.x)<=c.half_length+.4&&physics::absolute(p.z)<=c.half_width+.4;}
struct Particle {physics::V3 pos{},prev{},velocity{};float age=0,life=0,size=0;};
class Particles {
 unsigned seed=0x37c451u,next=0;
 float carry[11]{};
 float random(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return float(seed&65535u)/65535;}
public:
 static constexpr unsigned capacity=384;
 Particle pool[capacity]{};
 unsigned emitted=0;
 void reset(){for(auto& p:pool)p.life=0;for(auto& a:carry)a=0;seed=0x37c451u;next=emitted=0;}
 unsigned active()const{unsigned n=0;for(auto& p:pool)if(p.life>p.age)++n;return n;}
 void spawn(physics::V3 at,physics::V3 v,const Profile& s,float strength){
    auto& p=pool[next];next=(next+1)%capacity;++emitted;
    p.pos={at.x+(random()-.5)*.22,.035+random()*.045,at.z+(random()-.5)*.22};p.prev=p.pos;
    p.velocity={-v.x*.18+(random()-.5)*1.2, .35+random()*.9+strength*.18,-v.z*.18+(random()-.5)*1.2};
    p.age=0;p.life=s.life*(.65f+.55f*random());p.size=s.size*(.65f+.8f*random());
 }
 void advance(double dt,const Profile& s){
    for(auto& p:pool)if(p.life>p.age){p.prev=p.pos;p.age+=float(dt);
      p.velocity=p.velocity*physics::bound(1-s.drag*dt,0,1);p.velocity.y-=s.gravity*dt;
      p.pos=p.pos+p.velocity*dt;
      if(p.pos.y<.025){p.pos.y=.025;if(p.velocity.y<0)p.velocity.y=0;}
    }
 }
 void travel(unsigned id,physics::V3 a,physics::V3 b,physics::V3 v,float rate,const Profile& s,const futebol::Config& c){
    double distance=physics::length({b.x-a.x,0,b.z-a.z});
    if(id>=11||!contains(b,c)||distance>.8||distance<.001||rate<=0){if(id<11)carry[id]=0;return;}
    carry[id]+=float(distance)*rate;
    unsigned count=0;
    while(carry[id]>=1&&count<8){carry[id]-=1;++count;spawn(a+(b-a)*random(),v,s,float(physics::length(v)));}
 }
 void player(unsigned id, const State& p,const Profile& s,const futebol::Config& c){
    double speed=magnitude(p.velocity);if(speed<.35)return;
    travel(id,{p.previous.x,0,p.previous.z},{p.position.x,0,p.position.z},{p.velocity.x,0,p.velocity.z},s.rate,s,c);
 }
 void ball(const physics::Ball& b,unsigned before,const Profile& s,const futebol::Config& c){
    if(b.position.y<=physics::Ball::radius+.025&&b.previous.y<=physics::Ball::radius+.025)
      travel(10,b.previous,b.position,b.velocity,s.ball_rate,s,c);
    else carry[10]=0;
    if(b.ground_serial!=before&&contains(b.ground_point,c)&&s.impact>0){
      unsigned n=unsigned(physics::bound(b.ground_speed*s.impact*.45,1,14));
      for(unsigned i=0;i<n;++i)spawn(b.ground_point,b.velocity,s,float(b.ground_speed));
    }
 }
};
}
