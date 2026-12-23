#include "core/simulation.hpp"
#include <iostream>
int main(){futebol::Simulation sim; for(int i=0;i<120;++i) sim.advance(1.0/120,{1,0,false}); std::cout<<"Futebol 2.0 | v0.1.5 | ticks="<<sim.state().ticks<<" | x="<<sim.state().position.x<<" m\n"; return sim.state().ticks==120?0:1;}
