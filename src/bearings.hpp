#pragma once
#include "base.hpp"

// A support belongs to a surveyed span, regardless of which tiles are
// currently visible. Its physical address can be in a different tile.
namespace bearings {
enum Kind : u16 {Road,Walkway,Metro,LightRail,Station};
struct Span {
 u32 id;
 float phase;
 Kind kind;
 bool operator<(const Span&b)const{
  if(kind!=b.kind)return kind<b.kind;
  if(id!=b.id)return id<b.id;
  return phase<b.phase;
 }
};
// Seat is the contact with the soffit, r points across the deck.
// A post can sit off centre to leave the travel envelope clear.
struct Pier {
 vec3 seat,r;
 float grade,width,depth,span,run,drop,offset;
 vec3 post()const{return seat+r*offset;}
 vec3 along()const{return out(r)-Y*grade;}
 float low()const{return seat.y-drop-abs(grade)*run*.5f;}
 vec3 base()const{
  // Embed the entire footing. An uphill centre sample on its own leaves
  // the downhill face hanging over the pavement, especially on trails.
  auto c=post();float y=db.ground(c);
  for(float x:{-.5f,0.f,.5f})for(float z:{-.5f,0.f,.5f})
   y=min(y,db.ground(c+r*(x*width)+out(r)*(z*depth)));
  return at(c,y-.09f);
 }
 // Short, overlapping capsules approximate the chamfered section without
 // turning a wide support into a single oversize circular obstruction.
 template<class Emit>void collision(Emit emit)const{
  auto c=base(),axis=width>=depth?r:out(r);
  float radius=min(.245f,min(width,depth)*.5f);
  auto half=axis*(max(width,depth)*.5f-radius);
  float reach=min(width,depth)*.5f-radius;
  int count=max(1,int(ceil(2*reach/(radius*1.41f))));
  for(int j=0;j<=count;j++){
   auto q=c+out(axis)*(reach*(2.f*j/count-1));
   emit(q-half,q+half,radius,seat.y-q.y);
   if(reach<=.001f)break;
  }
 }
};
// Full precision for the contact point. Centimetre-scale losses here
// would be visible at the seam between a sloping deck and its bearing.
struct Packed {
 vec3 seat;
 int16_t angle,grade,offset;
 u16 width,depth,span,run,drop;
 Pier get()const{
  float a=angle*.0001f;
  return {seat,{cos(a),0,sin(a)},grade*.0001f,width*.001f,depth*.001f,
          span*.001f,run*.001f,drop*.001f,offset*.001f};
 }
};
static_assert(sizeof(Packed)==28,"Packed bearing");
struct Index {
 struct Row {Span span;u32 start;u16 count;};
 vector<Row> rows;
 vector<Packed> sites;
 vector<pair<Key,u32>> physical;
 Index(){
  auto file=db.grade.decode({1000,0});Reader r(file);
  while(r.more()){
   Span owner{r.get<u32>(),r.get<float>(),r.get<Kind>()};
   auto n=r.get<u16>();
   if(!n||owner.kind>Station||(!rows.empty()&&!(rows.back().span<owner)))
    throw std::runtime_error("Invalid support order");
   rows.push_back({owner,u32(sites.size()),n});
   sites.resize(sites.size()+n);r.bytes(sites.data()+rows.back().start,sizeof(Packed)*n);
  }
  physical.reserve(sites.size());
  for(u32 j=0;j<sites.size();j++)physical.emplace_back(key(sites[j].get().post()),j);
  std::sort(physical.begin(),physical.end());
 }
 template<class Emit>void each(Span owner,Emit emit)const{
  auto it=std::lower_bound(rows.begin(),rows.end(),owner,[](const Row&r,Span k){return r.span<k;});
  if(it==rows.end()||owner<it->span)return;
  for(int j=0;j<it->count;j++)emit(sites[it->start+j].get());
 }
 template<class Emit>void collision(Key k,Emit emit)const{
  auto it=std::lower_bound(physical.begin(),physical.end(),std::make_pair(k,u32(0)));
  for(;it!=physical.end()&&it->first==k;++it)sites[it->second].get().collision(emit);
 }
};
inline const Index& survey(){static const Index index;return index;}
}
