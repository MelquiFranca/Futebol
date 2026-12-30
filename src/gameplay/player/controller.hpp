#pragma once
#include "physics/ball.hpp"
namespace futebol {
struct Vec2 { double x{},z{}; };
inline Vec2 operator+(Vec2 a,Vec2 b){return {a.x+b.x,a.z+b.z};}
inline Vec2 operator-(Vec2 a,Vec2 b){return {a.x-b.x,a.z-b.z};}
inline Vec2 operator*(Vec2 a,double s){return {a.x*s,a.z*s};}
inline double dot(Vec2 a,Vec2 b){return a.x*b.x+a.z*b.z;}
inline double magnitude(Vec2 a){return physics::length({a.x,0,a.z});}
inline Vec2 unit(Vec2 a){double m=magnitude(a);return m>1e-10?a*(1/m):Vec2{};}
inline double clamp_value(double v,double lo,double hi){return physics::bound(v,lo,hi);}
struct Input { double x{},z{}; bool sprint{}; };
enum class BallMotion : unsigned { None, Pass, Shot, PowerShot, Lob, Receive, StandingTackle, SlidingTackle, KeeperLow, KeeperHigh, KeeperDive, Shield, Shoulder, Absorb, Stagger, Stumble, Fall, HeaderPass, HeaderShot };
struct TurningTouch {
    static constexpr unsigned duration=24,impact=18;
    Vec2 direction{},ball{};
    double ball_y=0;
    unsigned remaining=0;
    bool left=false,outside=false,around=false,applied=false;
};
struct State {
    Vec2 position{},previous{},velocity{},facing{1,0},previous_facing{1,0};
    unsigned recovery_ticks{};
    unsigned ticks{},contacts{},kick_ticks{}; BallMotion ball_motion=BallMotion::None; bool ball_left=false; unsigned ball_motion_ticks=0;double jump=0;
    double stride{},previous_stride{};
    double contact_x{},contact_y{},contact_z{};
    bool kick_contact=false;
    unsigned dribble_cooldown=0;
    Vec2 dribble_intent{};
    TurningTouch turn_touch{};
};
inline bool tackling_motion(const State& s){return s.ball_motion_ticks&&(s.ball_motion==BallMotion::StandingTackle||s.ball_motion==BallMotion::SlidingTackle);}
inline void mark_ball_motion(State& s,BallMotion motion,Vec2 ball){
 if(s.recovery_ticks)return;
 // At 120 Hz the slide starts at the contact key (0.55 of 1.60 s).
 switch(motion){
 case BallMotion::SlidingTackle:s.recovery_ticks=126;break;
 case BallMotion::Fall:s.recovery_ticks=240;break;
 case BallMotion::Stumble:s.recovery_ticks=144;break;
 case BallMotion::Stagger:case BallMotion::Absorb:s.recovery_ticks=96;break;
 case BallMotion::Shoulder:s.recovery_ticks=120;break;
 default:break;
 }
 if(s.recovery_ticks){s.turn_touch={};s.dribble_intent={};}
 s.ball_motion=motion;s.ball_motion_ticks=72;s.kick_contact=false;auto d=ball-s.position;s.ball_left=(-s.facing.z*d.x+s.facing.x*d.z)>0;}
inline void mark_kick_contact(State& s,double x,double y,double z){
 s.contact_x=x;s.contact_y=y;s.contact_z=z;s.kick_contact=true;
 s.ball_motion_ticks=72;
}
inline void mark_keeper_save(State& s,Vec2 ball,double height){
 auto d=ball-s.position;double lateral=-s.facing.z*d.x+s.facing.x*d.z;
 mark_ball_motion(s,(lateral>.48||lateral<-.48)?BallMotion::KeeperDive:height>.75?BallMotion::KeeperHigh:BallMotion::KeeperLow,ball);
}
// Visual-only contact classification. Never interrupt an existing ball action.
inline void mark_body_contact(State& s,Vec2 other,double closing,bool losing){
 if(s.recovery_ticks||s.ball_motion_ticks||closing<.6)return;
 auto motion=closing>=6?BallMotion::Fall:closing>=4?BallMotion::Stumble:closing>=2.5?BallMotion::Stagger:losing?BallMotion::Absorb:BallMotion::Shoulder;
 mark_ball_motion(s,motion,other);
}
inline void mark_tackle(State& s,Vec2 ball){mark_ball_motion(s,magnitude(s.velocity)>=4.5?BallMotion::SlidingTackle:BallMotion::StandingTackle,ball);}


struct Config {
    double speed{5},sprint_multiplier{1.6},half_length{pitch::halfLength},half_width{pitch::halfWidth};
    double acceleration{20},braking{26},agility{32},turn_rate{720},sprint_turn_factor{.65},response_curve{1};
    bool collisions{true};
    bool static_roster{true};
};
// One roster definition for rendering and collision; static teammates/opponents in v0.0.4.
struct Actor {Vec2 position;bool blue;};
inline Actor static_actor(int i,double l,double w){
    double side=i%2?1:-1;
    if(i<4)return {{-l*(i<2?.46:.78),side*w*.43},true};
    int j=i-4;side=j%2?1:-1;
    return {{j==4?l*.9:l*(j<2?.28:.60),j==4?0:side*w*.48},false};
}
class PlayerController {
public:
    static constexpr double radius=.35;
    static void configure(Config& c){
        c.speed=clamp_value(c.speed,.1,20);c.sprint_multiplier=clamp_value(c.sprint_multiplier,1,3);
        c.half_length=clamp_value(c.half_length,1,100);c.half_width=clamp_value(c.half_width,1,100);
        c.acceleration=clamp_value(c.acceleration,1,100);c.braking=clamp_value(c.braking,1,100);
        c.agility=clamp_value(c.agility,1,100);c.turn_rate=clamp_value(c.turn_rate,90,1080);
        c.sprint_turn_factor=clamp_value(c.sprint_turn_factor,.2,1);c.response_curve=clamp_value(c.response_curve,0,1);
    }
    static Vec2 input_direction(Input in,double curve){
        Vec2 v{in.x==in.x?clamp_value(in.x,-1,1):0,in.z==in.z?clamp_value(in.z,-1,1):0};
        double m=magnitude(v);if(m>1){v=v*(1/m);m=1;}
        // Blend linear and quadratic response without pow, preserving direction and full deflection.
        return v*(1-curve+curve*m);
    }
    static Vec2 turn(Vec2 from,Vec2 to,double degrees,double dt){
        if(magnitude(to)<1e-8)return from;
        from=unit(from);to=unit(to);if(magnitude(from)<.5)return to;
        double a=degrees*dt*.017453292519943295;
        double a2=a*a;
        // a <= 0.158 rad at 120 Hz; bounded polynomial rotation, no libc in WASM.
        double co=1-a2/2+a2*a2/24,si=a*(1-a2/6+a2*a2/120);
        if(dot(from,to)>=co)return to;
        double sign=from.x*to.z-from.z*to.x>=0?1:-1;
        return unit({from.x*co-from.z*si*sign,from.x*si*sign+from.z*co});
    }
    static void bounds(State& s,const Config& c){
        const double l=c.half_length-radius,w=c.half_width-radius;
        double x=clamp_value(s.position.x,-l,l),z=clamp_value(s.position.z,-w,w);
        if(x!=s.position.x&&s.velocity.x*s.position.x>0)s.velocity.x=0;
        if(z!=s.position.z&&s.velocity.z*s.position.z>0)s.velocity.z=0;
        s.position={x,z};
    }
    static bool sweep(Vec2 p,Vec2 d,Vec2 center,double R,double& t,Vec2& normal){
        Vec2 a=p-center;double dist=magnitude(a);
        if(dist<R-1e-8){normal=dist>1e-8?a*(1/dist):Vec2{1,0};t=0;return true;}
        double aa=dot(d,d),bb=dot(a,d),cc=dot(a,a)-R*R;
        if(aa<1e-16||bb>=0)return false;
        double disc=bb*bb-aa*cc;if(disc<0)return false;
        double root=disc>1?disc:1;for(int i=0;i<32;++i)root=(root+disc/root)*.5;
        double hit=(-bb-root)/aa;if(hit<0)hit=0;if(hit>t)return false;
        normal=unit(a+d*hit);if(magnitude(normal)<.5)return false;t=hit;return true;
    }
    static void move(State& s,const Config& c,double dt){
        if(!c.collisions){s.position=s.position+s.velocity*dt;bounds(s,c);return;}
        double remaining=dt;
        for(int k=0;k<5&&remaining>1e-8;++k){
            Vec2 d=s.velocity*remaining,normal{},center{};double t=1,R=0;bool hit=false;
            for(int i=0;i<13;++i){
                Vec2 q;double r;
                if(i<9){if(!c.static_roster)continue;q=static_actor(i,c.half_length,c.half_width).position;r=2*radius;}
                else{int j=i-9;q={j<2?-c.half_length:c.half_length,(j%2?1:-1)*pitch::postZ};r=radius+pitch::postRadius;}
                double at=t;Vec2 n;
                if(sweep(s.position,d,q,r,at,n)){t=at;normal=n;center=q;R=r;hit=true;}
            }
            s.position=s.position+d*t;
            if(!hit)break;
            ++s.contacts;
            s.position=center+normal*(R+.0001);
            double vn=dot(s.velocity,normal);if(vn<0)s.velocity=s.velocity-normal*vn;
            remaining*=1-t;
        }
        bounds(s,c);
    }
    static void step(State& s,Input in,const Config& c,double dt){
        s.previous=s.position;s.previous_facing=s.facing;s.previous_stride=s.stride;if(s.kick_ticks)--s.kick_ticks;if(s.ball_motion_ticks)--s.ball_motion_ticks;if(s.dribble_cooldown)--s.dribble_cooldown;
        if(s.turn_touch.remaining)--s.turn_touch.remaining;
        if(s.recovery_ticks){
            --s.recovery_ticks;
            // Keep collision impulses, but remove steering until the feet recover.
            double drag=s.ball_motion==BallMotion::SlidingTackle?9:14;
            double speed=magnitude(s.velocity);
            s.velocity=speed>drag*dt?s.velocity*(1-drag*dt/speed):Vec2{};
            move(s,c,dt);
            return;
        }
        Vec2 wish=input_direction(in,c.response_curve);
        double m=magnitude(wish),v=magnitude(s.velocity),limit=c.speed*(in.sprint?c.sprint_multiplier:1);
        const bool pass=s.ball_motion==BallMotion::Pass||s.ball_motion==BallMotion::Lob;
        const bool shot=s.ball_motion==BallMotion::Shot||s.ball_motion==BallMotion::PowerShot;
        double planting=0;
        if((pass||shot)&&s.ball_motion_ticks){
            if(s.ball_motion_ticks>72){
                planting=clamp_value((float(pass?82:86)-s.ball_motion_ticks)/5,0,1);
            }else if(s.kick_contact){
                planting=clamp_value((double(s.ball_motion_ticks)-52)/15,0,1);
            }
        }
        // Brace over the supporting leg, then build speed back up under
        // the same input. Passes use a lighter plant than driven shots.
        limit*=1-planting*(pass?.57:.76);
        Vec2 target=wish*limit;
        double rate=c.acceleration;
        if(m<1e-8||magnitude(target)<v-1e-8)rate=c.braking;
        if(m>1e-8&&v>1e-8&&dot(unit(wish),unit(s.velocity))<.75)rate=c.agility;
        if(planting>0&&magnitude(target)<v)rate+=planting*(pass?12:23);
        Vec2 delta=target-s.velocity;double d=magnitude(delta);
        if(d<=rate*dt)s.velocity=target;else s.velocity=s.velocity+delta*(rate*dt/d);
        if(m>1e-8)s.facing=turn(s.facing,wish,c.turn_rate*(in.sprint?c.sprint_turn_factor:1),dt);
        move(s,c,dt);
        s.stride+=magnitude(s.position-s.previous);if(s.stride>=1024){s.stride-=1024;s.previous_stride-=1024;}
    }
};
}
