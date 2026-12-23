#pragma once
#include "gameplay/football/team.hpp"
// Shared, freestanding scene geometry and camera. Y up, X length, Z width; metres.
namespace futebol::render {
struct V3 { float x,y,z; };
struct RGB { float r,g,b; };
struct Vertex { float x,y,z,r,g,b; };
static_assert(sizeof(Vertex)==6*sizeof(float));
struct Mat4 { float m[16]; }; // column-major, OpenGL clip space
inline V3 operator+(V3 a,V3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V3 operator-(V3 a,V3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V3 operator*(V3 a,float b){return {a.x*b,a.y*b,a.z*b};}
inline float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float root(float n){if(n<=0)return 0;float x=n>1?n:1;for(int i=0;i<16;++i)x=(x+n/x)*.5f;return x;}
inline V3 unit(V3 v){float n=root(dot(v,v));return n>0?v*(1/n):V3{0,1,0};}
inline float clamp(float x,float a,float b){return x<a?a:x>b?b:x;}
inline Mat4 multiply(const Mat4& a,const Mat4& b){Mat4 c{};for(int j=0;j<4;++j)for(int i=0;i<4;++i)for(int k=0;k<4;++k)c.m[j*4+i]+=a.m[k*4+i]*b.m[j*4+k];return c;}
inline Mat4 camera(float aspect,int mode,float x,float z,float zoom){
    aspect=clamp(aspect,.5f,4.f); zoom=clamp(zoom,.65f,1.5f);
    V3 target{0,0,0}, offset{0,34,39};
    if(mode==1){target={x*.65f,0,z*.65f};offset={-9,19,23};}
    if(mode==2)offset={0,51,.01f};
    // Keep the whole field framed even in a tall viewport.
    float fit=aspect<1.6f?1.6f/aspect:1.f;
    V3 eye=target+offset*(fit/zoom), f=unit(target-eye), r=unit(cross(f,{0,1,0})), u=cross(r,f);
    Mat4 view{{r.x,u.x,-f.x,0,r.y,u.y,-f.y,0,r.z,u.z,-f.z,0,-dot(r,eye),-dot(u,eye),dot(f,eye),1}};
    // Avoid legacy near/far macros from Windows SDK / OpenGL headers.
    constexpr float nearClip=.1f, farClip=350.f, focalScale=2.41421356f;
    Mat4 proj{{focalScale/aspect,0,0,0,0,focalScale,0,0,0,0,-(farClip+nearClip)/(farClip-nearClip),-1,0,0,-2*farClip*nearClip/(farClip-nearClip),0}};
    return multiply(proj,view);
}
struct Field { float half_length=20,half_width=12; };
struct Mesh {
    static constexpr unsigned capacity=16000;
    Vertex data[capacity];
    unsigned count=0; bool overflow=false;
    void clear(){count=0;overflow=false;}
    void tri(V3 a,V3 b,V3 c,RGB color,bool lit=false){
        if(count+3>capacity){overflow=true;return;}
        float shade=1;
        if(lit){V3 n=unit(cross(b-a,c-a));shade=.53f+.47f*clamp(dot(n,{-.35f,.85f,.39f}),0,1);}
        for(int i=0;i<3;++i){V3 p=i==0?a:i==1?b:c;data[count++]={p.x,p.y,p.z,color.r*shade,color.g*shade,color.b*shade};}
    }
    void quad(V3 a,V3 b,V3 c,V3 d,RGB color,bool lit=false){tri(a,b,c,color,lit);tri(a,c,d,color,lit);}
    void ground(float x0,float z0,float x1,float z1,float y,RGB c){quad({x0,y,z0},{x0,y,z1},{x1,y,z1},{x1,y,z0},c);}
    void box(V3 p,V3 h,RGB c){
        V3 a{p.x-h.x,p.y-h.y,p.z-h.z}, b{p.x+h.x,p.y-h.y,p.z-h.z}, d{p.x-h.x,p.y-h.y,p.z+h.z}, e{p.x-h.x,p.y+h.y,p.z-h.z};
        V3 g{p.x+h.x,p.y+h.y,p.z+h.z}, f{p.x+h.x,p.y+h.y,p.z-h.z}, j{p.x+h.x,p.y-h.y,p.z+h.z}, k{p.x-h.x,p.y+h.y,p.z+h.z};
        quad(a,e,f,b,c,true);quad(d,j,g,k,c,true);quad(a,d,k,e,c,true);quad(b,f,g,j,c,true);quad(e,k,g,f,c,true);quad(a,b,j,d,c,true);
    }
    void ring(float x,float z,float radius,float width,float y,RGB c){
        float a=1,b=0;constexpr float co=.98078528f,si=.19509032f;
        for(int i=0;i<32;++i){float na=a*co-b*si,nb=a*si+b*co;float inner=radius-width;
            quad({x+a*inner,y,z+b*inner},{x+a*radius,y,z+b*radius},{x+na*radius,y,z+nb*radius},{x+na*inner,y,z+nb*inner},c);a=na;b=nb;}
    }
    void sphere(V3 p,float r,RGB c,bool ball=false){
        // Eight latitudinal bands, 16 longitude segments; flat directional lighting.
        constexpr float cs[9]={0,.38268343f,.70710678f,.92387953f,1,.92387953f,.70710678f,.38268343f,0};
        constexpr float sn[9]={-1,-.92387953f,-.70710678f,-.38268343f,0,.38268343f,.70710678f,.92387953f,1};
        for(int j=0;j<8;++j){float a=1,b=0;for(int i=0;i<16;++i){float na=a*.92387953f-b*.38268343f,nb=a*.38268343f+b*.92387953f;
            V3 q=p+V3{a*cs[j],sn[j],b*cs[j]}*r, w=p+V3{a*cs[j+1],sn[j+1],b*cs[j+1]}*r, e=p+V3{na*cs[j+1],sn[j+1],nb*cs[j+1]}*r, t=p+V3{na*cs[j],sn[j],nb*cs[j]}*r;
            RGB tint=ball&&((i+2*j)%5==0)?RGB{.12f,.15f,.18f}:c;
            if(j!=7)tri(q,w,e,tint,true);if(j!=0)tri(q,e,t,tint,true);a=na;b=nb;}}
    }
};
inline void build_field(Mesh& m,Field f={}){
    m.clear();float l=f.half_length,w=f.half_width; RGB line{.91f,.95f,.87f}, grass{.10f,.31f,.19f};
    m.ground(-l-4,-w-4,l+4,w+4,-.03f,grass);
    for(int i=0;i<10;++i)m.ground(-l+i*l*.2f,-w,-l+(i+1)*l*.2f,w,0,i%2?RGB{.16f,.45f,.26f}:RGB{.19f,.50f,.29f});
    constexpr float d=.065f,y=.015f;auto stripe=[&](float a,float b,float c,float e){m.ground(a,b,c,e,y,line);};
    stripe(-l,-w,-l+d,w);stripe(l-d,-w,l,w);stripe(-l,-w,l,-w+d);stripe(-l,w-d,l,w);stripe(-d,-w,d,w);
    m.ring(0,0,w*.25f,d,y,line);m.ring(0,0,.13f,.13f,y,line);
}
inline void finish_field(Mesh& m,Field f={}){
    float l=f.half_length,w=f.half_width;RGB line{.91f,.95f,.87f};
    for(int i=0;i<2;++i){float sign=i?1.f:-1.f, x=sign*l, inner=sign*(l-l*.23f), edge=w*.48f,d=.065f,y=.017f;
        float a=inner<x?inner:x,b=inner>x?inner:x;
        m.ground(a,-edge,b,-edge+d,y,line);m.ground(a,edge-d,b,edge,y,line);m.ground(inner-d,-edge,inner+d,edge,y,line);
        float inner2=sign*(l-l*.09f), e2=w*.24f;float c=inner2<x?inner2:x,e=inner2>x?inner2:x;
        m.ground(c,-e2,e,-e2+d,y,line);m.ground(c,e2-d,e,e2,y,line);m.ground(inner2-d,-e2,inner2+d,e2,y,line);
        m.ring(sign*(l-l*.16f),0,.12f,.12f,y,line);
        float goal=w*.25f,depth=1.4f,back=x+sign*depth,height=2.0f;
        m.box({x,height*.5f,-goal},{.055f,height*.5f,.055f},line);m.box({x,height*.5f,goal},{.055f,height*.5f,.055f},line);
        m.box({x,height,0},{.055f,.055f,goal+.055f},line);
        RGB net{.47f,.61f,.53f};
        for(int n=0;n<=12;++n){float z=-goal+2*goal*n/12;m.box({back,height*.5f,z},{.012f,height*.5f,.012f},net);m.box({(x+back)*.5f,height,z},{depth*.5f,.012f,.012f},net);}
        for(int n=0;n<=5;++n){float h=height*n/5;m.box({back,h,0},{.012f,.012f,goal},net);m.box({(x+back)*.5f,h,-goal},{depth*.5f,.012f,.012f},net);m.box({(x+back)*.5f,h,goal},{depth*.5f,.012f,.012f},net);}
    }
}
inline void player(Mesh& m,float x,float z,bool blue,bool active,Vec2 facing={1,0}){
    RGB shirt=blue?RGB{.18f,.55f,.95f}:RGB{.91f,.23f,.20f}, dark{.08f,.12f,.18f}, skin{.77f,.55f,.38f};
    m.ring(x,z,.48f,.48f,.025f,{.065f,.24f,.14f});
    if(active)m.ring(x,z,.72f,.085f,.035f,{1,.85f,.24f});
    unsigned start=m.count;
    m.box({x,.24f,z-.14f},{.10f,.24f,.10f},dark);m.box({x,.24f,z+.14f},{.10f,.24f,.10f},dark);
    m.box({x,.79f,z},{.23f,.31f,.29f},shirt);
    m.box({x,.77f,z-.36f},{.09f,.27f,.08f},shirt);m.box({x,.77f,z+.36f},{.09f,.27f,.08f},shirt);
    m.sphere({x,1.31f,z},.20f,skin);
    m.box({x+.19f,1.30f,z},{.065f,.045f,.07f},skin);
    for(unsigned i=start;i<m.count;++i){auto& v=m.data[i];float dx=v.x-x,dz=v.z-z;v.x=x+dx*float(facing.x)-dz*float(facing.z);v.z=z+dx*float(facing.z)+dz*float(facing.x);}
}
inline void build_dynamic(Mesh& m,float x,float z,Field f={},const physics::Ball* ball=nullptr,double alpha=1,bool show_trail=true,Vec2 facing={1,0},Vec2 velocity={},bool debug=false,bool controlled=false,const gameplay::Duel* duel=nullptr,const gameplay::Team* team=nullptr){
    m.clear();player(m,x,z,true,true,facing);
    if(controlled)m.ring(x,z,.61f,.055f,.043f,{.25f,1,.45f});
    if(team&&team->enabled){
        for(int i=0;i<gameplay::Team::count;++i)if(i!=team->active){
            auto p=team->position(i,alpha);player(m,float(p.x),float(p.z),i<5,false,team->facing(i,alpha));
            if(i==team->owner)m.ring(float(p.x),float(p.z),.62f,.055f,.043f,i<5?RGB{.25f,1,.45f}:RGB{1,.42f,.24f});
            if(i==team->receiver)m.ring(float(p.x),float(p.z),.65f,.035f,.04f,{.75f,.85f,1});
            if(debug)m.ring(float(p.x),float(p.z),float(PlayerController::radius),.025f,.043f,{.2f,.95f,1});
        }
        if(team->shield&&controlled)m.ring(x,z,.85f,.045f,.045f,{.35f,.85f,1});
    }else if(duel&&duel->enabled){
        auto p=duel->position(alpha);player(m,float(p.x),float(p.z),false,false,duel->facing(alpha));
        m.ring(float(p.x),float(p.z),.70f,.065f,.04f,duel->rival_has_ball?RGB{1,.42f,.24f}:RGB{.95f,.27f,.23f});
        if(duel->shield&&controlled)m.ring(x,z,.85f,.045f,.045f,{.35f,.85f,1});
        if(debug)m.ring(float(p.x),float(p.z),float(PlayerController::radius),.025f,.043f,{.2f,.95f,1});
    }else for(int i=0;i<9;++i){auto a=static_actor(i,f.half_length,f.half_width);player(m,float(a.position.x),float(a.position.z),a.blue,false,a.blue?Vec2{1,0}:Vec2{-1,0});}
    float fx=float(facing.x),fz=float(facing.z);
    m.tri({x+fx*1.02f,.04f,z+fz*1.02f},{x+fx*.72f-fz*.17f,.04f,z+fz*.72f+fx*.17f},{x+fx*.72f+fz*.17f,.04f,z+fz*.72f-fx*.17f},{1,.85f,.24f});
    if(debug){
        m.ring(x,z,float(PlayerController::radius),.025f,.04f,{.2f,.95f,1});
        if((!duel||!duel->enabled)&&(!team||!team->enabled))for(int i=0;i<9;++i){auto a=static_actor(i,f.half_length,f.half_width);m.ring(float(a.position.x),float(a.position.z),float(PlayerController::radius),.025f,.04f,{.2f,.95f,1});}
        float vx=float(velocity.x)*.20f,vz=float(velocity.z)*.20f;auto n=unit(Vec2{velocity.x,velocity.z});
        float px=float(-n.z)*.035f,pz=float(n.x)*.035f;
        m.quad({x+px,.07f,z+pz},{x-px,.07f,z-pz},{x+vx-px,.07f,z+vz-pz},{x+vx+px,.07f,z+vz+pz},{.25f,.85f,1});
    }
    auto p=ball?ball->interpolated(alpha):physics::V3{2,physics::Ball::radius,0};
    float bx=float(p.x),by=float(p.y),bz=float(p.z);
    m.ring(bx,bz,.23f,.23f,.03f,{.065f,.24f,.14f});
    if(ball&&show_trail)for(unsigned i=0;i<ball->trail_count;++i){auto q=ball->trail_at(i);float a=float(q.x),b=float(q.y),c=float(q.z),r=.045f;
        m.quad({a-r,b,c},{a,b+r,c},{a+r,b,c},{a,b-r,c},{.98f,.72f,.20f});
        m.quad({a,b,c-r},{a,b+r,c},{a,b,c+r},{a,b-r,c},{.98f,.72f,.20f});
    }
    // Slight visual enlargement helps track the ball on small screens; collision radius stays 0.11 m.
    m.sphere({bx,by,bz},.15f,{.94f,.94f,.91f},true);
}
}
