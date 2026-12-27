#pragma once
// SI units. X along the pitch, Z across it. The goal opening is measured
// between the inside faces, while capsules use the centre of each post.
namespace futebol::pitch {
inline constexpr double length=105,width=68,halfLength=length/2,halfWidth=width/2;
inline constexpr double goalWidth=7.32,goalHeight=2.44,postRadius=.055;
inline constexpr double postZ=goalWidth/2+postRadius,barY=goalHeight+postRadius;
inline constexpr double penaltyArea=16.5,goalArea=5.5,penaltySpot=11,circle=9.15;
inline constexpr double ballRadius=.11,ballMass=.43;
}
