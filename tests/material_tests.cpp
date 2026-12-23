#include <cmath>
#include <iostream>
#include "renderer/environment/varzea.hpp"
using namespace futebol::render;
int main(){
 int n=0,f=0;auto check=[&](bool ok,const char* name){++n;if(!ok)++f;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';};
 static texture::Library a,b;
 auto p=a.data(),q=b.data();bool same=true,alpha=true,white=true;
 for(unsigned i=0;i<material_bytes;++i){same=same&&p[i]==q[i];if(i%4==3)alpha=alpha&&p[i]==255;if(i<material_size*material_size*4)white=white&&p[i]==255;}
 check(same&&a.data()==p,"deterministic cached texture library");
 check(alpha&&white,"opaque layers and white neutral material");
 bool variation=true;for(unsigned layer=1;layer<material_layers;++layer){unsigned lo=255,hi=0;
 for(unsigned i=0;i<material_size*material_size;++i){unsigned v=p[(layer*material_size*material_size+i)*4];if(v<lo)lo=v;if(v>hi)hi=v;}variation=variation&&hi>lo+5;}
 check(variation,"all non-neutral material maps vary");
 bool periodic=true;for(unsigned i=1;i<material_layers;++i){auto m=static_cast<Material>(i);auto x=texture::texel(m,5,9),y=texture::texel(m,133,137);periodic=periodic&&x.r==y.r&&x.g==y.g&&x.b==y.b;}
 check(periodic,"repeatable tiles");
 static Mesh field,actors;build_field(field,{},futebol::surface::Kind::Grass);finish_field(field);build_dynamic(actors,0,0);
 bool turf=false,line=false,actorPlain=true;
 for(unsigned i=0;i<field.count;++i){auto v=field.data[i];turf=turf||v.material==float(Material::Turf);line=line||(v.y>.01f&&v.material==float(Material::Plain));}
 for(unsigned i=0;i<actors.count;++i)actorPlain=actorPlain&&actors.data[i].material==float(Material::Plain);
 check(turf&&line&&actorPlain&&!field.overflow&&!actors.overflow,"turf textured, lines and gameplay actors unchanged");
 static varzea::EnvironmentMesh m;auto stats=varzea::build(m);bool valid=true;unsigned seen[material_layers]{};
 for(unsigned i=0;i<m.count;++i){auto v=m.data[i];valid=valid&&std::isfinite(v.u)&&std::isfinite(v.v)&&v.material>=0&&v.material<float(material_layers);
 if(v.material>=0&&v.material<float(material_layers))++seen[unsigned(v.material)];}
 check(valid&&!m.overflow&&stats.murals==1&&stats.landmarks==1,"venue valid UVs and material indices");
 check(seen[unsigned(Material::Plaster)]&&seen[unsigned(Material::Brick)]&&seen[unsigned(Material::Concrete)]&&seen[unsigned(Material::Roof)]&&seen[unsigned(Material::Asphalt)]&&seen[unsigned(Material::Paint)]&&seen[unsigned(Material::Rock)]&&seen[unsigned(Material::Metal)]&&seen[unsigned(Material::Glass)],"all venue surfaces assigned");
 static Mesh tile;tile.box({0,1,0},{1,1,1},{1,1,1},Material::Brick);bool uv=true;
 for(unsigned i=0;i<tile.count;i+=3){auto x=tile.data[i],y=tile.data[i+1],z=tile.data[i+2];uv=uv&&std::abs((y.u-x.u)*(z.v-x.v)-(z.u-x.u)*(y.v-x.v))>.0001f;}
 check(uv&&sizeof(Vertex)==36,"non-degenerate box UVs and GPU layout");
 std::cout<<"Texture base bytes: "<<material_bytes<<"; environment bytes: "<<m.count*sizeof(Vertex)<<'\n'<<n-f<<'/'<<n<<" passed\n";return f?1:0;
}
