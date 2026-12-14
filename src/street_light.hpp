#pragma once
#include "facade_light.hpp"

// Gather independently of the view frustum, the draw list and the small
// direct-light budget. Only static geometry contributes to the cache.
template<class Town>
void streetLight(Irradiance&v,const Town&city,float day){
 v.pavement.begin(v.centre,v.width,[](vec3 p){return db.ground(p);});
 for(int z=0;z<v.width;z++)for(int x=0;x<v.width;x++){
  vec3 p=v.position(x,0,z);
  float ground=db.ground(p);
  vec3 tone=ground<1.f?vec3(.025,.051,.067):ground>145.f?vec3(.086,.139,.062):vec3(.19,.178,.161);
  v.column(x,z,v.lower.y,ground,tone);
 }
 auto near=[&](Key k){return dist(center(k),v.centre)<210.f;};
 vector<const Feature*> emitters;
 for(auto&[k,t]:city.tiles)if(near(k))for(auto&f:t->buildings){
  if(f.b<v.lower.y||f.p.empty()||f.b-f.a<1.f)continue;
  vec3 lo=f.p[0],hi=lo;
  for(vec3 p:f.p){lo=min(lo,p);hi=max(hi,p);}
  if(dist(v.centre,clamp(v.centre,lo,hi))>v.width*1.52f)continue;
  v.building(f.p,f.a,f.b,townscape::Finish(f).paint);
  v.pavement.add(f.p,f.a,f.b);
  if(day<.92f)emitters.push_back(&f);
 }
 for(auto f:emitters)facadeEmission(v,*f,1.f-day);
 auto lights=[&](const Cluster&g){
  for(auto&l:g.lights){
   float span=l.span();
   if(len2(l.p-clamp(l.p,v.lower,v.lower+v.span()))>sq(l.radius+span))continue;
   vec3 tint=l.color*(1.f-.8f*day);
   if(l.downlight){
    if(day<.6f){
     Light lamp=l;
     lamp.color*=1.f-smoothstep(.15f,.6f,day);
     v.illuminate(lamp);
    }
   }else if(span>0){
    // Integrate three taps along the opening independently of the direct
    // light budget. A partial obstruction can shade one end of the sill.
    vec3 reach=xyz(l.halfSpan,.0f)*.799f;
    float energy=(1.f+.51f*span)/3.f;
    for(int t=-1;t<=1;t++)v.illuminate({l.p+reach*float(t),tint*energy,l.radius});
   }else v.illuminate({l.p,tint,l.radius});
  }
 };
 auto group=[&](const Groups&batch){for(auto&entry:batch.parts)lights(entry.second);};
 for(auto&[k,t]:city.tiles)if(near(k)){
  group(t->fixtures);group(t->posts.groups);group(t->bridges.elevated);group(t->nearby);
 }
 for(auto&entry:city.faces)lights(entry.second.geo);
 for(auto&m:city.stations)group(m->street);
}
