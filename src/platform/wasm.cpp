#include "core/simulation.hpp"
namespace { futebol::Simulation sim; }
futebol::Simulation& game_simulation(){return sim;}
extern "C" {
void game_reset(){sim.reset();}
void game_config(double speed,double sprint){auto c=sim.config();c.speed=speed;c.sprint_multiplier=sprint;sim.configure(c);}
unsigned game_advance(double seconds,double x,double z,int sprint){return sim.advance(seconds,{x,z,sprint!=0});}
void game_pause(int value){sim.pause(value!=0);}
double game_x(){return sim.interpolated().x;}
double game_z(){return sim.interpolated().z;}
double game_raw_x(){return sim.state().position.x;}
double game_raw_z(){return sim.state().position.z;}
unsigned game_ticks(){return sim.state().ticks;}
unsigned game_dropped(){return sim.dropped();}
double game_discarded(){return sim.discarded_seconds();}
double game_alpha(){return sim.alpha();}
void game_player_config(double acceleration,double braking,double agility,double turn,double sprint_turn,double curve,int collisions){auto c=sim.config();c.acceleration=acceleration;c.braking=braking;c.agility=agility;c.turn_rate=turn;c.sprint_turn_factor=sprint_turn;c.response_curve=curve;c.collisions=collisions!=0;sim.configure(c);}
double game_player_speed(){return futebol::magnitude(sim.state().velocity);}
double game_player_vx(){return sim.state().velocity.x;}
double game_player_vz(){return sim.state().velocity.z;}
double game_player_fx(){return sim.state().facing.x;}
double game_player_fz(){return sim.state().facing.z;}
unsigned game_player_contacts(){return sim.state().contacts;}
void game_ball_place(double x,double y,double z){sim.set_sandbox(false);sim.ball().reset({x,y,z});}
void game_ball_launch(double x,double y,double z,double spin){if(!sim.paused()){sim.set_sandbox(false);sim.ball().launch({x,y,z},{0,spin,0});}}
void game_ball_config(double gravity,double restitution,double rolling,double drag,double magnus){auto c=sim.ball().config;c.gravity=gravity;c.restitution=restitution;c.rolling=rolling;c.drag=drag;c.magnus=magnus;sim.ball().configure(c);}
double game_ball_x(){return sim.ball().position.x;}
double game_ball_y(){return sim.ball().position.y;}
double game_ball_z(){return sim.ball().position.z;}
double game_ball_rolling(){return sim.ball().config.rolling;}
double game_ball_restitution(){return sim.ball().config.restitution;}
double game_ball_speed(){return futebol::physics::length(sim.ball().velocity);}
double game_ball_vx(){return sim.ball().velocity.x;}
double game_ball_vy(){return sim.ball().velocity.y;}
double game_ball_vz(){return sim.ball().velocity.z;}
double game_ball_spin(){return sim.ball().spin.y;}
unsigned game_ball_contacts(){return sim.ball().contacts;}
unsigned game_ball_grounded(){return sim.ball().grounded?1:0;}
unsigned game_ball_trail_count(){return sim.ball().trail_count;}
void game_football_mode(int enabled){sim.set_sandbox(enabled!=0);}
int game_football_enabled(){return sim.sandbox().enabled?1:0;}
void game_football_restart(){sim.restart_drill();}
void game_curve(int sign){sim.team().curve_command=sign<0?-1:sign>0?1:0;}
void game_football_action(int action){if(action>=1&&action<=7)sim.football_action(static_cast<futebol::gameplay::Action>(action));}
void game_football_config(double reach,double gain,double assist,double power,double pace){auto c=sim.sandbox().config;c.control_radius=reach;c.dribble_gain=gain;c.pass_assist=assist;c.shot_max=power;c.possession_speed=pace;sim.sandbox().configure(c);}
unsigned game_action_latency(){return sim.sandbox().last_latency;}
unsigned game_action_buffer(){return sim.sandbox().buffer;}
unsigned game_football_state(){return static_cast<unsigned>(sim.sandbox().possession);}
unsigned game_football_event(){return static_cast<unsigned>(sim.sandbox().event);}
unsigned game_football_goals(){return sim.sandbox().goals;}
unsigned game_football_outs(){return sim.sandbox().outs;}
unsigned game_football_passes(){return sim.sandbox().passes;}
unsigned game_football_shots(){return sim.sandbox().shots;}
unsigned game_football_controls(){return sim.sandbox().controls;}
unsigned game_football_losses(){return sim.sandbox().losses;}
double game_football_charge(){return sim.sandbox().power;}
double game_football_last_power(){return sim.sandbox().last_power;}
void game_duel_mode(int enabled){sim.set_duel(enabled!=0);}
int game_duel_enabled(){return sim.duel().enabled?1:0;}
void game_duel_config(double difficulty){sim.duel().configure(difficulty);}
void game_duel_shield(int held){sim.duel_shield(held!=0);}
void game_duel_tackle(){sim.duel_tackle();}
double game_duel_rival_x(){return sim.duel().rival.position.x;}
double game_duel_rival_z(){return sim.duel().rival.position.z;}
unsigned game_duel_ai(){return static_cast<unsigned>(sim.duel().ai);}
unsigned game_duel_event(){return static_cast<unsigned>(sim.duel().event);}
int game_duel_owner(){return sim.duel().rival_has_ball?2:sim.sandbox().controlled()?1:0;}
unsigned game_duel_won(){return sim.duel().won;}
unsigned game_duel_lost(){return sim.duel().lost;}
unsigned game_duel_attempts(){return sim.duel().attempts;}
unsigned game_duel_interceptions(){return sim.duel().interceptions;}
unsigned game_duel_blue_goals(){return sim.duel().blue_goals;}
unsigned game_duel_red_goals(){return sim.duel().red_goals;}
unsigned game_duel_cooldown(){return sim.duel().player_cooldown;}
int game_duel_shielding(){return sim.duel().shield?1:0;}
void game_team_mode(int enabled){sim.set_team(enabled!=0);}
int game_team_enabled(){return sim.team().enabled?1:0;}
void game_team_switch(){sim.team_switch();}
void game_team_config(int formation,int automatic){if(formation>=0&&formation<=2)sim.team().formation=static_cast<futebol::gameplay::Formation>(formation);sim.team().auto_select=automatic!=0;}
double game_anchor(int id,int axis){
    auto& team=sim.team();
    if(id<0||id>=team.count)return 0;
    auto home=team.home(id,sim.config());
    return team.direction(id)*(axis?home.z/sim.config().half_width:home.x/sim.config().half_length);
}
void game_anchor_offset(int id,double x,double z){
    auto& team=sim.team();
    if(id<0||id>=team.count||!(x>=-2&&x<=2&&z>=-2&&z<=2))return;
    team.anchor_offsets[id]={x,z};team.decision=0;
}
void game_team_tactics(int side,int shape,double width,double depth,double pressure,double compactness,double transition){
    futebol::gameplay::TacticalPlan plan{static_cast<futebol::gameplay::Shape11>(shape),width,depth,pressure,compactness,transition};
    sim.team().configure_tactics(side,plan);
}
int game_team_role(int i){return i>=0&&i<sim.team().count?static_cast<int>(sim.team().position_role(i)):-1;}
double game_team_target_x(int i){return i>=0&&i<sim.team().count?sim.team().targets[i].x:0;}
double game_team_target_z(int i){return i>=0&&i<sim.team().count?sim.team().targets[i].z:0;}
int game_team_active(){return sim.team().active;}
int game_team_owner(){return sim.team().owner;}
int game_team_receiver(){return sim.team().receiver;}
unsigned game_team_blue_goals(){return sim.team().blue_goals;}
unsigned game_team_red_goals(){return sim.team().red_goals;}
unsigned game_team_completed(){return sim.team().completed;}
unsigned game_team_interceptions(){return sim.team().interceptions;}
unsigned game_team_saves(){return sim.team().saves;}
unsigned game_team_switches(){return sim.team().switches;}
unsigned game_team_tackles(){return sim.team().tackles;}
unsigned game_team_cooldown(){return sim.team().tackle_cooldown;}
double game_team_x(int i){return i>=0&&i<sim.team().count?sim.team().players[i].position.x:0;}
double game_team_z(int i){return i>=0&&i<sim.team().count?sim.team().players[i].position.z:0;}
void game_match_mode(int enabled){sim.set_match(enabled!=0);}
int game_match_enabled(){return sim.match().enabled?1:0;}
void game_match_begin(){sim.match_begin();}
void game_match_config(int seconds){sim.match().configure(seconds<0?30:static_cast<unsigned>(seconds));}
unsigned game_match_phase(){return static_cast<unsigned>(sim.match().phase);}
unsigned game_match_half(){return sim.match().half;}
unsigned game_official_time(){return sim.match().official_seconds();}
int game_referee_notice(){
    auto& match=sim.match();
    if(match.notice){
        int code=match.direct_red?2:match.cautions[match.booked]>=2?1:0;
        return code*22+match.booked+1;
    }
    return match.advantage?-1:0;
}
unsigned game_match_seconds(){return sim.match().elapsed_seconds();}
unsigned game_match_remaining(){return sim.match().remaining_seconds();}
unsigned game_match_duration(){return sim.match().half_seconds;}
unsigned game_match_delay(){return sim.match().delay;}
unsigned game_match_restart_kind(){return static_cast<unsigned>(sim.match().restart.kind);}
int game_match_restart_side(){return sim.match().restart.side;}
unsigned game_match_possession(int side){return side>=0&&side<2?sim.match().possession_ticks[side]:0;}
unsigned game_match_passes(int side){return side>=0&&side<2?sim.team().passes_by_side[side]:0;}
unsigned game_match_completed(int side){return side>=0&&side<2?sim.team().completed_by_side[side]:0;}
unsigned game_match_shots(int side){return side>=0&&side<2?sim.team().shots_by_side[side]:0;}
unsigned game_match_saves(int side){return side>=0&&side<2?sim.team().saves_by_side[side]:0;}
unsigned game_sound_kicks(){return sim.ball().launch_serial;}
unsigned game_sound_impacts(){return sim.ball().impact_serial;}
unsigned game_match_restarts(int kind){return kind>=0&&kind<8?sim.match().restarters[kind]:0;}
}
