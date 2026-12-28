#pragma once
#include "gameplay/player/controller.hpp"
namespace futebol::surface {
enum class Kind : unsigned { Dirt, Grass, Synthetic, Mixed, GrassCross, GrassDiagonal, GrassChecker, GrassUniform, GrassCircular, Count };
struct Profile {
 double rolling, bounce, player_grip;
 float red,green,blue, rate, ball_rate, impact, life, size, gravity, drag;
 bool vegetation=false;
 double ball_friction=.23;
};
inline constexpr Profile profile(Kind k){
 switch(k){
 case Kind::Mixed:case Kind::GrassCross:case Kind::GrassDiagonal:case Kind::GrassChecker:case Kind::GrassCircular:case Kind::GrassUniform:case Kind::Grass:return {1.10,.48,1,.43f,.58f,.24f,4.5f,2.0f,3.0f,.32f,.065f,3.8f,4.5f,true,.29};
 case Kind::Synthetic:return {.76,.58,1,.23f,.28f,.22f,1.4f,.35f,1,.25f,.038f,4.5f,4.5f,false,.20};
 default:return {.90,.50,.96,.70f,.49f,.30f,5,1.8f,2.5f,.28f,.17f,1.2f,5.0f};
 }
}
inline bool contains(physics::V3 p,const futebol::Config& c){return physics::absolute(p.x)<=c.half_length+.4&&physics::absolute(p.z)<=c.half_width+.4;}
// Continuous seeded value noise, shared by contact classification and contour mesh.
inline float patch_hash(int x,int z){unsigned h=unsigned(x)*73856093u^unsigned(z)*19349663u^0x8d712a3u;h^=h>>13;h*=1274126177u;h^=h>>16;return float(h&65535u)/65535.f;}
inline int patch_floor(float x){int i=int(x);return x<i?i-1:i;}
inline float patch_noise(float x,float z){int i=patch_floor(x),j=patch_floor(z);float u=x-i,v=z-j;u=u*u*(3-2*u);v=v*v*(3-2*v);float a=patch_hash(i,j),b=patch_hash(i+1,j),c=patch_hash(i,j+1),d=patch_hash(i+1,j+1);return (a+(b-a)*u)*(1-v)+(c+(d-c)*u)*v;}
inline float patch_score(float x,float z){
 float ax=x<0?-x:x;
 float wear=float(physics::bound(1-(1-ax)*(1-ax)*35-z*z*7,0,1))*.22f+float(physics::bound(1-(x*x+z*z)*18,0,1))*.20f;
 return .56f*patch_noise(x*4+8,z*3+9)+.29f*patch_noise(x*9+21,z*7+17)+.15f*patch_noise(x*19+41,z*15+32)+wear-.57f;
}
inline float patch_vertex(int i,int j){return patch_score(-1+2.f*i/40,-1+2.f*j/24);}
inline Kind cell_kind(Kind k,int i,int j){if(k!=Kind::Mixed)return k;return patch_score(-1+2.f*(i+.5f)/40,-1+2.f*(j+.5f)/24)>=0?Kind::Dirt:Kind::Grass;}
inline Kind at(Kind k,physics::V3 p,const Config& c){
 if(k!=Kind::Mixed)return k;
 float x=float(physics::bound((p.x/c.half_length+1)*20,0,40)),z=float(physics::bound((p.z/c.half_width+1)*12,0,24));
 int i=x>=40?39:int(x),j=z>=24?23:int(z);float u=x-i,v=z-j;
 float a=patch_vertex(i,j),b=patch_vertex(i,j+1),cc=patch_vertex(i+1,j+1),d=patch_vertex(i+1,j);
 float score=v>=u?a*(1-v)+b*(v-u)+cc*u:a*(1-u)+cc*v+d*(u-v);
 return score>=0?Kind::Dirt:Kind::Grass;
}
struct Particle {physics::V3 pos{},prev{},velocity{};float age=0,life=0,size=0;Profile material{};float angle=0;bool fragment=false;};
class Particles {
 unsigned seed=0x37c451u,next=0;
 float carry[23]{};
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
    p.material=s;p.fragment=s.vegetation||random()<.22f;p.angle=random()*6.2831853f;if(s.vegetation&&random()<.22f){p.material.red=.53f;p.material.green=.38f;p.material.blue=.23f;}double speed=physics::length({v.x,0,v.z});double drift=speed>0?physics::bound(speed*.10,0,.65)/speed:0;
    p.velocity={-v.x*drift+(random()-.5)*1.5,.18+random()*.38+physics::bound(strength*.035,0,.25),-v.z*drift+(random()-.5)*1.5};
    p.age=0;p.life=s.life*(.65f+.55f*random());p.size=s.size*(.65f+.8f*random());if(p.fragment&&!s.vegetation){p.size*=.35f;p.material.gravity=4.5f;}if(s.vegetation)p.velocity.y+=.28;
 }
 void advance(double dt,const Profile& s){
    for(auto& p:pool)if(p.life>p.age){p.prev=p.pos;p.age+=float(dt);
      p.velocity=p.velocity*physics::bound(1-p.material.drag*dt,0,1);p.velocity.y-=p.material.gravity*dt;
      p.pos=p.pos+p.velocity*dt;
      if(p.pos.y<.025){p.pos.y=.025;if(p.velocity.y<0)p.velocity.y=0;}
    }
 }
 void travel(unsigned id,physics::V3 a,physics::V3 b,physics::V3 v,float rate,Kind kind,bool /*ball_contact*/,const futebol::Config& c){
    double distance=physics::length({b.x-a.x,0,b.z-a.z});
    if(id>=23||!contains(b,c)||distance>.8||distance<.001||rate<=0){if(id<23)carry[id]=0;return;}
    carry[id]+=float(distance)*rate;
    unsigned count=0;
    while(carry[id]>=1&&count<8){carry[id]-=1;++count;auto point=a+(b-a)*random();auto local=profile(at(kind,point,c));spawn(point,v,local,float(physics::length(v)));}
 }
 void player(unsigned id, const State& p,Kind kind,const futebol::Config& c){
    auto s=profile(at(kind,{p.position.x,0,p.position.z},c));
    double speed=magnitude(p.velocity);if(speed<.35)return;
    travel(id,{p.previous.x,0,p.previous.z},{p.position.x,0,p.position.z},{p.velocity.x,0,p.velocity.z},s.rate,kind,false,c);
 }
 void ball(const physics::Ball& b,unsigned before,Kind kind,const futebol::Config& c){
    auto s=profile(at(kind,b.position,c));
    if(b.position.y<=physics::Ball::radius+.025&&b.previous.y<=physics::Ball::radius+.025)
      travel(22,b.previous,b.position,b.velocity,s.ball_rate,kind,true,c);
    else carry[22]=0;
    s=profile(at(kind,b.ground_point,c));if(b.ground_serial!=before&&contains(b.ground_point,c)&&s.impact>0){
      unsigned n=unsigned(physics::bound(b.ground_speed*s.impact*.35,1,6));
      for(unsigned i=0;i<n;++i)spawn(b.ground_point,b.velocity,s,float(b.ground_speed));
    }
 }
};
}
