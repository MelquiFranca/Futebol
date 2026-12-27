#pragma once
#include "renderer/playground.hpp"
#include "renderer/lighting.hpp"
// Field 01: fictional Brazilian hillside community. Static batched geometry only.
namespace futebol::render::varzea {
using EnvironmentMesh=MeshBuffer<240000>;
struct Config {bool crowd=true, hill=true, lights=true;unsigned seed=0x31a52u;bool parking=true,landmark=true;};
struct Stats {unsigned houses=0,spectators=0,lamps=0,rear=0,front=0,west=0,east=0,parking_spaces=0,cars=0,landmarks=0,murals=0;};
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
inline void house(EnvironmentMesh& m,Random& r,float x,float y,float z,float width,float depth,int floors,bool detail,int facing=0){
    unsigned first=m.count;
    constexpr RGB colors[]={{.53f,.34f,.26f},{.37f,.43f,.39f},{.18f,.48f,.46f},{.45f,.28f,.25f},{.48f,.47f,.42f},{.30f,.37f,.48f},{.57f,.39f,.25f},{.44f,.43f,.36f}};
    RGB wall=scale(colors[r.pick(8)],r.range(.78f,1.07f)),concrete{.29f,.30f,.30f},dark{.055f,.085f,.10f},roof{.29f,.21f,.18f};
    float h=floors*2.45f,front=z+depth*.5f;
    m.box({x,y+h*.5f,z},{width*.5f,h*.5f,depth*.5f},wall,(int((x+60)*3)+int(y*4))%5==0?Material::Brick:Material::Plaster);
    for(int floor=0;floor<floors;++floor){
        float base=y+floor*2.45f;
        m.box({x,base+2.39f,z},{width*.5f+.12f,.065f,depth*.5f+.12f},concrete,Material::Concrete);
        int windows=width>4?3:2;
        for(int i=0;i<windows;++i){float wx=x-width*.5f+width*(i+.5f)/windows;
            float wy=base+1.42f,ww=width/windows*.27f;
            m.box({wx,wy,front+.022f},{ww+.07f,.45f,.032f},dark);
            bool lit=r.value()<.60f;
            RGB pane=lit?RGB{.92f,.64f,.28f}:RGB{.09f,.14f,.19f};
            m.quad({wx-ww,wy-.36f,front+.06f},{wx+ww,wy-.36f,front+.06f},{wx+ww,wy+.36f,front+.06f},{wx-ww,wy+.36f,front+.06f},pane,false,lit?Material::Plain:Material::Glass);
            m.box({wx,wy,front+.073f},{.025f,.36f,.012f},dark);
            if(detail)m.box({wx,wy-.39f,front+.10f},{ww+.1f,.045f,.12f},concrete,Material::Concrete);
        }
        if(floor==0){m.box({x-width*.31f,base+.88f,front+.035f},{.30f,.88f,.037f},RGB{.16f,.20f,.20f});}
    }
    bool flatRoof=r.pick(2)!=0;m.box({x,y+h+.09f,z},{width*.5f+.18f,.10f,depth*.5f+.18f},flatRoof?concrete:roof,flatRoof?Material::Concrete:Material::Roof);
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
        m.box({x,y+2.45f,front+.40f},{width*.42f,.10f,.40f},concrete,Material::Concrete);
        m.box({x,y+2.95f,front+.78f},{width*.42f,.05f,.04f},dark);
        for(int k=0;k<5;++k)m.box({x+width*.8f*(k/4.f-.5f),y+2.70f,front+.78f},{.025f,.26f,.025f},dark);
    }
    if(detail){
        float edge=x-width*.5f+.12f;
        RGB mortar=scale(wall,.70f),brick{.49f,.29f,.20f};
        if(r.pick(2)==0){
            float bx=edge+.47f,by=y+h-.65f;
            m.quad({bx-.40f,by-.42f,front+.035f},{bx+.40f,by-.42f,front+.035f},{bx+.40f,by+.42f,front+.035f},{bx-.40f,by+.42f,front+.035f},brick,false,Material::Brick);
            for(int j=0;j<4;++j)m.box({bx,by-.38f+j*.24f,front+.043f},{.40f,.012f,.008f},mortar);
            for(int j=0;j<3;++j)m.box({bx+(j%2?.18f:-.10f),by-.26f+j*.24f,front+.045f},{.012f,.11f,.009f},mortar);
        }
        m.box({edge,y+h*.5f,front+.025f},{.055f,h*.5f,.045f},concrete,Material::Concrete);
        if(r.pick(3)==0){
            m.box({x+width*.18f,y+.83f,front+.045f},{width*.20f,.81f,.04f},RGB{.19f,.25f,.26f});
            for(int j=0;j<6;++j)m.box({x+width*.18f,y+.21f+j*.24f,front+.093f},{width*.20f,.014f,.009f},dark);
            m.box({x+width*.18f,y+1.80f,front+.36f},{width*.23f,.055f,.37f},scale(wall,1.08f));
        }
        m.box({x,y+h+.24f,front+.03f},{width*.47f,.15f,.07f},concrete,Material::Concrete);
        if(floors>1&&r.pick(3)==0){
            float sx=x+width*.5f+.23f;
            for(int j=0;j<7;++j)m.box({sx,y+(j+.5f)*.32f,front+.12f+j*.22f},{.23f,.16f,.16f},concrete,Material::Concrete);
            beam(m,{sx+.23f,y+.48f,front+.02f},{sx+.23f,y+2.85f,front+1.6f},.026f,dark);
        }
    }
    for(unsigned i=first;i<m.count;++i){auto& v=m.data[i];float dx=v.x-x,dz=v.z-z;
        if(facing==1){v.x=x-dz;v.z=z+dx;}
        else if(facing==2){v.x=x-dx;v.z=z-dz;}
        else if(facing==3){v.x=x+dz;v.z=z-dx;}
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
// Distinct street landmarks, built from the same static mesh.
inline constexpr float parking_start=5.f,parking_end=17.f,parking_z0=-6.4f,parking_z1=9.4f;
inline void car(EnvironmentMesh& m,float x,float z,RGB paint){
    RGB tire{.045f,.051f,.06f},glass{.10f,.19f,.24f},trim{.30f,.33f,.34f};
    m.box({x,.48f,z},{1.96f,.29f,.84f},paint,Material::Metal);
    m.box({x-.20f,.98f,z},{.91f,.31f,.76f},scale(paint,.88f),Material::Metal);
    m.box({x-.21f,1.03f,z+.765f},{.77f,.20f,.018f},glass,Material::Glass);
    m.box({x-.21f,1.03f,z-.765f},{.77f,.20f,.018f},glass,Material::Glass);
    m.box({x+.76f,1.03f,z},{.018f,.20f,.68f},glass,Material::Glass);
    m.box({x-1.14f,1.03f,z},{.018f,.20f,.68f},glass,Material::Glass);
    for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
        m.box({x+i*1.27f,.32f,z+j*.83f},{.32f,.30f,.16f},tire);
        m.box({x+i*1.27f,.32f,z+j*.995f},{.15f,.15f,.012f},trim);
    }
    for(int j=-1;j<=1;j+=2){
        m.box({x+1.97f,.53f,z+j*.59f},{.025f,.105f,.17f},RGB{.73f,.77f,.68f});
        m.box({x-1.97f,.53f,z+j*.59f},{.025f,.10f,.17f},RGB{.64f,.12f,.10f});
    }
    m.box({x+1.99f,.30f,z},{.02f,.06f,.23f},RGB{.75f,.76f,.72f});
}
inline void parking(EnvironmentMesh& m,float l,Stats& stats){
    float x0=l+parking_start,x1=l+parking_end;
    m.ground(x0,parking_z0,x1,parking_z1,.025f,{.21f,.23f,.25f},Material::Asphalt);
    RGB paint{.66f,.65f,.53f},curb{.38f,.39f,.37f};
    // Six perpendicular bays along the east edge and a clear access lane on the west.
    for(int i=0;i<=6;++i){float z=parking_z0+.25f+i*2.55f;
        m.ground(x1-5.3f,z-.035f,x1-.45f,z+.035f,.031f,paint);}
    m.ground(x1-5.3f,parking_z0+.25f,x1-5.23f,parking_z1-.25f,.031f,paint);
    m.box({x1-.15f,.13f,(parking_z0+parking_z1)*.5f},{.15f,.13f,(parking_z1-parking_z0)*.5f},curb,Material::Concrete);
    constexpr RGB paints[]={{.38f,.42f,.45f},{.56f,.19f,.15f},{.22f,.30f,.43f},{.67f,.65f,.57f}};
    for(int i=0;i<6;++i){++stats.parking_spaces;if(i==1||i==4)continue;car(m,x1-2.85f,parking_z0+.25f+(i+.5f)*2.55f,paints[stats.cars]);++stats.cars;}
    m.box({x0+.5f,2.1f,parking_z1-.4f},{.055f,2.1f,.055f},curb);
    m.box({x0+.5f,4.1f,parking_z1-.4f},{.36f,.09f,.26f},RGB{.70f,.65f,.42f});
}
// Original geometric mural, painted on the facade (not floating geometry or a decal texture).
inline void mural_building(EnvironmentMesh& m,float x,float y,float z){
    constexpr float width=5.2f,depth=4.8f,h=13.6f;
    RGB teal{.115f,.45f,.43f},shade{.095f,.34f,.35f},cement{.32f,.34f,.34f},dark{.05f,.10f,.12f};
    m.box({x,y+h*.5f,z},{width*.5f,h*.5f,depth*.5f},teal,Material::Plaster);
    m.box({x,y+h+.1f,z},{width*.5f+.13f,.1f,depth*.5f+.13f},cement,Material::Concrete);
    m.box({x+.7f,y+h+.70f,z-.35f},{1.25f,.50f,1.05f},shade);
    m.box({x+.7f,y+h+1.25f,z-.35f},{1.36f,.07f,1.16f},cement,Material::Concrete);
    const float face=z+depth*.5f;
    m.box({x-2.40f,y+h*.5f,face+.04f},{.12f,h*.5f,.045f},cement,Material::Concrete);
    for(int j=0;j<5;++j){
        float yy=y+1.2f+j*2.5f;
        // Side window stack; central facade remains available for the painting.
        m.box({x+2.02f,yy,face+.035f},{.34f,.40f,.04f},dark);
        m.quad({x+1.75f,yy-.31f,face+.082f},{x+2.29f,yy-.31f,face+.082f},{x+2.29f,yy+.31f,face+.082f},{x+1.75f,yy+.31f,face+.082f},j%2?RGB{.91f,.62f,.29f}:RGB{.12f,.20f,.23f});
        m.box({x+2.02f,yy,face+.09f},{.024f,.33f,.014f},dark);
        m.box({x+2.02f,yy-.43f,face+.12f},{.44f,.045f,.14f},cement,Material::Concrete);
    }
    // Hand-authored silhouette of a Brazilian footballer in motion, with the ball at his feet.
    auto P=[&](float a,float b,float layer=0.f){return V3{x-.36f+a,y+1.1f+b,face+.13f+layer};};
    auto q=[&](float ax,float ay,float bx,float by,float cx,float cy,float dx,float dy,RGB c,float l=0.f){m.quad(P(ax,ay,l),P(bx,by,l),P(cx,cy,l),P(dx,dy,l),c,false,Material::Paint);};
    auto tri=[&](float ax,float ay,float bx,float by,float cx,float cy,RGB c,float l=0.f){m.tri(P(ax,ay,l),P(bx,by,l),P(cx,cy,l),c,false,Material::Paint);};
    RGB gold{.88f,.70f,.12f},light{.98f,.80f,.24f},green{.16f,.39f,.23f},blue{.10f,.25f,.62f},blueShade{.075f,.17f,.39f};
    RGB skin{.46f,.27f,.16f},skinLight{.65f,.40f,.23f},hair{.09f,.12f,.12f},sock{.82f,.84f,.72f};
    // Painted background accents.
    tri(-1.7f,1.3f,1.7f,4.3f,-1.7f,3.4f,{.16f,.53f,.49f});
    tri(-1.8f,7.1f,1.7f,10.3f,1.7f,8.1f,{.18f,.55f,.47f});
    // Legs, socks and shoes.
    q(-.72f,4.55f,.02f,4.65f,-.25f,2.82f,-.86f,2.42f,skin,.01f);
    q(-.86f,2.65f,-.27f,2.91f,-.55f,1.07f,-1.11f,.93f,sock,.02f);
    q(-1.11f,.93f,-.53f,1.07f,-.35f,.59f,-1.55f,.48f,hair,.03f);
    q(.02f,4.7f,.77f,4.57f,1.23f,3.31f,.63f,2.95f,skinLight,.01f);
    q(.63f,3.15f,1.23f,3.50f,1.52f,2.07f,.96f,1.94f,sock,.02f);
    q(.96f,1.94f,1.52f,2.07f,1.69f,1.62f,.70f,1.49f,hair,.03f);
    // Shorts and yellow jersey, folds and contrasting cuffs.
    q(-.78f,6.24f,.74f,6.34f,.95f,4.47f,-.96f,4.48f,blue,.04f);
    tri(-.08f,6.18f,.03f,4.61f,-.80f,4.49f,blueShade,.05f);
    q(-.82f,8.75f,.75f,8.91f,.87f,6.15f,-.76f,6.12f,gold,.06f);
    tri(-.72f,8.70f,-.10f,6.25f,-.72f,6.18f,{.68f,.47f,.10f},.07f);
    tri(.10f,8.69f,.68f,8.78f,.61f,6.68f,light,.07f);
    q(-.74f,8.72f,-1.45f,8.26f,-1.17f,7.45f,-.69f,7.83f,gold,.06f);
    q(-1.45f,8.26f,-1.17f,7.45f,-1.65f,6.32f,-1.88f,6.65f,skin,.07f);
    q(.69f,8.88f,1.46f,9.24f,1.67f,8.45f,.80f,7.93f,gold,.06f);
    q(1.46f,9.24f,1.67f,8.45f,1.87f,9.55f,1.65f,9.89f,skinLight,.07f);
    q(-.74f,8.72f,-.37f,8.87f,.22f,8.80f,.55f,8.66f,green,.08f);
    q(-.31f,9.43f,.32f,9.48f,.39f,8.78f,-.30f,8.78f,skin,.08f);
    // Head with a faceted outline and a small highlight.
    q(-.51f,9.64f,-.38f,10.56f,.39f,10.54f,.54f,9.73f,skin,.09f);
    tri(-.51f,9.64f,.54f,9.73f,.06f,9.32f,skinLight,.10f);
    q(-.50f,10.14f,-.37f,10.67f,.36f,10.66f,.45f,10.18f,hair,.11f);
    // Jersey number 10 rendered as simple paint strokes.
    q(-.27f,7.89f,-.10f,7.89f,-.10f,7.03f,-.27f,7.03f,green,.09f);
    q(.09f,7.89f,.45f,7.89f,.45f,7.03f,.09f,7.03f,green,.09f);
    q(.20f,7.72f,.34f,7.72f,.34f,7.20f,.20f,7.20f,gold,.10f);
    float a=1,b=0;for(int i=0;i<16;++i){float na=a*.92387953f-b*.38268343f,nb=a*.38268343f+b*.92387953f;
        m.tri(P(1.05f,.73f,.10f),P(1.05f+a*.44f,.73f+b*.44f,.10f),P(1.05f+na*.44f,.73f+nb*.44f,.10f),i%5==0?hair:sock,false,Material::Paint);a=na;b=nb;}
}
// A compact, sculpted Corcovado-inspired silhouette; scale is deliberately cinematic.
inline V3 landmark_position(Field f={}){return {0,26,-f.half_width-58};}
inline void corcovado(EnvironmentMesh& m,Random& r,Field f){
    V3 peak=landmark_position(f);
    constexpr float dx[12]={1,.866f,.5f,0,-.5f,-.866f,-1,-.866f,-.5f,0,.5f,.866f};
    constexpr float dz[12]={0,.5f,.866f,1,.866f,.5f,0,-.5f,-.866f,-1,-.866f,-.5f};
    V3 rings[4][12];const float widths[]={25,18,9,2.5f},depths[]={19,13,7,2.2f},levels[]={0,9,18,26};
    for(int k=0;k<4;++k)for(int i=0;i<12;++i){
        float variation=k==3?1:r.range(.82f,1.17f);
        rings[k][i]={peak.x+dx[i]*widths[k]*variation,levels[k]+(k==3?0:r.range(-.5f,.7f)),peak.z+dz[i]*depths[k]*variation};
    }
    for(int k=0;k<3;++k)for(int i=0;i<12;++i){int j=(i+1)%12;
        RGB rock=scale(k==2?RGB{.18f,.25f,.26f}:RGB{.09f,.19f,.17f},r.range(.78f,1.13f));
        m.tri(rings[k][i],rings[k][j],rings[k+1][j],rock,true,Material::Rock);
        m.tri(rings[k][i],rings[k+1][j],rings[k+1][i],scale(rock,.92f),true,Material::Rock);
    }
    for(int i=0;i<12;++i)m.tri(peak,rings[3][i],rings[3][(i+1)%12],{.20f,.24f,.23f});
    // Small trees along the lower rocky slopes, kept behind the houses.
    for(int i=0;i<28;++i){int j=i%12;float k=r.range(.68f,.94f);V3 p=rings[1][j]*k+rings[2][j]*(1-k);
        p.x+=r.range(-.8f,.8f);p.z+=r.range(-.8f,.8f);p.y+=.45f;
        m.sphere(p,r.range(.8f,1.45f),scale({.065f,.17f,.12f},r.range(.78f,1.10f)),false,true);}
    RGB stone{.73f,.76f,.76f},fold{.54f,.59f,.61f},base{.35f,.39f,.40f};
    float x=peak.x,y=peak.y,z=peak.z;
    m.box({x,y+.28f,z},{2.10f,.28f,1.55f},base);
    m.box({x,y+.97f,z},{1.0f,.43f,.78f},stone,Material::Concrete);
    // Tapered robe, broad sleeves and head, facing the pitch.
    V3 a{x-1.03f,y+1.42f,z-.55f},b{x+1.03f,y+1.42f,z-.55f},c{x+1.03f,y+1.42f,z+.55f},d{x-1.03f,y+1.42f,z+.55f};
    V3 A{x-.65f,y+5.25f,z-.38f},B{x+.65f,y+5.25f,z-.38f},C{x+.65f,y+5.25f,z+.38f},D{x-.65f,y+5.25f,z+.38f};
    m.quad(a,b,B,A,fold,true);m.quad(b,c,C,B,stone,true);m.quad(c,d,D,C,stone,true);m.quad(d,a,A,D,fold,true);m.quad(A,B,C,D,stone,true);
    for(int sign=-1;sign<=1;sign+=2){
        float arm=sign*3.45f;
        beam(m,{x+sign*.47f,y+4.95f,z},{x+arm,y+4.93f,z},.31f,stone);
        m.tri({x+sign*.44f,y+4.98f,z+.39f},{x+arm,y+4.94f,z+.22f},{x+sign*1.02f,y+3.56f,z+.40f},fold);
        m.tri({x+sign*.44f,y+4.98f,z-.39f},{x+arm,y+4.94f,z-.22f},{x+sign*1.02f,y+3.56f,z-.40f},fold);
        m.box({x+sign*3.57f,y+4.95f,z},{.22f,.18f,.24f},stone,Material::Concrete);
    }
    m.box({x,y+5.43f,z},{.22f,.24f,.22f},stone,Material::Concrete);
    m.sphere({x,y+5.98f,z+.02f},.48f,stone,false,true);
    m.tri({x-.12f,y+5.93f,z+.44f},{x+.13f,y+5.93f,z+.44f},{x,y+5.77f,z+.56f},stone);
}

inline Stats build(EnvironmentMesh& m,Field f={},Config config={}){
    m.clear();Random r{config.seed?config.seed:1};Stats stats;
    float l=f.half_length,w=f.half_width;
    RGB concrete{.23f,.26f,.27f},wall{.15f,.33f,.34f},steel{.27f,.31f,.31f},path{.23f,.23f,.21f};
    // Walkways, low retaining walls and simple perimeter steel rails. Near side stays low for cameras.
    for(int sign=-1;sign<=1;sign+=2){
        float z=sign*(w+2.3f),x=sign*(l+2.65f);
        m.ground(-l-4,z-1.0f,l+4,z+1.0f,.006f,path,Material::Concrete);
        m.ground(x-.8f,-w-4,x+.8f,w+4,.006f,path,Material::Concrete);
        m.box({0,.30f,sign*(w+1.28f)},{l+.85f,.30f,.12f},wall,Material::Plaster);
        m.box({0,.64f,sign*(w+1.28f)},{l+.85f,.045f,.15f},concrete,Material::Concrete);
        for(int i=0;i<=20;++i){float px=-l+i*2*l/20;m.box({px,.91f,sign*(w+1.28f)},{.035f,.29f,.035f},steel,Material::Metal);}
        m.box({0,1.18f,sign*(w+1.28f)},{l,.025f,.025f},steel,Material::Metal);
        for(int i=0;i<2;++i){float sz=i?1.f:-1.f;
            m.box({sign*(l+2.35f),.35f,sz*(w+3.2f)*.5f},{.11f,.35f,(w+3.2f)*.5f-4.1f},wall,Material::Plaster);
        }
        for(int i=0;i<=12;++i){float pz=-w+i*2*w/12;if(pz>-float(pitch::postZ)-1&&pz<float(pitch::postZ)+1)continue;m.box({sign*(l+2.1f),.80f,pz},{.035f,.8f,.035f},steel,Material::Metal);}
        if(config.crowd){
            for(int i=0;i<44;++i){float px=-l+.5f+i*(2*l-1)/43;spectator(m,r,px,sign*(w+2.05f+r.range(0,.65f)),false,sign>0);++stats.spectators;}
            for(int i=0;i<25;++i){float pz=-w+.4f+i*(2*w-.8f)/24;if(pz>-4.6f&&pz<4.6f)continue;spectator(m,r,sign*(l+2.7f+r.range(0,.55f)),pz,true,sign>0);++stats.spectators;}
        }
    }
    // Four floodlight poles outside the field; light pools are baked into turf, not runtime point lights.
    if(config.lights)for(int i=0;i<4;++i){
        auto lamp=floodlight(i,{l,w});float x=lamp.x,z=lamp.z;
        m.box({x,lamp.y*.5f,z},{.14f,lamp.y*.5f,.14f},steel,Material::Metal);
        m.box({x,lamp.y,z},{.95f,.38f,.16f},RGB{.13f,.16f,.17f});
        for(int j=0;j<3;++j){float px=x+(j-1)*.57f;float face=z+(z<0?.19f:-.19f);
            m.quad({px-.25f,lamp.y-.21f,face},{px+.25f,lamp.y-.21f,face},{px+.25f,lamp.y+.23f,face},{px-.25f,lamp.y+.23f,face},{1,.92f,.68f});}
        ++stats.lamps;
    }
    // Streets and terraces encircle the pitch. Foreground houses are set back to keep cameras clear.
    if(config.hill){
        for(int row=0;row<5;++row){
            float z=-w-7-row*5.8f,y=row*2.55f;
            for(int j=0;j<13;++j){float x=(j-6)*5.3f;
                float height=y+r.range(.25f,1.0f);
                RGB terrain=scale({.13f,.22f,.18f},r.range(.68f,1.02f));
                m.box({x,height*.5f-.4f,z},{2.72f,height*.5f+.4f,3.15f},terrain,Material::Rock);
                float width=r.range(3.8f,5.05f),depth=r.range(3.6f,5.3f);
                if(row==1&&j==9){mural_building(m,x,height,z);++stats.murals;}
                else house(m,r,x+r.range(-.38f,.38f),height,z+r.range(-.30f,.30f),width,depth,(row==0&&j==9)?1:1+r.pick(row<3?3:2),row<3);
                ++stats.houses;++stats.rear;
            }
        }
        // South / camera side: two low rows, beyond the spectator walkway.
        for(int row=0;row<2;++row)for(int j=0;j<10;++j){
            float x=(j-4.5f)*5.7f,z=w+15+row*6.6f,y=row*1.10f;
            m.box({x,y*.5f-.25f,z},{2.87f,y*.5f+.25f,3.0f},RGB{.20f,.24f,.22f});
            house(m,r,x+r.range(-.25f,.25f),y,z,r.range(4.1f,5.05f),4.7f,1+r.pick(row?2:1),true,2);
            ++stats.houses;++stats.front;
        }
        m.ground(-l-9,w+4,l+9,w+11,.009f,{.23f,.25f,.25f},Material::Asphalt);
        // West and east: full-length rows facing inward. The east row leaves a parking cutout.
        for(int side=-1;side<=1;side+=2)for(int row=0;row<2;++row)for(int j=0;j<6;++j){
            float z=(j-2)*5.7f,x=side*(l+8+row*14.2f),y=row*1.4f;
            if(side==1&&row==0&&config.parking&&z>parking_z0-4&&z<parking_z1+4)continue;
            m.box({x,y*.5f-.25f,z},{3.0f,y*.5f+.25f,2.85f},RGB{.18f,.23f,.21f});
            house(m,r,x,y,z,r.range(4.0f,5.1f),4.7f,1+r.pick(2),true,side>0?1:3);
            ++stats.houses;if(side>0)++stats.east;else ++stats.west;
        }
        if(config.parking)parking(m,l,stats);
        // Painted flag on the field-facing retaining wall, plus utility poles and sagging cable segments.
        m.box({0,1.65f,-w-4.25f},{1.65f,1.05f,.10f},RGB{.31f,.33f,.30f});
        flag(m,0,1.65f,-w-4.13f);
        for(int j=0;j<7;++j){float x=-l+2*l*j/6,z=-w-4.65f;
            m.box({x,2.8f,z},{.075f,2.8f,.075f},RGB{.20f,.21f,.22f});
            if(j<6){float next=x+2*l/6;beam(m,{x,5.5f,z},{(x+next)*.5f,4.92f,z},.025f,{.08f,.11f,.13f});beam(m,{(x+next)*.5f,4.92f,z},{next,5.5f,z},.025f,{.08f,.11f,.13f});}
        }
        if(config.landmark){corcovado(m,r,f);++stats.landmarks;}
        // Far wooded ridge. Faceted strips instead of a textured skybox.
        for(int j=0;j<18;++j){float x=(j-8.5f)*5.5f,z=-w-39-r.range(0,6),h=r.range(12,20);
            RGB shade=scale({.08f,.15f,.17f},r.range(.78f,1.15f));
            m.tri({x-5.6f,0,z},{x+5.6f,0,z},{x,h,z-3},shade);m.tri({x-5.6f,0,z},{x,h,z-3},{x-4,h*.65f,z-7},scale(shade,.85f));
        }
    }
    return stats;
}
}
