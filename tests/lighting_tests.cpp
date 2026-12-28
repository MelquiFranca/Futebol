#include "renderer/lighting.hpp"
#include <iostream>
int main(){using namespace futebol::render;futebol::physics::Ball b;ShadowCasters s;s.build(0,0,b,1,nullptr,nullptr);bool ok=true;for(int i=0;i<10;++i)ok=ok&&s.data[i*4+3]>0;ok=ok&&s.data[22*4+3]>0;auto a=floodlight(0),d=floodlight(3);ok=ok&&a.x==-d.x&&a.z==-d.z&&a.y==24.f;std::cout<<(ok?"PASS":"FAIL")<<" floodlights and shadow casters\n";return ok?0:1;}
