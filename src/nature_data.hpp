#pragma once
#include "base.hpp"
namespace nature {
constexpr u32 lugardViaduct=776756376u;
enum class Finish:u8 {Unknown,Concrete,Slab,Pavers,Stone,Setts,Asphalt,Earth,Gravel,Timber};
struct Habitat{
 Pack pack;
 unordered_map<u32,u8> ways;
 vector<u32> clearings,transport,woodlands,finishIds;
 vector<u8> finishes;
 Finish finish(u32 id)const{
  auto it=std::lower_bound(finishIds.begin(),finishIds.end(),id);
  if(it==finishIds.end()||*it!=id)return Finish::Unknown;
  return Finish(finishes[size_t(it-finishIds.begin())]);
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
  auto surfaces=pack.decode({-32768,-32764});
  if(surfaces.size()%5)throw std::runtime_error("Invalid path finishes");
  size_t count=surfaces.size()/5;
  if(count){
   finishIds.resize(count);
   memcpy(finishIds.data(),surfaces.data(),count*4);
   finishes.assign(surfaces.begin()+count*4,surfaces.end());
  }
  ways.reserve(data.size()/5);
  while(r.more()){
   u32 id=r.get<u32>();ways[id]=r.get<u8>();
  }
 }
};
inline const Habitat& habitat(){static const Habitat data;return data;}
}
