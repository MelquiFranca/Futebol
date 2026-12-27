#pragma once
#include "renderer/characters/roster.hpp"
namespace futebol::render::characters {
// Cluster in bind space once per mesh change. Corners retain their own
// material and print coordinates. Every copy of a seam gets the same
// position AND skin weights so the seam stays closed throughout a clip.
struct MatchClusters {
 static constexpr unsigned buckets=Kit::capacity*2;
 struct Cell {int x,y,z; unsigned first;};
 Cell cells[buckets];
 unsigned short remap[Kit::capacity];
 void build(const MatchBuilder& model, bool farView){
  for(auto& cell:cells)cell.first=0;
  float step=(farView?.045f:.021f)*model.body.shape.scale;
  for(unsigned i=0;i<model.kit.count;i++){
   V3 p=model.points[i].xyz;
   // Separate boots from shin geometry and keep the band over the sleeve.
   int layer=i>=model.gear.bandStart?2:i>=model.gear.start?1:0;
   float inv=(layer?1.5f:1.f)/step;
   int x=int(256+p.x*inv),y=int(256+p.y*inv)+layer*1024,z=int(256+p.z*inv);
   unsigned h=(unsigned(x)*73856093u^unsigned(y)*19349663u^unsigned(z)*83492791u)&(buckets-1);
   while(cells[h].first&&(cells[h].x!=x||cells[h].y!=y||cells[h].z!=z))h=(h+1)&(buckets-1);
   if(!cells[h].first)cells[h]={x,y,z,i+1};
   remap[i]=static_cast<unsigned short>(cells[h].first-1);
  }
 }
 template<unsigned N> void reduce(const MatchBuilder& model,MeshBuffer<N>& mesh){
  if(mesh.overflow||model.kit.overflow)return;
  build(model,model.coarse);
  unsigned src=0,dst=0;
  for(unsigned i=0;i<model.kit.size;i+=3){
   if(model.kit.panels[i/3]==Lace)continue;
   auto ids=model.kit.indices+i;
   unsigned a=remap[ids[0]],b=remap[ids[1]],c=remap[ids[2]];
   if(a!=b&&a!=c&&b!=c){
    for(unsigned k=0;k<3;k++){
     auto v=mesh.data[src+k];auto q=model.points[remap[ids[k]]];
     v.x=q.xyz.x;v.y=q.xyz.y;v.z=q.xyz.z;v.u=q.a*32+q.b;v.v=q.t;
     mesh.data[dst++]=v;
    }
   }
   src+=3;
  }
  mesh.count=dst;
 }
};
}
