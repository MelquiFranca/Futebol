#include "core/simulation.hpp"
#include "renderer/particles.hpp"
#include <iostream>
#include <cmath>
using namespace futebol;
int main(){int n=0,f=0;auto check=[&](bool b,const char* s){++n;if(!b)++f;std::cout<<(b?"PASS ":"FAIL ")<<s<<'\n';};
 Simulation sim;sim.reset();for(int i=0;i<120;++i)sim.advance(Simulation::step,{1,0,true});
 check(sim.particles().active()>0&&sim.particles().emitted>0,"running generates dirt");
 auto count=sim.particles().emitted;sim.pause(true);sim.advance(.2,{1,0,true});check(sim.particles().emitted==count,"pause freezes effects");sim.pause(false);
 sim.reset();sim.ball().reset({0,2,0});sim.ball().launch({0,-5,0},{});for(int i=0;i<60;++i)sim.advance(Simulation::step,{});
 check(sim.ball().ground_serial>0&&sim.particles().emitted>0,"ground impact emits particles");
 sim.reset();sim.ball().reset({0,5,0});sim.ball().launch({4,0,0},{});for(int i=0;i<10;++i)sim.advance(Simulation::step,{});check(sim.particles().emitted==0,"airborne ball no dust");
 sim.reset();sim.ball().launch({6,0,0},{});for(int i=0;i<30;++i)sim.advance(Simulation::step,{});check(sim.particles().emitted>0,"rolling emits dust");
 sim.set_surface(surface::Kind::Grass);sim.reset();for(int i=0;i<120;++i)sim.advance(Simulation::step,{1,0,true});check(sim.particles().active()>0&&sim.ball().config.rolling==surface::profile(surface::Kind::Grass).rolling,"grass shares emitter and profile");
 surface::Particles pool;auto pr=surface::profile(surface::Kind::Dirt);for(int i=0;i<1000;++i)pool.spawn({0,0,0},{1,0,0},pr,1);check(pool.active()==pool.capacity,"bounded pool");static render::ParticleMesh pm;pm.build(pool,surface::Kind::Dirt,render::camera(1.6f,3,0,0,1),.5);check(pm.count==pool.capacity*6&&sizeof(render::ParticleVertex)==36,"billboard geometry budget");for(int i=0;i<300;++i)pool.advance(Simulation::step,pr);check(pool.active()==0,"particles expire");
 static render::Mesh mesh;render::build_field(mesh);check(mesh.data[0].material==float(render::Material::Dirt),"default dirt mesh");render::build_field(mesh,{},surface::Kind::Grass);check(mesh.data[0].material==float(render::Material::Turf),"grass mesh");
 std::cout<<n-f<<'/'<<n<<" passed\n";render::build_field(mesh,{},surface::Kind::Mixed);bool dirt=false,grass=false;for(unsigned i=0;i<mesh.count;++i){dirt|=mesh.data[i].material==float(render::Material::Dirt);grass|=mesh.data[i].material==float(render::Material::Turf);}check(dirt&&grass&&!mesh.overflow,"mixed field contains both materials");check(pr.life<.35f,"short dust lifetime");auto circular=surface::profile(surface::Kind::GrassCircular),normal=surface::profile(surface::Kind::Grass);check(circular.rolling==normal.rolling&&circular.bounce==normal.bounce&&circular.rate==normal.rate,"circular cut shares grass physics");check(render::circular_cut(0,0,12)<0&&render::circular_cut(3,0,12)>0&&render::circular_cut(0,3,12)==render::circular_cut(3,0,12),"concentric radial bands");render::build_field(mesh,{},surface::Kind::GrassCircular);check(!mesh.overflow&&mesh.data[0].material==float(render::Material::Turf),"circular turf mesh");return f?1:0;}
