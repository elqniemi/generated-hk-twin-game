#pragma once
// Station surveys include paths through podiums and landings that overlap
// an entrance in plan view. A person already walking a measured indoor
// connection should stay on that floor until actually leaving the station.
namespace portals {
inline bool mappedStep(const Metro&m,vec3 p,vec3 q,float&height){
 vec3 v=horiz(q-p);
 if(len2(v)<1e-10f)return false;
 auto direction=unit(v);
 // While leaving through the centre of a doorway, stay on its apron.
 // A stair may project onto this approach from another floor.
 for(const auto&t:m.doorways)if(t.includes(q,.06f)&&t.along(q)>.01f&&
    (abs(t.lateral(q))<.32f||t.anchored)&&abs(t.height(p)-p.y)<.105f&&dot(direction,t.n)>.99f){
   // Hung Hom and Siu Hong have a stair in the middle and a level
   // passage alongside it. The exact centre belongs to the stair.
   if(((m.s.code=="HUH"&&(t.label=="A3"||t.label=="D2"))||
      (m.s.code=="SIH"&&t.label=="C1"))&&dot(direction,t.n)>.9997f)continue;
   return false;
 }
 // At these landings, two different levels share the same projection.
 // Follow the surveyed level section only while aligned with its axis.
 auto flat=[&](vec3 a,vec3 b,float tolerance=.043f){
  if(abs(p.y-a.y)>.16f || dist(q,foot(q,a,b))>.125f ||
    abs(dot(direction,out(unit(horiz(b-a)))))>tolerance)return false;
  height=a.y;return true;
 };
 if(m.s.code=="DIH"&&flat({3685.825f,9.231f,-2323.703f},{3687.510f,9.231f,-2325.740f}))return true;
 if(m.s.code=="KWT"&&flat({6335.514f,3.200f,693.568f},{6338.595f,3.200f,695.735f},.021f))return true;
 if(m.s.code=="OLY"){
  if(flat({-422.364f,9.450f,13.082f},{-422.065f,9.450f,13.728f},.10f))return true;
  for(auto&board:m.survey.boards)if(abs(board.pad.y-p.y)<.73f&&dist(board.pad,q)<.91f)return false;
 }

 // The survey describes each tread run and each landing separately.
 // Choose the near-continuous, aligned segment at folded flights and at
 // stations where a stair overlaps a platform or another grade in plan.
 bool leaving=false;
 for(const auto&t:m.doorways)if(!t.walkway&&t.includes(q,.34f)&&t.along(q)>.12f&&
    abs(t.height(p)-p.y)<.085f&&dot(direction,t.n)>.965f){leaving=true;break;}
 float best=1e6f;
 for(auto f:m.links){
  if(f->sub==10)continue;
  for(size_t j=1;j<f->p.size();j++){
   auto a=f->p[j-1],b=f->p[j];
   if(p.y<min(a.y,b.y)-.31f||p.y>max(a.y,b.y)+.31f)continue;
   if(q.x<min(a.x,b.x)-.24f||q.x>max(a.x,b.x)+.24f||
      q.z<min(a.z,b.z)-.24f||q.z>max(a.z,b.z)+.24f)continue;
   if(dot(horiz(b-a),v)<0)std::swap(a,b);
   vec3 tangent=unit(horiz(b-a));
   float along=dot(v,tangent);
   if(along<.000005f||dot(direction,tangent)<.917f||dot(q-a,tangent)<.00001f||
      dot(q-b,tangent)>.002f)continue;
   auto start=foot(p,a,b),end=foot(q,a,b);
   if(dist(q,end)>.29f||abs(start.y-p.y)>.31f||abs(end.y-p.y)>.61f)continue;
   float error=dist(q,end)+abs(start.y-p.y)*.67f+.55f*(1.f-dot(direction,tangent));
   if(leaving&&abs(start.y-end.y)<.0008f)continue;

   // At a shared landing both paths can have identical XY projections.
   // Prefer the flight when entering its run from the exact landing.
   if(abs(a.y-b.y)>.041f&&dist(a,p)<.32f&&abs(start.y-p.y)<.045f)error-=.024f;
   if(error<best){best=error;height=end.y;}
  }
 }
 return best<.275f;
}
}
