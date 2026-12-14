#pragma once
#include "mesh.hpp"
#include "macchina_car_aero.hpp"
#include "macchina_car_cockpit.hpp"
#include "macchina_car_helmet.hpp"
#include "macchina_car_livery.hpp"
#include "macchina_car_wheels.hpp"

namespace macchina {
// Append in a local right-handed frame. Both exhibits face -X, with their
// support surfaces at Y=0. Keep them separate so the vitrine can be rotated.
// Optional separate buffers let the road car articulate its wheels. A null
// pair retains the exhibit's tyre pads, shadows and original append order.
inline void racecarParts(Mesh&m,Mesh* wheels,Mesh* controls){
 using namespace car_detail;
 floorAndTail(m);
 for(float s:{-1.f,1.f}){
  forebody(m,s);sill(m,s);engineCover(m,s);radiator(m,s);
  frontWing(m,s);vane(m,s);
  int i=s<0?0:2;
  suspension(m,false,s,wheels?wheels+i:nullptr);
  suspension(m,true,s,wheels?wheels+i+1:nullptr);
 }
 rearWing(m);cockpit(m,controls);livery(m);
}
inline void racecar(Mesh&m){racecarParts(m,nullptr,nullptr);}
inline void helmet(Mesh&m){car_detail::DisplayHelmet{}.build(m);}
} // namespace macchina
