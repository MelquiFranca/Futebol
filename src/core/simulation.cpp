#include "core/simulation.hpp"
namespace futebol {
void Simulation::reset() noexcept { state_ = {}; particles_.reset();ball_.reset(); sandbox_.reset(ball_); duel_.reset(); team_.reset(config_,ball_);match_.reset();if(match_.enabled)ball_.reset({0,physics::Ball::radius,0});if(team_.enabled)sync_team_state(); accumulator_=0; discarded_=0; dropped_=0; paused_=false; }
void Simulation::set_sandbox(bool enabled) noexcept { if(sandbox_.enabled!=enabled||duel_.enabled||team_.enabled||match_.enabled){match_.enabled=false;team_.enabled=false;duel_.enabled=false;sandbox_.enabled=enabled;reset();} }
void Simulation::set_duel(bool enabled) noexcept {if(duel_.enabled!=enabled||team_.enabled||match_.enabled){match_.enabled=false;team_.enabled=false;duel_.enabled=enabled;sandbox_.enabled=true;reset();}}
void Simulation::set_team(bool enabled) noexcept {if(team_.enabled!=enabled||match_.enabled){match_.enabled=false;team_.enabled=enabled;duel_.enabled=false;sandbox_.enabled=true;reset();}}
void Simulation::set_match(bool enabled) noexcept {if(match_.enabled!=enabled){match_.enabled=enabled;team_.enabled=true;duel_.enabled=false;sandbox_.enabled=true;reset();}}
void Simulation::restart_drill() noexcept { if(match_.enabled){match_begin();return;}if(!sandbox_.enabled)return;particles_.reset();unsigned ticks=state_.ticks;state_={};state_.ticks=ticks;sandbox_.reset(ball_,true);duel_.reset(true);team_.reset(config_,ball_,true);if(team_.enabled)sync_team_state(); }
void Simulation::configure(Config v) noexcept {
    PlayerController::configure(v);config_=v;
    PlayerController::bounds(state_,config_);
    state_.previous=state_.position;
}
void Simulation::pause(bool value) noexcept { if(paused_!=value){paused_=value;if(value){sandbox_.cancel();duel_.cancel();team_.cancel();} accumulator_=0; state_.previous=state_.position; state_.previous_facing=state_.facing; ball_.previous=ball_.position;ball_.previous_rotation=ball_.rotation;duel_.rival.previous=duel_.rival.position;duel_.rival.previous_facing=duel_.rival.facing;for(auto& p:team_.players){p.previous=p.position;p.previous_facing=p.facing;}} }
void Simulation::set_surface(surface::Kind kind) noexcept {surface_=kind;particles_.reset();auto p=surface::profile(kind);auto b=ball_.config;b.rolling=p.rolling;b.restitution=p.bounce;b.ground_friction=p.ball_friction;ball_.configure(b);}
void Simulation::effects(unsigned ground,bool moving) noexcept {auto p=surface::profile(surface_);particles_.advance(step,p);if(!moving)return;if(team_.enabled){for(unsigned i=0;i<gameplay::Team::count;++i)particles_.player(i,team_.players[i],surface_,config_);}else{particles_.player(0,state_,surface_,config_);if(duel_.enabled)particles_.player(1,duel_.rival,surface_,config_);}particles_.ball(ball_,ground,surface_,config_);}
void Simulation::tick(Input in) noexcept {
    if(surface_==surface::Kind::Mixed){
        const auto base=surface::profile(surface_);
        const auto patch=surface::profile(surface::at(surface_,ball_.position,config_));
        ball_.rolling_scale=patch.rolling/base.rolling;
        ball_.bounce_scale=patch.bounce/base.bounce;
        ball_.friction_scale=patch.ball_friction/base.ball_friction;
    }else ball_.rolling_scale=ball_.bounce_scale=ball_.friction_scale=1;
    unsigned ground=ball_.ground_serial;bool moving=!match_.enabled||match_.playing();
    if(match_.enabled){match_.tick(team_,sandbox_,ball_,config_,in,step);sync_team_state();effects(ground,moving&&(!match_.enabled||match_.playing()));++state_.ticks;return;}
    if(team_.enabled){team_.tick(sandbox_,ball_,config_,in,step);sync_team_state();effects(ground,!sandbox_.terminal());++state_.ticks;return;}
    auto movement=config_;if(sandbox_.enabled&&sandbox_.controlled())movement.speed*=sandbox_.config.possession_speed;
    if(duel_.enabled){movement.static_roster=false;if(duel_.shield&&sandbox_.controlled()){movement.speed*=.65;in.sprint=false;}}
    PlayerController::step(state_,in,movement,step);
    if(!sandbox_.enabled)ball_.step(step,config_.half_length,config_.half_width);
    else if(!sandbox_.terminal()){
        if(duel_.enabled){
            auto rival_shots=duel_.rival_shots,controls=sandbox_.controls;auto contact=gameplay::Sandbox::flat(ball_.position);
            duel_.before(state_,sandbox_,ball_,config_,in,step);
            if(sandbox_.controls!=controls&&!sandbox_.strike.busy()&&!tackling_motion(state_))mark_ball_motion(state_,BallMotion::Receive,contact);
            if(duel_.rival_shots!=rival_shots){
                mark_ball_motion(duel_.rival,BallMotion::Shot,contact);
                mark_kick_contact(duel_.rival,ball_.position.x,ball_.position.y,ball_.position.z);
            }
            auto r=duel_.rival.position;
            physics::Capsule body{{r.x,.30,r.z},{r.x,1.15,r.z},.29};
            ball_.step(step,config_.half_length,config_.half_width,&body,config_.collisions&&!duel_.rival_has_ball?1:0);
            sandbox_.after(ball_,config_);duel_.after(sandbox_,ball_);
            effects(ground,true);++state_.ticks;return;
        }
        auto controls=sandbox_.controls;auto contact=gameplay::Sandbox::flat(ball_.position);sandbox_.before(state_,ball_,config_,in);
        if(sandbox_.controls!=controls&&!sandbox_.strike.busy()&&!tackling_motion(state_))mark_ball_motion(state_,BallMotion::Receive,contact);
        physics::Capsule bodies[9]{};
        for(int i=0;i<9;++i){auto p=static_actor(i,config_.half_length,config_.half_width).position;bodies[i]={{p.x,.30,p.z},{p.x,1.15,p.z},.29};}
        ball_.step(step,config_.half_length,config_.half_width,bodies,config_.collisions?9:0);
        sandbox_.after(ball_,config_);
    }
    effects(ground,!sandbox_.terminal());++state_.ticks;
}
unsigned Simulation::advance(double elapsed,Input in) noexcept {
    if(paused_ || !(elapsed>0)) return 0;
    // Reject infinities, and cap long frames to prevent spiral of death.
    if(elapsed>max_frame){discarded_+=elapsed>86400.0?86400.0-max_frame:elapsed-max_frame; elapsed=max_frame;}
    accumulator_+=elapsed;
    unsigned n=0;
    constexpr double eps=1e-12;
    while(accumulator_+eps>=step && n<max_steps){tick(in); accumulator_-=step; ++n;}
    while(accumulator_+eps>=step){accumulator_-=step; ++dropped_; discarded_+=step;}
    if(accumulator_<0) accumulator_=0;
    return n;
}
Vec2 Simulation::interpolated() const noexcept { const double a=alpha(); return {state_.previous.x+(state_.position.x-state_.previous.x)*a,state_.previous.z+(state_.position.z-state_.previous.z)*a}; }
}
