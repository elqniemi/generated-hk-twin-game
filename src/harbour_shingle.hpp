#pragma once
#include "terrain.hpp"
#include "harbour_shore.hpp"
#include "ferry_piers.hpp"

namespace harbourWater {
// A narrow intertidal shoulder sits wholly on the submerged side of the
// measured contour. Keep it separate from the terrain and collision mesh.
struct Shingle {
 const Shore&shore;
 int quality;
 int remaining=0;
 float density=0;
 struct Edge {vec3 p,n;float slope;};
 static Edge edge(const Vertex&a,const Vertex&b){
  auto p=mix(a.pos,b.pos,-a.uv.x/(1.f-a.uv.x));
  return {at(p,level),unit(horiz(b.pos-a.pos)),1.f/max(.01f,a.uv.y*dist(p,b.pos))};
 }
 static bool protectedLanding(vec3 p,float radius){
  for(auto&walk:ferry::pier::approaches()){
   auto&stop=walk.stop;
   if(len2(horiz(p-stop.berth))<=sq(42.f+radius))return true;
   float gap=7.f+radius;
   if(p.x>=walk.lo.x-gap&&p.x<=walk.hi.x+gap&&
      p.z>=walk.lo.z-gap&&p.z<=walk.hi.z+gap)return true;
  }
  return false;
 }
 bool open(vec3 p,float radius)const{
  if(!shore.wet(p)||protectedLanding(p,radius))return false;
  if(quays::data().index.count(key(p)))return false;
  return scenery::spread(p,.67f,radius,false)>=radius-.01f;
 }
 static float grain(vec3 p,float scale){
  vec2 q=flat(p)*scale;
  auto i=ivec2(floor(q));
  auto f=smoothstep(vec2(0),vec2(1),fract(q));
  auto v=[&](int x,int y){
   auto id=hash32(u32(i.x+x)*0x9e3779b9u^u32(i.y+y)*0x85ebca6bu);
   return float(id>>8)*(1.f/16777216.f);
  };
  return mix(mix(v(0,0),v(1,0),f.x),mix(v(0,1),v(1,1),f.x),f.y);
 }
 // Keep a rounded shoulder and a flatter fracture face on the larger
 // pieces. Every footprint is sampled before any triangles are emitted.
 void stone(Mesh&m,vec3 p,vec3 n,float radius,float height,u32 id){
  bool large=radius>.142f,compact=large&&quality==0;
  int sides=compact?5:large?6:4;
  u32 stride=large&&!compact?3:2;
  int faces=int(2*stride-1)*sides;
  if(remaining<faces||!shore.wet(p))return;
  RNG rng(id);
  float width=radius*rng.range(.63f,.93f);
  vec3 r=out(n),tint=mix(vec3(.386f,.441f,.422f),vec3(.895f,.812f,.691f),rng.f());
  vec3 foot[6],normal[6];
  for(int j=0;j<sides;j++){
   float t=(j+rng.range(-.16f,.16f))*2.f*PI/sides;
   normal[j]=unit(r*(cos(t)*width)+n*(sin(t)*radius));
   foot[j]=(r*(cos(t)*radius)+n*(sin(t)*width))*rng.range(.827f,1.052f);
   if(!shore.wet(p+foot[j]))return;
  }
  auto point=[&](vec3 q,vec3 normal,float brig){
   m.vertex(q,normal,flat(q)*.92f+vec2(q.y*.53f,-q.y*.77f),{tint*brig,nature::granite});
  };
  auto cap=u32(m.v.size());
  point(p+Y*height,Y,1.f);
  for(int j=0;j<sides;j++){
   auto q=foot[j],d=normal[j];
   point(p+q*.91f-Y*.276f,unit(d-Y*.24f),.51f);
   // Fast retains the footprint and drops the middle ring, with a
   // raised shoulder to keep the silhouette rounded at low tide.
   if(compact)point(p+q*.846f+Y*(height*rng.range(.422f,.717f)),unit(d+Y*.634f),.849f);
   else point(p+q+Y*(height*rng.range(.02f,.37f)),unit(d+Y*.23f),.717f);
   if(stride==3)point(p+q*rng.range(.54f,.79f)+Y*(height*rng.range(.68f,.95f)),unit(d*.62f+Y),.931f);
   u32 a=cap+1+j*stride,b=cap+1+((j+1)%sides)*stride;
   for(u32 h=0;h+1<stride;h++)
    m.idx.insert(m.idx.end(),{a+h,b+h,b+h+1,a+h,b+h+1,a+h+1});
   m.idx.insert(m.idx.end(),{a+stride-1,b+stride-1,cap});
  }
  remaining-=faces;
 }
 int divisions(float len)const{return max(1,int(ceil(len/(quality==0?.79f:.467f))));}
 void reach(Groups&details,Edge a,Edge b){
  float len=dist(a.p,b.p);
  if(len<.056f)return;
  auto mid=(a.p+b.p)*.5f;
  vec3 across=unit(a.n+b.n,a.n);
  float extent=.5f*len+2.25f;
  if(!open(mid+across*.42f,extent))return;
  auto&m=nature::nearby(details,mid);
  vec3 tangent=unit(horiz(b.p-a.p));
  auto derivative=[&](vec3 n){
   auto t=out(n);
   return dot(t,tangent)<0?-t:t;
  };
  int count=divisions(len);
  u32 prior=0;
  for(int j=0;j<=count;j++){
   float t=float(j)/count;
   auto p=mix(a.p,b.p,t),n=unit(mix(a.n,b.n,t),across);
   // Hermite tangents round the corners of a sampled contour. Clamp the
   // offset towards the sea so no new geometry projects into dry land.
   auto curve=(derivative(a.n)*(1-t)-derivative(b.n)*t+tangent*(2*t-1))*len*t*(1-t);
   float lift=clamp(dot(n,curve),-.146f,.32f);
   float grade=smoothstep(.18f,.61f,mix(a.slope,b.slope,t));
   float scatter=.56f*grain(p,.416f)+.29f*grain(p,1.625f)+.15f*grain(p,3.43f);
   float width=max(.164f,.12f+(.412f+1.036f*grade)*scatter+lift);
   float h=-.018f+(.074f+.17f*grade)*smoothstep(.187f,.783f,scatter);
   auto base=u32(m.v.size());
   if(!shore.wet(p+n*.009f)||!shore.wet(p+n*width)){prior=0;continue;}
   auto vertex=[&](float x,float y,float tilt,float light){
    auto q=p+n*x+Y*y;
    // Reuse the intertidal terrain finish across the join. The extra
    // shoulder has its own normals but shares the same world grain.
    m.vertex(q,unit(n*tilt+Y),flat(q)*.28f,{vec3(light),GRASS,-1.f});
   };
   vertex(.009f,-.018f,-.482f,.63f);
   vertex(width*.105f+.013f,h,.061f,.981f);
   vertex(width*.539f,h*.607f,.48f,.78f);
   vertex(width,-.166f,1.13f,.61f);
   if(prior){
    for(u32 i=0;i<3;i++){
     u32 u=prior-1+i,v=base+i;
     if(dot(out(tangent),n)<0)std::swap(u,v);
     m.idx.insert(m.idx.end(),{u,u+1,v+1,u,v+1,v});
    }
   }
   prior=base+1;
   if(j==count)continue;
   u32 id=nature::slot(p);
   RNG rng(id);
   float wetness=grain(p,.821f);
   auto p0=p+tangent*(len/count*.41f);
   if(wetness>.216f&&grade>.07f&&rng.yes(density*1.31f)){
    float r=clamp(.091f+grade*.501f*wetness,.102f,.487f)*rng.range(.71f,1.214f);
    auto q=p0+n*max(r+.019f,width*.389f);
    stone(m,q,n,r,min(.49f,r*rng.range(.456f,1.17f)),id);
   }
   if(quality>0&&wetness>.185f)for(int z=0;z<(quality>1?2:1);z++){
    if(!rng.yes(density*.714f))continue;
    float along=rng.range(-.133f,.133f);
    auto q=p0+tangent*along+n*(width*rng.range(.58f,1.13f));
    float r=rng.range(.053f,.138f);
    stone(m,q,n,r,r*rng.range(.51f,1.163f),id+11u+z);
   }
  }
 }
 void build(const Mesh&m,size_t start,Groups&details){
  // Never put loose shingle on a surveyed quay or a through-deck.
  if(!shore.bank.segments.empty())return;
  // Spread the loose stones over the full coastline. Reserving the
  // continuous base first prevents a visible cutoff at the last inlet.
  int spans=0;
  for(size_t j=start;j+3<m.v.size();j+=4)if(m.v[j].emit==-5.f)
   spans+=divisions(dist(edge(m.v[j],m.v[j+1]).p,edge(m.v[j+2],m.v[j+3]).p));
  if(!spans)return;
  remaining=(quality==0?4100:quality==1?9100:19700)-spans*6;
  density=clamp(remaining/(spans*(quality==0?19.f:quality==1?38.f:47.f)),0.f,1.f);
  for(size_t j=start;j+3<m.v.size();j+=4){
   if(m.v[j].emit!=-5.f)continue;
   reach(details,edge(m.v[j],m.v[j+1]),edge(m.v[j+2],m.v[j+3]));
  }
 }
};
} // harbourWater
