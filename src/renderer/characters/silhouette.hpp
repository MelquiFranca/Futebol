#pragma once
#include "renderer/characters/proportions.hpp"
namespace futebol::render::characters {
enum class CharacterMaterial : unsigned { Skin=14,Hair=15,Fabric=16,Leather=17,Rubber=18,Print=19 };
template<unsigned C> void tag_material(MeshBuffer<C>& m,unsigned start,CharacterMaterial material){for(unsigned i=start;i<m.count;++i)m.data[i].material=float(static_cast<unsigned>(material));}
struct ProfileRing {float y,x,z,depth,width;float chest=0,back=0,abdomen=0,triceps=0;};
// Paired pectoral and dorsal volumes, with a shallow central groove.
// The angular modulation is continuous across the UV seam.
inline V3 profile_point(ProfileRing r,float x,float z){
 float lateral=z*z,front=clamp(x,0,1),rear=clamp(-x,0,1);
 float paired=4*lateral*(1-lateral);
 return {r.x+x*r.depth+front*(r.chest*paired+r.abdomen*(1-lateral))-rear*(r.back*paired+r.triceps*(.75f+.25f*paired)),r.y,r.z+z*r.width};
}
inline constexpr ProfileRing torso_profile[]={
 {0.95500f,-0.00600f,0,0.10320f,0.16150f},
 {0.98500f,-0.00400f,0,0.10836f,0.16435f},
 {1.02500f,0.00200f,0,0.10234f,0.14725f,0,0,0.00342f},
 {1.07500f,0.00800f,0,0.09546f,0.13775f,0,0.00228f,0.00456f},
 {1.12000f,0.00800f,0,0.10062f,0.14535f,0,0.00456f,0.00342f},
 {1.17000f,0.00400f,0,0.11008f,0.16815f,0.00190f,0.00684f,0.00152f},
 {1.22000f,0,0,0.12212f,0.18040f,0.00532f,0.00874f},
 {1.27000f,-0.00300f,0,0.12986f,0.20064f,0.01026f,0.00912f},
 {1.32000f,-0.00500f,0,0.13244f,0.21560f,0.01254f,0.00836f},
 {1.36000f,-0.00800f,0,0.12728f,0.22176f,0.00988f,0.00684f},
 {1.40000f,-0.00800f,0,0.11180f,0.22440f,0.00456f,0.00456f},
 {1.43000f,-0.00500f,0,0.09632f,0.19888f,0.00190f,0.00228f},
 {1.46000f,0,0,0.07568f,0.13200f},
 {1.48000f,0,0,0.06450f,0.07480f}
};
inline constexpr ProfileRing pelvis_profile[]={
 {0.88000f,-0.01500f,0,0.09180f,0.15040f},
 {0.91000f,-0.02200f,0,0.11160f,0.17108f,0,0.00540f},
 {0.94000f,-0.02400f,0,0.12330f,0.17860f,0,0.00810f},
 {0.97000f,-0.01600f,0,0.12330f,0.17860f,0,0.00630f},
 {1.00000f,-0.00600f,0,0.11700f,0.17014f},
 {1.02500f,0.00200f,0,0.10890f,0.14664f}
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
 {0.88000f,0.00800f,0.46000f,0.04300f,0.04500f},
 {0.97000f,0.00400f,0.42400f,0.04345f,0.04424f,0,0,0.00160f},
 {1.02000f,0.00800f,0.40480f,0.05214f,0.05135f,0,0,0.00320f},
 {1.07500f,0.01200f,0.37840f,0.05846f,0.05688f,0,0,0.00360f},
 {1.15000f,-0.00900f,0.34000f,0.04819f,0.04582f,0,0.00160f,0,0.00120f},
 {1.19000f,0.00200f,0.32200f,0.05767f,0.05609f,0,0.00480f,0.00360f,0.00960f},
 {1.23500f,0.00900f,0.30040f,0.06557f,0.06241f,0,0.00760f,0.00600f,0.01800f},
 {1.28000f,0.00300f,0.27880f,0.06715f,0.06478f,0,0.00640f,0.00360f,0.01400f},
 {1.32000f,0,0.25600f,0.06557f,0.06320f,0,0.00320f,0,0.00600f}
};
inline constexpr ProfileRing shoulder_profile[]={
 {1.28000f,0.00300f,0.27880f,0.07304f,0.07221f,0,0.00560f,0,0.01560f},
 {1.31000f,0,0.26200f,0.07885f,0.07802f,0,0.00480f,0,0.01200f},
 {1.35000f,-0.00400f,0.24800f,0.08715f,0.08549f,0,0.00360f,0,0.00720f},
 {1.39000f,-0.00600f,0.23000f,0.08715f,0.08383f},
 {1.42500f,-0.00400f,0.20500f,0.07553f,0.06972f},
 {1.45000f,0,0.18000f,0.05395f,0.04897f}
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
 {0.09000f,0,0.11500f,0.05000f,0.05200f},
 {0.15000f,-0.00800f,0.11500f,0.04472f,0.04730f},
 {0.21000f,-0.01500f,0.11500f,0.05418f,0.05418f,0,0.00200f,0,0.00480f},
 {0.28000f,-0.01800f,0.11500f,0.06622f,0.06794f,0,0.00640f,0,0.01320f},
 {0.34000f,-0.01200f,0.11500f,0.07138f,0.07138f,0,0.00760f,0,0.01520f},
 {0.39000f,-0.00600f,0.11500f,0.06622f,0.06794f,0,0.00400f,0,0.00880f},
 {0.43000f,0,0.11500f,0.06106f,0.06192f,0,0.00160f,0,0.00400f}
};
inline constexpr ProfileRing knee_thigh_profile[]={
 calf_profile[6],
 {0.47000f,0.00500f,0.11500f,0.05934f,0.05934f},
 {0.52000f,0.01600f,0.11500f,0.06450f,0.06364f,0,0,0.00560f},
 {0.56000f,0.00600f,0.11500f,0.06622f,0.06622f,0,0.00200f,0.00360f,0.00240f},
 {0.61000f,0.00300f,0.11500f,0.07654f,0.07568f,0.00320f,0.00400f,0.00800f,0.00640f},
 {0.67000f,0.00100f,0.11500f,0.08686f,0.08600f,0.00520f,0.00560f,0.01000f,0.01000f},
 {0.73000f,0,0.11500f,0.09632f,0.09288f,0.00600f,0.00640f,0.01000f,0.01200f}
};
inline constexpr ProfileRing thigh_shorts_profile[]={
 knee_thigh_profile[6],
 {0.78000f,-0.00500f,0.11500f,0.10472f,0.09944f,0.00520f,0.00560f,0.01000f,0.01200f},
 {0.84000f,-0.01000f,0.11500f,0.10736f,0.10032f,0.00360f,0.00480f,0.00760f,0.01080f},
 {0.90000f,-0.01200f,0.11500f,0.10384f,0.09768f,0,0.00320f,0.00360f,0.00680f},
 {0.96000f,-0.00800f,0.11500f,0.09592f,0.09152f}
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
// Classic leather boot. Stud tips stay at ground level; the upper is
// raised slightly so the sole and studs do not penetrate the pitch.
template<unsigned C> void build_boot(MeshBuffer<C>& m,float side,RGB color){
 ProfileRing upper[6];for(unsigned i=0;i<6;++i){upper[i]=foot_profile[i];if(i<5)upper[i].y=.019f+upper[i].y*(.09f-.019f)/.09f;}
 unsigned materialStart=m.count;leg_section(m,upper,side,color);tag_material(m,materialStart,CharacterMaterial::Leather);materialStart=m.count;
 const RGB soleColor{.075f,.078f,.085f},detail{.80f,.81f,.79f};
 const ProfileRing sole[]={{.010f,.065f,.115f,.145f,.074f},{.017f,.065f,.115f,.155f,.080f},{.025f,.065f,.115f,.154f,.079f}};
 leg_section(m,sole,side,soleColor);
 constexpr float studX[]={-.036f,.105f,.172f},studZ[]={.078f,.152f};
 for(float x:studX)for(float z:studZ){
  const ProfileRing stud[]={{0,x,z,.009f,.009f},{.006f,x,z,.013f,.013f},{.014f,x,z,.014f,.014f}};
  ProfileRing rings[3];for(unsigned i=0;i<3;++i){rings[i]=stud[i];rings[i].z*=side;}loft<8>(m,rings,soleColor);
 }
 tag_material(m,materialStart,CharacterMaterial::Rubber);materialStart=m.count;
 // Tongue and four transverse lace bars on the sloping instep.
 const ProfileRing tongue[]={{.065f,.069f,.115f,.046f,.028f},{.079f,.045f,.115f,.034f,.025f},{.089f,.021f,.115f,.020f,.023f}};
 leg_section(m,tongue,side,{.095f,.105f,.12f});
 for(unsigned i=0;i<4;++i){float x=.045f+i*.017f,y=.087f-i*.007f;
  const ProfileRing lace[]={{y-.003f,x,.115f,.005f,.027f},{y+.003f,x,.115f,.005f,.027f}};
  ProfileRing rings[2];for(unsigned j=0;j<2;++j){rings[j]=lace[j];rings[j].z*=side;}loft<8>(m,rings,detail);
 }
 tag_material(m,materialStart,CharacterMaterial::Leather);materialStart=m.count;
 // Three short contrasting side panels, on both sides of each boot.
 constexpr float edges[]={-1.f,1.f};
 for(unsigned i=0;i<3;++i)for(float edge:edges){
  float x=.045f+i*.021f,z=.115f+edge*.071f;
  const ProfileRing stripe[]={{.033f,x,z,.006f,.004f},{.049f,x-.007f,z-edge*.002f,.006f,.005f},{.061f,x-.014f,z-edge*.009f,.005f,.004f}};
  ProfileRing rings[3];for(unsigned j=0;j<3;++j){rings[j]=stripe[j];rings[j].z*=side;}loft<8>(m,rings,detail);
 }
 tag_material(m,materialStart,CharacterMaterial::Print);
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
struct Identity {unsigned skin=0,hair=0,eyes=0,face=0,beard=0,keeper=0,body=0,height=0;};
inline constexpr RGB skin_colors[]={{.76f,.68f,.56f},{.92f,.78f,.66f},{.65f,.46f,.32f},{.43f,.28f,.19f},{.27f,.17f,.12f}};
inline constexpr RGB hair_colors[]={{.105f,.075f,.045f},{.035f,.03f,.025f},{.65f,.47f,.22f},{.48f,.19f,.085f},{.68f,.68f,.66f}};
inline constexpr RGB eye_colors[]={{.16f,.105f,.065f},{.12f,.28f,.43f},{.22f,.34f,.15f},{.32f,.32f,.30f}};
inline unsigned identity_limit(unsigned slot){constexpr unsigned limits[]={5,5,4,3,5,2,3,3};return slot<8?limits[slot]:0;}
inline bool set_identity(Identity& id,unsigned slot,unsigned value){
 if(value>=identity_limit(slot))return false;
 unsigned* fields[]={&id.skin,&id.hair,&id.eyes,&id.face,&id.beard,&id.keeper,&id.body,&id.height};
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
inline ProfileRing jersey_fabric_ring(unsigned i){
 auto r=torso_profile[i];
 constexpr float depth[]={.015f,.017f,.019f,.020f,.021f,.023f,.023f,.020f,.018f,.017f,.015f,.010f,0,0};
 constexpr float width[]={.017f,.019f,.022f,.024f,.025f,.027f,.026f,.022f,.019f,.018f,.015f,.010f,0,0};
 r.depth+=depth[i];r.width+=width[i];r.chest*=.18f;r.back*=.18f;r.abdomen*=.18f;r.triceps*=.18f;
 return r;
}
template<unsigned C> void build_jersey(MeshBuffer<C>& m,RGB shirt){
 ProfileRing fabric[14];for(unsigned i=0;i<14;++i)fabric[i]=jersey_fabric_ring(i);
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
 ProfileRing fabric[6];for(unsigned i=0;i<6;++i){fabric[i]=shoulder_profile[i];fabric[i].z*=side;fabric[i].depth+=.018f;fabric[i].width+=.018f;fabric[i].chest*=.25f;fabric[i].back*=.25f;fabric[i].triceps*=.25f;}
 fabric[1].depth+=.005f;fabric[2].width+=.004f;
 loft(m,fabric,shirt);
 const RGB trim{shirt.r*.66f,shirt.g*.66f,shirt.b*.66f};
 ProfileRing cuff[]={fabric[0],fabric[0],fabric[0]};
 cuff[0].y-=.004f;cuff[1].y+=.004f;cuff[2].y+=.012f;
 for(unsigned i=0;i<3;++i){cuff[i].depth+=.003f;cuff[i].width+=.003f;}
 loft<16>(m,cuff,trim);
}
// Retro shorts: short inseam, fabric ease and a contrasting leg opening.
inline ProfileRing shorts_fabric_ring(unsigned i){
 auto r=thigh_shorts_profile[i];
 constexpr float depth[]={.036f,.034f,.031f,.026f,.020f};
 constexpr float width[]={.028f,.027f,.025f,.022f,.018f};
 r.depth+=depth[i];r.width+=width[i];r.chest=r.back=r.abdomen=r.triceps=0;
 // Taper the upper insertion inside the pelvis shell, not the loose hem.
 // Both depth and lateral radius must fit the elliptical hip cross-section.
 if(i==0)r.y-=.045f;
 if(i==1)r.y-=.025f;
 if(i==2)r.y-=.010f;
 if(i==3){r.z=.090f;r.width=.088f;r.depth=.098f;}
 if(i==4){r.x=-.016f;r.z=.070f;r.width=.080f;r.depth=.085f;}
 return r;
}
// Shared pelvis/leg boundary: outer half ellipse, inner crotch seam.
// The two mirrored leg roots meet the same waist perimeter without caps.
inline constexpr ProfileRing shorts_join{.915f,-.020f,0,.130f,.184f};
inline V3 shorts_root_point(float x,float z,float side){
 return {shorts_join.x+x*shorts_join.depth,shorts_join.y,side*(z>0?z*shorts_join.width:0.f)};
}
template<unsigned C> void build_shorts_leg(MeshBuffer<C>& m,float side,RGB color){
 ProfileRing fabric[3];for(unsigned i=0;i<3;++i){fabric[i]=shorts_fabric_ring(i);fabric[i].z*=side;}
 auto strip=[&](ProfileRing a,ProfileRing b,RGB tint,bool root=false){
 float x=1,z=0;for(unsigned i=0;i<16;++i){float nx=x*.923879533f-z*.382683432f,nz=x*.382683432f+z*.923879533f;
 if(i==15){nx=1;nz=0;}
 auto p=profile_point(a,x,z*side),q=profile_point(a,nx,nz*side);
 auto u=root?shorts_root_point(x,z,side):profile_point(b,x,z*side);
 auto v=root?shorts_root_point(nx,nz,side):profile_point(b,nx,nz*side);
 if(side>0)m.quad(p,u,v,q,tint);else m.quad(q,v,u,p,tint);x=nx;z=nz;}
 };
 for(unsigned i=0;i<2;++i)strip(fabric[i],fabric[i+1],color);
 strip(fabric[2],fabric[2],color,true);
 ProfileRing lip=fabric[0],inner=lip,inside=lip;lip.y-=.003f;lip.depth+=.002f;lip.width+=.002f;
 inner.y=lip.y;inner.depth-=.006f;inner.width-=.006f;
 inside=inner;inside.y+=.015f;
 RGB trim{color.r*.70f,color.g*.70f,color.b*.70f};
 strip(lip,fabric[0],trim);strip(inner,lip,trim);strip(inside,inner,trim);
}
template<unsigned C> void build_shorts_waist(MeshBuffer<C>& m,RGB color){
 const ProfileRing fabric[]={shorts_join,{.945f,-.018f,0,.132f,.187f},{.975f,-.012f,0,.124f,.180f},{1.000f,-.006f,0,.119f,.173f},{1.025f,.002f,0,.115f,.153f}};
 // Open lower edge exactly matches the two outer leg arcs.
 for(unsigned j=0;j<4;++j){float x=1,z=0;for(unsigned i=0;i<16;++i){float nx=x*.923879533f-z*.382683432f,nz=x*.382683432f+z*.923879533f;if(i==15){nx=1;nz=0;}
 m.quad(profile_point(fabric[j],x,z),profile_point(fabric[j+1],x,z),profile_point(fabric[j+1],nx,nz),profile_point(fabric[j],nx,nz),color);x=nx;z=nz;}}
}
template<unsigned C> void build_sock(MeshBuffer<C>& m,float side,RGB color,RGB stripe){
 ProfileRing fabric[7];for(unsigned i=0;i<7;++i){fabric[i]=calf_profile[i];if(i>0&&i<6){fabric[i].depth+=.002f;fabric[i].width+=.002f;}}
 fabric[1].depth+=.002f;
 leg_section(m,fabric,side,color);
 ProfileRing cuff[]={fabric[6],fabric[6],fabric[6]};
 cuff[0].y=.406f;cuff[1].y=.418f;cuff[2].y=.430f;
 for(auto& r:cuff){r.depth+=.005f;r.width+=.005f;}
 leg_section(m,cuff,side,color);
 ProfileRing band[]={cuff[0],cuff[1]};
 band[0].y=.411f;band[1].y=.419f;
 for(auto& r:band){r.depth+=.001f;r.width+=.001f;}
 leg_section(m,band,side,stripe);
}
// Project insignia onto the same triangulated jersey rings used by the shell.
inline V3 jersey_mark_point(float y,float z,bool front){
 ProfileRing r[14];for(unsigned i=0;i<14;++i)r[i]=jersey_fabric_ring(i);
 unsigned j=0;while(j<12&&y>r[j+1].y)++j;
 float f=clamp((y-r[j].y)/(r[j+1].y-r[j].y),0,1);
 auto sample=[&](ProfileRing a){float q=clamp(z/a.width,-1,1);return profile_point(a,(front?1.f:-1.f)*root(1-q*q),q).x;};
 return {sample(r[j])*(1-f)+sample(r[j+1])*f+(front?.002f:-.002f),y,z};
}
template<unsigned C> void jersey_mark_rect(MeshBuffer<C>& m,float y,float z,float h,float w,bool front,RGB color){
 // Subdivide to follow curvature rather than floating a flat number off the shirt.
 for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j){
 float a=y+h*i/4,b=y+h*(i+1)/4,c=z+w*j/4,e=z+w*(j+1)/4;
 auto p=jersey_mark_point(a,c,front),q=jersey_mark_point(b,c,front),r=jersey_mark_point(b,e,front),v=jersey_mark_point(a,e,front);
 if(front)m.quad(p,q,r,v,color);else m.quad(v,r,q,p,color);
 }
}
// Short tapered fabric creases, projected onto the jersey surface.
template<unsigned C> void build_jersey_ink(MeshBuffer<C>& m,RGB shirt){
 unsigned start=m.count;
 const RGB ink{shirt.r*.49f,shirt.g*.49f,shirt.b*.49f};
 constexpr float folds[4][4]={{1.145f,.075f,1.165f,.108f},{1.145f,-.075f,1.165f,-.108f},{1.285f,.105f,1.307f,.127f},{1.285f,-.105f,1.307f,-.127f}};
 for(unsigned k=0;k<4;++k){
 auto a=jersey_mark_point(folds[k][0],folds[k][1],true);
 auto b=jersey_mark_point(folds[k][2],folds[k][3],true);
 auto c=jersey_mark_point((folds[k][0]+folds[k][2])*.5f+.003f,(folds[k][1]+folds[k][3])*.5f,true);
 a.x+=.001f;b.x+=.001f;c.x+=.001f;
 m.tri(a,b,c,ink);
 }
 tag_material(m,start,CharacterMaterial::Print);
}
template<unsigned C> void build_kit_marks(MeshBuffer<C>& m,unsigned number=10){
 constexpr unsigned masks[]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
 constexpr float seg[7][4]={{.126f,.012f,.012f,.048f},{.072f,.048f,.054f,.012f},{.006f,.048f,.054f,.012f},{0,.012f,.012f,.048f},{.006f,0,.054f,.012f},{.072f,0,.054f,.012f},{.060f,.012f,.012f,.048f}};
 RGB white{.94f,.94f,.88f};number%=100;
 for(unsigned i=0;i<2;++i){unsigned digit=i?number%10:number/10;if(!i&&number<10)continue;
 float z=number<10?-.030f:i?-.070f:.010f;
 for(unsigned k=0;k<7;++k)if(masks[digit]&(1u<<k))jersey_mark_rect(m,1.205f+seg[k][0],z+seg[k][1],seg[k][2],seg[k][3],false,white);
 }
 auto a=jersey_mark_point(1.365f,.074f,true),b=jersey_mark_point(1.365f,.116f,true),c=jersey_mark_point(1.337f,.116f,true),e=jersey_mark_point(1.317f,.095f,true),f=jersey_mark_point(1.337f,.074f,true);
 m.quad(a,f,c,b,{.94f,.78f,.24f});m.tri(f,e,c,{.94f,.78f,.24f});
 jersey_mark_rect(m,1.339f,.084f,.016f,.022f,true,{.12f,.35f,.60f});
}
template<unsigned C> void build_kit_accessories(MeshBuffer<C>& m){
 ProfileRing captain[]={arm_profile[7],arm_profile[7]};captain[0].y=1.255f;captain[1].y=1.275f;
 for(auto& r:captain){r.depth+=.009f;r.width+=.009f;}
 leg_section(m,captain,-1,{.92f,.76f,.19f});
 ProfileRing wrist[]={arm_profile[0],arm_profile[0]};wrist[0].y=.895f;wrist[1].y=.920f;
 for(auto& r:wrist){r.depth+=.005f;r.width+=.005f;}
 leg_section(m,wrist,1,{.91f,.91f,.86f});
}
// Long sleeves replace exposed arm geometry; gloves replace bare hands.
template<unsigned C> void build_keeper_arm(MeshBuffer<C>& m,float side,RGB shirt){
 ProfileRing fabric[9];for(unsigned i=0;i<9;++i){fabric[i]=arm_profile[i];fabric[i].z*=side;fabric[i].depth+=.006f;fabric[i].width+=.006f;}
 loft(m,fabric,shirt);
}
template<unsigned C> void build_keeper_glove(MeshBuffer<C>& m,float side){
 unsigned start=m.count;
 build_hand(m,side,{.83f,.85f,.80f});
 // Expand the hand shell locally for padding without duplicating skin.
 for(unsigned i=start;i<m.count;++i){auto& v=m.data[i];v.x*=1.13f;v.z=side*.46f+(v.z-side*.46f)*1.12f;}
 ProfileRing cuff[]={arm_profile[0],arm_profile[0],arm_profile[0]};
 cuff[0].y=.875f;cuff[1].y=.900f;cuff[2].y=.925f;
 for(auto& r:cuff){r.depth+=.012f;r.width+=.012f;}
 leg_section(m,cuff,side,{.10f,.14f,.17f});
 const ProfileRing pad[]={{.807f,.002f,.491f,.041f,.009f},{.832f,.003f,.496f,.048f,.012f},{.853f,.005f,.491f,.039f,.010f}};
 leg_section(m,pad,side,{.19f,.45f,.31f});
}
enum class CharacterLOD : unsigned { Full, Medium, Far };
inline CharacterLOD character_lod(float distance){return distance<12.f?CharacterLOD::Full:distance<25.f?CharacterLOD::Medium:CharacterLOD::Far;}
enum class SkinRegion { Torso, Waist, Head, Arm, Leg, Shorts, Foot, Accessory };
template<unsigned C> void build_silhouette(MeshBuffer<C>& m,Identity id={},CharacterLOD lod=CharacterLOD::Full,void (*bind)(MeshBuffer<C>&,unsigned,SkinRegion,float)=nullptr){
 auto region=[&](unsigned first,SkinRegion part,float side=0.f){if(bind)bind(m,first,part,side);};
 RGB skin=skin_colors[id.skin<5?id.skin:0],shirt{.22f,.48f,.72f},shorts{.24f,.29f,.36f},sock{.78f,.81f,.83f},boot{.16f,.18f,.21f};
 if(id.keeper){shirt={.18f,.48f,.28f};shorts={.13f,.16f,.18f};}
 unsigned modelStart=m.count;unsigned start=m.count;build_jersey(m,shirt);tag_material(m,start,CharacterMaterial::Fabric);start=m.count;if(lod!=CharacterLOD::Far)build_kit_marks(m,id.keeper?1:10);tag_material(m,start,CharacterMaterial::Print);if(lod==CharacterLOD::Full)build_jersey_ink(m,shirt);region(modelStart,SkinRegion::Torso);start=m.count;build_shorts_waist(m,shorts);tag_material(m,start,CharacterMaterial::Fabric);region(start,SkinRegion::Waist);start=m.count;unsigned headStart=start;
 const ProfileRing neck[]={{1.44f,0,0,.08f,.08f},{1.53f,0,0,.075f,.075f},{1.57f,0,0,.08f,.08f}};loft(m,neck,skin);
 unsigned faceStart=m.count;
 build_head(m,skin);if(lod!=CharacterLOD::Far)build_face(m,skin,eye_colors[id.eyes<4?id.eyes:0],hair_colors[id.hair<5?id.hair:0]);
 tag_material(m,start,CharacterMaterial::Skin);start=m.count;
 if(lod!=CharacterLOD::Far)build_beard(m,static_cast<BeardStyle>(id.beard<5?id.beard:0),hair_colors[id.hair<5?id.hair:0]);
 tag_material(m,start,CharacterMaterial::Hair);
 // Scale lower facial width only; keep cranial vault and hair attachment unchanged.
 float jawScale=id.face==1?1.12f:id.face==2?.87f:1.f;
 for(unsigned i=faceStart;i<m.count;++i){auto& v=m.data[i];float weight=clamp((1.65f-v.y)/.12f,0,1);v.z*=1+(jawScale-1)*weight;}
 region(headStart,SkinRegion::Head);
 for(int side=0;side<2;++side){float s=side?1.f:-1.f;
 unsigned armStart=m.count;start=m.count;build_sleeve(m,s,shirt);tag_material(m,start,CharacterMaterial::Fabric);start=m.count;
 if(id.keeper){build_keeper_arm(m,s,shirt);tag_material(m,start,CharacterMaterial::Fabric);start=m.count;build_keeper_glove(m,s);tag_material(m,start,CharacterMaterial::Rubber);}else{mirrored_profile(m,arm_profile,s,skin);build_hand(m,s,skin);tag_material(m,start,CharacterMaterial::Skin);}
 region(armStart,SkinRegion::Arm,s);
 start=m.count;build_sock(m,s,sock,shirt);tag_material(m,start,CharacterMaterial::Fabric);region(start,SkinRegion::Leg,s);
 start=m.count;leg_section(m,knee_thigh_profile,s,skin);tag_material(m,start,CharacterMaterial::Skin);region(start,SkinRegion::Leg,s);
 start=m.count;build_shorts_leg(m,s,shorts);tag_material(m,start,CharacterMaterial::Fabric);region(start,SkinRegion::Shorts,s);start=m.count;
 if(lod==CharacterLOD::Full)build_boot(m,s,boot);else{start=m.count;build_foot(m,s,boot);tag_material(m,start,CharacterMaterial::Leather);}region(start,SkinRegion::Foot,s);
 }
 start=m.count;if(!id.keeper&&lod==CharacterLOD::Full)build_kit_accessories(m);tag_material(m,start,CharacterMaterial::Fabric);region(start,SkinRegion::Accessory);
}
}
