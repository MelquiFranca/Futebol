#pragma once
#include "renderer/characters/rig_pose.hpp"
namespace futebol::render::characters {
// Geometric solution in a common coordinate frame. Pole is a point,
// not a direction. Reach is clamped to the annulus of the two segments.
struct TwoBoneIK {V3 middle{},end{};bool valid=false,reachable=false;};
inline TwoBoneIK solve_two_bone(V3 start,V3 target,V3 pole,float a,float b){
 if(!(a>1e-5f&&b>1e-5f))return {start,start,false,false};
 V3 delta=target-start;float distance=root(dot(delta,delta));
 V3 axis=distance>1e-5f?delta*(1/distance):V3{0,-1,0};
 float low=a>b?a-b:b-a,high=a+b;
 float reach=clamp(distance,low,high);
 V3 bend=pole-start; bend=bend-axis*dot(bend,axis);
 if(dot(bend,bend)<1e-10f){V3 fallback=axis.x*axis.x<.8f?V3{1,0,0}:V3{0,0,1};bend=fallback-axis*dot(fallback,axis);}
 bend=unit(bend);
 float along=reach>1e-5f?(a*a-b*b+reach*reach)/(2*reach):0;
 along=clamp(along,-a,a);
 float rise=root(clamp(a*a-along*along,0,a*a));
 return {start+axis*along+bend*rise,start+axis*reach,true,distance>=low-1e-5f&&distance<=high+1e-5f};
}
}
