#pragma once
#include "surface_clearance.hpp"

namespace surface {
// Profiles are keyed by the original street way and distance. Unlike a
// nearest-service lookup this covers sidings, junctions and the full run
// past a terminus. The lateral error of the route pack is below 1 cm.
struct RailProfiles {
 struct Track {
  vector<vec3> path;
  vector<u8> flags; // per edge, 1 paved crossing, 2 Light Rail
  vector<float> piers,masts;
  template<class Emit>void supports(Emit emit)const{
   float start=0;
   size_t i=0;
   for(size_t j=1;j<path.size()&&i<piers.size();j++){
    auto a=path[j-1],b=path[j];
    float step=dist(a,b);if(step<.001f)continue;
    while(i<piers.size()&&piers[i]<=start+step){
     auto p=mix(a,b,(piers[i++]-start)/step);
     emit(db.floorPoint(p,-.08f),p-Y*.45f);
    }
    start+=step;
   }
  }
 };
 map<pair<u32,float>,Track> tracks;
 struct Edge {vec3 a,b;bool light;};
 map<Key,vector<Edge>> cells;
 std::set<Key> tiles;
 static Key cell(vec3 p){return {int(floor(p.x/8)),int(floor(p.z/8))};}
 RailProfiles(){
  auto bytes=railSurvey().decode({1000,1});Reader r(bytes);
  while(r.more()){
   auto id=r.get<u32>();auto phase=r.get<float>();
   auto count=r.get<u16>();auto piers=r.get<u8>(),masts=r.get<u8>();
   if(count<2)throw std::runtime_error("Invalid rail profile");
   auto&track=tracks[{id,phase}];
   track.path.resize(count);track.flags.resize(count-1);
   track.piers.resize(piers);track.masts.resize(masts);
   r.bytes(track.path.data(),count*sizeof(vec3));r.bytes(track.flags.data(),count-1);
   r.bytes(track.piers.data(),piers*sizeof(float));r.bytes(track.masts.data(),masts*sizeof(float));
   for(int i=1;i<count;i++){
    auto a=track.path[i-1],b=track.path[i];
    auto lo=cell(min(a,b)-.04f),hi=cell(max(a,b)+.04f);
    for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++)
     cells[{x,z}].push_back({a,b,bool(track.flags[i-1]&2)});
    auto first=key(min(a,b)-6.f),last=key(max(a,b)+6.f);
    for(int x=first.first;x<=last.first;x++)for(int z=first.second;z<=last.second;z++)
     tiles.emplace(x,z);
   }
  }
 }
 float height(vec3 p)const{
  auto found=cells.find(cell(p));
  float y=p.y,best=.04f;
  if(found!=cells.end())for(const auto&e:found->second){
   auto q=foot(p,e.a,e.b);
   // At a stacked crossing the two lines may have the same plan position.
   // Use the route's nominal elevation to distinguish those candidates.
   float score=dist(p,q)+abs(q.y-p.y)*.004f;
   if(score<best)y=q.y,best=score;
  }
  return y;
 }
};
inline const RailProfiles& railProfiles(){
 static const RailProfiles profiles;
 return profiles;
}
}
