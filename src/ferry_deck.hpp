#pragma once
#include "ferry_specs.hpp"

namespace ferry {
// All deck dimensions are in the vessel's own waterline frame. Physics and
// rendering share the stair profile, passenger limits and seat reservations.
namespace deck {
constexpr float stairFoot=-4.48f,stairHead=0.f,stairHalf=.765f,gateHalf=1.02f;
constexpr int rises=16;
constexpr float going=(stairHead-stairFoot)/rises;
constexpr float radius=.215f;
inline bool star(const Spec&v){return v.kind==Vessel::Star;}
inline float start(const Spec&v,bool upper){
 return star(v)?-11.31f:upper?-14.97f:-15.27f;
}
inline float end(const Spec&v,bool upper){
 return star(v)?11.31f:upper?8.23f:13.21f;
}
inline float sideWall(const Spec&v,bool upper){
 return .5f*v.beam-(upper?(star(v)?.18f:.39f):.085f);
}
inline float rise(const Spec&v,int step){
 return mix(v.deck,v.upper,float(step)/rises);
}
inline float rowPitch(const Spec&v){return star(v)?.999f:.952f;}
inline float seatPitch(const Spec&v){return star(v)?.493f:.535f;}
inline float inboard(const Spec&v){return star(v)?1.795f:1.886f;}
inline int count(const Spec&v){return star(v)?3:4;}
inline float outboard(const Spec&v){return inboard(v)+seatPitch(v)*count(v);}
inline float afterCabin(const Spec&v){return star(v)?-9.17f:-9.46f;}
struct Row {
 float z;
 bool upper;
 int facing;
};
inline vector<Row> layout(const Spec&v){
 vector<Row> rows;
 for(bool upper:{false,true}){
  float rear=star(v)?-8.47f:upper?-8.42f:-13.76f;
  float front=star(v)?8.47f:upper?6.78f:9.18f;
  int n=int((front-rear)/rowPitch(v))+1;
  for(int j=0;j<n;j++){
   float z=rear+j*rowPitch(v);
   rows.push_back({z,upper,star(v)&&z<0?-1:1});
  }
 }
 return rows;
}
inline const vector<Row>& rows(const Spec&v){
 static const array<vector<Row>,3> table{layout(vessels[0]),layout(vessels[1]),layout(vessels[2])};
 return table[int(v.kind)];
}
}

struct Seat {vec3 p;int facing;};
inline const vector<Seat>& seats(const Spec&v){
 static const auto table=[]{
  array<vector<Seat>,3> result;
  for(auto&v:vessels){
   auto&list=result[int(v.kind)];
   for(auto row:deck::rows(v))for(float s:{-1.f,1.f})for(int i=0;i<deck::count(v);i++){
    float x=deck::inboard(v)+(i+.5f)*deck::seatPitch(v);
    list.push_back({{s*x,row.upper?v.upper:v.deck,row.z},row.facing});
   }
  }
  return result;
 }();
 return table[int(v.kind)];
}

// Keep an aisle or window seat available in every bank. Occupancy does
// not depend on frame order, the current LOD or the direction of travel.
inline bool occupied(const Spec&v,int seatIndex){
 int n=deck::count(v),column=seatIndex%n;
 if(column<1||column>=n-1)return false;
 return hash32(unsigned(seatIndex)+1193u*(int(v.kind)+1))%100u<(n==3?24u:14u);
}

inline vec3 spawn(const Spec&v,float side){
 return {side*(v.beam*.5f-.92f),v.deck,v.access};
}

// from and p are local foot positions. Choose the correct landing by the
// previous height even if the player is still easing over a stair nosing.
inline bool support(const Spec&v,vec3 from,vec3 p,float&floor,float openSide=0){
 using namespace deck;
 float x=abs(p.x),z=p.z;
 bool upper=from.y>(v.upper+v.deck)*.5f;
 if(x<stairHalf+radius&&z>stairFoot-radius&&z<stairHead+radius){
  if(x>stairHalf-radius){
   // The two side guards extend all the way to the end of the opening.
   if(z>stairFoot&&z<stairHead)return false;
  }else if(z>=stairFoot&&z<stairHead){
   int step=clamp(int((z-stairFoot)/going)+1,1,rises);
   floor=rise(v,step);
   // Crossing a full-height balustrade from an adjacent row is invalid.
   return abs(from.y-floor)<.57f&&abs(from.x)<stairHalf;
  }
  // No path under the stairs from ahead or backwards off the top deck.
  if((z<=stairFoot&&upper)||(z>=stairHead&&!upper))return false;
 }
 if(z<start(v,upper)+radius||z>end(v,upper)-radius)return false;
 if(x>sideWall(v,upper)-radius-.06f){
  if(upper||openSide*p.x<=0||x>.5f*v.beam+.035f||
     abs(z-v.access)>min(.894f,gateHalf*abs(openSide))-radius)return false;
 }
 if(x>inboard(v)-radius&&x<outboard(v)+radius){
  for(const auto&row:rows(v))if(row.upper==upper&&abs(z-row.z)<.302f+radius)return false;
 }
 floor=upper?v.upper:v.deck;
 return true;
}

inline bool sheltered(const Spec&v,vec3 p){
 return p.y<v.upper-.35f||(p.z>deck::afterCabin(v)&&(!deck::star(v)||p.z<9.17f));
}
} // ferry
