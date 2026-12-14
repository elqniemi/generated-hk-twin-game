#pragma once
#include "roadside_damage.hpp"

namespace streets {
struct Obstruction {
 vec3 a,b;
 float radius,height=4.f;
};

// Store only indices into the existing furniture and landscaping arrays.
// A sorted x range avoids a tile-wide scan on every physics substep. The
// search radius includes each span's projected length, even across a seam.
struct FootwayCollision {
 struct Entry {float x;int index;};
 vector<Entry> items;
 float reach=0;
 void build(const vector<Post>&posts,const vector<Obstruction>&land){
  items.clear();items.reserve(posts.size()+land.size());reach=0;
  auto insert=[&](int i,vec3 p,float dx,float radius){
   items.push_back({p.x,i});
   reach=max(reach,abs(dx)+radius);
  };
  for(int i=0;i<int(posts.size());i++)insert(i,posts[i].p,posts[i].halfSpan.x,posts[i].radius());
  for(int j=0;j<int(land.size());j++){
   auto&o=land[j];
   insert(-j-1,(o.a+o.b)*.5f,(o.b.x-o.a.x)*.5f,o.radius);
  }
  std::sort(items.begin(),items.end(),[](auto a,auto b){return a.x<b.x;});
 }
 bool blocks(const vector<Post>&posts,const vector<Obstruction>&land,const Damage&damage,
             vec3 from,vec3 to,float jump,float head)const{
  if(items.empty())return false;
  constexpr float shoulder=.195f;
  auto hit=[&](vec3 a,vec3 b,float radius,float height){
   float width=radius+shoulder;
   if(to.z+width<min(a.z,b.z)||to.z-width>max(a.z,b.z))return false;
   auto q=foot(to,a,b);
   if(to.y+jump>=q.y+height-.025f||to.y+head<q.y-.08f)return false;
   float d2=len2(horiz(q-to));
   // Permit movement out of a pre-existing overlap after a map warp or
   // after a damaged tile is replaced, and sliding along a tangent.
   return d2<sq(width)&&d2<len2(horiz(foot(from,a,b)-from));
  };
  float r=reach+shoulder+.002f;
  auto i=std::lower_bound(items.begin(),items.end(),to.x-r,[](auto&e,float x){return e.x<x;});
  for(;i!=items.end()&&i->x<=to.x+r;i++){
   if(i->index>=0){
    auto&p=posts[i->index];
    if(hit(p.p-p.halfSpan,p.p+p.halfSpan,p.radius(),p.height())&&!damage.broken(p))return true;
   }else{
    auto&o=land[-i->index-1];
    if(hit(o.a,o.b,o.radius,o.height))return true;
   }
  }
  return false;
 }
};
}
