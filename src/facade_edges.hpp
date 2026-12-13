#pragma once
#include "base.hpp"

namespace frontage {
// Some LandsD tower and podium solids touch the same section of pavement.
// The sidecar assigns that section to one edge while retaining the other
// solid above it. Its OSM observations are projected to the surviving edge.
struct Overlaps {
 unordered_map<uint64_t,float> clips;
 unordered_map<uint64_t,vector<Shop>> moved;
 static uint64_t key(u32 id,u16 edge){return (uint64_t(id)<<16)|edge;}
 Overlaps(){
  const char* path="data/facade_edges.hk";
  if(!std::ifstream(path,std::ios::binary))return;
  auto bytes=slurp(path);
  if(bytes.compare(0,4,"FEO1"))return;
  Reader r(bytes);r.cur+=4;
  u32 walls=r.get<u32>(),labels=r.get<u32>();
  for(u32 j=0;j<walls;j++){
   u32 id=r.get<u32>();u16 edge=r.get<u16>();
   clips.emplace(key(id,edge),r.get<float>());
  }
  for(u32 j=0;j<labels;j++){
   u32 id=r.get<u32>();u16 edge=r.get<u16>();
   moved[key(id,edge)].push_back({edge,r.get<float>(),r.get<u8>(),r.str()});
  }
 }
};
const Overlaps& overlaps(){
 static const Overlaps index;
 return index;
}
} // namespace frontage
