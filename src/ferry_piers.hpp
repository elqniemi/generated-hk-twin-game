#pragma once
#include "ferry_routes.hpp"
#include "mesh.hpp"
#include "pavement.hpp"
#include "ferry_quay.hpp"
#include "ferry_gate.hpp"
#include "quays.hpp"

namespace ferry {
namespace pier {
// West of the Central terminal the original ramp ended with a 55 cm
// drop facing the public path. Extend the exposed part to the surveyed
// red paving. Landings either side of the door stay outside the building.
struct Promenade {
 static constexpr int cols=24,rows=4;
 static constexpr float width=35.2f,depth=5.38f;
 vec3 p[rows+1][cols+1];
 Promenade(){
  auto axis=unit(coast[6]-coast[5]),normal=out(axis);
  for(int j=0;j<=rows;j++)for(int i=0;i<=cols;i++){
   float z=depth*j/rows;
   auto q=coast[5]+axis*(width*i/cols)+normal*(rampWidth+z);
   float h=db.ground(q)+streets::top(4)+.019f;
   p[j][i]=at(q,clamp(h,rampHeight-.073f*z,rampHeight+.086f*z));
  }
 }
 float height(float x,float z)const{
  float u=clamp(x*cols/width,0.f,float(cols)),v=clamp(z*rows/depth,0.f,float(rows));
  int i=min(cols-1,int(u)),j=min(rows-1,int(v));u-=i;v-=j;
  float a=p[j][i].y,b=p[j+1][i].y,c=p[j+1][i+1].y,d=p[j][i+1].y;
  return u<=v?a+(b-a)*v+(c-b)*u:a+(d-a)*u+(c-d)*v;
 }
 void draw(Mesh&m)const{
  for(int j=0;j<rows;j++)for(int i=0;i<cols;i++){
   auto a=p[j][i],b=p[j+1][i],c=p[j+1][i+1],d=p[j][i+1];
   vec2 scale(depth/rows*.31f,width/cols*.31f);
   m.quad(a,b,c,d,{0xb7ada2,STONE},scale*vec2(j,-i-1),scale*vec2(j+1,-i));
   auto fascia=[&](vec3 x,vec3 y){m.quad(x-Y*.57f,y-Y*.57f,y,x,{0x87827a,CONCRETE});};
   if(i==0)fascia(a,b);
   if(i+1==cols)fascia(c,d);
   if(j+1==rows)fascia(b,c);
  }
 }
};
inline const Promenade& promenade(){static const Promenade area;return area;}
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
  if(i==5&&z<0&&z>=-stairDepth){
   float x=t*length(span);
   if(x>=stairLeft&&x<=stairRight)h=max(h,quayHeight);
  }
  if(i==5&&z>rampWidth&&z<=rampWidth+Promenade::depth){
   auto x=t*length(span);
   if(x<=Promenade::width)h=max(h,promenade().height(x,z-rampWidth));
  }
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
 using Row=array<vec3,5>;
 vector<Row> landing;
 Gate ticket;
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
   // Pass west of the covered stair at Pier 7. Its retained lower
   // landing and approach must also fit between the two guard rails.
   if(id==2)line.insert(line.end(),{{-375.15f,4.64f,3555.2f},{-381.87f,4.65f,3563.65f},
                                    {-381.87f,4.65f,3566.35f},{-377.81f,4.65f,3570.11f}});
  }else{
   line={p-d*4.4f,p+d*4.4f};
   if(id==0)line.insert(line.end(),{{-14022.85f,3.8f,12197.4f},{-14017.94f,3.87f,12197.56f}});
   if(id==1)line.insert(line.end(),{{-13111.55f,2.95f,3817.63f},{-13105.15f,3.11f,3814.7f},
          {-13102.88f,3.31f,3810.45f},{-13106.9f,3.61f,3797.92f},{-13110.1f,3.87f,3785.45f}});
   if(id==2)line.insert(line.end(),{point(hallStart,hallFloor),point(hallEnd,hallFloor)});
  }
  // The island streets run across the public landing. End the guards
  // before the street, leaving the full lane clear of posts and flaps.
  // San Hing Praya Street passes within 74 cm of the ferry reference.
  bool island=end&&id!=2;
  auto axis=unit(horiz(stop.shore-line.back()));
  auto heel=stop.shore-axis*(island?(id?1.76f:2.84f):0.f);
  line.push_back(heel);
  // One transverse vector per joint. The mesh, guard rails and player
  // all use these same mitres, including the return beside Lo Peng St.
  for(size_t i=0;i<line.size();i++){
   auto axis=[&](size_t j){return unit(horiz(line[j+1]-line[j]));};
   auto left=axis(i?i-1:0),right=axis(min(i,line.size()-2));
   auto r=out(left+right)*(half/(1.f+dot(left,right)));rim.push_back(r);
   lo=min(lo,line[i]-abs(r)-2.f);hi=max(hi,line[i]+abs(r)+2.f);
  }
  ticket.place(line,stop.building==kowloon);
  floor(ticket.p,ticket.p.y);
  // Leave the surveyed shore coordinates intact. Small fan-shaped
  // thresholds carry the passenger from the raised pier into the pavement.
  // At Pier 6 the nearest public paving stops 8 m before the ramp.
  float length=island?(id?1.76f:1.63f):id==1?8.86f:2.26f;
  int rows=int(ceil(length/.73f));
  for(int j=0;j<=rows;j++){
   float s=length*j/rows;
   auto&row=landing.emplace_back();
   for(int i=0;i<5;i++){
    float u=.5f*i-1.f;
    auto q=heel+axis*s+rim.back()*(u*(1+.115f*s/length));
    float h=island?quays::walkHeight(q,streets::top(2)):apron(q,db.ground(q)+streets::top(3));
    q.y=mix(q.y,h+.017f,clamp(s/min(length,1.76f),0.f,1.f));
    row[i]=q;lo=min(lo,q-.01f);hi=max(hi,q+.01f);
   }
  }
 }
 size_t shelterStart()const{
  size_t end=line.size()-1;
  return stop.building==kowloon?end:std::max(size_t(3),end-2);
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
  for(size_t j=1;j<landing.size();j++)for(int i=1;i<5;i++){
   auto&a=landing[j-1];auto&b=landing[j];
   if(sample(a[i-1],a[i],b[i])||sample(a[i-1],b[i],b[i-1]))return true;
  }
  return false;
 }
 bool blocks(vec3 from,vec3 q)const{
  if(!near(q))return false;
  if(ticket.blocks(from,q))return true;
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

struct GateDrive {
 array<GateMotion,6> motion{};
 template<class Lens>void draw(Mesh&m,const Lens&c,float time){
  auto&locations=approaches();
  for(size_t i=0;i<locations.size();i++){
   auto&g=locations[i].ticket;
   float gap=len2(g.p-c.eye);
   if(gap>sq(115.f))continue;
   motion[i].update(g,c.eye,time);
   if(c.intersects(g.p-vec3(2,.12f,2),g.p+vec3(2,1.42f,2)))
    motion[i].draw(m,g,gap<sq(37.f));
  }
 }
};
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
// Eye clearance below the gate signs, hall lintels and lights. Only
// consider passengers on this deck. The upper galleries cross it.
inline float pierCeiling(vec3 p){
 for(auto&walk:pier::approaches()){
  float floor;
  if(!walk.floor(p,floor)||abs(floor-p.y)>.355f)continue;
  auto&g=walk.ticket;
  if(abs(dot(p-g.p,g.d))<.51f&&abs(dot(p-g.p,g.r))<1.6f)
   return g.p.y-p.y+g.signCenter-.5f*(g.signHeight+.075f)-.15f;
  auto v=p-walk.stop.gate;
  if(len2(horiz(v))<sq(5.f)){
   float t=dot(v,unit(horiz(walk.line[1]-walk.stop.gate)));
   if(abs(t-3.82f)<.5f)return 2.147f;
   if(abs(t)<1.98f&&dot(v,out(walk.stop.axis))*walk.stop.side>1.f)return 2.15f;
   if(abs(t)<4.59f)return 2.7f;
  }
  if(walk.stop.building==pier::kowloon){
   auto t=dot(v,walk.stop.axis);
   if(t>pier::hallStart-.43f&&t<pier::hallEnd+.43f)
    return min(abs(t-pier::hallStart),abs(t-pier::hallEnd))<.445f?2.055f:2.48f;
  }
  for(size_t i=walk.shelterStart();i<walk.line.size();i++)
   if(dist(p,foot(p,walk.line[i-1],walk.line[i]))<1.85f)return 2.64f;
 }
 return 1e6f;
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
