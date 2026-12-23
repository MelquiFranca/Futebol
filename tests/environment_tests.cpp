#include <cmath>
#include <iostream>
#include "renderer/environment/varzea.hpp"
using namespace futebol::render;
int main(){
 int n=0,f=0;auto check=[&](bool ok,const char* name){++n;if(!ok)++f;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';};
 static varzea::EnvironmentMesh m,b;
 auto stats=varzea::build(m);
 check(!m.overflow&&m.count%3==0&&m.count>30000&&m.count<varzea::EnvironmentMesh::capacity,"static environment budget");
 check(stats.houses==75&&stats.spectators>=100&&stats.lamps==4,"scene density");
 bool finite=true,clear=true;float highest=0;
 for(unsigned i=0;i<m.count;++i){auto v=m.data[i];finite=finite&&std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&v.r>=0&&v.r<=1&&v.g>=0&&v.g<=1&&v.b>=0&&v.b<=1;
 clear=clear&&!(std::abs(v.x)<20&&std::abs(v.z)<12&&v.y>.03f);if(v.y>highest)highest=v.y;}
 check(finite&&clear,"finite colors and clear playing area");check(highest>15,"layered hillside height");
 auto repeat=varzea::build(b);bool same=b.count==m.count&&repeat.houses==stats.houses;
 for(unsigned i=0;i<b.count&&same;++i){auto x=m.data[i],y=b.data[i];same=x.x==y.x&&x.y==y.y&&x.z==y.z&&x.r==y.r&&x.g==y.g&&x.b==y.b;}check(same,"deterministic geometry");
 auto low=varzea::build(b,{}, {false,false,false,123});check(low.houses==0&&low.spectators==0&&low.lamps==0&&b.count<m.count&&!b.overflow,"optional layers");
 static Mesh field;build_field(field);finish_field(field);check(!field.overflow&&field.count>5000,"turf and goals budget");
 auto vp=camera(1.6f,4,0,0,1);bool safe=true;for(float x:vp.m)safe=safe&&std::isfinite(x);check(safe,"venue camera finite");
 std::cout<<"Environment: "<<m.count<<" vertices, "<<m.count*sizeof(Vertex)<<" bytes\n"<<n-f<<'/'<<n<<" passed\n";return f?1:0;
}
