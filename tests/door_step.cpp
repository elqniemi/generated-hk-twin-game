#include "exploration.hpp"
#include <iostream>

static void check(bool valid,const char*error){if(!valid)throw std::runtime_error(error);}

int main(){
 Explore g;g.init();
 auto&rail=g.rail;auto&w=g.player;
 int matched=0,supported=0,walked=0,reverse=0;
 float worst=0;
 for(int id=0;id<int(db.stations.size());id++){
  auto m=std::make_unique<Metro>();m->load(id,false);m->furnish();
  m->rooms.parts.clear();g.city.stations.emplace_back(std::move(m));
 }
 for(auto&svc:rail.services)for(int j=0;j+1<int(svc.stops.size());++j){
  const Stop&stop=svc.stops[j];
  auto&m=*g.city.station(stop.station);
  g.reset();rail.meet({svc.id,j},-4);
  auto tr=svc.state(rail.clock,0);
  for(int car=0;car<svc.cars;car++){
   coaches::Pose pose(svc,rail.carS(svc,tr,car));
   vec3 normal=pose.right*tr.side;
   for(int index=-2;index<=2;index++){
    vec3 centre=pose.p+pose.axis*(4.32f*index);
    vec3 lobby=centre+normal*2.97f;
    if(!m.support(lobby))continue;
    ++supported;
    auto d=DoorStep::nearest(rail,tr,lobby,false);
    if(d.car!=car||distance(d.lobby(),lobby)>.015f)continue;
    ++matched;
    Train closed=tr;closed.open=0;
    check(DoorStep::nearest(rail,closed,lobby,false).car<0,"closed train accessible");
    check(DoorStep::nearest(rail,tr,centre-normal*2.97f,false).car<0,"rear doors accessible");
    DoorStep step;
    step.startWalk(w,lobby,d.at(2.21f),d.at(1.02f),d.at(.51f));
    float minGap=99;
    while(step.active()){
     vec3 old=w.p;
     step.advance(w,1.f/120);
     float gap=abs(dot(w.p-centre,normal)-1.72f);
     minGap=min(gap,minGap);
     if(gap<.15f)check(abs(dot(w.p-centre,pose.dir))<.49f,"sill outside door");
     worst=max(worst,distance(w.p,old));
    }
    check(minGap<.028f&&distance(w.p,d.at(.51f))<.001f,"incomplete crossing");
   }
  }
  // Walk straight across the open central door using only movement.
  auto pose=coaches::Pose(svc,stop.s);vec3 normal=pose.right*tr.side;
  w.place(pose.p+normal*2.31f,yawOf(-normal),stop.station);
  g.chosen={svc.id,j};
  Controls fwd;fwd.fwd=1;
  check(g.walkThrough(fwd)&&g.riding()&&rail.currentCar==svc.cars/2,"walk-on failed");
  ++walked;
  g.tick({},1.44f);
  check(!g.crossing.active()&&abs(rail.alongCar-.325f)<.001f,"wrong door");
  w.yaw=yawOf(normal);rail.lateral=tr.side*.785f;g.coach({},0);
  auto d=DoorStep::nearest(rail,rail.onboard,w.p,true,false);
  if(d.car>=0&&DoorStep::landing(m,d.lobby())){
   check(g.walkThrough(fwd)&&!g.riding(),"walk-off failed");
   g.tick({},1.44f);
   check(!g.crossing.active()&&w.mode==stop.station&&distance(w.p,d.lobby())<.005f,"wrong landing");
   ++reverse;
  }
 }
 std::cout<<supported<<" supported, "<<matched<<" aligned. "<<walked<<" stepped on, "<<reverse<<" stepped off, worst 120 Hz step "<<worst<<" m\n";
 check(supported==10891&&matched==supported&&walked==278&&reverse>=260&&worst<.05f,"door walk regression");
}
