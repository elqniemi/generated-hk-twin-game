#pragma once
#include "base.hpp"
namespace nature {
constexpr u32 lugardViaduct=776756376u;
enum class Finish:u8 {Unknown,Concrete,Slab,Pavers,Stone,Setts,Asphalt,Earth,Gravel,Timber};
struct Habitat{
 Pack pack;
 unordered_map<u32,u8> ways;
 vector<u32> clearings,transport,woodlands,finishIds,routeIds;
 vector<u8> finishes,routes;
 static u8 lookup(const vector<u32>&ids,const vector<u8>&tags,u32 id){
  auto it=std::lower_bound(ids.begin(),ids.end(),id);
  return it==ids.end()||*it!=id?0:tags[size_t(it-ids.begin())];
 }
 Finish finish(u32 id)const{return Finish(lookup(finishIds,finishes,id));}
 // Bits 0 to 3 identify the MacLehose, Hong Kong, Wilson and Lantau
 // trails. The upper bits store a fallback path class for outdoor ways.
 u8 route(u32 id)const{return lookup(routeIds,routes,id)&15;}
 u8 path(u32 id)const{
  auto it=ways.find(id);
  return it==ways.end()?lookup(routeIds,routes,id)>>4:it->second;
 }
 static bool inGrid(const vector<u32>&grid,vec3 p,float cellSize){
  u32 cell=(u32(int(floor(p.x/cellSize)))<<16)|u16(int(floor(p.z/cellSize)));
  return std::binary_search(grid.begin(),grid.end(),cell);
 }
 bool low(vec3 p)const{return inGrid(clearings,p,4.f);}
 bool paved(vec3 p)const{return inGrid(transport,p,5.f);}
 Habitat(){
  pack.open("nature");
  auto data=pack.decode({-32768,-32768});Reader r(data);
  auto grid=[&](int z,vector<u32>&out){
   auto raw=pack.decode({-32768,z});
   if(raw.empty()||raw.size()%4)throw std::runtime_error("Invalid nature grid");
   out.resize(raw.size()/4);memcpy(out.data(),raw.data(),raw.size());
  };
  grid(-32767,clearings);grid(-32766,transport);grid(-32765,woodlands);
  auto tags=[&](int z,vector<u32>&ids,vector<u8>&values){
   auto raw=pack.decode({-32768,z});
   if(raw.size()%5)throw std::runtime_error("Invalid trail metadata");
   size_t count=raw.size()/5;
   ids.resize(count);
   if(count)memcpy(ids.data(),raw.data(),count*4);
   values.assign(raw.begin()+count*4,raw.end());
  };
  tags(-32764,finishIds,finishes);
  tags(-32763,routeIds,routes);
  ways.reserve(data.size()/5);
  while(r.more()){
   u32 id=r.get<u32>();ways[id]=r.get<u8>();
  }
 }
};
inline const Habitat& habitat(){static const Habitat data;return data;}
}
