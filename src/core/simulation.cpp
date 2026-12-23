#include "core/simulation.hpp"
namespace futebol {
namespace {
double clamp(double v, double low, double high) noexcept { return v < low ? low : v > high ? high : v; }
double safe(double v) noexcept { return v == v ? v : 0.0; }
// Newton iteration avoids a platform-specific math library in the freestanding WASM build.
double root(double v) noexcept { double x = v > 1.0 ? v : 1.0; for(int i=0;i<8;++i) x = (x+v/x)*0.5; return x; }
}
void Simulation::reset() noexcept { state_ = {}; ball_.reset(); accumulator_=0; discarded_=0; dropped_=0; paused_=false; }
void Simulation::configure(Config v) noexcept {
    config_.speed=clamp(safe(v.speed),0.1,20.0);
    config_.sprint_multiplier=clamp(safe(v.sprint_multiplier),1.0,3.0);
    config_.half_length=clamp(safe(v.half_length),1.0,100.0);
    config_.half_width=clamp(safe(v.half_width),1.0,100.0);
    state_.position.x=clamp(state_.position.x,-config_.half_length,config_.half_length);
    state_.position.z=clamp(state_.position.z,-config_.half_width,config_.half_width);
    state_.previous=state_.position;
}
void Simulation::pause(bool value) noexcept { if(paused_!=value){paused_=value; accumulator_=0; state_.previous=state_.position; ball_.previous=ball_.position;} }
void Simulation::tick(Input in) noexcept {
    state_.previous=state_.position;
    double x=clamp(safe(in.x),-1,1), z=clamp(safe(in.z),-1,1);
    const double len2=x*x+z*z;
    if(len2>1){const double len=root(len2); x/=len; z/=len;}
    const double speed=config_.speed*(in.sprint?config_.sprint_multiplier:1.0);
    state_.position.x=clamp(state_.position.x+x*speed*step,-config_.half_length,config_.half_length);
    state_.position.z=clamp(state_.position.z+z*speed*step,-config_.half_width,config_.half_width);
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
