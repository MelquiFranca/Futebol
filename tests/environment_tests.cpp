#include <cmath>
#include <iostream>
#include "renderer/environment/varzea.hpp"
using namespace futebol::render;
int main(){
 int n=0,f=0;auto check=[&](bool ok,const char* name){++n;if(!ok)++f;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';};
 static varzea::EnvironmentMesh m,b;
 auto stats=varzea::build(m);
 check(!m.overflow&&m.count%3==0&&m.count>30000&&m.count<varzea::EnvironmentMesh::capacity,"static environment budget");
 check(stats.houses==105&&stats.spectators>=100&&stats.lamps==4,"scene density");
 check(stats.rear==65&&stats.front==20&&stats.west==12&&stats.east==8,"houses on all four sides");
 check(stats.parking_spaces==6&&stats.cars==4&&stats.landmarks==1&&stats.murals==1,"parking, landmark and mural");
 bool finite=true,clear=true;float highest=0;
 for(unsigned i=0;i<m.count;++i){auto v=m.data[i];finite=finite&&std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&v.r>=0&&v.r<=1&&v.g>=0&&v.g<=1&&v.b>=0&&v.b<=1;
 clear=clear&&!(std::abs(v.x)<20&&std::abs(v.z)<12&&v.y>.03f);if(v.y>highest)highest=v.y;}
 check(finite&&clear,"finite colors and clear playing area");check(highest>32,"Corcovado summit and statue");
 auto repeat=varzea::build(b);bool same=b.count==m.count&&repeat.houses==stats.houses;
 for(unsigned i=0;i<b.count&&same;++i){auto x=m.data[i],y=b.data[i];same=x.x==y.x&&x.y==y.y&&x.z==y.z&&x.r==y.r&&x.g==y.g&&x.b==y.b&&x.u==y.u&&x.v==y.v&&x.material==y.material;}check(same,"deterministic geometry");
 auto low=varzea::build(b,{}, {false,false,false,123,false,false});check(low.houses==0&&low.spectators==0&&low.lamps==0&&low.murals==0&&low.landmarks==0&&low.parking_spaces==0&&b.count<m.count&&!b.overflow,"optional layers");
 static Mesh field;build_field(field);finish_field(field);check(!field.overflow&&field.count>5000,"turf and goals budget");
 auto vp=camera(1.6f,4,0,0,1);bool safe=true;for(float x:vp.m)safe=safe&&std::isfinite(x);check(safe,"venue camera finite");
 // Verify the complete pitch, statue and mural are in the presentation camera frustum.
 auto inside=[](Mat4 mat,V3 point){float x=mat.m[0]*point.x+mat.m[4]*point.y+mat.m[8]*point.z+mat.m[12],y=mat.m[1]*point.x+mat.m[5]*point.y+mat.m[9]*point.z+mat.m[13],w=mat.m[3]*point.x+mat.m[7]*point.y+mat.m[11]*point.z+mat.m[15];return w>0&&std::abs(x)<w&&std::abs(y)<w;};
 check(inside(vp,{0,32.6f,-70})&&inside(vp,{15.9f,17.4f,-22.5f})&&inside(vp,{-20,0,12})&&inside(vp,{20,0,12}),"venue composition includes landmark, mural and pitch");
 auto portrait=camera(.78f,4,0,0,1);check(inside(portrait,{0,32.6f,-70})&&inside(portrait,{15.9f,17.4f,-22.5f}),"mobile landmark framing");
 auto noParking=varzea::build(b,{}, {false,true,false,123,false,false});check(noParking.parking_spaces==0&&noParking.cars==0&&noParking.landmarks==0&&noParking.east==12&&!b.overflow,"optional parking and landmark");
 std::cout<<"Environment: "<<m.count<<" vertices, "<<m.count*sizeof(Vertex)<<" bytes\n"<<n-f<<'/'<<n<<" passed\n";return f?1:0;
}
