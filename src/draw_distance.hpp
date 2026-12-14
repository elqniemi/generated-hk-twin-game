#pragma once
// Geometry selection uses the same fixed grid at all output resolutions.
// The far plane is shared by the camera, clip portals and the GLSL preamble.
namespace sight {
// A separate offline master can afford long shots through the harbour.
// The outer 928-cell skirt leaves 62,865 vertices in the entire horizon,
// within the existing 16-bit restart limit. Keep desktop/mobile unchanged.
#ifdef HARBOUR_FILM_MASTER
constexpr bool master=true;
#else
constexpr bool master=false;
#endif
constexpr float farPlane=master?18000.f:12800.f;
constexpr float skylineRange(int quality){
 return quality==3?(master?16800.f:11200.f):quality==2?8200.f:quality==1?4720.f:2340.f;
}
constexpr float landmarkDetail(int quality){
 return quality==3?(master?960.f:546.f):quality==0?145.f:420.f;
}
constexpr float skyLimit(int quality,int weather){
 float d=skylineRange(quality);
 if(master&&quality==3)return d;
 float limit=weather==3?4930.f:weather==0||weather==5?8360.f:d;
 return d<limit?d:limit;
}
constexpr int outerRing(int quality){
 // Number of 20 m height samples on each side, divisible by the last
 // ring's decimation factor. Leave room for the moving grid origin.
 return quality==3?(master?928:672):quality==2?560:quality==1?464:336;
}
constexpr int middleRing(int quality){
 return quality==3?(master?480:416):quality==2?368:quality==1?320:208;
}
}
