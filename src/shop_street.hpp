#pragma once
#include "shop_room.hpp"
#include "choi_hung.hpp"
#include "lkf.hpp"
#include "times_square.hpp"
#include "temple_street.hpp"

namespace retail {
// A tile retains only fitted dimensions. Doors and collision plans live
// within walking distance. Detailed geometry is built only for rooms
// that can be seen through the door or occupied by the camera.
struct Street {
 vector<Lot> candidates;
 map<StoreId,std::unique_ptr<Shop>> live;
 map<pair<u32,int>,vector<u32>> rows;
 vec3 probe=vec3(1e6f);
 bool automaticDoors=true;
 Mesh moving;
 GPU people;
 void clear(){
  live.clear();rows.clear();candidates.clear();probe=vec3(1e6f);
 }
 const vector<u32>& fronts(u32 id,int edge)const{
  static const vector<u32> none;
  auto it=rows.find({id,edge});
  return it==rows.end()?none:it->second;
 }
 bool host(u32 id)const{
  for(auto&[key,room]:live)if(std::get<0>(key)==id)return true;
  return false;
 }
 Shop* inside(vec3 p)const{
  for(auto&[key,room]:live)if(room->plan.owns(p))return room.get();
  return nullptr;
 }
 Shop* facing(vec3 p,vec3 dir)const{
  if(auto*shop=inside(p))return shop;
  Shop* nearest=nullptr;
  float best=2.86f;
  for(auto&[key,shop]:live){
   auto&v=shop->plan;
   auto q=v.local(p);
   if(q.z>.01f||q.z< -2.86f||abs(q.y)>.54f||abs(q.x-v.door)>v.gap*.5f+.31f)continue;
   if(dot(dir,-v.n)<.3f)continue;
   float d=distance(p,v.entry(0));
   if(d<best){nearest=shop.get();best=d;}
  }
  return nearest;
 }
 bool tick(vec3 p,float dt){
  bool chime=false;
  for(auto&[key,shop]:live)if(shop->door.advance(shop->plan,p,dt,automaticDoors))chime=true;
  return chime;
 }
 int step(vec3 before,vec3 after,float&height)const{
  if(auto*s=inside(before))return s->step(before,after,height);
  for(auto&[key,s]:live)if(int code=s->step(before,after,height))return code;
  return 0;
 }
 float headroom(vec3 p)const{
  for(auto&[key,s]:live){
   auto&v=s->plan;
   auto q=v.local(p);
   if(abs(q.y)<.49f&&abs(q.x)<v.width*.5f&&abs(q.z)<.27f)return v.head()-q.y-.116f;
   if(v.owns(p))return v.ceiling-q.y-.264f;
  }
  return 1e6f;
 }

 static vec3 snap(vec3 p){return round(p*2.f)*.5f;}
 // The opposing pavement can be 15–20 metres away. Prepare an exposed
 // storefront at a distance for which its doors are still quite small.
 // This remains a position-only decision, so turning at a junction never
 // replaces a frame or resets an opening door.
 static int capacity(int quality){return quality==0?2:quality==1?4:quality==2?6:8;}
 static float range(int quality){return quality==0?12.f:quality==1?17.f:quality==2?21.f:25.f;}
 static constexpr float scan=30.f; // includes 4 m focus quantization and door offsets
 vector<const Lot*> pick(vec3 eye,int quality)const{
  float radius=range(quality);
  int cap=capacity(quality);
  vector<pair<float,const Lot*>> nearby;
  for(auto&v:candidates){
   auto q=v.local(eye);
   if(q.y<-.54f||q.y>v.ceiling+1.57f)continue;
   bool in=q.z>-.26f&&q.z<v.depth+.27f&&abs(q.x)<v.width*.5f+.26f;
   if(q.z>.36f&&!in)continue;
   float d=length(vec2(q.x-v.door,q.z));
   if(!in&&d>radius)continue;
   // The current aisle and the closest doorway take precedence. At
   // similar distances give the mapped grocer its real shop sooner.
   float broadside=abs(q.z)/max(.1f,d);
   float score=in?-40.f+abs(q.x):d-(v.measured?.51f:0.f)-(v.trade==Grocery?.77f:0.f);
   // A narrow oblique sliver across a long facade matters much less
   // than a large window seen head on. Keep the nearest 4 m unweighted.
   if(d>4.f&&!in)score+=min(3.1f,(d-4.f)*.38f)*(1.f-broadside);
   nearby.emplace_back(score,&v);
  }
  std::sort(nearby.begin(),nearby.end(),[](auto&a,auto&b){
   return a.first!=b.first?a.first<b.first:a.second->key<b.second->key;
  });
  vector<const Lot*> selected;
  for(auto&candidate:nearby){
   auto shop=candidate.second;
   if(std::any_of(selected.begin(),selected.end(),[&](auto v){return v->key==shop->key||shop->overlaps(*v);}))continue;
   selected.push_back(shop);
   if(int(selected.size())>=cap)break;
  }
  return selected;
 }
 bool changed(vec3 p,int quality){
  p=snap(p);
  if(p==probe)return false;
  probe=p;
  auto sites=pick(p,quality);
  if(sites.size()!=live.size())return true;
  for(auto*v:sites)if(!live.count(v->key))return true;
  return false;
 }
 void select(vec3 eye,int quality){
  probe=snap(eye);
  auto sites=pick(probe,quality);
  for(auto it=live.begin();it!=live.end();){
   if(std::none_of(sites.begin(),sites.end(),[&](auto v){return v->key==it->first;}))it=live.erase(it);
   else ++it;
  }
  rows.clear();
  for(auto*v:sites)if(!live.count(v->key))live.emplace(v->key,std::make_unique<Shop>(*v));
  for(auto&[id,s]:live)rows[{std::get<0>(id),std::get<1>(id)}].push_back(std::get<2>(id));
 }

 template<class Town>
 void collect(Town&city,vec3 focus,vec3 eye){
  candidates.clear();
  if(abs(eye.y-db.ground(eye))>20.f){select(eye,city.quality);return;}
  for(auto&[k,tile]:city.tiles)if(tile->lod==2&&dist(center(k),focus)<280.f){
   for(size_t j=0;j<tile->buildings.size();j++){
    auto&survey=tile->buildings[j];
    auto front=tile->facade(survey);
    auto&f=front?front->wall:survey;
    if(f.id==choi_hung::garage||skyline.has(f.id)||f.b<eye.y-8||f.a>eye.y+40||
       f.sub>=10||f.sub==3||f.p.empty())continue;
    bool near=false;
    auto previous=f.p.back();
    for(auto q:f.p){
     if(dist(foot(focus,previous,q),focus)<scan){near=true;break;}
     previous=q;
    }
    if(!near)continue;
    auto item=tile->rentals.find(j);
    if(item==tile->rentals.end()){
     Architecture type(f);
     if(front)front->style(type);
     auto lots=allot(f,type);
     vector<Lot> safe;
     bool complete=true;
     for(auto&lot:lots){
      if(times_square::front(f.id,std::get<1>(lot.key)))continue;
      // Do not permanently reject a site whose pavement tile is still
      // streaming, or accept it before a neighbour's walls have arrived.
      bool ready=true;
      for(float x:{-1.f,1.f})for(float z:{-1.f,1.f}){
       auto found=city.tiles.find(key(lot.p+vec3(18.f*x,0,18.f*z)));
       if(found==city.tiles.end()||found->second->lod!=2)ready=false;
      }
      if(!ready){complete=false;continue;}
      if(!fitStreet(city,lot))continue;
      auto blocked=[](vec3 p){return lkf::blocked(p)||times_square::blocked(p)||temple_street::blocked(p);};
      if(blocked(lot.entry(-1.27f))||blocked(lot.entry(-.74f))||blocked(lot.entry(-.28f)))continue;
      safe.push_back(std::move(lot));
     }
     if(!complete){
      for(auto&v:safe)if(dist(v.p,focus)<scan)candidates.push_back(std::move(v));
      continue;
     }
     item=tile->rentals.emplace(j,std::move(safe)).first;
    }
    for(auto&v:item->second)if(dist(v.p,focus)<scan)candidates.push_back(v);
   }
  }
  select(eye,city.quality);
 }

 static RectHole recess(const Lot&v){
  // The cut ends inside the return walls and below the fascia. Keeping
  // a lip at both sides prevents daylight leaking into an adjacent bay.
  float a=.019f,b=v.depth-.019f;
  return {v.at(0,0,(a+b)*.5f),v.r,v.width*.5f-.031f,(b-a)*.5f,v.p.y-.066f,v.p.y+v.ceiling+.006f};
 }
 static int level(const Lot&v,const Camera&c,int quality){
  auto q=v.local(c.eye);
  if(q.z>.11f&&abs(q.x)<v.width*.5f&&q.z<=v.depth+.03f)return quality>0?2:1;
  float near=length(vec2(max(0.f,abs(q.x)-.5f*v.width),q.z));
  return quality&&near<(quality==3?6.f:quality==2?4.7f:2.72f)?2:
           near<(quality==3?12.f:quality==2?9.f:quality?7.f:3.f)?1:0;
 }
 // The only view to the city is the glazed opening. Reject it only when
 // one entire frustum plane separates all four corners, with extra space
 // for temporal jitter and trim. No screen readback or stale depth map.
 static bool enclosed(const Camera&c,const Lot&v){
  auto q=v.local(c.eye);
  if(q.y<.151f||q.y>v.ceiling-.142f||q.z<.246f||
     q.z>v.depth-.153f||abs(q.x)>v.width*.5f-.143f)return false;
  vec3 center=v.p+Y*(v.front*.5f)-c.eye;
  for(auto plane:c.planes){
   auto normal=vec3(plane);
   float extent=abs(dot(normal,v.r))*v.width*.5f+abs(normal.y)*v.front*.5f;
   if(dot(normal,center)+plane.w+extent<-.218f)return true;
  }
  return false;
 }
 bool renderEnclosed(Renderer&r,const Crowd&crowd){
  auto*room=inside(r.cam.eye);
  if(!room||!enclosed(r.cam,room->plan))return false;
  // Interior lighting depends on retained fixtures only. Continue the
  // same city simulation, but do not submit its geometry or shadow maps.
  r.skyPending=false;r.streetRain=false;
  r.world.set("doorCount",0);
  vector<RectHole> unused;
  render(r,crowd,unused,true);
  return true;
 }
 void render(Renderer&r,const Crowd&crowd,vector<RectHole>&holes,bool enclosed=false){
  if(live.empty())return;
  auto&c=r.cam;
  vector<Light> lights;
  bool drawn=false,usingProbes=false;
  auto*occupied=inside(c.eye);
  moving.clear();
  for(auto&[id,s]:live){
   auto&v=s->plan;
   if(s.get()!=occupied){
    if(enclosed||v.local(c.eye).z>.16f)continue;
    auto center=v.frontage()+Y*(v.front*.5f);
    auto radius=abs(v.r)*(v.span()*.5f)+abs(v.n)*.751f+Y*(.5f*v.front+.26f);
    if(!c.intersects(center-radius,center+radius))continue;
   }
   int lod=level(v,c,r.quality);
   if(s->detail!=lod){
    if(s->detail<0)s->opposite=frontage::Reflection::sample(v.p,v.n,std::get<0>(v.key)).code();
    RoomMesh(s->shape.m,v,lod,s->opposite).build();
    s->shape.bake();s->detail=lod;
   }
   // Keep the neighbouring tenant's ceiling lights on their side of
   // the party wall. A street-facing spill light is collected separately.
   r.environment(true,s->shape.lights);
   float blend=0;
   if(r.quality>=2&&r.indirect.enabled){
    auto q=v.local(c.eye);
    float d=length(vec2(max(0.f,abs(q.x)-v.width*.5f),min(q.z,0.f)));
    float limit=r.quality==3?7.4f:5.8f;
    blend=1-smoothstep(limit-2.7f,limit,d);
   }
   if(blend>0)s->lighting.bind(r,v,s->shape.lights,blend);
   else if(usingProbes)ShopLight::restore(r);
   usingProbes=blend>0;
   r.draw(s->shape.gpu);drawn=true;
   lights.insert(lights.end(),s->shape.lights.begin(),s->shape.lights.end());
   holes.insert(holes.begin(),recess(v));
   RoomMesh batch(moving,v,lod,s->opposite);
   batch.leaves(s->door.open(),automaticDoors);
   batch.clerk(crowd,c.eye,r.time,r.quality);
  }
  if(!drawn)return;
  if(usingProbes)ShopLight::restore(r);
#ifdef HARBOUR_FILM_MASTER
  night_walker::fill(lights);
#endif
  r.environment(true,lights);
  people.upload(moving,GL_STREAM_DRAW);r.draw(people);
 }
};
} // namespace retail
