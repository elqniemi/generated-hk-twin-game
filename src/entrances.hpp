#pragma once
#include "base.hpp"

// A labelled exit can point to multiple physically separate openings. Prefer
// the measured doorway whose approach, platform and return walks all passed.
struct Entrance {
 string label;
 int door=-1,walkway=0,grade=0,nearby=0;
 vec3 at{},spawn{};
 int rank()const{return grade*10-nearby-(walkway==4?2:walkway?1:0);}
};
struct Entrances {
 vector<vector<Entrance>> byStation;
 vector<Entrance> primary;
 void load(){
  if(!byStation.empty())return;
  byStation.resize(db.stations.size());
  primary.resize(db.stations.size());
  std::ifstream in("data/exits.txt");
  if(!in)throw std::runtime_error("Missing station entrance catalogue");
  Entrance e;string code;
  while(in>>code>>e.label>>e.door>>e.walkway>>e.grade>>e.nearby
          >>e.at.x>>e.at.y>>e.at.z>>e.spawn.x>>e.spawn.y>>e.spawn.z){
   int station=db.ids.at(code);
   if(primary.at(station).door<0&&e.grade>=4)primary[station]=e;
   auto&rows=byStation.at(station);
   auto it=std::find_if(rows.begin(),rows.end(),[&](const Entrance&a){return a.label==e.label;});
   if(it==rows.end())rows.push_back(e);
   else if(it->rank()<e.rank())*it=e;
  }
  for(auto&v:byStation)std::sort(v.begin(),v.end(),[](auto&a,auto&b){return a.label<b.label;});
 }
 const vector<Entrance>& rows(int id){load();return byStation.at(id);}
 const Entrance& arrival(int id){load();return primary.at(id);}
 const Entrance* byName(int id,const string&name){
  for(const auto&e:rows(id))if(e.label==name)return &e;
  return nullptr;
 }
};
inline Entrances entrances;
