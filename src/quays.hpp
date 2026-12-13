#pragma once
#include "mesh.hpp"

// Decimetre terrain alone rounds a straight quay into steps. Replace just
// the bank cells with triangles intersected against the surveyed plan.
namespace quays{
inline const Pack& data(){
 static const Pack cache=[](){Pack p;p.open("quays");return p;}();
 return cache;
}
struct Strip{
 vector<Feature> segments;
 vector<int> lookup;
 void load(Key k){
  segments=data().load(k);
  if(segments.empty())return;
  lookup.assign(1024,-1);
  for(size_t j=0;j<segments.size();j++)if(segments[j].k==85)
   lookup.at(segments[j].id)=int(j);
 }
 bool replaced(int x,int z)const{return !lookup.empty()&&lookup[x*32+z]>=0;}
 float onBank(vec3 p,float floor)const{
  if(lookup.empty())return floor;
  vec3 local=p-corner(key(p));int i=clamp(int(local.x/5),0,31),j=clamp(int(local.z/5),0,31);
  int index=lookup[i*32+j];if(index<0)return floor;
  const auto&t=segments[index].p;
  for(size_t k=2;k<t.size();k+=3){
   vec3 a=t[k-2],u=t[k-1]-a,v=t[k]-a,d=p-a;
   float det=u.x*v.z-u.z*v.x;if(abs(det)<1e-8f)continue;
   float b=(d.x*v.z-d.z*v.x)/det,c=(u.x*d.z-u.z*d.x)/det;
   if(b>=-.00001f&&c>=-.00001f&&b+c<1.00001f)return a.y+u.y*b+v.y*c;
  }
  return .61f;
 }
 void detail(Mesh&g,int lod)const{
  for(const auto&f:segments){
   if(f.k==85){
    auto start=u32(g.v.size());
    for(auto p:f.p)g.vertex(p,Y,flat(p)*.28f,{0xaca7a0,GROUND});
    for(u32 j=0;j<f.p.size();j++)g.idx.push_back(start+j);
    continue;
   }
   for(size_t j=1;j<f.p.size();j++){
    vec3 a=f.p[j-1],b=f.p[j];float length=dist(a,b);if(length<.012f)continue;
    vec3 floorA=at(a,.34f),floorB=at(b,.34f);
    g.quad(floorA,floorB,b,a,{0x78736a,CONCRETE},{0,0},{length*.42f,(a.y+b.y)*.21f});
    if(lod==0)continue;
    g.quad(floorB,floorA,a,b,{0x78736a,CONCRETE},{0,0},{length*.42f,(a.y+b.y)*.21f});
    if(length<.21f||abs(a.y-b.y)>length*.43f)continue;
    auto d=unit(horiz(b-a));
    g.bar(a-Y*.027f,b-Y*.027f,.265f,.152f,{0xd5cfbf,SLAB});
    // A continuous dark tide band. Recess a small fender at intervals,
    // leaving a smooth cap at the top of the wall.
    g.box(at((a+b)*.5f,.824f),d,length+.018f,.28f,.066f,{0x3e4844,ROCK});
    if(length>2.7f&&lod>=2&&(f.id%4)==1){
     vec3 m=(a+b)*.5f;
     g.box(at(m,(m.y+.65f)*.5f),d,.214f,m.y-.88f,.275f,0x353431);
     g.box(at(m,m.y-.49f),d,.266f,.066f,.306f,{0x545c5c,METAL});
    }
   }
  }
 }
};
}
