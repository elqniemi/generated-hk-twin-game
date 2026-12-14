#pragma once
#include "nature_data.hpp"
#include "highways.hpp"
#include "trail_steps.hpp"

// Cut a narrow walking bench through the coarse hillside triangles. Keep
// the measured longitudinal relief. Only the local cross-section changes.
// The fit runs after quantising the road and transit grades, before piers.
namespace trail_fit {
constexpr float step=Ground::step;
constexpr int size=Ground::benchSize;
constexpr float shoulder=4.8f;
struct Ribbon {
 vec3 a,b;
 float half;
};
struct Tile {
 vector<Ribbon> trails;
 vector<Ribbon> fixed;
};
struct Vertex {
 float level=0,floor=0,weight=0,influence=0,free=1;
};
struct Solver {
 map<Key,Tile> tiles;
 std::set<pair<Key,Key>> flights;
 int pieces=0;
 void put(Ribbon r,bool fixed){
  float reach=r.half+shoulder+step+3.f;
  auto lo=key(min(r.a,r.b)-reach),hi=key(max(r.a,r.b)+reach);
  for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++){
   if(fixed){
    auto it=tiles.find({x,z});if(it!=tiles.end())it->second.fixed.push_back(r);
   }else tiles[{x,z}].trails.push_back(r);
  }
 }
 void profile(const Feature&f,int mode){
  if(f.p.size()<2)return;
  float half=mode==3?1.69f:clamp(f.a*.5f,.39f,2.5f);
  vector<vec3> nodes;
  nodes.push_back(db.floorPoint(f.p.front()));
  for(size_t j=1;j<f.p.size();j++){
   auto a=f.p[j-1],b=f.p[j];float length=dist(a,b);if(length<.05f)continue;
   int count=int(ceil(length/step));
   for(int i=1;i<=count;i++)nodes.push_back(db.floorPoint(mix(a,b,float(i)/count)));
  }
  // Estimate the tangent at a bend from adjacent stations. Preserve
  // planar inclines and the end points of independently owned pieces.
  auto previous=nodes.front();
  for(size_t i=1;i<nodes.size();i++){
   auto p=nodes[i];
   if(i+1<nodes.size()){
    float left=dist(p,nodes[i-1]),right=dist(p,nodes[i+1]);
    float h=mix(nodes[i-1].y,nodes[i+1].y,left/max(.01f,left+right));
    p.y+=clamp((h-p.y)*.45f,-.21f,.21f);
   }
   if(dist(previous,p)>.02f)put({previous,p,half},false);
   previous=p;
  }
  pieces++;
 }
 void survey(){
  auto&ways=nature::habitat().ways;
  for(auto&[tile,_]:db.streets.index)for(auto&f:highways::load(tile)){
   if(f.k!=2||f.sub<7||f.sub>8)continue;
   if((f.flags&96)&&f.id!=nature::lugardViaduct)continue;
   auto it=ways.find(f.id);if(it==ways.end())continue;
   profile(f,it->second);
  }
  auto&forest=nature::habitat().pack;
  for(auto&entry:forest.index){
   auto tile=entry.first;
   if(tile.first==-32768)continue;
   auto raw=forest.decode(tile);Reader r(raw);
   array<u8,1089> mask;r.bytes(mask.data(),mask.size());
   while(r.more()){
    Feature f(r);
    if(f.sub!=1)continue;
    profile(f,2);
    nature::HillRun::each(f,[&](const nature::HillRun&run){
     auto low=key(min(run.a,run.b)-run.width),high=key(max(run.a,run.b)+run.width);
     for(int x=low.first;x<=high.first;x++)for(int z=low.second;z<=high.second;z++)
      flights.insert({{x,z},tile});
    });
   }
  }
  // Preserve all vertices supporting a measured road, rail, stair
  // landing, building edge or low portal, including across tile seams.
  for(auto&[tile,_]:db.streets.index)for(auto&f:highways::load(tile)){
   if(f.k!=3&&(f.k!=2||f.sub>6))continue;
   if(f.k==2&&(f.flags&64))continue;
   for(size_t j=1;j<f.p.size();j++)
    put({f.p[j-1],f.p[j],f.k==2?f.a*.5f+3.65f:6.f},true);
  }
  for(auto&[tile,_]:db.blocks.index){
   if(!tiles.count(tile))continue;
   for(auto&f:db.blocks.load(tile)){
    if(f.p.size()<3)continue;
    auto a=f.p.back();
    for(auto b:f.p){put({a,b,3.54f},true);a=b;}
   }
  }
 }
 static int8_t encode(float delta){
  int cm=int(round(abs(delta)*100));
  if(cm<2)return 0;
  int level=cm<=32?cm:cm<=128?32+(cm-31)/2:cm<=256?80+(cm-126)/4:112+(cm-252)/8;
  return int8_t((delta>0?1:-1)*min(127,level));
 }
 struct Patch {
  static constexpr int count=size*size;
  array<Vertex,count> points{};
  array<int8_t,count+2> raw{};
  int x0,z0;
  explicit Patch(Key k):x0(k.first*64-1),z0(k.second*64-1){}
  void raster(const Ribbon&line,bool reserve){
   auto a=line.a,b=line.b;
   float l=dist(a,b);if(l<.015f)return;
   auto d=horiz(b-a)/l,r=out(d);
   float reach=line.half+(reserve?3.5f:shoulder);
   auto lo=ivec2(ceil((min(flat(a),flat(b))-reach)/step))-ivec2(x0,z0);
   auto hi=ivec2(floor((max(flat(a),flat(b))+reach)/step))-ivec2(x0,z0);
   lo=max(lo,ivec2(0));hi=min(hi,ivec2(size-1));
   for(int j=lo.y;j<=hi.y;j++)for(int i=lo.x;i<=hi.x;i++){
    auto&v=points[i+j*size];if(reserve&&v.weight==0)continue;
    int x=x0+i,z=z0+j;
    vec3 q(x*step,0,z*step);
    float t=dot(q-a,d),s=dot(q-a,r);
    float end=max(0.f,max(-t,t-l)),gap=sqrt(s*s+end*end);
    if(gap>=reach)continue;
    if(reserve){
     v.free=min(v.free,smoothstep(line.half,reach,gap));continue;
    }
    if(end>2.42f||v.free==0)continue;
    if(v.weight==0){
     int u=int(round(x*.5f)),w=int(round(z*.5f));
     v.floor=db.level(x,z);
     if(v.floor<1.6f||db.raw(u,w).shift[Ground::address(u,w)]==-128){v.free=0;continue;}
    }
    float h=mix(a.y,b.y,clamp(t/l,0.f,1.f));
    h+=clamp(t-clamp(t,0.f,l),-1.6f,1.6f)*clamp((b.y-a.y)/l,-.8f,.8f);
    float allowance=.024f*abs(s);
    float delta=h-v.floor+clamp(v.floor-h,-allowance,allowance);
    float fade=1.f-smoothstep(line.half+1.57f,reach,gap);
    float w=(1.f-smoothstep(0.f,2.42f,end))*min(1.f,l*.62f)/(.75f+.33f*s*s);
    v.level+=w*clamp(delta,-3.7f,3.7f);v.weight+=w;
    v.influence=max(v.influence,fade);
   }
  }
  int write(){
   int changes=0;
   for(int j=0;j<size;j++)for(int i=0;i<size;i++){
    auto&v=points[i+j*size];if(v.weight<=0||v.free==0)continue;
    auto code=encode(v.level/v.weight*v.influence*v.free);
    if(!code)continue;
    raw[i+j*size+2]=code;changes++;
    for(int x=max(0,(i-3)>>4);x<=min(3,i>>4);x++)
     for(int z=max(0,(j-3)>>4);z<=min(3,j>>4);z++)
      raw[z/2]|=int8_t(1<<(x+4*(z&1)));
   }
   return changes;
  }
 };
 template<class Append>void save(Append append){
  survey();
  string stairs;
  for(auto&[k,source]:flights){
   array<int16_t,4> record{int16_t(k.first),int16_t(k.second),int16_t(source.first),int16_t(source.second)};
   stairs.append(reinterpret_cast<const char*>(record.data()),sizeof(record));
  }
  append({1000,3},stairs.data(),int(stairs.size()));
  int adjusted=0,used=0;
  for(auto&[k,t]:tiles){
   Patch patch(k);
   for(auto&line:t.trails)patch.raster(line,false);
   for(auto&line:t.fixed)patch.raster(line,true);
   int n=patch.write();
   if(!n)continue;
   append({Ground::benchOffset+k.first,k.second},patch.raw.data(),int(patch.raw.size()));
   adjusted+=n;used++;
  }
  std::cout<<pieces<<" trail sections, "<<adjusted<<" bench samples with overlap, "<<used<<" tiles\n";
 }
};
}
