#pragma once
#include "ferry_routes.hpp"

// Both directions of a crossing are part of the ordinary transit timetable.
// An arriving ship becomes the next departing ship at the same berth.
// The two tracks diverge in open water and merge only on final approach.
namespace ferry {
inline float lane(const Route& r,float s){
 float d=min(s,r.length-s);
 return 18.f*(r.star?smoothstep(120.f,380.f,d):smoothstep(.23f,.41f,d/r.length));
}
inline vec3 track(const Route&r,float s,bool inbound){
 // A long tangent keeps the offset continuous through sampled waypoints.
 vec3 d=unit(r.pos(s+52)-r.pos(s-52));
 return r.pos(s)+out(d)*((inbound?-1.f:1.f)*lane(r,s));
}
template<class Line>void sailing(Line&line,int crossing,bool inbound){
 const auto&route=routes()[crossing];
 const auto&a=route.stops[inbound],&b=route.stops[!inbound];
 line.crossing=crossing;line.inbound=inbound;
 line.id="ferry-"+route.code+(inbound?"-2":"-1");
 line.code=crossing==0?"CC":crossing==1?"PC":"STAR";
 line.origin=a.name;line.destination=b.name;line.destinationZh=b.zh;
 line.side={a.side,b.side};
 float step=route.star?2.45f:7.8f;
 int n=int(ceil(route.length/step));
 line.path.reserve(n+1);line.chain.reserve(n+1);line.axes.reserve(n+1);
 for(int i=0;i<=n;i++){
  float s=route.length*(float(inbound?n-i:i)/n);
  auto p=track(route,s,inbound);
  if(i)line.length+=dist(p,line.path.back());
  line.path.push_back(p);line.chain.push_back(line.length);
  line.low=min(line.low,flat(p));line.high=max(line.high,flat(p));
  // Hull heading and velocity differ when a double-ended ferry reverses,
  // and during a catamaran's low-speed turn outside a berth.
  auto d=route.heading(s,inbound);
  if(lane(route,s)>0){
   auto tangent=unit(track(route,s+13,inbound)-track(route,s-13,inbound));
   d=dot(d,tangent)<0?-tangent:tangent;
  }
  line.axes.push_back(d);
 }
 line.stops={{a.name,a.gate,0,a.zh,0,0,0},{b.name,b.gate,line.length,b.zh,0,0,n}};
 // Durations are representative, not a live timetable. Fit the open-sea
 // cruise speed while respecting the harbour and the two slow approaches.
 float crossingTime=crossing==0?2250.f:crossing==1?1650.f:540.f;
 float dwell=route.star?14.f:22.f;
 line.interval=crossingTime+dwell*2;
 line.phase=crossing==0?27.f:crossing==1?256.f:11.f;
 auto&timing=line.timing;
 timing.resize(n+1);
 vector<float> limits(n+1);
 for(int i=1;i<n;i++){
  float d=min(line.chain[i],line.length-line.chain[i]);
  float bend=length(line.axes[i+1]-line.axes[i-1])/(line.chain[i+1]-line.chain[i-1]);
  float approach=route.star?mix(1.7f,5.5f,smoothstep(20.f,205.f,d)):
     mix(2.4f,5.f,smoothstep(150.f,252.f,d))+10.f*smoothstep(300.f,854.f,d);
  limits[i]=min(approach,sqrt(.46f/max(bend,.0001f)));
 }
 auto solve=[&](float cruise){
  for(int i=0;i<=n;i++)timing[i].speed=min(limits[i],cruise);
  for(int i=n-1;i>=0;i--)
   timing[i].speed=min(timing[i].speed,sqrt(sq(timing[i+1].speed)+.38f*(line.chain[i+1]-line.chain[i])));
  timing[0]={0,0,dwell};
  double t=dwell;
  for(int i=1;i<=n;i++){
   float dx=line.chain[i]-line.chain[i-1],prev=timing[i-1].speed;
   auto&sample=timing[i];
   sample.speed=min(sample.speed,sqrt(sq(prev)+.34f*dx));
   t+=2*dx/(prev+sample.speed);sample.arrival=sample.departure=float(t);
  }
  return float(t-dwell);
 };
 float low=1.f,high=15.f;
 for(int k=0;k<19;k++){
  float speed=(low+high)*.5f;
  if(solve(speed)>crossingTime)low=speed;else high=speed;
 }
 if(abs(solve(high)-crossingTime)>.1f)throw std::runtime_error("Cannot fit sailing time for "+line.id);
 line.stops[0].departure=dwell;
 timing[n].arrival=line.stops[1].arrival=crossingTime+dwell;
 timing[n].departure=line.stops[1].departure=line.interval;
}
}
