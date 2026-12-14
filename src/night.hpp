#pragma once
#include "fair.hpp"
#include "roadside_damage.hpp"

// Resolve sub-pixel light sources in the same depth buffer as the lamp poles
// and carnival structures. No shine through hills, floors or passing cars.
struct NightLighting{
 struct Source{
  vec3 lens;vec2 anchor;u32 hue;float gain;
  bool lit(const streets::Damage*damage)const{
   return !damage||!damage->broken(xyz(anchor),streets::Lamp);
  }
 };
 map<Key,vector<Source>> lamps;
 Key retained={-100000,-100000};
 int retainedReach=-1;
 void retain(Key here,int reach){
  if(retained==here&&retainedReach==reach)return;
  retained=here;retainedReach=reach;
  // One extra tile prevents look-ahead near a boundary from thrashing
  // a decoded neighbourhood. Never retain the whole atlas on a long drive.
  for(auto it=lamps.begin();it!=lamps.end();){
   auto k=it->first;
   if(max(abs(here.first-k.first),abs(here.second-k.second))>reach+1)it=lamps.erase(it);
   else ++it;
  }
 }
 Mesh sprites;
 GPU buffer;
 const vector<Source>&sources(Key k){
  auto [entry,fresh]=lamps.try_emplace(k);
  if(fresh){
   auto&book=streets::lamps();auto row=book.row(k);
   auto&points=entry->second;points.reserve(row.end-row.start);
   for(u32 i=row.start;i<row.end;i++){
    if(!book.live(i))continue;
    vec3 anchor=book.anchor(i,k);
    float mast=highways::lampHeight(anchor);
    auto p=db.floorPoint(anchor);
    if(!mast||p.y<.85f)continue;
    streets::Luminaire lamp{p+Y*book.rise(i),book.face(i),mast,book.model(i)};
    float gain=.664f+float(hash32(i)&31)*.008f;
    points.push_back({lamp.lens(),flat(anchor),lamp.hue(),gain*(lamp.postTop()?.71f:1.f)});
   }
  }
  return entry->second;
 }
 void render(Renderer&r,const streets::Damage*damage=nullptr){
  const auto&c=r.cam;
  if(r.quality==0||presets[r.weather].day>=.6f||c.interior>.05f)return;
  auto dark=1.f-presets[r.weather].day;
  dark=dark*dark;
  vec3 right=unit(cross(c.dir,Y),X),up=unit(cross(right,c.dir),Y);
  sprites.clear();
  const float reach=r.quality==3?3150.f:r.quality==2?2460.f:1510.f;
  auto bulb=[&](vec3 p,u32 color,float glow,float l,float minRange){
   vec3 v=p-c.eye;
   float z=dot(v,c.dir);
   if(z<minRange*.56f||z>reach||len2(v)>sq(reach))return;
   float gain=glow*dark*smoothstep(minRange*.56f,minRange,z)*
             (1.f-smoothstep(reach*.36f,reach,z));
   if(gain<.012f)return;
   vec4 t=c.vp*vec4(v,1.f);
   if(max(abs(t.x),abs(t.y))>t.w*1.04f)return;
   // At distance the lens sets the footprint. The glow loses energy well
   // before it is culled. At short range the actual fixture sets the size.
   float size=max(l,min(15.f,z/c.focal*9.3f));
   float exposed=clamp(1.38f-z*.00056f,.29f,1.f);
   sprites.pane(p,right*size,up*size,{color,88,gain*exposed});
  };
  if(distance(c.eye,FairCourt::centre)<1030.f){
   for(auto&t:FairCourt::tents){
    vec3 p=FairCourt::ground(t.x,t.z);
    float h=t.h*(t.type==0?.421f:.54f);
    int count=t.type==0?40:19;
    for(int j=0;j<count;j++){
     vec3 q=p+FairCourt::edge(j*2.f*PI/count)*(t.r+1.12f);
     bulb(q+Y*(h+.17f),j%3?0xffda73:0xff7341,1.52f,1.7f,9.f);
    }
    bulb(p+Y*(t.h+1.38f),0xff4a4f,1.19f,1.14f,42.f);
   }
   FairCourt::stalls([&](vec3 p,vec3 u,float w,float d,float h,int slot){
    auto q=db.floorPoint(p,h-.61f)+out(u)*(.54f*d+.16f);
    for(int i=-1;i<=1;i++)bulb(q+u*(i*w*.41f),slot%3?0xffdfa1:0xff8d4e,1.27f,1.25f,16.f);
   });
  }
  Key here=key(c.eye);int radius=int(ceil(reach/T));
  retain(here,radius);
  for(int x=-radius;x<=radius;x++)for(int z=-radius;z<=radius;z++){
   Key k={here.first+x,here.second+z};
   auto mid=center(k);
   if(dist(mid,c.eye)>reach+114)continue;
   mid.y=db.ground(mid);
   vec3 half(T*.51f,116.f,T*.51f);
   if(!c.intersects(mid-half,mid+half))continue;
   for(auto&s:sources(k)){
    if(s.lit(damage))bulb(s.lens,s.hue,s.gain,1.22f,114.f);
   }
  }
  if(!sprites.transparent.empty()){
   buffer.upload(sprites,GL_STREAM_DRAW);r.draw(buffer);
  }
 }
};
