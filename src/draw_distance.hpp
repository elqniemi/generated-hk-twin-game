#pragma once
// Geometry selection uses the same fixed grid at all output resolutions.
// The far plane is shared by the camera, clip portals and the GLSL preamble.
namespace sight {
constexpr float farPlane=12800.f;
constexpr float skylineRange(int quality){
 return quality==3?11200.f:quality==2?8200.f:quality==1?4720.f:2340.f;
}
constexpr float landmarkDetail(int quality){
 return quality==3?546.f:quality==0?145.f:420.f;
}
constexpr int outerRing(int quality){
 // Number of 20 m height samples on each side, divisible by the last
 // ring's decimation factor. Leave room for the moving grid origin.
 return quality==3?672:quality==2?560:quality==1?464:336;
}
constexpr int middleRing(int quality){
 return quality==3?416:quality==2?368:quality==1?320:208;
}
}
