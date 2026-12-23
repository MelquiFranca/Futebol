#include "core/simulation.hpp"
namespace futebol {
void Simulation::reset() noexcept { state_ = {}; ball_.reset(); accumulator_=0; discarded_=0; dropped_=0; paused_=false; }
void Simulation::configure(Config v) noexcept {
    PlayerController::configure(v);config_=v;
    PlayerController::bounds(state_,config_);
    state_.previous=state_.position;
}
void Simulation::pause(bool value) noexcept { if(paused_!=value){paused_=value; accumulator_=0; state_.previous=state_.position; state_.previous_facing=state_.facing; ball_.previous=ball_.position;} }
void Simulation::tick(Input in) noexcept {
    PlayerController::step(state_,in,config_,step);
    ball_.step(step,config_.half_length,config_.half_width);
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
