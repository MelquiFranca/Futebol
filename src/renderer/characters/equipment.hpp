#pragma once
#include "renderer/characters/kit.hpp"

namespace futebol::render::characters {
struct GearFit {
 unsigned boot=1,studs=1,laces=1,arm=1,width=1,position=1;
 float breadth=1;
};
enum GearPanel:unsigned { Upper=8,Outsole,Stud,AnkleCuff,Lace,Band,Binding };
struct Equipment {
 Kit& kit;
 GearFit fit{};
 BodyPoint bootPoints[2048];
 unsigned start=0,bandStart=0,bandRows=0,armRow=0;
 float scale=1;
 unsigned short add(V3 p,int side){
  if(kit.count>=Kit::capacity||kit.count-start>=2048){kit.overflow=true;return 0;}
  // Local design dimensions in mm. Reflect the last across the sagittal plane.
  unsigned index=kit.count++;
  auto w=region_weight(p*.001f,SkinRegion::Foot,side);
  bootPoints[index-start]={{p.x*.001f*scale,p.y*.001f*scale,side*(.115f+p.z*.001f)*scale},w};
  kit.graphics[index]={p.x,p.y,p.z,float(side)};
  return static_cast<unsigned short>(index);
 }
 void quad(unsigned a,unsigned b,unsigned c,unsigned d,unsigned part,bool flip){
  if(flip){kit.emit(a,c,b,part);kit.emit(a,d,c,part);}
  else {kit.emit(a,b,c,part);kit.emit(a,c,d,part);}
 }
 void lid(const unsigned short* row,int n,unsigned part,bool flip){
  for(int j=1;j<n-1;j++)kit.emit(row[0],row[flip?j+1:j],row[flip?j:j+1],part);
 }
 void boot(int side,bool coarse){
  // Longitudinal stations describe heel cup, waist, metatarsals and toe spring.
  struct Station {float x,w,h,rise,bias;};
  constexpr Station last[]={{-83,10,55,3,0},{-77,32,80,1,0},{-56,48,94,0,0},
   {-20,52,94,0,0},{18,51,92,0,1},{48,48,84,1,3},{78,51,71,1,4},
   {112,59,58,0,3},{143,61,50,0,1},{174,57,45,1,-2},{198,48,40,4,-6},
   {214,33,34,8,-9},{221,11,28,12,-10}};
  constexpr float lateral[]={-1,-.96f,-.8f,-.49f,0,.49f,.8f,.96f,1};
  constexpr float arch[]={0,.34f,.66f,.89f,1,.89f,.66f,.34f,0};
  unsigned short rows[13][12];
  for(int i=0;i<13;i++){
   auto s=last[i];auto* r=rows[i];
   float w=s.w*fit.breadth;
   for(int j=0;j<=8;j++)
    r[j]=add({s.x,9+s.rise+(s.h-9-s.rise)*arch[j],s.bias+w*lateral[j]},side);
   r[9]=add({s.x,s.rise-4,s.bias+.96f*w},side);
   r[10]=add({s.x,s.rise-5,s.bias},side);
   r[11]=add({s.x,s.rise-4,s.bias-.96f*w},side);
   if(i){
    auto* prev=rows[i-1];
    for(int j=0;j<12;j++){
     int k=(j+1)%12;
     quad(prev[j],prev[k],r[k],r[j],j>=8?Outsole:Upper,side<0);
    }
   }
  }
  lid(rows[0],12,Upper,side>0);lid(rows[12],12,Upper,side<0);
  // Raised heel collar with a recessed inner edge against the sock.
  unsigned short collar[4][16];
  for(int i=0;i<4;i++){
   float x=1,z=0;
   for(int j=0;j<16;j++){
    float h=(fit.boot==2?141.f:108.f)-7*x;
    float rx=i==0?65:i==1?56:i==2?52:38;
    float rz=i==0?46:i==1?48:i==2?45:34;
    collar[i][j]=add({x*rx-2,i==0?49:i==1?h-12:i==2?h:h-3,z*rz},side);
    float u=.92387953f*x-.38268343f*z;z=.38268343f*x+.92387953f*z;x=u;
   }
   if(i)for(int j=0;j<16;j++){
    int k=(j+1)%16;
    quad(collar[i-1][j],collar[i-1][k],collar[i][k],collar[i][j],AnkleCuff,side>0);
   }
  }
  // Lace bars follow the descending instep. Each end sits inside the upper.
  if(fit.laces)for(int i=0;i<5;i++){
   float x=55+14*i,h=84-(x-48)*.413f;
   unsigned short bar[5][4];
   for(int j=0;j<5;j++){
    float t=(j-2)*.5f;
    float dx=x+t*(i%2?4.f:-4.f),z=3+25*t*fit.breadth;
    float y=h+1.8f-10*t*t-.41f*(dx-x);
    for(int k=0;k<4;k++)bar[j][k]=add({dx+(k==0||k==3?-2.2f:2.2f),y+(k<2?1.6f:-1.6f),z},side);
    if(j)for(int k=0;k<4;k++)quad(bar[j-1][k],bar[j-1][(k+1)%4],bar[j][(k+1)%4],bar[j][k],Lace,side>0);
   }
   lid(bar[0],4,Lace,side<0);lid(bar[4],4,Lace,side>0);
  }
  // Four heel studs and six forefoot studs. Short studs use two extra pairs.
  for(int i=0;i<(fit.studs==2?7:5);i++)for(int sign=-1;sign<=1;sign+=2){
   constexpr float xs[]={-53,-12,98,142,183,42,68};
   constexpr float zs[]={29,32,34,41,32,29,30};
   float length=fit.studs==2?8:13;
   unsigned short stud[2][8];
   int sides=coarse?4:8;
   for(int k=0;k<2;k++){
    float x=1,z=0,r=k?7.5f:11;
    for(int j=0;j<sides;j++){
     stud[k][j]=add({xs[i]+x*r,k?-4-length:1,sign*zs[i]*fit.breadth+z*r},side);
     float u=coarse?-z:.70710678f*(x-z);z=coarse?x:.70710678f*(x+z);x=u;
    }
   }
   for(int j=0;j<sides;j++)quad(stud[0][j],stud[0][(j+1)%sides],stud[1][(j+1)%sides],stud[1][j],Stud,side<0);
   lid(stud[0],sides,Stud,side>0);lid(stud[1],sides,Stud,side<0);
  }
 }
 void build(const Mannequin& m,GearFit config,bool coarse=false){
  start=kit.count;scale=m.shape.scale;fit=config;
  if(fit.boot){boot(1,coarse);boot(-1,coarse);}
  bandStart=kit.count;bandRows=0;
  if(!fit.arm)return;
  // Stay on complete upper arm loops. Short sleeves end at loop 10.
  if(fit.arm>2||fit.width>2||fit.position>2){kit.overflow=true;fit.arm=0;return;}
  armRow=5+fit.position;
  bandRows=4+fit.width;
  unsigned first=m.upperArms[fit.arm-1].first;
  if(kit.layers[Jersey][first+8*16]&&!kit.layers[Jersey][first+11*16]&&armRow+bandRows>11)
   armRow=11-bandRows;
  if(kit.count+(bandRows+2)*17>Kit::capacity){kit.overflow=true;return;}
  for(unsigned row=0;row<bandRows+2;row++){
   float v=clamp((float(row)-1)/(bandRows-1),0,1);
   for(int j=0;j<=16;j++){
    unsigned id=kit.count++;
    kit.graphics[id]={j/16.f,v,float(fit.arm),0};
    if(j&&row)quad(id-18,id-17,id,id-1,row==1||row==bandRows+1?Binding:Band,fit.arm==2);
   }
  }
 }
 template<class Point> void pose(const Mannequin& m,const SkinPalette& palette,Point* points)const{
  for(unsigned i=start;i<bandStart;i++){
   auto v=bootPoints[i-start];auto w=v.w;
   points[i]={skin_point(v.p,w,palette),float(w.a),float(w.b),w.blend};
  }
  if(!fit.arm)return;
  unsigned first=m.upperArms[fit.arm-1].first+16*armRow;
  for(unsigned row=0;row<bandRows+2;row++){
   unsigned ring=first+16*unsigned(clamp(float(row)-1,0,bandRows-1));
   V3 center{};
   for(int j=0;j<16;j++)center=center+points[ring+j].xyz*(1.f/16);
   for(int j=0;j<=16;j++){
    unsigned src=ring+((j+10)%16),id=bandStart+17*row+j;
    unsigned layer=kit.layers[Jersey][src];
    if(!layer)layer=kit.layers[Compression][src];
    points[id]=points[layer?layer:src];
    float gap=row==0||row==bandRows+1?.0005f:.005f;
    points[id].xyz=points[id].xyz+unit(points[id].xyz-center)*(gap*scale);
   }
  }
 }
};
}
