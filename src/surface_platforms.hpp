#pragma once
#include "surface_transit.hpp"
#include "highways.hpp"

namespace surface {
// A platform is shared by every service using the same boarding point.
// Both movement and the visible island use these exact tread heights.
struct TrackMap {
 struct Flight {
  int steps=0;
  float run=0,toe=0;
 };
 struct Island {
  Call call;
  float depth,lo,hi;
  vec3 p{},axis{};
  Flight ends[2]{};
  Island(Call pickup,float length,float halfWidth)
    :call(pickup),depth(length),lo(-halfWidth),hi(halfWidth){}
  float centre()const{return (lo+hi)*.5f;}
  float width()const{return hi-lo;}
  bool light()const{return call.line().kind==Kind::LightRail;}
  float thickness()const{
   float rise=p.y-db.ground(p);
   return light()&&rise>2.25f?.42f:max(.18f,rise+.11f);
  }
  float height(float along)const{
   float s=abs(along)-depth*.5f;
   if(s<=0)return p.y;
   auto&end=ends[along>0];
   if(s>end.run)return -1e6f;
   int step=min(end.steps,1+int(s*end.steps/end.run));
   return mix(p.y,end.toe,float(step)/end.steps);
  }
  float floor(vec3 q)const{
   auto v=q-p;
   if(abs(dot(v,out(axis)))>width()*.5f-.09f)return -1e6f;
   return height(dot(v,axis));
  }
  vec3 entrance(vec3 from)const{
   vec3 best=p;float closest=1e6f;
   for(int i:{0,1})if(ends[i].steps){
    auto q=p+axis*((i?1.f:-1.f)*(depth*.5f+ends[i].run+.38f));
    if(float d=dist(q,from);d<closest)best=q,closest=d;
   }
   return db.floorPoint(best);
  }
 };
 map<Key,vector<Island>> platforms;
 map<Key,vector<const Island*>> nearby;
 static Key cell(vec3 p){return {int(floor(p.x/24)),int(floor(p.z/24))};}
 TrackMap(){
  load();
  map<Key,vector<vec3>> rails;
  for(int i=0;i<int(routes.size());i++){
   auto&l=routes[i];if(!isRail(l.kind))continue;
   for(auto p:l.path)rails[cell(p)].push_back(p);
   bool light=l.kind==Kind::LightRail;
   float half=light?.895f:.695f;
   for(int j=0;j<int(l.stops.size());j++){
    auto p=l.stops[j].p;
    // Two services can place the same island on opposite sides of a
    // tile seam (Siu Hei). Keep a single deck and a single pair of stairs.
    bool shared=false;
    auto lo=key(p-3.15f),hi=key(p+3.15f);
    for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++){
     auto near=platforms.find({x,z});if(near==platforms.end())continue;
     for(auto&v:near->second)if(dist(v.call.platform().p,p)<3.15f)shared=true;
    }
    if(!shared)platforms[key(p)].emplace_back(Call{i,j},light?15.80f:9.f,half);
   }
  }
  // Fit each island between its own track and any neighbouring track.
  // Reserve the near end of each stair before fitting its street approach.
  for(auto&tile:platforms)for(auto&v:tile.second){
   auto&l=v.call.line();auto&stop=v.call.platform();
   auto axis=unit(horiz(l.dir(stop.s))),right=out(axis);
   auto [x,z]=cell(stop.p);
   float clearance=dimensions(l.kind).halfWidth+.105f;
   for(int i=x-1;i<=x+1;i++)for(int j=z-1;j<=z+1;j++){
    auto local=rails.find({i,j});if(local==rails.end())continue;
    for(auto p:local->second){
     auto delta=p-stop.p;
     if(abs(delta.y)>3.5f||abs(dot(axis,delta))>v.depth*.5f+(v.light()?2.45f:.85f))continue;
     float side=dot(right,delta);
     if(side<0)v.lo=max(v.lo,side+clearance);
     else v.hi=min(v.hi,side-clearance);
    }
   }
   v.p=stop.p+right*v.centre();v.axis=axis;
   // The Light Rail door sill is 0.921 m above the running rail.
   v.p.y=v.light()?stop.p.y+.921f:db.ground(v.p)+.205f;
   if(v.light())for(int i:{0,1})v.ends[i]=approach(v,i?axis:-axis);
   auto lo=key(v.p-24.f),hi=key(v.p+24.f);
   for(int a=lo.first;a<=hi.first;a++)for(int b=lo.second;b<=hi.second;b++)
    nearby[{a,b}].push_back(&v);
  }
 }
 static Flight approach(const Island&v,vec3 dir){
  auto start=v.p+dir*(v.depth*.5f);
  auto fit=[&](float run){
   float toe=db.ground(start+dir*run)+.11f;
   int count=max(1,int(ceil((v.p.y-toe)/.18f)));
   return Flight{count,run,toe};
  };
  auto end=fit(1.6f);
  for(int i=0;i<3;i++)end=fit(clamp(end.steps*.274f,1.6f,13.6f));
  if(end.run<=1.65f)return end;
  // A continuation beyond the island must not descend into a traffic
  // lane. At high stops this commonly leaves only one street approach.
  auto toe=start+dir*end.run;
  auto local=key(toe);
  for(int i=local.first-1;i<=local.first+1;i++)for(int j=local.second-1;j<=local.second+1;j++)
   for(auto&f:highways::load({i,j})){
    if(f.k!=2||f.sub>6||(f.flags&64))continue;
    for(size_t n=1;n<f.p.size();n++){
     auto a=f.p[n-1],b=f.p[n];
     if(dist(toe,foot(toe,a,b))>end.run+f.a*.5f+2.f)continue;
     for(float s=1.6f;s<end.run+.34f;s+=.33f){
      auto point=start+dir*s,road=foot(point,a,b);
      if(dist(road,point)>(v.width()+f.a)*.5f+.18f)continue;
      float y=mix(start.y,end.toe,s/end.run);
      float deck=f.flags&32?road.y:db.ground(point);
      if(deck<y+2.7f&&deck>y-4.9f)return start.y-end.toe<1.8f?fit(1.6f):Flight{};
     }
    }
   }
  return end;
 }
 const Island* platform(vec3 p)const{
  auto it=nearby.find(key(p));
  if(it!=nearby.end())for(auto v:it->second)
   if(dist(v->call.platform().p,p)<3.15f)return v;
  return nullptr;
 }
 bool occupied(vec3 p,float margin)const{
  auto it=nearby.find(key(p));if(it==nearby.end())return false;
  for(auto v:it->second){
   auto q=p-v->p;float s=dot(q,v->axis);
   if(abs(dot(q,out(v->axis)))<=v->width()*.5f+margin&&
      abs(s)<=v->depth*.5f+v->ends[s>0].run+margin)return true;
  }
  return false;
 }
 // Some outdoor pedestrian paths run straight up a platform axis.
 // Follow its treads. Other ground paths can pass under a high platform,
 // but must not cross a solid island or walk through stair handrails.
 bool pedestrian(vec3&p,vec3 direction)const{
  auto it=nearby.find(key(p));if(it==nearby.end())return true;
  for(auto v:it->second){
   auto delta=p-v->p;
   float lateral=abs(dot(delta,out(v->axis)));
   if(lateral>v->width()*.5f+.21f)continue;
   float y=v->height(dot(delta,v->axis));
   if(y<p.y-.2f||y>p.y+2.35f)continue;
   if(abs(dot(direction,v->axis))<.8f||lateral>v->width()*.5f-.29f||
      v->p.y-db.ground(v->p)>2.35f)return false;
   p.y=y+.013f;
   break;
  }
  return true;
 }
 bool support(vec3 p,vec3 q,float&ground)const{
  auto it=nearby.find(key(q));if(it==nearby.end())return true;
  bool blocked=false;
  for(auto v:it->second){
   float dest=v->floor(q),current=v->floor(p);
   if(abs(dest-p.y)<.34f){ground=max(ground,dest);return true;}
   // Walk below a high station. Prevent stepping off the edge on top,
   // or walking through the low end of a flight from the side.
   if(abs(current-p.y)<.34f&&p.y>ground+.35f)blocked=true;
   if(dest>p.y+.34f&&dest<p.y+2.23f&&(current<p.y+.34f||current>dest))blocked=true;
  }
  return !blocked;
 }
};
inline const TrackMap& trackMap(){
 static TrackMap table;
 return table;
}
// Use the rendered island and flight heights for the driving collision
// capsules. A car under a high platform can still approach a lower stair.
template<class Emit>void platformWalls(Key k,Emit emit){
 auto&platforms=trackMap().platforms;
 auto it=platforms.find(k);if(it==platforms.end())return;
 for(auto&v:it->second)if(v.light()){
  float radius=v.width()*.5f-.055f;
  auto span=v.axis*(v.depth*.5f-radius);
  emit(v.p-span,v.p+span,radius,v.p.y-v.thickness(),v.p.y);
  for(int i:{0,1}){
   auto&end=v.ends[i];if(!end.steps)continue;
   auto d=i?v.axis:-v.axis;
   auto start=v.p+d*(v.depth*.5f);
   int parts=int(ceil(end.run/.81f));
   for(int j=0;j<parts;j++){
    float s=end.run*float(j)/parts,t=end.run*float(j+1)/parts;
    float low=mix(start.y,end.toe,t/end.run)-.41f;
    float high=mix(start.y,end.toe,s/end.run);
    emit(start+d*s,start+d*max(s,t-radius),radius,low,high);
   }
  }
 }
}
inline vec3 streetAccess(const Route&line,const Stop&stop,vec3 from){
 if(line.kind==Kind::Ferry)return line.pier(stop.point!=0).shore;
 if(line.kind==Kind::LightRail)
  if(auto island=trackMap().platform(stop.p))return island->entrance(from);
 return db.floorPoint(stop.p);
}
}
