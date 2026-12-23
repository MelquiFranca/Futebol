#include "renderer/environment/varzea.hpp"
#include "core/simulation.hpp"
futebol::Simulation& game_simulation();
namespace {futebol::render::Mesh field, actors; futebol::render::Mat4 view; futebol::render::CameraRig rig; bool ready=false; futebol::render::varzea::EnvironmentMesh environment; bool environment_ready=false;futebol::render::texture::Library materialLibrary;}
extern "C" {
const unsigned char* game_material_pixels(){return materialLibrary.data();}
unsigned game_material_size(){return futebol::render::material_size;}
unsigned game_material_layers(){return futebol::render::material_layers;}
unsigned game_vertex_stride(){return sizeof(futebol::render::Vertex); }
const float* game_environment(){if(!environment_ready){futebol::render::varzea::build(environment);environment_ready=true;}return &environment.data[0].x;}
unsigned game_environment_count(){game_environment();return environment.count;}
const float* game_field(){if(!ready){futebol::render::build_field(field);futebol::render::finish_field(field);ready=true;}return &field.data[0].x;}
unsigned game_field_count(){game_field();return field.count;}
const float* game_actors(float x,float z,int trail,int debug){auto& sim=game_simulation();futebol::render::build_dynamic(actors,x,z,{},&sim.ball(),sim.alpha(),trail!=0,sim.facing(),sim.state().velocity,debug!=0,sim.sandbox().enabled&&sim.sandbox().controlled(),&sim.duel(),&sim.team(),&sim.state());return &actors.data[0].x;}
unsigned game_actors_count(){return actors.count;}
const float* game_camera(float aspect,int mode,float x,float z,float zoom,float dt){auto p=game_simulation().ball().interpolated(game_simulation().alpha());view=rig.update(aspect,mode,x,z,float(p.x),float(p.z),zoom,dt);return view.m;}
}
