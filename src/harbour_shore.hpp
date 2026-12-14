#pragma once
#include "harbour_water.hpp"
#include "quays.hpp"

namespace harbourWater {
// Draw a narrow strip at the coast once per streamed tile. UV.x measures
// distance from the waterline and UV.y converts a displaced wave height
// into the lateral run-up on a sloping beach. Vertical walls have no run-up.
struct BankEdge {
 vec3 p,sea;
 float width,run;
 vec3 nearPoint()const{return p-sea*(.16f*run*width);}
 vec3 farPoint()const{return p+sea*width;}
};
struct Shore {
 Key k;
 const quays::Strip&bank;
 bool wet(vec3 p)const{
  auto tile=key(p);
  auto*strip=tile==k?&bank:quays::cached(tile);
  float ground=db.ground(p);
  return (strip?strip->onBank(p,ground):ground)<level;
 }
 void fringe(Mesh&m,BankEdge a,BankEdge b,bool wall)const{
  if(len2(horiz(b.p-a.p))<.00025f)return;
  // At a tight inside corner, intersecting edge normals can invert a
  // strip. A common direction keeps both triangles on the water side.
  auto fixCorner=[&](){
   auto l=a.nearPoint(),r=b.nearPoint(),u=a.farPoint(),v=b.farPoint();
   float face=cross(u-l,r-l).y,back=cross(u-r,v-r).y;
   if(face*back>1.e-9f)return;
   vec3 n=out(unit(horiz(b.p-a.p)));
   a.sea=b.sea=dot(n,a.sea+b.sea)<0?-n:n;
  };
  fixCorner();
  // Keep the outside edge clear of an opposing wall or return.
  for(int i=0;!wet((a.farPoint()+b.farPoint())*.5f);i++){
   if(i==2)return;
   a.width*=.5f;b.width*=.5f;
   a.run*=2.f;b.run*=2.f;
   fixCorner();
  }
  Paint tag(0xc8d7ce,SHADOW,wall?-4.f:-5.f);
  auto base=u32(m.v.size());
  auto edge=[&](BankEdge e){
   m.vertex(at(e.nearPoint(),level+.052f),Y,{-.16f*e.run,e.run},tag);
   m.vertex(at(e.farPoint(),level+.052f),Y,{1.f,e.run},tag);
  };
  edge(a);edge(b);
  m.transparent.insert(m.transparent.end(),{base,base+1,base+2,base+2,base+1,base+3});
 }

 static BankEdge waterEdge(vec3 a,vec3 b,vec3 outward){
  // Always intersect in dry-to-wet order. The adjacent face then uses
  // the identical point and slope, including at a tile boundary.
  if(a.y<level)std::swap(a,b);
  vec3 p=mix(a,b,(a.y-level)/(a.y-b.y));
  auto n=db.groundNormal(p);
  vec3 d=horiz(n);
  float grade=clamp(length(d)/max(.001f,n.y),.154f,1.9f);
  float width=mix(2.74f,1.06f,smoothstep(.15f,.93f,grade));
  d=unit(d,outward);
  if(dot(d,outward)<.54f)d=outward;
  return {p,d,width,1.f/(grade*width)};
 }

 // Tag the measured terrain above the foreshore before any roads,
 // paths or building pads are appended. A short downhill query extends
 // rock up steep coastal banks without changing inland hill materials.
 void markBank(Mesh&m)const{
  for(auto&v:m.v){
   auto mat=v.color>>24;
   if(mat!=GROUND&&mat!=GRASS)continue;
   vec3 p=v.pos;
   if(p.y<level||p.y>24)continue;
   vec3 n=vec3(unpackSnorm4x8(v.normal));
   if(n.y>.997f||(n.y>.956f&&p.y>3.41f))continue;
   auto d=unit(horiz(n));
   for(float span:{5.f,11.f,19.f,28.f}){
    if(!wet(p+d*span))continue;
    float influence=1.f-smoothstep(9.f,32.f,span);
    v.emit=-influence;
    if(bank.segments.empty()&&n.y<.975f){
     // Spread highlights around a sharp change in section. The dry
     // contour and every terrain vertex stay at their surveyed height.
     vec3 average=db.groundNormal(p+X*4.f)+db.groundNormal(p-X*4.f)
                 +db.groundNormal(p+Z*4.f)+db.groundNormal(p-Z*4.f);
     float amount=.79f*influence*smoothstep(.025f,.217f,1.f-n.y);
     v.normal=packSnorm4x8(vec4(unit(mix(n,unit(average,Y),amount)),0));
    }
    break;
   }
  }
 }

 void build(Mesh&m)const{
  markBank(m);
  // The opaque triangles are exactly those used by terrain collision.
  // Exclude the quay replacement cells and every man-made feature.
  for(size_t j=2;j<m.idx.size();j+=3){
   const auto&v=m.v[m.idx[j-2]];
   u32 mat=v.color>>24;
   if(mat!=GROUND&&mat!=GRASS)continue;
   vec3 a=v.pos,b=m.v[m.idx[j-1]].pos,c=m.v[m.idx[j]].pos;
   bool dry=a.y>=level;
   if(dry==(b.y>=level)&&dry==(c.y>=level))continue;
   for(size_t i=j-2;i<=j;i++)m.v[m.idx[i]].emit=-1.f;
   if(dry==(b.y>=level))std::swap(a,c);
   else if(dry==(c.y>=level))std::swap(a,b);
   vec3 outward=unit(horiz(cross(b-a,c-a)));
   if(dot(outward,horiz(b-a))*(a.y-b.y)<0)outward=-outward;
   fringe(m,waterEdge(a,b,outward),waterEdge(a,c,outward),false);
  }
  // The surveyed hard edges replace the terrain on both sides. Sample
  // just off each wall to pick the seaward face and skip internal joins.
  for(auto&segment:bank.segments)if(segment.k==86){
   for(size_t i=1;i<segment.p.size();i++){
    vec3 a=segment.p[i-1],b=segment.p[i],mid=(a+b)*.5f;
    vec3 n=out(unit(horiz(b-a)));
    bool left=wet(mid+n*.31f),right=wet(mid-n*.31f);
    if(left==right)continue;
    if(right)n=-n;
    fringe(m,{a,n,.956f,0},{b,n,.956f,0},true);
   }
  }
 }
};
} // harbourWater
