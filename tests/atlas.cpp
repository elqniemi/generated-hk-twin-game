#include "exploration.hpp"
#include <iostream>

namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}
void run(bool world){
 auto app=std::make_unique<Explore>();auto&game=*app;
 game.city.quality=0;
 game.init();game.home();game.ui.start(1600,910,{},false);game.openAtlas();
 auto&map=game.ui.atlas;auto&dir=game.ui.directory;auto&profile=game.profile;
 auto locate=[&](string text){
  map.query=text;map.search(dir);require(bool(map.selected),"No result for "+text);
  return map.selected;
 };
 int stations=0,gates=0;
 map.filter=CityMap::Metro;map.search(dir);
 require(map.results.size()==db.stations.size(),"Metro tab count");
 for(int i=0;i<int(db.stations.size());i++){
  auto&s=db.stations[i];auto&arrival=entrances.arrival(i);
  require(arrival.door>=0&&arrival.grade==6,"Default arrival at "+s.code);
  for(auto q:{s.en,s.zh,s.code}){
   auto d=locate(q);require(d.type==Destination::Station&&i==d.index,"Station search for "+q+" found "+d.title);
   require(d.at==arrival.spawn,"Map and entrance coordinates disagree");
  }
  stations++;
  for(auto&e:entrances.rows(i)){
   auto d=locate(s.code+" "+e.label);
   require(d.type==Destination::Exit&&d.index==i&&d.code==e.label&&d.at==e.spawn,"Door search for "+s.code+" "+e.label);
   gates++;
  }
 }
 require(stations==98&&gates>=594,"Expected full station and exit set");
 map.filter=CityMap::Discover;
 auto cen=locate("Central");require(cen.code.empty()&&cen.index==db.ids.at("CEN"),"Central not first result");
 auto syp=locate("Sai Ying Pun Station Exit A2");
 require(syp.code=="A2"&&syp.index==db.ids.at("SYP"),"Long English query");
 require(locate("西營盤站出口A2").same(syp),"Chinese query");
 require(locate("SYP A1").code=="A1","SYP A1 missing");
 require(locate("CEN J3").code=="J3","Central J3 missing");
 auto avenue=locate("Avenue of Stars");
 require(avenue.title=="Avenue of Stars"&&avenue.at.y>3.7f&&locate("星光大道").same(avenue),
    "Avenue of Stars must resolve to the raised promenade in both languages");
 auto boardwalk=locate("East Coast Boardwalk");
 require(boardwalk.title=="East Coast Boardwalk"&&boardwalk.at.y>3.7f&&locate("東岸板道").same(boardwalk),
    "East Coast Boardwalk must resolve to a walkable level in both languages");
 map.filter=CityMap::Sights;map.query.clear();map.search(dir);
 for(auto&pin:{avenue,boardwalk})require(std::any_of(map.results.begin(),map.results.end(),
    [&](const auto&d){return d.same(pin)&&d.detail=="Promenade";}),"Missing promenade in Sights");
 map.filter=CityMap::Discover;
 // Validate projected coordinates, including high DPI scale, tilted map
 // and heading-up transform. Zooming around a pointer fixes its world point.
 for(float yaw:{-2.65f,-.5f,0.f,.541f,2.4f})for(float zoom:{.015f,.8f,2.5f,8.f}){
  chart::Projection p{{1256,-14212},{630,293},{550,320},zoom,yaw,.91f,false};
  for(auto q:{vec2(338,135),vec2(777,408),vec2(1096,550)})
   require(distance(p(p.world(q)),q)<.03f,"Projection round trip");
 }
 for(float scale:{.6f,1.f,1.4f}){
  float w=1170*scale,h=750*scale;vec2 mouse(w*.7f,h*.31f);
  map.zoom=.29f;map.focus={991,4001};
  auto world=map.projection(w,h).world(mouse);
  map.magnify(1.35f,mouse,w,h);require(distance(world,map.projection(w,h).world(mouse))<.003f,"Cursor zoom");
  map.move({19,32},w,h);require(distance(map.projection(w,h)(world),mouse+vec2(19,32))<.003f,"Map drag");
 }
 require(profile.toggle(syp.at,syp.title)&&profile.toggle(cen.at,cen.title),"Save pin");
 HarbourProfile restored;
 require(restored.decode(profile.encode())&&restored.saved.size()==2,"Bookmark state round trip");
 require(!restored.decode("HK2 1 1\n1 515 789000 bad")&&!restored.discovered&&restored.saved.size()==2,"Malformed profile rollback");
 require(map.saved(0).same(cen)&&map.saved(1).same(syp),"Bookmark identity");
 auto before=game.player.p;game.setWaypoint(cen,true);
 require(before==game.player.p&&map.nav.via&&map.trip.active(),"MTR guidance moved the player");
 require(map.trip.journey.destination==cen.index&&map.trip.sections.size()==1&&map.trip.journey.stops()==5,"Mong Kok to Central");
 require(map.trip.journey.startTime>=game.rail.clock,"Departure before approaching station");
 auto clock=game.rail.clock;auto remaining=map.nav.remaining;
 map.selected=syp;map.directions(game.rail,true,false,1200,750);
 auto&preview=map.itinerary;
 require(preview.open()&&preview.train&&map.shownRoute().goal.same(syp),"Cannot preview a second route");
 require(preview.trip.journey.destination==syp.index&&preview.trip.exit.code=="A2","Wrong preview destination");
 require(preview.steps.size()>=6&&preview.steps.front().at==before&&preview.steps.back().at==syp.at,"Missing approach or last walk");
 for(int i=0;i<int(preview.steps.size());i++){
  preview.choose(i,map.focus,map.zoom);
  require(map.focus==flat(preview.steps[i].at)&&i>=preview.first&&i<preview.first+preview.visible,"Selecting itinerary step");
 }
 preview.clear();
 require(game.rail.clock==clock&&game.player.p==before&&map.nav.remaining==remaining&&
  map.shownRoute().goal.same(cen)&&map.shownTrip().journey.destination==cen.index,"Preview changed the current journey");
 std::cout<<stations<<" stations, "<<gates<<" exits, bilingual search, zoom, saved places and trip planning passed\n";
 if(!world)return;
 require(game.warp(syp,false)&&distance(game.player.p,syp.at)<.04f,"SYP street warp");
 auto cafe=locate("Macchina");
 before=game.player.p;game.setWaypoint(cafe,true);game.openAtlas();
 require(before==game.player.p&&map.nav.via&&map.trip.active()&&map.trip.onward,"Final walk to Macchina");
 map.selected=cafe;map.directions(game.rail,false,false,1200,750);
 require(preview.open()&&preview.choice&&!preview.train&&preview.path.connected(),"Walking preview from Sai Ying Pun");
 map.directions(game.rail,true,false,1200,750);
 require(preview.train&&preview.trip.onward&&preview.trip.exit&&preview.steps.back().at==cafe.at,"Train preview to café");
 preview.clear();
 for(auto&s:map.trip.sections)require(!s.line.empty()&&s.path.size()>1&&s.stops.size()>=2,"Empty train segment");
 require(game.warp(cen,true)&&game.player.mode==cen.index&&!map.nav.active(),"Central platform travel");
 require(!profile.discovered&&!game.warp(Destination::drive(0),false),"Locked car was available");
 require(game.warp(cafe,true)&&game.profile.discovered,"Visit cafe from map");
 require(game.takeCar()&&game.drive.active,"Activate car");game.park();
 require(game.drive.parked,"Parked state");vec3 parked=game.drive.p;
 require(game.warp(cen,true)&&game.drive.parked,"Returning by train lost parked car");
 game.openAtlas();require(map.parked.type==Destination::Car,"Parked map pin absent");
 auto car=map.parked;
 require(game.warp(car,false)&&game.drive.active&&dist(parked,game.drive.p)<25.f,"Return to car in a different district");
 require(!game.rooms.active()&&!game.riding()&&!game.player.flying&&game.player.mode<0,"Mixed control modes");
 for(int i:map.geo.promenades){
  auto pin=map.feature(map.geo.names[i],i);
  require(game.warp(pin,false)&&!game.player.flying&&distance(game.player.p,pin.at)<.04f,
     "Waterfront label did not land on its deck at "+pin.title);
 }
 require(game.warp(Destination::pin({357,0,2979}),false)&&game.player.flying,"Drone over water");
 require(game.warp(syp,false)&&!game.player.flying&&game.arrival==syp.index,"Leave drone for station");
 game.openAtlas();map.query.clear();map.filter=CityMap::Drives;map.search(dir);
 require(map.results.size()==6,"Missing drive route cards");
 for(int j=0;j<6;j++){
  map.pick(j);auto d=map.selected;
  require(d.type==Destination::Drive&&d.index==j,"Wrong road trip");
  require(game.warp(d,false)&&game.drive.active&&game.drive.deck,"Trip failed to start "+d.title);
  auto t=road_tunnels::locate(game.drive.p);
  require(t.level(game.drive.p)&&t.bore->id==j&&dot(forward(game.drive.yaw),t.dir)>.995f,"Wrong carriageway at "+d.title);
  require(map.nav.connected()&&map.nav.motor&&map.nav.path.total>t.bore->length-60.f,"Short route "+d.title);
  require(map.nav.path.total<t.bore->length+30.f,"Long route "+d.title);
  game.park();require(game.drive.active,"Unexpected parking in a tunnel");
 }
 std::cout<<stations<<" stations, "<<gates<<" exits, bilingual search, zoom, transfers, fast travel, discovery parking and all six road trips passed\n";
}
}
int main(int argc,char**argv){
 try{
  bool world=argc>1&&string(argv[1])=="--world";
  GLFWwindow*win=nullptr;
  if(world){
   require(glfwInit(),"Window manager unavailable");
   glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
   glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
   win=glfwCreateWindow(480,300,"Map travel",nullptr,nullptr);
   require(win,"GL context");glfwMakeContextCurrent(win);
   glewExperimental=GL_TRUE;require(glewInit()==GLEW_OK,"GLEW");glGetError();
  }
  run(world);
  if(win){
   skyline.reset();skyline.landmarks.clear();
   require(glGetError()==GL_NO_ERROR,"OpenGL error");
   glfwDestroyWindow(win);glfwTerminate();
  }
 }
 catch(const std::exception&e){std::cerr<<"Atlas failure: "<<e.what()<<"\n";return 1;}
}
