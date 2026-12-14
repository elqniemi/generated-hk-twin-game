#pragma once
#include "base.hpp"

namespace ferry::pier {
// Waterfront edge from the same OSM ways used by the Central landmarks.
inline constexpr vec3 coast[]={{-870.37f,0,3420.17f},{-782.77f,0,3440.79f},{-687.74f,0,3465.25f},
   {-593.55f,0,3490.71f},{-499.45f,0,3520.62f},{-407.04f,0,3553.43f},
   {-341.87f,0,3582.02f},{-249.58f,0,3624.48f}};
constexpr float quayHeight=4.55f,quayWidth=8.46f,rampHeight=5.51f,rampWidth=19.1f;
inline vector<vec3> edge(int layer){return {coast[layer-55],coast[layer-56]};}

// The covered west stair starts 63 cm outside the simplified seawall.
// Extend its level stone landing over the water to the surveyed heel.
constexpr u32 westStair=250019842;
constexpr float stairLeft=28.38f,stairRight=35.28f,stairDepth=2.21f;
}
