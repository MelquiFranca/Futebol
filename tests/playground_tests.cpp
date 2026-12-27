#include <cmath>
#include <iostream>
// Reproduce legacy Windows SDK macros on every CI platform.
#ifndef near
#define near
#endif
#ifndef far
#define far
#endif
#include "renderer/character_lab.hpp"
#include "renderer/characters/two_bone_ik.hpp"
#undef near
#undef far
using namespace futebol::render;
int main(){
    int fail=0,total=0;auto check=[&](bool ok,const char* name){++total; if(!ok)++fail;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';};
    static Mesh field, actors;build_field(field);finish_field(field);
    check(field.count>0&&field.count%3==0&&!field.overflow,"static triangle buffer");
    build_dynamic(actors,-3,4);check(actors.count>0&&actors.count%3==0&&!actors.overflow,"dynamic triangle buffer");
    check(actors.data[0].x>-4&&actors.data[0].x<-2&&actors.data[0].z>3&&actors.data[0].z<5,"controlled actor position");
    auto n=actors.count;build_dynamic(actors,5,-5);check(actors.count==n&&!actors.overflow,"stable dynamic count");
    bool finite=true;for(unsigned i=0;i<field.count;++i){auto v=field.data[i];finite=finite&&std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&v.r>=0&&v.r<=1&&v.g>=0&&v.g<=1&&v.b>=0&&v.b<=1;}check(finite,"finite vertices and valid colors");
    bool safe=true;for(int mode=0;mode<3;++mode)for(float aspect:{.5f,1.6f,4.f}){auto mat=camera(aspect,mode,4,2,1);for(auto v:mat.m)safe=safe&&std::isfinite(v);float tx=mode==1?2.6f:0,tz=mode==1?1.3f:0;float w=mat.m[3]*tx+mat.m[11]*tz+mat.m[15];float x=mat.m[0]*tx+mat.m[8]*tz+mat.m[12],y=mat.m[1]*tx+mat.m[9]*tz+mat.m[13],z=mat.m[2]*tx+mat.m[10]*tz+mat.m[14];safe=safe&&w>0&&std::abs(x/w)<.001&&std::abs(y/w)<.001&&std::abs(z/w)<1;}check(safe,"camera targets and clip depth across viewports");
    build_field(field,{25,15});finish_field(field,{25,15});bool edge=false;for(unsigned i=0;i<field.count;++i)edge=edge||field.data[i].x>26;check(edge&&!field.overflow,"parameterized field");
    characters::IndexedMesh<256,768> model;characters::pedestal(model);
    check(model.vertexCount==132&&model.indexCount==384&&!model.overflow,"indexed pedestal topology");
    bool valid=true;for(unsigned i=0;i<model.vertexCount;++i){auto v=model.vertices[i];valid=valid&&std::abs(dot(v.normal,v.normal)-1)<.001f&&v.u>=-.001f&&v.u<=1.001f&&v.v>=-.001f&&v.v<=1.001f;}for(unsigned i=0;i<model.indexCount;++i)valid=valid&&model.indices[i]<model.vertexCount;
    check(valid,"indexed normals UVs and index bounds");
    check(dot(model.vertices[0].normal,model.vertices[64].normal)>.999f&&model.vertices[0].u==0&&model.vertices[64].u==1,"smooth UV seam");
    check(model.vertices[0].normal.x>.9f&&model.vertices[66].normal.y<-.99f&&model.vertices[99].normal.y>.99f,"outward normals and hard cap edges");
    MeshBuffer<3> small;check(!model.append(small,{1,1,1})&&small.count==0&&small.overflow,"atomic capacity guard");
    static CharacterMesh lab;build_character_lab(lab);check(!lab.overflow&&lab.count>model.indexCount,"indexed platform in character lab");
    const auto p=characters::adult;
    check(p.height/p.head>6&&p.height/p.head<6.5f&&p.shoulderHalf>p.hipHalf&&p.hipHalf>p.waistHalf,"adult stylized proportions");
    check(p.hipY>p.kneeY&&p.kneeY>p.ankleY&&p.shoulderY>p.elbowY&&p.elbowY>p.wristY,"anatomical landmarks");
    lab.clear();characters::build_silhouette(lab);float minY=10,maxY=-10,minZ=10,maxZ=-10;bool studyFinite=true;
    for(unsigned i=0;i<lab.count;++i){auto v=lab.data[i];minY=std::min(minY,v.y);maxY=std::max(maxY,v.y);minZ=std::min(minZ,v.z);maxZ=std::max(maxZ,v.z);studyFinite=studyFinite&&std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
    check(studyFinite&&!lab.overflow&&lab.count>0&&std::abs(minY)<.001f&&std::abs(maxY-p.height)<.001f&&std::abs(minZ+maxZ)<.015f,"proportion study bounds and symmetry");
    check(std::abs((p.shoulderY-p.hipY)-.46f)<.001f,"shorter torso");
    const auto chest=characters::torso_profile[8];
    auto front=characters::profile_point(chest,.70710678f,.70710678f);
    auto mirror=characters::profile_point(chest,.70710678f,-.70710678f);
    auto back=characters::profile_point(chest,-.70710678f,.70710678f);
    check(front.x>chest.x+.70710678f*chest.depth&&back.x<chest.x-.70710678f*chest.depth&&std::abs(front.x-mirror.x)<.0001f&&std::abs(front.z+mirror.z)<.0001f,"paired chest and back anatomical shaping");
    bool ordered=true;for(unsigned i=1;i<sizeof(characters::torso_profile)/sizeof(characters::ProfileRing);++i)ordered=ordered&&characters::torso_profile[i].y>characters::torso_profile[i-1].y;
    check(ordered&&characters::torso_profile[3].width<characters::torso_profile[10].width,"ordered torso rings and V silhouette");
    build_character_lab(lab);check(!lab.overflow&&lab.count<lab.capacity,"refined anatomy fits lab buffer");
    const auto& arm=characters::arm_profile;
    check(arm[0].width<arm[3].width&&arm[4].width<arm[6].width,"wrist forearm elbow and biceps shaping");
    bool armOrdered=true;for(unsigned i=1;i<sizeof(arm)/sizeof(arm[0]);++i)armOrdered=armOrdered&&arm[i].y>arm[i-1].y&&arm[i].z<arm[i-1].z;
    check(armOrdered&&characters::shoulder_profile[2].width>characters::shoulder_profile[5].width,"arm axis and rounded deltoid");
    static Mesh handA,handB;characters::build_hand(handA,1,{1,1,1});characters::build_hand(handB,-1,{1,1,1});
    check(handA.count==912&&handB.count==handA.count&&!handA.overflow&&!handB.overflow,"palm and five articulated digit profiles");
    bool handMirror=true;float handMin=1,handMax=0;
    for(unsigned i=0;i<handA.count;++i){auto v=handA.data[i];handMin=std::min(handMin,v.y);handMax=std::max(handMax,v.y);bool found=false;for(unsigned j=0;j<handB.count&&!found;++j){auto w=handB.data[j];found=std::abs(v.x-w.x)<.0001f&&std::abs(v.y-w.y)<.0001f&&std::abs(v.z+w.z)<.0001f;}handMirror=handMirror&&found;}
    check(handMirror&&handMax-handMin>.16f&&handMax-handMin<.19f,"mirrored relaxed hands and anatomical length");
    auto triPeak=characters::profile_point(arm[6],-1,0);
    auto triElbow=characters::profile_point(arm[4],-1,0);
    auto triFront=characters::profile_point(arm[6],1,0);
    const float tricepsProjection=arm[6].x-arm[6].depth-triPeak.x;
    check(triPeak.x<triElbow.x-.008f&&tricepsProjection>.010f&&tricepsProjection<.016f&&arm[6].triceps>arm[4].triceps,"subtle posterior triceps silhouette");
    check(characters::profile_point(characters::shoulder_profile[0],-1,0).x<-.08f,"sleeve follows subtle posterior muscle");
    const auto& calf=characters::calf_profile;const auto& thigh=characters::knee_thigh_profile;
    auto calfRear=characters::profile_point(calf[4],-1,0);
    auto ankleRear=characters::profile_point(calf[0],-1,0);
    auto thighRear=characters::profile_point(thigh[6],-1,0);
    auto kneeRear=characters::profile_point(thigh[2],-1,0);
    check(calfRear.x<ankleRear.x-.025f&&thighRear.x<kneeRear.x-.025f,"posterior calf and hamstring volume");
    check(characters::profile_point(thigh[6],1,0).x>characters::profile_point(thigh[2],1,0).x+.015f&&thigh[2].y==p.kneeY,"quadriceps and knee landmark");
    auto seam=[](characters::ProfileRing a,characters::ProfileRing b){for(float x:{-1.f,0.f,1.f})for(float z:{-1.f,0.f,1.f}){auto v=characters::profile_point(a,x,z),w=characters::profile_point(b,x,z);if(dot(v-w,v-w)>1e-10f)return false;}return true;};
    check(seam(calf[6],thigh[0])&&seam(thigh[6],characters::thigh_shorts_profile[0]),"continuous clothing boundary profiles");
    static Mesh footA,footB;characters::build_foot(footA,1,{1,1,1});characters::build_foot(footB,-1,{1,1,1});
    float footMinX=1,footMaxX=-1,footMinY=1,footMaxY=-1;bool footMirror=true;unsigned soleVertices=0;
    for(unsigned i=0;i<footA.count;++i){auto v=footA.data[i];footMinX=std::min(footMinX,v.x);footMaxX=std::max(footMaxX,v.x);footMinY=std::min(footMinY,v.y);footMaxY=std::max(footMaxY,v.y);if(std::abs(v.y)<.0001f)++soleVertices;bool found=false;for(unsigned j=0;j<footB.count&&!found;++j){auto w=footB.data[j];found=std::abs(v.x-w.x)<.0001f&&std::abs(v.y-w.y)<.0001f&&std::abs(v.z+w.z)<.0001f;}footMirror=footMirror&&found;}
    check(footA.count==576&&footB.count==footA.count&&!footA.overflow&&!footB.overflow&&footMirror,"mirrored anatomical foot geometry");
    check(std::abs(footMaxX-footMinX-.31f)<.001f&&std::abs(footMinY)<.0001f&&std::abs(footMaxY-.09f)<.0001f&&soleVertices>=48,"flat sole and preserved foot length");
    const auto& foot=characters::foot_profile;
    check(foot[2].width>foot[5].width&&foot[2].x+foot[2].depth>foot[4].x+foot[4].depth&&seam(foot[5],calf[0]),"forefoot instep and ankle continuity");
    static Mesh head;characters::build_head(head,{1,1,1});
    float headMin=2,headMax=0,earMin=0,earMax=0;bool headFinite=true;
    for(unsigned i=0;i<head.count;++i){auto v=head.data[i];headMin=std::min(headMin,v.y);headMax=std::max(headMax,v.y);earMin=std::min(earMin,v.z);earMax=std::max(earMax,v.z);headFinite=headFinite&&std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
    check(headFinite&&!head.overflow&&head.count==1152&&std::abs(headMax-headMin-p.head)<.001f&&std::abs(headMax-p.height)<.001f,"adult skull height and mesh budget");
    const auto& skull=characters::skull_profile;
    check(skull[1].width>skull[0].width&&skull[3].width>skull[4].width&&skull[6].width<skull[5].width,"jaw cheekbone temple and cranial vault");
    check(earMax>.135f&&std::abs(earMin+earMax)<.0001f,"bilateral ear projection");
    static Mesh face;characters::build_face(face,{.76f,.68f,.56f});
    float noseMax=0;bool faceFinite=true;
    for(unsigned i=0;i<face.count;++i){auto v=face.data[i];noseMax=std::max(noseMax,v.x);faceFinite=faceFinite&&std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
    check(faceFinite&&!face.overflow&&face.count==1536&&noseMax>.17f,"facial geometry and projecting nose");
    static CharacterMesh hairMesh;unsigned hairCounts[6]{};
    bool hairValid=true;
    for(unsigned i=0;i<6;++i){hairMesh.clear();characters::build_hair(hairMesh,static_cast<characters::HairStyle>(i),{.1f,.08f,.05f});hairCounts[i]=hairMesh.count;hairValid=hairValid&&!hairMesh.overflow&&hairMesh.count>0;build_character_lab(lab,static_cast<characters::HairStyle>(i));hairValid=hairValid&&!lab.overflow;}
    check(hairValid&&hairCounts[1]>hairCounts[3]&&hairCounts[4]>hairCounts[0]&&hairCounts[5]>hairCounts[3],"six modular hairstyles within character budget");
    characters::Identity identity;check(!characters::set_identity(identity,8,0)&&!characters::set_identity(identity,0,5)&&characters::set_identity(identity,0,4)&&identity.skin==4,"identity option bounds");
    bool identitiesValid=true;for(unsigned i=0;i<5;++i){identity.beard=i;identity.hair=i;identity.skin=i;identity.eyes=i%4;identity.face=i%3;build_character_lab(lab,characters::HairStyle::Curly,identity);identitiesValid=identitiesValid&&!lab.overflow&&lab.count>0;}
    check(identitiesValid,"identity combinations within character mesh budget");
    bool napeCovered=true;
    for(unsigned style=0;style<6;++style){
        hairMesh.clear();characters::build_hair(hairMesh,static_cast<characters::HairStyle>(style),{.1f,.08f,.05f});
        bool low=false,mid=false,upper=false,faceClear=true;
        for(unsigned i=0;i<hairMesh.count;++i){auto v=hairMesh.data[i];
            if(v.y<1.59f&&v.x<-.10f)low=true;
            if(v.y>1.61f&&v.y<1.64f&&v.x<-.125f)mid=true;
            if(v.y>1.66f&&v.y<1.69f&&v.x<-.125f)upper=true;
            if(v.y<1.69f&&v.x>.06f)faceClear=false;
        }
        napeCovered=napeCovered&&low&&mid&&upper&&faceClear&&!hairMesh.overflow;
    }
    check(napeCovered,"all hairstyles cover posterior skull toward nape without facial intrusion");
    static CharacterMesh jersey,sleeve;characters::build_jersey(jersey,{.22f,.48f,.72f});characters::build_sleeve(sleeve,1,{.22f,.48f,.72f});
    bool collarOpen=true;unsigned collarVertices=0;for(unsigned i=0;i<jersey.count;++i){auto v=jersey.data[i];if(v.y>1.48f){++collarVertices;collarOpen=collarOpen&&(v.x*v.x+v.z*v.z>.006f);}}
    check(!jersey.overflow&&!sleeve.overflow&&jersey.count==2304&&sleeve.count==1152&&collarVertices>0&&collarOpen,"jersey shell open collar and sleeve trim");
    check(chest.depth<.14f&&chest.chest<.015f&&arm[6].width<.065f&&calf[4].width<.073f&&thigh[6].width<.095f,"lean footballer reference proportions");
    static CharacterMesh shortsLeg,sockMesh,waistMesh;
    characters::build_shorts_leg(shortsLeg,1,{.24f,.29f,.36f});
    characters::build_sock(sockMesh,1,{.78f,.81f,.83f},{.22f,.48f,.72f});
    characters::build_shorts_waist(waistMesh,{.24f,.29f,.36f});
    float shortsBottom=2,sockTop=0,sockBottom=2;
    for(unsigned i=0;i<shortsLeg.count;++i)shortsBottom=std::min(shortsBottom,shortsLeg.data[i].y);
    for(unsigned i=0;i<sockMesh.count;++i){sockTop=std::max(sockTop,sockMesh.data[i].y);sockBottom=std::min(sockBottom,sockMesh.data[i].y);}
    check(!shortsLeg.overflow&&!sockMesh.overflow&&!waistMesh.overflow&&shortsLeg.count==576&&sockMesh.count==1152&&waistMesh.count==384,"retro shorts hems waistband and sock bands");
    check(std::abs(shortsBottom-.682f)<.001f&&std::abs(sockTop-.43f)<.001f&&std::abs(sockBottom-.09f)<.001f,"retro garment lengths preserve exposed thigh and ankle");
    build_character_lab(lab,characters::HairStyle::Curly,identity);check(!lab.overflow,"retro garments fit character budget");
    static CharacterMesh bootA,bootB;characters::build_boot(bootA,1,{.16f,.18f,.21f});characters::build_boot(bootB,-1,{.16f,.18f,.21f});
    float bootMin=2,bootMax=0;bool bootMirror=true;unsigned groundVertices=0;
    for(unsigned i=0;i<bootA.count;++i){auto v=bootA.data[i];bootMin=std::min(bootMin,v.y);bootMax=std::max(bootMax,v.y);if(std::abs(v.y)<.0001f)++groundVertices;bool found=false;for(unsigned j=0;j<bootB.count&&!found;++j){auto w=bootB.data[j];found=std::abs(v.x-w.x)<.0001f&&std::abs(v.y-w.y)<.0001f&&std::abs(v.z+w.z)<.0001f;}bootMirror=bootMirror&&found;}
    check(!bootA.overflow&&!bootB.overflow&&bootA.count==3264&&bootB.count==bootA.count&&bootMirror,"mirrored detailed classic boots");
    check(std::abs(bootMin)<.0001f&&std::abs(bootMax-.09f)<.001f&&groundVertices>=144,"studs contact ground and ankle height preserved");
    build_character_lab(lab,characters::HairStyle::Curly,identity);check(!lab.overflow,"detailed boots fit character budget");
    static CharacterMesh marks,accessories;characters::build_kit_marks(marks,10);characters::build_kit_accessories(accessories);
    unsigned frontMarks=0,backMarks=0;for(unsigned i=0;i<marks.count;++i){auto v=marks.data[i];if(v.x>0)++frontMarks;else ++backMarks;}
    check(!marks.overflow&&!accessories.overflow&&frontMarks==105&&backMarks==768&&accessories.count==384,"kit number crest and accessories");
    build_character_lab(lab,characters::HairStyle::Curly,identity);check(!lab.overflow,"kit details fit character budget");
    static CharacterMesh gloveA,gloveB;characters::build_keeper_glove(gloveA,1);characters::build_keeper_glove(gloveB,-1);
    bool gloveMirror=true;for(unsigned i=0;i<gloveA.count;++i){auto v=gloveA.data[i];bool found=false;for(unsigned j=0;j<gloveB.count&&!found;++j){auto w=gloveB.data[j];found=std::abs(v.x-w.x)<.0001f&&std::abs(v.y-w.y)<.0001f&&std::abs(v.z+w.z)<.0001f;}gloveMirror=gloveMirror&&found;}
    check(!gloveA.overflow&&!gloveB.overflow&&gloveA.count==1488&&gloveB.count==gloveA.count&&gloveMirror,"mirrored padded goalkeeper gloves");
    check(!characters::set_identity(identity,5,2)&&characters::set_identity(identity,5,1),"goalkeeper role option");
    bool keeperBudget=true;for(unsigned i=0;i<6;++i){identity.beard=2;build_character_lab(lab,static_cast<characters::HairStyle>(i),identity);keeperBudget=keeperBudget&&!lab.overflow&&lab.count>0;}
    check(keeperBudget,"goalkeeper kits fit budget across hairstyles");
    build_character_lab(lab,characters::HairStyle::Classic,{});unsigned materialCounts[6]={};bool validMaterials=true;
    for(unsigned i=0;i<lab.count;++i){float mat=lab.data[i].material;if(mat==20)continue;int k=int(mat)-14;if(k<0||k>=6||mat!=float(k+14))validMaterials=false;else ++materialCounts[k];}
    for(unsigned i=0;i<6;++i)validMaterials=validMaterials&&materialCounts[i]>0;
    check(validMaterials&&!lab.overflow,"six character surface materials and budget");
    check(lab.count>0&&lab.data[0].material==20.f,"studio pedestal material");
    auto looseHem=characters::shorts_fabric_ring(0),looseShirt=characters::jersey_fabric_ring(3);
    check(looseHem.depth>characters::thigh_shorts_profile[0].depth+.03f&&looseHem.width>characters::thigh_shorts_profile[0].width+.025f&&looseShirt.width>characters::torso_profile[3].width+.020f&&looseShirt.width<characters::torso_profile[3].width+.028f,"relaxed garment ease");
    bool hipInsertion=true;
    for(unsigned j=0;j<=8;++j){float a=float(j)*3.14159265f/8.f;
      auto p=characters::shorts_root_point(std::cos(a),std::sin(a),1);
      auto q=characters::shorts_root_point(std::cos(a),std::sin(a),-1);
      auto w=characters::profile_point(characters::shorts_join,std::cos(a),std::sin(a));
      hipInsertion=hipInsertion&&std::abs(p.x-w.x)<.0001f&&std::abs(p.z-w.z)<.0001f&&std::abs(p.z+q.z)<.0001f;
    }
    check(hipInsertion,"continuous shared shorts pelvis boundary");
    bool bodyOptions=true;characters::Identity variant{};
    for(unsigned body=0;body<3;++body)for(unsigned height=0;height<3;++height){
      variant.body=body;variant.height=height;build_character_lab(lab,characters::HairStyle::Classic,variant);
      float top=0,skinTop=0;for(unsigned i=0;i<lab.count;++i){auto v=lab.data[i];if(v.material!=20.f)top=std::max(top,v.y);if(v.material==14.f)skinTop=std::max(skinTop,v.y);}
      float expected=height==1?1.70f:height==2?1.90f:1.80f;
      // Classic crown reaches 1.825 m at nominal 1.80 m stature.
      float expectedHair=1.825f*expected/1.80f;
      bodyOptions=bodyOptions&&!lab.overflow&&std::abs(skinTop-expected)<.025f&&std::abs(top-expectedHair)<.001f;
    }
    check(bodyOptions&&!characters::set_identity(variant,6,3)&&!characters::set_identity(variant,7,3),"nine body and height combinations");
    unsigned lodCounts[3]={};bool lodValid=true;
    for(unsigned i=0;i<3;++i){lab.clear();build_character_model(lab,characters::HairStyle::Classic,{},static_cast<characters::CharacterLOD>(i));lodCounts[i]=lab.count;lodValid=lodValid&&!lab.overflow&&lab.count%3==0&&lab.count>0;}
    check(lodValid&&lodCounts[0]>lodCounts[1]&&lodCounts[1]>lodCounts[2],"descending character LOD budgets");
    check(characters::character_lod(11.f)==characters::CharacterLOD::Full&&characters::character_lod(12.f)==characters::CharacterLOD::Medium&&characters::character_lod(25.f)==characters::CharacterLOD::Far,"character LOD distance thresholds");
    bool rigValid=true;for(unsigned i=1;i<unsigned(characters::Joint::Count);++i)rigValid=rigValid&&characters::rest_rig[i].parent>=0&&unsigned(characters::rest_rig[i].parent)<i;
    check(rigValid,"rest rig parent hierarchy");
    static MatchActorMesh matchActors;
    matchView=camera(1.6f,0,0,0,1);
    build_dynamic(matchActors,0,0,{},nullptr,1,false,{1,0},{},false,false,nullptr,nullptr,nullptr,match_actor);
    bool matchMaterial=false;for(unsigned i=0;i<matchActors.count;++i)if(matchActors.data[i].material==14.f)matchMaterial=true;
    check(!matchActors.overflow&&matchMaterial&&matchActors.count>16000,"static match character integration and budget");
    build_animation_lab(lab,true);check(unsigned(characters::Joint::Count)==25&&!lab.overflow&&lab.count==25*36+24*12,"animation lab skeleton geometry");
    build_animation_lab(lab,false);check(!lab.overflow&&lab.count>25*36+24*12,"animation lab model geometry");
    characters::RigPose rest;rest.evaluate();bool restOk=true,bonesOk=true;auto posed=characters::diagnostic_pose(1);
    for(unsigned i=0;i<characters::joint_count;++i){auto a=characters::rest_rig[i];auto delta=rest.position(i)-a.position;restOk=restOk&&dot(delta,delta)<1e-8f;if(a.parent>=0){auto v=posed.position(i)-posed.position(unsigned(a.parent));auto r=a.position-characters::rest_rig[a.parent].position;bonesOk=bonesOk&&std::abs(dot(v,v)-dot(r,r))<1e-5f;}}
    check(restOk&&bonesOk,"hierarchical transforms preserve rest pose and bone lengths");
    auto q=characters::nlerp({}, {0,0,0,-1},.5f);check(std::abs(q.w-1)<1e-5f,"quaternion shortest arc");
    auto rot=characters::joint_matrix({}, {0,0,.70710678f,.70710678f});auto v=characters::transform_point(rot,{1,0,0});check(std::abs(v.x)<1e-5f&&std::abs(v.y-1)<1e-5f,"quaternion rotation matrix");
    auto wrist=unsigned(characters::Joint::WristL);auto shift=posed.position(wrist)-rest.position(wrist);check(dot(shift,shift)>.01f,"parent rotation propagates to wrist");
    auto knee=unsigned(characters::Joint::KneeL),elbow=unsigned(characters::Joint::ElbowL);
    auto k=characters::constrain_rotation(knee,{0,0,.70710678f,.70710678f});
    auto e=characters::constrain_rotation(elbow,{0,0,-.70710678f,.70710678f});
    check(k.z/k.w<=.03501f&&e.z/e.w>=-.03501f,"joint hyperextension limits");
    bool limitsOk=true;for(unsigned i=1;i<characters::joint_count;++i){auto a=characters::constrain_rotation(i,{.5f,.5f,.5f,.5f});auto b=characters::constrain_rotation(i,{-.5f,-.5f,-.5f,-.5f});auto l=characters::joint_limits[i];limitsOk=limitsOk&&std::abs(characters::quat_dot(a,a)-1)<1e-5f&&characters::quat_dot(a,b)>.99999f&&a.x/a.w<=l.high.x+1e-5f&&a.y/a.w<=l.high.y+1e-5f&&a.z/a.w<=l.high.z+1e-5f;}
    check(limitsOk,"normalized and sign invariant joint constraints");
    characters::RigPose constrained;constrained.rotations[knee]={0,0,.70710678f,.70710678f};constrained.evaluate();auto expectedKnee=characters::joint_matrix(characters::rest_rig[knee].position-characters::rest_rig[characters::rest_rig[knee].parent].position,k);
    check(std::abs(constrained.local[knee].m[1]-expectedKnee.m[1])<1e-5f,"FK applies joint limits");
    build_skinned_model(lab);auto bind=characters::skin_palette(rest),animated=characters::skin_palette(posed);bool weightsOk=true,bindOk=true,moved=false;
    for(unsigned i=0;i<lab.count;++i){auto v=lab.data[i];unsigned packed=unsigned(v.u);characters::SkinWeight sw{packed/32,packed%32,v.v};weightsOk=weightsOk&&sw.a<characters::joint_count&&sw.b<characters::joint_count&&sw.blend>=0&&sw.blend<=1;if(!weightsOk)break;V3 p{v.x,v.y,v.z};auto delta=characters::skin_point(p,sw,bind)-p;bindOk=bindOk&&dot(delta,delta)<1e-8f;auto motion=characters::skin_point(p,sw,animated)-p;moved=moved||dot(motion,motion)>.01f;}
    check(!lab.overflow&&weightsOk&&bindOk&&moved,"skin weights bind identity and animated deformation");
    auto jointA=characters::skin_weight({0,.52f,.115f}),jointB=characters::skin_weight({0,.5201f,.115f});check(jointA.a==jointB.a&&jointA.b==jointB.b&&std::abs(jointA.blend-jointB.blend)<.002f,"smooth knee transition");
    auto torsoW=characters::region_weight({0,1.15f,.35f},characters::SkinRegion::Torso);auto armW=characters::region_weight({0,1.15f,.35f},characters::SkinRegion::Arm,1);auto shortsW=characters::region_weight({0,.915f,-.01f},characters::SkinRegion::Shorts,1);
    check(torsoW.a==unsigned(characters::Joint::Pelvis)&&torsoW.b==unsigned(characters::Joint::Spine)&&armW.a==unsigned(characters::Joint::ShoulderL)&&shortsW.blend==0,"anatomical ownership prevents cross-region influence");
    const auto& clip=characters::diagnostic_clip();
    auto clipStart=characters::sample_clip(clip,-1),clipEnd=characters::sample_clip(clip,2),clipMid=characters::sample_clip(clip,.25f);
    check(characters::valid_clip(clip)&&dot(clipStart.position(wrist)-rest.position(wrist),clipStart.position(wrist)-rest.position(wrist))<1e-8f&&dot(clipEnd.position(wrist)-posed.position(wrist),clipEnd.position(wrist)-posed.position(wrist))<1e-8f,"clip endpoints and time clamping");
    auto shoulder=unsigned(characters::Joint::ShoulderL);auto expectedQ=characters::nlerp(clip.keys[0].rotations[shoulder],clip.keys[1].rotations[shoulder],.5f);
    check(characters::quat_dot(clipMid.rotations[shoulder],expectedQ)>.99999f,"clip temporal quaternion interpolation");
    characters::AnimationKey translationKeys[2]{};translationKeys[1].time=2;translationKeys[1].rootOffset={2,0,0};
    characters::AnimationClip translationClip{"translation",2,translationKeys,2};auto translated=characters::sample_clip(translationClip,.5f);
    check(std::abs(translated.rootOffset.x-.5f)<1e-6f,"clip root translation interpolation");
    translationKeys[1].time=0;check(!characters::valid_clip(translationClip)&&characters::sample_clip(translationClip,1).rootOffset.x==0,"invalid clip fallback");
    characters::AnimationPlayer player;player.play();player.advance(.125f);player.pause();player.advance(.125f);
    check(std::abs(player.time-.125f)<1e-6f,"playback pause and elapsed time");
    player.seek(.9f);player.loop=false;player.play();player.advance(.2f);
    check(player.state==characters::PlaybackState::Finished&&player.time==1,"playback finish");
    player.seek(.9f);player.loop=true;player.play();player.advance(.2f);
    check(std::abs(player.time-.1f)<1e-5f,"playback loop");
    player.stop();player.step(1);check(std::abs(player.time-1.f/60)<1e-6f,"playback frame step");
    characters::AnimationStateMachine machine;
    check(machine.update(.1f,1,false,false)&&machine.state==characters::AnimationState::Walk&&!machine.update(.1f,1,false,false)&&machine.elapsed>.09f&&machine.update(.1f,4,true,false)&&machine.state==characters::AnimationState::Sprint&&machine.update(.1f,4,true,true)&&machine.state==characters::AnimationState::Action,"animation state transitions");
    auto mixed=characters::blend_poses(rest,posed,.5f);auto expectedBlend=characters::nlerp(rest.rotations[shoulder],posed.rotations[shoulder],.5f);
    check(characters::quat_dot(mixed.rotations[shoulder],expectedBlend)>.99999f,"blend local rotations");
    characters::AnimationPlayer fading;fading.seek(1);auto beforeFade=fading.pose();fading.transition(characters::rest_clip(),.3f);auto afterFade=fading.pose();auto diffFade=beforeFade.position(wrist)-afterFade.position(wrist);
    check(dot(diffFade,diffFade)<1e-8f,"crossfade starts at displayed pose");
    fading.advance(.15f);auto midFade=fading.pose();fading.transition(characters::diagnostic_clip(),.3f);auto interruptDiff=midFade.position(wrist)-fading.pose().position(wrist);check(dot(interruptDiff,interruptDiff)<1e-8f,"interrupted crossfade continuity");
    fading.transition(characters::rest_clip(),.3f);fading.advance(.2f);fading.advance(.2f);auto endDiff=fading.pose().position(wrist)-rest.position(wrist);check(dot(endDiff,endDiff)<1e-8f,"crossfade completes at target");
    const auto& idle=characters::idle_clip();auto idleStart=characters::sample_clip(idle,0),idleEnd=characters::sample_clip(idle,4);
    bool idleLoop=true,feetPlanted=true;for(unsigned i=0;i<characters::joint_count;++i){auto delta=idleStart.position(i)-idleEnd.position(i);idleLoop=idleLoop&&dot(delta,delta)<1e-8f;}
    for(unsigned frame=0;frame<=80;++frame){auto pose=characters::sample_clip(idle,float(frame)/20);for(auto joint:{characters::Joint::AnkleL,characters::Joint::AnkleR,characters::Joint::ToeL,characters::Joint::ToeR}){auto delta=pose.position(unsigned(joint))-rest.position(unsigned(joint));feetPlanted=feetPlanted&&dot(delta,delta)<1e-8f;}}
    auto idlePeak=characters::sample_clip(idle,2);auto idleMotion=idlePeak.position(wrist)-idleStart.position(wrist);
    check(characters::valid_clip(idle)&&idleLoop&&feetPlanted&&dot(idleMotion,idleMotion)>1e-6f,"idle cycle continuity planted feet and upper body motion");
    const auto& walk=characters::walk_clip();auto walkStart=characters::sample_clip(walk,0),walkHalf=characters::sample_clip(walk,walk.duration*.5f),walkEnd=characters::sample_clip(walk,walk.duration);
    bool walkLoop=true;for(unsigned i=0;i<characters::joint_count;++i){auto delta=walkStart.position(i)-walkEnd.position(i);walkLoop=walkLoop&&dot(delta,delta)<1e-8f;}
    auto leftHip=unsigned(characters::Joint::HipL),rightHip=unsigned(characters::Joint::HipR);
    check(characters::valid_clip(walk)&&walkLoop&&characters::quat_dot(walkStart.rotations[leftHip],walkHalf.rotations[rightHip])>.99999f&&characters::quat_dot(walkStart.rotations[rightHip],walkHalf.rotations[leftHip])>.99999f,"walk cycle closure and alternating legs");
    auto walkSwing=characters::sample_clip(walk,.75f);
    check(walkSwing.rotations[unsigned(characters::Joint::KneeL)].z<-.25f&&walkSwing.rotations[shoulder].z>0,"walk swing knee and opposing arm");
    const auto& run=characters::run_clip();auto runStart=characters::sample_clip(run,0),runHalf=characters::sample_clip(run,run.duration*.5f),runEnd=characters::sample_clip(run,run.duration);
    bool runLoop=true;for(unsigned i=0;i<characters::joint_count;++i){auto delta=runStart.position(i)-runEnd.position(i);runLoop=runLoop&&dot(delta,delta)<1e-8f;}
    check(characters::valid_clip(run)&&runLoop&&run.duration<walk.duration&&characters::quat_dot(runStart.rotations[leftHip],runHalf.rotations[rightHip])>.99999f&&characters::quat_dot(runStart.rotations[rightHip],runHalf.rotations[leftHip])>.99999f,"run cycle closure and alternating legs");
    auto runSwing=characters::sample_clip(run,.5f),runAir=characters::sample_clip(run,.3f);
    check(runSwing.rotations[unsigned(characters::Joint::KneeL)].z<-.5f&&runStart.rotations[unsigned(characters::Joint::Spine)].z<0&&runAir.rootOffset.y>.05f,"run recovery forward lean and airborne lift");
    const auto& sprint=characters::sprint_clip();auto sprintStart=characters::sample_clip(sprint,0),sprintHalf=characters::sample_clip(sprint,sprint.duration*.5f),sprintEnd=characters::sample_clip(sprint,sprint.duration);
    bool sprintLoop=true;for(unsigned i=0;i<characters::joint_count;++i){auto delta=sprintStart.position(i)-sprintEnd.position(i);sprintLoop=sprintLoop&&dot(delta,delta)<1e-8f;}
    check(characters::valid_clip(sprint)&&sprintLoop&&sprint.duration<run.duration&&characters::quat_dot(sprintStart.rotations[leftHip],sprintHalf.rotations[rightHip])>.99999f&&characters::quat_dot(sprintStart.rotations[rightHip],sprintHalf.rotations[leftHip])>.99999f,"sprint cycle closure and alternating legs");
    auto sprintSwing=characters::sample_clip(sprint,.4f),sprintAir=characters::sample_clip(sprint,.24f);
    check(sprintSwing.rotations[unsigned(characters::Joint::KneeL)].z<runSwing.rotations[unsigned(characters::Joint::KneeL)].z&&sprintStart.rotations[unsigned(characters::Joint::Spine)].z<runStart.rotations[unsigned(characters::Joint::Spine)].z&&sprintAir.rootOffset.y>runAir.rootOffset.y,"sprint stronger recovery lean and airborne lift");
    const auto& brake=characters::brake_clip();auto brakeImpact=characters::sample_clip(brake,.26f),brakeEnd=characters::sample_clip(brake,1);
    bool brakeRest=true;for(unsigned i=0;i<characters::joint_count;++i){auto delta=brakeEnd.position(i)-idleStart.position(i);brakeRest=brakeRest&&dot(delta,delta)<1e-8f;}
    check(characters::valid_clip(brake)&&!brake.cyclic&&brakeRest&&brakeImpact.rootOffset.y<-.09f&&brakeImpact.rotations[unsigned(characters::Joint::Spine)].z>0,"braking absorption backward lean and idle endpoint");
    characters::AnimationPlayer braking;braking.select(brake);braking.loop=true;braking.play();for(int i=0;i<5;++i)braking.advance(.25f);
    check(braking.state==characters::PlaybackState::Finished&&braking.time==brake.duration,"braking one shot ignores loop preference");
    bool directionalLoops=true;for(unsigned c=7;c<10;++c){const auto& clip=characters::lab_clip(c);auto first=characters::sample_clip(clip,0),last=characters::sample_clip(clip,clip.duration);directionalLoops=directionalLoops&&characters::valid_clip(clip)&&clip.cyclic;for(unsigned i=0;i<characters::joint_count;++i){auto delta=first.position(i)-last.position(i);directionalLoops=directionalLoops&&dot(delta,delta)<1e-8f;}}
    auto sl=characters::sample_clip(characters::strafe_clip(true),.25f),sr=characters::sample_clip(characters::strafe_clip(false),.25f);
    check(directionalLoops&&sl.rootOffset.z>0&&sr.rootOffset.z<0&&std::abs(sl.rotations[leftHip].x+sr.rotations[rightHip].x)<1e-6f&&std::abs(sl.rotations[leftHip].z-sr.rotations[rightHip].z)<1e-6f,"directional cycles and mirrored lateral motion");
    auto backPose=characters::sample_clip(characters::backward_clip(),0),backHalf=characters::sample_clip(characters::backward_clip(),.6f);
    check(backPose.rotations[leftHip].z<0&&characters::quat_dot(backPose.rotations[leftHip],backHalf.rotations[rightHip])>.99999f&&backPose.rootOffset.y<0,"backward alternating defensive steps");
    check(&characters::next_lab_clip(&characters::lab_clip(43))==&characters::diagnostic_clip(),"lab clip registry wraps");
    auto ikLength=[](V3 v){return std::sqrt(dot(v,v));};
    auto ikCheck=[&](characters::TwoBoneIK s,V3 origin,float a,float b){return s.valid&&std::abs(ikLength(s.middle-origin)-a)<1e-4f&&std::abs(ikLength(s.end-s.middle)-b)<1e-4f;};
    V3 ikOrigin{0,0,0};auto ik=characters::solve_two_bone(ikOrigin,{0,-.6f,0},{1,0,0},.42f,.43f);
    check(ikCheck(ik,ikOrigin,.42f,.43f)&&ik.reachable&&ik.middle.x>0&&ikLength(ik.end-V3{0,-.6f,0})<1e-5f,"two bone IK reachable and pole");
    auto ikFar=characters::solve_two_bone(ikOrigin,{0,-2,0},{0,-1,0},.42f,.43f);
    auto ikClose=characters::solve_two_bone(ikOrigin,ikOrigin,{1,0,0},.42f,.43f);
    auto ikFold=characters::solve_two_bone(ikOrigin,ikOrigin,{0,-1,0},.4f,.4f);
    check(ikCheck(ikFar,ikOrigin,.42f,.43f)&&!ikFar.reachable&&ikCheck(ikClose,ikOrigin,.42f,.43f)&&!ikClose.reachable&&ikCheck(ikFold,ikOrigin,.4f,.4f)&&ikFold.reachable,"two bone IK reach clamp and degenerate targets");
    check(!characters::solve_two_bone(ikOrigin,{1,0,0},{0,1,0},0,.4f).valid,"two bone IK rejects zero length");
    bool compactSupport=true;
    for(bool left:{true,false}){
        auto pose=characters::sample_clip(characters::strafe_clip(left),0);
        auto hip=unsigned(left?characters::Joint::HipR:characters::Joint::HipL);
        auto ankle=unsigned(left?characters::Joint::AnkleR:characters::Joint::AnkleL);
        auto pelvis=pose.position(unsigned(characters::Joint::Pelvis));
        compactSupport=compactSupport&&std::abs(pose.position(ankle).z-pelvis.z)<.16f&&std::abs(pose.rotations[hip].x)<.025f;
    }
    check(compactSupport,"strafe initial support foot gathered beneath torso on both sides");
    characters::RigPose footPose;footPose.evaluate();auto footTarget=footPose.position(unsigned(characters::Joint::AnkleL));footTarget.y+=.08f;
    auto beforeFoot=characters::leg_error(footPose.position(unsigned(characters::Joint::AnkleL)),footTarget);
    bool footSolved=characters::solve_foot(footPose,true,footTarget);
    check(footSolved&&characters::leg_error(footPose.position(unsigned(characters::Joint::AnkleL)),footTarget)<beforeFoot*.1f,"foot IK reduces ankle target error");
    characters::FootLock footLock;auto anchorFoot=footLock.update({.2f,.1f,.3f},true,0);auto heldFoot=footLock.update({.4f,.2f,.5f},true,0);
    check(characters::leg_error(anchorFoot,heldFoot)<1e-9f&&heldFoot.y==.09f,"foot locking holds contact anchor");
    footLock.update({},false,0);auto nextFoot=footLock.update({.4f,.2f,.5f},true,0);
    check(nextFoot.x==.4f&&nextFoot.z==.5f,"foot locking releases and reacquires");
    bool strafeGathered=true;
    for(bool left:{true,false}){
        const auto& clip=characters::strafe_clip(left);
        auto initial=characters::sample_clip(clip,0),travel=characters::sample_clip(clip,.375f);
        auto pelvis=initial.position(unsigned(characters::Joint::Pelvis));
        auto l=initial.position(unsigned(characters::Joint::AnkleL)),r=initial.position(unsigned(characters::Joint::AnkleR));
        float sign=left?1.f:-1.f;
        strafeGathered=strafeGathered&&std::abs(l.z+r.z-2*pelvis.z)<1e-5f&&std::abs(l.z-pelvis.z)<.16f&&std::abs(r.z-pelvis.z)<.16f&&std::abs(l.y-r.y)<1e-5f&&sign*travel.rootOffset.z>.14f&&sign*(travel.position(unsigned(characters::Joint::Chest)).z-initial.position(unsigned(characters::Joint::Chest)).z)>.14f;
    }
    check(strafeGathered,"strafe symmetric initial stance and torso follows leading leg");
    characters::RigPose swingPose;swingPose.rootOffset={0,.25f,0};swingPose.rotations[unsigned(characters::Joint::AnkleL)]=characters::normalized({0,0,.15f,1});swingPose.evaluate();
    auto swingBefore=swingPose;characters::FootLock swingLock;
    characters::ground_foot(swingPose,true,0,swingLock,false);
    check(!swingLock.active&&characters::quat_dot(swingPose.rotations[unsigned(characters::Joint::AnkleL)],swingBefore.rotations[unsigned(characters::Joint::AnkleL)])>.99999f,"airborne foot preserves authored ankle rotation");
    characters::RigPose lowPelvis;lowPelvis.rootOffset.y=-.03f;lowPelvis.evaluate();
    float oldClear=characters::foot_clearance(lowPelvis,true);
    float correction=characters::adjust_pelvis(lowPelvis,0,1,1);
    check(correction>0&&correction<=.045f&&characters::foot_clearance(lowPelvis,true)>oldClear,"pelvis raises penetrating feet within bound");
    characters::RigPose airPelvis;airPelvis.rootOffset.y=.2f;airPelvis.evaluate();
    check(characters::adjust_pelvis(airPelvis,0,0,0)==0,"pelvis preserves airborne lift");
    const auto& dribble=characters::dribble_clip();auto dribbleStart=characters::sample_clip(dribble,0),dribbleEnd=characters::sample_clip(dribble,1),dribbleHalf=characters::sample_clip(dribble,.5f);
    bool dribbleLoop=true;for(unsigned i=0;i<characters::joint_count;++i){auto delta=dribbleStart.position(i)-dribbleEnd.position(i);dribbleLoop=dribbleLoop&&dot(delta,delta)<1e-8f;}
    check(characters::valid_clip(dribble)&&dribbleLoop&&characters::quat_dot(dribbleStart.rotations[leftHip],dribbleHalf.rotations[rightHip])>.99999f&& &characters::lab_clip(10)==&dribble,"dribble cyclic alternating steps and registry");
    bool receptionValid=true;
    for(bool left:{true,false}){
        const auto& clip=characters::reception_clip(left);
        auto start=characters::sample_clip(clip,0),end=characters::sample_clip(clip,1);
        auto contact=characters::sample_clip(clip,characters::reception_contact_time),cushion=characters::sample_clip(clip,.46f);
        unsigned hip=unsigned(left?characters::Joint::HipL:characters::Joint::HipR);
        receptionValid=receptionValid&&characters::valid_clip(clip)&&!clip.cyclic&&contact.rotations[hip].z>cushion.rotations[hip].z&&(left?contact.rootOffset.z<0:contact.rootOffset.z>0);
        for(unsigned i=0;i<characters::joint_count;++i){auto delta=start.position(i)-end.position(i);receptionValid=receptionValid&&dot(delta,delta)<1e-8f;}
        characters::AnimationPlayer receivePlayer;receivePlayer.select(clip);receivePlayer.play();for(int i=0;i<5;++i)receivePlayer.advance(.25f);
        receptionValid=receptionValid&&receivePlayer.state==characters::PlaybackState::Finished;
    }
    check(receptionValid&& &characters::lab_clip(11)==&characters::reception_clip(true)&& &characters::lab_clip(12)==&characters::reception_clip(false),"bilateral reception contact cushioning and finite playback");
    bool strikesValid=true;
    for(bool left:{true,false})for(bool shot:{false,true}){
        const auto& clip=characters::strike_clip(left,shot);
        unsigned hip=unsigned(left?characters::Joint::HipL:characters::Joint::HipR);
        auto start=characters::sample_clip(clip,0),end=characters::sample_clip(clip,clip.duration);
        auto windup=characters::sample_clip(clip,shot?.34f:.30f),contact=characters::sample_clip(clip,shot?characters::shot_contact_time:characters::pass_contact_time);
        auto follow=characters::sample_clip(clip,shot?.62f:.53f);
        strikesValid=strikesValid&&characters::valid_clip(clip)&&!clip.cyclic&&windup.rotations[hip].z<0&&contact.rotations[hip].z>0&&follow.rotations[hip].z>contact.rotations[hip].z;
        for(unsigned i=0;i<characters::joint_count;++i){auto delta=start.position(i)-end.position(i);strikesValid=strikesValid&&dot(delta,delta)<1e-8f;}
        characters::AnimationPlayer player;player.select(clip);player.play();for(int i=0;i<6;++i)player.advance(.25f);
        strikesValid=strikesValid&&player.state==characters::PlaybackState::Finished&& &characters::lab_clip(13+(shot?2:0)+(left?0:1))==&clip;
    }
    check(strikesValid,"bilateral pass and shot windup contact follow through and finite playback");
    check(characters::sample_clip(characters::strike_clip(true,true),.62f).rotations[leftHip].z>characters::sample_clip(characters::strike_clip(true,false),.53f).rotations[leftHip].z,"shot has greater follow through than pass");
    bool medialPass=true,powerValid=true;
    for(bool left:{true,false}){
        auto pass=characters::sample_clip(characters::strike_clip(left,false),characters::pass_contact_time);
        unsigned ankle=unsigned(left?characters::Joint::AnkleL:characters::Joint::AnkleR);
        float sign=left?1.f:-1.f;
        auto normal=characters::transform_point(pass.global[ankle],{0,0,-sign})-pass.position(ankle);
        medialPass=medialPass&&normal.x>.7f;
        const auto& clip=characters::power_shot_clip(left);
        unsigned hip=unsigned(left?characters::Joint::HipL:characters::Joint::HipR),knee=unsigned(left?characters::Joint::KneeL:characters::Joint::KneeR);
        auto wind=characters::sample_clip(clip,.38f),follow=characters::sample_clip(clip,.70f);
        auto ordinaryWind=characters::sample_clip(characters::strike_clip(left,true),.34f),ordinaryFollow=characters::sample_clip(characters::strike_clip(left,true),.62f);
        powerValid=powerValid&&characters::valid_clip(clip)&&!clip.cyclic&&wind.rotations[knee].z<ordinaryWind.rotations[knee].z&&follow.rotations[hip].z>ordinaryFollow.rotations[hip].z&& &characters::lab_clip(left?17:18)==&clip;
        characters::AnimationPlayer power;power.select(clip);power.play();for(int i=0;i<6;++i)power.advance(.25f);
        powerValid=powerValid&&power.state==characters::PlaybackState::Finished;
    }
    check(medialPass,"pass medial foot surface faces forward on both sides");
    check(powerValid,"power shot stronger knee windup and follow through, finite playback");
    bool tacklesValid=true;
    for(bool left:{true,false})for(bool slide:{false,true}){
        const auto& clip=characters::tackle_clip(left,slide);
        auto start=characters::sample_clip(clip,0),end=characters::sample_clip(clip,clip.duration);
        auto contact=characters::sample_clip(clip,slide?characters::sliding_tackle_contact_time:characters::standing_tackle_contact_time);
        unsigned hip=unsigned(left?characters::Joint::HipL:characters::Joint::HipR);
        tacklesValid=tacklesValid&&characters::valid_clip(clip)&&!clip.cyclic&&contact.rotations[hip].z>.3f&&contact.rootOffset.y<(slide?-.5f:0.f)&& &characters::lab_clip(19+(slide?2:0)+(left?0:1))==&clip;
        for(unsigned i=0;i<characters::joint_count;++i){auto delta=start.position(i)-end.position(i);tacklesValid=tacklesValid&&dot(delta,delta)<1e-8f;}
        characters::AnimationPlayer player;player.select(clip);player.play();for(int i=0;i<8;++i)player.advance(.25f);
        tacklesValid=tacklesValid&&player.state==characters::PlaybackState::Finished;
    }
    check(tacklesValid,"bilateral standing and sliding tackles contact recovery and registry");
    bool keeperValid=true;
    for(unsigned i=23;i<30;++i){
        const auto& clip=characters::lab_clip(i);
        auto start=characters::sample_clip(clip,0),end=characters::sample_clip(clip,clip.duration);
        keeperValid=keeperValid&&characters::valid_clip(clip)&&clip.cyclic==(i<26);
        for(unsigned j=0;j<characters::joint_count;++j){auto delta=start.position(j)-end.position(j);keeperValid=keeperValid&&dot(delta,delta)<1e-8f;}
        characters::AnimationPlayer player;player.select(clip);player.play();for(int j=0;j<9;++j)player.advance(.25f);
        keeperValid=keeperValid&&(i<26?player.state==characters::PlaybackState::Playing:player.state==characters::PlaybackState::Finished);
    }
    auto low=characters::sample_clip(characters::lab_clip(26),.6f),high=characters::sample_clip(characters::lab_clip(27),.6f);
    auto dl=characters::sample_clip(characters::lab_clip(28),.8f),dr=characters::sample_clip(characters::lab_clip(29),.8f);
    check(keeperValid&&low.rootOffset.y<-.3f&&high.rootOffset.y>.2f&&dl.rootOffset.z>.6f&&dr.rootOffset.z<-.6f,"keeper clips ready shuffle catches mirrored dives and playback");
    bool duelValid=true;
    for(unsigned i=30;i<38;++i){
        const auto& clip=characters::lab_clip(i);
        auto start=characters::sample_clip(clip,0),end=characters::sample_clip(clip,clip.duration);
        duelValid=duelValid&&characters::valid_clip(clip)&&clip.cyclic==(i<32);
        for(unsigned j=0;j<characters::joint_count;++j){auto delta=start.position(j)-end.position(j);duelValid=duelValid&&dot(delta,delta)<1e-8f;}
        characters::AnimationPlayer player;player.select(clip);player.play();for(int j=0;j<8;++j)player.advance(.25f);
        duelValid=duelValid&&(i<32?player.state==characters::PlaybackState::Playing:player.state==characters::PlaybackState::Finished);
    }
    check(duelValid,"duel and orientation clips registry recovery and playback");
    auto shieldL=characters::sample_clip(characters::lab_clip(30),.6f),shieldR=characters::sample_clip(characters::lab_clip(31),.6f);
    auto absorbL=characters::sample_clip(characters::lab_clip(34),.4f);
    check(shieldL.rootOffset.z>.07f&&shieldR.rootOffset.z<-.07f&&absorbL.rootOffset.z<-.1f,"duel mirrored support and contact absorption");
    characters::RigPose orientL,orientR;orientL.evaluate();orientR.evaluate();
    characters::orient_body(orientL,{.35f,0,1});characters::orient_body(orientR,{.35f,0,-1});
    unsigned orientationHead=unsigned(characters::Joint::Head);
    auto forwardL=characters::transform_point(orientL.global[orientationHead],{1,0,0})-orientL.position(orientationHead);
    auto forwardR=characters::transform_point(orientR.global[orientationHead],{1,0,0})-orientR.position(orientationHead);
    check(forwardL.z>.5f&&forwardR.z<-.5f&&orientL.rootOffset.z==0,"layered body orientation mirrored without root translation");
    bool keeperDetail=true;
    for(unsigned i=23;i<30;++i)keeperDetail=keeperDetail&&characters::lab_clip(i).count==13;
    auto shuffleLead=characters::sample_clip(characters::lab_clip(24),.25f);
    auto shuffleTrail=characters::sample_clip(characters::lab_clip(24),.5f);
    unsigned keeperKL=unsigned(characters::Joint::KneeL),keeperKR=unsigned(characters::Joint::KneeR);
    check(keeperDetail&&shuffleLead.rotations[keeperKL].z<shuffleLead.rotations[keeperKR].z&&shuffleTrail.rotations[keeperKL].z>shuffleTrail.rotations[keeperKR].z,"keeper independent leading and trailing leg recovery");
    bool previewBallValid=true;
    for(unsigned i=0;i<characters::lab_clip_count;++i){
        const auto& clip=characters::lab_clip(i);
        bool expected=(i>=10&&i<=22)||(i>=26&&i<=33);
        for(unsigned f=0;f<=12;++f){auto b=lab_ball(clip,clip.duration*float(f)/12);previewBallValid=previewBallValid&&b.visible==expected&&(!b.visible||b.center.y>=.11f);}
    }
    check(previewBallValid,"lab ball visibility and ground clearance across all clips");
    auto passBefore=lab_ball(characters::lab_clip(13),0),passAfter=lab_ball(characters::lab_clip(13),1);
    check(passAfter.center.x>passBefore.center.x+1,"preview pass ball travels after contact");
    bool keeperReachImproves=true;
    for(unsigned i=26;i<=29;++i){
        const auto& clip=characters::lab_clip(i);
        float at=clip.duration*.5f;
        auto raw=characters::sample_clip(clip,at),solved=raw;
        auto ball=characters::keeper_ball_target(clip,at);
        characters::keeper_reach(solved,clip,at);
        float before=0,after=0;
        for(unsigned side=0;side<2;++side){
            unsigned palm=unsigned(side==0?characters::Joint::PalmL:characters::Joint::PalmR);
            auto target=ball+V3{-.035f,0,side==0?.095f:-.095f};
            before+=characters::leg_error(raw.position(palm),target);
            after+=characters::leg_error(solved.position(palm),target);
        }
        keeperReachImproves=keeperReachImproves&&after<before;
    }
    check(keeperReachImproves,"keeper hands actively reduce ball contact error in all four saves");
    bool reactionsValid=true;
    for(unsigned i=38;i<44;++i){
        const auto& clip=characters::lab_clip(i);
        auto start=characters::sample_clip(clip,0),end=characters::sample_clip(clip,clip.duration);
        auto mid=characters::sample_clip(clip,clip.duration*.44f);
        reactionsValid=reactionsValid&&characters::valid_clip(clip)&&!clip.cyclic&&clip.count==9&&mid.rootOffset.y<0&&(i%2==0?mid.rootOffset.z>0:mid.rootOffset.z<0);
        for(unsigned j=0;j<characters::joint_count;++j){auto delta=start.position(j)-end.position(j);reactionsValid=reactionsValid&&dot(delta,delta)<1e-8f;}
        characters::AnimationPlayer player;player.select(clip);player.play();for(int j=0;j<9;++j)player.advance(.25f);
        reactionsValid=reactionsValid&&player.state==characters::PlaybackState::Finished;
    }
    check(reactionsValid,"bilateral reaction clips registry finite playback and recovery");
    check(characters::sample_clip(characters::lab_clip(42),.88f).rootOffset.y<-.6f,"fall lowers root toward ground");
    characters::AnimationPlayer lodPlayer;lodPlayer.select(characters::walk_clip());lodPlayer.seek(.101f);
    auto fullPose=lodPlayer.pose();unsigned fullCount=lodPlayer.poseEvaluations;
    auto cachedFull=lodPlayer.pose_for_distance(40,true);
    bool animationLodValid=lodPlayer.poseEvaluations==fullCount;
    for(unsigned j=0;j<characters::joint_count;++j){auto delta=fullPose.position(j)-cachedFull.position(j);animationLodValid=animationLodValid&&dot(delta,delta)<1e-8f;}
    lodPlayer.pose_for_distance(30);unsigned reducedCount=lodPlayer.reducedEvaluations;
    lodPlayer.seek(.11f);lodPlayer.pose_for_distance(30);
    animationLodValid=animationLodValid&&lodPlayer.reducedEvaluations==reducedCount;
    lodPlayer.seek(.21f);lodPlayer.pose_for_distance(30);
    animationLodValid=animationLodValid&&lodPlayer.reducedEvaluations==reducedCount+1;
    lodPlayer.pose();animationLodValid=animationLodValid&&lodPlayer.poseEvaluations==fullCount+1;
    check(animationLodValid&&characters::animation_lod(12)==characters::AnimationLOD::Medium&&characters::animation_lod(25)==characters::AnimationLOD::Far,"animation LOD sampling and exact priority pose cache");
    check(characters::animation_sample_time(1.2f,1.2f,characters::AnimationLOD::Far)==1.2f,"LOD preserves terminal pose");
    Pose movingPose{};movingPose.speed=3;movingPose.phase=.25f;
    auto matchIdle=match_pose({},false,5,true),matchRun=match_pose(movingPose,false,5,true);
    unsigned matchKnee=unsigned(characters::Joint::KneeL);
    auto matchDelta=matchIdle.position(matchKnee)-matchRun.position(matchKnee);
    check(dot(matchDelta,matchDelta)>1e-6f&&matchRun.rootOffset.x==0&&matchRun.rootOffset.z==0,"match animation follows simulation stride without horizontal root motion");
    MatchMotionState matchBlendState;Pose blendMotion{};
    auto initialMatch=match_motion(matchBlendState,blendMotion,false,5,true,0,0,{1,0});
    blendMotion.speed=3;blendMotion.phase=.2f;
    auto transitionMatch=match_motion(matchBlendState,blendMotion,false,5,true,0,0,{1,0});
    check(matchBlendState.fade>.17f,"match locomotion begins persistent blend");
    blendMotion.clock=.2f;
    auto plantedMatch=match_motion(matchBlendState,blendMotion,false,5,true,.1f,0,{1,0});
    check(matchBlendState.fade==0&&characters::foot_clearance(plantedMatch,true)>=-.001f&&characters::foot_clearance(plantedMatch,false)>=-.001f,"match blend completes and sole clearance");
    blendMotion.clock=0;match_motion(matchBlendState,blendMotion,false,5,true,10,0,{1,0});
    check(matchBlendState.fade==0,"match animation resets on teleport or clock rewind");
    futebol::State actionState{};actionState.facing={1,0};futebol::mark_ball_motion(actionState,futebol::BallMotion::Pass,{.5,.2});
    auto actionPose=pose(actionState,0);
    check(actionPose.ballLeft&&match_ball_clip(actionPose)==&characters::strike_clip(true,false)&&match_ball_time(actionPose,*match_ball_clip(actionPose))==characters::pass_contact_time,"pass event selects left foot at contact");
    futebol::mark_ball_motion(actionState,futebol::BallMotion::PowerShot,{.5,-.2});actionPose=pose(actionState,0);
    check(!actionPose.ballLeft&&match_ball_clip(actionPose)==&characters::power_shot_clip(false),"power shot selects right foot");
    futebol::mark_ball_motion(actionState,futebol::BallMotion::Receive,{.5,.2});actionPose=pose(actionState,0);
    check(match_ball_clip(actionPose)==&characters::reception_clip(true),"receive event selects reception clip");
    futebol::State tackler{};tackler.facing={1,0};futebol::mark_tackle(tackler,{.6,.2});
    auto tacklePose=pose(tackler,0);
    check(futebol::tackling_motion(tackler)&&match_ball_clip(tacklePose)==&characters::tackle_clip(true,false)&&match_ball_time(tacklePose,*match_ball_clip(tacklePose))==characters::standing_tackle_contact_time,"standing tackle selects contact clip");
    tackler.velocity={5,0};futebol::mark_tackle(tackler,{.6,-.2});tacklePose=pose(tackler,0);
    check(match_ball_clip(tacklePose)==&characters::tackle_clip(false,true)&&match_ball_time(tacklePose,*match_ball_clip(tacklePose))==characters::sliding_tackle_contact_time,"fast tackle selects sliding contact clip");
    futebol::State keeperState{};keeperState.facing={1,0};
    futebol::mark_keeper_save(keeperState,{.4,0},.3);auto savePose=pose(keeperState,0);
    check(match_ball_clip(savePose)==&characters::lab_clip(26),"keeper low save event");
    futebol::mark_keeper_save(keeperState,{.4,0},1.1);savePose=pose(keeperState,0);
    check(match_ball_clip(savePose)==&characters::lab_clip(27),"keeper high save event");
    futebol::mark_keeper_save(keeperState,{.4,-.6},.5);savePose=pose(keeperState,0);
    check(match_ball_clip(savePose)==&characters::lab_clip(29),"keeper right dive event");
    futebol::State bodyState{};bodyState.facing={1,0};
    futebol::mark_body_contact(bodyState,{0,.5},1,true);
    check(match_ball_clip(pose(bodyState,0))==&characters::lab_clip(34),"body contact selects absorption");
    futebol::mark_body_contact(bodyState,{0,-.5},7,true);
    check(bodyState.ball_motion==futebol::BallMotion::Absorb,"body contact preserves active action");
    bodyState.ball_motion_ticks=0;futebol::mark_body_contact(bodyState,{0,-.5},7,true);
    check(match_ball_clip(pose(bodyState,0))==&characters::lab_clip(43),"strong contact selects right fall");
    bodyState.ball_motion_ticks=0;futebol::mark_body_contact(bodyState,{0,.5},.2,true);
    check(bodyState.ball_motion_ticks==0,"minor contact does not trigger reaction");
    Pose directional{};directional.speed=2;directional.lateralSpeed=2;
    check(&match_locomotion(directional,false)==&characters::strafe_clip(true),"match left strafe");
    directional.lateralSpeed=-2;
    check(&match_locomotion(directional,false)==&characters::strafe_clip(false),"match right strafe");
    directional.lateralSpeed=0;directional.forwardSpeed=-2;
    check(&match_locomotion(directional,false)==&characters::backward_clip(),"match backward locomotion");
    MatchMotionState distantMotion;auto distant=match_motion(distantMotion,directional,false,30,false,0,0,{1,0});
    check(characters::foot_clearance(distant,true)>=-.001f&&characters::foot_clearance(distant,false)>=-.001f,"distant locomotion preserves sole clearance");
    Pose impact{};impact.ballMotion=futebol::BallMotion::Fall;impact.ballElapsed=.3f;
    check(match_ball_time(impact,*match_ball_clip(impact))==.3f,"body reactions preserve authored elapsed seconds");
    MatchPoseCache matchCache;
    match_sample(characters::walk_clip(),.101f,characters::AnimationLOD::Far,&matchCache);
    match_sample(characters::walk_clip(),.11f,characters::AnimationLOD::Far,&matchCache);
    check(matchCache.evaluations==1,"match distant pose cache reuses quantized sample");
    match_sample(characters::walk_clip(),.21f,characters::AnimationLOD::Far,&matchCache);
    check(matchCache.evaluations==2,"match distant pose cache refreshes next interval");
    static CharacterMesh cartoonFull,cartoonMedium,cartoonFar;
    bool imported=characters::build_cartoon(cartoonFull)&&characters::build_cartoon(cartoonMedium,characters::CharacterLOD::Medium)&&characters::build_cartoon(cartoonFar,characters::CharacterLOD::Far);
    check(imported&&cartoonFull.count==30150&&cartoonFull.count>cartoonMedium.count&&cartoonMedium.count>cartoonFar.count,"Cartoon imported geometry and descending LOD");
    auto bindPalette=characters::skin_palette(characters::sample_clip(characters::rest_clip(),0));
    bool cuffsFit=true;
    for(auto mesh:{&cartoonFull,&cartoonMedium,&cartoonFar}){
        for(int side:{-1,1}){
            unsigned hip=unsigned(side>0?characters::Joint::HipL:characters::Joint::HipR);
            float thighTop=0,cuffBottom=2;
            for(unsigned i=0;i<mesh->count;++i){
                auto v=mesh->data[i];
                if(side*v.z<=0 || v.y<.65f || v.y>.93f || side*v.z>.30f)continue;
                unsigned pair=unsigned(v.u);
                if(pair/32!=hip || (pair%32!=hip && v.v!=0))continue;
                if(v.material==14 && v.y>thighTop)thighTop=v.y;
                if(v.material==16 && v.y<cuffBottom)cuffBottom=v.y;
            }
            cuffsFit=cuffsFit && thighTop-cuffBottom>.04f;
        }
    }
    check(cuffsFit,"Cartoon thighs overlap hip-bound cuffs on both sides at every LOD");
    bool skinValid=true;for(unsigned i=0;i<cartoonFull.count;++i){auto v=cartoonFull.data[i];unsigned pair=unsigned(v.u);if(pair/32>=characters::joint_count||pair%32>=characters::joint_count||v.v<0||v.v>1){skinValid=false;break;}V3 p{v.x,v.y,v.z};auto q=characters::skin_point(p,{pair/32,pair%32,v.v},bindPalette);skinValid=skinValid&&characters::leg_error(p,q)<1e-7f;}
    check(skinValid,"Cartoon weights address only project rig and rest skin is identity");
    bool allClips=true;for(unsigned clip=0;clip<characters::lab_clip_count;++clip){const auto& c=characters::lab_clip(clip);for(unsigned frame=0;frame<3;++frame){auto palette=characters::skin_palette(characters::sample_clip(c,c.duration*frame*.5f));for(unsigned i=0;i<cartoonFull.count;++i){auto v=cartoonFull.data[i];unsigned pair=unsigned(v.u);if(pair/32>=characters::joint_count||pair%32>=characters::joint_count){allClips=false;break;}auto q=characters::skin_point({v.x,v.y,v.z},{pair/32,pair%32,v.v},palette);allClips=allClips&&std::isfinite(q.x)&&std::isfinite(q.y)&&std::isfinite(q.z)&&dot(q,q)<100.f;}}}
    check(allClips,"Cartoon deforms with all 44 project clips at start middle end");
    cartoonModel=true;static CharacterMesh importedLab;build_character_lab(importedLab);check(!importedLab.overflow&&importedLab.count>cartoonFull.count,"Cartoon character lab with pedestal");
    static MatchActorMesh importedMatch;begin_match_skin();match_actor(importedMatch,0,0,true,true,{1,0},{},false);end_match_skin();check(!importedMatch.overflow&&matchSkinCount==1&&matchSkinBatches[0].key>=12&&matchSkinBatches[0].vertices!=nullptr,"Cartoon match GPU resident batch");cartoonModel=false;
    std::cout<<total-fail<<'/'<<total<<" passed\n";return fail?1:0;
}
