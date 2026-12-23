#pragma once
#include "gameplay/football/match.hpp"
#include "physics/surface.hpp"
namespace futebol {
class Simulation {
public:
    static constexpr double step = 1.0 / 120.0;
    static constexpr double max_frame = 0.25;
    static constexpr unsigned max_steps = 8;
    void reset() noexcept;
    void configure(Config value) noexcept;
    unsigned advance(double elapsed, Input input) noexcept;
    void pause(bool value) noexcept;
    [[nodiscard]] bool paused() const noexcept { return paused_; }
    [[nodiscard]] const State& state() const noexcept { return state_; }
    [[nodiscard]] Vec2 interpolated() const noexcept;
    [[nodiscard]] double alpha() const noexcept { return accumulator_ / step; }
    [[nodiscard]] unsigned dropped() const noexcept { return dropped_; }
    [[nodiscard]] double discarded_seconds() const noexcept { return discarded_; }
    const Config& config() const noexcept { return config_; }
    Vec2 facing() const noexcept { return unit(state_.previous_facing+(state_.facing-state_.previous_facing)*alpha()); }
    gameplay::Sandbox& sandbox() noexcept { return sandbox_; }
    const gameplay::Sandbox& sandbox() const noexcept { return sandbox_; }
    void set_sandbox(bool enabled) noexcept;
    void set_duel(bool enabled) noexcept;
    void set_team(bool enabled) noexcept;
    void set_match(bool enabled) noexcept;
    gameplay::Match& match() noexcept {return match_;}
    const gameplay::Match& match() const noexcept {return match_;}
    void match_begin() noexcept {if(match_.enabled&&!paused_){match_.begin(team_,sandbox_,ball_,config_);sync_team_state();}}
    bool accepts_actions() const noexcept {return !paused_&&(!match_.enabled||match_.playing());}
    gameplay::Team& team() noexcept {return team_;}
    const gameplay::Team& team() const noexcept {return team_;}
    void team_switch() noexcept {if(team_.enabled&&accepts_actions()&&!sandbox_.terminal()){team_.switch_player(ball_);sync_team_state();}}
    gameplay::Duel& duel() noexcept {return duel_;}
    const gameplay::Duel& duel() const noexcept {return duel_;}
    void duel_shield(bool held) noexcept {duel_.shield=held&&!paused_&&duel_.enabled;team_.shield=held&&accepts_actions()&&team_.enabled;}
    void duel_tackle() noexcept {if(accepts_actions()&&!sandbox_.terminal()){if(team_.enabled)team_.tackle();else duel_.tackle();}}
    void restart_drill() noexcept;
    void football_action(gameplay::Action action) noexcept { if(accepts_actions()||action==gameplay::Action::Cancel)sandbox_.command(action); }
    physics::Ball& ball() noexcept { return ball_; }
    const physics::Ball& ball() const noexcept { return ball_; }
    surface::Kind surface_kind()const{return surface_;}
    const surface::Particles& particles()const{return particles_;}
    void set_surface(surface::Kind kind) noexcept;
private:
    surface::Kind surface_=surface::Kind::Dirt;
    surface::Particles particles_{};
    void effects(unsigned ground,bool moving) noexcept;
    physics::Ball ball_{};
    gameplay::Sandbox sandbox_{};
    gameplay::Duel duel_{};
    gameplay::Team team_{};
    gameplay::Match match_{};
    void sync_team_state() noexcept {unsigned ticks=state_.ticks;state_=team_.players[team_.active];state_.ticks=ticks;}
    void tick(Input input) noexcept;
    Config config_{};
    State state_{};
    double accumulator_{}, discarded_{};
    unsigned dropped_{};
    bool paused_{};
};
}
