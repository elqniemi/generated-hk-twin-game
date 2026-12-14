#pragma once
#include "facade_districts.hpp"

// Project a reflected ray onto a neighbouring street wall. Read the building
// survey, not the live mesh cache, so the very first frame and a return visit
// see the same skyline. A tile contains just segments and vertical extents.
namespace frontage {
struct Reflection {
 float depth=0,top=0,base=0;
 bool glazed=false;

 struct Wall {
  vec2 a,span;
  float top,base;
  u32 id;
  bool glazed;
 };
 static const vector<Wall>& walls(Key k){
  struct Tile {Key k{99999,0};vector<Wall> faces;};
  // Every 3x3 neighbourhood maps to distinct slots. Bound residency even
  // on a long drive. Geometry is independent of seed, visibility and LOD.
  static array<Tile,49> cache;
  auto slot=[](int v){return (v%7+7)%7;};
  auto& tile=cache[slot(k.first)+7*slot(k.second)];
  if(tile.k!=k){
   tile.k=k;
   tile.faces.clear();
   for(const auto& f:db.blocks.load(k)){
    if(f.p.size()<3||f.b-f.a<4.2f)continue;
    auto a=flat(f.p.back());
    for(const auto& p:f.p){
     auto b=flat(p),span=b-a;
     if(dot(span,span)>.16f)tile.faces.push_back({a,span,f.b,f.a,f.id,townscape::curtainWall(f)});
     a=b;
    }
   }
  }
  return tile.faces;
 }
 // Segment intersection in horizontal metres. Ignore coincident parts of
 // the host podium. A tower atop a low podium can share the same frontage.
 void test(const Wall& wall,vec2 origin,vec2 normal,u32 self){
  if(wall.id==self)return;
  auto det=[](vec2 a,vec2 b){return a.x*b.y-a.y*b.x;};
  float den=det(normal,wall.span);
  if(abs(den)<.0001f)return;
  vec2 d=wall.a-origin;
  float u=det(d,normal)/den;
  if(u<0.f||u>1.f)return;
  float t=det(d,wall.span)/den;
  if(t<1.6f||t>118.f)return;
  if(depth>0&&t>depth+1.25f)return;
  if(depth>0&&abs(t-depth)<1.25f){
   base=min(base,wall.base);
   depth=min(depth,t);
   if(wall.top>top){top=wall.top;glazed=wall.glazed;}
  }else *this={t,wall.top,wall.base,wall.glazed};
 }
 static Reflection sample(vec3 p,vec3 n,u32 self){
  Reflection hit;
  auto end=p+n*118.f;
  // Include one parcel on each side of the ray. Long opposing walls may
  // have been assigned to a neighbouring tile by their footprint centre.
  auto low=key(min(p,end)-vec3(48)),high=key(max(p,end)+vec3(48));
  for(int z=low.second;z<=high.second;z++)for(int x=low.first;x<=high.first;x++)
   for(const auto& w:walls({x,z}))hit.test(w,flat(p),flat(n),self);
  if(hit.depth>0)hit.base=min(hit.base,db.ground(p+n*hit.depth));
  return hit;
 }
 // Room glazing doesn't need a vertex tint. Use those three bytes for the
 // street section in metres. Reserve distance zero for an open view.
 vec3 code()const{
  return vec3(2*clamp(int(round(depth)),0,127)+int(glazed),
              clamp(round(top*.5f),0.f,255.f),clamp(round(base),0.f,255.f))/255.f;
 }
 // Curtain walls retain their glass colour. Use a negative material tag
 // with 5 bits of spandrel ratio, 6 of distance and 7 of skyline height.
 float tower(float spandrel)const{
  int band=clamp(int(round(spandrel*64.f)),1,31);
  int d=clamp(int(round(depth*.5f)),0,63),h=clamp(int(round(top*.25f)),0,127);
  return -float(band+32*d+2048*h);
 }
};
} // namespace frontage
