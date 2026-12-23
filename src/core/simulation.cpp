#include "core/simulation.hpp"
namespace futebol {
void Simulation::reset() noexcept { state_ = {}; ball_.reset(); sandbox_.reset(ball_); accumulator_=0; discarded_=0; dropped_=0; paused_=false; }
void Simulation::set_sandbox(bool enabled) noexcept { if(sandbox_.enabled!=enabled){sandbox_.enabled=enabled;reset();} }
void Simulation::restart_drill() noexcept { if(!sandbox_.enabled)return;unsigned ticks=state_.ticks;state_={};state_.ticks=ticks;sandbox_.reset(ball_,true); }
void Simulation::configure(Config v) noexcept {
    PlayerController::configure(v);config_=v;
    PlayerController::bounds(state_,config_);
    state_.previous=state_.position;
}
void Simulation::pause(bool value) noexcept { if(paused_!=value){paused_=value;if(value)sandbox_.cancel(); accumulator_=0; state_.previous=state_.position; state_.previous_facing=state_.facing; ball_.previous=ball_.position;} }
void Simulation::tick(Input in) noexcept {
    auto movement=config_;if(sandbox_.enabled&&sandbox_.controlled())movement.speed*=sandbox_.config.possession_speed;
    PlayerController::step(state_,in,movement,step);
    if(!sandbox_.enabled)ball_.step(step,config_.half_length,config_.half_width);
    else if(!sandbox_.terminal()){
        sandbox_.before(state_,ball_,config_,in);
        physics::Capsule bodies[9]{};
        for(int i=0;i<9;++i){auto p=static_actor(i,config_.half_length,config_.half_width).position;bodies[i]={{p.x,.30,p.z},{p.x,1.15,p.z},.29};}
        ball_.step(step,config_.half_length,config_.half_width,bodies,config_.collisions?9:0);
        sandbox_.after(ball_,config_);
    }
    ++state_.ticks;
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
