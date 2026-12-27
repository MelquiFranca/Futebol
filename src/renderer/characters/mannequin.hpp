#pragma once
#include "renderer/characters/skinning.hpp"
#include "renderer/characters/animation_player.hpp"

namespace futebol::render::characters {
struct Athlete {
 float height=1.80f,shoulders=1,chest=1,waist=1,arms=1,thighs=1,calves=1,legs=1,reach=1;
 BindShape shape() const {return {height/(1.8f+.85f*(legs-1)),.84f*shoulders,legs,reach,.040f};}
};
struct BodyPoint {V3 p; SkinWeight w;};
struct BodyRing {unsigned short id[24];};
struct Mannequin {
 // Indexed spans let garments reuse the anatomical seams without
 // relying on vertex numbers or inferring body regions from colour.
 struct Band { unsigned begin,end; };
 Band trunkBands[25],armBands[2][20],legBands[2][15];
 unsigned footEnd[2];
 BodyPoint vertices[4096];
 unsigned short indices[32768];
 unsigned count=0,size=0;
 bool overflow=false;
 BindShape shape;
 static constexpr unsigned capRows=13;
 struct UpperArm {
  BodyRing socket;
  unsigned first;
  struct Loop{V3 center,normal;} rows[capRows];
 } upperArms[2];
 // A rotating humerus must not wind the shoulder cap around its axis.
 // Cancel the roll in the section plane at the socket, then return it
 // gradually before the elbow. Rotating full sections preserves volume.
 template<class Write> void shoulders(const RigPose& pose,Write write)const{
  for(unsigned side=0;side<2;side++){
   const unsigned sh=side?8:5;
   const auto& s=upperArms[side];
   auto q=constrain_rotation(sh,pose.rotations[sh]);
   auto roll=normalized(Quat{0,0,q.z,q.w});
   V3 pivot=shape.joint(sh);
   V3 chest=pose.position(2);
   float lift=shoulderRise(shape,q);
   V3 cap[capRows+1][16];
   if(lift>0){
    for(int k=0;k<16;k++){
     auto index=s.socket.id[k];
     auto v=vertices[index];
     auto local=v.p-shape.joint(2);
     float amount=skin_smooth((v.p.y-pivot.y)/(.15f*shape.scale)+.52f);
     float lateral=skin_smooth((v.p.z/pivot.z-.58f)/.29f);
     local.y+=lift*(.12f+.55f*amount)*lateral;
     cap[0][k]=transform_point(pose.global[2],local);
     write(index,cap[0][k]);
    }
   }
   for(unsigned i=0;i<capRows;i++){
    auto row=s.rows[i];
    float fraction=1-i/float(capRows);
    auto correction=nlerp({},Quat{0,0,-roll.z,roll.w},fraction);
    auto axis=row.normal*(side?-correction.z:correction.z);
    auto orient=compose(q,{axis.x,axis.y,axis.z,correction.w});
    auto center=transform_point(pose.global[sh],row.center-pivot);
    auto local=joint_matrix({},orient);
    for(int k=0;k<16;k++){
     auto index=s.first+i*16+k;
     auto radial=transform_point(local,vertices[index].p-row.center);
     cap[i+1][k]=center+transform_point(pose.global[2],radial)-chest;
    }
   }
   // Ease the centre line only: contracting the rings would pinch the axilla.
   if(lift>0){
    V3 centers[capRows+1]{};
    for(unsigned j=0;j<=capRows;j++)
     for(auto point:cap[j])centers[j]=centers[j]+point*(1.f/16);
    float amount=.22f*lift/(shape.scale*shape.shoulderLift);
    for(unsigned j=1;j<capRows;j++){
     auto offset=(centers[j-1]+centers[j+1]-centers[j]*2)*amount;
     for(auto& point:cap[j])point=point+offset;
    }
   }
   for(unsigned i=0;i<capRows;i++)for(unsigned j=0;j<16;j++)
    write(s.first+16*i+j,cap[i+1][j]);
  }
 }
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
   {1.465f,-.003f,.091f,.137f*a.shoulders},{1.398f,0,.108f,.184f*a.shoulders},
   {1.36f,.006f,.124f*a.chest,.205f*a.shoulders},{1.314f,.009f,.131f*a.chest,.204f*a.shoulders},
   {1.266f,.006f,.121f*a.chest,.195f*a.shoulders},{1.222f,0,.107f*a.chest,.181f*a.shoulders},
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
   unsigned begin=size;
   if(i)strip(body[i-1],body[i],24,false,socket||i==shoulderRow+4);
   trunkBands[i]={begin,size};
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
   unsigned legRow=0;
   for(auto l:leg){
    auto w=region_weight({0,l.y,0},SkinRegion::Leg,side);
    if(l.y>.78f)w={0,h,.87f};
    auto r=ring(16,{l.x,l.y,side*.115f},l.d,l.w,w,h,side,-2);
    if(l.y<.095f)for(int j=0;j<16;j++){
     auto& v=vertices[r.id[j]];v.w=region_weight(v.p*(1/shape.scale),SkinRegion::Foot,side);
    }
    unsigned begin=size;
    strip(prev,r,16,side<0);prev=r;
    legBands[side<0][legRow++]={begin,size};
   }
   cap(prev,16,side<0);
   footEnd[side<0]=size;
   // Four edges on each side of the socket form a sixteen point loop.
   unsigned sh=side>0?5:8;
   for(int j=0;j<4;j++){
    auto at=[&](int i,int k){return body[i].id[(24+side*k)%24];};
    prev.id[j]=at(shoulderRow,4+j);prev.id[4+j]=at(shoulderRow+j,8);
    prev.id[8+j]=at(shoulderRow+4,8-j);prev.id[12+j]=at(shoulderRow+4-j,4);
   }
   // Anchor the socket on the chest before the pose-dependent correction.
   for(int j=0;j<16;j++)vertices[prev.id[j]].w=rigid(Joint::Chest);
   auto& armSection=upperArms[side>0?0:1];
   armSection.socket=prev;
   armSection.first=count;
   struct Arm{float y,z,d,w,tilt;};
   float m=a.arms;
   Arm arm[]={
    {1.318f,.253f,.074f*m,.009f,.076f},
    {1.312f,.262f,.076f*m,.017f,.075f},
    {1.304f,.271f,.078f*m,.026f,.073f},
    {1.295f,.279f,.079f*m,.034f,.070f},
    {1.286f,.285f,.079f*m,.042f,.065f},
    {1.276f,.291f,.078f*m,.048f,.058f},
    {1.265f,.296f,.076f*m,.053f,.049f},
    {1.253f,.301f,.074f*m,.055f,.041f},
    {1.241f,.305f,.071f*m,.056f,.034f},
    {1.229f,.310f,.068f*m,.056f,.030f},
    {1.216f,.316f,.066f*m,.055f,.026f},
    {1.203f,.322f,.063f*m,.054f,.024f},
    {1.189f,.328f,.060f*m,.051f,.022f},
    {1.15f,.34f,.052f,.047f,.019f},
    {1.102f,.361f,.059f*m,.053f*m,.021f},{1.051f,.385f,.055f*m,.047f*m,.021f},
    {.954f,.43f,.039f,.035f,.014f},{.884f,.46f,.035f,.028f,.008f},
    {.836f,.473f,.046f,.026f,.004f},{.804f,.477f,.042f,.022f,0}};
   unsigned row=0;
   for(auto l:arm){
    auto w=region_weight({0,l.y,0},SkinRegion::Arm,side);
    if(row<capRows)w={2,sh,.38f+.62f*skin_smooth(row/8.f)};
    auto r=ring(16,{.003f,l.y,side*l.z},l.d,l.w,w,sh,side,2,l.tilt);
    if(row<capRows){
     auto& loop=armSection.rows[row];
     loop.center=shape.point({.003f,l.y,side*l.z},sh);
     loop.normal=unit(V3{0,-l.w,side*l.tilt});
    }
    unsigned begin=size;
    strip(prev,r,16,side<0);prev=r;
    armBands[side<0][row++]={begin,size};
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
 if(clip==46){
  float t=.21f*skin_smooth(1-(phase*2-1)*(phase*2-1));
  p.rotations[13]=p.rotations[16]={0,0,-t,1};
  p.rotations[23]=p.rotations[24]={0,0,t,1};
  p.evaluate();
  p.rootOffset=p.rootOffset+shape.joint(23)-p.position(23);
 }
 p.evaluate();
 if(clip==44){
  for(int side=0;side<2;side++)solve_foot(p,side==0,shape.joint(side?16:13));
 }
 return p;
}
}
