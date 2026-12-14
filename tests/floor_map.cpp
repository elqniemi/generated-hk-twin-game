#include "exploration.hpp"
#include <iostream>

namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}
void test(){
 auto app=std::make_unique<Explore>();auto&game=*app;
 game.init();game.home();
 auto&ui=game.ui;auto&map=ui.indoorMap;auto&rail=game.rail;
 ui.start(1600,910,{},false);
 int platforms=0,termini=0,exits=0,guides=0,levels=0;
 for(size_t id=0;id<db.stations.size();id++){
  auto&name=db.stations[id].code;
  require(map.openStation(int(id),rail,game.player,-1,{},"",ui.w,ui.h),"Missing plan "+name);
  require(!map.here&&!map.floor.faces.empty()&&!map.floor.levels.empty()&&map.floor.station==int(id),"Floor geometry "+name);
  auto projection=map.projection(ui.w,ui.h);
  for(auto&f:map.floor.faces)if(map.floor.nearest(f.y)==map.level){
   auto low=projection(f.low),high=projection(f.high);
   require(low.x>FloorMap::left+35&&low.y>87&&high.x<ui.w-70&&high.y<ui.h-113,"Deck bounds "+name);
  }
  for(auto&f:map.floor.faces)for(auto i:f.tris)require(i<f.ring.size(),"Mesh index "+name);
  levels+=map.floor.levels.size();
  for(size_t j=0;j<map.points.size();j++){
   auto&q=map.points[j];
   map.choose(int(j),rail);
   require(map.level==map.floor.nearest(q.p.y),"Selected level "+name);
   require(!map.route.points.empty(),"No walk from primary entrance to "+name+" "+q.title);
   require(distance(map.route.points.back(),q.p)<.09f,"Wrong endpoint "+name+" "+q.title);
   ++guides;
   if(q.kind==FloorMap::Platform){
    auto&s=rail.services.at(q.service.line).stops.at(q.service.index);
    require(s.station==int(id)&&s.pad==q.p,"Wrong boarding pad "+name);
    if(q.service.index+1<int(rail.services.at(q.service.line).stops.size()))++platforms;else ++termini;
   }else{
    auto e=entrances.byName(int(id),q.badge);require(e&&e->at==q.p,"Missing point "+name);
    ++exits;
   }
  }
  map.list(1);for(int i:map.visibleList)require(map.points[i].kind==FloorMap::Platform,"Platform filter");
  map.list(2);for(int i:map.visibleList)require(map.points[i].kind==FloorMap::Gate,"Exit filter");
  map.list(0);map.move(1,rail);
  auto pointer=vec2(641.5f,318.1f),target=map.projection(ui.w,ui.h).world(pointer);
  map.scale(1.4f,pointer,ui.w,ui.h);
  require(distance(map.projection(ui.w,ui.h)(target),pointer)<.2f,"Pointer zoom "+name);
 }
 require(platforms==278&&termini==26&&exits==594,"Platform and exit counts");
 auto id=db.ids.at("CEN");auto&gate=entrances.arrival(id);
 game.player.place(gate.at,0,id);ui.panel=PLAY;
 require(game.openFloorPlan()&&map.here,"Local plan");
 int j3=-1;
 for(size_t j=0;j<map.points.size();j++)if(map.points[j].kind==FloorMap::Gate&&map.points[j].badge=="J3")j3=int(j);
 require(j3>=0,"Central J3 absent");
 map.choose(j3,rail);
 require(game.useFloorPlan(false)&&!game.guide.points.empty(),"J3 guide");
 require(distance(game.guide.points.back(),entrances.byName(id,"J3")->spawn)<.05f,"Guide through outer door");
 std::cout<<db.stations.size()<<" stations, "<<levels<<" elevation slices, "<<platforms<<" departures, "<<termini<<" arrivals, "
          <<exits<<" exits, "<<guides<<" routes from primary entrances; Central J3 guide reached the street\n";
}
}
int main(){
 try{test();return 0;}catch(std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
}
