#pragma once
#include "renderer/characters/mannequin.hpp"

namespace futebol::render::characters {
// All dimensions below are in mm relative to Head, before athlete scaling.
struct FaceSettings {
 float skull=1,jaw=1,chin=1,eyes=1,spacing=1,nose=1,mouth=1,ears=1;
 unsigned hair=1,beard=0,brow=1;
};
enum class Pigment:unsigned char {
 Skin,Shadow,Lips,Crease,White,Iris,Pupil,Glint,Hair,Highlight,Beard,Brow
};
struct Portrait {
 Mannequin& mesh;
 FaceSettings f;
 Pigment color[4096]{};
 using P=Pigment;
 unsigned start=0;
 void paint(P c){
  while(start<mesh.count)color[start++]=c;
 }
 // Parameterize a closed volume with four elliptical sections.
 // Slope follows the curvature of the cheek, roll shapes brows and locks.
 void volume(P c,V3 center,V3 radius,float slope=0,float roll=0,int n=8){
  BodyRing prev{};
  constexpr float levels[]={.94f,.51f,-.34f,-.94f};
  constexpr float sizes[]={.34f,.87f,.97f,.35f};
  for(int k=0;k<4;k++){
   float y=levels[k]*radius.y;
   BodyRing r{};
   float dx=n==16?.92387953f:.70710678f,dz=n==16?.38268343f:.70710678f;
   float x=1,z=0;
   for(int j=0;j<n;j++){
    V3 q={radius.x*sizes[k]*x,y,radius.z*sizes[k]*z};
    if(c==P::White||c==P::Shadow)q.y*=1-.48f*z*z;
    if(c==P::Brow)q.y*=1-.36f*z*z;
    if((c==P::Hair||c==P::Highlight)&&f.hair==1){
     q.y+=6*(1-z*z);
     q.x-=18*z*z;
    }
    auto v=center+V3{q.x+slope*q.z,q.y+roll*q.z,q.z};
    r.id[j]=mesh.add(V3{0,1.65f,0}+v*.001f,rigid(Joint::Head),4);
    float next=dx*x-dz*z;z=dz*x+dx*z;x=next;
   }
   if(k)mesh.strip(prev,r,n);else mesh.cap(r,n,true);
   prev=r;
  }
  mesh.cap(prev,n,false);paint(c);
 }
 void skull(){
  // First six rings are the mannequin cranium, ending at the chin.
  for(unsigned i=0;i<144;i++){
   auto& v=mesh.vertices[i].p;
   auto r=i/24;
   V3 p=(v-mesh.shape.skullCenter())*(1000/mesh.shape.scale);
   if(r==4){p.z*=f.jaw;p.y-=3;p.x-=20*clamp(-p.x/55,0,1);}
   if(r==3)p.x-=4*clamp(p.x/60,0,1);
   if(r==5){p.z*=.9f*f.chin;p.y-=8*(f.chin-1);
    float back=clamp((78-p.x)/95,0,1);
    p.x+=12*(f.chin-1)-44*back;
    p.y+=17*back;}
   if(r>=2&&r<=5&&p.x>0){
    // Broader planes over the cheek and jaw, narrower at the temples.
    p.x+=.0024f*p.z*p.z*clamp(p.x/55,0,1);
   }
   p.z*=f.skull;
   v=mesh.shape.skullCenter()+p*(mesh.shape.scale*.001f);
  }
  paint(P::Skin);
 }
 void eye(int s){
  float u=35*f.spacing,z=s*u*f.skull,x=108-.0025f*u*u;
  float slope=-.005f*s*u/f.skull;
  float scale=f.eyes;
  volume(P::Shadow,{x-3,24,z},{7,13*scale,23*scale},slope,s*.13f,16);
  volume(P::White,{x,23,z},{6,10*scale,19*scale},slope,s*.08f,16);
  volume(P::Iris,{x+4,25,z},{3.7f,9*scale,8.7f*scale},slope,0,16);
  volume(P::Pupil,{x+7,25,z},{1.5f,5.9f*scale,5.5f*scale},slope);
  volume(P::Glint,{x+8.6f,26,z-2},{.9f,1.65f,1.55f},slope);
  for(int dir=-1;dir<=1;dir+=2)
   volume(P::Crease,{x+3+dir*slope*9,23+scale*7.8f+dir*s, z+dir*9*scale},
          {3,1.65f,11*scale},slope,.10f*s-.26f*dir);
  if(f.brow){
   float angle=f.brow==1?.22f:.065f;
   float thick=f.brow==3?3.4f:7.f;
   volume(P::Brow,{x,43,z-s*1},{7,thick,26},slope,angle*s);
   volume(P::Brow,{x-7,43+angle*17,z+s*24},{6,thick*.68f,11},-.47f*s,-.32f*s);
  }
 }
 void features(){
  for(int s=-1;s<=1;s+=2){
   eye(s);
   float z=94*f.skull*s;
   volume(P::Skin,{2,0,z},{14*f.ears,28*f.ears,13*f.ears},s*.15f,.44f*s);
   volume(P::Shadow,{11,2,z+s*3},{6*f.ears,17*f.ears,8*f.ears},0,.32f*s);
   volume(P::Skin,{14,-4,z},{5,8,5});
  }
  // Bridge, alae and tip.
  BodyRing previous{};
  struct Section{float x,y,d,w;};
  Section sections[]={{108,40,5,7},{108,18,9,8},{113,-3,14,10},
   {115,-10,17,13},{114,-16,12,15},{109,-21,6,8}};
  for(int i=0;i<6;i++){
   auto l=sections[i];
   auto r=mesh.ring(8,{l.x*.001f,1.65f+l.y*.001f,0},l.d*f.nose*.001f,l.w*f.nose*.001f,rigid(Joint::Head),4);
   if(i)mesh.strip(previous,r,8);else mesh.cap(r,8,true);
   previous=r;
  }
  mesh.cap(previous,8,false);paint(P::Skin);
  for(int s=-1;s<=1;s+=2){
   volume(P::Skin,{112,-14,s*11*f.nose},{8,5,6*f.nose});
   volume(P::Shadow,{119,-17,s*10*f.nose},{3,2,4*f.nose});
  }
  float m=f.mouth;
  volume(P::Lips,{106,-44,0},{6,4.4f,24*m},0,0,16);
  for(int s=-1;s<=1;s+=2)
   volume(P::Lips,{107,-38,s*11*m},{5,3.1f,15*m},0,-s*.12f);
  volume(P::Crease,{110,-41,0},{3,1.7f,27*m},0,0,16);
 }
 void hair(){
  if(!f.hair)return;
  // Hem descends behind the ears and ends in a short taper at the nape.
  BodyRing prev{};
  for(int i=0;i<6;i++){
   constexpr float depth[]={48,98,117,119,117,111},breadth[]={42,84,99,99,99,96};
   constexpr float y[]={157,137,101,83,76,72};
   auto r=mesh.ring(24,{-.008f,1.65f+y[i]*.001f,0},depth[i]*.001f,breadth[i]*.001f*f.skull,rigid(Joint::Head),4);
   for(auto id:r.id){
    auto& v=mesh.vertices[id].p;
    float t=clamp((.065f-v.x/mesh.shape.scale)/.17f,0,1);
    float rear=clamp(-v.x/(.11f*mesh.shape.scale),0,1);
    float front=clamp(v.x/(.10f*mesh.shape.scale),0,1);
    float length=i==5?.127f:i==4?.097f:i==3?.058f:i==2?.022f:0;
    v.y-=mesh.shape.scale*(t*length+front*front*(i>=4?.009f:0));
    if(i>=4){
     v.x+=mesh.shape.scale*((i==5?.043f:.014f)*rear+.003f*front);
     v.z*=1-(i==5?.26f:.07f)*rear;
    }
   }
   if(i)mesh.strip(prev,r,24);else mesh.cap(r,24,true);
   prev=r;
  }
  mesh.cap(prev,24,false);paint(P::Hair);
  if(f.hair==2)return;
  if(f.hair==1){
   volume(P::Hair,{30,129,-4},{83,40,85*f.skull},0,.13f,16);
   volume(P::Highlight,{63,132,5},{51,31,76*f.skull},0,.22f,16);
   volume(P::Hair,{82,114,0},{36,29,74*f.skull},0,.18f,16);
   volume(P::Highlight,{95,108,-8},{26,15,63*f.skull},0,.21f,16);
  }else{
   for(int j=-2;j<=2;j++){
    float h=159-6*j*j;
    volume(j%2?P::Hair:P::Highlight,{49,h-19,j*32*f.skull},{65,35,32*f.skull},0,-.18f*j);
    volume(P::Hair,{-30,h-20,j*29*f.skull},{62,32,37*f.skull});
   }
  }
 }
 void beard(){
  if(!f.beard)return;
  // Follow the jaw surface rather than using a fixed-size beard.
  for(int s=-1;s<=1;s+=2){
   volume(P::Beard,{110,-30,s*16*f.mouth},{6,5,18*f.mouth},-.12f*s,-.26f*s);
  }
  if(f.beard==1)return;
  BodyRing prev{};
  for(int row=0;row<4;row++){
   BodyRing r{};
   for(int j=0;j<24;j++){
    int k=j<12?j:24-j;
    auto point=[&](int ring){return (mesh.vertices[ring*24+j].p-mesh.shape.skullCenter())*(1000/mesh.shape.scale);};
    V3 a=point(3),b=point(4),c=point(5);
    float v=clamp((k-1)/4.f,0,1);
    V3 p=row==0?b+(a-b)*v:row==1?b:row==2?c:c*.78f;
    if(row==0){p.y+=k<2?-7:6;p.x+=k<2?2:0;}
    if(row==1)p.y-=10;
    if(row>=2){
     p.y-=f.beard==3?15:5;
     p.y+=k<6?k*2.f:14.f;
    }
    if(row==3)p.y-=5;
    if(k>6){
     // Close the back of the beard inside the jaw.
     float t=clamp((k-6)/3.f,0,1);
     p.x=p.x*(1-t)-t*(18+.18f*(k-9)*(k-9));
     p.z*=1-.6f*t;
     p.y+=t*35;
    }
    p.x+=row==3?-17:5;
    p.z*=1.065f;
    r.id[j]=mesh.add(V3{0,1.65f,0}+p*.001f,rigid(Joint::Head),4);
   }
   if(row)mesh.strip(prev,r,24);else mesh.cap(r,24,true);
   prev=r;
  }
  mesh.cap(prev,24,false);paint(P::Beard);
 }
 void build(){skull();features();hair();beard();}
};
}
