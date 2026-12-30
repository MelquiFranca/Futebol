#pragma once
#include "core/pitch.hpp"
// Pure C++, no physics engine or platform dependencies. SI units, Y up.
namespace futebol::physics {
struct V3 { double x{},y{},z{}; };
inline V3 operator+(V3 a,V3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V3 operator-(V3 a,V3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V3 operator*(V3 a,double s){return {a.x*s,a.y*s,a.z*s};}
inline double dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline double bound(double v,double lo,double hi){return !(v>=lo)?lo:v>hi?hi:v;}
inline double absolute(double v){return v<0?-v:v;}
inline double length(V3 a){
    double m=absolute(a.x);if(absolute(a.y)>m)m=absolute(a.y);if(absolute(a.z)>m)m=absolute(a.z);
    if(!(m>0))return 0;
    V3 b=a*(1/m);double n=dot(b,b),r=n;for(int i=0;i<7;++i)r=(r+n/r)*.5;
    return m*r;
}
inline V3 normalized(V3 a){double n=length(a);return n>1e-12?a*(1/n):V3{};}
struct BallConfig {
    double gravity=9.81, restitution=.50, rolling=.90, drag=.015, magnus=.002, spin_decay=.45;
    double post_restitution=.72;
    double ground_friction=.23;
};
struct Capsule { V3 a,b; double radius; };
// Presentation orientation. It never changes collision size, spin forces
// or any other part of the trajectory.
struct BallRotation {
    double x{},y{},z{},w{1};
    BallRotation normalized()const{
        const double square=x*x+y*y+z*z+w*w;
        double norm=1;
        for(int i=0;i<6;++i)norm=(norm+square/norm)*.5;
        return norm>1e-6?BallRotation{x/norm,y/norm,z/norm,w/norm}:BallRotation{};
    }
    BallRotation operator*(BallRotation b)const{
        return {w*b.x+x*b.w+y*b.z-z*b.y,w*b.y-x*b.z+y*b.w+z*b.x,
                w*b.z+x*b.y-y*b.x+z*b.w,w*b.w-x*b.x-y*b.y-z*b.z};
    }
    V3 rotate(V3 v)const{
        const V3 axis{x,y,z};
        const V3 t=cross(axis,v)*2;
        return v+t*w+cross(axis,t);
    }
    static BallRotation from_step(V3 radians){
        const double angle=length(radians);
        if(angle<1e-9)return {};
        // A fixed step stays below a half revolution. The polynomials keep
        // the native and freestanding WebAssembly paths identical.
        const double half=bound(angle*.5,0,1.55),h2=half*half;
        const double sine=half*(1-h2*(1./6-h2*(1./120-h2/5040)));
        const double cosine=1-h2*(1./2-h2*(1./24-h2*(1./720-h2/40320)));
        const V3 axis=radians*(sine/angle);
        return BallRotation{axis.x,axis.y,axis.z,cosine}.normalized();
    }
    static BallRotation interpolate(BallRotation a,BallRotation b,double t){
        if(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w<0)b={-b.x,-b.y,-b.z,-b.w};
        return BallRotation{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,
                            a.z+(b.z-a.z)*t,a.w+(b.w-a.w)*t}.normalized();
    }
};
struct Ball {
    static constexpr double mass=pitch::ballMass,radius=pitch::ballRadius;
    static constexpr unsigned trail_capacity=48;
    V3 position{2,radius,0}, previous{2,radius,0},velocity{},spin{};
    BallConfig config{};
    // Ratios for local patches, applied independently of laboratory sliders.
    double rolling_scale=1,bounce_scale=1,friction_scale=1;
    BallRotation rotation{},previous_rotation{};
    V3 trail[trail_capacity]{{2,radius,0}};
    unsigned trail_count=1,trail_head=1,trail_tick=0,contacts=0;
    bool grounded=true;
    int last_body_hit=-1;
    unsigned dribble_serial=0;
    unsigned launch_serial=0,impact_serial=0,ground_serial=0;
    V3 ground_point{};double ground_speed=0;
    void configure(BallConfig c){
        config={bound(c.gravity,0,20),bound(c.restitution,0,.95),bound(c.rolling,0,5),bound(c.drag,0,.1),bound(c.magnus,0,.02),bound(c.spin_decay,0,5),bound(c.post_restitution,0,.95),bound(c.ground_friction,0,1)};
    }
    void reset(V3 p={2,radius,0}){
        position={bound(p.x,-80,80),bound(p.y,radius,50),bound(p.z,-80,80)};previous=position;velocity={};spin={};rotation=previous_rotation={};last_body_hit=-1;
        grounded=position.y<=radius+1e-7;trail_count=trail_head=trail_tick=contacts=dribble_serial=0;sample();
    }
    // Impulse (N s), angular velocity (rad/s). Cap diagnostic launch speeds.
    void impulse(V3 j,V3 omega){
        j={bound(j.x,-17.2,17.2),bound(j.y,-17.2,17.2),bound(j.z,-17.2,17.2)};
        velocity=velocity+j*(1/mass);double v=length(velocity);if(v>40)velocity=velocity*(40/v);
        spin={bound(omega.x,-100,100),bound(omega.y,-100,100),bound(omega.z,-100,100)};
        if(velocity.y>.05)grounded=false;
        trail_count=trail_head=trail_tick=0;sample();
    }
    void launch(V3 speed,V3 omega){
        ++launch_serial;velocity={};impulse(speed*mass,omega);
    }
    void kick(V3 speed){
        // A low strike rolls forward. Contact beneath the centre imparts backspin.
        const double horizontal=length({speed.x,0,speed.z});
        const double loft=bound(speed.y/(horizontal+.001),0,1);
        const double rate=bound(horizontal*(.48-1.6*loft)/radius,-45,65);
        const double factor=horizontal>0?rate/horizontal:0;
        launch(speed,{speed.z*factor,0,-speed.x*factor});
    }
    V3 interpolated(double a)const{return previous+(position-previous)*bound(a,0,1);}
    BallRotation visual_rotation(double a)const{
        return BallRotation::interpolate(previous_rotation,rotation,bound(a,0,1));
    }
    void sample(){trail[trail_head]=position;trail_head=(trail_head+1)%trail_capacity;if(trail_count<trail_capacity)++trail_count;}
    V3 trail_at(unsigned i)const{return trail[(trail_head+trail_capacity-trail_count+i)%trail_capacity];}
    static V3 closest(V3 p,Capsule c){V3 ab=c.b-c.a;double den=dot(ab,ab);return c.a+ab*(den>0?bound(dot(p-c.a,ab)/den,0,1):0);}
    // Conservative advancement: distance to a capsule is 1-Lipschitz.
    // Return earliest contact along a linear swept segment, including initial overlap.
    static bool sweep(V3 p,V3 v,double max_time,Capsule c,double& time,V3& normal){
        double speed=length(v),t=0,R=radius+c.radius;
        if(speed<1e-10)return false;
        for(int k=0;k<32;++k){
            V3 q=p+v*t, delta=q-closest(q,c);double d=length(delta),gap=d-R;
            if(gap<=1e-5){
                normal=d>1e-9?delta*(1/d):normalized(v)*-1;
                if(dot(v,normal)>=0&&gap>=-1e-5)return false;
                time=t;return true;
            }
            t+=gap/speed;if(t>max_time)return false;
        }
        return false;
    }
    static V3 after_contact(V3 incoming,V3 normal,double restitution,double friction){
        const double normalSpeed=dot(incoming,normal);
        if(normalSpeed>=0)return incoming;
        const V3 tangent=incoming-normal*normalSpeed;
        const double tangentSpeed=length(tangent);
        // Coulomb friction is limited by the normal impulse. Grazing
        // contacts lose less sideways speed than head-on impacts.
        const double loss=friction*(1+restitution)*(-normalSpeed);
        const double retained=tangentSpeed>1e-9?bound(1-loss/tangentSpeed,0,1):0;
        return tangent*retained-normal*(normalSpeed*restitution);
    }
    void step(double dt,double half_length=pitch::halfLength,double half_width=pitch::halfWidth,const Capsule* bodies=nullptr,int body_count=0){
        if(!(dt>0&&dt<=.05))return;
        previous=position;previous_rotation=rotation;last_body_hit=-1;
        const bool onGround=grounded&&position.y<=radius+1e-6&&velocity.y<=.05;
        if(onGround){
            position.y=radius;
            velocity.y=0;
            const double speed=length(velocity);
            // Rolling resistance is dissipative and clamps to rest.
            const double removed=config.rolling*rolling_scale*dt;
            velocity=velocity*(speed>.025?bound(1-removed/speed,0,1):0);
        }else grounded=false;

        // Integrate quadratic drag along the velocity. The rational form
        // cannot reverse the ball or add kinetic energy on a large step.
        double speed=length(velocity);
        velocity=velocity*(1/(1+config.drag*speed*dt));
        if(onGround&&spin.y!=0){
            // Residual sidespin bends a rolling pass less than a lofted strike.
            const auto lateral=cross(V3{0,spin.y,0},velocity);
            const auto curved=velocity+lateral*(.45*config.magnus*dt);
            if(length(curved)>1e-9)velocity=curved*(length(velocity)/length(curved));
        }
        if(!onGround){
            speed=length(velocity);
            const auto curved=velocity+cross(spin,velocity)*(config.magnus*dt);
            const double curvedSpeed=length(curved);
            if(curvedSpeed>1e-9)velocity=curved*(speed/curvedSpeed);
            velocity.y-=config.gravity*dt;
        }
        speed=length(velocity);
        if(speed>50){velocity=velocity*(50/speed);speed=50;}
        spin=spin*bound(1-(config.spin_decay+(onGround?1.6:0))*dt,0,1);
        // Match the visible goal: two posts and one crossbar per end.
        const double half_goal=pitch::postZ, height=pitch::barY, post_radius=pitch::postRadius;
        Capsule goals[6]{};
        for(int i=0;i<2;++i){double x=i?half_length:-half_length;int b=i*3;
            goals[b]={{x,0,-half_goal},{x,height,-half_goal},post_radius};
            goals[b+1]={{x,0,half_goal},{x,height,half_goal},post_radius};
            goals[b+2]={{x,height,-half_goal},{x,height,half_goal},post_radius};
        }
        double remaining=dt;
        for(int iteration=0;iteration<6&&remaining>1e-8;++iteration){
            double hit=remaining;V3 normal{};int collider=-1;
            if(velocity.y<0){double t=(radius-position.y)/velocity.y;if(t<0)t=0;if(t<=hit){hit=t;normal={0,1,0};collider=6;}}
            // Skip distant capsules before running continuous collision detection.
            for(int i=0;i<6;++i){if(absolute(position.x-goals[i].a.x)>radius+post_radius+absolute(velocity.x)*remaining+.001)continue;
                double t;V3 n;if(sweep(position,velocity,hit,goals[i],t,n)){hit=t;normal=n;collider=i;}
            }
            for(int i=0;i<body_count;++i){
                double reach=radius+bodies[i].radius+speed*remaining+.001;
                if(absolute(position.x-bodies[i].a.x)>reach||absolute(position.z-bodies[i].a.z)>reach)continue;
                double t;V3 n;if(sweep(position,velocity,hit,bodies[i],t,n)){hit=t;normal=n;collider=7+i;}
            }
            position=position+velocity*hit;remaining-=hit;
            if(collider<0)break;
            ++contacts;double vn=dot(velocity,normal);if(vn<-.8)++impact_serial;if(collider>6&&vn<0)last_body_hit=collider-7;
            if(collider==6){
                if(vn<-.8){++ground_serial;ground_point=position;ground_speed=-vn;}
                position.y=radius;
                velocity=after_contact(velocity,normal,bound(config.restitution*bounce_scale,0,.95),
                                       bound(config.ground_friction*friction_scale,0,1));
                if(velocity.y<.30){velocity.y=0;grounded=true;}else grounded=false;
            }else{
                // Resolve penetration, then reflect only the approaching normal component.
                const Capsule c=collider>6?bodies[collider-7]:goals[collider];
                V3 q=closest(position,c);position=q+normal*(radius+c.radius+.0001);
                velocity=after_contact(velocity,normal,collider>6?.35:config.post_restitution,collider>6?.36:.19);
                if(velocity.y>.05)grounded=false;
            }
        }
        if(position.y<radius){position.y=radius;if(velocity.y<0)velocity.y=0;grounded=true;}
        if(absolute(position.x)>80||absolute(position.z)>80||position.y>50){reset();return;}
        if(grounded&&length({velocity.x,0,velocity.z})<.025){velocity={};spin={};}
        const auto travel=position-previous;
        const V3 angular=grounded?V3{travel.z/radius,spin.y*dt,-travel.x/radius}:spin*dt;
        rotation=(BallRotation::from_step(angular)*rotation).normalized();
        if(++trail_tick>=6){trail_tick=0;if(trail_count==0||length(position-trail_at(trail_count-1))>.06)sample();}
    }
};
}
