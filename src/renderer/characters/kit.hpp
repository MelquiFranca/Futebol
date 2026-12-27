#pragma once
#include "renderer/characters/mannequin.hpp"

namespace futebol::render::characters {
// All lengths select complete anatomical loops. The game keeps graphics
// (team palette, badge and lettering) independent of the athlete's cut.
struct KitFit {
 unsigned shirt=1,base=2,shorts=2,socks=2;
 unsigned sleeves=1,hem=1,fit=1,shortFit=1;
 bool reveal=false;
};
enum Fabric:unsigned { Bare,Jersey,Compression,Shorts,Stocking };
enum Panel:unsigned { Plain,Chest,Sleeve,Undershirt,Trunks,Sock,Collar,Trim };
struct ClothVertex {unsigned source;float allowance;};
struct Kit {
 static constexpr unsigned capacity=8192,limit=49152;
 unsigned short indices[limit];
 unsigned char panels[limit/3+1];
 // The xyz position in bind space is a separate graphics attribute.
 struct Graphic {float x,y,z,band;};
 Graphic graphics[capacity];
 ClothVertex cloth[capacity];
 unsigned count,size,garmentEnd;
 bool overflow;
 friend struct Equipment;
 private:
 unsigned short layers[5][4096];
 unsigned char owner[limit/3+1],panel[limit/3+1];
 float band[4096];
 V3 normals[4096];
 struct Edge {unsigned short end,layer;int next;};
 Edge edges[limit];
 int heads[4096];
 unsigned edgeCount;
 void mark(Mannequin::Band range,unsigned material,unsigned zone){
  for(unsigned i=range.begin;i<range.end;i+=3){
   owner[i/3]=material;panel[i/3]=zone;
  }

 }
 void emit(unsigned a,unsigned b,unsigned c,unsigned zone){
  if(size+3>limit){overflow=true;return;}
  panels[size/3]=zone;
  indices[size++]=a;indices[size++]=b;indices[size++]=c;
 }
 unsigned vertex(unsigned src,unsigned layer,const KitFit& f,float scale){
  if(!layer)return src;
  auto& id=layers[layer][src];
  if(id)return id;
  if(count>=capacity){overflow=true;return src;}
  id=count++;
  auto g=graphics[src];
  float gap=.004f;
  if(layer==Jersey){
   float waist=skin_smooth((1.29f-g.y)/.22f)*skin_smooth((.28f-(g.z<0?-g.z:g.z))/.08f);
   gap=.011f+.006f*f.fit+waist*(.012f+.010f*f.fit);
   if(g.y<1.09f)gap-=waist*skin_smooth((1.09f-g.y)/.125f)*(.010f+.009f*f.fit);
   if(g.y<1.05f)gap=clamp(gap,.017f,.034f);
   if(g.y>1.46f)gap=.008f;
  }else if(layer==Shorts){
   gap=.009f+.006f*f.shortFit+skin_smooth((.79f-g.y)/.16f)*.014f;
   // Keep fabric on either side of the inseam from filling the gap.
   if(g.y<.94f)gap*=.37f+.63f*skin_smooth((g.z<0?-g.z:g.z)/.085f);
   if(g.y>1.f)gap=.009f;
  }else if(layer==Stocking)gap=.005f;
  cloth[id]={src,gap*scale};
  graphics[id]=g;
  return id;
 }
 public:
 void build(const Mannequin& m,KitFit f,bool boots=false){
  count=m.count;size=edgeCount=0;overflow=m.overflow;
  for(unsigned i=0;i<m.size/3;i++)owner[i]=panel[i]=0;
  for(unsigned i=0;i<m.count;i++){
   for(auto& layer:layers)layer[i]=0;
   heads[i]=-1;band[i]=0;
   V3 p=m.vertices[i].p*(1/m.shape.scale);
   graphics[i]={p.x,p.y-.85f*(m.shape.legScale-1),p.z,0};
  }
  // Outer layers take precedence only on fully covered triangles.
  for(unsigned i=13;i<=24;i++){
   if(f.base&&i<=22)mark(m.trunkBands[i],Compression,Undershirt);
   if(f.shorts&&i>=22)mark(m.trunkBands[i],Shorts,Trunks);
   if(f.shirt&&i<=22+f.hem)mark(m.trunkBands[i],Jersey,i==13?Collar:Chest);
  }
  for(int side=0;side<2;side++){
   unsigned sleeveEnd=f.sleeves==2?17:f.sleeves==1?13:10;
   for(unsigned i=0;i<=17;i++){
    auto r=m.armBands[side][i];
    if(f.base&&i<=(f.base==2?17u:13u))mark(r,Compression,Undershirt);
    if(f.shirt&&i<=sleeveEnd)mark(r,Jersey,i==sleeveEnd?Trim:Sleeve);
   }
   for(unsigned i=0;i<15;i++){
    auto r=m.legBands[side][i];
    if(f.shorts&&i<=f.shorts){
     mark(r,Shorts,Trunks);
     // Every thigh loop starts at -45 degrees. The lateral meridian
     // is vertex 6 on both the 16-point leg and half of the pelvic ring.
     for(unsigned j=r.begin;j<r.end;j+=6){
      unsigned sector=(j-r.begin)/6;
      if(sector==6){
       band[m.indices[j]]=1;
       band[m.indices[j+3]]=1;
      }
     }
    }
    unsigned top=8-f.socks;
    if(f.socks&&i>=top){
     if(i==14)r.end=m.footEnd[side];
     mark(r,Stocking,Sock);
     for(unsigned j=r.begin;j<r.end;j++)if(i==top||i==top+1){
      auto src=m.indices[j];
      band[src]=i==top?1.f:0.f;
     }
    }
   }
  }
  for(unsigned i=0;i<m.count;i++)graphics[i].band=band[i];
  for(unsigned i=0;i<m.size;i+=3){
   // The boot covers everything distal to the ankle loop.
   if(boots && ((i>=m.legBands[0][11].begin&&i<m.footEnd[0])||
                (i>=m.legBands[1][11].begin&&i<m.footEnd[1])))continue;
   unsigned layer=owner[i/3];
   const auto* tri=m.indices+i;
   unsigned ids[3];
   for(unsigned j=0;j<3;j++)ids[j]=vertex(tri[j],layer,f,m.shape.scale);
   emit(ids[0],ids[1],ids[2],panel[i/3]);
   if(layer&&f.reveal)emit(tri[0],tri[1],tri[2],Plain);
   // Join only edges where two adjacent triangles use different layers.
   for(unsigned j=0;j<3;j++){
    unsigned a=tri[j],b=tri[(j+1)%3];
    int e=heads[b];
    while(e>=0&&edges[e].end!=a)e=edges[e].next;
    if(e<0){
     edges[edgeCount]={static_cast<unsigned short>(b),static_cast<unsigned short>(layer),heads[a]};
     heads[a]=edgeCount++;
    }else if(edges[e].layer!=layer){
     unsigned c=vertex(a,edges[e].layer,f,m.shape.scale),d=vertex(b,edges[e].layer,f,m.shape.scale);
     unsigned rim=layer==Shorts||edges[e].layer==Shorts?Trunks:Trim;
     emit(ids[(j+1)%3],ids[j],c,rim);
     emit(ids[(j+1)%3],c,d,rim);
    }
   }
  }
  garmentEnd=count;
 }
 // Apply offsets to the corrected surface, including the moving shoulder.
 template<class Point> void dress(const Mannequin& m,Point* p){
  if(garmentEnd==m.count)return;
  for(unsigned i=0;i<m.count;i++)normals[i]={};
  for(unsigned i=0;i<m.size;i+=3){
   const auto* t=m.indices+i;
   V3 a=p[t[0]].xyz;
   V3 n=unit(cross(p[t[1]].xyz-a,p[t[2]].xyz-a));
   for(unsigned j=0;j<3;j++)normals[t[j]]=normals[t[j]]+n;
  }
  for(unsigned i=m.count;i<garmentEnd;i++){
   auto v=cloth[i];p[i]=p[v.source];
   auto q=p[i].xyz+unit(normals[v.source])*v.allowance;
   if(q.y<0)q.y=0;
   p[i].xyz=q;
  }
 }
};
}
