#pragma once
#include "renderer/characters/skinning.hpp"
namespace futebol::render::characters {
// Coordinates in 0.1 mm, RGB and normalized second influence in bytes.
// Source rig is not used at runtime; pair indices address rest_rig only.
struct CartoonVertex {short x,y,z;unsigned char r,g,b;unsigned short pair;unsigned char blend,material;};
#include "renderer/characters/cartoon_data_0.inc"
#include "renderer/characters/cartoon_data_1.inc"
#include "renderer/characters/cartoon_data_2.inc"
// R5.1 exports separate capped pieces. Fit their shared ring heights before
// skinning so all LODs and both rendering paths use the same bind geometry.
inline CartoonVertex fit_cartoon(CartoonVertex p){
 const int side=p.z<0?-1:1;
 const auto hip=side>0?Joint::HipL:Joint::HipR;
 if(p.material==14 && p.y==7531 && side*p.z<3000){
  // Embed the thigh inside the cuff. Both rings follow the hip rigidly.
  p.y=8750;
  p.z+=side*40;
  p.pair=unsigned(hip)*33;
  p.blend=0;
 }else if(p.material==16 && side*p.z<3000){
  switch(p.y){
   case 8592: p.y=7900; break;
   case 8791: p.y=8100; break;
   case 9646: case 10265:{
    // Anchor the inseam to the pelvis while the outer fabric swings.
    float lateral=skin_smooth((side*p.z-350)/1300.f);
    p.blend=static_cast<unsigned char>(lateral*(p.y==9646?175:55));
    p.pair=unsigned(hip);
    p.z-=side*(p.y==9646?410:260)*(1-lateral);
    p.x*=1.12f;
    break;
   }
   case 10868: p.x*=1.14f; p.z*=1.08f; break;
   case 9611: p.y=10400; p.x*=.89f; p.z*=.89f; break;
   case 9864: p.y=10850; p.x*=1.08f; p.z*=1.06f; p.blend=0; break;
  }
 }
 // Lower the head and taper the neck displacement into the collar.
 if(p.y>14826) p.y-=350*skin_smooth((p.y-14826)/690.f);
 return p;
}
template<unsigned C,unsigned V,unsigned I> bool append_cartoon(MeshBuffer<C>& m,const CartoonVertex (&vertices)[V],const unsigned short (&indices)[I],bool keeper){
 if(I>C-m.count){m.overflow=true;return false;}
 for(unsigned i:indices){if(i>=V){m.overflow=true;return false;}const auto p=fit_cartoon(vertices[i]);float r=p.r/255.f,g=p.g/255.f,b=p.b/255.f,mat=float(p.material);
 // The goalkeeper keeps the same topology; distinguish its kit and gloves.
 if(keeper&&mat==16.f&&b>2*r&&g>1.5f*r){float s=b/.95f;r=.12f*s;g=.48f*s;b=.22f*s;}
 unsigned a=p.pair/32,bb=p.pair%32;
 if(keeper&&mat==14.f&&a>=17&&a<=22&&bb>=17&&bb<=22){r=.85f;g=.86f;b=.84f;mat=18.f;}
 m.data[m.count++]={p.x*.0001f,p.y*.0001f,p.z*.0001f,r,g,b,float(p.pair),p.blend/255.f,mat};
 }
 return true;
}
template<unsigned C> bool build_cartoon(MeshBuffer<C>& m,CharacterLOD lod=CharacterLOD::Full,bool keeper=false){
 switch(lod){case CharacterLOD::Full:return append_cartoon(m,cartoon_vertices_0,cartoon_indices_0,keeper);case CharacterLOD::Medium:return append_cartoon(m,cartoon_vertices_1,cartoon_indices_1,keeper);default:return append_cartoon(m,cartoon_vertices_2,cartoon_indices_2,keeper);}
}
}
