#include "approach.hpp"
#include <iomanip>

// Exercise the same station doorway choice and walking rules as the map's
// street destination, using the CPU side of the nearest detailed city tiles.
int main(int argc,char**argv){
 db.init();City city;city.rail.load();
 bool quick=argc>1&&string(argv[1])=="--fast";
 if(quick)city.quality=0;
 const char*filter=argc>(quick?2:1)?argv[quick?2:1]:nullptr;
 std::cout<<std::fixed<<std::setprecision(2);
 int routed=0,platforms=0,legs=0,walked=0;
 int entrances=0,spawns=0,street=0,entered=0,blocked=0,stuck=0,walkways=0,reconstructed=0;
 for(int i=0;i<int(db.stations.size());i++){
  const auto&s=db.stations[i];
  if(filter&&s.code!=filter)continue;
  auto focus=City::focusOf(db.floorPoint(s.platform));
  city.stations.clear();
  for(int id=0;id<int(db.stations.size());id++){
   if(dist(focus,db.stations[id].platform)>=City::stationRadius)continue;
   auto metro=std::make_unique<Metro>();metro->load(id,false);
   metro->furnish();metro->rooms.parts.clear();
   city.stations.emplace_back(std::move(metro));
  }
  auto&m=*city.station(i);
  auto&doors=m.doorways;
  city.tiles.clear();auto xz=key(focus);
  int radius=city.quality?5:3;
  for(int x=-radius;x<=radius;x++)for(int z=-radius;z<=radius;z++){
   Key k{xz.first+x,xz.second+z};
   auto d=dist(center(k),focus);
   if(d>=radius*T+30.f)continue;
   auto tile=std::make_unique<Tile>();tile->k=k;tile->lod=City::tileLevel(d,city.quality);
   if(tile->lod==2){
    tile->survey.load(k);tile->survey.discardVectors();
    tile->roads=db.streets.load(k);tile->paths=db.paths.load(k);
   }
   tile->buildings=db.blocks.load(k);
   tile->buildings.erase(std::remove_if(tile->buildings.begin(),tile->buildings.end(),natureOpenBay),tile->buildings.end());
   city.tiles.emplace(k,std::move(tile));
  }
  Walker w;
  entrances+=int(doors.size());
  auto a=approach(city,m,w);
  w.place(a.spawn,0,arrivalMode(m,a.door));
  bool ok=!w.insideBuilding(city,w.p,.16f);spawns++;blocked+=!ok;
  std::cout<<s.code<<" "<<doors.size()<<" ";
  if(a.door>=0){
   auto&t=doors[a.door];street++;
   if(t.walkway){
    walkways++;reconstructed+=!t.anchored;
    std::cout<<(t.anchored?"link ":"reconstructed ");
    if(t.run<2.f||abs(t.ground-t.p.y)>.15f*t.run)throw std::runtime_error("invalid connection");
   }
   std::cout<<t.label<<" "<<t.width<<"m "<<a.cost<<" "<<t.along(w.p)<<" ";
   int n=int(ceil(dist(w.p,t.p)/.067f));
   for(int j=1;j<=n;j++){
    if(!w.move(city,horiz(mix(a.spawn,t.p,float(j)/n)-w.p)))break;
   }
   if(w.mode==i&&distance(w.p,t.p)<.17f){
    entered++;
    WalkGraph network(m);
    auto entrance=w;
    auto verify=[&](Path path){
     w=entrance;
    if(filter){
     int index=0;
     for(auto q:path.points)std::cerr<<index++<<"  "<<q.x<<"  "<<q.y<<"  "<<q.z<<"\n";
     std::cerr<<"path "<<path.length<<" m to "<<path.goal<<"\n";
    }
    if(!path.points.empty()){
     bool reached=true;
     for(auto q:path.points){
      vec3 start=w.p;
      bool lift=false;
      for(auto f:m.lifts)for(int side:{0,1})
       if(distance(f->p[side],start)<.81f&&distance(f->p[1-side],q)<.15f)lift=true;
      if(lift){w.place(q,0,i);continue;}
      int steps=max(1,int(ceil(dist(start,q)/.1f)));
      for(int k=1;k<=steps;k++){
       auto desired=mix(start,q,float(k)/steps);
       if(!w.move(city,horiz(desired-w.p))||abs(w.p.y-desired.y)>1.1f){
        reached=false;std::cout<<" disconnected step ("<<desired.x<<","<<desired.y<<","<<desired.z<<") at "<<w.p.y;
        if(filter){
         std::cerr<<"current "<<w.p.x<<" "<<w.p.y<<" "<<w.p.z<<" mode "<<w.mode<<" to "<<q.x<<" "<<q.y<<" "<<q.z<<"\n";
         for(auto c:m.columns)if(distance(c,desired)<3)std::cerr<<"column gap "<<dist(c,desired)<<"\n";
         for(auto g:m.ramps)if(distance(foot(desired,g->p[0],g->p[1]),desired)<3.8)std::cerr<<"ramp "<<g->sub+0<<" from "<<g->p[0].x<<" "<<g->p[0].y<<" "<<g->p[0].z<<" to "<<g->p[1].x<<" "<<g->p[1].y<<" "<<g->p[1].z<<"\n";
        }
        break;
       }
      }
      if(!reached)break;
     }
     if(reached&&w.mode==i)return true;
     else if(reached)std::cout<<" left station";
    }else std::cout<<" no route";
     return false;
    };
    auto path=network.departure(m,w.p);
    if(!path.points.empty())routed++;
    if(verify(path))platforms++;
    for(auto ref:city.rail.departures[i]){
     auto&svc=city.rail.services[ref.line];auto&stop=svc.stops[ref.index];
     if(ref.index+1==int(svc.stops.size()))continue;
     ++legs;
     auto guide=network.toTrain(entrance.p,stop,svc.line);
     if(verify(guide)&&distance(w.p,stop.pad)<.2f)++walked;
     else std::cout<<" missed "<<svc.line<<" platform "<<stop.number;
    }
   }
   else{std::cout<<"stuck "<<dist(w.p,t.p)<<"m";stuck++;}
  }else std::cout<<"fallback "<<a.cost<<" "<<dist(a.spawn,a.target)<<"m";
  if(!ok)std::cout<<" blocked";
  std::cout<<"\n";
  if(filter)for(auto&t:doors){
   std::cout<<t.label<<" @ "<<t.p.x<<" "<<t.p.y<<" "<<t.p.z<<" out "<<t.n.x<<" "<<t.n.z<<" w "<<t.width<<" dh "<<t.ground-t.p.y<<" run "<<t.run<<"\n";
  }
 }
 std::cout<<walked<<"/"<<legs<<" named departures walked from selected entrances\n";
 std::cout<<routed<<" routes from selected entrances, "<<platforms<<" walked to a platform\n";
 std::cout<<entrances<<" doorways, "<<spawns<<" street visits, "<<street<<" entrances, "<<walkways<<" covered or elevated, "<<reconstructed<<" missing an external match, "<<entered<<" walked, "<<blocked<<" blocked, "<<stuck<<" stuck\n";
 return walked==legs&&stuck+blocked==0&&spawns>0&&entered==spawns&&platforms==spawns?0:1;
}
