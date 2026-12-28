#pragma once
#include "gameplay/football/duel.hpp"

namespace futebol::gameplay {
// Positions in fractions of the pitch half-length and half-width.
// Slot zero is the keeper. The remaining lines form a 4-3-3.
struct Formation11 {
    static constexpr int per_side = 11;
    static constexpr Vec2 home_slots[per_side] = {
        {-.93, 0},
        {-.54, -.77}, {-.63, -.25}, {-.63, .25}, {-.54, .77},
        {-.34, 0}, {-.15, -.40}, {-.15, .40},
        {.12, -.72}, {.18, 0}, {.12, .72}
    };
    static constexpr Vec2 home(int slot, bool away, const Config& field) {
        const double sign = away ? -1 : 1;
        return {sign * home_slots[slot].x * field.half_length,
                sign * home_slots[slot].z * field.half_width};
    }
};
}
