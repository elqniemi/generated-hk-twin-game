#pragma once
#include "mesh.hpp"
#include "macchina_seating_layout.hpp"
#include "macchina_seating_dining.hpp"
#include "macchina_seating_lounge.hpp"
#include "macchina_seating_decor.hpp"

namespace macchina {
inline void lounge(Mesh&m){
 seating::rug(m);
 seating::tables(m);
 seating::ottoman(m,-1);
 seating::ottoman(m,1);
 seating::bench(m);
 for(int i:{3,4}){
  auto seat=loungePlaces[i];
  seating::armchair(m,at(seat.p,0),seat.facing,i==3?1.7f:5.3f);
 }
}
inline void dining(Mesh&m){
 seating::pedestal(m);
 seating::tableTop(m);
 seating::placeSetting(m);
 for(auto seat:diningPlaces)seating::diningChair(m,at(seat.p,0),seat.facing);
}
} // namespace macchina
