#pragma once
#include "facade.hpp"
#include "facade_circuit.hpp"
#include "irradiance.hpp"

// Emit only into the local transport volume. Never evict a sign or headlamp
// from the light list just because an occupied apartment is close to the eye.
inline void facadeEmission(Irradiance& volume,const Feature& f,float night){
 if(night<.08f||f.sub>=3||f.b-f.a<5.6f||f.p.size()<3)return;
 auto low=volume.lower-vec3(3.2f),high=volume.lower+volume.span()+vec3(3.2f);
 if(f.b<low.y||f.a>high.y)return;
 Architecture t(f);
 bool office=t.curtain||t.arcade;
 int tint=int((Paint(frontage::towerGlass(t)).pack()>>8)&255);
 for(int i=0;i<int(f.p.size());i++){
  if(f.p[i].y<=0)continue;
  Edge e(f,i,t);
  if(e.w<1.9f||e.podium>=high.y||e.top<=e.podium+1.65f)continue;
  int columns=frontage::modules(e,t);
  float width=e.w/columns,pitch=(e.top-e.podium)/e.levels;
  if(pitch<2.f)continue;
  int first=max(0,int(floor((low.y-e.podium)/pitch)));
  int end=min(e.levels,int(ceil((high.y-e.podium)/pitch)));
  vec2 start=office?frontage::towerGrid(e,t):frontage::roomGrid(e);
  // Weight by aperture area. A row of narrow office lites has much the
  // same radiant flux per metre as a row of broad residential openings.
  float power=clamp(width*pitch*t.opening*(1-t.spandrel)*.024f,.025f,.19f)*night*night;
  for(int j=0;j<columns;j++){
   auto point=e.b+e.r*(width*(j+.5f))+e.n*1.1f;
   if(point.x<low.x||point.z<low.z||point.x>high.x||point.z>high.z)continue;
   for(int k=first;k<end;k++){
    int floor=e.levels-1-k;
    if(office&&floor>=t.firstRefuge()&&(floor-t.firstRefuge())%t.refugePitch()==0)continue;
    vec3 lamp=frontage::roomSource(int(start.x)+j,int(start.y)+e.levels-1-k,office,tint);
    if(lamp.x<.025f)continue;
    point.y=e.podium+(k+.556f)*pitch;
    volume.illuminate({point,lamp*power,3.2f});
   }
  }
 }
}
