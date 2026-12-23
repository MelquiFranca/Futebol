#pragma once
#include "renderer/playground.hpp"
namespace futebol::render::characters {
enum class Joint : unsigned { Pelvis, Spine, Chest, Neck, Head, ShoulderL, ElbowL, WristL, ShoulderR, ElbowR, WristR, HipL, KneeL, AnkleL, HipR, KneeR, AnkleR, PalmL, PalmR, ThumbL, ThumbR, FingersL, FingersR, ToeL, ToeR, Count };
struct RestJoint {int parent; V3 position;};
inline constexpr RestJoint rest_rig[]={
 {-1,{0,.97f,0}},{0,{0,1.15f,0}},{1,{0,1.34f,0}},{2,{0,1.49f,0}},{3,{0,1.65f,0}},
 {2,{0,1.32f,.256f}},{5,{-.009f,1.15f,.34f}},{6,{.008f,.88f,.46f}},
 {2,{0,1.32f,-.256f}},{8,{-.009f,1.15f,-.34f}},{9,{.008f,.88f,-.46f}},
 {0,{0,.94f,.115f}},{11,{0,.52f,.115f}},{12,{0,.09f,.115f}},
 {0,{0,.94f,-.115f}},{14,{0,.52f,-.115f}},{15,{0,.09f,-.115f}}, {7,{.008f,.83f,.475f}},{10,{.008f,.83f,-.475f}}, {17,{.038f,.81f,.455f}},{18,{.038f,.81f,-.455f}}, {17,{.008f,.765f,.49f}},{18,{.008f,.765f,-.49f}}, {13,{.15f,.035f,.115f}},{16,{.15f,.035f,-.115f}}
};
static_assert(sizeof(rest_rig)/sizeof(rest_rig[0])==unsigned(Joint::Count));
}
