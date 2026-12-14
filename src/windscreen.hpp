#pragma once
#include "surface_transit.hpp"

namespace surface {
// Dimensions in the native rig's side, up, forward coordinates. The two
// arms share a motor. All three calculations (swept glass, pivot motion
// and vertex positions) use the same curvature and local clock.
struct Windscreen {
 float sill,span,height,front,slope,crown,reach;
 static Windscreen of(Kind k){
  switch(k){
   case Kind::Minibus:return {1.124f,.798f,.919f,3.47f,0,.189f,.76f};
   case Kind::DoubleDecker:return {1.116f,.973f,1.04f,5.56f,0,.189f,.926f};
   case Kind::LightRail:return {1.517f,1.022f,1.10f,10.05634f,-.213f,0,.988f};
   case Kind::Tram:return {1.209f,.73f,.953f,4.443f,0,0,.705f};
   default:return {};
  }
 }
 float phase(float time,float rain)const{
  if(rain<.03f)return 0;
  // A brief dwell at the sill between strokes in light rain.
  float cycle=time*mix(.40f,.87f,rain);
  return min(1.f,(cycle-floor(cycle))*(1.59f-.59f*rain));
 }
 float angle(float t)const{return .117f+.655f*(1.f-cos(2.f*PI*t));}
 float surface(float x,float y)const{
  float u=x/span;
  // The actual bus screen is six planar segments across a crown. Use
  // their interpolated profile so the blade lip never penetrates it.
  float q=clamp(3.f*(u+1.f),0.f,6.f);
  float a=floor(q)/3.f-1.f;
  float profile=mix(1.f-a*a,1.f-sq(a+1.f/3),q-floor(q));
  float rise=clamp((y-sill)/height,0.f,1.f);
  return front+slope*(y-sill)+crown*(1.f-.75132f*rise)*profile;
 }
 vec3 point(float sign,float angle,float radius,float lift=0)const{
  float x=sign*(.024f+cos(angle)*radius),y=sill+.008f+sin(angle)*radius;
  return {x,y,surface(x,y)+.015f+lift};
 }
 void blades(Mesh&mesh,vec3 p,vec3 dir,float clock,float rain)const{
  if(span<=0)return;
  auto side=unit(out(dir)),up=unit(cross(side,dir));
  float a=angle(phase(clock,rain));
  const Paint rubber(0x0d1113),steel(0x263236,METAL),rivet(0x69716c,METAL);
  for(float sign:{-1.f,1.f}){
   auto pt=[&](float t,float lift=0.f){
    auto q=point(sign,a,reach*t,lift);
    return p+side*q.x+up*q.y+dir*q.z;
   };
   auto root=pt(0,.026f),joint=pt(.566f,.019f);
   auto bent=pt(.29f,.062f);
   mesh.bar(root,bent,.019f,.019f,steel);mesh.bar(bent,joint,.014f,.012f,steel);
   mesh.bar(joint,pt(.566f),.031f,.033f,rivet);
   auto prev=pt(.12f);
   for(int i=1;i<=5;i++){
    auto end=pt(.12f+i*.176f);
    mesh.bar(prev,end,.014f,.016f,rubber);
    prev=end;
   }
  }
 }
};
}
