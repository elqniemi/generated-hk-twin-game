#pragma once
#include "base.hpp"

namespace estates {
enum Type {Wall=1,Fence,Gate,Plot,Entry,Bed,Well};
inline const Pack& survey(){
 static const Pack archive=[](){Pack p;p.open("estates");return p;}();
 return archive;
}
// Door matches are owned by the tile of the first footprint vertex. Share
// just the small edge/handedness index across streaming radius changes.
struct Frontage{int entry=-1;u16 shared=0;};
inline Frontage doorway(const Feature&f){
 Key k=key(f.p.front());
 if(!survey().index.count(k))return {};
 static map<Key,unordered_map<u32,Frontage>> doors;
 auto [it,inserted]=doors.try_emplace(k);
 if(inserted)for(auto&item:survey().load(k))
  if(item.sub==Entry)it->second.emplace(item.id,Frontage{item.flags,u16(item.a)});
 auto q=it->second.find(f.id);
 return q==it->second.end()?Frontage{}:q->second;
}
}
