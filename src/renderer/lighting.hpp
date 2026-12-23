#pragma once
#include "renderer/playground.hpp"
namespace futebol::render {
inline V3 floodlight(int i,Field f={}){return {(i&1?1.f:-1.f)*(f.half_length-2.5f),9.2f,(i&2?1.f:-1.f)*(f.half_width+3.7f)};}
struct ShadowCasters {
 float data[44]{};
 void build(float x,float z,const physics::Ball& ball,double alpha,const gameplay::Duel* duel,const gameplay::Team* team){
  for(int i=0;i<11;++i)data[i*4+3]=0;
  auto put=[&](int i,float x,float z,float height,float radius){data[i*4]=x;data[i*4+1]=z;data[i*4+2]=height;data[i*4+3]=radius;};
  put(0,x,z,1.65f,.28f);
  if(team&&team->enabled){int n=1;for(int i=0;i<gameplay::Team::count;++i)if(i!=team->active){auto p=team->position(i,alpha);put(n++,float(p.x),float(p.z),1.65f,.28f);}}
  else if(duel&&duel->enabled){auto p=duel->position(alpha);put(1,float(p.x),float(p.z),1.65f,.28f);}
  else for(int i=0;i<9;++i){auto p=static_actor(i,20,12).position;put(i+1,float(p.x),float(p.z),1.65f,.28f);}
  auto p=ball.interpolated(alpha);put(10,float(p.x),float(p.z),float(p.y),.15f);
 }
};
}
