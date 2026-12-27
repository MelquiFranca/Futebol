#pragma once
#include "gameplay/football/sandbox.hpp"
namespace futebol::gameplay {
enum class DuelAI : unsigned { Press, Intercept, Recover, Attack };
enum class DuelEvent : unsigned { None, RivalTackle, PlayerTackle, Intercept, RivalShot, Miss, Shield };
struct DuelConfig { double difficulty=1; };
class Duel {
public:
 bool enabled=false, rival_has_ball=false, shield=false;
 State rival{};
 DuelConfig config{};
 DuelAI ai=DuelAI::Press;
 DuelEvent event=DuelEvent::None;
 unsigned won=0,lost=0,attempts=0,interceptions=0,rival_shots=0,blue_goals=0,red_goals=0;
 unsigned reaction=0,rival_cooldown=0,player_cooldown=0,tackle_buffer=0,free_lock=0;
 Vec2 target{};
 void reset(bool keep=false){
    rival={};rival.position=rival.previous={4.2,0};rival.facing=rival.previous_facing={-1,0};
    target=rival.position;reaction=24;rival_cooldown=player_cooldown=tackle_buffer=free_lock=0;
    rival_has_ball=shield=false;event=DuelEvent::None;ai=DuelAI::Press;
    if(!keep)won=lost=attempts=interceptions=rival_shots=blue_goals=red_goals=0;
 }
 void configure(double difficulty){config.difficulty=clamp_value(difficulty,0,2);}
 void cancel(){shield=false;tackle_buffer=0;}
 void tackle(){if(enabled&&!player_cooldown&&!tackle_buffer){tackle_buffer=12;++attempts;}}
 static Vec2 flat(physics::V3 p){return {p.x,p.z};}
 static bool reach(const State& p,const physics::Ball& b,double distance){
    Vec2 d=flat(b.position)-p.position;
    return b.position.y<=.48&&magnitude(d)<=distance&&(magnitude(d)<.30||dot(unit(d),p.facing)>.10);
 }
 // A shield is effective only if the carrier is between the challenger and the ball.
 static bool protected_ball(const State& p,const State& challenger,const physics::Ball& b,bool held){
    Vec2 to_rival=unit(challenger.position-p.position),to_ball=unit(flat(b.position)-p.position);
    return held&&dot(to_rival,to_ball)<-.20;
 }
 static void separate(State& a,State& b,const Config& c,Physique left={},Physique right={}){
    if(!c.collisions)return;
    Vec2 d=b.position-a.position;double m=magnitude(d),r=left.radius()+right.radius();
    if(m>=r)return;
    Vec2 n=m>1e-8?d*(1/m):Vec2{1,0};
    double share=right.resistance()/(left.resistance()+right.resistance());double correction=(r-m+.00001);
    a.position=a.position-n*(correction*share);b.position=b.position+n*(correction*(1-share));
    double va=dot(a.velocity,n),vb=dot(b.velocity,n);
    if(va>vb){double closing=va-vb;mark_body_contact(a,b.position,closing,va<-vb);mark_body_contact(b,a.position,closing,va>=-vb);double mean=(va*left.mass()+vb*right.mass())/(left.mass()+right.mass());a.velocity=a.velocity+n*(mean-va);b.velocity=b.velocity+n*(mean-vb);}
    PlayerController::bounds(a,c);PlayerController::bounds(b,c);
    // Handle one player pinned against a touchline by moving the other one away.
    if(magnitude(b.position-a.position)<r-1e-6){b.position=a.position+n*r;PlayerController::bounds(b,c);if(magnitude(b.position-a.position)<r-1e-6){a.position=b.position-n*r;PlayerController::bounds(a,c);}}
    ++a.contacts;++b.contacts;
 }
 void decide(const State& player,const Sandbox& s,const physics::Ball& b,const Config& field){
    const Vec2 bp=flat(b.position);
    if(rival_has_ball){ai=DuelAI::Attack;target={-field.half_length+3,0};}
    else if(rival_cooldown>24){ai=DuelAI::Recover;target=rival.position;}
    else if(s.controlled()){
        ai=DuelAI::Press;
        // Press the ball side while staying slightly goal-side.
        target=bp+Vec2{.65,0};
        if(shield&&protected_ball(player,rival,b,true)){
            const double side=rival.position.z>=player.position.z?1:-1;
            target=bp+Vec2{.15,side*1.15};
        }
    }else{
        ai=DuelAI::Intercept;
        double distance=magnitude(bp-rival.position);
        double lead=clamp_value(distance/12,.08,.65);
        target=bp+flat(b.velocity)*lead;
    }
    target.x=clamp_value(target.x,-field.half_length+.5,field.half_length-.5);
    target.z=clamp_value(target.z,-field.half_width+.5,field.half_width-.5);
 }
 void move(State& player,Sandbox& s,physics::Ball& b,const Config& field,double dt){
    if(rival_cooldown)--rival_cooldown;if(player_cooldown)--player_cooldown;if(free_lock)--free_lock;
    if(reaction)--reaction;
    else{decide(player,s,b,field);reaction=unsigned(18-6*config.difficulty);}
    Config c=field;c.static_roster=false;c.response_curve=0;
    // Same kinematic controller and speed limits; difficulty changes anticipation and tackle windows.
    if(rival_has_ball)c.speed*=s.config.possession_speed;
    Vec2 delta=target-rival.position;double distance=magnitude(delta);
    Vec2 wish=unit(delta)*clamp_value(distance*1.8,0,1);
    bool sprint=!rival_has_ball&&distance>3.0;
    PlayerController::step(rival,{wish.x,wish.z,sprint},c,dt);
    separate(player,rival,field);
    // Rotate toward the ball when jockeying at close range.
    if(!rival_has_ball&&distance<1.0)rival.facing=PlayerController::turn(rival.facing,flat(b.position)-rival.position,c.turn_rate,dt);
 }
 void before(State& p,Sandbox& s,physics::Ball& b,const Config& field,Input in,double dt){
    s.sample_aim(in,p.facing);
    move(p,s,b,field,dt);
    if(rival_has_ball){
        if(magnitude(flat(b.position)-rival.position)>1.65||b.position.y>.45){rival_has_ball=false;free_lock=12;}
        else if(tackle_buffer&&reach(p,b,1.10)&&magnitude(p.position-rival.position)<1.60){
            mark_tackle(p,flat(b.position));rival_has_ball=false;s.possession=Possession::Controlled;s.event=Event::Control;++s.controls;
            ++won;event=DuelEvent::PlayerTackle;tackle_buffer=0;player_cooldown=42;rival_cooldown=72;s.lock=0;
        }
    }
    if(tackle_buffer&&!--tackle_buffer){mark_tackle(p,flat(b.position));player_cooldown=42;event=DuelEvent::Miss;}
    if(!rival_has_ball){
        // The original controller handles the human's first touch, kicks and dribbling.
        auto local=field;local.static_roster=false;
        bool had=s.controlled();
        s.before(p,b,local,in,dt);
        if(had&&!s.controlled()&&s.event!=Event::Lost)free_lock=12;
        if(s.controlled()&&!rival_cooldown&&reach(rival,b,.92+.10*config.difficulty)&&magnitude(rival.position-p.position)<1.6){
            if(protected_ball(p,rival,b,shield)){event=DuelEvent::Shield;rival_cooldown=18;}
            else{
                mark_tackle(rival,flat(b.position));s.lose(b,{});s.cancel();rival_has_ball=true;event=DuelEvent::RivalTackle;++lost;
                rival_cooldown=42;player_cooldown=12;
            }
        }else if(!s.controlled()&&!free_lock&&!rival_cooldown&&reach(rival,b,.90)&&magnitude(flat(b.velocity)-rival.velocity)<5.5){
            rival_has_ball=true;s.cancel();s.lock=36;++interceptions;event=DuelEvent::Intercept;
        }
    }
    if(rival_has_ball){
        s.charge_tick();s.age_pending();
        Vec2 goal{-field.half_length,0};
        Vec2 dir=unit(goal-rival.position);
        if(magnitude(goal-rival.position)<7&&dot(rival.facing,dir)>.80&&!rival_cooldown){
            b.launch(Sandbox::xyz(dir*20,1.6),{});rival_has_ball=false;free_lock=36;rival_cooldown=72;
            ++rival_shots;event=DuelEvent::RivalShot;
        }else{
            control::dribble(rival,b,field,.68,10,false,rival.facing);
        }
    }
 }
 void after(const Sandbox& s,const physics::Ball& b){
    if(s.terminal()){rival_has_ball=false;cancel();if(s.possession==Possession::Goal){if(b.position.x>0)++blue_goals;else ++red_goals;}}
 }
 Vec2 position(double alpha)const{return rival.previous+(rival.position-rival.previous)*alpha;}
 Vec2 facing(double alpha)const{return unit(rival.previous_facing+(rival.facing-rival.previous_facing)*alpha);}
};
}
