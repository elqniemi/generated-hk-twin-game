#pragma once
#include "ferry_deck.hpp"
#include "render.hpp"

namespace ferry::vessel {
// Four cached seat banks share the same world draw as their occupants.
// Transform the six camera planes once. This does not rebuild a tile
// occlusion buffer or upload a per-frame instance list as the hull turns.
struct Sight {
 vec3 eye;
 array<vec4,6> planes;
 Sight(const Camera&c,const mat4&frame){
  mat3 local=transpose(mat3(frame));
  eye=local*(c.eye-vec3(frame[3]));
  for(int i=0;i<6;i++)planes[i]=vec4(local*vec3(c.planes[i]),c.planes[i].w);
 }
 bool intersects(vec3 lo,vec3 hi)const{
  vec3 center=(lo+hi)*.5f-eye,half=(hi-lo)*.5f;
  for(vec4 plane:planes){
   vec3 n(plane);
   if(dot(center,n)+plane.w+dot(half,abs(n))<-.04f)return false;
  }
  return true;
 }
 // Clip the cone from the eye through a bank's bounding box against the
 // actual stair aperture in the dividing deck. If it can go round an
 // outside edge instead, conservatively retain the bank for the pier view.
 bool throughDeck(const Spec&v,vec3 lo,vec3 hi)const{
  constexpr float margin=.028f;
  float y=v.upper-.102f;
  if((eye.y>=y&&hi.y>=y)||(eye.y<=y&&lo.y<=y))return true;
  float a=(y-eye.y)/(lo.y-eye.y),b=(y-eye.y)/(hi.y-eye.y);
  float near=min(a,b),far=max(a,b);
  vec2 p=flat(eye),l=flat(lo)-p,h=flat(hi)-p;
  vec2 low=p+min(l*near,l*far),high=p+max(h*near,h*far);
  float width=v.beam*.5f-.128f;
  if(low.x< -width||high.x>width||
     low.y<deck::start(v,false)+margin||high.y>deck::end(v,false)-margin)return true;
  constexpr vec2 openingLo(-deck::stairHalf-margin,deck::stairFoot-margin);
  constexpr vec2 openingHi(deck::stairHalf+margin,deck::stairHead+margin);
  if(!intersects(xyz(openingLo,y-.025f),xyz(openingHi,y+.025f)))return false;
  // For a fixed interpolation t, projected lower and upper limits are
  // p + t*l and p + t*h. The same t must satisfy all four inequalities.
  auto clip=[&](float slope,float limit){
   if(abs(slope)<.00001f)return limit>=-.00001f;
   if(slope<0)near=max(near,limit/slope);
   else far=min(far,limit/slope);
   return near<=far;
  };
  return clip(l.x,openingHi.x-p.x)&&clip(-h.x,p.x-openingLo.x)&&
         clip(l.y,openingHi.y-p.y)&&clip(-h.y,p.y-openingLo.y);
 }
 int visible(const Spec&v)const{
  int mask=0;
  for(int k=0;k<4;k++){
   bool upper=k>=2;
   float x0=deck::inboard(v)-.234f,x1=deck::outboard(v)+.234f;
   float y=upper?v.upper:v.deck;
   vec3 lo={k%2?x0:-x1,y,1e5f},hi={k%2?x1:-x0,y+1.546f,-1e5f};
   for(const auto&row:deck::rows(v))if(row.upper==upper){
    lo.z=min(lo.z,row.z-.802f);
    hi.z=max(hi.z,row.z+.802f);
   }
   if(intersects(lo,hi)&&throughDeck(v,lo,hi))mask|=1<<k;
  }
  return mask;
 }
};
} // ferry::vessel
