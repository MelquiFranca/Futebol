#pragma once
#include "gameplay/football/team.hpp"
namespace futebol::gameplay {
enum class MatchPhase : unsigned { Ready, Restart, Playing, Interval, Finished };
enum class RestartKind : unsigned { Kickoff, Goal, Touchline, Corner, GoalKick, FreeKick, Penalty, Offside };
struct Restart { RestartKind kind=RestartKind::Kickoff; int side=0; Vec2 spot{}, aim{1,0}; };
class Match {
public:
 bool enabled=false;
 MatchPhase phase=MatchPhase::Ready;
 Restart restart{};
 unsigned half=1,half_seconds=180,played=0,delay=0;
 unsigned possession_ticks[2]{},restarters[8]{};
 int taker=Team::striker;
 State referee{},assistants[2]{};
 void track_assistants(const Team& team,const physics::Ball& ball,const Config& c,double dt,bool place){
    for(int side=0;side<2;side++){
        double sign=side?-1:1;
        auto& official=assistants[side];
        double edge=clamp_value(sign*ball.position.x,0,c.half_length);
        double x=sign*clamp_value(line(team,side),edge,c.half_length);
        if(restart.kind==RestartKind::Penalty&&phase==MatchPhase::Restart&&restart.side==side)
            x=sign*c.half_length;
        if(place){
            official={};
            official.previous=official.position={x,sign*(c.half_width+1.55)};
            official.facing={0,-sign};
            continue;
        }
        double dx=clamp_value(x-official.position.x,-8*dt,8*dt);
        official.previous=official.position;
        official.position.x+=dx;
        official.velocity={dx/dt,0};
        official.previous_stride=official.stride;
        official.stride+=physics::absolute(dx);
        if(physics::absolute(dx)>.001)official.facing={dx>0?1.:-1.,0};
        else official.facing={0,-sign};
    }
 }
 unsigned stopped=0,advantage=0,notice=0;
 int booked=-1;
 bool direct_red=false;
 void sanction(Team& t,int id,bool red){
    if(t.dismissed[id])return;
    booked=id;notice=420;direct_red=red;
    if(red||++cautions[id]>=2){
        t.dismiss(id);
        if(t.remaining(Team::side(id))<7)phase=MatchPhase::Finished;
    }
 }
 int interference(const Team& t,const physics::Ball& ball)const{
    if(ball.position.y>2.3)return -1;
    Vec2 spot=Team::flat(ball.position);
    for(int i=0;i<Team::count;++i){
        if(!flagged[i]||t.dismissed[i])continue;
        Vec2 delta=spot-t.players[i].position;
        // A stationary attacker can still obstruct the keeper's view of a shot.
        int defending=1-Team::side(i);
        Vec2 keeper=t.players[t.keeper_id[defending]].position;
        Vec2 sight=spot-keeper;
        double distance=magnitude(sight);
        if(distance>.5&&dot(Team::flat(ball.velocity),unit(sight))<-5){
            Vec2 screen=t.players[i].position-keeper;
            double along=dot(screen,unit(sight));
            if(along>0&&along<distance&&along<3&&magnitude(screen-unit(sight)*along)<.32)
                return i;
        }
        if(magnitude(delta)>1.05)continue;
        int opponent=t.nearest(1-Team::side(i),spot,true);
        if(magnitude(t.players[opponent].position-spot)<1.15&&
           (t.attempts[i].busy()||dot(t.players[i].velocity,unit(delta))>.6))return i;
    }
    return -1;
 }
 unsigned cautions[Team::count]{};
 bool flagged[Team::count]{};
 Restart pending{};
 unsigned official_seconds()const{
    return (half-1)*2700+unsigned((played+stopped)*2700.0/(half_seconds*120));
 }
 static double line(const Team& t,int attack){
    double sign=attack?-1:1,first=-100,second=-100;
    int start=(1-attack)*Team::per_side;
    for(int i=start;i<start+Team::per_side;i++){
        if(t.dismissed[i])continue;
        double x=sign*t.players[i].position.x;
        if(x>first){second=first;first=x;}
        else if(x>second)second=x;
    }
    return second;
 }
 void snapshot(const Team& t,int passer,double ballX){
    int attack=Team::side(passer);
    double sign=Team::direction(passer),limit=line(t,attack);
    for(int i=0;i<Team::count;i++){
        double x=t.players[i].position.x*sign;
        flagged[i]=!t.dismissed[i]&&i!=passer&&Team::side(i)==attack&&x>0&&x>sign*ballX&&x>limit;
    }
 }
 static Restart foul(int side,Vec2 spot,const Config& c){
    double sign=side?-1:1;
    bool penalty=sign*spot.x>=c.half_length-16.5&&physics::absolute(spot.z)<=20.16;
    if(penalty)spot={sign*(c.half_length-11),0};
    return {penalty?RestartKind::Penalty:RestartKind::FreeKick,side,spot,{sign,0}};
 }
 void configure(unsigned seconds){if(phase==MatchPhase::Ready||phase==MatchPhase::Finished)half_seconds=seconds<30?30:seconds>600?600:seconds;}
 void reset(){referee={};referee.previous=referee.position={-4,6};stopped=advantage=notice=0;booked=-1;for(auto& n:cautions)n=0;for(auto& f:flagged)f=false;phase=MatchPhase::Ready;half=1;played=delay=0;restart={};taker=Team::striker;for(int i=0;i<2;++i)possession_ticks[i]=0;for(int i=0;i<8;++i)restarters[i]=0;}
 bool playing()const{return phase==MatchPhase::Playing;}
 unsigned elapsed_seconds()const{return played/120;}
 unsigned remaining_seconds()const{return half_seconds>elapsed_seconds()?half_seconds-elapsed_seconds():0;}
 static Restart classify(physics::V3 p,bool goal,int touch,const Config& c){
    const int last=touch<0?0:Team::side(touch);
    const double sx=p.x>=0?1:-1,sz=p.z>=0?1:-1;
    if(goal)return {RestartKind::Goal,p.x>0?1:0,{0,0},{p.x>0?-1.0:1.0,0}};
    // Sandbox has already interpolated the first crossing to the boundary.
    bool end=physics::absolute(p.x)>=c.half_length+physics::Ball::radius-1e-6;
    if(!end)return {RestartKind::Touchline,1-last,{clamp_value(p.x,-c.half_length+.6,c.half_length-.6),sz*(c.half_width-.12)},{0,-sz}};
    int defending=sx>0?1:0;
    if(last==defending)return {RestartKind::Corner,1-defending,{sx*(c.half_length-.18),sz*(c.half_width-.18)},unit(Vec2{-sx,-sz})};
    return {RestartKind::GoalKick,defending,{sx*(c.half_length-pitch::goalArea),sz*1.4},{-sx,0}};
 }
 void prepare(Restart r,Team& t,Sandbox& s,physics::Ball& b,const Config& c){
    advantage=0;
    for(auto& f:flagged)f=false;
    restart=r;phase=MatchPhase::Restart;delay=r.kind==RestartKind::Goal?240:120;
    ++restarters[static_cast<unsigned>(r.kind)];
    s.possession=Possession::Free;s.event=Event::None;s.cancel();
    t.owner=t.receiver=t.last_passer=t.last_touch=-1;t.lock=t.decision=t.ai_cooldown=t.tackle_cooldown=0;t.cancel();
    if(r.kind==RestartKind::Kickoff||r.kind==RestartKind::Goal){t.reset(c,b,true);taker=r.side*Team::per_side+Team::striker;
        // Start each half and after goals from the centre, with opponents in their own half.
        for(int i=0;i<Team::count;++i){double sign=Team::direction(i);auto& p=t.players[i];p.position.x=sign*clamp_value(sign*p.position.x,-c.half_length+.5,-.9);}
    }else taker=r.kind==RestartKind::GoalKick?t.keeper_id[r.side]:t.nearest(r.side,r.spot);
    if(t.dismissed[taker])taker=t.nearest(r.side,r.spot);
    Vec2 approach=r.spot-r.aim*.68;
    approach.x=clamp_value(approach.x,-c.half_length+PlayerController::radius,c.half_length-PlayerController::radius);
    approach.z=clamp_value(approach.z,-c.half_width+PlayerController::radius,c.half_width-PlayerController::radius);
    // A touchline/corner taker cannot stand outside the player bounds.
    // Choose an adjacent position clear of the ball and its initial path.
    if(magnitude(approach-r.spot)<.55){
        Vec2 tangent{-r.aim.z,r.aim.x};
        for(int sign=-1;sign<=1;sign+=2){
            Vec2 q=r.spot+tangent*(.80*sign);
            q.x=clamp_value(q.x,-c.half_length+PlayerController::radius,c.half_length-PlayerController::radius);
            q.z=clamp_value(q.z,-c.half_width+PlayerController::radius,c.half_width-PlayerController::radius);
            if(magnitude(q-r.spot)>magnitude(approach-r.spot))approach=q;
        }
    }
    t.players[taker].position=approach;t.players[taker].facing=r.aim;
    if(r.side==0)t.select(taker);
    for(int i=0;i<Team::count;++i)if(i!=taker&&!t.dismissed[i]){
        auto& p=t.players[i];Vec2 d=p.position-r.spot;double min_dist=Team::side(i)==r.side?1.1:(r.kind==RestartKind::Kickoff||r.kind==RestartKind::Goal?9.15:2.4);
        if(r.kind==RestartKind::Penalty){
            if(i==t.keeper_id[1-r.side])p.position={r.aim.x*(c.half_length-.32),0};
            else if(r.aim.x*p.position.x>c.half_length-20.2)p.position.x=r.aim.x*(c.half_length-20.2);
            continue;
        }
        if((r.kind==RestartKind::FreeKick||r.kind==RestartKind::Offside)&&Team::side(i)!=r.side)min_dist=9.15;
        if(magnitude(d)<min_dist){Vec2 n=unit(d);if(magnitude(n)<.5)n={-r.aim.x,-r.aim.z};p.position=r.spot+n*min_dist;PlayerController::bounds(p,c);}
    }
    for(int i=0;i<Team::count;++i){auto& p=t.players[i];p.velocity={};p.previous=p.position;p.previous_facing=p.facing;t.targets[i]=p.position;}
    b.reset({r.spot.x,physics::Ball::radius,r.spot.z});
    referee={};
    referee.position={clamp_value(r.spot.x-r.aim.x*4,-c.half_length+2,c.half_length-2),
                      r.spot.z+(r.spot.z>0?-6:6)};
    referee.previous=referee.position;
    referee.facing=unit(r.spot-referee.position);
    track_assistants(t,b,c,0,true);
 }
 void begin(Team& t,Sandbox& s,physics::Ball& b,const Config& c){
    if(phase==MatchPhase::Ready||phase==MatchPhase::Finished){
        reset();t.reset(c,b);s.reset(b);prepare({RestartKind::Kickoff,0,{0,0},{1,0}},t,s,b,c);
    }else if(phase==MatchPhase::Interval){half=2;played=stopped=0;prepare({RestartKind::Kickoff,1,{0,0},{-1,0}},t,s,b,c);}
 }
 void release(Team& t,Sandbox& s,physics::Ball& b){
    // Small-sided rules: automatic ground kick-ins / set pieces, not throw-in animation.
    Vec2 aim=restart.aim;
    double speed=restart.kind==RestartKind::Corner?13:restart.kind==RestartKind::GoalKick?14:8;
    if(restart.kind==RestartKind::Penalty){
        speed=23;
        aim=unit(Vec2{aim.x,t.players[taker].position.z>=0?.20:-.20});
    }
    b.kick(Sandbox::xyz(aim*speed,restart.kind==RestartKind::Penalty?2:restart.kind==RestartKind::Corner?3:0));
    if(restart.kind==RestartKind::FreeKick||restart.kind==RestartKind::Offside||restart.kind==RestartKind::Penalty)
        snapshot(t,taker,b.position.x);
    t.last_touch=taker;t.release_player=taker;t.release_ticks=18;t.players[taker].kick_ticks=24;t.last_passer=-1;t.owner=t.receiver=-1;t.lock=18;t.ai_cooldown=24;t.decision=0;
    s.possession=Possession::Free;s.cancel();phase=MatchPhase::Playing;
 }
 void tick(Team& t,Sandbox& s,physics::Ball& b,const Config& c,Input in,double dt){
    if(notice)--notice;
    if(phase!=MatchPhase::Playing)referee.previous=referee.position;
    if(phase==MatchPhase::Restart){
        if(played&&restart.kind!=RestartKind::Kickoff)++stopped;
        if(delay&&!--delay)release(t,s,b);return;}
    if(!playing())return;
    track_assistants(t,b,c,dt,false);
    Config running=c;
    running.static_roster=false;
    Vec2 target{b.position.x*.76-4,b.position.z*.65+6};
    Vec2 movement=control::limited(target-referee.position,1);
    PlayerController::step(referee,{movement.x,movement.z,true},running,dt);
    ++referee.ticks;
    int carrier=t.owner;
    int challenger=carrier<0?-1:Team::side(carrier)?t.active:t.nearest(1,Team::flat(b.position),true);
    double impact=0;
    Vec2 spot{};
    if(carrier>=0){
        const auto& defender=t.players[challenger];
        spot=t.players[carrier].position;
        Vec2 gap=spot-defender.position;
        if(magnitude(gap)<.83&&(challenger==t.active?t.tackle_buffer>0:!t.ai_cooldown))
            impact=dot(defender.velocity-t.players[carrier].velocity,unit(gap));
    }
    auto serial=b.launch_serial;
    double ballX=b.position.x;
    t.tick(s,b,c,in,dt);++played;
    bool struck=b.launch_serial!=serial&&t.release_player>=0;
    int offender=struck?t.release_player:t.owner;
    if(offender<0&&b.last_body_hit>=0)offender=t.last_touch;
    if(offender<0||!flagged[offender])offender=interference(t,b);
    if(offender>=0&&flagged[offender]){
        int side=1-Team::side(offender);
        if(s.possession==Possession::Goal){
            auto& goals=b.position.x>0?t.blue_goals:t.red_goals;
            if(goals)--goals;
        }
        prepare({RestartKind::Offside,side,t.players[offender].position,{side?-1.:1.,0}},t,s,b,c);
        return;
    }
    if(struck)snapshot(t,t.release_player,ballX);
    else if(b.last_body_hit>=0&&t.last_touch>=0&&t.release_player>=0&&
            Team::side(t.last_touch)==Team::side(t.release_player))
        snapshot(t,t.last_touch,b.position.x);
    if(t.owner>=0)++possession_ticks[Team::side(t.owner)];
    if(played>=half_seconds*120){
        played=half_seconds*120;phase=half==1?MatchPhase::Interval:MatchPhase::Finished;
        s.cancel();t.cancel();b.velocity={};b.spin={};b.previous=b.position;
        for(auto& p:t.players){p.velocity={};p.previous=p.position;p.previous_facing=p.facing;}
        return;
    }
    if(!s.terminal()&&t.owner>=0){
        for(auto& f:flagged)f=false;
    }
    if(advantage){
        if(t.owner>=0&&Team::side(t.owner)!=pending.side&&!s.terminal()){
            prepare(pending,t,s,b,c);return;
        }
        --advantage;
    }
    if(impact>4.2&&!s.terminal()&&!advantage){
        pending=foul(Team::side(carrier),spot,c);
        if(impact>6){
            sanction(t,challenger,impact>9);
            if(phase==MatchPhase::Finished){t.cancel();s.cancel();b.velocity={};return;}
            if(t.dismissed[challenger]){prepare(pending,t,s,b,c);return;}
        }
        if(t.owner==carrier&&pending.kind!=RestartKind::Penalty)advantage=180;
        else{prepare(pending,t,s,b,c);return;}
    }
    if(s.terminal())prepare(classify(b.position,s.possession==Possession::Goal,t.last_touch,c),t,s,b,c);
 }
};
}
