#pragma once
#include "renderer/playground.hpp"
namespace futebol::render {
struct ParticleVertex {float x,y,z,u,v,r,g,b,a;};
struct ParticleMesh {
 ParticleVertex data[surface::Particles::capacity*6];unsigned count=0;
 void build(const surface::Particles& pool,surface::Kind kind,const Mat4& vp,double alpha){
    count=0;
    V3 right=unit({vp.m[0],vp.m[4],vp.m[8]}),up=unit({vp.m[1],vp.m[5],vp.m[9]});
    unsigned order[surface::Particles::capacity],n=0;float depth[surface::Particles::capacity];
    for(unsigned i=0;i<pool.capacity;++i){auto& v=pool.pool[i];if(v.age>=v.life)continue;
      depth[i]=vp.m[3]*float(v.pos.x)+vp.m[7]*float(v.pos.y)+vp.m[11]*float(v.pos.z)+vp.m[15];
      unsigned k=n++;while(k&&depth[order[k-1]]<depth[i]){order[k]=order[k-1];--k;}order[k]=i;
    }
    for(unsigned k=0;k<n;++k){auto& v=pool.pool[order[k]];auto pos=v.prev+(v.pos-v.prev)*alpha;
      auto p=v.material;float t=v.age/v.life,s=v.size*(1+t*.65f),opacity=(1-t)*.20f*clamp(t*8,0,1);
      V3 center{float(pos.x),float(pos.y),float(pos.z)};
      V3 horizontal=right*s,vertical=up*s;if(v.fragment){float tilt=v.angle-3.1415926f;horizontal=right*(s*.42f)+up*(s*.18f*tilt);vertical=up*(s*1.25f)-right*(s*.32f*tilt);opacity=(1-t)*.78f*clamp(t*25,0,1);}
      V3 corners[]={center-horizontal-vertical,center+horizontal-vertical,center+horizontal+vertical,center-horizontal+vertical};
      constexpr int indices[]={0,1,2,0,2,3};constexpr float u[]={0,1,1,0},vv[]={0,0,1,1};
      for(int i:indices){auto a=corners[i];data[count++]={a.x,a.y,a.z,u[i],vv[i],p.red,p.green,p.blue,opacity};}
    }
 }
};
}
