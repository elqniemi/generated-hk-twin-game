#pragma once
#include "ferry_routes.hpp"
#include "mesh.hpp"

namespace ferry {
namespace pier {
inline constexpr vec3 coast[]={{-870.37f,0,3420.17f},{-782.77f,0,3440.79f},{-687.74f,0,3465.25f},
   {-593.55f,0,3490.71f},{-499.45f,0,3520.62f},{-407.04f,0,3553.43f},
   {-341.87f,0,3582.02f},{-249.58f,0,3624.48f}};
constexpr float quayHeight=4.55f,quayWidth=8.46f,rampHeight=5.51f,rampWidth=19.1f;
inline vector<vec3> edge(int layer){return {coast[layer-55],coast[layer-56]};}
// The landmark's paved apron extends inland from its quay line. Keep its
// public surface available behind the gangway even where terrain cells
// slope down into the harbour. The same datum drives both meshes.
inline float apron(vec3 p,float h){
 if(p.x< -600||p.x> -240||p.z<3480||p.z>3645)return h;
 for(int i=3;i<7;i++){
  auto a=coast[i],span=coast[i+1]-a;
  float t=dot(p-a,span)/len2(span);
  if(t<0||t>1)continue;
  float z=dot(p-a,out(unit(span)));
  bool rises=i>=5;
  if(z<0||z>(rises?rampWidth:quayWidth))continue;
  float slope=clamp((z-quayWidth)/(rampWidth-quayWidth),0.f,1.f);
  h=max(h,mix(quayHeight,rampHeight,slope));
 }
 return h;
}
constexpr float half=1.65f;
constexpr float gateHalf=1.02f;
constexpr u32 kowloon=1108244376;
constexpr float hallFloor=3.87f,hallHeight=2.84f,hallStart=26.f,hallEnd=42.f;
struct Approach {
 const Pier& stop;
 const Pier& destination;
 int crossing;
 vector<vec3> line,rim;
 vec3 lo{1e6},hi{-1e6};

 // The traffic-side landing stays tangent to the hull. The walk then
 // follows the outside of the surveyed building, reaching its forecourt
 // where the actual street has enough space for a 3.3 m clear opening.
 Approach(int id,int end):stop(routes()[id].stops[end]),
     destination(routes()[id].stops[!end]),crossing(id){
  vec3 p=stop.gate,d=stop.axis;
  auto point=[&](float t,float h){return at(p+d*t,h);};
  if(!end){
   line={p+d*4.4f,p-d*4.4f};
   if(id==0)line.insert(line.end(),{{-560.56f,4.64f,3495.1f},{-562.38f,4.65f,3501.4f}});
   if(id==1)line.insert(line.end(),{{-466.6f,4.64f,3521.1f},{-468.9f,4.65f,3530.05f}});
   if(id==2)line.insert(line.end(),{{-375.15f,4.64f,3555.2f},{-377.29f,4.65f,3564.6f}});
  }else{
   line={p-d*4.4f,p+d*4.4f};
   if(id==0)line.insert(line.end(),{{-14022.85f,3.8f,12197.4f},{-14017.94f,3.87f,12197.56f}});
   if(id==1)line.insert(line.end(),{{-13111.55f,2.95f,3817.63f},{-13105.15f,3.11f,3814.7f},
          {-13102.88f,3.31f,3810.45f},{-13106.9f,3.61f,3797.92f},{-13110.1f,3.87f,3785.45f}});
   if(id==2)line.insert(line.end(),{point(hallStart,hallFloor),point(hallEnd,hallFloor)});
  }
  line.push_back(stop.shore);
  // One transverse vector per joint. The mesh, guard rails and player
  // all use these same mitres, including the return beside Lo Peng St.
  for(size_t i=0;i<line.size();i++){
   auto axis=[&](size_t j){return unit(horiz(line[j+1]-line[j]));};
   auto left=axis(i?i-1:0),right=axis(min(i,line.size()-2));
   auto r=out(left+right)*(half/(1.f+dot(left,right)));rim.push_back(r);
   lo=min(lo,line[i]-abs(r)-2.f);hi=max(hi,line[i]+abs(r)+2.f);
  }
 }
 bool near(vec3 q)const{return q.x>=lo.x&&q.x<=hi.x&&q.z>=lo.z&&q.z<=hi.z;}
 // Match the exact diagonal and floor triangles, including a change
 // of pitch at the start of the ramp. No nearest-centreline jumps.
 bool floor(vec3 q,float&h)const{
  if(!near(q))return false;
  auto sample=[&](vec3 a,vec3 b,vec3 c){
   auto u=b-a,v=c-a,w=q-a;float det=u.x*v.z-u.z*v.x;
   float x=(w.x*v.z-w.z*v.x)/det,z=(w.z*u.x-w.x*u.z)/det;
   if(x<-.0002f||z<-.0002f||x+z>1.0002f)return false;
   h=a.y+x*u.y+z*v.y;return true;
  };
  for(size_t i=1;i<line.size();i++){
   auto a=line[i-1],b=line[i],u=rim[i-1],v=rim[i];
   if(sample(a-u,b-v,b+v)||sample(a-u,b+v,a+u))return true;
  }
  return false;
 }
 bool blocks(vec3 from,vec3 q)const{
  if(!near(q))return false;
  auto edge=[&](vec3 a,vec3 b){
   auto p=foot(q,a,b);float gap=dist(q,p);
   return gap<.26f&&abs(p.y-from.y)<.64f&&gap+.0001f<dist(from,foot(from,a,b));
  };
  if(edge(line[0]-rim[0],line[0]+rim[0]))return true;
  for(size_t i=1;i<line.size();i++)
   for(float s:{-1.f,1.f})if(edge(line[i-1]+s*rim[i-1],line[i]+s*rim[i]))return true;
  return false;
 }
};
inline const array<Approach,6>& approaches(){
 static const array<Approach,6> all{{{0,0},{0,1},{1,0},{1,1},{2,0},{2,1}}};
 return all;
}
}
inline float pierFloor(vec3 p,float baseline){
 baseline=pier::apron(p,baseline);
 for(auto&walk:pier::approaches())if(walk.floor(p,baseline))break;
 return baseline;
}
inline bool pierBlocked(vec3 from,vec3 p){
 for(auto&walk:pier::approaches())if(walk.blocks(from,p))return true;
 return false;
}
inline bool pierSupport(vec3 from,vec3 p,float&floor){
 for(auto&walk:pier::approaches()){
  float level;
  if(walk.floor(p,level)&&abs(level-from.y)<.55f){floor=level;return true;}
 }
 return false;
}

// Cut just the passenger corridor through the Tsim Sha Tsui terminal.
// The original roof and upper deck, all exterior UVs and the landmark
// registration survive clipping. The solid shell stays intact elsewhere.
template<class Cut>
inline bool clipPierWall(Mesh&m,vec3 a,vec3 b,vec3 c,vec2 ta,vec2 tb,vec2 tc,vec3 n,Paint paint){
 // Share the slope-aware convex passage clipper used by stations.
 static const auto portal=[]{
  const auto&stop=routes()[2].stops[1];
  auto p=at(stop.gate,pier::hallFloor);
  Cut opening(p+stop.axis*pier::hallStart,p+stop.axis*pier::hallEnd);
  opening.limit[2]=opening.limit[3]=pier::half+.16f;
  opening.limit[4]=pier::hallHeight+.09f;
  opening.limit[5]=.09f;
  return opening;
 }();
 auto vertex=[&](vec3 p,vec2 uv){return Vertex{p,uv,packSnorm4x8(vec4(n,0)),paint.pack(),paint.e};};
 typename Cut::Face tri{vertex(a,ta),vertex(b,tb),vertex(c,tc)};
 if(!portal.intersects(tri))return false;
 vector<typename Cut::Face> outside;
 portal.subtract(tri,outside);
 for(auto&face:outside){
  if(len2(cross(face[1].pos-face[0].pos,face[2].pos-face[0].pos))<1e-10f)continue;
  for(auto&v:face){m.idx.push_back(u32(m.v.size()));m.v.push_back(v);}
 }
 return true;
}
}
#include "ferry_concourse.hpp"
