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
// Steering changes velocity, never the position of the ball.
inline void dribble(const State& p,physics::Ball& b,const Config& field,double offset,double gain,double dt){
    Vec2 target=inside(p.position+p.facing*offset,field,physics::Ball::radius+.04);
    Vec2 old{b.velocity.x,b.velocity.z};
    Vec2 wanted=limited(p.velocity+(target-Vec2{b.position.x,b.position.z})*gain,magnitude(p.velocity)+4);
    Vec2 v=old+limited(wanted-old,120*dt);
    b.velocity.x=v.x;b.velocity.z=v.z;b.spin.y*=.9;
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
