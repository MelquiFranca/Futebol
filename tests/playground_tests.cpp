#include <cmath>
#include <iostream>
// Reproduce legacy Windows SDK macros on every CI platform.
#ifndef near
#define near
#endif
#ifndef far
#define far
#endif
#include "renderer/playground.hpp"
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
    std::cout<<total-fail<<'/'<<total<<" passed\n";return fail?1:0;
}
