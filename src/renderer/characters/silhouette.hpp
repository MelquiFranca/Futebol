#pragma once
#include "renderer/characters/proportions.hpp"
namespace futebol::render::characters {
struct ProfileRing {float y,x,z,depth,width;float chest=0,back=0,abdomen=0,triceps=0;};
// Paired pectoral and dorsal volumes, with a shallow central groove.
// The angular modulation is continuous across the UV seam.
inline V3 profile_point(ProfileRing r,float x,float z){
 float lateral=z*z,front=clamp(x,0,1),rear=clamp(-x,0,1);
 float paired=4*lateral*(1-lateral);
 return {r.x+x*r.depth+front*(r.chest*paired+r.abdomen*(1-lateral))-rear*(r.back*paired+r.triceps*(.75f+.25f*paired)),r.y,r.z+z*r.width};
}
inline constexpr ProfileRing torso_profile[]={
 {.955f,-.006f,0,.12f,.17f},
 {.985f,-.004f,0,.126f,.173f},
 {1.025f,.002f,0,.119f,.155f,0,0,.009f},
 {1.075f,.008f,0,.111f,.145f,0,.006f,.012f},
 {1.12f,.008f,0,.117f,.153f,0,.012f,.009f},
 {1.17f,.004f,0,.128f,.177f,.005f,.018f,.004f},
 {1.22f,0,0,.142f,.205f,.014f,.023f},
 {1.27f,-.003f,0,.151f,.228f,.027f,.024f},
 {1.32f,-.005f,0,.154f,.245f,.033f,.022f},
 {1.36f,-.008f,0,.148f,.252f,.026f,.018f},
 {1.40f,-.008f,0,.13f,.255f,.012f,.012f},
 {1.43f,-.005f,0,.112f,.226f,.005f,.006f},
 {1.46f,0,0,.088f,.15f},
 {1.48f,0,0,.075f,.085f}
};
inline constexpr ProfileRing pelvis_profile[]={
 {.88f,-.015f,0,.102f,.16f},
 {.91f,-.022f,0,.124f,.182f,0,.012f},
 {.94f,-.024f,0,.137f,.19f,0,.018f},
 {.97f,-.016f,0,.137f,.19f,0,.014f},
 {1.00f,-.006f,0,.13f,.181f},
 {1.025f,.002f,0,.121f,.156f}
};
// Ascending horizontal rings; closed ends, shared interior vertices, UV seam.
template<unsigned S=24,unsigned N,unsigned C> void loft(MeshBuffer<C>& out,const ProfileRing (&rings)[N],RGB color){
 static_assert(S==24||S==16||S==8);
 constexpr float co=S==24?.965925826f:S==16?.923879533f:.707106781f;
 constexpr float si=S==24?.258819045f:S==16?.382683432f:.707106781f;
 IndexedMesh<N*(S+1)+2,N*S*6> mesh;
 for(unsigned j=0;j<N;++j){auto r=rings[j];float x=1,z=0;for(unsigned i=0;i<=S;++i){if(i==S){x=1;z=0;}mesh.add(profile_point(r,x,z),float(i)/S,float(j)/(N-1));float nx=x*co-z*si;z=x*si+z*co;x=nx;}}
 for(unsigned j=0;j+1<N;++j)for(unsigned i=0;i<S;++i){unsigned a=j*(S+1)+i,b=a+1,c=b+S+1,e=a+S+1;mesh.triangle(a,e,c);mesh.triangle(a,c,b);}
 unsigned bottom=mesh.add({rings[0].x,rings[0].y,rings[0].z},.5f,0),top=mesh.add({rings[N-1].x,rings[N-1].y,rings[N-1].z},.5f,1);
 for(unsigned i=0;i<S;++i){mesh.triangle(bottom,i,i+1);unsigned a=(N-1)*(S+1)+i;mesh.triangle(top,a+1,a);}
 mesh.normals();for(unsigned j=0;j<N;++j){unsigned a=j*(S+1),b=a+S;auto n=unit(mesh.vertices[a].normal+mesh.vertices[b].normal);mesh.vertices[a].normal=mesh.vertices[b].normal=n;}mesh.append(out,color);
}
// Positive-side arm profile; mirrored before lofting. Front/back offsets
// describe the biceps, triceps and olecranon without separate muscle meshes.
inline constexpr ProfileRing arm_profile[]={
 {.88f,.008f,.46f,.043f,.045f},
 {.97f,.004f,.43f,.055f,.056f,0,0,.004f},
 {1.02f,.008f,.414f,.066f,.065f,0,0,.008f},
 {1.075f,.012f,.392f,.074f,.072f,0,0,.009f},
 {1.15f,-.009f,.36f,.061f,.058f,0,.004f,0,.003f},
 {1.19f,.002f,.345f,.073f,.071f,0,.012f,.009f,.024f},
 {1.235f,.009f,.327f,.083f,.079f,0,.019f,.015f,.045f},
 {1.28f,.003f,.309f,.085f,.082f,0,.016f,.009f,.035f},
 {1.32f,0,.29f,.083f,.08f,0,.008f,0,.015f}
};
inline constexpr ProfileRing shoulder_profile[]={
 {1.28f,0,.30f,.088f,.087f,0,.014f,0,.039f},
 {1.31f,0,.292f,.095f,.094f,0,.012f,0,.030f},
 {1.35f,-.004f,.278f,.105f,.103f,0,.009f,0,.018f},
 {1.39f,-.006f,.26f,.105f,.101f},
 {1.425f,-.004f,.235f,.091f,.084f},
 {1.45f,0,.21f,.065f,.059f}
};
template<unsigned N,unsigned C> void mirrored_profile(MeshBuffer<C>& m,const ProfileRing (&source)[N],float side,RGB color){
 ProfileRing rings[N];for(unsigned i=0;i<N;++i){rings[i]=source[i];rings[i].z*=side;}loft(m,rings,color);
}
// Relaxed hand: palm plane spans X/Y, fingers curl toward the body.
struct Digit {float x,y,z,length,radius,curl;};
inline constexpr Digit digits[]={
 {.044f,.848f,.463f,.061f,.014f,.020f}, // thumb
 {.030f,.808f,.474f,.074f,.012f,.019f},
 {.005f,.805f,.477f,.083f,.012f,.022f},
 {-.020f,.807f,.477f,.077f,.011f,.024f},
 {-.042f,.814f,.474f,.061f,.010f,.025f}
};
template<unsigned C> void build_hand(MeshBuffer<C>& m,float side,RGB skin){
 const ProfileRing palm[]={{.801f,.001f,side*.474f,.046f,.018f},{.823f,.002f,side*.472f,.055f,.025f},{.853f,.005f,side*.466f,.048f,.030f},{.89f,.008f,side*.46f,.037f,.039f}};
 loft<8>(m,palm,skin);
 for(unsigned i=0;i<5;++i){const auto f=digits[i];float spread=i==0?.026f:i==4?-.007f:0;
  const ProfileRing finger[]={
   {f.y-f.length,f.x+spread,side*(f.z-f.curl),f.radius*.48f,f.radius*.48f},
   {f.y-f.length*.48f,f.x+spread*.65f,side*(f.z-f.curl*.45f),f.radius*.84f,f.radius*.84f},
   {f.y,f.x,side*f.z,f.radius,f.radius}
  };loft<8>(m,finger,skin);
 }
}
// Leg sections share identical boundary rings, so clothing follows the
// muscular silhouette without overlapping hidden full-length skin meshes.
inline constexpr ProfileRing calf_profile[]={
 {.09f,0,.115f,.050f,.052f},
 {.15f,-.008f,.115f,.052f,.055f},
 {.21f,-.015f,.115f,.063f,.063f,0,.005f,0,.012f},
 {.28f,-.018f,.115f,.077f,.079f,0,.016f,0,.033f},
 {.34f,-.012f,.115f,.083f,.083f,0,.019f,0,.038f},
 {.39f,-.006f,.115f,.077f,.079f,0,.010f,0,.022f},
 {.43f,0,.115f,.071f,.072f,0,.004f,0,.010f}
};
inline constexpr ProfileRing knee_thigh_profile[]={
 calf_profile[6],
 {.47f,.005f,.115f,.069f,.069f},
 {.52f,.016f,.115f,.075f,.074f,0,0,.014f},
 {.56f,.006f,.115f,.077f,.077f,0,.005f,.009f,.006f},
 {.61f,.003f,.115f,.089f,.088f,.008f,.010f,.020f,.016f},
 {.67f,.001f,.115f,.101f,.100f,.013f,.014f,.025f,.025f},
 {.73f,0,.115f,.112f,.108f,.015f,.016f,.025f,.030f}
};
inline constexpr ProfileRing thigh_shorts_profile[]={
 knee_thigh_profile[6],
 {.78f,-.005f,.115f,.119f,.113f,.013f,.014f,.025f,.030f},
 {.84f,-.010f,.115f,.122f,.114f,.009f,.012f,.019f,.027f},
 {.90f,-.012f,.115f,.118f,.111f,0,.008f,.009f,.017f},
 {.96f,-.008f,.115f,.109f,.104f}
};
template<unsigned N,unsigned C> void leg_section(MeshBuffer<C>& m,const ProfileRing (&source)[N],float side,RGB color){
 ProfileRing rings[N];for(unsigned i=0;i<N;++i){rings[i]=source[i];rings[i].z*=side;}loft<16>(m,rings,color);
}
// Foot envelope in standing pose: flat plantar surface, rounded heel,
// broad forefoot and a rising instep. Positive X points toward the toes.
// The upper ring matches the sock's ankle boundary exactly.
inline constexpr ProfileRing foot_profile[]={
 {0,.065f,.115f,.139f,.071f},
 {.012f,.065f,.115f,.155f,.079f},
 {.035f,.065f,.113f,.155f,.080f},
 {.060f,.047f,.114f,.130f,.071f},
 {.078f,.018f,.115f,.085f,.058f},
 calf_profile[0]
};
template<unsigned C> void build_foot(MeshBuffer<C>& m,float side,RGB color){
 leg_section(m,foot_profile,side,color);
}
// Adult stylized skull: projecting chin, broad mandibular angles,
// cheekbones, temples and rounded cranial vault. +X is facial front.
inline constexpr ProfileRing skull_profile[]={
 {1.51f,.045f,0,.055f,.055f},
 {1.535f,.023f,0,.092f,.087f,0,0,.012f},
 {1.575f,.005f,0,.112f,.103f,0,0,.008f},
 {1.625f,-.003f,0,.119f,.112f,.008f},
 {1.675f,-.008f,0,.117f,.104f},
 {1.725f,-.012f,0,.119f,.110f},
 {1.775f,-.014f,0,.084f,.080f},
 {1.80f,-.014f,0,.024f,.026f}
};
inline constexpr ProfileRing ear_profile[]={
 {1.588f,-.018f,.103f,.014f,.012f},
 {1.610f,-.023f,.119f,.025f,.021f},
 {1.646f,-.028f,.119f,.027f,.021f},
 {1.670f,-.034f,.103f,.014f,.012f}
};
template<unsigned C> void build_head(MeshBuffer<C>& m,RGB skin){
 loft<16>(m,skull_profile,skin);
 for(int i=0;i<2;++i){float side=i?1.f:-1.f;ProfileRing ear[4];
  for(unsigned j=0;j<4;++j){ear[j]=ear_profile[j];ear[j].z*=side;}
  loft<8>(m,ear,skin);
 }
}
// Small closed volumes for facial features, embedded in the skull.
inline constexpr ProfileRing nose_profile[]={
 {1.592f,.119f,0,.019f,.020f},
 {1.608f,.139f,0,.035f,.027f},
 {1.625f,.140f,0,.032f,.022f},
 {1.650f,.121f,0,.020f,.015f},
 {1.674f,.108f,0,.012f,.011f}
};
template<unsigned C> void build_face(MeshBuffer<C>& m,RGB skin,RGB iris={.16f,.105f,.065f},RGB browColor={.055f,.038f,.03f}){
 const RGB white{.90f,.88f,.82f},dark{.055f,.038f,.03f},lip{skin.r*.63f,skin.g*.43f,skin.b*.41f};
 loft<8>(m,nose_profile,skin);
 for(int i=0;i<2;++i){float side=i?1.f:-1.f;
  const ProfileRing eye[]={{1.641f,.094f,side*.048f,.012f,.025f},{1.651f,.101f,side*.048f,.016f,.032f},{1.662f,.097f,side*.048f,.012f,.025f}};
  loft<8>(m,eye,white);
  const ProfileRing pupil[]={{1.642f,.114f,side*.044f,.004f,.008f},{1.651f,.117f,side*.044f,.005f,.010f},{1.660f,.113f,side*.044f,.004f,.008f}};
  loft<8>(m,pupil,iris);
  const ProfileRing brow[]={{1.674f,.097f,side*.047f,.010f,.032f},{1.681f,.101f,side*.047f,.012f,.034f},{1.687f,.096f,side*.049f,.008f,.028f}};
  loft<8>(m,brow,browColor);
  const ProfileRing lid[]={{1.661f,.100f,side*.048f,.011f,.029f},{1.665f,.100f,side*.048f,.012f,.030f}};
  loft<8>(m,lid,skin);
 }
 const ProfileRing mouth[]={{1.556f,.117f,0,.007f,.027f},{1.561f,.121f,0,.010f,.035f},{1.565f,.119f,0,.008f,.031f}};
 loft<8>(m,mouth,lip);
 const ProfileRing line[]={{1.561f,.130f,0,.002f,.030f},{1.563f,.130f,0,.002f,.030f}};
 loft<8>(m,line,dark);
}
enum class HairStyle:unsigned {Classic,Curly,Swept,Buzz,Ponytail,Mohawk,Count};
// Hair masses use closed profiles and overlap the cranial vault.
template<unsigned C> void build_hair(MeshBuffer<C>& m,HairStyle style,RGB color){
 const ProfileRing cap[]={{1.695f,-.018f,0,.119f,.111f},{1.735f,-.014f,0,.124f,.116f},{1.775f,-.014f,0,.094f,.091f},{1.804f,-.014f,0,.031f,.033f}};
 loft<16>(m,cap,color);
 // Occipital coverage follows the rear skull, tapering toward the nape.
 // Forward edge stays behind the ears and leaves the face unobstructed.
 const float thickness=style==HairStyle::Buzz||style==HairStyle::Mohawk?.004f:.014f;
 const ProfileRing nape[]={
  {1.555f,-.069f,0,.023f,.045f},
  {1.585f,-.078f,0,.035f+thickness,.073f},
  {1.625f,-.070f,0,.052f+thickness,.092f},
  {1.675f,-.058f,0,.064f+thickness,.102f},
  {1.715f,-.040f,0,.088f+thickness,.109f},
  {1.750f,-.025f,0,.099f+thickness,.100f}
 };
 loft<16>(m,nape,color);
 if(style==HairStyle::Buzz)return;
 if(style==HairStyle::Classic||style==HairStyle::Swept||style==HairStyle::Ponytail){
  const float rise=style==HairStyle::Swept?.035f:.015f;
  const ProfileRing crown[]={{1.735f,-.022f,0,.117f,.103f},{1.778f,-.026f,0,.109f,.099f},{1.80f+rise,-.042f,0,.064f,.063f},{1.81f+rise,-.057f,0,.022f,.025f}};
  loft<16>(m,crown,color);
 }
 if(style==HairStyle::Curly){
  for(int row=0;row<2;++row)for(int col=-2;col<=2;++col){
   float z=col*.041f,x=row?-.064f:.035f,y=1.785f-.005f*(col<0?-col:col);
   const ProfileRing curl[]={{y-.027f,x,z,.024f,.024f},{y,x,z,.043f,.039f},{y+.035f,x-.008f,z,.032f,.030f},{y+.049f,x-.012f,z,.012f,.013f}};
   loft<8>(m,curl,color);
  }
 }
 if(style==HairStyle::Ponytail){
  const ProfileRing tail[]={{1.455f,-.178f,0,.017f,.019f},{1.52f,-.188f,0,.030f,.032f},{1.60f,-.175f,0,.039f,.038f},{1.675f,-.135f,0,.041f,.037f},{1.72f,-.107f,0,.028f,.028f}};
  loft<16>(m,tail,color);
 }
 if(style==HairStyle::Mohawk){
  const ProfileRing crest[]={{1.75f,-.018f,0,.107f,.034f},{1.80f,-.018f,0,.106f,.030f},{1.85f,-.033f,0,.077f,.019f},{1.875f,-.045f,0,.037f,.010f}};
  loft<16>(m,crest,color);
 }
}
enum class BeardStyle:unsigned {None,Short,Full,Goatee,Mustache,Count};
struct Identity {unsigned skin=0,hair=0,eyes=0,face=0,beard=0;};
inline constexpr RGB skin_colors[]={{.76f,.68f,.56f},{.92f,.78f,.66f},{.65f,.46f,.32f},{.43f,.28f,.19f},{.27f,.17f,.12f}};
inline constexpr RGB hair_colors[]={{.105f,.075f,.045f},{.035f,.03f,.025f},{.65f,.47f,.22f},{.48f,.19f,.085f},{.68f,.68f,.66f}};
inline constexpr RGB eye_colors[]={{.16f,.105f,.065f},{.12f,.28f,.43f},{.22f,.34f,.15f},{.32f,.32f,.30f}};
inline unsigned identity_limit(unsigned slot){constexpr unsigned limits[]={5,5,4,3,5};return slot<5?limits[slot]:0;}
inline bool set_identity(Identity& id,unsigned slot,unsigned value){
 if(value>=identity_limit(slot))return false;
 unsigned* fields[]={&id.skin,&id.hair,&id.eyes,&id.face,&id.beard};
 if(*fields[slot]==value)return false;*fields[slot]=value;return true;
}
template<unsigned C> void build_beard(MeshBuffer<C>& m,BeardStyle style,RGB color){
 if(style==BeardStyle::None)return;
 if(style==BeardStyle::Short||style==BeardStyle::Full){
  float extra=style==BeardStyle::Full?.018f:0;
  const ProfileRing jaw[]={{1.505f-extra,.049f,0,.054f,.053f},{1.535f,.036f,0,.092f+extra,.092f+extra},{1.553f,.014f,0,.105f,.104f},{1.577f,-.003f,0,.103f,.103f}};
  loft<16>(m,jaw,color);
 }
 if(style==BeardStyle::Goatee){
  const ProfileRing chin[]={{1.501f,.082f,0,.021f,.023f},{1.527f,.099f,0,.031f,.034f},{1.550f,.116f,0,.016f,.025f}};
  loft<8>(m,chin,color);
 }
 if(style==BeardStyle::Mustache||style==BeardStyle::Full||style==BeardStyle::Goatee){
  for(int i=0;i<2;++i){float side=i?1.f:-1.f;
   const ProfileRing stache[]={{1.571f,.117f,side*.022f,.011f,.024f},{1.579f,.125f,side*.020f,.014f,.026f},{1.585f,.123f,side*.016f,.010f,.019f}};
   loft<8>(m,stache,color);
  }
 }
}
// Jersey shell follows the athletic torso with fabric ease and alternating
// shallow compression folds near the waist. No duplicate bare torso.
template<unsigned C> void build_jersey(MeshBuffer<C>& m,RGB shirt){
 ProfileRing fabric[14];for(unsigned i=0;i<14;++i){fabric[i]=torso_profile[i];if(i<12){fabric[i].depth+=.008f;fabric[i].width+=.009f;}}
 fabric[1].depth+=.006f;fabric[3].depth+=.007f;fabric[4].width+=.006f;
 loft(m,fabric,shirt);
 const RGB trim{shirt.r*.66f,shirt.g*.66f,shirt.b*.66f};
 // Raised ribbed crew-neck band; inner radius overlaps the neck, not the face.
 const ProfileRing collar[]={{1.466f,0,0,.091f,.093f},{1.477f,0,0,.089f,.090f},{1.489f,0,0,.083f,.084f}};
 // Open annular strip avoids a solid disk across the neck.
 IndexedMesh<75,288> ring;
 for(unsigned j=0;j<3;++j){float x=1,z=0;for(unsigned i=0;i<=24;++i){if(i==24){x=1;z=0;}ring.add(profile_point(collar[j],x,z),float(i)/24,float(j)/2);float nx=x*.965925826f-z*.258819045f;z=x*.258819045f+z*.965925826f;x=nx;}}
 for(unsigned j=0;j<2;++j)for(unsigned i=0;i<24;++i){unsigned a=j*25+i,b=a+1,c=b+25,e=a+25;ring.triangle(a,e,c);ring.triangle(a,c,b);}
 ring.normals();for(unsigned j=0;j<3;++j){unsigned a=j*25,b=a+24;auto n=unit(ring.vertices[a].normal+ring.vertices[b].normal);ring.vertices[a].normal=ring.vertices[b].normal=n;}ring.append(m,trim);
}
template<unsigned C> void build_sleeve(MeshBuffer<C>& m,float side,RGB shirt){
 ProfileRing fabric[6];for(unsigned i=0;i<6;++i){fabric[i]=shoulder_profile[i];fabric[i].z*=side;fabric[i].depth+=.007f;fabric[i].width+=.007f;}
 fabric[1].depth+=.005f;fabric[2].width+=.004f;
 loft(m,fabric,shirt);
 const RGB trim{shirt.r*.66f,shirt.g*.66f,shirt.b*.66f};
 ProfileRing cuff[]={fabric[0],fabric[0],fabric[0]};
 cuff[0].y-=.004f;cuff[1].y+=.004f;cuff[2].y+=.012f;
 for(unsigned i=0;i<3;++i){cuff[i].depth+=.003f;cuff[i].width+=.003f;}
 loft<16>(m,cuff,trim);
}
template<unsigned C> void build_silhouette(MeshBuffer<C>& m,Identity id={}){
 RGB skin=skin_colors[id.skin<5?id.skin:0],shirt{.22f,.48f,.72f},shorts{.24f,.29f,.36f},sock{.78f,.81f,.83f},boot{.16f,.18f,.21f};
 build_jersey(m,shirt);loft(m,pelvis_profile,shorts);
 const ProfileRing neck[]={{1.44f,0,0,.08f,.08f},{1.53f,0,0,.075f,.075f},{1.57f,0,0,.08f,.08f}};loft(m,neck,skin);
 unsigned faceStart=m.count;
 build_head(m,skin);build_face(m,skin,eye_colors[id.eyes<4?id.eyes:0],hair_colors[id.hair<5?id.hair:0]);
 build_beard(m,static_cast<BeardStyle>(id.beard<5?id.beard:0),hair_colors[id.hair<5?id.hair:0]);
 // Scale lower facial width only; keep cranial vault and hair attachment unchanged.
 float jawScale=id.face==1?1.12f:id.face==2?.87f:1.f;
 for(unsigned i=faceStart;i<m.count;++i){auto& v=m.data[i];float weight=clamp((1.65f-v.y)/.12f,0,1);v.z*=1+(jawScale-1)*weight;}
 for(int side=0;side<2;++side){float s=side?1.f:-1.f;
 build_sleeve(m,s,shirt);
 mirrored_profile(m,arm_profile,s,skin);
 build_hand(m,s,skin);
 leg_section(m,calf_profile,s,sock);
 leg_section(m,knee_thigh_profile,s,skin);
 leg_section(m,thigh_shorts_profile,s,shorts);
 build_foot(m,s,boot);
 }
}
}
