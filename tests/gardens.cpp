#include "city.hpp"
#include <iostream>
static void ensure(bool ok,const char*what){
 if(!ok)throw std::runtime_error(what);
}
int main(){
 db.init();
 Pack map;map.open("gardens");
 size_t trees=0,shrubs=0,near=0,low=0,high=0,offscreen=0;
 std::set<Key> locations;
 for(auto&[tile,dir]:map.index){
  auto plants=map.load(tile);
  for(auto&f:plants){
   ensure(f.k==83&&f.flags<2&&f.sub<2&&f.p.size()==1,"garden identity");
   vec3 p=f.p[0];
   ensure(key(p)==tile&&locations.emplace(int(p.x),int(p.z)).second,"garden overlap or tile");
   ensure(std::isfinite(db.ground(p))&&f.a>=.66f&&f.a<=9.01f&&f.b>.65f&&f.b<8,"garden dimensions");
   (f.sub?shrubs:trees)++;
   near+=f.flags;
  }
  if((hash32(u32(tile.first)*5051u+u32(tile.second))%19u)!=1u)continue;
  for(auto lod:{0,1,2})for(auto quality:{0,2}){
   Mesh terrain;Groups groups;
   gardens::draw(terrain,groups,tile,lod,quality);
   size_t faces=0;
   auto check=[&](Mesh&m){
    for(auto i:m.idx)ensure(i<m.v.size(),"invalid index");
    for(auto&v:m.v)ensure(std::isfinite(v.pos.x+v.pos.y+v.pos.z+v.uv.x+v.uv.y),"non-finite garden vertex");
    faces+=m.idx.size()/3+m.boxes.size()*12;
   };
   check(terrain);
   for(auto&[k,g]:groups.parts)check(g.m);
   if(!lod||(!quality&&lod==1))offscreen+=faces;
   else if(lod==2)(quality?high:low)+=faces;
  }
 }
 std::cout<<map.index.size()<<" garden tiles, "<<trees<<" crowns, "<<shrubs<<" shrubs, "<<near<<" near homes, sampled fast / high faces "<<low<<" / "<<high<<"\n";
 ensure(trees&&shrubs&&locations.size()>=140000&&near>27000,"garden coverage");
 ensure(high>low&&low>0&&offscreen==0,"garden LOD");
}
