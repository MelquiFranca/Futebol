#include "renderer/characters/identity_mesh.hpp"
using namespace futebol::render;
using namespace futebol::render::characters;
namespace {
 Mannequin body;
 Portrait portrait{body,{}};
 struct Point {V3 xyz;float a,b,t;};
 Point points[4096];
 V3 bones[joint_count*2];
}
extern "C" {
const Pigment* face(float skull,float jaw,float chin,float eyes,float spacing,float nose,float mouth,float ears,unsigned hair,unsigned beard,unsigned brow){
 portrait.f={skull,jaw,chin,eyes,spacing,nose,mouth,ears,hair,beard,brow};
 return portrait.color;
}
unsigned build(float height,float shoulders,float chest,float waist,float arms,float thighs,float calves,float legs,float reach){
 body.build({height,shoulders,chest,waist,arms,thighs,calves,legs,reach});
 portrait.start=0;portrait.build();
 return body.overflow?0:body.count;
}
unsigned index_count(){return body.size;}
const unsigned short* indices(){return body.indices;}
const V3* skeleton(){return bones;}
float duration(unsigned i){return i<lab_clip_count?lab_clip(i).duration:2.f;}
const Point* pose(unsigned clip,float phase){
 auto p=body_pose(body.shape,clip,phase);
 if(clip==45){
  float x=phase*2-1;
  float turn=3.1f*x*(1-x*x);
  p.rotations[3]={0,.14f*turn,0,1};
  p.rotations[4]={.09f*turn,.43f*turn,.17f*(1-x*x)*(1-5*x*x),1};
  p.evaluate();
 }
 auto palette=skin_palette(p);
 float floor=100;
 for(unsigned i=0;i<body.count;i++){
  auto v=body.vertices[i];
  V3 q=skin_point(v.p,v.w,palette);
  points[i]={q,float(v.w.a),float(v.w.b),v.w.blend};
  if(q.y<floor)floor=q.y;
 }
 // Compensate for sole penetration only. Preserve airborne poses.
 float lift=floor<0?-floor:0;
 for(unsigned i=0;i<body.count;i++)points[i].xyz.y+=lift;
 for(unsigned j=0;j<joint_count;j++){
  bones[2*j]=p.position(j)+V3{0,lift,0};
  bones[2*j+1]=bones[2*(j?rest_rig[j].parent:0)];
 }
 return points;
}
}
