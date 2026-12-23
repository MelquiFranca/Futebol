#pragma once
#include "renderer/playground.hpp"
namespace futebol::render::characters {
struct ModelVertex { V3 position,normal; float u,v; };
template<unsigned V,unsigned I> struct IndexedMesh {
 ModelVertex vertices[V]{}; unsigned indices[I]{};
 unsigned vertexCount=0,indexCount=0; bool overflow=false;
 void clear(){vertexCount=indexCount=0;overflow=false;}
 unsigned add(V3 p,float u,float v){if(vertexCount==V){overflow=true;return V;}unsigned i=vertexCount++;vertices[i]={p,{0,0,0},u,v};return i;}
 bool triangle(unsigned a,unsigned b,unsigned c){
  if(a>=vertexCount||b>=vertexCount||c>=vertexCount||indexCount+3>I){overflow=true;return false;}
  V3 n=cross(vertices[b].position-vertices[a].position,vertices[c].position-vertices[a].position);
  if(dot(n,n)<1e-16f)return false;
  indices[indexCount++]=a;indices[indexCount++]=b;indices[indexCount++]=c;return true;
 }
 void normals(){for(unsigned i=0;i<vertexCount;++i)vertices[i].normal={0,0,0};
  for(unsigned i=0;i<indexCount;i+=3){auto a=indices[i],b=indices[i+1],c=indices[i+2];auto n=cross(vertices[b].position-vertices[a].position,vertices[c].position-vertices[a].position);for(unsigned j=0;j<3;++j){auto& v=vertices[indices[i+j]];v.normal=v.normal+n;}}
  for(unsigned i=0;i<vertexCount;++i)vertices[i].normal=unit(vertices[i].normal);
 }
 // Compatibility bridge to the existing nine-float renderer. Smooth normals
 // are baked into vertex color until the dedicated character shader arrives.
 template<unsigned C> bool append(MeshBuffer<C>& out,RGB color,Material mat=Material::Plain)const{
  if(overflow||indexCount>C-out.count){out.overflow=true;return false;}
  for(unsigned i=0;i<indexCount;++i){const auto& v=vertices[indices[i]];float shade=.55f+.45f*clamp(dot(v.normal,unit({-.35f,.85f,.39f})),0,1);auto p=v.position;out.data[out.count++]={p.x,p.y,p.z,color.r*shade,color.g*shade,color.b*shade,v.u,v.v,float(mat)};}return true;
 }
};
// Closed circular platform, with separate vertices for hard cap edges and UV seam.
inline void pedestal(IndexedMesh<256,768>& m){
 m.clear();constexpr unsigned N=32;constexpr float co=.98078528f,si=.19509032f;
 float x=1,z=0;for(unsigned i=0;i<=N;++i){if(i==N){x=1;z=0;}float u=float(i)/N;m.add({x*.85f,-.22f,z*.85f},u,0);m.add({x*.85f,-.02f,z*.85f},u,1);float nx=x*co-z*si;z=x*si+z*co;x=nx;}
 for(unsigned i=0;i<N;++i){unsigned a=2*i;m.triangle(a,a+1,a+3);m.triangle(a,a+3,a+2);}
 for(unsigned cap=0;cap<2;++cap){float y=cap?-.02f:-.22f;unsigned center=m.add({0,y,0},.5f,.5f),start=m.vertexCount;for(unsigned i=0;i<N;++i){auto p=m.vertices[2*i].position;m.add({p.x,y,p.z},.5f+p.x/1.7f,.5f+p.z/1.7f);}for(unsigned i=0;i<N;++i){unsigned a=start+i,b=start+(i+1)%N;if(cap)m.triangle(center,b,a);else m.triangle(center,a,b);}}
 m.normals();for(unsigned k=0;k<2;++k){auto n=unit(m.vertices[k].normal+m.vertices[2*N+k].normal);m.vertices[k].normal=m.vertices[2*N+k].normal=n;}
}
}
