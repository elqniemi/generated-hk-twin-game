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
inline void racecar(Mesh&m){
 using namespace car_detail;
 floorAndTail(m);
 for(float s:{-1.f,1.f}){
  forebody(m,s);sill(m,s);engineCover(m,s);radiator(m,s);
  frontWing(m,s);vane(m,s);
  suspension(m,false,s);suspension(m,true,s);
 }
 rearWing(m);cockpit(m);livery(m);
}
inline void helmet(Mesh&m){car_detail::DisplayHelmet{}.build(m);}
} // namespace macchina
