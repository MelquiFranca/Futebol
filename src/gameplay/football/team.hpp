#pragma once
#include "gameplay/football/formation11.hpp"
namespace futebol::gameplay {
// All 22 players use the same kinematic controller. Blue attacks +X.
enum class Formation : unsigned { Balanced, Attacking, Defensive };
enum class TeamRole : unsigned { Keeper, Back, Wide, Forward };
class Team {
public:
 static constexpr int per_side=Formation11::per_side, count=2*per_side, striker=9;
 bool enabled=false,auto_select=true,shield=false;
 Formation formation=Formation::Balanced;
 TacticalPlan plans[2]{};
 Vec2 anchor_offsets[count]{}; // Fractions of field dimensions in team attacking coordinates.
 State players[count]{};
 Physique bodies[count]{};
 Strike attempts[count]{};
 int curve_command=0;
 double tackle_range(int challenger,int carrier,double base)const{
    const auto& attacker=bodies[challenger];
    const auto& defender=bodies[carrier];
    Vec2 toward=unit(players[carrier].position-players[challenger].position);
    double closing=dot(players[challenger].velocity-players[carrier].velocity,toward);
    double leverage=attacker.resistance()/defender.resistance()-1;
    return base+clamp_value(.25*leverage+.018*closing+.18*(attacker.legs-1),-.16,.16);
 }
 constexpr Team(){
  for(int i=0;i<count;i++)bodies[i].height=i%per_side==0?1.91:1.71+.016*(i%per_side);
 }
 bool dismissed[count]{};
 int keeper_id[2]={0,per_side};
 bool keeper(int i)const{return i==keeper_id[side(i)];}
 int remaining(int team)const{
    int n=0;
    for(int i=team*per_side;i<(team+1)*per_side;i++)if(!dismissed[i])++n;
    return n;
 }
 void dismiss(int i){
    dismissed[i]=true;
    attempts[i]={};players[i].velocity={};
    if(i==owner)owner=-1;
    if(i==receiver)receiver=-1;
    if(keeper(i))keeper_id[side(i)]=nearest(side(i),players[i].position);
    if(i==active)select(nearest(0,players[i].position));
    decision=0;
 }
 int active=striker,owner=-1,receiver=-1,last_passer=-1,last_touch=-1;
 int release_player=-1;unsigned release_ticks=0;
 unsigned pass_ticks=0;
 unsigned lock=0,decision=0,tackle_buffer=0,tackle_cooldown=0,ai_cooldown=0;
 unsigned blue_goals=0,red_goals=0,completed=0,interceptions=0,saves=0,switches=0,tackles=0;
 unsigned passes_by_side[2]{},shots_by_side[2]{},completed_by_side[2]{},saves_by_side[2]{};
 Vec2 targets[count]{};
 static int side(int i){return i<per_side?0:1;}
 static double direction(int i){return i<per_side?1:-1;}
 static TeamRole role(int i){int j=i%per_side;return j==0?TeamRole::Keeper:j<=4?TeamRole::Back:j>=8?TeamRole::Forward:TeamRole::Wide;}
 static Vec2 flat(physics::V3 p){return {p.x,p.z};}
 void configure_tactics(int team,TacticalPlan plan){
    if(team<0||team>1)return;
    plan.normalize();plans[team]=plan;decision=0;
 }
 PositionRole position_role(int i)const{return keeper(i)?PositionRole::Keeper:Formation11::role(i%per_side,plans[side(i)].shape);}
 Vec2 home(int i,const Config& c)const{
    int slot=i%per_side;
    const auto& plan=plans[side(i)];
    Vec2 anchor=Formation11::home(slot,side(i)!=0,c,plan.shape);
    if(slot){
        anchor.x+=direction(i)*c.half_length*.18*plan.depth;
        anchor.z*=plan.width;
    }
    if(slot&&formation!=Formation::Balanced)
        anchor.x+=direction(i)*c.half_length*(formation==Formation::Attacking?.15:-.15);
    anchor.x+=direction(i)*anchor_offsets[i].x*c.half_length;
    anchor.z+=direction(i)*anchor_offsets[i].z*c.half_width;
    anchor.x=clamp_value(anchor.x,-c.half_length+.5,c.half_length-.5);
    anchor.z=clamp_value(anchor.z,-c.half_width+.5,c.half_width-.5);
    return anchor;
 }
 void reset(const Config& c,physics::Ball& b,bool keep=false){
    for(auto& a:attempts)a={};
    if(!keep){
        for(auto& absent:dismissed)absent=false;
        keeper_id[0]=0;keeper_id[1]=per_side;
    }
    active=striker;owner=receiver=last_passer=last_touch=-1;lock=decision=tackle_buffer=tackle_cooldown=ai_cooldown=0;shield=false;release_player=-1;release_ticks=0;pass_ticks=0;
    for(int i=0;i<count;++i){players[i]={};players[i].position=players[i].previous=home(i,c);
        if(i==striker)players[i].position=players[i].previous={-1.2,0};
        if(i==per_side+striker)players[i].position=players[i].previous={3,0};
        players[i].facing=players[i].previous_facing={direction(i),0};targets[i]=players[i].position;}
    if(dismissed[active])active=nearest(0,{});
    if(!keep){blue_goals=red_goals=completed=interceptions=saves=switches=tackles=0;for(int i=0;i<2;++i)passes_by_side[i]=shots_by_side[i]=completed_by_side[i]=saves_by_side[i]=0;}
    if(enabled)b.reset({-.52,physics::Ball::radius,0});
 }
 void cancel(){for(auto& a:attempts)a={};shield=false;tackle_buffer=0;}
 void tackle(){if(!players[active].recovery_ticks&&!tackle_cooldown&&!tackle_buffer)tackle_buffer=12;}
 void select(int id){if(id>=0&&id<per_side&&!dismissed[id]&&id!=active){active=id;++switches;}}
 void switch_player(const physics::Ball& b){
    if(owner>=0&&owner<per_side){select(owner);return;}
    int best=-1;double distance=1e9;
    for(int i=1;i<per_side;++i)if(!dismissed[i]&&!keeper(i)&&i!=active){double d=magnitude(players[i].position-flat(b.position));if(d<distance){distance=d;best=i;}}
    select(best);
 }
 int nearest(int team,Vec2 p,bool keeper=false)const{
    int best=keeper_id[team];double distance=1e9;
    for(int i=team*per_side;i<(team+1)*per_side;++i){if(dismissed[i]||(!keeper&&this->keeper(i)))continue;double d=magnitude(players[i].position-p);if(d<distance){best=i;distance=d;}}
    return best;
 }
 void plan(const physics::Ball& b,const Config& c){
    Vec2 bp=flat(b.position),prediction=bp+flat(b.velocity)*.25;
    for(int t=0;t<2;++t){
        const auto& tactic=plans[t];
        int first=t*per_side,chaser=nearest(t,prediction);
        // Only one primary presser; a second player covers the passing lane, not the ball.
        int cover=-1;double cover_dist=1e9;
        const bool attack=owner>=0&&side(owner)==t;
        const bool receiving=owner<0&&receiver>=0&&side(receiver)==t;
        const double sign=t?-1:1;
        for(int i=first+1;i<first+per_side;++i){
            if(dismissed[i]||i==chaser||i==receiver||(t==0&&i==active))continue;
            auto r=position_role(i);
            if(r!=PositionRole::Holding&&r!=PositionRole::Midfield&&r!=PositionRole::CentreBack)continue;
            double d=magnitude(players[i].position-prediction);
            if(d<cover_dist){cover_dist=d;cover=i;}
        }
        for(int i=first;i<first+per_side;++i){
            if(dismissed[i])continue;
            Vec2 h=home(i,c);auto r=position_role(i);
            if(keeper(i)){
                targets[i]={-sign*c.half_length*.90,clamp_value(bp.z*.40,-c.half_width*.21,c.half_width*.21)};
                if(owner<0&&sign*bp.x<-c.half_length*.73&&magnitude(bp-players[i].position)<4)targets[i]=prediction;
            }else if(owner==i){targets[i]={sign*c.half_length*.85,clamp_value(-bp.z*.15,-3,3)};}
            else if(receiver==i&&owner<0){targets[i]=prediction;}
            else if(!attack&&!receiving&&i==chaser){
                // A low block closes only nearby balls; loose balls still have a designated chaser.
                double range=10+35*tactic.pressure;
                targets[i]=(owner<0||magnitude(players[i].position-prediction)<range)?prediction:
                    h+control::limited(prediction-h,range*.4);
            }else{
                double shift=clamp_value(bp.x*(.20+.14*tactic.transition),-c.half_length*.24,c.half_length*.24);
                double advance=attack?1.6+4*(tactic.transition-.5):receiving?.8:0;
                double lateral=bp.z*(.12+.12*tactic.compactness);
                targets[i]={h.x+shift+sign*advance,h.z+lateral};
                if(attack||receiving){
                    // Hold a central outlet, let wide players stretch the block and stagger forward runs.
                    if(r==PositionRole::Holding)targets[i].x-=sign*2;
                    if(r==PositionRole::Wing)targets[i].z+= (h.z<0?-1:1)*c.half_width*.08*tactic.width;
                    if(r==PositionRole::Striker)targets[i].x+=sign*2*tactic.transition;
                    if(r==PositionRole::Fullback)targets[i].x+=sign*3*tactic.transition;
                }else{
                    targets[i].z=h.z*(1-.38*tactic.compactness)+lateral;
                    targets[i].x-=sign*3*tactic.compactness;
                    if(i==cover&&magnitude(players[i].position-prediction)<12+20*tactic.pressure){
                        Vec2 screen=prediction+Vec2{-sign*(3+3*(1-tactic.pressure)),0};
                        targets[i]=targets[i]+control::limited(screen-targets[i],4+8*tactic.pressure);
                    }
                }
                // Centre backs protect depth; fullbacks can overlap when the side has possession.
                if(r==PositionRole::CentreBack||(!attack&&r==PositionRole::Fullback))
                    if(sign*targets[i].x>sign*bp.x-2)targets[i].x=bp.x-sign*2;
            }
            targets[i].x=clamp_value(targets[i].x,-c.half_length+.5,c.half_length-.5);
            targets[i].z=clamp_value(targets[i].z,-c.half_width+.5,c.half_width-.5);
        }
    }
 }
 int pass_target(int from,Vec2 aim,double power=-1)const{
    int first=side(from)*per_side,best=-1;double score=-1e9;
    for(int i=first;i<first+per_side;++i)if(i!=from&&!dismissed[i]){
        Vec2 d=players[i].position-players[from].position;double dist=magnitude(d);
        if(dist<1||dist>(power<0?32:40))continue;
        double alignment=dot(unit(d),aim);
        if(alignment<(power<0?-.2:.70710678))continue;
        int enemy=nearest(1-side(from),players[i].position,true);
        double space=magnitude(players[enemy].position-players[i].position);
        double lane=3;
        for(int j=(1-side(from))*per_side;j<(1-side(from))*per_side+per_side;++j)
            if(!dismissed[j])lane=clamp_value(control::lane_clearance(players[from].position,players[i].position,players[j].position),0,lane);
        double rank=alignment*3+clamp_value(space,0,5)*.15+lane*.32-dist*.025-(keeper(i)?.5:0);
        // Target distance grows with charge. Keep a preference for clear lanes.
        if(power>=1)rank=dist;
        else if(power>=0)rank-=.32*physics::absolute(dist-(2+38*power));
        if(rank>score){score=rank;best=i;}
    }
    return best;
 }
 void kick(int from,Action action,Sandbox& s,physics::Ball& b,const Config& c){
    bool user=from==active;
    auto& player=players[from];
    auto& attempt=attempts[from];
    Vec2 aim=user?s.action_aim(player.facing):player.facing;
    double power=!user&&action==Action::Pass?-1:s.last_power;
    if(owner<0&&!user){
        Vec2 goal{direction(from)*c.half_length,0};
        double progress=direction(from)*player.position.x;
        if(magnitude(goal-player.position)<16){
            action=Action::ShootRelease;
            aim=unit(goal-player.position);
            power=.68;
        }else if(progress<-c.half_length*.68){
            action=Action::Lob;
            aim={direction(from),0};
        }else{
            int target=pass_target(from,aim);
            if(target>=0)aim=unit(players[target].position-player.position);
        }
    }
    if(!attempt.begin(player,b,bodies[from],action,aim,power,owner<0))return;
    double angle=player.facing.z*aim.x-player.facing.x*aim.z;
    attempt.curve=user&&curve_command?curve_command:angle*.36;
    if(user)s.finish_action();
 }
 void impact(int from,Strike strike,Sandbox& s,physics::Ball& b,const Config& c){
    Action action=strike.action;
    Vec2 aim=strike.aim;double speed=12,vertical=.08;receiver=-1;last_passer=-1;pass_ticks=0;
    if(action==Action::Pass||action==Action::Lob){
        bool charged=action==Action::Pass&&!strike.aerial&&strike.power>=0;
        int dest=pass_target(from,aim,charged?strike.power:-1);
        if(strike.aerial&&action==Action::Lob)dest=-1;
        if(dest>=0&&s.config.pass_assist>0){
            Vec2 lead=control::lead(flat(b.position),players[dest],c)-flat(b.position);
            aim=control::blend(aim,lead,s.config.pass_assist);
            speed=control::pass_speed(magnitude(lead));receiver=dest;last_passer=from;pass_ticks=360;
        }else if(dest>=0){
            // Manual mode leaves direction untouched; no special receiver privileges.
            speed=control::pass_speed(magnitude(players[dest].position-flat(b.position)));last_passer=from;pass_ticks=360;
        }else{last_passer=from;pass_ticks=360;}
        if(charged){
            double requested=8+16*strike.power;
            speed=receiver>=0?clamp_value(speed*.65+requested*.35,8,24):requested;
        }
        if(action==Action::Lob){speed*=.85;vertical=7;}
        ++passes_by_side[side(from)];++s.passes;s.event=action==Action::Lob?Event::Lob:Event::Pass;
    }else{
        double strength=10+(s.config.shot_max-10)*strike.power;speed=strength*.94;vertical=strength*.342;
        ++shots_by_side[side(from)];++s.shots;s.event=Event::Shot;
    }
    if(strike.aerial){
        double incoming=physics::length(b.velocity);
        speed=clamp_value(speed*.55+incoming*.22,6,18);
        vertical=action==Action::ShootRelease?-1:action==Action::Lob?5:1.25;
    }
    mark_kick_contact(players[from],b.position.x,b.position.y,b.position.z);
    b.kick(Sandbox::xyz(aim*speed,vertical));
    if(!strike.aerial)b.spin.y=strike.curve*clamp_value(speed*2,0,48);
    last_touch=from;release_player=from;release_ticks=18;owner=-1;lock=18;s.lock=0;
 }
 void contacts(Sandbox& s,physics::Ball& b,const Config& c){
    int first=-1;double earliest=2;
    for(int i=0;i<count;i++){
        auto& a=attempts[i];if(!a.busy())continue;
        if(a.aerial?owner>=0:owner!=i){a={};continue;}
        double hit=a.advance(players[i],b,bodies[i]);
        if(hit<=1&&hit<earliest){first=i;earliest=hit;}
        if(a.age>a.delay+3&&hit>1){a={};if(i==active)s.event=Event::Miss;}
    }
    if(first>=0){
        impact(first,attempts[first],s,b,c);
        for(auto& a:attempts)a={};
    }
 }
 bool can_receive(int i,const physics::Ball& b,const Sandbox& s)const{
    auto& p=players[i];Vec2 d=flat(b.position)-p.position;double dist=magnitude(d);
    double reach=s.config.control_radius*bodies[i].legs+(keeper(i)?.12:0);
    double relative=magnitude(flat(b.velocity)-p.velocity);
    // High keeper contacts sweep a reachable hand toward the incoming ball.
    if(keeper(i)&&b.position.y>.48){
        Vec2 hand=control::limited(d,.85*bodies[i].height/1.8);
        double y=clamp_value(b.position.y,.55,bodies[i].height);
        auto start=b.previous-Sandbox::xyz(p.previous+hand,y);
        auto end=b.position-Sandbox::xyz(p.position+hand,y);
        return relative<=22&&physics::absolute(b.velocity.y)<=9&&sweep(start,end,.22)<=1;
    }
    // Intended receiver may cushion a faster pass. Keepers may catch low aerial balls.
    return dist<=reach&&b.position.y<=(keeper(i)?bodies[i].height+.16:.48)&&physics::absolute(b.velocity.y)<=(keeper(i)?9:4)
      &&relative<=(i==receiver?17:(keeper(i)?22:s.config.control_speed))
      &&(dist<.40||i==receiver||keeper(i)||dot(unit(d),p.facing)>-.6);
 }
 void acquire(int i,Sandbox& s,physics::Ball& b){
    if(last_passer>=0&&i!=last_passer){if(side(i)==side(last_passer)){++completed;++completed_by_side[side(i)];}else ++interceptions;}
    if(keeper(i)&&magnitude(flat(b.velocity))>4){++saves;++saves_by_side[side(i)];}
    if(keeper(i)&&magnitude(flat(b.velocity))>4)mark_keeper_save(players[i],flat(b.position),b.position.y);else mark_ball_motion(players[i],BallMotion::Receive,flat(b.position));owner=i;last_touch=i;receiver=last_passer=-1;pass_ticks=0;lock=12;control::cushion(players[i],b);
    if(i<per_side){++s.controls;s.event=Event::Control;if(auto_select)select(i);}
 }
 void tick(Sandbox& s,physics::Ball& b,const Config& c,Input input,double dt){
    if(s.terminal())return;
    if(pass_ticks&&!--pass_ticks)receiver=last_passer=-1;
    if(release_ticks)--release_ticks;if(lock)--lock;if(tackle_cooldown)--tackle_cooldown;if(ai_cooldown)--ai_cooldown;
    s.sample_aim(input,players[active].facing);s.charge_tick();
    if(!decision){plan(b,c);decision=12;}else --decision;
    Config movement=c;movement.static_roster=false;
    for(int i=0;i<count;++i){
        if(dismissed[i])continue;
        Config p=movement;Input in=input;
        if(i==owner)p.speed*=s.config.possession_speed;
        if(i==active&&shield&&owner==i){p.speed*=.65;in.sprint=false;}
        if(i!=active){p.response_curve=0;Vec2 d=targets[i]-players[i].position;double m=magnitude(d);Vec2 v=unit(d)*clamp_value(m*1.5,0,1);in={v.x,v.z,m>4&&i!=owner};}
        PlayerController::step(players[i],in,p,dt);++players[i].ticks;
    }
    for(int iteration=0;iteration<2;++iteration)for(int i=0;i<count;++i)for(int j=i+1;j<count;++j)if(!dismissed[i]&&!dismissed[j])Duel::separate(players[i],players[j],c,bodies[i],bodies[j]);
    if(owner>=0&&(magnitude(flat(b.position)-players[owner].position)>1.8||b.position.y>1.5)){owner=-1;lock=8;}
    if(tackle_buffer){
        if(owner>=per_side&&Duel::reach(players[active],b,tackle_range(active,owner,1.10))&&magnitude(players[active].position-players[owner].position)<1.6){
            auto contact=flat(b.position);acquire(active,s,b);mark_tackle(players[active],contact);++tackles;tackle_buffer=0;tackle_cooldown=42;ai_cooldown=60;
        }else if(!--tackle_buffer){mark_tackle(players[active],flat(b.position));tackle_cooldown=42;}
    }
    contacts(s,b,c);
    if(owner<0&&!lock&&b.position.y>1.1){
        if(s.pending!=Action::None)kick(active,s.pending,s,b,c);
        for(int i=0;i<count;i++)if(!dismissed[i]&&i!=active&&!keeper(i)&&(!release_ticks||i!=release_player))
            kick(i,Action::Pass,s,b,c);
    }
    if(owner==active&&s.pending!=Action::None)kick(active,s.pending,s,b,c);
    if(owner>=0&&owner<per_side&&!ai_cooldown){
        int rival=nearest(1,flat(b.position),true);
        if(Duel::reach(players[rival],b,tackle_range(rival,owner,.93))&&magnitude(players[rival].position-players[owner].position)<1.6&&!Duel::protected_ball(players[owner],players[rival],b,shield&&owner==active)){
            auto contact=flat(b.position);acquire(rival,s,b);mark_tackle(players[rival],contact);++s.losses;s.cancel();ai_cooldown=60;
        }
    }
    if(owner<0&&!lock){
        int best=-1;double dist=1e9;
        for(int i=0;i<count;++i)if(!dismissed[i]&&can_receive(i,b,s)){double d=magnitude(flat(b.position)-players[i].position);if(d<dist){dist=d;best=i;}}
        if(best>=0)acquire(best,s,b);
    }
    if(owner==active&&s.pending!=Action::None)kick(active,s.pending,s,b,c);
    else s.age_pending();
    if(owner>=0&&owner!=active&&!ai_cooldown){
        int i=owner;Vec2 goal{direction(i)*c.half_length,0};Vec2 d=goal-players[i].position;
        int enemy=nearest(1-side(i),players[i].position,true);
        if(magnitude(d)<8&&dot(unit(d),players[i].facing)>.75){s.last_power=.72;kick(i,Action::ShootRelease,s,b,c);ai_cooldown=72;}
        else if(keeper(i)||magnitude(players[enemy].position-players[i].position)<2.5){
            if(pass_target(i,players[i].facing)>=0){kick(i,Action::Pass,s,b,c);ai_cooldown=72;}
        }
    }
    if(owner>=0){
        auto& p=players[owner];double offset=s.config.dribble_offset;
        if(owner==active&&input.sprint&&!shield)offset+=s.config.sprint_offset*clamp_value(magnitude(p.velocity)/8,0,1);
        const Vec2 intent=owner==active?PlayerController::input_direction(input,0):targets[owner]-p.position;
        if(attempts[owner].busy())p.turn_touch.remaining=0;
        control::dribble(p,b,c,offset,s.config.dribble_gain,owner==active&&magnitude(intent)<.05,
                         attempts[owner].busy()?Vec2{}:unit(intent));
        // Keeper catches are simplified: settle vertically under gravity, no attachment.
        if(b.position.y>.20)b.velocity.y=clamp_value(b.velocity.y,-3,0);
    }
    physics::Capsule capsules[count]{};int ids[count]{};int n=0;
    for(int i=0;i<count;++i)if(!dismissed[i]&&i!=owner&&i!=receiver&&!(release_ticks&&i==release_player)){auto p=players[i].position;ids[n]=i;capsules[n++]={{p.x,.30,p.z},{p.x,bodies[i].height-.61,p.z},.29*bodies[i].width};}
    b.step(dt,c.half_length,c.half_width,capsules,c.collisions?n:0);
    if(b.last_body_hit>=0&&b.last_body_hit<n)last_touch=ids[b.last_body_hit];
    s.possession=owner==active?Possession::Controlled:Possession::Free;
    s.after(b,c);
    if(s.terminal()){if(s.possession==Possession::Goal){if(b.position.x>0)++blue_goals;else ++red_goals;}owner=receiver=last_passer=-1;pass_ticks=0;cancel();}
 }
 Vec2 position(int i,double alpha)const{return players[i].previous+(players[i].position-players[i].previous)*alpha;}
 Vec2 facing(int i,double alpha)const{return unit(players[i].previous_facing+(players[i].facing-players[i].previous_facing)*alpha);}
};
}
