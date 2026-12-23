#pragma once
#include "renderer/playground.hpp"
// Field 01: fictional Brazilian hillside community. Static batched geometry only.
namespace futebol::render::varzea {
using EnvironmentMesh=MeshBuffer<120000>;
struct Config {bool crowd=true, hill=true, lights=true;unsigned seed=0x31a52u;};
struct Stats {unsigned houses=0,spectators=0,lamps=0;};
struct Random {
 unsigned state;
 unsigned next(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
 float value(){return float(next()&65535u)/65535;}
 float range(float a,float b){return a+(b-a)*value();}
 int pick(int n){return int(next()%unsigned(n));}
};
inline constexpr RGB sky{.037f,.075f,.135f};
inline RGB scale(RGB c,float k){return {c.r*k,c.g*k,c.b*k};}
inline void beam(EnvironmentMesh& m,V3 a,V3 b,float width,RGB color){
    V3 d=b-a;float length=root(dot(d,d));if(length<.001f)return;
    V3 n=unit(d),r=unit(cross(n,{0,1,0}));if(dot(r,r)<.1f||n.y>.99f||n.y<-.99f)r={1,0,0};
    V3 u=unit(cross(n,r));r=r*width;u=u*width;
    V3 p=a+r+u,q=a-r+u,s=a-r-u,t=a+r-u;
    V3 P=b+r+u,Q=b-r+u,S=b-r-u,T=b+r-u;
    m.quad(p,P,Q,q,color);m.quad(q,Q,S,s,color);m.quad(s,S,T,t,color);m.quad(t,T,P,p,color);
}
inline void house(EnvironmentMesh& m,Random& r,float x,float y,float z,float width,float depth,int floors,bool detail){
    constexpr RGB colors[]={{.53f,.34f,.26f},{.37f,.43f,.39f},{.18f,.48f,.46f},{.45f,.28f,.25f},{.48f,.47f,.42f},{.30f,.37f,.48f},{.57f,.39f,.25f},{.44f,.43f,.36f}};
    RGB wall=scale(colors[r.pick(8)],r.range(.78f,1.07f)),concrete{.29f,.30f,.30f},dark{.055f,.085f,.10f},roof{.29f,.21f,.18f};
    float h=floors*2.45f,front=z+depth*.5f;
    m.box({x,y+h*.5f,z},{width*.5f,h*.5f,depth*.5f},wall);
    for(int floor=0;floor<floors;++floor){
        float base=y+floor*2.45f;
        m.box({x,base+2.39f,z},{width*.5f+.12f,.065f,depth*.5f+.12f},concrete);
        int windows=width>4?3:2;
        for(int i=0;i<windows;++i){float wx=x-width*.5f+width*(i+.5f)/windows;
            float wy=base+1.42f,ww=width/windows*.27f;
            m.box({wx,wy,front+.022f},{ww+.07f,.45f,.032f},dark);
            bool lit=r.value()<.60f;
            RGB pane=lit?RGB{.92f,.64f,.28f}:RGB{.09f,.14f,.19f};
            m.quad({wx-ww,wy-.36f,front+.06f},{wx+ww,wy-.36f,front+.06f},{wx+ww,wy+.36f,front+.06f},{wx-ww,wy+.36f,front+.06f},pane);
            m.box({wx,wy,front+.073f},{.025f,.36f,.012f},dark);
            if(detail)m.box({wx,wy-.39f,front+.10f},{ww+.1f,.045f,.12f},concrete);
        }
        if(floor==0){m.box({x-width*.31f,base+.88f,front+.035f},{.30f,.88f,.037f},RGB{.16f,.20f,.20f});}
    }
    m.box({x,y+h+.09f,z},{width*.5f+.18f,.10f,depth*.5f+.18f},r.pick(2)?concrete:roof);
    if(r.pick(3)==0){
        m.box({x+width*.20f,y+h+.47f,z-.35f},{.45f,.36f,.44f},RGB{.12f,.22f,.29f});
        m.box({x+width*.20f,y+h+.85f,z-.35f},{.47f,.035f,.46f},dark);
    }
    if(detail&&r.pick(2)==0){
        float ax=x-width*.30f,ay=y+h+.18f;
        beam(m,{ax,ay,z},{ax,ay+1.05f,z},.025f,dark);
        beam(m,{ax-.38f,ay+.82f,z},{ax+.38f,ay+.82f,z},.02f,concrete);
    }
    if(detail&&floors>1&&r.pick(3)==0){
        m.box({x,y+2.45f,front+.40f},{width*.42f,.10f,.40f},concrete);
        m.box({x,y+2.95f,front+.78f},{width*.42f,.05f,.04f},dark);
        for(int k=0;k<5;++k)m.box({x+width*.8f*(k/4.f-.5f),y+2.70f,front+.78f},{.025f,.26f,.025f},dark);
    }
}
inline void spectator(EnvironmentMesh& m,Random& r,float x,float z,bool side,bool positive){
    constexpr RGB shirts[]={{.18f,.31f,.45f},{.52f,.48f,.30f},{.23f,.39f,.28f},{.57f,.24f,.19f},{.41f,.43f,.45f},{.32f,.25f,.39f},{.52f,.55f,.49f}};
    RGB shirt=shirts[r.pick(7)],skin=scale({.64f,.43f,.28f},r.range(.62f,1.1f)),pants{.14f,.18f,.23f};
    float h=r.range(.88f,1.15f),dx=side?.12f:.18f,dz=side?.18f:.12f;
    // Compact silhouettes; two legs, torso, head and arms. No actor collision.
    for(int i=-1;i<=1;i+=2)m.box({x+(side?0:i*.09f),.27f*h,z+(side?i*.09f:0)},{.075f,.27f*h,.075f},pants);
    m.box({x,.83f*h,z},{dx,.29f*h,dz},shirt);
    for(int i=-1;i<=1;i+=2)m.box({x+(side?0:i*.23f),.78f*h,z+(side?i*.23f:0)},{.055f,.23f*h,.055f},scale(shirt,.85f));
    float head=1.28f*h;
    m.box({x,head,z},{.105f,.13f*h,.105f},skin);
    m.box({x,head+.12f*h,z},{.109f,.045f,.109f},RGB{.08f,.09f,.10f});
    (void)positive;
}
inline void flag(EnvironmentMesh& m,float x,float y,float z){
    m.quad({x-1.4f,y-.85f,z},{x+1.4f,y-.85f,z},{x+1.4f,y+.85f,z},{x-1.4f,y+.85f,z},{.12f,.43f,.23f});
    m.quad({x-1.15f,y,z+.01f},{x,y-.65f,z+.01f},{x+1.15f,y,z+.01f},{x,y+.65f,z+.01f},{.86f,.72f,.23f});
    float a=1,b=0;for(int i=0;i<16;++i){float na=a*.92387953f-b*.38268343f,nb=a*.38268343f+b*.92387953f;m.tri({x,y,z+.02f},{x+a*.40f,y+b*.40f,z+.02f},{x+na*.40f,y+nb*.40f,z+.02f},{.12f,.22f,.45f});a=na;b=nb;}
}
inline Stats build(EnvironmentMesh& m,Field f={},Config config={}){
    m.clear();Random r{config.seed?config.seed:1};Stats stats;
    float l=f.half_length,w=f.half_width;
    RGB concrete{.23f,.26f,.27f},wall{.15f,.33f,.34f},steel{.27f,.31f,.31f},path{.23f,.23f,.21f};
    // Walkways, low retaining walls and simple perimeter steel rails. Near side stays low for cameras.
    for(int sign=-1;sign<=1;sign+=2){
        float z=sign*(w+2.3f),x=sign*(l+2.65f);
        m.ground(-l-4,z-1.0f,l+4,z+1.0f,.006f,path);
        m.ground(x-.8f,-w-4,x+.8f,w+4,.006f,path);
        m.box({0,.30f,sign*(w+1.28f)},{l+.85f,.30f,.12f},wall);
        m.box({0,.64f,sign*(w+1.28f)},{l+.85f,.045f,.15f},concrete);
        for(int i=0;i<=20;++i){float px=-l+i*2*l/20;m.box({px,.91f,sign*(w+1.28f)},{.035f,.29f,.035f},steel);}
        m.box({0,1.18f,sign*(w+1.28f)},{l,.025f,.025f},steel);
        for(int i=0;i<2;++i){float sz=i?1.f:-1.f;
            m.box({sign*(l+1.9f),.35f,sz*(w+3.2f)*.5f},{.11f,.35f,(w+3.2f)*.5f-1.8f},wall);
        }
        for(int i=0;i<=12;++i){float pz=-w+i*2*w/12;if(pz>-f.half_width*.25f-1&&pz<f.half_width*.25f+1)continue;m.box({sign*(l+2.1f),.80f,pz},{.035f,.8f,.035f},steel);}
        if(config.crowd){
            for(int i=0;i<44;++i){float px=-l+.5f+i*(2*l-1)/43;spectator(m,r,px,sign*(w+2.05f+r.range(0,.65f)),false,sign>0);++stats.spectators;}
            for(int i=0;i<25;++i){float pz=-w+.4f+i*(2*w-.8f)/24;if(pz>-3.5f&&pz<3.5f)continue;spectator(m,r,sign*(l+2.7f+r.range(0,.55f)),pz,true,sign>0);++stats.spectators;}
        }
    }
    // Four floodlight poles outside the field; light pools are baked into turf, not runtime point lights.
    if(config.lights)for(int i=0;i<4;++i){
        float x=(i&1?1.f:-1.f)*(l-2.5f),z=(i&2?1.f:-1.f)*(w+3.7f);
        m.box({x,4.8f,z},{.10f,4.8f,.10f},steel);
        m.box({x,9.2f,z},{.95f,.38f,.16f},RGB{.13f,.16f,.17f});
        for(int j=0;j<3;++j){float px=x+(j-1)*.57f;float face=z+(z<0?.19f:-.19f);
            m.quad({px-.25f,8.99f,face},{px+.25f,8.99f,face},{px+.25f,9.43f,face},{px-.25f,9.43f,face},{1,.92f,.68f});}
        ++stats.lamps;
    }
    // Rear terraces: irregular horizontal silhouette and layered housing.
    // No tall foreground volumes: the regular gameplay camera looks from +Z.
    if(config.hill){
        for(int row=0;row<5;++row){
            float z=-w-7-row*5.8f,y=row*2.55f;
            for(int j=0;j<13;++j){float x=(j-6)*5.3f;
                float height=y+r.range(.25f,1.0f);
                RGB terrain=scale({.13f,.22f,.18f},r.range(.68f,1.02f));
                m.box({x,height*.5f-.4f,z},{2.72f,height*.5f+.4f,3.15f},terrain);
                float width=r.range(3.8f,5.05f),depth=r.range(3.6f,5.3f);
                house(m,r,x+r.range(-.38f,.38f),height,z+r.range(-.30f,.30f),width,depth,1+r.pick(row<3?3:2),row<3);
                ++stats.houses;
            }
        }
        // Additional side streets and roof silhouettes extend the urban composition.
        for(int side=-1;side<=1;side+=2)for(int j=0;j<5;++j){
            float x=side*(l+7+j*2.2f),z=-w+1-j*5.2f,y=j*.85f;
            m.box({x,y*.5f-.3f,z},{3.1f,y*.5f+.3f,2.7f},RGB{.16f,.23f,.20f});
            house(m,r,x,y,z,r.range(4,5.5f),4.7f,1+r.pick(3),true);++stats.houses;
        }
        // Painted flag on the field-facing retaining wall, plus utility poles and sagging cable segments.
        m.box({0,1.65f,-w-4.25f},{1.65f,1.05f,.10f},RGB{.31f,.33f,.30f});
        flag(m,0,1.65f,-w-4.13f);
        for(int j=0;j<7;++j){float x=-l+2*l*j/6,z=-w-4.65f;
            m.box({x,2.8f,z},{.075f,2.8f,.075f},RGB{.20f,.21f,.22f});
            if(j<6){float next=x+2*l/6;beam(m,{x,5.5f,z},{(x+next)*.5f,4.92f,z},.025f,{.08f,.11f,.13f});beam(m,{(x+next)*.5f,4.92f,z},{next,5.5f,z},.025f,{.08f,.11f,.13f});}
        }
        // Far wooded ridge. Faceted strips instead of a textured skybox.
        for(int j=0;j<18;++j){float x=(j-8.5f)*5.5f,z=-w-39-r.range(0,6),h=r.range(12,20);
            RGB shade=scale({.08f,.15f,.17f},r.range(.78f,1.15f));
            m.tri({x-5.6f,0,z},{x+5.6f,0,z},{x,h,z-3},shade);m.tri({x-5.6f,0,z},{x,h,z-3},{x-4,h*.65f,z-7},scale(shade,.85f));
        }
    }
    return stats;
}
}
