#pragma once
// Tileable, deterministic color modulation maps. Shared by WebGL 2 and OpenGL 3.3.
// No external files, standard library, runtime allocation or platform RNG.
namespace futebol::render {
enum class Material : unsigned { Plain, Turf, Plaster, Brick, Concrete, Roof, Asphalt, Paint, Rock, Metal, Glass, Dirt, Sand, Hard, Count };
inline constexpr unsigned material_size=128, material_layers=static_cast<unsigned>(Material::Count);
inline constexpr unsigned material_bytes=material_size*material_size*material_layers*4;
inline float material_repeat(Material m){
    switch(m){
    case Material::Turf:return .48f;
    case Material::Dirt:return .65f;
    case Material::Brick:return 1.25f; // four courses per tile, about .20 m/course
    case Material::Roof:return .65f;
    case Material::Metal:return .9f;
    case Material::Asphalt:return .45f;
    case Material::Paint:return .75f;
    default:return .55f;
    }
}
namespace texture {
inline unsigned hash(unsigned x,unsigned y,unsigned seed){
    unsigned h=x*374761393u+y*668265263u+seed*2246822519u;
    h=(h^(h>>13))*1274126177u;return h^(h>>16);
}
inline float value(unsigned x,unsigned y,unsigned seed){return float(hash(x,y,seed)&65535u)/65535.f;}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
inline float smooth(float t){return t*t*(3-2*t);}
inline float noise(unsigned x,unsigned y,unsigned cells,unsigned seed){
    const unsigned step=material_size/cells;
    unsigned ix=x/step,iy=y/step,nx=(ix+1)%cells,ny=(iy+1)%cells;
    float u=smooth(float(x%step)/step),v=smooth(float(y%step)/step);
    return mix(mix(value(ix,iy,seed),value(nx,iy,seed),u),
               mix(value(ix,ny,seed),value(nx,ny,seed),u),v);
}
inline float bound(float a,float lo,float hi){return a<lo?lo:a>hi?hi:a;}
inline unsigned char byte(float a){return static_cast<unsigned char>(bound(a,0,1)*255.f+.5f);}
struct Pixel {unsigned char r,g,b,a;};
inline Pixel texel(Material m,unsigned x,unsigned y){
    x%=material_size;y%=material_size;
    if(m==Material::Plain)return {255,255,255,255};
    unsigned seed=static_cast<unsigned>(m)*37u+23u;
    float coarse=noise(x,y,4,seed),medium=noise(x,y,16,seed+1),fine=value(x,y,seed+2);
    float t=1,red=1,green=1,blue=1;
    switch(m){
    case Material::Turf:{
        // Small blades, patches of earth and broad wear; the field's existing baked
        // vertex tint supplies the large-scale lighting gradient.
        float grain=value(x,y/2,seed+3);
        float dry=bound((coarse-.58f)*2.6f,0,.75f);
        t=.71f+.17f*medium+.12f*grain;
        red=1;green=1-.26f*dry;blue=.92f+.08f*dry;
        break;
    }
    case Material::Dirt:{t=.74f+.16f*coarse+.08f*medium+.04f*fine;red=1;green=.92f+.08f*medium;blue=.84f+.10f*medium;break;}
    case Material::Sand:{t=.80f+.12f*medium+.08f*fine;red=1;green=.96f;blue=.88f;break;}
    case Material::Hard:{t=.76f+.16f*coarse+.08f*fine;break;}
    case Material::Plaster:{
        float streak=noise(x,(y/4)*4,8,seed+4);
        float worn=bound((coarse-.64f)*3,0,.65f);
        t=.81f+.12f*medium+.06f*fine-.20f*worn-.07f*streak;
        red=1;green=.98f;blue=.94f+.06f*medium;
        break;
    }
    case Material::Brick:{
        // Four staggered courses, two bricks per row, soft mortar edges.
        unsigned row=y/32,xx=(x+((row&1u)?32u:0u))%128u;
        unsigned bx=xx%64,by=y%32;
        unsigned edge=bx<64-bx?bx:64-bx,ey=by<32-by?by:32-by;
        if(ey<2||edge<2){t=.92f;red=.96f;green=1;blue=1;}
        else{t=.66f+.19f*value(xx/64,row,seed+5)+.09f*medium+.06f*fine;
            if(ey==2||edge==2)t*=.87f;red=1;green=.91f;blue=.82f;}
        break;
    }
    case Material::Concrete:{
        float pores=fine<.09f?.18f:0.f;
        t=.76f+.14f*coarse+.09f*medium-.08f*pores;
        break;
    }
    case Material::Roof:{
        // Repeated overlapping roof tiles / corrugated metal ribs.
        unsigned band=x%16,course=y%32;
        float ridge=float(band<8?band:16-band)/8;
        t=.62f+.25f*ridge+.08f*medium+.04f*fine;
        if(course<2)t*=.70f;
        red=1;green=.93f;blue=.86f;break;
    }
    case Material::Asphalt:{
        t=.68f+.14f*coarse+.18f*fine;
        if(fine>.96f)t=1;
        break;
    }
    case Material::Paint:{
        // Gentle pigment loss and wall grain; no change to mural silhouette.
        t=.85f+.10f*medium+.05f*fine;
        if(coarse>.80f&&fine>.88f){t*=.72f;red=1;green=.96f;blue=.90f;}
        break;
    }
    case Material::Rock:{
        t=.63f+.20f*coarse+.14f*medium+.03f*fine;
        break;
    }
    case Material::Metal:{
        t=.76f+.13f*medium+.08f*value(x/2,y,seed+6);
        break;
    }
    case Material::Glass:{
        t=.85f+.10f*coarse+.05f*medium;
        red=.94f;green=.98f;blue=1;break;
    }
    default:break;
    }
    return {byte(t*red),byte(t*green),byte(t*blue),255};
}
struct Library {
    unsigned char pixels[material_bytes];
    bool ready=false;
    const unsigned char* data(){
        if(!ready){
            for(unsigned layer=0;layer<material_layers;++layer)
              for(unsigned y=0;y<material_size;++y)
                for(unsigned x=0;x<material_size;++x){
                    auto p=texel(static_cast<Material>(layer),x,y);
                    unsigned i=((layer*material_size+y)*material_size+x)*4;
                    pixels[i]=p.r;pixels[i+1]=p.g;pixels[i+2]=p.b;pixels[i+3]=p.a;
                }
            ready=true;
        }
        return pixels;
    }
};
}
}
