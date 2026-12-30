#include "renderer/character_lab.hpp"
#include "renderer/environment/varzea.hpp"
#include "core/simulation.hpp"
#include "renderer/particles.hpp"
#include "renderer/lighting.hpp"
futebol::Simulation& game_simulation();
namespace {futebol::render::Mesh field; futebol::render::MatchActorMesh actors; futebol::render::Mat4 view; futebol::render::CameraRig rig; bool ready=false; futebol::surface::Kind fieldKind=futebol::surface::Kind::Dirt; futebol::render::ParticleMesh particles; futebol::render::varzea::EnvironmentMesh environment; bool environment_ready=false;futebol::render::texture::Library materialLibrary;}
extern "C" {
static futebol::render::CharacterMesh characterMesh;
static futebol::render::characters::Identity identity;
void game_character_identity(unsigned slot,unsigned value){if(futebol::render::characters::set_identity(identity,slot,value))characterMesh.clear();}
static auto hairStyle=futebol::render::characters::HairStyle::Classic;
void game_character_hair(unsigned style){if(style>=6)return;auto next=static_cast<futebol::render::characters::HairStyle>(style);if(next!=hairStyle){hairStyle=next;characterMesh.clear();}}
const float* game_character_lab(){if(!characterMesh.count)futebol::render::build_character_lab(characterMesh,hairStyle,identity);return &characterMesh.data[0].x;}
unsigned game_character_lab_count(){if(!characterMesh.count)futebol::render::build_character_lab(characterMesh,hairStyle,identity);return characterMesh.count;}
static futebol::render::CharacterMesh animationMeshes[2];
static futebol::render::characters::AnimationPlayer& web_animation_player(){static futebol::render::characters::AnimationPlayer player;return player;}
static futebol::render::CharacterMesh previewBallMesh;
const float* game_animation_lab(unsigned only,float step){if(only==2){auto& player=web_animation_player();static const futebol::render::characters::AnimationClip* lastClip=nullptr;static float lastTime=-1;if(lastClip!=player.clip||lastTime!=player.time){futebol::render::build_lab_ball(previewBallMesh,*player.clip,player.time);lastClip=player.clip;lastTime=player.time;}return &previewBallMesh.data[0].x;}auto& m=animationMeshes[only?1:0];step=futebol::render::clamp(step,0,1);if(!only){if(!m.count)futebol::render::build_skinned_model(m);}else {auto& player=web_animation_player();auto pose=player.pose();static unsigned lastEvaluation=0;if(!m.count||lastEvaluation!=player.poseEvaluations){futebol::render::build_animation_lab(m,true,step,&pose);lastEvaluation=player.poseEvaluations;}}return &m.data[0].x;}
const float* game_skin_palette(float step){static futebol::render::characters::SkinPalette palette;palette=futebol::render::characters::skin_palette(web_animation_player().pose());return palette.bones[0].m;}
unsigned game_animation_lab_count(unsigned only,float step){game_animation_lab(only,step);if(only==2)return previewBallMesh.count;return animationMeshes[only?1:0].count;}
const float* game_character_camera(float aspect,float orbit,float elevation,float zoom){static futebol::render::Mat4 m;m=futebol::render::character_camera(aspect,orbit,elevation,zoom);return m.m;}
const float* game_light_matrices(){static futebol::render::Mat4 m[4];for(int i=0;i<4;++i)m[i]=futebol::render::light_matrix(i);return m[0].m;}
const float* game_shadow_casters(float x,float z){static futebol::render::ShadowCasters c;auto& s=game_simulation();c.build(x,z,s.ball(),s.alpha(),&s.duel(),&s.team());return c.data;}
void game_surface_set(unsigned k){if(k<unsigned(futebol::surface::Kind::Count))game_simulation().set_surface(static_cast<futebol::surface::Kind>(k));}
unsigned game_surface_kind(){return unsigned(game_simulation().surface_kind());}
unsigned game_particles_active(){return game_simulation().particles().active();}
const float* game_particles(){auto& sim=game_simulation();particles.build(sim.particles(),sim.surface_kind(),view,sim.alpha());return &particles.data[0].x;}
unsigned game_particles_count(){return particles.count;}
const unsigned char* game_material_pixels(){return materialLibrary.data();}
unsigned game_material_size(){return futebol::render::material_size;}
unsigned game_material_layers(){return futebol::render::material_layers;}
unsigned game_vertex_stride(){return sizeof(futebol::render::Vertex); }
const float* game_environment(){if(!environment_ready){futebol::render::varzea::build(environment);environment_ready=true;}return &environment.data[0].x;}
unsigned game_environment_count(){game_environment();return environment.count;}
const float* game_field(){auto kind=game_simulation().surface_kind();if(!ready||kind!=fieldKind){fieldKind=kind;futebol::render::build_field(field,{},kind);futebol::render::finish_field(field);ready=true;}return &field.data[0].x;}
unsigned game_field_count(){game_field();return field.count;}
const float* game_actors(float x,float z,int trail,int debug){auto& sim=game_simulation();futebol::render::begin_match_skin();futebol::render::build_dynamic(actors,x,z,{},&sim.ball(),sim.alpha(),trail!=0,sim.facing(),sim.state().velocity,debug!=0,sim.sandbox().enabled&&sim.sandbox().controlled(),&sim.duel(),&sim.team(),&sim.state(),futebol::render::match_actor,&view);futebol::render::end_match_skin();
 if(sim.match().enabled){
    using namespace futebol::render;
    auto ball=sim.ball().interpolated(sim.alpha());
    const auto& ref=sim.match().referee;
    auto position=ref.previous+(ref.position-ref.previous)*sim.alpha();
    player(actors,position.x,position.z,false,false,ref.facing,pose(ref,sim.alpha()),false,true);
    for(int side=0;side<2;side++){
        float sign=side?-1.f:1.f;
        float line=float(futebol::gameplay::Match::line(sim.team(),side));
        line=clamp(line,float(sign*ball.x)>0?float(sign*ball.x):0,52.5f);
        float z=sign*34.65f;
        player(actors,line*sign,z,false,false,{0,-sign},{},false,true);
        actors.box({line*sign+.33f,.86f,z},{.02f,.32f,.02f},{.14f,.14f,.14f});
        actors.box({line*sign+.48f,1.06f,z},{.15f,.13f,.03f},{1,.42f,.04f});
    }
 }
 return &actors.data[0].x;}
unsigned game_actors_count(){return actors.count;}
unsigned game_match_skin_count(){return futebol::render::matchSkinCount;}
const unsigned* game_match_skin_batch(unsigned i){static unsigned range[4];if(i>=futebol::render::matchSkinCount)return range;auto& b=futebol::render::matchSkinBatches[i];range[0]=b.first;range[1]=b.count;range[2]=b.key;range[3]=reinterpret_cast<unsigned>(b.vertices);return range;}
const float* game_match_skin_palette(unsigned i){return futebol::render::matchSkinBatches[i<24?i:0].palette.bones[0].m;}
const float* game_camera(float aspect,int mode,float x,float z,float zoom,float dt){auto p=game_simulation().ball().interpolated(game_simulation().alpha());view=rig.update(aspect,mode,x,z,float(p.x),float(p.z),zoom,dt);futebol::render::matchView=view;return view.m;}
}

extern "C" {

float game_animation_control(unsigned command,float value){auto& p=web_animation_player();switch(command){case 1:p.play();break;case 2:p.pause();break;case 3:p.stop();break;case 4:p.seek(value);break;case 5:p.set_speed(value);break;case 6:p.loop=value!=0;break;case 7:p.step(value<0?-1:1);break;case 8:p.advance(value);break;case 9:p.transition(futebol::render::characters::lab_clip(value>=0&&value<float(futebol::render::characters::lab_clip_count)?unsigned(value):0),.3f);break;}return p.time;}
unsigned game_animation_state(){return unsigned(web_animation_player().state);}
}

// Fixed integer interchange with the embedded profile editor. No struct
// layout or pointers to the live roster are exposed to JavaScript.
extern "C" unsigned* game_roster(unsigned id,int write){
 using namespace futebol::render::characters;
 static unsigned data[59];
 if(id>=22)return nullptr;
 auto p=roster.players[id];auto s=roster.teams[id/11];
 unsigned i=0;
 auto field=[&](unsigned& value,unsigned hi,unsigned lo=0){
  if(write){if(data[i]<lo||data[i]>hi)return false;value=data[i];}
  else data[i]=value;
  ++i;return true;
 };
 auto percent=[&](float& x,unsigned lo,unsigned hi){
  unsigned a=unsigned(x*100+.5f);if(!field(a,hi,lo))return false;x=a*.01f;return true;
 };
 auto& b=p.body;auto& f=p.face;auto& k=p.cut;auto& g=p.gear;
 if(!percent(b.height,155,210)||!percent(b.shoulders,90,110)||!percent(b.chest,88,112)||
    !percent(b.waist,88,112)||!percent(b.arms,85,115)||!percent(b.thighs,85,112)||
    !percent(b.calves,85,115)||!percent(b.legs,92,108)||!percent(b.reach,92,108))return nullptr;
 float* features[]={&f.skull,&f.jaw,&f.chin,&f.eyes,&f.spacing,&f.nose,&f.mouth,&f.ears};
 for(auto x:features)if(!percent(*x,90,110))return nullptr;
 if(!field(f.hair,3)||!field(f.beard,3)||!field(f.brow,3))return nullptr;
 for(auto& color:p.pigment)if(!field(color,0xffffff))return nullptr;
 if(!field(k.shirt,1)||!field(k.base,2)||!field(k.shorts,3)||!field(k.socks,3)||
    !field(k.sleeves,2)||!field(k.hem,2)||!field(k.fit,2)||!field(k.shortFit,2))return nullptr;
 for(auto& color:s.color)if(!field(color,0xffffff))return nullptr;
 unsigned studs=g.studs-1;
 if(!field(s.pattern,2)||!field(s.badge,2)||!field(g.boot,2)||!field(studs,1)||
    !field(g.laces,1)||!field(g.arm,2)||!field(g.width,2)||!field(g.position,2)||!field(p.style,2))return nullptr;
 g.studs=studs+1;
 for(auto& color:p.equipment)if(!field(color,0xffffff))return nullptr;
 if(!percent(g.breadth,94,110)||!field(s.captain,99,1)||!field(p.number,99,1))return nullptr;
 auto& body=game_simulation().team().bodies[id];
 unsigned strength=unsigned(body.strength*100+.5),balance=unsigned(body.balance*100+.5);
 if(!field(strength,130,70)||!field(balance,130,70)||i!=59)return nullptr;
 if(write){
  roster.assign(id,p,s);
  body.strength=strength*.01;body.balance=balance*.01;
  body.height=b.height;body.width=b.shoulders;body.legs=b.legs*b.height/1.8;
 }
 return data;
}
extern "C" unsigned game_roster_revision(){return futebol::render::characters::roster.revision;}

#include "renderer/scale_lab.hpp"
namespace {
futebol::render::ScaleLab& scale_lab(){
 static futebol::render::ScaleLab lab;
 return lab;
}
}
extern "C" {
const float* game_inspect(unsigned action,unsigned cm,unsigned tick,unsigned mode,float aspect){
 auto& lab=scale_lab();
 if(action>20||cm<155||cm>210||tick>lab.duration||mode>5||!(aspect>.1f))return nullptr;
 lab.prepare(action,cm);view=lab.cameraAt(tick,mode,aspect);lab.draw(actors,tick,&view);
 return actors.overflow?nullptr:lab.report;
}
const float* game_inspect_camera(){return view.m;}
const float* game_inspect_mesh(){return &actors.data[0].x;}
const float* game_inspect_shadows(){return scale_lab().shadows;}
}
