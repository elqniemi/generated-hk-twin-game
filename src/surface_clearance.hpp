#pragma once
#include "base.hpp"

namespace surface {
// A building footprint includes the open street under a podium. Keep the
// measured roof while clearing the highest rail, contact wire and hangers
// beneath each of these Light Rail interchanges. Heights are in world metres
// and inferred from this track profile, not surveyed concourse elevations.
inline float stationBase(u32 id){
 switch(id){
  case 1105723874u:return 20.05f; // Tin Shui Wai
  case 1105779370u:               // YOHO Mall II, Yuen Long
  case 1105731864u:
  case 1105731773u:return 12.15f;
  case 1108522557u:return 22.05f; // Leung King Plaza
  case 1108523723u:return 24.50f; // Shan King North
  case 1108524342u:return 22.50f; // Shan King South
  case 1108524924u:               // Tuen Mun station
  case 1108524408u:return 17.45f;
  case 1108531832u:return 11.65f; // Hanford Plaza, Sam Shing
  case 1108531857u:               // Ocean Walk, Tuen Mun Ferry Pier
  case 1910280338u:
  case 1910280335u:return 12.55f;
  case 1109744460u:return 13.65f; // On Ting
  case 1910255109u:return 13.55f; // Tin Wing
  case 1108531660u:return 17.15f; // Siu Hong
  case 1108521733u:
  case 1108521911u:return 15.55f;
  default:return 0;
 }
}
inline void stationClearance(Feature&f){
 if(float base=stationBase(f.id)){
  f.a=max(f.a,base);
  // Three low connecting canopies were recorded as solid ground-level
  // sheds. Keep the canopies as thin overhead slabs.
  f.b=max(f.b,f.a+.29f);
 }
}
}
