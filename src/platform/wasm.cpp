#include "core/simulation.hpp"
namespace { futebol::Simulation sim; }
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
}
