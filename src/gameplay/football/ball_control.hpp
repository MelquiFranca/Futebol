#pragma once
#include "gameplay/player/controller.hpp"
namespace futebol::gameplay::control {
// Direction is an input intent, independent from the animated/body facing.
inline Vec2 aim(Input in,Vec2 facing){
    Vec2 v=PlayerController::input_direction(in,0);
    return magnitude(v)>=.18?unit(v):unit(facing);
}
inline Vec2 limited(Vec2 v,double cap){
    double m=magnitude(v);return m>cap&&m>1e-10?v*(cap/m):v;
}
inline Vec2 blend(Vec2 manual,Vec2 assisted,double strength){
    Vec2 v=unit(manual*(1-strength)+unit(assisted)*strength);
    return magnitude(v)>.5?v:unit(manual);
}
inline Vec2 inside(Vec2 p,const Config& c,double margin){
    return {clamp_value(p.x,-c.half_length+margin,c.half_length-margin),
            clamp_value(p.z,-c.half_width+margin,c.half_width-margin)};
}
// One velocity change per touch. The normal ball integrator handles the
// intervening roll, including friction, collisions and changes of surface.
inline bool dribble(State& p,physics::Ball& b,const Config& field,double offset,double gain,bool stopping=false){
    const Vec2 ball{b.position.x,b.position.z},delta=ball-p.position;
    const double pace=magnitude(p.velocity);
    const double reach=clamp_value(offset+.24,.84,1.16);
    constexpr double horizon=.22;
    constexpr double controlLimit=1.22;
    const double distance=magnitude(delta);
    if(b.position.y>.22||distance>1.55)return false;
    const Vec2 old{b.velocity.x,b.velocity.z};
    const Vec2 direction=pace>.18?unit(p.velocity+p.facing*(pace*.36)):p.facing;
    // Cover the remaining stopping distance rather than assuming the runner
    // instantly stops when the directional input is released.
    const double movementTime=stopping?clamp_value(pace/(2*field.braking),0,horizon):horizon;
    const Vec2 nextPlayer=inside(p.position+p.velocity*movementTime,field,PlayerController::radius);
    const bool needsControl=magnitude(ball+old*horizon-nextPlayer)>controlLimit||
        (!stopping&&distance>.78&&dot(delta,direction)<-.35);
    Vec2 velocity{};
    if(needsControl){
        // Use a corrective touch before the ball leaves the control envelope.
        // This works off either side of the runner and during the cooldown.
        const Vec2 nextBall=inside(nextPlayer+direction*(stopping?.18:.57),
                                   field,physics::Ball::radius+.04);
        velocity=limited((nextBall-ball)*(1/horizon),pace+4.75);
    }else if((p.dribble_cooldown&&!stopping)||distance>reach)return false;
    else if(stopping||pace<.18){
        // A reachable rolling ball can be stopped with a single trap.
        if(magnitude(old)<.05)return false;
    }else{
        const double ahead=dot(delta,direction);
        if(ahead<-.30)return false;
        const double along=dot(old,direction);
        const bool stillRolling=along>pace+.06&&magnitude(old-direction*along)<.30;
        if(ahead>offset+.03&&stillRolling)return false;
        const double rollTime=.25-.075*clamp_value(pace/8,0,1);
        const double touchAdvance=(.30+.024*pace)*rollTime;
        const double lead=clamp_value((offset+.025-ahead)*.70+touchAdvance,-.32,.30);
        const Vec2 target=inside(ball+direction*(pace*rollTime+lead),field,physics::Ball::radius+.04);
        const double friction=b.config.rolling+b.config.drag*pace*pace;
        velocity=limited((target-ball)*(1/rollTime)+direction*(friction*rollTime*.5),
                         pace+clamp_value(gain*.30,1.6,3.8));
    }
    const Vec2 change=velocity-old;
    if(magnitude(change)<.12)return false;
    b.velocity.x=velocity.x;b.velocity.z=velocity.z;
    b.spin={velocity.z/physics::Ball::radius,0,-velocity.x/physics::Ball::radius};
    p.dribble_cooldown=unsigned(27-8*clamp_value(pace/8,0,1));
    ++b.dribble_serial;
    return true;
}
inline void cushion(const State& p,physics::Ball& b){
    Vec2 old{b.velocity.x,b.velocity.z},v=p.velocity+(old-p.velocity)*.2;
    b.velocity.x=v.x;b.velocity.z=v.z;b.velocity.y*=.2;b.spin={};
}
inline double lane_clearance(Vec2 start,Vec2 end,Vec2 obstacle){
    Vec2 d=end-start;double len=dot(d,d);
    if(len<1e-8)return magnitude(obstacle-start);
    double u=dot(obstacle-start,d)/len;
    // Ignore opponents behind passer or beyond receiver; endpoint pressure is scored separately.
    if(u<=0||u>=1)return 3;
    return magnitude(obstacle-(start+d*u));
}
inline double pass_speed(double distance){return clamp_value(7+distance*.45,8,19);}
inline Vec2 lead(Vec2 start,const State& receiver,const Config& c){
    double distance=magnitude(receiver.position-start);
    double horizon=clamp_value(.65*distance/pass_speed(distance),.12,.65);
    return inside(receiver.position+receiver.velocity*horizon,c,.35);
}
}
