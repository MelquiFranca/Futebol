#pragma once
#include "gameplay/football/team.hpp"
#include "renderer/materials.hpp"
#include "physics/surface.hpp"
// Shared, freestanding scene geometry and camera. Y up, X length, Z width; metres.
namespace futebol::render {
struct V3 { float x,y,z; };
struct RGB { float r,g,b; };
struct Vertex { float x,y,z,r,g,b,u,v,material; };
static_assert(sizeof(Vertex)==9*sizeof(float));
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
struct BallPresentation {
    V3 center;
    float radius;
};
inline BallPresentation ball_presentation(V3 center,const Mat4* camera){
    constexpr float realRadius=float(pitch::ballRadius), maxRadius=.125f;
    if(!camera)return {center,realRadius};
    const auto& m=camera->m;
    const float depth=m[3]*center.x+m[7]*center.y+m[11]*center.z+m[15];
    const float t=clamp((depth-12.f)/34.f,0.f,1.f);
    const float radius=realRadius+(maxRadius-realRadius)*t*t*(3-2*t);
    // Keep the enlarged drawing above the pitch. Simulation coordinates
    // and the ball's physical radius remain independent of this transform.
    if(center.y<radius)center.y=radius;
    return {center,radius};
}
inline Mat4 camera(float aspect,int mode,float x,float z,float zoom){
    aspect=clamp(aspect,.5f,4.f); zoom=clamp(zoom,.65f,1.5f);
    V3 target{0,0,0}, offset{0,101,76};
    if(mode==1){target={x,0,z};offset={-9,19,23};}
    if(mode==2)offset={0,94,.01f};
    if(mode==3){target={x,0,z};offset={0,25,30};}
    if(mode==4){target={0,7,-12};offset={76,71,132};}
    if(mode==5||mode==6){
        target={x,.96f,z};offset={mode==5?-3.55f:3.55f,.68f,1.32f};
    }
    // Keep the whole field framed even in a tall viewport.
    float fit=aspect<1.6f?1.6f/aspect:1.f;
    V3 eye=target+offset*(fit/zoom), f=unit(target-eye), r=unit(cross(f,{0,1,0})), u=cross(r,f);
    Mat4 view{{r.x,u.x,-f.x,0,r.y,u.y,-f.y,0,r.z,u.z,-f.z,0,-dot(r,eye),-dot(u,eye),dot(f,eye),1}};
    // Avoid legacy near/far macros from Windows SDK / OpenGL headers.
    constexpr float nearClip=.1f, farClip=950.f;
    const float focalScale=mode==4?2.1f:2.41421356f;
    Mat4 proj{{focalScale/aspect,0,0,0,0,focalScale,0,0,0,0,-(farClip+nearClip)/(farClip-nearClip),-1,0,0,-2*farClip*nearClip/(farClip-nearClip),0}};
    return multiply(proj,view);
}
// Presentation-only pose derived from fixed-tick travel distance and kick events.
struct Pose {float swing{},lift{},bob{},kick{},speed{},phase{},strike{};unsigned actorId=20;float clock{};BallMotion ballMotion=BallMotion::None;bool ballLeft=false;float ballElapsed=0;bool carrying=false;V3 ballTarget{};bool hasBallTarget=false;float lateralSpeed=0,forwardSpeed=0,jump=0;V3 contactWorld{};bool hasKickContact=false;TurningTouch turnTouch{};V3 ballWorld{};float ballVisualRadius=float(pitch::ballRadius);};
inline float wave(double cycle){
    cycle-=static_cast<int>(cycle);if(cycle<0)cycle+=1;
    // Smooth periodic polynomial, avoiding a platform math dependency.
    float x=float(cycle*4);float y=x<1?x:x<3?2-x:x-4;
    return y*(1.5f-.5f*y*y);
}
inline Pose pose(const State& s,double alpha){
    float speed=float(magnitude(s.velocity)),blend=clamp(speed/4,0,1);
    double distance=s.previous_stride+(s.stride-s.previous_stride)*alpha;
    float swing=wave(distance/1.65)*blend;
    float kick=s.kick_ticks?clamp(float(s.kick_ticks)/24,0,1):0;
    return {swing,.12f*clamp(swing,0,1),.045f*blend*(1-wave(distance/1.65+.25)*wave(distance/1.65+.25)),4*kick*(1-kick),speed,float(distance/1.65-static_cast<int>(distance/1.65)),kick>0?1-kick:0,20,float(s.ticks+alpha)/120,s.ball_motion_ticks?s.ball_motion:BallMotion::None,s.ball_left,(72.f-float(s.ball_motion_ticks))/120,false,{},false,float(-s.facing.z*s.velocity.x+s.facing.x*s.velocity.z),float(s.facing.x*s.velocity.x+s.facing.z*s.velocity.z),float(s.jump),{float(s.contact_x),float(s.contact_y),float(s.contact_z)},s.kick_contact&&s.ball_motion_ticks!=0,s.turn_touch};
}
struct CameraRig {
    float x=0,z=0;int last=-1;bool initialized=false;
    void reset(){initialized=false;last=-1;}
    Mat4 update(float aspect,int mode,float px,float pz,float bx,float bz,float zoom,float dt){
        if(mode!=3){reset();return camera(aspect,mode,px,pz,zoom);}
        float tx=clamp(.55f*px+.45f*bx,-46,46),tz=clamp(.55f*pz+.45f*bz,-29,29);
        if(!initialized||last!=mode){x=tx;z=tz;initialized=true;}
        else{float a=clamp(dt*5,0,1);x+=(tx-x)*a;z+=(tz-z)*a;}
        last=mode;
        return camera(aspect,3,x,z,zoom);
    }
};

struct Field { float half_length=pitch::halfLength,half_width=pitch::halfWidth; };
template<unsigned Capacity> struct MeshBuffer {
    static constexpr unsigned capacity=Capacity;
    Vertex data[capacity];
    unsigned count=0; bool overflow=false;
    void clear(){count=0;overflow=false;}
    void tri(V3 a,V3 b,V3 c,RGB color,bool lit=false,Material material=Material::Plain){
        if(count+3>capacity){overflow=true;return;}
        float shade=1;
        V3 n=(lit||material!=Material::Plain)?unit(cross(b-a,c-a)):V3{0,1,0};
        if(lit)shade=.53f+.47f*clamp(dot(n,{-.35f,.85f,.39f}),0,1);
        float ax=n.x<0?-n.x:n.x,ay=n.y<0?-n.y:n.y,az=n.z<0?-n.z:n.z;
        float scale=material==Material::Plain?0:material_repeat(material);
        for(int i=0;i<3;++i){V3 p=i==0?a:i==1?b:c;
            // Dominant-axis UVs assigned before object rotation; no stretching
            // on vertical walls, and continuous mapping over the two quad triangles.
            float u=ay>=ax&&ay>=az?p.x:ax>=az?p.z:p.x;
            float v=ay>=ax&&ay>=az?p.z:p.y;
            data[count++]={p.x,p.y,p.z,color.r*shade,color.g*shade,color.b*shade,u*scale,v*scale,float(material)};
        }
    }
    void quad(V3 a,V3 b,V3 c,V3 d,RGB color,bool lit=false,Material material=Material::Plain){tri(a,b,c,color,lit,material);tri(a,c,d,color,lit,material);}
    void ground(float x0,float z0,float x1,float z1,float y,RGB c,Material material=Material::Plain){quad({x0,y,z0},{x0,y,z1},{x1,y,z1},{x1,y,z0},c,false,material);}
    void box(V3 p,V3 h,RGB c,Material material=Material::Plain){
        V3 a{p.x-h.x,p.y-h.y,p.z-h.z}, b{p.x+h.x,p.y-h.y,p.z-h.z}, d{p.x-h.x,p.y-h.y,p.z+h.z}, e{p.x-h.x,p.y+h.y,p.z-h.z};
        V3 g{p.x+h.x,p.y+h.y,p.z+h.z}, f{p.x+h.x,p.y+h.y,p.z-h.z}, j{p.x+h.x,p.y-h.y,p.z+h.z}, k{p.x-h.x,p.y+h.y,p.z+h.z};
        quad(a,e,f,b,c,true,material);quad(d,j,g,k,c,true,material);quad(a,d,k,e,c,true,material);quad(b,f,g,j,c,true,material);quad(e,k,g,f,c,true,material);quad(a,b,j,d,c,true,material);
    }
    void ring(float x,float z,float radius,float width,float y,RGB c){
        float a=1,b=0;constexpr float co=.98078528f,si=.19509032f;
        for(int i=0;i<32;++i){float na=a*co-b*si,nb=a*si+b*co;float inner=radius-width;
            quad({x+a*inner,y,z+b*inner},{x+a*radius,y,z+b*radius},{x+na*radius,y,z+nb*radius},{x+na*inner,y,z+nb*inner},c);a=na;b=nb;}
    }
    void sphere(V3 p,float r,RGB c,bool ball=false,bool low=false,const physics::BallRotation* orientation=nullptr){
        // Eight latitudinal bands, 16 longitude segments; flat directional lighting.
        constexpr float cs[9]={0,.38268343f,.70710678f,.92387953f,1,.92387953f,.70710678f,.38268343f,0};
        constexpr float sn[9]={-1,-.92387953f,-.70710678f,-.38268343f,0,.38268343f,.70710678f,.92387953f,1};
        const auto point=[&](V3 v){
            if(orientation){
                const auto rotated=orientation->rotate({v.x,v.y,v.z});
                v={float(rotated.x),float(rotated.y),float(rotated.z)};
            }
            return p+v*r;
        };
        for(int j=0;j<8;j+=low?2:1){int next=j+(low?2:1);float a=1,b=0;for(int i=0;i<(low?8:16);++i){float co=low?.70710678f:.92387953f,si=low?.70710678f:.38268343f;float na=a*co-b*si,nb=a*si+b*co;
            V3 q=point({a*cs[j],sn[j],b*cs[j]}),w=point({a*cs[next],sn[next],b*cs[next]}),e=point({na*cs[next],sn[next],nb*cs[next]}),t=point({na*cs[j],sn[j],nb*cs[j]});
            RGB tint=ball&&((i+2*j)%5==0)?RGB{.07f,.12f,.16f}:c;
            if(ball&&((i+3*j)%19==4))tint={.13f,.69f,.72f};
            if(next!=8)tri(q,w,e,tint,true);if(j!=0)tri(q,e,t,tint,true);a=na;b=nb;}}
    }
};
using Mesh=MeshBuffer<16000>;
inline Material surface_material(surface::Kind k){switch(k){case surface::Kind::Grass:case surface::Kind::Synthetic:case surface::Kind::Mixed:case surface::Kind::GrassCross:case surface::Kind::GrassDiagonal:case surface::Kind::GrassChecker:case surface::Kind::GrassCircular:case surface::Kind::GrassUniform:return Material::Turf;default:return Material::Dirt;}}
inline float circular_cut(float x,float z,float half_width){float r=root(x*x+z*z)/(half_width*.19f);int band=int(r);float f=r-band;float edge=clamp((f-.82f)/.18f,0,1);float sign=band%2?1.f:-1.f;return .13f*sign*(1-2*edge);}
// Clip each terrain triangle against the interpolated zero contour. No square material tiles.
inline void mixed_triangle(Mesh& m,const V3 (&v)[3],const float (&score)[3],RGB dirt,RGB grass){
 for(int side=0;side<2;++side){V3 poly[6];unsigned n=0;float sign=side?1.f:-1.f;
 for(int i=0;i<3;++i){int j=(i+1)%3;float a=score[i]*sign,b=score[j]*sign;
 if(a>=0)poly[n++]=v[i];
 if((a<0&&b>0)||(a>0&&b<0))poly[n++]=v[i]+(v[j]-v[i])*(a/(a-b));
 }
 for(unsigned i=1;i+1<n;++i)m.tri(poly[0],poly[i],poly[i+1],side?dirt:grass,false,side?Material::Dirt:Material::Turf);
 }
}
inline void build_field(Mesh& m,Field f={},surface::Kind kind=surface::Kind::Dirt){
    m.clear();float l=f.half_length,w=f.half_width; RGB line{.91f,.92f,.79f}, grass{.20f,.25f,.13f};
    auto material=surface_material(kind);auto profile=surface::profile(kind);grass={profile.red*.65f,profile.green*.65f,profile.blue*.65f};
    m.ground(-l-4,-w-4,l+4,w+4,-.03f,grass,material);
    // Broad pools of warm floodlight, worn turf and subtle patchwork, baked once.
    auto turf=[&](int i,int j,surface::Kind local,float cut){auto profile=surface::profile(local);float x=-1+2.f*i/40,z=-1+2.f*j/24;
        unsigned k=unsigned(i+1)*73856093u^unsigned(j+1)*19349663u;k^=k>>13;k*=1274126177u;
        float variation=(float(k&255u)/255-.5f)*.035f;
        if(kind==surface::Kind::GrassCircular)cut=circular_cut(x*l,z*w,w);
        float light=(.92f+cut)-.13f*(x*x+z*z),wear=.035f*clamp((x*x+z*z)-.7f,0,1);
        float ax=x<0?-x:x;float goalWear=clamp(1-(1-ax)*9-z*z*12,0,1);
        float centerWear=clamp(1-(x*x+z*z)*18,0,1);float dirt=.065f*goalWear+.035f*centerWear;
        return RGB{clamp(profile.red*light+variation+wear+dirt,0,1),clamp(profile.green*light+variation-dirt*.35f,0,1),clamp(profile.blue*light+variation*.5f+dirt*.45f,0,1)};
    };
    for(int i=0;i<40;++i)for(int j=0;j<24;++j){float x=-l+2*l*i/40,z=-w+2*w*j/24,dx=2*l/40,dz=2*w/24;
        if(kind==surface::Kind::Mixed){
 V3 a{x,0,z},b{x,0,z+dz},c{x+dx,0,z+dz},d{x+dx,0,z};
 float sa=surface::patch_vertex(i,j),sb=surface::patch_vertex(i,j+1),sc=surface::patch_vertex(i+1,j+1),sd=surface::patch_vertex(i+1,j);
 RGB dirt=turf(i,j,surface::Kind::Dirt,0),grass=turf(i,j,surface::Kind::Grass,0);
 const V3 v1[]={a,b,c},v2[]={a,c,d};const float s1[]={sa,sb,sc},s2[]={sa,sc,sd};
 mixed_triangle(m,v1,s1,dirt,grass);mixed_triangle(m,v2,s2,dirt,grass);continue;
 }
 auto local=surface::cell_kind(kind,i,j);float cut=0;switch(kind){case surface::Kind::Grass:cut=(i/4%2?.045f:-.045f);break;case surface::Kind::GrassCross:cut=(j/4%2?.045f:-.045f);break;case surface::Kind::GrassDiagonal:cut=((i+j)/5%2?.045f:-.045f);break;case surface::Kind::GrassChecker:cut=((i/4+j/4)%2?.045f:-.045f);break;default:break;}
        unsigned at=m.count;m.quad({x,0,z},{x,0,z+dz},{x+dx,0,z+dz},{x+dx,0,z},turf(i,j,local,cut),false,surface_material(local));
        RGB colors[]={turf(i,j,local,cut),turf(i,j+1,local,cut),turf(i+1,j+1,local,cut),turf(i,j,local,cut),turf(i+1,j+1,local,cut),turf(i+1,j,local,cut)};
        if(m.count==at+6)for(unsigned k=0;k<6;++k){m.data[at+k].r=colors[k].r;m.data[at+k].g=colors[k].g;m.data[at+k].b=colors[k].b;}
    }
    constexpr float d=pitch::postRadius*2,y=.008f;auto stripe=[&](float a,float b,float c,float e){m.ground(a,b,c,e,y,line);};
    stripe(-l,-w,-l+d,w);stripe(l-d,-w,l,w);stripe(-l,-w,l,-w+d);stripe(-l,w-d,l,w);stripe(-d*.5f,-w,d*.5f,w);
    m.ring(0,0,pitch::circle+d*.5f,d,y,line);m.ring(0,0,.13f,.13f,y,line);
}
inline void finish_field(Mesh& m,Field f={}){
    float l=f.half_length,w=f.half_width;RGB line{.91f,.92f,.79f};
    for(int i=0;i<2;++i){float sign=i?1.f:-1.f, x=sign*l, inner=sign*(l-pitch::penaltyArea), edge=pitch::goalWidth/2+pitch::penaltyArea,d=pitch::postRadius*2,y=.009f;
        float a=inner<x?inner:x,b=inner>x?inner:x;
        m.ground(a,-edge,b,-edge+d,y,line);m.ground(a,edge-d,b,edge,y,line);m.ground(inner-(i?0:d),-edge,inner+(i?d:0),edge,y,line);
        float inner2=sign*(l-pitch::goalArea), e2=pitch::goalWidth/2+pitch::goalArea;float c=inner2<x?inner2:x,e=inner2>x?inner2:x;
        m.ground(c,-e2,e,-e2+d,y,line);m.ground(c,e2-d,e,e2,y,line);m.ground(inner2-(i?0:d),-e2,inner2+(i?d:0),e2,y,line);
        float spot=sign*(l-pitch::penaltySpot);
        m.ring(spot,0,.11f,.11f,y,line);
        // Short arcs constructed by normalized linear interpolation, no libm.
        auto arc=[&](float cx,float cz,float r,float dx,float dz,float ax,float az,float bx,float bz){
            V3 prev{},prevInner{};
            for(int k=0;k<=32;k++){
                float t=k/32.f,u=ax+(bx-ax)*t,v=az+(bz-az)*t;
                float scale=1/root(u*u+v*v);
                V3 dir{dx*u*scale,0,dz*v*scale},center{cx,y,cz};
                auto outer=center+dir*r,inside=center+dir*(r-d);
                if(k)m.quad(prev,outer,inside,prevInner,line);
                prev=outer;prevInner=inside;
            }
        };
        float u=pitch::penaltyArea-pitch::penaltySpot,v=root(pitch::circle*pitch::circle-u*u);
        arc(spot,0,pitch::circle,-sign,1,u,-v,u,v);
        for(int k=-1;k<=1;k+=2)arc(x,k*w,1,-sign,-float(k),1,0,0,1);
        float goal=pitch::postZ,depth=2.f,back=x+sign*depth,height=pitch::barY;
        m.box({x,height*.5f,-goal},{.055f,height*.5f,.055f},line);m.box({x,height*.5f,goal},{.055f,height*.5f,.055f},line);
        m.box({x,height,0},{.055f,.055f,goal+.055f},line);
        RGB net{.47f,.61f,.53f};
        for(int n=0;n<=12;++n){float z=-goal+2*goal*n/12;m.box({back,height*.5f,z},{.012f,height*.5f,.012f},net);m.box({(x+back)*.5f,height,z},{depth*.5f,.012f,.012f},net);}
        for(int n=0;n<=5;++n){float h=height*n/5;m.box({back,h,0},{.012f,.012f,goal},net);m.box({(x+back)*.5f,h,-goal},{depth*.5f,.012f,.012f},net);m.box({(x+back)*.5f,h,goal},{depth*.5f,.012f,.012f},net);}
    }
}
template<unsigned N> inline void player(MeshBuffer<N>& m,float x,float z,bool blue,bool active,Vec2 facing={1,0},Pose a={},bool keeper=false,bool official=false){
    RGB shirt=keeper?(blue?RGB{.95f,.67f,.15f}:RGB{.65f,.28f,.85f}):blue?RGB{.18f,.55f,.95f}:RGB{.91f,.23f,.20f};
    if(official)shirt={.84f,1,.16f};
    RGB dark{.08f,.12f,.18f}, skin{.77f,.55f,.38f}, socks{.88f,.90f,.88f};
    m.ring(x,z,.48f,.48f,.025f,{.24f,.18f,.12f});
    m.ring(x+.09f,z+.06f,.32f,.32f,.027f,{.19f,.14f,.10f});
    if(active)m.ring(x,z,.72f,.085f,.035f,{1,.85f,.24f});
    unsigned start=m.count;
    // Segment endpoints are rotated in the sagittal plane; no change to collision shape.
    auto limb=[&](float x0,float y0,float x1,float y1,float side,float width,RGB tint){
        float dx=x1-x0,dy=y1-y0,len=root(dx*dx+dy*dy);
        if(len<.001f)return;
        unsigned base=m.count;float cx=x+(x0+x1)*.5f,cy=(y0+y1)*.5f;
        m.box({cx,cy,z+side},{width,len*.5f,width},tint);
        for(unsigned i=base;i<m.count;++i){auto& v=m.data[i];float u=v.x-cx,w=v.y-cy;v.x=cx+u*dy/len+w*dx/len;v.y=cy-u*dx/len+w*dy/len;}
    };
    for(int i=0;i<2;++i){float sign=i?1.f:-1.f,side=sign*.15f,step=sign*a.swing;
        float foot=.22f*step+(i==0?.36f*a.kick:0),lift=.08f*clamp(step,0,1)+(i==0?.20f*a.kick:0);
        limb(0,.61f+a.bob,foot*.48f,.32f+lift*.5f,side,.10f,dark);
        limb(foot*.48f,.32f+lift*.5f,foot,.10f+lift,side,.075f,socks);
        m.box({x+foot+.045f,.065f+lift,z+side},{.145f,.055f,.09f},dark);
        limb(0,.99f+a.bob,-step*.15f,.57f+a.bob,sign*.36f,.08f,shirt);
    }
    m.box({x,.82f+a.bob,z},{.22f,.28f,.28f},shirt);
    m.box({x,.55f+a.bob,z},{.19f,.11f,.24f},dark);
    m.sphere({x,1.32f+a.bob,z},.20f,skin,false,true);
    m.box({x+.19f,1.30f+a.bob,z},{.065f,.045f,.07f},skin);
    for(unsigned i=start;i<m.count;++i){auto& v=m.data[i];float dx=v.x-x,dz=v.z-z;v.x=x+dx*float(facing.x)-dz*float(facing.z);v.z=z+dx*float(facing.z)+dz*float(facing.x);}
}
template<unsigned N> inline void build_dynamic(MeshBuffer<N>& m,float x,float z,Field f={},const physics::Ball* ball=nullptr,double alpha=1,bool show_trail=true,Vec2 facing={1,0},Vec2 velocity={},bool debug=false,bool controlled=false,const gameplay::Duel* duel=nullptr,const gameplay::Team* team=nullptr,const State* active_state=nullptr,void (*model)(MeshBuffer<N>&,float,float,bool,bool,Vec2,Pose,bool)=nullptr,const Mat4* view=nullptr){
    const auto position=ball?ball->interpolated(alpha):physics::V3{2,physics::Ball::radius,0};
    const auto visual=ball_presentation({float(position.x),float(position.y),float(position.z)},view);
    auto actor=[&](MeshBuffer<N>& out,float px,float pz,bool blue,bool active,Vec2 dir,Pose pose={},bool keeper=false){if(ball){float dx=float(position.x)-px,dz=float(position.z)-pz;pose.ballTarget={dx*float(dir.x)+dz*float(dir.z),float(position.y),-dx*float(dir.z)+dz*float(dir.x)};pose.hasBallTarget=true;pose.ballWorld=visual.center;pose.ballVisualRadius=visual.radius;}if(model)model(out,px,pz,blue,active,dir,pose,keeper);else if constexpr(N==16000)player(out,px,pz,blue,active,dir,pose,keeper);};
    m.clear();auto activeMotion=active_state?pose(*active_state,alpha):Pose{};activeMotion.carrying=controlled;if(controlled&&activeMotion.ballMotion==BallMotion::None&&((team&&team->enabled&&team->shield)||(duel&&duel->enabled&&duel->shield))){activeMotion.ballMotion=BallMotion::Shield;activeMotion.ballElapsed=activeMotion.clock;activeMotion.ballLeft=ball&&(-facing.z*(ball->position.x-x)+facing.x*(ball->position.z-z)>0);}activeMotion.lateralSpeed=float(-facing.z*velocity.x+facing.x*velocity.z);activeMotion.actorId=team&&team->enabled?unsigned(team->active):22;actor(m,x,z,true,true,facing,activeMotion,team&&team->enabled&&team->keeper(team->active));
    if(controlled)m.ring(x,z,.61f,.055f,.043f,{.25f,1,.45f});
    if(team&&team->enabled){
        for(int i=0;i<gameplay::Team::count;++i)if(!team->dismissed[i]&&i!=team->active){
            auto p=team->position(i,alpha);auto motion=pose(team->players[i],alpha);motion.actorId=unsigned(i);motion.carrying=team->owner==i;auto dir=team->facing(i,alpha);motion.lateralSpeed=float(-dir.z*team->players[i].velocity.x+dir.x*team->players[i].velocity.z);if(active_state)motion.clock=activeMotion.clock;actor(m,float(p.x),float(p.z),i<gameplay::Team::per_side,false,team->facing(i,alpha),motion,team->keeper(i));
            if(i==team->owner)m.ring(float(p.x),float(p.z),.62f,.055f,.043f,i<gameplay::Team::per_side?RGB{.25f,1,.45f}:RGB{1,.42f,.24f});
            if(i==team->receiver)m.ring(float(p.x),float(p.z),.65f,.035f,.04f,{.75f,.85f,1});
            if(debug)m.ring(float(p.x),float(p.z),float(PlayerController::radius),.025f,.043f,{.2f,.95f,1});
        }
        if(team->shield&&controlled)m.ring(x,z,.85f,.045f,.045f,{.35f,.85f,1});
    }else if(duel&&duel->enabled){
        auto p=duel->position(alpha);auto motion=pose(duel->rival,alpha);motion.actorId=23;motion.carrying=duel->rival_has_ball;motion.clock=activeMotion.clock;actor(m,float(p.x),float(p.z),false,false,duel->facing(alpha),motion);
        m.ring(float(p.x),float(p.z),.70f,.065f,.04f,duel->rival_has_ball?RGB{1,.42f,.24f}:RGB{.95f,.27f,.23f});
        if(duel->shield&&controlled)m.ring(x,z,.85f,.045f,.045f,{.35f,.85f,1});
        if(debug)m.ring(float(p.x),float(p.z),float(PlayerController::radius),.025f,.043f,{.2f,.95f,1});
    }else for(int i=0;i<9;++i){
        auto a=static_actor(i,f.half_length,f.half_width);
        Pose idle{};
        // Reserve slot 22 for the controlled player and 23 for the duel
        // opponent. Static actors must never overwrite their gait history.
        idle.actorId=unsigned(i<4?i:i+1);
        actor(m,float(a.position.x),float(a.position.z),a.blue,false,
              a.blue?Vec2{1,0}:Vec2{-1,0},idle);
    }
    float fx=float(facing.x),fz=float(facing.z);
    m.tri({x+fx*1.02f,.04f,z+fz*1.02f},{x+fx*.72f-fz*.17f,.04f,z+fz*.72f+fx*.17f},{x+fx*.72f+fz*.17f,.04f,z+fz*.72f-fx*.17f},{1,.85f,.24f});
    if(debug){
        m.ring(x,z,float(PlayerController::radius),.025f,.04f,{.2f,.95f,1});
        if((!duel||!duel->enabled)&&(!team||!team->enabled))for(int i=0;i<9;++i){auto a=static_actor(i,f.half_length,f.half_width);m.ring(float(a.position.x),float(a.position.z),float(PlayerController::radius),.025f,.04f,{.2f,.95f,1});}
        float vx=float(velocity.x)*.20f,vz=float(velocity.z)*.20f;auto n=unit(Vec2{velocity.x,velocity.z});
        float px=float(-n.z)*.035f,pz=float(n.x)*.035f;
        m.quad({x+px,.07f,z+pz},{x-px,.07f,z-pz},{x+vx-px,.07f,z+vz-pz},{x+vx+px,.07f,z+vz+pz},{.25f,.85f,1});
    }
    const float bx=visual.center.x,bz=visual.center.z;
    m.ring(bx,bz,.23f,.23f,.03f,{.065f,.24f,.14f});
    if(ball&&show_trail)for(unsigned i=0;i<ball->trail_count;++i){auto q=ball->trail_at(i);float a=float(q.x),b=float(q.y),c=float(q.z),r=.045f;
        m.quad({a-r,b,c},{a,b+r,c},{a+r,b,c},{a,b-r,c},{.98f,.72f,.20f});
        m.quad({a,b,c-r},{a,b+r,c},{a,b,c+r},{a,b-r,c},{.98f,.72f,.20f});
    }
    const auto rotation=ball?ball->visual_rotation(alpha):physics::BallRotation{};
    m.sphere(visual.center,visual.radius,{.98f,.98f,.94f},true,false,&rotation);
}
}
