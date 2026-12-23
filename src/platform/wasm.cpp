#include "core/simulation.hpp"
namespace { futebol::Simulation sim; }
futebol::Simulation& game_simulation(){return sim;}
extern "C" {
void game_reset(){sim.reset();}
void game_config(double speed,double sprint){sim.configure({speed,sprint,20,12});}
unsigned game_advance(double seconds,double x,double z,int sprint){return sim.advance(seconds,{x,z,sprint!=0});}
void game_pause(int value){sim.pause(value!=0);}
double game_x(){return sim.interpolated().x;}
double game_z(){return sim.interpolated().z;}
double game_raw_x(){return sim.state().position.x;}
double game_raw_z(){return sim.state().position.z;}
unsigned game_ticks(){return sim.state().ticks;}
unsigned game_dropped(){return sim.dropped();}
double game_discarded(){return sim.discarded_seconds();}
double game_alpha(){return sim.alpha();}
void game_ball_place(double x,double y,double z){sim.ball().reset({x,y,z});}
void game_ball_launch(double x,double y,double z,double spin){if(!sim.paused())sim.ball().launch({x,y,z},{0,spin,0});}
void game_ball_config(double gravity,double restitution,double rolling,double drag,double magnus){auto c=sim.ball().config;c.gravity=gravity;c.restitution=restitution;c.rolling=rolling;c.drag=drag;c.magnus=magnus;sim.ball().configure(c);}
double game_ball_x(){return sim.ball().position.x;}
double game_ball_y(){return sim.ball().position.y;}
double game_ball_z(){return sim.ball().position.z;}
double game_ball_speed(){return futebol::physics::length(sim.ball().velocity);}
double game_ball_vx(){return sim.ball().velocity.x;}
double game_ball_vy(){return sim.ball().velocity.y;}
double game_ball_vz(){return sim.ball().velocity.z;}
double game_ball_spin(){return sim.ball().spin.y;}
unsigned game_ball_contacts(){return sim.ball().contacts;}
unsigned game_ball_grounded(){return sim.ball().grounded?1:0;}
unsigned game_ball_trail_count(){return sim.ball().trail_count;}
}
