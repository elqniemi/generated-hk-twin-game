#include "light_masks.hpp"
#include <iostream>

static void check(bool valid,const char*reason){
 if(!valid)throw std::runtime_error(reason);
}
int main(){
 RNG rng(28951);
 unsigned tested=0,passed=0,kept=0;
 // Exercise all outer slabs, at both ends of the city coordinate range.
 for(int i=0;i<64;i++){
  vec3 eye(rng.range(-30000,30000),rng.range(-40,645),rng.range(-25000,18000));
  array<Light,LightMasks::limit> lamps;
  LightMasks masks;
  for(int j=0;j<int(lamps.size());j++){
   vec3 p=eye+vec3(rng.range(-26,26),rng.range(-4,12),rng.range(-26,26));
   vec2 axis=flat(forward(rng.range(-3,3)));
   auto&lamp=lamps[j];
   lamp={p,vec3(1),rng.range(1,19),j%3==0?axis*rng.range(.5,8):j%3==1?axis:vec2(0),j%3==1?1u:0u};
   masks.insert(j,lamp,eye);
   // A point exactly on any limiting face cannot be culled because of
   // differences in CPU and GPU precision or emitter orientation.
   for(float end:{-1.f,1.f})for(float sign:{-1.f,1.f})for(vec3 direction:{X,Y,Z}){
    auto q=p+direction*(lamp.radius*sign)+xyz(lamp.downlight?vec2(0):end*lamp.halfSpan);
    check(masks.visible(q-eye)&(1u<<j),"light radius truncated");
   }
  }
  for(int k=0;k<1024;++k){
   auto q=eye+vec3(rng.range(-41,41),rng.range(-8,24),rng.range(-41,41));
   auto mask=masks.visible(q-eye);
   for(int j=0;j<int(lamps.size());j++){
    auto&light=lamps[j];
    auto d=light.p-q;
    if(light.span()>0){
     vec3 axis=xyz(light.halfSpan);
     d-=axis*clamp(dot(axis,d)/dot(axis,axis),-1.f,1.f);
    }
    bool active=len2(d)<sq(light.radius);
    bool visible=mask&(1u<<j);
    check(!active||visible,"local light missing from grid");
    tested++;kept+=visible;passed+=active;
   }
  }
 }
 check(passed>1000&&kept<tested/3,"wrong light distribution");
 std::cout<<passed<<" effective, "<<kept<<" candidates out of "<<tested<<" point and light pairs\n";
}
