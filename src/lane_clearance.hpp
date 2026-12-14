#pragma once
#include "scenery_field.hpp"
#include "traffic.hpp"

// The road centreline, paved surface and a vehicle's swept path answer
// different placement questions. For surveyed furniture we reject physical
// intersections. Inferred scenery also has to clear the whole road.
namespace streets {
struct LaneClearance {
 struct Segment {
  vec3 a,b;
  float half,body; // negative height for traffic tied to ground level
 };
 struct Index {
  static constexpr int side=10;
  Key id{1<<28,0};
  vector<Segment> spans;
  array<vector<u32>,side*side> bins;
  int cell(float x)const{return clamp(int(floor(x*(side/T))),0,side-1);}
  void add(const Segment&s){
   // A bin includes three metres around the vehicle, enough to query
   // either end of a sign or railing from its midpoint in an adjacent tile.
   vec3 a=min(s.a,s.b)-corner(id)-(s.half+3.f),b=max(s.a,s.b)-corner(id)+s.half+3.f;
   if(a.x>T||a.z>T||b.x<0||b.z<0)return;
   for(int x=cell(a.x);x<=cell(b.x);x++)for(int z=cell(a.z);z<=cell(b.z);z++)
    bins[x*side+z].push_back(u32(spans.size()));
   spans.push_back(s);
  }
  template<class Predicate> bool test(vec3 p,float radius,Predicate accept)const{
   vec3 q=p-corner(id);
   for(u32 j:bins[cell(q.x)*side+cell(q.z)]){
    auto&s=spans[j];
    vec3 nearest=foot(p,s.a,s.b);
    if(len2(horiz(nearest-p))<sq(s.half+radius)&&accept(s,nearest))return true;
   }
   return false;
  }
 };
 // Traffic circuits occur in every tile containing a vertex. Assign each
 // segment to its first vertex, then include a halo across tile boundaries.
 static const vector<Segment>& lines(Key k){
  struct Chunk {Key id{1<<28,0};vector<Segment> lines;};
  static array<Chunk,128> cache;
  auto&c=cache[(k.first&15)+16*(k.second&7)];
  if(c.id==k)return c.lines;
  c.id=k;c.lines.clear();
  for(auto&f:db.traffic.load(k))if(int size=roadflow::survey(f.id).maxBody){
   float width=size==1?.94f:size==2?1.14f:1.27f;
   float height=size==1?1.63f:size==2?2.95f:4.52f;
   for(size_t j=1;j<f.p.size();j++){
    auto a=f.p[j-1],b=f.p[j];
    if(key(a)==k)c.lines.push_back({a,b,width,-height});
   }
  }
  return c.lines;
 }
 static const vector<Segment>& buses(Key k){
  static const auto network=[]{
   surface::load();
   map<Key,vector<Segment>> out;
   for(auto&route:surface::routes)if(surface::isBus(route.kind)){
    auto size=surface::dimensions(route.kind);
    for(size_t j=1;j<route.path.size();j++){
     auto a=route.path[j-1],b=route.path[j];
     out[key(a)].push_back({a,b,size.halfWidth,size.height});
    }
   }
   return out;
  }();
  static const vector<Segment> empty;
  auto it=network.find(k);
  return it==network.end()?empty:it->second;
 }
 static const Index& get(Key k){
  static array<Index,64> cache;
  auto&idx=cache[(k.first&7)+8*(k.second&7)];
  if(idx.id==k)return idx;
  idx.id=k;idx.spans.clear();
  for(auto&v:idx.bins)v.clear();
  for(int x=-1;x<=1;x++)for(int z=-1;z<=1;z++){
   Key near{k.first+x,k.second+z};
   for(auto&s:lines(near))idx.add(s);
   for(auto&s:buses(near))idx.add(s);
  }
  return idx;
 }
 const Map* land;
 explicit LaneClearance(Key k,const Map*map=nullptr):land(map){get(k);}
 static bool blocksTraffic(vec3 p,float radius,float height=1.8f){
  return get(key(p)).test(p,radius,[&](const Segment&s,vec3 nearest){
   float road=s.body<0?db.ground(nearest)+roadway:nearest.y;
   return road<p.y+height&&road+abs(s.body)>p.y;
  });
 }
 // Test the whole span of a barrier, including its crossing at an oblique
 // angle. Only clip the interval traversed by vehicles on this storey.
 static void cut(vec3 a,vec3 b,float margin,walkway::Gaps&cuts){
  vec3 mid=.5f*(a+b);
  get(key(mid)).test(mid,margin+.5f*dist(a,b),[&](const Segment&s,vec3){
   walkway::Strip corridor{s.a,s.b,s.half,0,0,0};
   if(s.body<0){corridor.a.y=a.y;corridor.b.y=b.y;}
   float lo,hi;
   if(corridor.interval(a,b,margin,margin,-1.1f,abs(s.body),lo,hi))cuts.add(lo,hi);
   return false;
  });
 }
 int sample(vec3 p)const{return land?land->atWorld(p):Map::coverage(p);}
 static bool road(int type){return type==1||type==2||type==8;}
 // Prefer measured kerb lines to approximate widths, including narrow
 // refuges where two carriageways run alongside one another.
 bool conflicts(vec3 p,float radius)const{
  if(blocksTraffic(p,radius))return true;
  int type=sample(p);
  if(road(type))return true;
  if(radius>.06f)for(vec3 d:{X,Z,-X,-Z})if(road(sample(p+d*radius)))return true;
  if(type)return false;
  return scenery::local(p).test(p,radius,[](const scenery::Span&s,vec3,float){return s.kind==scenery::Street;});
 }
};
}
