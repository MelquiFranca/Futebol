#pragma once
#include "gameplay/player/controller.hpp"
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
    physics::Ball& ball() noexcept { return ball_; }
    const physics::Ball& ball() const noexcept { return ball_; }
private:
    physics::Ball ball_{};
    void tick(Input input) noexcept;
    Config config_{};
    State state_{};
    double accumulator_{}, discarded_{};
    unsigned dropped_{};
    bool paused_{};
};
}
