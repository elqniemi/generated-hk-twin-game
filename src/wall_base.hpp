#pragma once
#include "mesh.hpp"

// One extra horizontal plane in the street irradiance texture. The ground
// here has twice the lateral resolution of the light field. A signed
// distance interpolates across the wall without pushing a dark border a
// whole metre onto the sidewalk. Ignore towers raised above an open plaza.
struct WallBase {
 struct Sample {
  float ground,wall=2.f,obstruction=0;
 };
 int size=0;
 vec2 origin{};
 vector<Sample> samples;
 template<class Grade> void begin(vec3 centre,int width,Grade grade){
  size=width;
  origin=flat(centre)-vec2((size-1)*.5f);
  samples.resize(size*size);
  for(int z=0;z<size;z++)for(int x=0;x<size;x++)
   samples[z*size+x]={grade(xyz(origin+vec2(x,z)))};
 }
 void add(const vector<vec3>&polygon,float base,float top){
  if(polygon.size()<3||top-base<1.2f)return;
  vec2 a=flat(polygon.back())-origin;
  for(const vec3&p:polygon){
   vec2 b=flat(p)-origin;
   vec2 lo=min(a,b)-2.f,hi=max(a,b)+2.f;
   if(hi.x<0||hi.y<0||lo.x>=size||lo.y>=size){a=b;continue;}
   vec2 delta=b-a;
   float extent=length(delta);
   if(extent<.03f){a=b;continue;}
   vec2 along=delta/extent,normal(along.y,-along.x);
   int x0=max(0,int(ceil(lo.x))),x1=min(size-1,int(floor(hi.x)));
   int z0=max(0,int(ceil(lo.y))),z1=min(size-1,int(floor(hi.y)));
   for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++){
    auto&s=samples[z*size+x];
    if(base>s.ground+.52f||top<s.ground+1.23f)continue;
    vec2 d=vec2(x,z)-a;
    float t=dot(d,along);
    vec2 v=d-along*clamp(t,0.f,extent);
    float d2=dot(v,v);
    if(d2>=4.f)continue;
    float r=sqrt(d2);
    // Same outward normal as Edge. Integrate the angular extent of the
    // nearby walls to distinguish a deep corner from an isolated pier.
    float signedR=dot(v,normal)<0.f?-r:r;
    if(r<abs(s.wall)||(r==abs(s.wall)&&signedR>s.wall))s.wall=signedR;
    float inverse=1.f/(.36f+r);
    auto coverage=[](float u){return u/(1.f+abs(u));};
    float angle=coverage(t*inverse)+coverage((extent-t)*inverse);
    s.obstruction+=.544f*angle*sq(1.f-.25f*d2);
   }
   a=b;
  }
 }
 void encode(u32*out,float minimum,float height)const{
  for(const auto&s:samples){
   // RG encodes elevation as a *linear* 16-bit pair so hardware
   // bilinear interpolation also works across a low-byte carry.
   float y=clamp((s.ground-minimum)/height,0.f,1.f);
   u32 level=u32(y*65535.f+.5f);
   *out++=(level>>8)|((level&255)<<8)|
          (u32((s.wall+2.f)*63.75f+.5f)<<16)|
          (u32(min(1.f,s.obstruction)*255.f+.5f)<<24);
  }
 }
};
