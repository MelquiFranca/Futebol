#pragma once
#include "gameplay/football/duel.hpp"

namespace futebol::gameplay {
enum class Shape11 : unsigned { F433, F442, F4231, F352 };
enum class PositionRole : unsigned { Keeper, Fullback, CentreBack, Holding, Midfield, Wing, Striker };
struct TacticalPlan {
    Shape11 shape=Shape11::F433;
    double width=1, depth=0, pressure=.5, compactness=.5, transition=.5;
    static double bounded(double v,double lo,double hi,double fallback){
        return v==v?clamp_value(v,lo,hi):fallback;
    }
    void normalize(){
        if(static_cast<unsigned>(shape)>3)shape=Shape11::F433;
        width=bounded(width,.65,1.2,1);depth=bounded(depth,-1,1,0);
        pressure=bounded(pressure,0,1,.5);compactness=bounded(compactness,0,1,.5);
        transition=bounded(transition,0,1,.5);
    }
};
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
    static constexpr Vec2 slots442[per_side] = {
        {-.93,0}, {-.54,-.77},{-.63,-.25},{-.63,.25},{-.54,.77},
        {-.18,-.76},{-.26,-.24},{-.26,.24},{-.18,.76},{.16,-.22},{.16,.22}
    };
    static constexpr Vec2 slots4231[per_side] = {
        {-.93,0}, {-.54,-.77},{-.63,-.25},{-.63,.25},{-.54,.77},
        {-.31,-.23},{-.31,.23},{-.02,-.72},{-.02,.72},{.19,0},{-.03,0}
    };
    static constexpr Vec2 slots352[per_side] = {
        {-.93,0},{-.58,-.44},{-.66,0},{-.58,.44},{-.13,.82},
        {-.13,-.82},{-.32,0},{-.09,-.30},{-.09,.30},{.19,-.27},{.19,.27}
    };
    static constexpr PositionRole role(int slot,Shape11 shape){
        if(slot==0)return PositionRole::Keeper;
        if(shape==Shape11::F352){
            if(slot<=3)return PositionRole::CentreBack;
            if(slot<=5)return PositionRole::Wing;
            if(slot==6)return PositionRole::Holding;
            return slot>=9?PositionRole::Striker:PositionRole::Midfield;
        }
        if(slot==1||slot==4)return PositionRole::Fullback;
        if(slot==2||slot==3)return PositionRole::CentreBack;
        if(shape==Shape11::F442){
            if(slot>=9)return PositionRole::Striker;
            return slot==5||slot==8?PositionRole::Wing:PositionRole::Midfield;
        }
        if(shape==Shape11::F4231){
            if(slot==9)return PositionRole::Striker;
            if(slot<=6)return PositionRole::Holding;
            return slot==10?PositionRole::Midfield:PositionRole::Wing;
        }
        if(slot==5)return PositionRole::Holding;
        if(slot==9)return PositionRole::Striker;
        return slot>=8?PositionRole::Wing:PositionRole::Midfield;
    }
    static constexpr Vec2 home(int slot, bool away, const Config& field,Shape11 shape=Shape11::F433) {
        const double sign = away ? -1 : 1;
        const Vec2 p=shape==Shape11::F442?slots442[slot]:shape==Shape11::F4231?slots4231[slot]:shape==Shape11::F352?slots352[slot]:home_slots[slot];
        return {sign*p.x*field.half_length,sign*p.z*field.half_width};
    }
};
}
