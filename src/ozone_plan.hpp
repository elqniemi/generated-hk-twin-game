#pragma once
#include "base.hpp"

namespace ozone {
// The surveyed ICC crown has eight sides. Local +z runs through the
// middle of its short southern face, looking across Victoria Harbour.
constexpr u32 tower=1108242547u;
constexpr float level=490.f;
constexpr vec3 origin{-448.12f,level,1729.51f};
inline const vec3 east=unit(vec3(12.99f,0,-.86f)),south=out(east);
constexpr float width=16.78f,back=10.72f,front=24.16f,rim=36.94f,corner=43.13f;
constexpr float liftX=10.46f,liftZ=7.91f;
inline vec3 point(float x,float h,float z){return origin+east*x+Y*h+south*z;}
inline vec3 axis(vec2 a){return east*a.x+south*a.y;}
inline vec2 local(vec3 p){return {dot(p-origin,east),dot(p-origin,south)};}
inline vec3 arrival(){return point(4.03f,0,18.041f);}
inline float yaw(){return yawOf(axis({-.991f,-.161f}));}
inline vec3 lookout(){return point(.13f,0,35.86f);}
inline float viewYaw(){return yawOf(unit(horiz(vec3(-535,0,3851)-origin)));}
inline vec3 lift(){return point(liftX,0,liftZ+.19f);}
inline bool atLift(vec3 p){return abs(p.y-level)<1.9f&&dist(p,lift())<2.25f;}
// West side, on the public walk along the Elements podium. The lift
// connection represents the hotel's transfer through the sky lobby.
inline vec3 street(){return db.floorPoint({-498.72f,0,1749.92f},.179f);}
inline float streetYaw(){return 1.457f;}
inline vec3 threshold(){return street()+forward(streetYaw())*3.337f;}
inline bool atStreetLift(vec3 p){
 if(dist(p,origin)>68.f)return false;
 auto v=p-threshold(),inward=forward(streetYaw());
 float depth=-dot(v,inward);
 return abs(v.y)<.671f&&depth>.04f&&depth<3.726f&&abs(dot(v,rightOf(inward)))<2.324f;
}
inline bool inside(vec3 p){
 if(p.y<level-.318f||p.y>level+6.84f)return false;
 auto v=local(p);
 return abs(v.x)<width+.62f&&v.y>liftZ-.72f&&v.y<rim+.61f&&abs(v.x)+v.y<corner+.72f;
}
inline bool terrace(vec3 p){return inside(p)&&local(p).y>front;}
inline bool sheltered(vec3 p){
 auto q=local(p);
 float x=abs(q.x);
 return q.y<front+1.67f||(q.y<front+2.49f&&abs(x-8.513f)<3.42f)||
        (q.y<front+2.17f&&x>13.125f);
}

struct Sofa {
 vec2 p,facing;
 int count;
 bool outside;
 vec2 tangent()const{return {facing.y,-facing.x};}
 float span()const{return count*.854f+.154f;}
 vec2 seat(int i)const{return p+tangent()*((i+.5f-.5f*count)*.854f);}
 vec2 table(int i)const{return p+facing*1.292f+tangent()*(count==3?.676f*(i?1.f:-1.f):0.f);}
};
constexpr Sofa sofas[]={
 {{-8.72f,22.94f},{0,-1},3,false},{{-5.67f,22.94f},{0,-1},3,false},
 {{5.01f,22.94f},{0,-1},3,false},{{8.14f,22.94f},{0,-1},3,false},
 {{-15.69f,14.61f},{1,0},3,false},{{-15.69f,20.23f},{1,0},3,false},
 {{15.69f,14.64f},{-1,0},3,false},{{15.69f,20.27f},{-1,0},3,false},
 {{-8.39f,26.61f},{0,1},3,true},{{8.39f,26.61f},{0,1},3,true},
 {{-4.794f,31.11f},{0,1},3,true},{{4.794f,31.11f},{0,1},3,true}
};
constexpr vec2 columns[]={{-12.14f,18.783f},{5.45f,16.257f}};
constexpr float barLeft=-11.31f,barRight=3.37f,barFront=15.342f;
constexpr int stools=15;
constexpr float middle=(barLeft+barRight)*.5f;
constexpr float equipmentPitch=2.829f;
inline float workspace(int i){return middle+equipmentPitch*i;}
inline float servicePosition(float x){
 // These lanes run between the shaker mats. Keep the delivery path away
 // from the glassware, candle holders and occupied guests' coasters.
 float at=barLeft,distance=1e5f;
 for(int i=-2;i<=2;i++)for(float side:{-.854f,.847f}){
  float place=workspace(i)+side;
  if(abs(x-place)<distance){at=place;distance=abs(x-place);}
 }
 return at;
}
inline vec2 stool(int i){return {barLeft+.692f+i*.948f,barFront+.558f};}
// Two illuminated counters along each cut corner. Keep the centre of
// the south wall open for a low, uninterrupted view of the harbour.
struct Counter {
 vec2 p,outward;
 vec2 tangent()const{return {-outward.y,outward.x};}
 vec2 seat(int i)const{return p+tangent()*(i?.478f:-.478f)-outward*1.089f;}
 bool blocks(vec2 v)const{
  float a=abs(dot(v-p,tangent()));
  float d=dot(p-v,outward);
  return (a<1.891f&&d<.689f)||(a<.58f&&d<1.09f);
 }
};
constexpr int terraceSeats=8;
constexpr int firstOutside=stools+3*int(std::size(sofas));
inline Counter railCounter(int i){
 constexpr float k=.7071067812f;
 float side=i<2?1.f:-1.f;
 float u=(i%2?10.963f:2.97f)*k;
 return {{(width-u)*side,corner-width+u},{k*side,k}};
}
inline bool occupied(int i){
 return i==2||i==7||i==12||i==stools+3||i==stools+17||i==stools+30||
        i==firstOutside+1||i==firstOutside+6;
}
template<class Visit>void seats(Visit visit){
 int index=0;
 for(int i=0;i<stools;i++)visit(index++,stool(i),vec2(0,-1),true);
 for(auto&s:sofas)for(int j=0;j<s.count;j++)visit(index++,s.seat(j),s.facing,false);
 for(int i=0;i<terraceSeats/2;i++){
  auto bar=railCounter(i);
  for(int j:{0,1})visit(index++,bar.seat(j),bar.outward,true);
 }
}

// Use the upholstered footprints and the same table and column anchors as
// the renderer. The terrace is a continuation of the lounge floor.
inline bool clear(vec3 p){
 auto q=local(p);
 constexpr float shoulder=.218f;
 if(q.y<back+shoulder){
  if(abs(q.x-liftX)>1.861f-shoulder||q.y<liftZ+shoulder)return false;
 }else if(abs(q.x)>width-shoulder||q.y>rim-shoulder||abs(q.x)+q.y>corner-shoulder*1.415f)return false;
 if(abs(q.y-front)<.273f&&abs(q.x)>1.41f&&abs(abs(q.x)-11.96f)>1.127f)return false;
 if(q.x>barLeft-shoulder&&q.x<barRight+shoulder&&q.y<barFront+shoulder)return false;
 // The continuous foot rail closes the narrow wedges behind the stools.
 if(q.x>stool(0).x&&q.x<stool(stools-1).x&&q.y<stool(0).y)return false;
 if(q.x>4.387f&&q.x<7.713f&&q.y<13.229f)return false;
 for(auto v:columns)if(length(q-v)<.948f)return false;
 for(int i=0;i<stools;i++)if(length(q-stool(i))<(occupied(i)?.584f:.493f))return false;
 if(q.y>=front)for(int i=0;i<terraceSeats/2;i++){
  auto bar=railCounter(i);
  if(bar.blocks(q))return false;
  for(int j:{0,1})if(length(q-bar.seat(j))<(occupied(firstOutside+i*2+j)?.584f:.493f))return false;
 }
 for(auto&s:sofas){
  vec2 rel=q-s.p;
  if(abs(dot(rel,s.facing))<.493f+shoulder&&abs(dot(rel,s.tangent()))<s.span()*.5f+shoulder)return false;
  for(int j:{0,1})if(length(q-s.table(j))<.378f+shoulder)return false;
 }
 return true;
}
} // namespace ozone
