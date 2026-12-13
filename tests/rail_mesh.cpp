#include "rail.hpp"

// Probe the final station meshes as well as their source walls. In
// particular, decorative boards 4.56 m behind a screen do not exist in
// metro.hk. They used to obstruct adjacent tracks and curved approaches.
int main(){
 db.init();
 Railway railway;railway.load();
 int stops=0,probes=0,blocked=0,intersections=0;
 for(int id=0;id<int(db.stations.size());id++){
  Metro station;station.load(id,false);station.compose();
  // Compute the same cluster extents as the renderer, without a GPU upload.
  for(auto&entry:station.rooms.parts){
   auto&part=entry.second;
   for(auto&v:part.m.v)part.include(v.pos);
   for(auto&box:part.m.boxes){
    auto extent=(abs(box.r)+abs(box.u)+abs(box.n))*.5f;
    part.include(box.center-extent);part.include(box.center+extent);
   }
  }
  for(auto ref:railway.departures[id]){
   auto&svc=railway.services[ref.line];auto&s=svc.stops[ref.index];
   float rear=11+22*(svc.cars/2),front=22*svc.cars-rear;
   int start=svc.segment(s.s-(ref.index?203.f:rear));
   int end=svc.segment(s.s+(ref.index+1<int(svc.stops.size())?203.f:front));
   bool hit=false;
   for(int k=start;k<=end;k++){
    auto a=svc.path[k].p,b=svc.path[k+1].p;
    auto right=out(unit(horiz(b-a)));
    for(float side:{0.f,1.45f,-1.45f}){
     probes++;
     fitout::Passage probe(a+side*right,b+side*right);
     for(auto&entry:station.rooms.parts){
      auto&part=entry.second;
      if(!probe.overlaps(part.lo,part.hi)||!probe.obstructed(part.m))continue;
      if(!hit&&blocked<12)std::cerr<<station.s.code<<" "<<svc.branch<<" "<<svc.direction
         <<" platform "<<s.number<<" obstruction "<<svc.path[k].s-s.s<<" m from stop at side "<<side<<"\n";
      intersections++;hit=true;
     }
    }
   }
   stops++;blocked+=hit;
  }
 }
 std::cout<<stops<<" service stops, "<<probes<<" station mesh probes, "
          <<blocked<<" obstructed stops, "<<intersections<<" intersecting clusters\n";
 return blocked||stops!=304||probes<55000;
}
