#pragma once
#include "mesh.hpp"

// Cut a convex surface once along each crossed row, column and diagonal.
// Keeping a shrinking remainder is important for long, narrow paint strokes.
// Reuse each new edge vertex on both sides of the cut.
struct Drape {
 struct Ring {
  vec2 p[24];
  int n=0;
  template<int Axis>
  void split(float plane,Ring&lower,Ring&upper)const{
   auto offset=[&](vec2 v){return (Axis==0?v.x:Axis==1?v.y:v.x+v.y)-plane;};
   lower.n=upper.n=0;
   if(n<3)return;
   vec2 a=p[n-1];float s=offset(a);
   for(int i=0;i<n;i++){
    auto b=p[i];float t=offset(b);
    if((s<0&&t>0)||(s>0&&t<0)){
     vec2 q=a+(b-a)*(s/(s-t));
     if constexpr(Axis<2)q[Axis]=plane;
     lower.p[lower.n++]=upper.p[upper.n++]=q;
    }
    if(t<=0)lower.p[lower.n++]=b;
    if(t>=0)upper.p[upper.n++]=b;
    a=b;s=t;
   }
  }
 };
 Mesh&mesh;
 u32 color;
 float emission,lift,scale;
 array<u32,32> recent{};
 vec2 origin{};
 u32 vertex(vec2 p){
  auto q=origin+p;
  u32 hash=(u32(int(q.x*257))*73856093u)^(u32(int(q.y*257))*19349663u);
  u32&cached=recent[(hash^(hash>>7))&31];
  if(cached){
   const auto&prev=mesh.v[cached-1].pos;
   if(prev.x==q.x&&prev.z==q.y)return cached-1;
  }
  vec3 v=db.floorPoint(xyz(q),lift);
  auto normal=packSnorm4x8(vec4(db.groundNormal(v),0));
  mesh.v.push_back({v,q*scale,normal,color,emission});
  cached=u32(mesh.v.size());return cached-1;
 }
 void emit(const Ring&r){
  if(r.n<3)return;
  auto first=vertex(r.p[0]),prev=vertex(r.p[1]);
  for(int i=2;i<r.n;i++){
   auto next=vertex(r.p[i]);
   // Clipping at a diagonal through a corner can leave three collinear
   // points. At city coordinates, distinct local points can also round
   // to the very same world vertex. Test the final horizontal footprint.
   auto a=flat(mesh.v[first].pos),u=flat(mesh.v[prev].pos)-a,v=flat(mesh.v[next].pos)-a;
   if(abs(u.x*v.y-u.y*v.x)>1.e-8f)mesh.idx.insert(mesh.idx.end(),{first,prev,next});
   prev=next;
  }
 }
 void diagonal(const Ring&cell,float cut){
  if(cell.n<3)return;
  Ring low,high;
  cell.split<2>(cut,low,high);
  emit(low);emit(high);
 }
 void cell(const Ring&cell,int x,int z,vec2 corner){
  if(cell.n<3)return;
  const auto&patch=db.patch(x*2,z*2);
  int i=x&7,j=z&7;
  if(!patch.refine[i+8*j]){
   auto h=&patch.h[2*(i+j*Ground::stride)];
   if(abs((h[0]-h[2])-(h[2*Ground::stride]-h[2*Ground::stride+2]))<.00012f)
    emit(cell);
   else diagonal(cell,corner.x+corner.y+5);
   return;
  }
  Ring rows[2];
  cell.split<1>(corner.y+Ground::step,rows[0],rows[1]);
  for(int k=0;k<2;k++){
   if(rows[k].n<3)continue;
   Ring a,b;
   rows[k].split<0>(corner.x+Ground::step,a,b);
   float cut=corner.x+corner.y+Ground::step*(1+k);
   diagonal(a,cut);diagonal(b,cut+Ground::step);
  }
 }
 void project(const vector<vec3>&polygon){
  vec2 lo=flat(polygon.front()),hi=lo;
  for(auto q:polygon){lo=min(lo,flat(q));hi=max(hi,flat(q));}
  ivec2 start=floor(lo/5.f),stop=ceil(hi/5.f);
  if(stop.x<=start.x||stop.y<=start.y)return;
  origin=vec2(start)*5.f;
  Ring rows[2];
  for(auto p:polygon)rows[0].p[rows[0].n++]=flat(p)-origin;
  for(int z=0;z<stop.y-start.y;z++){
   Ring clipped;
   auto row=&rows[z&1];
   if(z+1<stop.y-start.y){
    row->split<1>((z+1)*5.f,clipped,rows[1-(z&1)]);
    row=&clipped;
   }
   if(row->n<3)continue;
   float left=row->p[0].x,right=left;
   for(int i=1;i<row->n;i++){left=min(left,row->p[i].x);right=max(right,row->p[i].x);}
   int x0=max(0,int(floor(left/5.f))),x1=int(ceil(right/5.f));
   Ring remainder[2],column;
   for(int x=x0;x<x1;x++){
    auto part=row;
    if(x+1<x1){
     part->split<0>((x+1)*5.f,column,remainder[x&1]);
     part=&column;row=&remainder[x&1];
    }
    cell(*part,x+start.x,z+start.y,vec2(x,z)*5.f);
   }
  }
 }
};
