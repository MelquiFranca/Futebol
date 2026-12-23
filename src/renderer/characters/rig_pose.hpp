#pragma once
#include "renderer/characters/rest_rig.hpp"
namespace futebol::render::characters {
struct Quat {float x=0,y=0,z=0,w=1;};
inline float quat_dot(Quat a,Quat b){return a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;}
inline Quat normalized(Quat q){float n=root(quat_dot(q,q));if(n<.000001f)return {};return {q.x/n,q.y/n,q.z/n,q.w/n};}
inline Quat compose(Quat a,Quat b){return normalized({a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z});}
// Shortest-arc normalized linear interpolation, no platform trig dependency.
inline Quat nlerp(Quat a,Quat b,float t){a=normalized(a);b=normalized(b);t=clamp(t,0,1);if(quat_dot(a,b)<0)b={-b.x,-b.y,-b.z,-b.w};return normalized({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t,a.w+(b.w-a.w)*t});}
inline Mat4 joint_matrix(V3 p,Quat q){q=normalized(q);float x=q.x,y=q.y,z=q.z,w=q.w;return {{1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w),0,2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w),0,2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y),0,p.x,p.y,p.z,1}};}
inline V3 transform_point(const Mat4& m,V3 p){return {m.m[0]*p.x+m.m[4]*p.y+m.m[8]*p.z+m.m[12],m.m[1]*p.x+m.m[5]*p.y+m.m[9]*p.z+m.m[13],m.m[2]*p.x+m.m[6]*p.y+m.m[10]*p.z+m.m[14]};}
inline constexpr unsigned joint_count=unsigned(Joint::Count);
struct RigPose {
 Quat rotations[joint_count]{};
 V3 rootOffset{};
 Mat4 local[joint_count]{},global[joint_count]{};
 void evaluate(){for(unsigned i=0;i<joint_count;++i){auto a=rest_rig[i];V3 p=a.parent<0?a.position+rootOffset:a.position-rest_rig[a.parent].position;local[i]=joint_matrix(p,rotations[i]);global[i]=a.parent<0?local[i]:multiply(global[a.parent],local[i]);}}
 V3 position(unsigned i)const{return transform_point(global[i],{});}
};
inline RigPose diagnostic_pose(float blend){RigPose p; p.rotations[unsigned(Joint::ShoulderL)]=nlerp({}, {0,0,.70710678f,.70710678f},blend);p.rotations[unsigned(Joint::ElbowL)]=nlerp({}, {0,0,-.5f,.8660254f},blend);p.rotations[unsigned(Joint::HipR)]=nlerp({}, {0,0,.38268343f,.92387953f},blend);p.rotations[unsigned(Joint::KneeR)]=nlerp({}, {0,0,-.5f,.8660254f},blend);p.evaluate();return p;}
}
