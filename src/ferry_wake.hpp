#pragma once
#include "mesh.hpp"

namespace ferry::wake {
inline float traceLimit(float length){return 1.98f*length+52.f;}
// The path centre never travels more than traceLimit behind the ship.
// The widest ribbon then diverges by .338 metres per metre of travel.
inline float margin(float length,float beam){return .862f*beam+.338f*traceLimit(length);}

// Foam strips share edge vertices. Lateral UVs measure the distance
// across a streak and longitudinal UVs measure metres along its course.
// Negative emission on SHADOW marks a procedural wake for both renderers.
struct Ribbon {
 int previous=-1;
 void emit(Mesh&m,vec3 p,vec3 side,float width,float along,float strength,bool shade=false){
  int i=int(m.v.size());
  Paint paint(shade?0x0b1b22:0xbde1dd,SHADOW,(shade?-2.f:-.012f)-strength);
  m.vertex(p-side*width,Y,{-1,along},paint);
  m.vertex(p+side*width,Y,{1,along},paint);
  if(previous>=0){
   u32 j=unsigned(previous),k=unsigned(i);
   m.transparent.insert(m.transparent.end(),{j,j+1,k+1,j,k+1,k});
  }
  previous=i;
 }
};

template<class History>
inline void append(Mesh&m,vec3 centre,vec3 bow,float signedSpeed,float length,float beam,
                   bool twin,int lod,float distance,History history){
 float speed=abs(signedSpeed);
 vec3 forward=unit(horiz(bow))*(signedSpeed<0?-1.f:1.f),side=out(forward);
 float y=.756f+min(.152f,distance*.00031f);
 auto p=at(centre,y);
 if(lod){
  // Shape the penumbra around the actual waterline. The tunnel between
  // a pair of demi-hulls is shaded even when the engines are stopped.
  Ribbon shade;
  int n=lod>=2?12:6;
  for(int j=0;j<=n;j++){
   float t=float(j)/n;
   float taper=twin?smoothstep(0.f,.17f,t)*.22f:
                    smoothstep(.26f,.53f,abs(t-.5f))*.472f;
   shade.emit(m,p+forward*((.5f-t)*1.143f*length),side,beam*(.828f-taper),t,.953f,true);
  }
 }
 float thrust=smoothstep(.15f,twin?8.2f:5.2f,speed);
 if(thrust<.008f)return;
 int steps=lod==3?24:lod==2?16:lod?9:5;
 float lifetime=min(12.f,traceLimit(length)/max(1.f,speed));
 float dt=lifetime/steps;
 // Flaring bow wash continues past the transom in a pair of diverging
 // crests. Twin wave-piercing hulls also kick spray into the tunnel.
 Ribbon outer[2],inner[2],jet[2];
 int count=lod>=2?10:lod?6:3;
 for(int k=0;k<=count;k++){
  float t=float(k)/count;
  auto c=p+forward*(length*(.492f-.936f*t));
  float x=beam*(mix(twin?.335f:.014f,.459f,smoothstep(0.f,.274f,t))+t*.165f);
  float foam=thrust*smoothstep(0.f,.126f,t)*(1.09f-.51f*t);
  for(int j:{0,1}){
   float s=j?1.f:-1.f;
   outer[j].emit(m,c+side*(s*x),side,beam*(.061f+.176f*t),length*(t-1),foam);
   if(twin&&lod>=2)
    inner[j].emit(m,c+side*(s*beam*(.333f-.226f*t)),side,beam*(.032f+.128f*t),length*(t-1),foam*.63f);
  }
 }
 vec3 prev=p,tangent=forward;
 float chain=0.f;
 for(int k=0;k<=steps;k++){
  float t=float(k)/steps;
  if(k){
   auto past=at(history(dt*k),y);
   auto d=prev-past;
   float gap=glm::length(d);
   // A previous docking, reversal or timetable wrap must end the
   // wake instead of drawing a strip through the harbour.
   if(gap<.012f||gap>max(5.f,34.f*dt)||dot(tangent,d)<.49f*gap)break;
   tangent=unit(mix(tangent,d/gap,.72f));
   // A decelerating boat moved faster in the recent past. Clamp to
   // the actual range budget, fading the final pair of edge vertices.
   float remain=traceLimit(length)-chain;
   if(gap>=remain){
    prev=mix(prev,past,remain/gap);
    chain=traceLimit(length);
   }else{prev=past;chain+=gap;}
   t=max(t,chain/traceLimit(length));
  }
  auto n=out(tangent),stern=prev-tangent*(.444f*length);
  float fade=thrust*(1.f-smoothstep(.075f,1.f,t));
  for(int j:{0,1}){
   float s=j?1.f:-1.f;
   if(k){
    float x=beam*.624f+chain*(twin?.222f:.316f);
    outer[j].emit(m,stern+n*(s*x),n,beam*.237f+chain*.022f,chain,fade*(.584f-.266f*t));
   }
   if(j&&!twin)continue;
   float offset=twin?s*beam*.331f*(1.f-.34f*t):0.f;
   float spread=beam*(twin?.18f:.316f)+chain*(twin?.058f:.096f);
   float power=fade*(twin?.785f:.678f)*(1.f-.48f*t);
   jet[j].emit(m,stern+n*offset,n,spread,chain,power);
  }
  if(t>=1.f)break;
 }
}

// A pan can leave the hull behind but still look straight down its
// propeller wash. When the hull fails the frustum, bound the whole trace,
// then keep it only if the generated (possibly curved) path intersects.
template<class View,class History>
inline void draw(Mesh&m,const View&cam,bool showHull,vec3 centre,vec3 bow,float speed,
                 float length,float beam,bool twin,int lod,float distance,History history){
 if(!showHull){
  float radius=traceLimit(length)+.572f*length+margin(length,beam);
  vec3 extent(radius,1,radius);
  if(!cam.intersects(centre-extent,centre+extent))return;
 }
 auto first=m.v.size(),mark=m.transparent.size();
 append(m,centre,bow,speed,length,beam,twin,lod,distance,history);
 if(showHull||first==m.v.size())return;
 vec3 lo=m.v[first].pos,hi=lo;
 for(size_t j=first+1;j<m.v.size();j++){
  lo=min(lo,m.v[j].pos);hi=max(hi,m.v[j].pos);
 }
 if(cam.intersects(lo-Y*.22f,hi+Y*.22f))return;
 m.v.resize(first);m.transparent.resize(mark);
}
} // ferry::wake
