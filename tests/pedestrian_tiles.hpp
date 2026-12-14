#pragma once
#include "approach.hpp"

// The same physical surfaces as a streamed city neighbourhood, without drawing.
inline void pedestrianTiles(City&city,vec3 focus){
  Key q=key(focus);
  for(int x=q.first-1;x<=q.first+1;x++)for(int z=q.second-1;z<=q.second+1;z++){
   Key k{x,z};if(city.tiles.count(k))continue;
   auto t=std::make_unique<Tile>();t->k=k;t->lod=2;
   t->survey.load(k);t->survey.discardVectors();t->bank.load(k);
   t->hiking.load(k,2,[](const nature::HillRun&,const nature::HillFlight*){});
   t->roads=db.streets.load(k);t->bank.filter(t->roads);
   t->paths=db.paths.load(k);t->bridges.edges=db.structures.load(k);
   t->buildings=db.blocks.load(k);t->bank.fit(t->buildings);
   auto&b=t->buildings;b.erase(std::remove_if(b.begin(),b.end(),natureOpenBay),b.end());
   city.tiles.emplace(k,std::move(t));
  }
 }
