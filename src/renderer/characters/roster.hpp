#pragma once
#include "renderer/characters/identity_mesh.hpp"
#include "renderer/characters/equipment.hpp"

namespace futebol::render::characters {
struct MatchProfile {
 Athlete body{};
 FaceSettings face{};
 KitFit cut{};
 GearFit gear{};
 unsigned pigment[5]={0xd59875,0x73482b,0x372724,0x382322,0x3a241f};
 unsigned equipment[6]={0x168c91,0x72e8cf,0x152332,0xf4f7ee,0xffcc29,0x17283b};
 unsigned number=7,style=1;
};
struct Strip {unsigned color[6];unsigned pattern=0,captain=7,badge=0;};
struct Roster {
 MatchProfile players[24];
 Strip teams[2]={{{0x2876da,0x102956,0xffffff,0x142647,0x2876da,0x195498}},
                 {{0xc82a37,0x154739,0xffdf89,0xb71e32,0x124837,0x9f1b29}}};
 unsigned revision=1;
 bool captain(unsigned id)const{return id<22&&players[id].number==teams[id/11].captain;}
 void assign(unsigned id,MatchProfile profile,Strip strip){
  if(id>=22)return;
  unsigned team=id/11;
  for(unsigned i=team*11;i<team*11+11;i++)
   if(players[i].number==profile.number)players[i].number=players[id].number;
  players[id]=profile;teams[team]=strip;++revision;
 }
 constexpr Roster(){
  constexpr unsigned numbers[]={1,2,3,4,5,6,8,10,7,9,11};
  constexpr unsigned tones[]={0xe6ab81,0x854d32,0xd59875,0x623824,0xbf825b};
  for(unsigned i=0;i<24;i++){
   auto& p=players[i];p.number=numbers[i%11];p.face.hair=1+i%3;p.face.beard=i%4;
   p.pigment[0]=tones[(i+i/11)%5];p.body.height=i%11==0?1.91f:1.71f+.016f*(i%11);
   p.cut.base=i%2?0:2;p.gear.boot=1+i%2;p.gear.studs=1+i%2;
   if(i%2)p.equipment[0]=0xf3ede3;
  }
 }
};
inline Roster roster{};
inline RGB color24(unsigned c){return {float(c>>16)/255,float((c>>8)&255)/255,float(c&255)/255};}

// One reusable indexed workspace. Only expanded bind vertices stay on the GPU.
struct MatchBuilder {
 Mannequin body;
 Portrait face{body,{}};
 Kit kit;
 Equipment gear{kit};
 struct Point {V3 xyz;float a,b,t;};
 Point points[Kit::capacity];
 unsigned slot=99,revision=0;
 bool coarse=false;
 void prepare(unsigned id,bool lowDetail=false){
  if(slot==id&&revision==roster.revision&&coarse==lowDetail)return;
  coarse=lowDetail;
  slot=id;revision=roster.revision;
  auto& p=roster.players[id];body.build(p.body);
  face.start=0;face.f=p.face;face.build();
  kit.build(body,p.cut,p.gear.boot!=0);
  auto selected=p.gear;if(!roster.captain(id))selected.arm=0;
  gear.build(body,selected,lowDetail);
 }
 void deform(const RigPose& pose,bool animated){
  auto palette=skin_palette(pose);
  for(unsigned i=0;i<body.count;i++){
   auto v=body.vertices[i];auto w=v.w;
   points[i]={animated?skin_point(v.p,w,palette):v.p,float(w.a),float(w.b),w.blend};
  }
  if(animated)body.shoulders(pose,[this](unsigned i,V3 q){points[i].xyz=q;});
  kit.dress(body,points);gear.pose(body,palette,points);
 }
 template<unsigned N> void emit(MeshBuffer<N>& out,bool blue,bool keeper,bool distant=false){
  const auto& p=roster.players[slot];
  auto strip=roster.teams[blue?0:1];auto c=strip.color;
  if(keeper){
   c[0]=c[4]=c[5]=blue?0xffaf21:0x9939cf;c[1]=c[3]=0x1a2134;strip.pattern=0;
  }
  auto skin=p.pigment;
  unsigned pigments[]={skin[0],0x935637,0x994f42,0x51261d,0xfff6ed,skin[1],0x130e11,
                       0xffffff,skin[2],skin[2],skin[3],skin[4]};
  if(kit.overflow||out.count+kit.size>N){out.overflow=true;return;}
  for(unsigned i=0;i<kit.size;i++){
   unsigned j=kit.indices[i],part=kit.panels[i/3];
   if(distant&&part==Lace)continue;
   auto v=points[j];auto g=kit.graphics[j];
   unsigned color=c[0];float mat=16;
   if(part==Bare){
    unsigned pigment=j<body.count?unsigned(face.color[j]):0;
    mat=pigment>=8?15:14;color=pigments[pigment];
   }else if(part==Chest){
    float stripe=(g.z+.672f)/.128f,diag=g.y-1.255f+g.z*.8f;
    if((strip.pattern==1&&stripe-int(stripe)<.5f)||(strip.pattern==2&&diag>-.048f&&diag<.048f))color=c[1];
#ifdef __wasm__
    // Pack slot and two 9-bit print coordinates into an exact integer.
    bool front=g.x>0;
    float u=(front?-g.z:g.z)/.36f+.5f;
    unsigned s=unsigned(clamp(u,0,1)*255)+(front?0:256);
    unsigned t=unsigned(clamp((1.448f-g.y)/.4f,0,1)*511);
    mat=float(32+slot*262144+t*512+s);
#endif
   }else if(part==Trunks){
    color=c[3];
#ifdef __wasm__
    if(g.x>0&&g.z<0&&slot<22){
     unsigned s=unsigned(clamp(68-(g.z+.11f)*625,1,127));
     unsigned t=unsigned(clamp(118+(.79f-g.y)*1250,1,209));
     mat=float(32+slot*262144+t*512+s);
    }
#endif
   }
   else if(part==Sock)color=c[4];
   else if(part==Undershirt)color=c[5];
   else if(part==Collar||part==Trim)color=c[1];
   else if(part>=Upper){
    auto e=p.equipment;
    mat=part>=Band?16:part==Upper?17:18;
    if(part==Upper)color=g.x< -52||(g.y>69&&g.x<63)?e[2]:e[0];
    else if(part==Lace)color=e[3];
    else if(part==Band||part==Binding){
     color=e[part==Binding&&p.style==1?5:4];
#ifdef __wasm__
     if(p.style!=2&&part==Band){
      unsigned u=unsigned(clamp(224+(g.x-.5f)*(g.z>1.5f?480:-480),196,252));
      unsigned t=unsigned(366+g.y*80);
      mat=float(32+slot*262144+t*512+u);
     }
#endif
    }
    else color=e[part==Stud?1:2];
   }
   auto rgb=color24(color);
   out.data[out.count++]={v.xyz.x,v.xyz.y,v.xyz.z,rgb.r,rgb.g,rgb.b,v.a*32+v.b,v.t,mat};
  }
 }
};
}
