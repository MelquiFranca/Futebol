#pragma once
#include "gameplay/football/ball_control.hpp"
namespace futebol::gameplay {
enum class Possession : unsigned { Free, Controlled, Goal, Out };
enum class Action : unsigned { None, Pass, ShootBegin, ShootRelease, Lob, Cancel };
enum class Event : unsigned { None, Control, Pass, Shot, Lob, Lost, Goal, Out, Miss };
struct SandboxConfig {
    double control_radius=.95, control_speed=5.5, dribble_offset=.68, dribble_gain=10, sprint_offset=.28;
    double possession_speed=.88, pass_assist=.75, shot_max=29, lob_speed=17;
};
class Sandbox {
public:
    bool enabled=false;
    SandboxConfig config{};
    Possession possession=Possession::Free;
    Event event=Event::None;
    unsigned goals=0,outs=0,passes=0,shots=0,controls=0,losses=0;
    unsigned lock=0,buffer=0,charge_ticks=0;
    bool charging=false,aim_ready=false;
    Vec2 pending_aim{};
    unsigned command_ticks=0,last_latency=0;
    Action pending=Action::None;
    double power=0,last_power=0;
    void configure(SandboxConfig c){
        config={clamp_value(c.control_radius,.6,1.5),clamp_value(c.control_speed,1,12),
            clamp_value(c.dribble_offset,.5,1),clamp_value(c.dribble_gain,3,20),
            clamp_value(c.sprint_offset,0,.5),clamp_value(c.possession_speed,.5,1),
            clamp_value(c.pass_assist,0,1),clamp_value(c.shot_max,15,40),clamp_value(c.lob_speed,10,25)};
    }
    bool controlled()const{return possession==Possession::Controlled;}
    bool terminal()const{return possession==Possession::Goal||possession==Possession::Out;}
    void clear_pending(){pending=Action::None;buffer=0;aim_ready=false;pending_aim={};command_ticks=0;}
    void cancel(){charging=false;charge_ticks=0;power=0;clear_pending();}
    void reset(physics::Ball& ball,bool keep_score=false){
        possession=Possession::Free;event=Event::None;lock=0;cancel();last_power=0;last_latency=0;
        if(!keep_score)goals=outs=passes=shots=controls=losses=0;
        if(enabled)ball.reset({.80,physics::Ball::radius,0});
    }
    void command(Action action){
        if(action==Action::Cancel){cancel();return;}
        if(!enabled||terminal())return;
        if(action==Action::ShootBegin){if(!charging){charging=true;charge_ticks=0;power=0;}return;}
        if(action==Action::ShootRelease){if(!charging)return;last_power=clamp_value(power,.12,1);charging=false;charge_ticks=0;power=0;}
        if(action==Action::Pass||action==Action::Lob||action==Action::ShootRelease){clear_pending();pending=action;buffer=24;}
    }
    void sample_aim(Input in,Vec2 facing){
        if(pending!=Action::None&&!aim_ready){pending_aim=control::aim(in,facing);aim_ready=true;}
    }
    Vec2 action_aim(Vec2 fallback)const{return aim_ready&&magnitude(pending_aim)>.5?pending_aim:fallback;}
    void finish_action(){last_latency=command_ticks;clear_pending();}
    void age_pending(){if(buffer){++command_ticks;if(!--buffer){clear_pending();event=Event::Miss;}}}
    void charge_tick(){if(charging){if(charge_ticks<108)++charge_ticks;power=double(charge_ticks)/108;}}
    static Vec2 flat(physics::V3 a){return {a.x,a.z};}
    static physics::V3 xyz(Vec2 a,double y=0){return {a.x,y,a.z};}
    bool can_control(const State& p,const physics::Ball& b)const{
        Vec2 d=flat(b.position)-p.position;
        return !lock&&b.position.y<=.38&&physics::absolute(b.velocity.y)<=2.5
            &&magnitude(d)<=config.control_radius
            &&magnitude(flat(b.velocity)-p.velocity)<=config.control_speed
            &&(magnitude(d)<.42||dot(unit(d),p.facing)>-.45);
    }
    Vec2 pass_direction(const State& p,const Config& field,Vec2 aim)const{
        Vec2 dir=aim,best{};double score=0;if(!field.static_roster)return dir;
        for(int i=0;i<4;++i){
            Vec2 d=static_actor(i,field.half_length,field.half_width).position-p.position;
            double m=magnitude(d);if(m<2||m>25)continue;
            Vec2 n=d*(1/m);double alignment=dot(n,dir);
            if(alignment<.72)continue;
            double s=alignment-.012*m;if(s>score){score=s;best=n;}
        }
        return score>0?control::blend(dir,best,config.pass_assist):dir;
    }
    void kick(const State& p,physics::Ball& b,const Config& field,Action a){
        Vec2 dir=action_aim(p.facing);double speed=0,vertical=0,spin=0;
        if(a==Action::Pass){dir=pass_direction(p,field,dir);speed=12;vertical=.1;++passes;event=Event::Pass;}
        else if(a==Action::Lob){dir=pass_direction(p,field,dir);speed=config.lob_speed*.8;vertical=config.lob_speed*.6;spin=-12;++passes;event=Event::Lob;}
        else{speed=(10+(config.shot_max-10)*last_power)*.94;vertical=(10+(config.shot_max-10)*last_power)*.342;++shots;event=Event::Shot;}
        // A kick changes velocity at the actual ball position; never teleports it.
        b.launch(xyz(dir*speed,vertical),{0,spin,0});possession=Possession::Free;lock=36;finish_action();
    }
    void lose(physics::Ball& b,Vec2 away){
        possession=Possession::Free;event=Event::Lost;++losses;lock=48;
        if(magnitude(away)>.1)b.velocity=b.velocity+xyz(unit(away)*2);
    }
    void before(const State& p,physics::Ball& b,const Config& field,Input in,double dt=1./120){
        if(!enabled||terminal())return;
        if(lock)--lock;
        sample_aim(in,p.facing);charge_tick();
        if(!controlled()&&can_control(p,b)){
            possession=Possession::Controlled;event=Event::Control;++controls;control::cushion(p,b);
        }
        if(controlled()){
            Vec2 d=flat(b.position)-p.position;
            if(magnitude(d)>1.65||b.position.y>.45){lose(b,{});}
            else{
                for(int i=4;field.static_roster&&i<9;++i){Vec2 rival=static_actor(i,field.half_length,field.half_width).position;
                    if(magnitude(rival-p.position)<1.12&&magnitude(rival-flat(b.position))<.80){lose(b,flat(b.position)-rival);break;}
                }
            }
        }
        if(controlled()&&pending!=Action::None){kick(p,b,field,pending);return;}
        age_pending();
        if(controlled()){
            double pace=magnitude(p.velocity);
            double offset=config.dribble_offset+(in.sprint?config.sprint_offset*clamp_value(pace/8,0,1):0);
            control::dribble(p,b,field,offset,config.dribble_gain,dt);
        }
    }
    void after(physics::Ball& b,const Config& field){
        if(!enabled||terminal())return;
        const double end=field.half_length+physics::Ball::radius,side=field.half_width+physics::Ball::radius;
        bool crossX=physics::absolute(b.position.x)>=end,crossZ=physics::absolute(b.position.z)>=side;
        if(!crossX&&!crossZ)return;
        double tx=2,tz=2;
        if(crossX){double plane=b.position.x>=0?end:-end,dx=b.position.x-b.previous.x;tx=physics::absolute(dx)>1e-10?clamp_value((plane-b.previous.x)/dx,0,1):0;}
        if(crossZ){double plane=b.position.z>=0?side:-side,dz=b.position.z-b.previous.z;tz=physics::absolute(dz)>1e-10?clamp_value((plane-b.previous.z)/dz,0,1):0;}
        auto p=b.previous+(b.position-b.previous)*(tx<tz?tx:tz);
        bool goal=tx<=tz&&physics::absolute(p.z)+physics::Ball::radius<=field.half_width*.25-.055&&p.y+physics::Ball::radius<=2-.055;
        possession=goal?Possession::Goal:Possession::Out;event=goal?Event::Goal:Event::Out;
        if(goal)++goals;else ++outs;
        cancel();b.position=p;b.previous=p;b.velocity={};b.spin={};
    }
};
}
