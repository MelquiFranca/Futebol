#include "renderer/characters/identity_mesh.hpp"
#include "renderer/characters/equipment.hpp"
using namespace futebol::render;
using namespace futebol::render::characters;
namespace {
 Mannequin body;
 Portrait portrait{body,{}};
 struct Point {V3 xyz;float a,b,t;};
 Point points[Kit::capacity];
 Kit kit; KitFit fit; Equipment gear{kit}; GearFit chosen;
 V3 bones[joint_count*2];
}
extern "C" {
const Pigment* face(float skull,float jaw,float chin,float eyes,float spacing,float nose,float mouth,float ears,unsigned hair,unsigned beard,unsigned brow){
 portrait.f={skull,jaw,chin,eyes,spacing,nose,mouth,ears,hair,beard,brow};
 return portrait.color;
}
void equipment(unsigned boot,unsigned studs,unsigned laces,unsigned arm,unsigned width,unsigned position,float breadth){
 chosen={boot,studs,laces,arm,width,position,breadth};
}
void clothing(unsigned shirt,unsigned base,unsigned shorts,unsigned socks,unsigned sleeves,unsigned hem,unsigned cut,unsigned width,unsigned reveal){
 fit={shirt,base,shorts,socks,sleeves,hem,cut,width,reveal!=0};
}
const Kit::Graphic* graphics(){return kit.graphics;}
const unsigned char* panels(){return kit.panels;}
unsigned build(float height,float shoulders,float chest,float waist,float arms,float thighs,float calves,float legs,float reach){
 body.build({height,shoulders,chest,waist,arms,thighs,calves,legs,reach});
 portrait.start=0;portrait.build();
 kit.build(body,fit,chosen.boot!=0);
 gear.build(body,chosen);
 return kit.overflow?0:kit.count;
}
unsigned body_count(){return body.count;}
unsigned index_count(){return kit.size;}
const unsigned short* indices(){return kit.indices;}
const V3* skeleton(){return bones;}
float duration(unsigned i){return i==45?4.f:i<lab_clip_count?lab_clip(i).duration:2.f;}
const Point* pose(unsigned clip,float phase){
 auto p=body_pose(body.shape,clip,phase);
 auto palette=skin_palette(p);
 float floor=100;
 for(unsigned i=0;i<body.count;i++){
  auto v=body.vertices[i];
  V3 q=skin_point(v.p,v.w,palette);
  points[i]={q,float(v.w.a),float(v.w.b),v.w.blend};
  if(q.y<floor)floor=q.y;
 }
 body.shoulders(p,[](unsigned i,V3 q){points[i].xyz=q;});
 kit.dress(body,points);
 gear.pose(body,palette,points);
 for(unsigned i=gear.start;i<gear.bandStart;i++)if(points[i].xyz.y<floor)floor=points[i].xyz.y;
 // Compensate for sole penetration only. Preserve airborne poses.
 float lift=floor<0?-floor:0;
 for(unsigned i=0;i<kit.count;i++)points[i].xyz.y+=lift;
 for(unsigned j=0;j<joint_count;j++){
  bones[2*j]=p.position(j)+V3{0,lift,0};
  bones[2*j+1]=bones[2*(j?rest_rig[j].parent:0)];
 }
 return points;
}
}
