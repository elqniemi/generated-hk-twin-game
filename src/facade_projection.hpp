#pragma once
#include "scenery_clearance.hpp"

// A projection is a vertical prism growing out of a particular wall. Clip
// whole footprints in wall space, including oblique crossings and sloping
// ramps. A point query at the sign tip would miss a post in the bracket.
namespace frontage {
struct Projection {
 vec3 p,r,n;
 float half,top,room;
 Projection(vec3 base,vec3 axis,float width,float height,float reach):
   p(base),r(axis),n(out(axis)),half(width*.5f),top(p.y+height),room(reach){}
 bool clip(vec3 a,vec3 b,float radius,float limit,float&lo,float&hi)const{
  lo=0;hi=1;
  auto plane=[&](vec3 axis,float lower,float upper){
   float base=dot(a-p,axis),slope=dot(b-a,axis);
   if(abs(slope)<.00001f)return base>=lower&&base<=upper;
   float t=(lower-base)/slope,u=(upper-base)/slope;
   lo=max(lo,min(t,u));hi=min(hi,max(t,u));
   return lo<=hi;
  };
  return plane(r,-half-radius,half+radius)&&plane(n,.036f-radius,limit+radius);
 }
 // Recover the part of a swept body that actually overlaps in height.
 // On a steep stair the low end and high end can both be clear.
 void crossing(vec3 a,vec3 b,float radius,float below,float above,bool ground){
  float lo,hi;
  if(!clip(a,b,radius,room,lo,hi))return;
  vec3 start=mix(a,b,lo),end=mix(a,b,hi);
  if(ground){start.y=db.ground(start);end.y=db.ground(end);}
  if(max(start.y,end.y)+above<=p.y||min(start.y,end.y)-below>=top)return;
  if(abs(end.y-start.y)>.0001f){
   float l=(p.y-above-start.y)/(end.y-start.y),h=(top+below-start.y)/(end.y-start.y);
   auto first=mix(start,end,clamp(min(l,h),0.f,1.f));
   end=mix(start,end,clamp(max(l,h),0.f,1.f));
   start=first;
  }
  room=max(0.f,min(room,min(dot(start-p,n),dot(end-p,n))-radius-.046f));
 }
 void wall(const scenery::Building&b,u32 host){
  if(b.hi.y<=p.y||b.lo.y>=top)return;
  // Half the gap belongs to each frontage. This also keeps two opposing
  // signs from crossing when the adjacent block has not streamed in yet.
  float limit=room*2.f+.09f;
  auto middle=p+n*(.5f*limit),extent=abs(n)*(.5f*limit)+abs(r)*half;
  if(middle.x+extent.x<b.lo.x||middle.z+extent.z<b.lo.z||
     middle.x-extent.x>b.hi.x||middle.z-extent.z>b.hi.z)return;
  if(b.id!=host&&walkway::within(b.outline,p+n*.045f)){room=0;return;}
  auto a=b.outline.back();
  for(auto v:b.outline){
   float lo,hi;
   if(clip(a,v,0,limit,lo,hi)){
    float depth=min(dot(mix(a,v,lo)-p,n),dot(mix(a,v,hi)-p,n));
    room=max(0.f,min(room,.5f*(depth-.09f)));
   }
   a=v;
  }
 }
 float fit(u32 owner){
  if(!owner)return room;
  auto centre=p+n*(room*.5f);
  auto&field=scenery::local(centre);
  for(auto&b:field.mass)wall(b,owner);
  if(room<=0)return 0;
  float halfDepth=room*.5f;
  centre=p+n*halfDepth;
  float span=sqrt(sq(half)+sq(room*.5f));
  field.test(centre,span,[&](const scenery::Span&s,vec3,float){
   crossing(s.a,s.b,s.half,s.underside(),s.clearance(),!s.elevated());
   return room<=0;
  });
  // Transit can occupy a surveyed route that has no matching OSM lane.
  // Neither wide awnings nor long trusses may exceed the three-metre
  // traffic halo. Subdivide only the broad dimension for typical signs.
  int sections=max(1,int(ceil(half/1.94f))),rows=max(1,int(ceil(halfDepth/2.21f)));
  for(int i=0;i<sections&&room>0;i++)for(int j=0;j<rows&&room>0;j++){
   vec3 c=centre+r*(half*((2.f*i+1.f)/sections-1.f))
                +n*(halfDepth*((2.f*j+1.f)/rows-1.f));
   auto&traffic=streets::LaneClearance::get(key(c));
   traffic.test(c,sqrt(sq(half/sections)+sq(halfDepth/rows)),[&](const streets::LaneClearance::Segment&s,vec3){
    crossing(s.a,s.b,s.half,.08f,abs(s.body)+.13f,s.body<0);
    return room<=0;
   });
  }
  return room;
 }
};

// Most elevations clear in one sweep. Only split the blocked ones, first
// by vertical stack, then by floor, so a footbridge can hide a single cage
// without stripping every balcony above and below it.
struct WindowClearance {
 vec3 base,r;
 float width,pitch,module,reach,room;
 u32 owner;
 WindowClearance(vec3 p,vec3 axis,float w,float h,int columns,int floors,float wing,u32 building):
  base(p),r(axis),width(w),pitch(h/floors),module(w/columns),reach(1.594f+wing),room(reach),owner(building){
  room=Projection(base,r,width-.038f,h,reach).fit(owner);
 }
 float sweep(int column,int first,int count)const{
  if(room>=reach-.001f)return room;
  auto p=base+r*((column+.5f)*module-.5f*width)+Y*(pitch*first);
  return Projection(p,r,module-.038f,pitch*count,reach).fit(owner);
 }
 float opening(int column,int floor,float stack,float inset)const{
  float available=stack>=inset+1.521f?stack:sweep(column,floor,1);
  return max(0.f,available-inset);
 }
};
}
