#pragma once
#include "renderer/characters/skinning.hpp"
#include "renderer/characters/animation_player.hpp"

namespace futebol::render::characters {
struct Athlete {
 float height=1.80f,shoulders=1,chest=1,waist=1,arms=1,thighs=1,calves=1,legs=1,reach=1;
 BindShape shape() const {return {height/(1.8f+.85f*(legs-1)),shoulders,legs,reach,.040f};}
};
struct BodyPoint {V3 p; SkinWeight w;};
struct BodyRing {unsigned short id[24];};
struct Mannequin {
 BodyPoint vertices[4096];
 unsigned short indices[32768];
 unsigned count=0,size=0;
 bool overflow=false;
 BindShape shape;
 unsigned short add(V3 p,SkinWeight w,unsigned region){
  if(count>=4096){overflow=true;return 0;}
  vertices[count]={shape.point(p,region),w};
  return static_cast<unsigned short>(count++);
 }
 void triangle(unsigned a,unsigned b,unsigned c,bool flip){
  if(size+3>32768){overflow=true;return;}
  indices[size++]=a;indices[size++]=flip?c:b;indices[size++]=flip?b:c;
 }
 void strip(const BodyRing& a,const BodyRing& b,int n,bool flip=false,bool holes=false){
  for(int j=0;j<n;j++){
   if(holes&&((j>=4&&j<8)||(j>=16&&j<20)))continue;
   int k=(j+1)%n;
   triangle(a.id[j],a.id[k],b.id[j],flip);
   triangle(b.id[j],a.id[k],b.id[k],flip);
  }
 }
 // Ellipse in the transverse plane. Rotate the starting point to
 // align the loops around each socket without twisting the limb.
 BodyRing ring(int n,V3 center,float depth,float width,SkinWeight w,unsigned region,
               int side=1,int offset=0,float tilt=0,bool socket=false){
  BodyRing r{};
  float c=n==24?.96592583f:n==16?.92387953f:.70710678f;
  float s=n==24?.25881905f:n==16?.38268343f:.70710678f;
  float x=1,z=0;
  for(int j=0;j<n;j++){
   if(!socket||!((j>4&&j<8)||(j>16&&j<20)))
    r.id[(j+n-offset)%n]=add({center.x+depth*x,center.y+tilt*z,center.z+side*width*z},w,region);
   float next=c*x-s*z;z=s*x+c*z;x=next;
  }
  return r;
 }
 void cap(const BodyRing& r,int n,bool flip){
  for(int j=1;j<n-1;j++)triangle(r.id[0],r.id[j],r.id[j+1],flip);
 }
 void build(Athlete a){
  shape=a.shape();count=size=0;overflow=false;
  // y, forward offset, depth and half breadth. The socket starts at shoulderRow.
  struct Row{float y,x,d,w;};
  Row trunk[]={
   {1.80f,-.012f,.040f,.035f},{1.777f,-.01f,.089f,.074f},{1.72f,-.003f,.109f,.092f},
   {1.66f,.003f,.109f,.092f},{1.604f,.021f,.086f,.078f},{1.561f,.041f,.063f,.055f},
   {1.554f,.003f,.065f,.055f},{1.544f,.001f,.064f,.055f},
   {1.534f,0,.064f,.056f},{1.524f,-.001f,.065f,.057f},
   {1.514f,-.002f,.066f,.059f},{1.504f,-.003f,.068f,.063f},
   {1.494f,-.004f,.071f,.073f},{1.482f,-.004f,.077f,.095f*(.35f+.65f*a.shoulders)},
   {1.465f,-.003f,.091f,.137f*a.shoulders},{1.398f,0,.108f,.218f*a.shoulders},
   {1.36f,.006f,.124f*a.chest,.235f*a.shoulders},{1.314f,.009f,.131f*a.chest,.225f*a.shoulders},
   {1.266f,.006f,.121f*a.chest,.205f*a.shoulders},{1.222f,0,.107f*a.chest,.181f*a.shoulders},
   {1.16f,0,.099f*a.waist,.157f*a.waist},{1.09f,0,.101f*a.waist,.146f*a.waist},
   {1.024f,-.005f,.111f,.166f*a.waist},{.967f,-.012f,.126f,.189f},
   {.915f,-.012f,.121f,.202f}};
  constexpr int shoulderRow=15;
  // Neck motion shares the turn with the chest at its base and skull at its top.
  constexpr float influence[]={.88f,.72f,.54f,.35f,.16f,0,.78f,.48f,.19f};
  constexpr int rows=sizeof(trunk)/sizeof(Row);
  BodyRing body[rows];
  for(int i=0;i<rows;i++){
   auto t=trunk[i];
   SkinWeight w=region_weight({0,t.y,0},SkinRegion::Torso);
   if(i<=5)w=rigid(Joint::Head);
   else if(i<shoulderRow){
    w=i<=11?SkinWeight{3,4,influence[i-6]}:SkinWeight{2,3,influence[i-6]};
   }else{
    t.y+=shape.shoulderLift*skin_smooth((t.y-1.024f)/.242f);
   }
   bool socket=i>shoulderRow&&i<shoulderRow+4;
   body[i]=ring(24,{t.x,t.y,0},t.d,t.w,w,0,1,0,0,socket);
   if(i)strip(body[i-1],body[i],24,false,socket||i==shoulderRow+4);
  }
  cap(body[0],24,true);
  // Each thigh uses half the pelvic perimeter and the SAME four
  // edges under the pelvis. There are no independent thigh caps.
  unsigned short seam[3];
  for(int i=0;i<3;i++)seam[i]=add({-.012f+.066f*(i-1),i==1?.834f:.856f,0},rigid(Joint::Pelvis),0);
  for(int side=1;side>=-1;side-=2){
   unsigned h=side>0?11:14;
   BodyRing prev{};
   for(int j=0;j<=12;j++){
    prev.id[j]=body[rows-1].id[(24+side*j)%24];
    auto& v=vertices[prev.id[j]];
    if(j>0&&j<12)v.w={0,h,.36f*skin_smooth(side*v.p.z/(.14f*shape.scale))};
   }
   for(int j=0;j<3;j++)prev.id[13+j]=seam[j];
   float t=a.thighs,c=a.calves;
   Row leg[]={{.806f,0,.103f*t,.093f*t},{.736f,.009f,.104f*t,.090f*t},
    {.635f,.012f,.085f*t,.073f*t},{.565f,.008f,.069f,.062f},
    {.52f,.011f,.068f,.060f},{.476f,.002f,.060f,.056f},
    {.403f,-.012f,.070f*c,.063f*c},{.338f,-.019f,.073f*c,.064f*c},
    {.241f,-.014f,.054f*c,.047f*c},{.146f,-.006f,.040f,.037f},
    {.095f,0,.041f,.037f},{.069f,.029f,.093f,.046f},
    {.042f,.063f,.138f,.054f},{.012f,.065f,.143f,.055f},{0,.065f,.135f,.050f}};
   for(auto l:leg){
    auto w=region_weight({0,l.y,0},SkinRegion::Leg,side);
    if(l.y>.78f)w={0,h,.87f};
    auto r=ring(16,{l.x,l.y,side*.115f},l.d,l.w,w,h,side,-2);
    if(l.y<.095f)for(int j=0;j<16;j++){
     auto& v=vertices[r.id[j]];v.w=region_weight(v.p*(1/shape.scale),SkinRegion::Foot,side);
    }
    strip(prev,r,16,side<0);prev=r;
   }
   cap(prev,16,side<0);
   // Four edges on each side of the socket form a sixteen point loop.
   unsigned sh=side>0?5:8;
   for(int j=0;j<4;j++){
    auto at=[&](int i,int k){return body[i].id[(24+side*k)%24];};
    prev.id[j]=at(shoulderRow,4+j);prev.id[4+j]=at(shoulderRow+j,8);
    prev.id[8+j]=at(shoulderRow+4,8-j);prev.id[12+j]=at(shoulderRow+4-j,4);
   }
   for(int j=0;j<16;j++)vertices[prev.id[j]].w={2,sh,j>=9&&j<=11?.14f:.34f};
   struct Arm{float y,z,d,w,tilt;};
   float m=a.arms;
   Arm arm[]={{1.324f,.257f,.086f*m,.058f*m,.069f},{1.292f,.277f,.084f*m,.067f*m,.056f},{1.256f,.292f,.078f*m,.063f*m,.039f},
    {1.204f,.318f,.067f*m,.056f*m,.027f},{1.15f,.34f,.052f,.047f,.019f},
    {1.102f,.361f,.059f*m,.053f*m,.021f},{1.051f,.385f,.055f*m,.047f*m,.021f},
    {.954f,.43f,.039f,.035f,.014f},{.884f,.46f,.035f,.028f,.008f},
    {.836f,.473f,.046f,.026f,.004f},{.804f,.477f,.042f,.022f,0}};
   for(auto l:arm){
    auto w=region_weight({0,l.y,0},SkinRegion::Arm,side);
    if(l.y>=1.25f)w={2,sh,l.y>1.30f?.84f:1.f};
    auto r=ring(16,{.003f,l.y,side*l.z},l.d,l.w,w,sh,side,2,l.tilt);
    strip(prev,r,16,side<0);prev=r;
   }
   cap(prev,16,side<0);
   for(int j=0;j<5;j++){
    bool thumb=j==4;
    float x=thumb?.039f:.031f-.019f*j;
    float y=thumb?.842f:.813f;
    float len=thumb?.076f:(j==3?.076f:j==1?.102f:.094f);
    for(int k=0;k<4;k++){
     float f=k/3.f,d=(thumb?.014f:.010f)*(1-.32f*f);
     SkinWeight w={unsigned(side>0?17:18),unsigned((thumb?19:21)+(side<0)),f};
     auto r=ring(8,{x+(thumb?.029f*f:0),y-f*len,side*(.477f-(thumb?.041f*f:.018f*f*f))},d,d,w,sh,side);
     if(k)strip(prev,r,8,side<0);else cap(r,8,side>0);
     prev=r;
    }
    cap(prev,8,side<0);
   }
  }
 }
};
}

namespace futebol::render::characters {
inline RigPose body_pose(BindShape shape,unsigned clip,float phase){
 const auto& c=lab_clip(clip<lab_clip_count?clip:1);
 RigPose p=sample_clip(c,c.duration*clamp(phase,0,1));
 p.bind=shape;
 p.rootOffset=p.rootOffset*shape.scale;
 if(clip==44){
  float f=1-clamp((phase-.5f)*(phase-.5f)*4,0,1);
  p.rotations[11]=p.rotations[14]={0,0,.66f*f,1};
  p.rotations[12]=p.rotations[15]={0,0,-1.65f*f,1};
  p.rotations[5]=p.rotations[8]={0,0,1.95f*f,1};
  p.rotations[1]={0,0,-.25f*f,1};
  // Move the pelvis back so the ankle can level within its rotation limit.
  p.rootOffset={-.19f*f*shape.scale*shape.legScale,-.33f*f*shape.scale*shape.legScale,0};
 }
 if(clip==45){
  // Ease into each glance and pause briefly. Quaternions use half-angle tangents.
  float t=clamp(phase,0,1)*4;
  float f=t<1?skin_smooth(t):t<2?skin_smooth(2-t):t<3?-skin_smooth(t-2):-skin_smooth(4-t);
  float nod=skin_smooth(1-f*f)*skin_smooth(phase*5)*skin_smooth((1-phase)*5);
  p.rotations[2]={0,.045f*f,0,1};
  p.rotations[3]={.012f*f,.191f*f,-.024f*nod,1};
  p.rotations[4]={-.018f*f,.252f*f,-.054f*nod+.021f*f*f,1};
 }
 p.evaluate();
 if(clip==44){
  for(int side=0;side<2;side++)solve_foot(p,side==0,shape.joint(side?16:13));
 }
 return p;
}
}
