#pragma once
#include "base.hpp"
#include "surface_clearance.hpp"

// Deck graph corrections are keyed by the original way and metre phase,
// including fragments owned by another tile. Never infer a crossing from
// just the currently visible road segments.
namespace highways {
// The station survey resolves two station outlines that the buildings
// import extruded across bus lanes. Prince Edward is below Nathan Road.
// The Long Ping concourse floor is at 13.44 m, over the interchange.
constexpr u32 princeEdward=1362559732u,longPing=1105727064u;
inline vector<Feature> streetBlocks(Key k){
 auto blocks=db.blocks.load(k);
 for(auto&f:blocks){
  if(f.id==longPing)f.a=13.44f-.57f;
  surface::stationClearance(f);
 }
 blocks.erase(std::remove_if(blocks.begin(),blocks.end(),[](const auto&f){
  return f.id==princeEdward;
 }),blocks.end());
 return blocks;
}
struct Plan {
 bool replace=false;
 vector<vec3> path;
 vector<float> piers;
 // Extra lane width at each path point, signed towards its outer edge.
 vector<float> taper;
 float gain(size_t i)const{return taper.empty()?0.f:taper.at(i);}
 vec3 first{},last{};
};
inline const Pack& survey(){
 static Pack file;
 if(file.file.empty())file.open("highways");
 return file;
}
inline float lampHeight(vec3 p){
 static const auto limits=[]{
  map<Key,float> result;
  auto bytes=survey().decode({1000,1});Reader r(bytes);
  while(r.more()){
   int x=r.get<int>(),z=r.get<int>();
   result[{x,z}]=r.get<float>();
  }
  return result;
 }();
 auto it=limits.find({int(round(p.x*100)),int(round(p.z*100))});
 return it==limits.end()?6.3f:it->second;
}
inline const Plan* plan(const Feature&f){
 if(f.k!=2||f.sub>6||(f.flags&96)!=32)return nullptr;
 static const auto plans=[]{
  map<pair<u32,float>,Plan> result;
  auto bytes=survey().decode({1000,0});Reader r(bytes);
  while(r.more()){
   auto id=r.get<u32>();auto phase=r.get<float>();
   auto count=r.get<int16_t>();auto n=r.get<u8>();
   auto&item=result[{id,phase}];item.replace=count>=0;
   if(count>0){item.path.resize(count);r.bytes(item.path.data(),count*sizeof(vec3));}
   item.piers.resize(n);r.bytes(item.piers.data(),n*sizeof(float));
  }
  // Both incoming lane bands and the widened carriageway terminate
  // on the same line, even when their tangents differ at the fork.
  auto joins=survey().decode({1000,2});Reader axes(joins);
  while(axes.more()){
   auto id=axes.get<u32>();auto phase=axes.get<float>();
   auto end=axes.get<int8_t>();
   auto&item=result.at({id,phase});
   (end?item.last:item.first)=xyz(axes.get<vec2>());
  }
  auto tapers=survey().decode({1000,3});Reader widths(tapers);
  while(widths.more()){
   auto id=widths.get<u32>();auto phase=widths.get<float>();
   auto&item=result.at({id,phase});
   item.taper.resize(item.path.size());
   widths.bytes(item.taper.data(),item.taper.size()*sizeof(float));
  }
  return result;
 }();
 auto it=plans.find({f.id,f.b});
 return it==plans.end()?nullptr:&it->second;
}
inline vector<Feature> load(Key k){
 auto ways=db.streets.load(k);
 for(auto&f:ways)if(auto p=plan(f);p&&p->replace)f.p=p->path;
 ways.erase(std::remove_if(ways.begin(),ways.end(),[](auto&f){return f.p.empty();}),ways.end());
 return ways;
}
// Both the mesh and the collision capsule use the same relocated supports.
template<class Emit>
void supports(const Feature&f,Emit emit){
 auto data=plan(f);
 float start=0,spacing=f.sub<=6?27.f:18.f;
 for(size_t i=1;i<f.p.size();i++){
  auto a=f.p[i-1],b=f.p[i];float l=dist(a,b);if(l<.05f)continue;
  if(!(f.flags&2048)){a=db.floorPoint(a,5.4f);b=db.floorPoint(b,5.4f);}
  auto place=[&](float t){
   vec3 deck=mix(a,b,t/l),foot=db.floorPoint(deck);
   float h=deck.y-foot.y-(f.sub<=6?.71f:.31f);
   float width=f.a;
   if(data)width+=abs(mix(data->gain(i-1),data->gain(i),t/l));
   if(h>=1.6f)emit(foot,deck,out(unit(horiz(b-a))),h,f.sub<=6?min(3.12f,width*.38f):.84f);
  };
  if(data){
   for(float t:data->piers)if(t>start&&t<=start+l)place(t-start);
  }else for(float t=spacing-fmod(f.b+start,spacing);t<=l;t+=spacing)place(t);
  start+=l;
 }
}
}
