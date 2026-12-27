#pragma once
#include "renderer/characters/roster.hpp"
#include "renderer/characters/foot_ik.hpp"

namespace futebol::render::characters {
inline V3 closest_edge(V3 p,V3 a,V3 b){
 const auto ab=b-a;
 const float length=dot(ab,ab);
 return length>1e-10f?a+ab*clamp(dot(p-a,ab)/length,0,1):a;
}
inline V3 closest_triangle(V3 p,V3 a,V3 b,V3 c){
 const auto n=cross(b-a,c-a);
 const float n2=dot(n,n);
 if(n2>1e-13f){
  const auto q=p-n*(dot(p-a,n)/n2);
  if(dot(cross(b-a,q-a),n)>=0&&dot(cross(c-b,q-b),n)>=0&&
     dot(cross(a-c,q-c),n)>=0)return q;
 }
 auto q=closest_edge(p,a,b);
 const V3 edges[]={closest_edge(p,b,c),closest_edge(p,c,a)};
 for(auto candidate:edges)
  if(leg_error(candidate,p)<leg_error(q,p))q=candidate;
 return q;
}
struct BootContactMesh {
 V3 points[2048];
 float low=0,activeLow=1;
 BootContactMesh(const Equipment& gear,const RigPose& pose,bool left){
  const auto palette=skin_palette(pose);
  for(unsigned i=0;i<gear.bandStart-gear.start;++i){
   const auto vertex=gear.bootPoints[i];
   points[i]=skin_point(vertex.p,vertex.w,palette);
   if(points[i].y<low)low=points[i].y;
   if((vertex.p.z>0)==left&&points[i].y<activeLow)activeLow=points[i].y;
  }
 }
 V3 closest(const Equipment& gear,V3 center,bool left,V3 offset={})const{
  V3 nearest{100,100,100};
  for(unsigned end=gear.kit.size;end>=3;end-=3){
   if(gear.kit.panels[end/3-1]<Upper)break;
   const unsigned a=gear.kit.indices[end-3],b=gear.kit.indices[end-2],c=gear.kit.indices[end-1];
   if(a<gear.start||a>=gear.bandStart||b<gear.start||b>=gear.bandStart||c<gear.start||c>=gear.bandStart)continue;
   if((gear.bootPoints[a-gear.start].p.z>0)!=left)continue;
   const auto candidate=closest_triangle(center-offset,points[a-gear.start],points[b-gear.start],points[c-gear.start])+offset;
   if(leg_error(candidate,center)<leg_error(nearest,center))nearest=candidate;
  }
  return nearest;
 }
};
// Keep the planted leg and pelvis fixed. Solve the kicking ankle first,
// then use a small skinning offset on ankle and toes for the remaining margin.
inline void fit_turn_contact(RigPose& pose,const Equipment& gear,Pose motion,float x,float z,Vec2 facing){
 const auto& cut=motion.turnTouch;
 if(!motion.carrying||!cut.remaining||motion.ballMotion!=BallMotion::None||
    !motion.hasBallTarget||gear.start==gear.bandStart)return;
 const auto local=[&](Vec2 p){return V3{float(dot(p,facing)),0,float(-p.x*facing.z+p.z*facing.x)};};
 auto center=local({motion.ballWorld.x-x,motion.ballWorld.z-z});
 center.y=motion.ballWorld.y;
 constexpr float radius=float(pitch::ballRadius)+.0015f;
 const bool contact=cut.applied&&cut.remaining==TurningTouch::impact;
 const auto leg=leg_chain(cut.left);
 const V3 outward=cut.around?V3{0,1,0}:local(cut.direction)*(-1);
 for(unsigned pass=0;pass<2;++pass){
  BootContactMesh boot(gear,pose,cut.left);
  auto ball=center;ball.y+=boot.low;
  const auto nearest=boot.closest(gear,ball,cut.left);
  const float distance=root(leg_error(nearest,ball));
  if(distance>=radius&&(!contact||distance-radius<.002f))break;
  auto direction=distance>.006f?(nearest-ball)*(1/distance):outward;
  if(dot(direction,outward)<.10f&&distance<radius)direction=outward;
  const auto correction=direction*clamp(radius-distance,-.08f,.09f);
  if(!solve_foot(pose,cut.left,pose.position(leg.ankle)+correction,1,true,true))break;
 }
 BootContactMesh boot(gear,pose,cut.left);
 if(boot.low<0){
  pose.rootOffset.y-=boot.low;
  pose.evaluate();
  boot=BootContactMesh(gear,pose,cut.left);
 }
 auto ball=center;
 V3 correction{};
 for(unsigned pass=0;pass<7;++pass){
  const V3 nearest=boot.closest(gear,ball,cut.left,correction);
  const float distance=root(leg_error(nearest,ball));
  if(distance>=radius&&(!contact||pass>0||distance-radius<.002f))break;
  const auto direction=distance>.006f?(nearest-ball)*(1/distance):outward;
  correction=correction+direction*clamp(radius-distance,-.055f,.12f);
  correction.y=clamp(correction.y,boot.low-boot.activeLow,.20f);
 }
 // If the contact normal changed sides inside the boot, use the shortest
 // verified escape along the preferred side or upward. This also covers
 // toe and panel edges between vertices.
 if(leg_error(boot.closest(gear,ball,cut.left,correction),ball)<radius*radius){
  V3 best{0,ball.y+radius-boot.activeLow+.003f,0};
  const V3 axes[]={outward,{0,1,0},unit(outward+V3{0,.65f,0})};
  for(const auto axis:axes){
   float lo=0,hi=.48f;
   if(leg_error(boot.closest(gear,ball,cut.left,axis*hi),ball)<radius*radius)continue;
   for(int step=0;step<12;++step){
    const float mid=(lo+hi)*.5f;
    if(leg_error(boot.closest(gear,ball,cut.left,axis*mid),ball)<radius*radius)lo=mid;
    else hi=mid;
   }
   if(hi*hi<dot(best,best))best=axis*hi;
  }
  correction=best;
 }
 const unsigned joints[]={leg.ankle,leg.toe};
 for(unsigned joint:joints){
  auto& m=pose.global[joint].m;
  m[12]+=correction.x;m[13]+=correction.y;m[14]+=correction.z;
 }
}
}
