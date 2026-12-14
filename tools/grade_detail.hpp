#pragma once
#include "surface_transit.hpp"

// Short benches between survey samples. Solve on the actual 2.5 m mesh,
// after packing the ordinary road level. A deck seat and a pedestrian then
// see exactly the same local repair on either side of a streaming seam.
namespace grade_detail {
struct Detail {
 static constexpr float step=Ground::step;
 map<Key,float> height;
 static Key cell(vec3 p){return {int(floor(p.x/step)),int(floor(p.z/step))};}
 static vec3 point(Key k){return {k.first*step,0,k.second*step};}
 float at(Key k)const{
  auto it=height.find(k);
  return it==height.end()?db.level(k.first,k.second):it->second;
 }
 // Resolve very close street and walkway observations independently.
 // In particular, a 5 m datum under the covered station may have been
 // contributing to the pavement and the Queensway bus lane at once.
 void terminal(){
  vector<vec3> footways;
  std::set<Key> fixed,active;
  for(auto&roof:db.blocks.load({-1,27}))if(roof.id==surface::queenswayPlaza){
   auto l=roof.p.front(),h=l;
   for(auto p:roof.p){l=min(l,p);h=max(h,p);}
   auto a=key(l-90.f),b=key(h+90.f);
   auto near=[&](vec3 p){return p.x>l.x-44&&p.x<h.x+44&&p.z>l.z-44&&p.z<h.z+44;};
   for(auto&line:surface::routes)if(surface::isBus(line.kind)){
    for(float t=0;t<line.length;t+=.25f){
     auto p=line.pos(t);if(!near(p))continue;
     auto [i,j]=cell(p);
     for(int x=i;x<=i+1;x++)for(int z=j;z<=j+1;z++)fixed.insert({x,z});
    }
   }
   for(int x=a.first;x<=b.first;x++)for(int z=a.second;z<=b.second;z++)
    for(auto&f:db.paths.load({x,z})){
     if((f.flags&15)!=1||f.sub!=1)continue;
     for(auto p:f.p){
      if(!near(p)||abs(p.y-roof.a)>.86f||db.measured(p)>4.f)continue;
      p.y-=.12f;
      if(abs(p.y-db.ground(p))>.105f){
       auto [i,j]=cell(p);
       for(int u=i-3;u<=i+4;u++)for(int v=j-3;v<=j+4;v++){
        Key k{u,v};
        if(!fixed.count(k)&&dist(point(k),p)<9.5f)active.insert(k);
       }
      }
      footways.push_back(p);
     }
    }
  }
  for(int sweep=0;sweep<12;sweep++)for(auto k:active){
   auto [x,z]=k;
   float sum=at({x-1,z})+at({x+1,z})+at({x,z-1})+at({x,z+1});
   float base=db.level(x,z),weight=4.27f;sum+=base*.27f;
   for(auto p:footways){
    float d=dist(point(k),p);
    if(d>=4.65f)continue;
    float w=12*sq(1-sq(d/4.65f));
    sum+=w*p.y;weight+=w;
   }
   height[k]=max(base,sum/weight);
  }
 }
 template<class Append>void save(Append append){
  map<Key,string> raw;
  int written=0;
  for(auto&[k,h]:height){
   auto [x,z]=k;
   int cm=int(round((h-db.level(x,z))*100.f));if(!cm)continue;
   if(abs(cm)>32767)throw std::runtime_error("Local grade overflow");
   written++;
   // Include one sample of halo around each patch for the normals.
   for(int a=(x-2)>>4;a<=(x+1)>>4;a++)for(int b=(z-2)>>4;b<=(z+1)>>4;b++){
    auto&data=raw[{a+Ground::detailOffset,b}];
    int i=x-a*16+1,j=z-b*16+1;
    array<int16_t,2> record{int16_t(i+(Ground::stride+2)*j),int16_t(cm)};
    data.append(reinterpret_cast<const char*>(record.data()),sizeof(record));
   }
  }
  for(auto&[k,data]:raw)append(k,data.data(),int(data.size()));
  std::cout<<written<<" local levels in "<<raw.size()<<" patches\n";
 }
};
}
