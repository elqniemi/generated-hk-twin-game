#pragma once
#include "base.hpp"

namespace macchina {
// Cushion contact points, followed by the direction of a seated patron.
// Bench and olive chairs run from far to near, ottomans from left to right.
struct SeatAnchor {vec3 p,facing;};
inline const array<SeatAnchor,7> loungePlaces{{
 {{-1.55f,.368f,-.846f},X},{{-1.55f,.393f,-.08f},X},{{-1.55f,.378f,.686f},X},
 {{1.485f,.309f,-.745f},unit(vec3(-1,0,.224f))},{{1.516f,.305f,.421f},unit(vec3(-1,0,-.16f))},
 {{-.342f,.411f,1.029f},-Z},{{.342f,.411f,1.047f},-Z}
}};
inline constexpr array<SeatAnchor,2> diningPlaces{{
 {{0,.436f,-.627f},Z},{{0,.436f,.627f},-Z}
}};

// Local metres. Exclude the walkable rug and soft contact shadows.
struct SeatingBounds {vec2 minXZ,maxXZ;};
inline constexpr array<SeatingBounds,6> loungeBounds{{
 {{-2.04f,-1.25f},{-1.10f, 1.09f}}, // bench
 {{  .90f,-1.28f},{ 2.04f,-.17f}},  // far armchair
 {{  .96f, -.15f},{ 2.05f, .96f}},  // near armchair
 {{ -.67f,  .72f},{ -.01f,1.34f}},  // left ottoman
 {{  .01f,  .74f},{  .67f,1.35f}},  // right ottoman
 {{ -.71f, -.92f},{  .71f, .53f}}   // coffee tables and decor
}};
inline constexpr SeatingBounds diningBounds{{-.42f,-.99f},{.42f,.99f}};
} // namespace macchina
