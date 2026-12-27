#pragma once
#include "renderer/characters/skinning.hpp"
namespace futebol::render::characters {
// Coordinates in 0.1 mm, RGB and normalized second influence in bytes.
// Source rig is not used at runtime; pair indices address rest_rig only.
struct CartoonVertex {short x,y,z;unsigned char r,g,b;unsigned short pair;unsigned char blend,material;};
#include "renderer/characters/cartoon_data_0.inc"
#include "renderer/characters/cartoon_data_1.inc"
#include "renderer/characters/cartoon_data_2.inc"
template<unsigned C,unsigned V,unsigned I> bool append_cartoon(MeshBuffer<C>& m,const CartoonVertex (&vertices)[V],const unsigned short (&indices)[I],bool keeper){
 if(I>C-m.count){m.overflow=true;return false;}
 for(unsigned i:indices){if(i>=V){m.overflow=true;return false;}const auto& p=vertices[i];float r=p.r/255.f,g=p.g/255.f,b=p.b/255.f,mat=float(p.material);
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
