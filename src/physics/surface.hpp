#pragma once
#include "gameplay/player/controller.hpp"
namespace futebol::surface {
enum class Kind : unsigned { Dirt, Grass, Synthetic, Mixed, GrassCross, GrassDiagonal, GrassChecker, GrassUniform, GrassCircular, Count };
struct Profile {
 double rolling, bounce, player_grip;
 float red,green,blue, rate, ball_rate, impact, life, size, gravity, drag;
};
inline constexpr Profile profile(Kind k){
 switch(k){
 case Kind::Mixed:case Kind::GrassCross:case Kind::GrassDiagonal:case Kind::GrassChecker:case Kind::GrassCircular:case Kind::GrassUniform:case Kind::Grass:return {.45,.55,1,.39f,.49f,.22f,2.0f,.5f,1.5f,.28f,.055f,3.8f,4.5f};
 case Kind::Synthetic:return {.40,.58,1,.23f,.28f,.22f,1.4f,.35f,1,.25f,.038f,4.5f,4.5f};
 default:return {.45,.55,.96,.70f,.49f,.30f,5,1.8f,2.5f,.28f,.17f,1.2f,5.0f};
 }
}
inline bool contains(physics::V3 p,const futebol::Config& c){return physics::absolute(p.x)<=c.half_length+.4&&physics::absolute(p.z)<=c.half_width+.4;}
// Same normalized cell classification for field mesh and contact emitters.
inline Kind cell_kind(Kind k,int i,int j){if(k!=Kind::Mixed)return k;float x=(i+.5f)/20-1,z=(j+.5f)/12-1;float ax=x<0?-x:x;unsigned hash=unsigned(i/3+1)*73856093u^unsigned(j/3+1)*19349663u;hash^=hash>>13;hash*=1274126177u;return ((ax>.78f&&z*z<.15f)||(x*x+z*z<.065f)||(hash%100<32))?Kind::Dirt:Kind::Grass;}
inline Kind at(Kind k,physics::V3 p,const Config& c){int i=int(physics::bound((p.x/c.half_length+1)*20,0,39)),j=int(physics::bound((p.z/c.half_width+1)*12,0,23));return cell_kind(k,i,j);}
struct Particle {physics::V3 pos{},prev{},velocity{};float age=0,life=0,size=0;Profile material{};};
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
    p.material=s;double speed=physics::length({v.x,0,v.z});double drift=speed>0?physics::bound(speed*.10,0,.65)/speed:0;
    p.velocity={-v.x*drift+(random()-.5)*1.5,.18+random()*.38+physics::bound(strength*.035,0,.25),-v.z*drift+(random()-.5)*1.5};
    p.age=0;p.life=s.life*(.65f+.55f*random());p.size=s.size*(.65f+.8f*random());
 }
 void advance(double dt,const Profile& s){
    for(auto& p:pool)if(p.life>p.age){p.prev=p.pos;p.age+=float(dt);
      p.velocity=p.velocity*physics::bound(1-p.material.drag*dt,0,1);p.velocity.y-=p.material.gravity*dt;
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
 void player(unsigned id, const State& p,Kind kind,const futebol::Config& c){
    auto s=profile(at(kind,{p.position.x,0,p.position.z},c));
    double speed=magnitude(p.velocity);if(speed<.35)return;
    travel(id,{p.previous.x,0,p.previous.z},{p.position.x,0,p.position.z},{p.velocity.x,0,p.velocity.z},s.rate,s,c);
 }
 void ball(const physics::Ball& b,unsigned before,Kind kind,const futebol::Config& c){
    auto s=profile(at(kind,b.position,c));
    if(b.position.y<=physics::Ball::radius+.025&&b.previous.y<=physics::Ball::radius+.025)
      travel(10,b.previous,b.position,b.velocity,s.ball_rate,s,c);
    else carry[10]=0;
    s=profile(at(kind,b.ground_point,c));if(b.ground_serial!=before&&contains(b.ground_point,c)&&s.impact>0){
      unsigned n=unsigned(physics::bound(b.ground_speed*s.impact*.35,1,6));
      for(unsigned i=0;i<n;++i)spawn(b.ground_point,b.velocity,s,float(b.ground_speed));
    }
 }
};
}
