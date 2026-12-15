#include "exploration.hpp"
#include "recording.hpp"
#ifdef HARBOUR_FILM_MASTER
#include "one_frame.hpp"
#endif
#include <iomanip>
#include <limits>
#include <optional>
#include <sstream>

#ifndef __EMSCRIPTEN__
// The same initial conditions used by the photographic route guide.
// Only static arguments from the build are expanded, never shell commands.
struct SceneStart {const char*id,*title,*args;};
static constexpr SceneStart sceneStarts[]={
#include "scene_list.inc"
};
#endif

struct Options {
 bool listScenes=false;
 bool cityMap=false,viaMTR=false,viaSurface=false,floorPlan=false,itinerary=false,autoScale=false;
 string locate,waypoint,driveRoute,driveLead,surfaceId;
 hillside::Timetable::Mode escalator=hillside::Timetable::Local;
 int surfaceStop=1,surfaceTo=0;float surfaceTime=0;
 Action surfaceAction=OPENSURFACE;
 std::optional<vec2> pin;
 float mapZoom=0;
 int samples=0,carView=0;bool temporal=true,driving=false;
 int width=1440,height=900,frames=0,quality=2,weather=5;
 bool slowWalk=false,manualDoors=false,benchmarkWalk=false,choosePlaces=false,chooseDirectory=false,enter=false,atmosphere=false,seated=false,street=false,map=false,menu=false,drone=false,hide=false,stats=false,help=false,mute=false,guide=false;
 Optics::PaneFocus::Mode windowFocus=Optics::PaneFocus::Street;
 string film,audio;int filmRate=30,filmStride=1;bool trace=false;
 string capture,station,line,platform,branch,layer,place,destination,room,find,exitName;
 int floor=0;bool floorSpecified=false;
 std::optional<float> ride,dwell,time,yaw,pitch,scale,wheelTime;
 float fov=66,bob=1,shutter=-1;int lens=0,softness=-1;
 std::optional<vec3> position;
 void parse(int argc,char** argv){
#ifdef __EMSCRIPTEN__
  quality=1;
#endif
  vector<string> args(argv,argv+argc);
  size_t i=1;
  auto value=[&]()->string{if(i>=args.size())throw std::runtime_error("Missing argument after "+args[i-1]);return args[i++];};
  auto number=[&](){auto f=stof(value());if(!std::isfinite(f))throw std::runtime_error("Expected a finite number");return f;};
  while(i<args.size()){
   string opt=value();
   if(opt=="--size"){width=clamp(stoi(value()),320,8192);height=clamp(stoi(value()),240,8192);}
   else if(opt=="--help"||opt=="-h")help=true;
   else if(opt=="--capture")capture=value();
#ifndef __EMSCRIPTEN__
   else if(opt=="--scenes")listScenes=true;
   else if(opt=="--scene"){
    string id=value();
    auto it=std::find_if(std::begin(sceneStarts),std::end(sceneStarts),[&](const auto&s){return id==s.id;});
    if(it==std::end(sceneStarts))throw std::runtime_error("Unknown scene "+id+" (see --scenes)");
    std::istringstream read(it->args);
    vector<string> start;
    for(string word;read>>word;)start.push_back(word);
    args.insert(args.begin()+i,start.begin(),start.end());
   }
   else if(opt=="--drive-lead")driveLead=value();
   else if(opt=="--film"){film=value();audio=value();}
   else if(opt=="--film-fps"){
    filmRate=stoi(value());if(filmRate!=24&&filmRate!=30&&filmRate!=60)throw std::runtime_error("Supported recording rates are 24, 30, 60");
   }
   else if(opt=="--film-stride")filmStride=clamp(stoi(value()),1,3600);
   else if(opt=="--film-trace")trace=true;
#endif
   else if(opt=="--benchmark"||opt=="--benchmark-walk"){
    frames=clamp(stoi(value()),1,18000);benchmarkWalk=opt=="--benchmark-walk";
   }
   else if(opt=="--escalator")escalator=hillside::Timetable::parse(value());
   else if(opt=="--window-focus"){
    auto v=value();
    if(v=="glass")windowFocus=Optics::PaneFocus::Glass;
    else if(v=="street")windowFocus=Optics::PaneFocus::Street;
    else throw std::runtime_error("Window focus must be street or glass");
   }
   else if(opt=="--shutter")shutter=clamp(number(),0.f,360.f);
   else if(opt=="--softness")softness=clamp(stoi(value()),0,100);
   else if(opt=="--quality")quality=clamp(stoi(value()),0,3);
   else if(opt=="--samples")samples=clamp(stoi(value()),1,16);
   else if(opt=="--no-taa")temporal=false;
   else if(opt=="--scale")scale=clamp(number(),.25f,2.f);
   else if(opt=="--auto-scale")autoScale=true;
   else if(opt=="--weather"){weather=clamp(stoi(value()),0,int(std::size(skies))-1);atmosphere=true;}
   else if(opt=="--place")place=value();
   else if(opt=="--room")room=upper(value());
   else if(opt=="--find")find=value();
   else if(opt=="--directory")chooseDirectory=true;
   else if(opt=="--surface")surfaceId=value();
   else if(opt=="--surface-stop")surfaceStop=stoi(value());
   else if(opt=="--surface-to")surfaceTo=stoi(value());
   else if(opt=="--surface-ride")surfaceAction=RIDESURFACE;
   else if(opt=="--surface-drive")surfaceAction=DRIVESURFACE;
   else if(opt=="--surface-visit")surfaceAction=VISITSURFACE;
   else if(opt=="--surface-time")surfaceTime=number();
   else if(opt=="--drive")driving=true;
   else if(opt=="--car-view")carView=clamp(stoi(value()),0,2);
   else if(opt=="--wheel")wheelTime=number();
   else if(opt=="--places")choosePlaces=true;
   else if(opt=="--enter")enter=true;
   else if(opt=="--floor"){enter=floorSpecified=true;floor=clamp(stoi(value()),-20,160);}
   else if(opt=="--seed")seed=u32(stoul(value()));
   else if(opt=="--station")station=upper(value());
   else if(opt=="--exit"){exitName=upper(value());street=true;}
   else if(opt=="--line")line=upper(value());
   else if(opt=="--to")destination=upper(value());
   else if(opt=="--branch")branch=upper(value());
   else if(opt=="--platform")platform=value();
   else if(opt=="--street")street=true;
   else if(opt=="--layer")layer=upper(value());
   else if(opt=="--ride")ride=number();
   else if(opt=="--dwell")dwell=number();
   else if(opt=="--time")time=number();
   else if(opt=="--yaw")yaw=number();
   else if(opt=="--pitch")pitch=number();
   else if(opt=="--fov")fov=clamp(number(),35.f,108.f);
   else if(opt=="--bob")bob=clamp(number(),0.f,1.5f);
   else if(opt=="--at"){position=vec3{number(),number(),number()};yaw=number();pitch=number();}
   else if(opt=="--ground"){float x=number(),z=number();position=vec3{x,-1e5f,z};yaw=number();pitch=number();}
   else if(opt=="--seated")seated=true;
   else if(opt=="--drive-route")driveRoute=value();
   else if(opt=="--floor-plan")floorPlan=true;
   else if(opt=="--map")map=true;
   else if(opt=="--city-map")cityMap=true;
   else if(opt=="--map-zoom")mapZoom=clamp(number(),.012f,9.5f);
   else if(opt=="--locate"){locate=value();cityMap=true;}
   else if(opt=="--directions"){locate=value();cityMap=itinerary=true;}
   else if(opt=="--pin")pin=vec2{number(),number()};
   else if(opt=="--waypoint")waypoint=value();
   else if(opt=="--via-mtr")viaMTR=true;
   else if(opt=="--via-surface")viaSurface=true;
   else if(opt=="--menu")menu=true;
   else if(opt=="--drone")drone=true;
   else if(opt=="--camcorder")lens=cameraMode::Tape;
   else if(opt=="--bodycam")lens=cameraMode::Body;
   else if(opt=="--film80")lens=cameraMode::Film;
   else if(opt=="--walk")slowWalk=true;
   else if(opt=="--manual-doors")manualDoors=true;
   else if(opt=="--no-hud")hide=true;
   else if(opt=="--stats")stats=true;
   else if(opt=="--mute")mute=true;
   else if(opt=="--guide")guide=true;
   else throw std::runtime_error("Unknown flag "+opt+"  (see --help)");
  }
 }
 bool batch()const{return frames>0||!capture.empty()||!film.empty();}
};
const char* usage=R"(Harbour   香港
  --scenes             List native guide starts
  --scene ID           Start a guide scene, e.g. harbour, nathan or uphill
  --window-focus MODE  Rainy passenger view, street or glass
  --shutter DEGREES  Override motion blur, 0 (off) to 360
  --softness PERCENT Lens softness when still or moving, 0 (off) to 100
  --directory        Browse buildings, shops and street addresses
  --find NAME        Go to a matching interior, or use --street for outside
  --floor-plan    Inspect the current building or selected station
  --surface ID        Tram / Light Rail / bus / ferry, e.g. ferry-star-1
  --surface-stop N [--surface-to N]   Select stops, numbered from 1
  --surface-visit | --surface-ride | --surface-drive    Begin at this stop
  --surface-time S    Advance a passenger ride by S seconds
  --drive-route ID    After discovery use cross-n, west-n, east-n, or -s
  --drive-lead KEYS   100 ms WASD samples before a driving capture
  --city-map [--locate NAME] [--map-zoom N]   Open the interactive city map
  --waypoint NAME [--via-mtr]    Follow a place, station, exit or street
  --directions NAME [--via-mtr | --via-surface]  Preview the itinerary on the map
  --pin X Z          Place a waypoint on the HK1980 game grid
  --drive [--car-view 0..2]    Start driving from --place macchina --enter
  --places           Open the illustrated destination browser
  --place CODE       macchina, mong-kok, braemar, lugard, harbour, mikiki, dragon,
                     office, home, peak, cecil, summit, train, court, wheel, clock,
                     lkf, times-square, temple-street, choi-hung, seven, ozone, mid-levels
  --escalator MODE    Mid-Levels service, auto (Hong Kong clock), up, down or off
  --enter [--floor N]   Enter the building in front of the current position
  --room TYPE        Start inside a room on this floor, e.g. bedroom, kitchen
  --station MOK [--line TWL --platform 2 --branch TWL] [--street]
  --station SYP --exit A2  Outside the named station entrance
  --to CODE          Guide a trip or preview it with --map
  --ride SECONDS     Travel on the selected service, from the arrival time
  --wheel SECONDS    Ride the Observation Wheel, seconds from the bottom
  --seated           Sit on the nearest bench during --ride
  --dwell SECONDS    Stand on the platform at this offset from arrival
  --ground X Z YAW PITCH   Set position at terrain level, angles in radians
  --at X Y Z YAW PITCH     Coordinates in metres relative to HK1980 835000 E,
                          820000 N, positive Z south, height in HKPD
  --layer MOK        Use the specified station floor with --at
  --seed N --time SEC --weather 0..5 --quality 0..3 --scale 0.25..2 --auto-scale
  --size WIDTH HEIGHT --fov 35..108 --bob 0..1.5 --yaw RAD --pitch RAD
  --walk --manual-doors --drone --camcorder --bodycam --film80
  --map --menu --guide --no-hud --stats --mute
  --capture FILE.png|FILE.jpg [--samples 1..16] --no-taa
  --benchmark FRAMES --benchmark-walk FRAMES
)";

struct Harbour: Explore {
#ifdef HARBOUR_FILM_MASTER
 OneFrame filmUnit;
#endif
#ifndef __EMSCRIPTEN__
 Recording record;
#endif
 GLFWwindow* win=nullptr;
 Options options;
 double last=0,startup=0,lastFPS=0,acc=0;
 int fpsFrames=0,frame=0;
 GLuint pausedScene=0;
 int suppressText=0;
 bool jump=false,click=false,drag=false,dragged=false,ignoreM=false,ignoreL=false,firstLook=true,paused=false;
 vec2 pointer{},dragStart{},clickAt{};
 vector<double> frameTimes;
 int savedX=0,savedY=0,savedW=0,savedH=0;
#ifdef __EMSCRIPTEN__
 Controls pad;
#endif
 bool key(int k)const{return glfwGetKey(win,k)==GLFW_PRESS;}
 int stationId(const string&name){
  auto it=db.ids.find(name);
  if(it==db.ids.end())throw std::runtime_error("Unknown station "+name);
  return it->second;
 }
 void prepare(){
  init();
  setQuality(options.quality);
 }
 void start(double loading){
  if(!options.batch())profile.open();
  r.temporal.enabled=options.temporal;
  r.optics.focus.mode=options.windowFocus;
  escalator.select(options.escalator,false);
  for(auto&filter:r.optics.filters){
   if(options.shutter>=0)filter.degrees=options.shutter;
   if(options.softness>=0)filter.softness=options.softness;
  }
  r.weather=options.weather;if(options.scale)r.ratio=*options.scale;
  if(options.autoScale&&!options.batch())scaling.toggle(r.quality,r.ratio);
  view=options.fov;bob=options.bob;lens=options.lens;walking=options.slowWalk;automaticDoors=!options.manualDoors;
  int w,h;glfwGetFramebufferSize(win,&w,&h);r.resize(w,h);ui.start(w,h,{},false);
  ui.hidden=options.hide;ui.debug=options.stats;
  home();
  if(!options.place.empty()){
   auto it=std::find_if(places.begin(),places.end(),[&](auto&t){return t.code==options.place;});
   if(it!=places.end())visitPlace(*it);
   else if(options.place==sevenEleven.code)visitPlace(sevenEleven);
   else if(options.place=="ozone")visitOzone(options.street);
   else if(options.place=="mid-levels")visitEscalator();
   else throw std::runtime_error("Unknown place "+options.place);
   if(options.atmosphere)r.weather=options.weather;
  }
  if(!options.station.empty()||options.ride){
   int id=stationId(options.station.empty()?"MOK":options.station);
   if(options.street){
    auto*door=options.exitName.empty()?nullptr:entrances.byName(id,options.exitName);
    if(!visitStreet(id,options.exitName,door?door->door:-1))throw std::runtime_error("No clear approach to "+options.station+" exit "+options.exitName);
   }
   else{
    bool found=false;
    for(auto ref:rail.departures.at(id)){
     auto&line=rail.services[ref.line];auto&s=line.stops[ref.index];
     if(!options.line.empty()&&options.line!=line.line)continue;
     if(!options.branch.empty()&&options.branch!=line.branch)continue;
     if(!options.platform.empty()&&options.platform!=s.number)continue;
     platform(ref,options.dwell?-*options.dwell:6.f);found=true;
     if(options.ride){
      rail.meet(ref,-*options.ride);
      auto tr=line.state(rail.clock,0);
      if(tr.line<0)throw std::runtime_error("Requested time is outside this trip");
      ride(tr);r.time=*options.ride;
     }
     break;
    }
    if(!found)throw std::runtime_error("No service matches station and platform");
   }
  }
  if(options.position){
   reset();auto p=*options.position;
   int layer=options.layer.empty()?-1:stationId(options.layer);
   if(p.y<-99999){
    p=db.floorPoint(p);
    if(layer==-1)p.y=ferry::pierFloor(p,p.y);
   }
   player.place(p,0,layer);
  }
  if(!options.find.empty()){
   ui.directory.open(rooms.data,player.p,options.find);
   if(!options.chooseDirectory&&!visitBuilding(options.street,!options.floorSpecified&&options.room.empty()))
    throw std::runtime_error("No building matched "+options.find);
   if(rooms.active()&&options.floorSpecified)floorStep(options.floor-rooms.plan.level);
   if(options.atmosphere)r.weather=options.weather;
  }
  if(options.time){r.time=*options.time;if(options.station.empty()&&!riding())rail.clock=r.time;}
  if(options.wheelTime){
   reset();auto here=WheelRide::base();player.place(here,yawOf(unit(horiz(HarbourWheel::hub-here))));
   gondola.board(player,r,rail,*options.wheelTime);
  }
  if(options.seated&&riding())sit();
  if(options.yaw)player.yaw=(riding()?rail.viewYaw:0)+*options.yaw;
  if(options.pitch)player.pitch=clamp(*options.pitch,-1.546f,1.546f);
  if(options.enter&&options.place=="macchina"){
   player.place(macchina::place({macchina::door,0,1.31f}),2.84155f);
   player.yaw=options.yaw.value_or(-2.086f);
   player.pitch=options.pitch.value_or(-.15f);
  }else if(options.enter&&options.find.empty()){
   if(!rooms.active()){
    city.update(player.p,true);
    auto*shop=options.position&&!options.floorSpecified&&options.room.empty()?streetShop():nullptr;
    if(options.place==sevenEleven.code&&!options.position&&options.station.empty()&&!options.ride){
     // The launch camera is farther back than the door sensor. Keep the
     // named destination when the player starts straight in the aisle.
     for(auto&[id,s]:city.stores.live)if(s->plan.seven&&dist(s->plan.entry(0),player.p)<5.f){
      if(options.floorSpecified||!options.room.empty())
       player.place(city.surfacePoint(s->plan.entry(-1.27f)),yawOf(-s->plan.n));
      else shop=s.get();
      break;
     }
    }
    if(shop&&visitShop(shop->plan,false)){
     player.yaw=options.yaw.value_or(player.yaw);
     player.pitch=options.pitch.value_or(player.pitch);
    }else if(!rooms.interact(city,player))throw std::runtime_error("No building is facing this position");
   }
   if(rooms.active()&&options.floor!=rooms.plan.level)floorStep(options.floor-rooms.plan.level);
  }
  if(!options.room.empty()){
   if(!rooms.active())throw std::runtime_error("--room requires a building interior");
   const indoor::Unit* pick=nullptr;
   float best=0;
   for(auto&u:rooms.plan.units){
    string name=upper(indoor::spaceName(u.kind));
    if((name!=options.room&&name!=options.room+" ROOM")||!rooms.plan.free(u.local(0,.43f)))continue;
    float size=min(u.w,5.f)*min(u.d,5.f);
    if(!pick||size>best){pick=&u;best=size;}
   }
   if(!pick)throw std::runtime_error("No accessible room of this type on this floor");
   player.place(pick->local(0,.43f),options.yaw.value_or(yawOf(-pick->n)));
   player.pitch=options.pitch.value_or(-.11f);
  }
  if(!options.surfaceId.empty()){
   int id=surface::index(options.surfaceId);
   if(id<0)throw std::runtime_error("Unknown surface service "+options.surfaceId);
   int n=int(surface::routes[id].stops.size());
   int end=options.surfaceTo?options.surfaceTo:n;
   if(options.surfaceStop<1||options.surfaceStop>=end||end>n)throw std::runtime_error("Invalid surface stop pair");
   ui.services.select(id,options.surfaceStop-1,end-1);
   if(options.surfaceAction==OPENSURFACE)ui.panel=SURFACE;
   else if(!takeSurface(options.surfaceAction))throw std::runtime_error("Cannot visit selected stop");
   if(surfaceDriver.active)surfaceDriver.view=options.carView;
   if(surfaceRide.active){
    float advance=options.surfaceTime;
    auto&ride=surfaceRide;
    if(advance<0||r.time+advance-ride.start>ride.line().stops[end-1].arrival+.75f)
     throw std::runtime_error("Requested time is outside this ride");
    r.time+=advance;rail.tick(advance);ride.follow(player,r.time,{},0,presets[r.weather].rain,r.advance);
    for(int i=0;i<options.carView;i++)ride.cycle(player);
    if(options.yaw)player.yaw=ride.heading+*options.yaw;
    if(options.pitch)player.pitch=clamp(*options.pitch,-1.546f,1.546f);
   }
   ui.until=0;
  }else if(options.surfaceAction!=OPENSURFACE||options.surfaceTime)
   throw std::runtime_error("Surface service options require --surface ID");
  discover();
  if(options.driving||!options.driveRoute.empty()){
   bool started=false;
   if(options.driveRoute.empty())started=takeCar();
   else for(int i=0;i<int(motortrip::choices.size());i++)
    if(options.driveRoute==motortrip::choices[i].code)started=warp(Destination::drive(i),false);
   if(!started)throw std::runtime_error("Discover the McLaren first with --place macchina --enter, then choose a valid drive");
   drive.view=options.carView;
  }
#ifndef __EMSCRIPTEN__
  if(!options.driveLead.empty()){
   // A roll-in uses the same 120 Hz physics and keyboard combinations as
   // the recorded portion, without spending render time on discarded frames.
   if(!options.batch()||(!drive.active&&!surfaceDriver.active)||options.driveLead.size()>600||
      options.driveLead.find_first_not_of("123456789")!=string::npos)
    throw std::runtime_error("--drive-lead needs a capture and up to 600 driving key states");
   for(char key:options.driveLead){
    Controls c=Recording::drivingInput(key);
    for(int sub=0;sub<12;sub++)tick(c,1.f/120.f);
    updateWaypoint(.1f);
   }
   ui.until=0;sound.motor.update(drive);
  }
#endif
  if(options.drone&&!player.flying){drone();ui.until=0;}
  if(!options.destination.empty()&&!options.map)routeTo(stationId(options.destination));
  camera();
  if(options.map){
   ui.showMap(Journey::source(rail,player.mode,player.p));
   if(!options.destination.empty())ui.choose(stationId(options.destination),true);
  }
  if(options.cityMap||options.pin||!options.waypoint.empty()){
   openAtlas();
   auto&map=ui.atlas;
   if(options.pin){
    auto p=*options.pin;
    if(p.x< -34900||p.x>28600||p.y< -27900||p.y>19900)throw std::runtime_error("Waypoint outside Hong Kong");
    map.selected=Destination::pin(db.floorPoint(xyz(p)));setWaypoint(map.selected,options.viaMTR);
   }else if(!options.locate.empty()||!options.waypoint.empty()){
    map.query=options.waypoint.empty()?options.locate:options.waypoint;
    map.search(ui.directory);
    if(options.itinerary&&!map.selected){ui.directory.load(rooms.data);map.search(ui.directory);}
    if(!options.waypoint.empty()){
     if(!map.selected){ui.directory.load(rooms.data);map.search(ui.directory);}
     if(map.selected)setWaypoint(map.selected,options.viaMTR);
     else ui.notify("No matching destination");
    }
   }
   if(options.cityMap){
    ui.panel=ATLAS;
    if(options.itinerary&&map.selected)map.directions(rail,options.viaMTR,drive.active,ui.w,ui.h);
    if(map.nav.active())map.frameRoute(ui.w,ui.h);
    if(options.mapZoom>0)map.zoom=options.mapZoom;
   }
  }
  if(options.viaSurface){
   if(!options.itinerary||options.viaMTR)throw std::runtime_error("--via-surface requires --directions without --via-mtr");
   if(ui.atlas.itinerary.connection){
    ui.services.propose(ui.atlas.itinerary.connection);ui.panel=SURFACE;
   }else if(options.batch())throw std::runtime_error("No direct tram, Light Rail or bus service near both ends of this trip");
   else ui.notify("No direct tram, Light Rail or bus service for this trip");
  }
  if(options.menu)ui.panel=MENU;
  if(options.choosePlaces)ui.panel=PLACES;
  if(options.chooseDirectory){
   if(options.find.empty())ui.directory.open(rooms.data,player.p);
   ui.panel=FINDER;
  }
  if(options.guide)directions();
  if(options.floorPlan){
   if(!openFloorPlan())throw std::runtime_error("No floor plan available at this location");
   ui.panel=FLOORPLAN;
  }
#ifndef __EMSCRIPTEN__
  record.rate=options.filmRate;record.skip=options.filmStride;record.logging=options.trace;
  if(!options.film.empty())record.open(options.film,options.audio,sound,options.mute);
#endif
  if(!options.batch()){
   sound.enabled=!options.mute;
   sound.paused=true;
   sound.open();
  }
  pointerMode();
  auto p=player.p;
  std::cerr<<std::fixed<<std::setprecision(3)<<"Loaded "<<db.stations.size()<<" stations, "<<rail.services.size()<<" services in "<<glfwGetTime()-loading<<" s.\n"
    <<"Player "<<p.x<<" "<<p.y<<" "<<p.z<<"  yaw "<<player.yaw<<"  pitch "<<player.pitch<<"  layer "<<player.mode<<"\n";
  startup=last=lastFPS=glfwGetTime();
 }
 void pointerMode(){
  firstLook=true;drag=dragged=click=false;
  scaling.reset();
  if(options.batch())return;
  bool look=ui.panel==PLAY;
#ifdef __EMSCRIPTEN__
  EM_ASM({Module['setPanel']($0);},int(ui.panel));
#else
  glfwSetInputMode(win,GLFW_CURSOR,look?GLFW_CURSOR_DISABLED:GLFW_CURSOR_NORMAL);
  if(look&&glfwRawMouseMotionSupported())glfwSetInputMode(win,GLFW_RAW_MOUSE_MOTION,GLFW_TRUE);
  if(!look)glfwSetCursorPos(win,savedW>0?savedW/2:r.sw*.5f,savedH>0?savedH/2:r.sh*.5f);
#endif
 }
 void panel(Panel p){
  if(ui.panel==ATLAS&&p!=ATLAS)r.releaseAtlasLayer();
  if(ui.panel==FLOORPLAN&&p!=FLOORPLAN)ui.indoorMap={};
  if(p==SURFACE){
   ui.services.endSearch();ui.services.connection={};
   if(surfaceDriver.active)ui.services.select(surfaceDriver.route,surfaceDriver.next);
   else if(surfaceRide.active)ui.services.select(surfaceRide.route,surfaceRide.state.next,surfaceRide.destination);
   else if(auto call=surfaceStop();call.valid()){
    bool preferred=call.route==waitingFor.route&&call.stop==waitingFor.stop;
    ui.services.select(call.route,call.stop,preferred?waitingTo:-1);
   }
  }else if(p==ATLAS){
   openAtlas();if(ui.panel==MAP){
    auto&map=ui.atlas;
    auto*exit=entrances.byName(ui.selected,ui.exitChoice);
    map.selected=Destination::station(ui.selected,exit);map.focus=flat(map.selected.at);map.zoom=exit?2.45f:.84f;
   }
  }else if(p==MAP){
   int id=Journey::source(rail,player.mode,player.p);
   ui.showMap(id);
   if(ui.panel==ATLAS&&ui.atlas.selected.rail()){
    ui.choose(ui.atlas.selected.index,true);ui.exitChoice=ui.atlas.selected.code;
   }else if(ui.journey.active())ui.choose(ui.journey.destination,true);
   else for(size_t i=0;i<rail.departures[id].size();i++)if(rail.departures[id][i].line==chosen.line)ui.departure=i;
  }else if(p==FINDER){ui.directory.open(rooms.data,player.p);
  }else if(p==MENU){ui.editSeed=false;ui.seedInput=to_string(seed);}
  ui.panel=p;pointerMode();acc=0;jump=false;last=glfwGetTime();
 }
 void field(float delta){
  view=clamp(view+delta,35.f,108.f);
  if(ui.panel==PLAY)ui.notify("Vertical FOV    "+integer(int(view))+"°",1.3f);
 }
 void act(Action a){
  switch(a){
   case NONE:break;
   case RESUME:
    if(ui.panel==SURFACE&&ui.services.connection){
     ui.services.connection={};ui.panel=ATLAS;pointerMode();acc=0;
    }else panel(PLAY);
    break;
   case OPENMAP:panel(MAP);break;
   case OPENATLAS:panel(ATLAS);break;
   case OPENSURFACE:panel(SURFACE);break;
   case ROUTESURFACE:
    if(ui.atlas.itinerary.connection){panel(SURFACE);ui.services.propose(ui.atlas.itinerary.connection);}
    break;
   case WALKSURFACE:case VISITSURFACE:case RIDESURFACE:case DRIVESURFACE:
    if(takeSurface(a))panel(PLAY);
    break;
   case OPENPLAN:if(openFloorPlan())panel(FLOORPLAN);break;
   case CLOSEPLAN:{
    auto previous=ui.indoorMap.previous;
    if(previous==ATLAS||previous==MAP){
     ui.indoorMap={};ui.panel=previous;pointerMode();acc=0;
    }else panel(PLAY);
    break;
   }
   case GUIDEPLAN:case JUMPPLAN:
    if(useFloorPlan(a==JUMPPLAN))panel(PLAY);
    break;
   case MAPFIND:
    ui.directory.open(rooms.data,player.p,ui.atlas.query);
    r.releaseAtlasLayer();
    ui.panel=FINDER;pointerMode();acc=0;break;
   case MAPENTRY:case MAPWARP:{
    auto point=ui.atlas.selected;
    if(!point)break;
    if(warp(point,a==MAPENTRY))panel(PLAY);
    else ui.notify("No clear arrival");break;
   }
   case DIRPIN:
    if(ui.directory.current()){
     auto point=CityMap::address(ui.directory,ui.directory.results[ui.directory.selection]);
     setWaypoint(point);panel(PLAY);
    }break;
   case SETNAV:case SETTRANSIT:
    if(ui.atlas.selected){setWaypoint(ui.atlas.selected,a==SETTRANSIT);panel(PLAY);}break;
   case CLEARNAV:expectSurface();ui.atlas.nav.clear();guide={};endJourney(false);ui.notify("Waypoint removed");break;
   case CALLCAR:
    if(drive.active)park();else takeCar();
    panel(PLAY);break;
   case OPENPLACES:panel(PLACES);break;
   case OPENFINDER:panel(FINDER);break;
   case FINDSTREET:case FINDENTRY:
    if(visitBuilding(a==FINDSTREET))panel(PLAY);
    break;
   case VISIT:ui.atlas.nav.clear();visitPlace(ui.spot);ui.notify(places.at(ui.spot).name);panel(PLAY);break;
   case PLANTRIP:ui.atlas.nav.clear();if(routeTo(ui.selected))panel(PLAY);break;
   case TRAVEL:platform(rail.departures.at(ui.selected).at(ui.departure));panel(PLAY);break;
   case STREET:{
    auto*door=ui.exitChoice.empty()?nullptr:entrances.byName(ui.selected,ui.exitChoice);
    if(visitStreet(ui.selected,ui.exitChoice,door?door->door:-1))panel(PLAY);
    else ui.notify("No clear arrival at this exit");
    break;
   }
   case RESET:ui.atlas.nav.clear();home();panel(PLAY);break;
   case WEATHER:r.weather=ui.option;break;
   case AUTOSCALE:scaling.toggle(r.quality,r.ratio);r.temporal.reset();break;
   case CYCLESCALE:scaling.cycle(r.ratio);r.temporal.reset();break;
   case QUALITY:
    setQuality(ui.option);city.reset();
#ifdef __EMSCRIPTEN__
    EM_ASM({Module['setQuality']($0);},ui.option);
#endif
    break;
   case APPLY:
    if(ui.seedInput.empty())ui.seedInput=to_string(seed);
    leaveShop();
    seed=u32(std::min(std::strtoull(ui.seedInput.c_str(),nullptr,10),4294967295ULL));
    ui.seedInput=to_string(seed);ui.editSeed=false;city.reset();reload=true;panel(PLAY);
    ui.notify("Generated seed "+ui.seedInput);break;
   case LENS:
    if(player.flying)drone();
    lens=ui.option;break;
   case SOFTNESS:r.optics.filters[lens].nextSoftness();break;
   case CAMSHUTTER:r.optics.filters[lens].nextAngle();break;
   case SHOPDOORS:automaticDoors=!automaticDoors;break;
   case HILLSIDE:{
    bool aboard=player.mode==-3&&hillside::underfoot(player.p);
    escalator.select(hillside::Timetable::Mode((int(escalator.mode)+1)%4),aboard);
    if(aboard)ui.notify("Mid-Levels    /    Switch at next landing");
    break;
   }
   case BOB:bob=bob>=1.5f?0:min(1.5f,bob+.25f);break;
   case DRONE:drone();if(player.flying)lens=0;panel(PLAY);break;
   case FIELD:field(ui.option);break;
   case EXIT:glfwSetWindowShouldClose(win,1);break;
   default:break;
  }
 }
 void search(){
  ui.scroll=0;auto v=ui.matches();
  if(v.empty())return;
  int id=v.front();
  for(auto j:v)if(db.stations[j].code==upper(ui.query)||upper(db.stations[j].en)==upper(ui.query)||db.stations[j].zh==ui.query)id=j;
  ui.choose(id,true);
 }
 bool searching()const{
  return ui.panel==ATLAS||ui.panel==MAP||ui.panel==FINDER||(ui.panel==SURFACE&&ui.services.finding);
 }
 void searchChanged(){
  if(ui.panel==ATLAS){ui.atlas.editing=true;ui.atlas.search(ui.directory);}
  else if(ui.panel==FINDER)ui.directory.search();
  else if(ui.panel==SURFACE)ui.services.search();
  else if(ui.panel==MAP)search();
 }
 void type(u32 c,bool refresh=true){
  if(searching()&&c>=32&&c<0x110000){
   if(suppressText&&int(c>='a'&&c<='z'?c-32:c)==suppressText){suppressText=0;return;}
   suppressText=0;
   if(ignoreL&&(c=='L'||c=='l')){ignoreL=false;return;}
   ignoreL=false;
   if(ignoreM&&(c=='M'||c=='m')){ignoreM=false;return;}
   auto&dest=ui.panel==ATLAS?ui.atlas.query:ui.panel==FINDER?ui.directory.query:ui.panel==SURFACE?ui.services.query:ui.query;
   if(dest.size()>=96||c==127||(c>=0xd800&&c<=0xdfff))return;
   if(c<128)dest+=char(c);
   else if(c<2048){dest+=char(192|(c>>6));dest+=char(128|(c&63));}
   else if(c<65536){dest+=char(224|(c>>12));dest+=char(128|((c>>6)&63));dest+=char(128|(c&63));}
   else{dest+=char(240|(c>>18));dest+=char(128|((c>>12)&63));dest+=char(128|((c>>6)&63));dest+=char(128|(c&63));}
   if(refresh)searchChanged();
  }
  if(ui.panel==MENU&&ui.editSeed&&c>='0'&&c<='9'&&ui.seedInput.size()<10)ui.seedInput+=char(c);
 }
 void fullscreen(){
#ifndef __EMSCRIPTEN__
  if(glfwGetWindowMonitor(win))glfwSetWindowMonitor(win,nullptr,savedX,savedY,savedW,savedH,0);
  else{
   glfwGetWindowPos(win,&savedX,&savedY);glfwGetWindowSize(win,&savedW,&savedH);
   auto m=glfwGetPrimaryMonitor();auto v=glfwGetVideoMode(m);
   glfwSetWindowMonitor(win,m,0,0,v->width,v->height,v->refreshRate);
  }
#endif
 }
 void press(int code,int action,int mods){
  if(action==GLFW_RELEASE){if(suppressText==code)suppressText=0;if(code==GLFW_KEY_L)ignoreL=false;if(code==GLFW_KEY_M)ignoreM=false;return;}
  bool repeat=action==GLFW_REPEAT;
  const bool shortcut=mods&(GLFW_MOD_CONTROL|GLFW_MOD_SUPER);
  if(shortcut&&searching()&&!repeat){
   if(code==GLFW_KEY_A||code==GLFW_KEY_F){
    if(ui.panel==ATLAS){ui.atlas.query.clear();ui.atlas.selected={};ui.atlas.filter=CityMap::Discover;}
    if(ui.panel==MAP){ui.query.clear();ui.filter.clear();}
    if(ui.panel==FINDER)ui.directory.query.clear();
    if(ui.panel==SURFACE)ui.services.query.clear();
    searchChanged();return;
   }
#ifndef __EMSCRIPTEN__
   if(code==GLFW_KEY_V){
    if(auto text=glfwGetClipboardString(win)){
     for(u32 c:utf8(string(text).substr(0,384)))type(c,false);
     searchChanged();
    }
    return;
   }
#endif
  }
#ifndef __EMSCRIPTEN__
  if(code==GLFW_KEY_F12&&!repeat){record.shooting=true;return;}
#endif
  if(code==GLFW_KEY_F11&&!repeat){fullscreen();return;}
  if(ui.panel==SURFACE){
   auto&plan=ui.services;
   if(plan.finding){
    if(code==GLFW_KEY_ESCAPE)plan.endSearch();
    else if(code==GLFW_KEY_ENTER&&!repeat){
     if(plan.query.empty())plan.endSearch();else plan.chooseHit(plan.cursor);
    }else if(code==GLFW_KEY_UP||code==GLFW_KEY_DOWN)plan.moveHit(code==GLFW_KEY_UP?-1:1);
    else if(code==GLFW_KEY_PAGE_UP||code==GLFW_KEY_PAGE_DOWN)plan.moveHit(code==GLFW_KEY_PAGE_UP?-plan.serviceRows:plan.serviceRows);
    else if(code==GLFW_KEY_TAB&&!repeat)plan.toggleEnd(!plan.choosingTo);
    else if((code==GLFW_KEY_BACKSPACE||code==GLFW_KEY_DELETE)&&!plan.query.empty()){
     auto&text=plan.query;
     size_t i=text.size()-1;while(i>0&&(text[i]&192)==128)--i;
     text.erase(code==GLFW_KEY_DELETE?0:i);plan.search();
    }
    return;
   }
   if(code==GLFW_KEY_F&&!repeat){plan.finding=true;suppressText=code;return;}
   if(code==GLFW_KEY_ESCAPE||code==GLFW_KEY_Y)act(RESUME);
   else if(code==GLFW_KEY_UP||code==GLFW_KEY_DOWN)plan.move(code==GLFW_KEY_UP?-1:1);
   else if(code==GLFW_KEY_LEFT||code==GLFW_KEY_RIGHT)plan.change(code==GLFW_KEY_LEFT?-1:1);
   else if(code==GLFW_KEY_PAGE_UP||code==GLFW_KEY_PAGE_DOWN)plan.move(code==GLFW_KEY_PAGE_UP?-plan.visible:plan.visible);
   else if(code>=GLFW_KEY_1&&code<=GLFW_KEY_5)plan.switchMode(code-GLFW_KEY_1);
   else if(code==GLFW_KEY_TAB&&!repeat)plan.toggleEnd(!plan.choosingTo);
   else if(code==GLFW_KEY_R&&!repeat)plan.reverse();
   else if(code==GLFW_KEY_HOME)plan.nearMe(player.p,r.time);
   else if(code==GLFW_KEY_ENTER&&!repeat)act(mods&GLFW_MOD_SHIFT?DRIVESURFACE:RIDESURFACE);
   else if(code==GLFW_KEY_E&&!repeat)act(VISITSURFACE);
   else if(code==GLFW_KEY_G&&!repeat)act(WALKSURFACE);
   return;
  }
  if(ui.panel==FLOORPLAN){
   auto&map=ui.indoorMap;
   if(code==GLFW_KEY_ESCAPE||code==GLFW_KEY_I)act(CLOSEPLAN);
   else if(code==GLFW_KEY_TAB||code==GLFW_KEY_M){suppressText=code;act(OPENATLAS);}
   else if(code==GLFW_KEY_ENTER&&!repeat)act((mods&GLFW_MOD_SHIFT)&&!map.building()?JUMPPLAN:GUIDEPLAN);
   else if(code==GLFW_KEY_UP||code==GLFW_KEY_DOWN)map.move(code==GLFW_KEY_UP?-1:1,rail);
   else if(code==GLFW_KEY_PAGE_UP||code==GLFW_KEY_PAGE_DOWN)map.nextLevel(code==GLFW_KEY_PAGE_UP?-1:1);
   else if(code==GLFW_KEY_HOME)map.fit(ui.w,ui.h);
   else if(code==GLFW_KEY_EQUAL||code==GLFW_KEY_MINUS)map.scale(code==GLFW_KEY_EQUAL?1.5f:-1.5f,map.center(ui.w,ui.h),ui.w,ui.h);
   return;
  }
  if(ui.panel==ATLAS){
   auto&map=ui.atlas;
   if(map.itinerary.open()){
    auto&plan=map.itinerary;
    if(code==GLFW_KEY_Y&&!repeat){suppressText=code;act(plan.connection?ROUTESURFACE:OPENSURFACE);return;}
    if(code==GLFW_KEY_ESCAPE){plan.clear();return;}
    if(code==GLFW_KEY_ENTER&&!repeat){act(plan.train?SETTRANSIT:SETNAV);return;}
    if(code==GLFW_KEY_HOME){plan.selected=-1;map.frameRoute(ui.w,ui.h);return;}
    if(code==GLFW_KEY_UP||code==GLFW_KEY_DOWN||code==GLFW_KEY_PAGE_UP||code==GLFW_KEY_PAGE_DOWN){
     int step=(code==GLFW_KEY_UP||code==GLFW_KEY_DOWN)?1:plan.visible;
     plan.choose(plan.selected+(code==GLFW_KEY_UP||code==GLFW_KEY_PAGE_UP?-step:step),map.focus,map.zoom);
     return;
    }
    if((code==GLFW_KEY_LEFT||code==GLFW_KEY_RIGHT)&&plan.choice){
     map.directions(rail,code==GLFW_KEY_RIGHT,drive.active,ui.w,ui.h);return;
    }
   }
   if(code==GLFW_KEY_ESCAPE||code==GLFW_KEY_TAB){panel(PLAY);return;}
   if(code==GLFW_KEY_ENTER&&!repeat){
    if(!map.selected&&!map.query.empty())act(MAPFIND);
    else if(shortcut)act(SETNAV);
    else act((mods&GLFW_MOD_SHIFT)||!map.selected.rail()||map.selected.type==Destination::Exit?MAPWARP:MAPENTRY);
    return;
   }
   if(code==GLFW_KEY_BACKSPACE||code==GLFW_KEY_DELETE){
    auto&q=map.query;
    if(code==GLFW_KEY_DELETE)q.clear();
    else if(!q.empty()){size_t i=q.size()-1;while(i>0&&(q[i]&192)==128)i--;q.erase(i);}
    map.editing=true;map.search(ui.directory);if(q.empty())map.selected={};return;
   }
   if((mods&GLFW_MOD_CONTROL)&&(code==GLFW_KEY_K||code==GLFW_KEY_F||code==GLFW_KEY_A)){
    map.query.clear();map.filter=CityMap::Discover;map.search(ui.directory);map.editing=true;return;
   }
   if(code==GLFW_KEY_HOME){map.focus=flat(player.p);map.zoom=.92f;return;}
   if(code==GLFW_KEY_UP||code==GLFW_KEY_DOWN||code==GLFW_KEY_PAGE_UP||code==GLFW_KEY_PAGE_DOWN){
    int step=(code==GLFW_KEY_UP||code==GLFW_KEY_DOWN)?1:map.visible;
    map.pick(map.index+(code==GLFW_KEY_UP||code==GLFW_KEY_PAGE_UP?-step:step));return;
   }
   if(code==GLFW_KEY_KP_ADD||code==GLFW_KEY_KP_SUBTRACT)
    map.magnify(code==GLFW_KEY_KP_ADD?1.5f:-1.5f,map.centre(ui.w,ui.h),ui.w,ui.h);
   return;
  }
  if(ui.panel==FINDER){
   auto&d=ui.directory;
   if(code==GLFW_KEY_ESCAPE)panel(PLAY);
   else if(code==GLFW_KEY_ENTER&&!repeat&&d.current())act((mods&GLFW_MOD_SHIFT)?FINDSTREET:FINDENTRY);
   else if(code==GLFW_KEY_BACKSPACE)d.erase();
   else if(code==GLFW_KEY_UP||code==GLFW_KEY_DOWN)d.move(code==GLFW_KEY_UP?-1:1);
   else if(code==GLFW_KEY_PAGE_UP||code==GLFW_KEY_PAGE_DOWN)d.move(code==GLFW_KEY_PAGE_UP?-d.page:d.page);
   else if(code==GLFW_KEY_HOME)d.move(-int(d.results.size()));
   else if(code==GLFW_KEY_END)d.move(int(d.results.size()));
   else if(code==GLFW_KEY_DELETE){d.query.clear();d.search();}
   return;
  }
  if(ui.panel==PLACES){
   if(code==GLFW_KEY_L){ignoreL=true;panel(FINDER);return;}
   if(code==GLFW_KEY_ESCAPE||code==GLFW_KEY_P){panel(PLAY);return;}
   if(code==GLFW_KEY_M){ignoreM=true;panel(MAP);return;}
   if(code==GLFW_KEY_ENTER&&!repeat){act(VISIT);return;}
   int delta=code==GLFW_KEY_LEFT?-1:code==GLFW_KEY_RIGHT?1:code==GLFW_KEY_DOWN?5:code==GLFW_KEY_UP?-5:0;
   ui.spot=(ui.spot+int(places.size())+delta)%int(places.size());return;
  }
  if(ui.panel==MAP){
   if(code==GLFW_KEY_ESCAPE){if(ui.exitMenu)ui.exitMenu=false;else panel(PLAY);return;}
   if(code==GLFW_KEY_ENTER&&!repeat&&!ui.matches().empty()){act((mods&GLFW_MOD_CONTROL)?PLANTRIP:((mods&GLFW_MOD_SHIFT)||!ui.exitChoice.empty())?STREET:TRAVEL);return;}
   if(code==GLFW_KEY_PAGE_UP||code==GLFW_KEY_PAGE_DOWN||code==GLFW_KEY_HOME||code==GLFW_KEY_END){
    auto v=ui.matches();if(v.empty())return;
    int step=max(1,int((ui.h-270)/44));
    int i=std::find(v.begin(),v.end(),ui.selected)-v.begin();
    int n=code==GLFW_KEY_HOME?0:code==GLFW_KEY_END?int(v.size())-1:i+(code==GLFW_KEY_PAGE_UP?-step:step);
    n=clamp(n,0,int(v.size())-1);ui.choose(v[n],true);ui.scroll=max(0,n-2);return;
   }
   if(code==GLFW_KEY_BACKSPACE&&!ui.query.empty()){
    size_t i=ui.query.size()-1;while(i>0&&(ui.query[i]&192)==128)i--;
    ui.query.erase(i);search();return;
   }
   if(code==GLFW_KEY_DOWN||code==GLFW_KEY_UP){
    auto list=ui.matches();if(list.empty())return;
    int index=std::find(list.begin(),list.end(),ui.selected)-list.begin();
    index=clamp(index+(code==GLFW_KEY_UP?-1:1),0,int(list.size())-1);
    ui.choose(list[index],true);ui.scroll=max(0,index-3);
   }
   if(code==GLFW_KEY_RIGHT||code==GLFW_KEY_LEFT||code==GLFW_KEY_TAB){
    int n=rail.departures[ui.selected].size();
    ui.departure=(ui.departure+n+(code==GLFW_KEY_LEFT?-1:1))%n;
   }
   return;
  }
  if(ui.panel==MENU){
   if(code==GLFW_KEY_Y&&!ui.editSeed){panel(SURFACE);return;}
   if(code==GLFW_KEY_ESCAPE)panel(PLAY);
   if(code==GLFW_KEY_ENTER&&!repeat)act(ui.editSeed?APPLY:RESUME);
   if(code==GLFW_KEY_BACKSPACE&&ui.editSeed&&!ui.seedInput.empty())ui.seedInput.pop_back();
   return;
  }
  if(code==GLFW_KEY_LEFT_BRACKET)field(-2);
  if(code==GLFW_KEY_RIGHT_BRACKET)field(2);
  if(repeat)return;
  if(surfaceActive()){
   if(code==GLFW_KEY_2&&surfaceRide.active&&!surfaceRide.ship()&&surfaceRide.view!=2){
    if(r.quality<2)ui.notify("Rain focus   /   Choose High or Ultra");
    else if(r.climate().rain<.03f)ui.notify("Rain focus   /   Choose rainy weather with V");
    else ui.notify(r.optics.focus.toggle(r.visualTime())?"Focus   /   Rain on glass":"Focus   /   Street");
    return;
   }
   if(code==GLFW_KEY_C){
    if(surfaceDriver.active)surfaceDriver.cycleView();else surfaceRide.cycle(player);
    r.temporal.reset();return;
   }
   if(code==GLFW_KEY_U){leaveSurface();return;}
   if(code==GLFW_KEY_R){
    if(surfaceDriver.active){surfaceDriver.recover(player);r.temporal.reset();reload=true;}
    else panel(SURFACE);
    return;
   }
   if(code==GLFW_KEY_X&&surfaceRide.ship()){sit();return;}
   if(code==GLFW_KEY_X||code==GLFW_KEY_I||code==GLFW_KEY_PAGE_UP||code==GLFW_KEY_PAGE_DOWN)return;
  }
  if(drive.active){
   if(code==GLFW_KEY_C){drive.cycleView();r.temporal.reset();return;}
   if(code==GLFW_KEY_R){takeCar(true);return;}
   if(code==GLFW_KEY_T||code==GLFW_KEY_X||code==GLFW_KEY_PAGE_UP||code==GLFW_KEY_PAGE_DOWN)return;
  }
  switch(code){
   case GLFW_KEY_I:act(OPENPLAN);break;
   case GLFW_KEY_U:if(drive.active)park();else takeCar();break;
   case GLFW_KEY_SPACE:jump=true;break;
   case GLFW_KEY_ESCAPE:panel(MENU);break;
   case GLFW_KEY_M:suppressText=code;panel(ATLAS);break;
   case GLFW_KEY_TAB:panel(ATLAS);break;
   case GLFW_KEY_K:suppressText=code;panel(MAP);break;
   case GLFW_KEY_Y:panel(SURFACE);break;
   case GLFW_KEY_O:ui.atlas.northUp=!ui.atlas.northUp;ui.notify(ui.atlas.northUp?"Minimap   /   North up":"Minimap   /   Heading up");break;
   case GLFW_KEY_Z:ui.compass.range=(ui.compass.range+1)%3;ui.notify(ui.compass.range==1?"Minimap   /   Street":ui.compass.range?"Minimap   /   Close":"Minimap   /   District");break;
   case GLFW_KEY_P:panel(PLACES);break;
   case GLFW_KEY_L:ignoreL=true;panel(FINDER);break;
   case GLFW_KEY_F3:ui.debug=!ui.debug;break;
   case GLFW_KEY_F:drone();if(player.flying)lens=0;break;
   case GLFW_KEY_H:ui.hidden=!ui.hidden;break;
   case GLFW_KEY_E:interact();break;
   case GLFW_KEY_PAGE_UP:floorStep(1);break;
   case GLFW_KEY_PAGE_DOWN:floorStep(-1);break;
   case GLFW_KEY_X:sit();break;
   case GLFW_KEY_T:wait();break;
   case GLFW_KEY_G:directions();break;
   case GLFW_KEY_J:
    if(ui.atlas.nav.active())act(CLEARNAV);
    else if(ui.journey.active())endJourney();
    else if(!guide.points.empty()){guide={};chosen={};ui.notify("Walking guide ended");}
    break;
   case GLFW_KEY_B:
    lens=(lens+1)%cameraMode::Count;
    ui.notify(player.flying&&!lens?"Drone":cameraMode::name[lens]);break;
   case GLFW_KEY_1:walking=!walking;ui.notify(walking?"Walking pace":"Jogging pace");break;
   case GLFW_KEY_R:
    if(!player.flying&&ozone::inside(player.p))visitOzone(true,true);
    else if(rooms.active())leaveBuilding();
    else if(!leaveShop())visitStreet(player.mode>=0?player.mode:db.nearest(player.p));
    break;
   case GLFW_KEY_V:r.weather=(r.weather+1)%std::size(skies);ui.notify(skies[r.weather]);break;
   case GLFW_KEY_N:sound.toggle();ui.notify(sound.enabled?"Sound on":"Sound off");break;
   default:break;
  }
 }
 void look(vec2 delta){
  float gain=.00225f*view/66.f;
  if(surfaceDriver.active){surfaceDriver.look(delta.x*gain,-delta.y*gain);return;}
  if(drive.active){drive.look(delta.x*gain,-delta.y*gain);return;}
  player.yaw+=delta.x*gain;player.pitch=clamp(player.pitch-delta.y*gain,-1.546f,1.546f);
 }
 void cursor(double x,double y){
  vec2 pos(x,y),delta=pos-pointer;pointer=pos;
  if(firstLook){firstLook=false;return;}
  if(ui.panel==PLAY)look(delta);
  if(drag&&ui.panel==FLOORPLAN){
   if(distance(dragStart,pointer)>4)dragged=true;
   if(dragged){int w,h;glfwGetWindowSize(win,&w,&h);ui.indoorMap.pan(delta*(ui.w/max(w,1)));}
  }
  if(drag&&ui.panel==ATLAS){
   if(distance(dragStart,pointer)>4)dragged=true;
   if(dragged){int w,h;glfwGetWindowSize(win,&w,&h);ui.atlas.move(delta*(ui.w/max(w,1)),ui.w,ui.h);ui.atlas.settling=ui.now+.112f;}
  }
  if(drag&&ui.panel==MAP){
   if(distance(dragStart,pointer)>4)dragged=true;
   if(dragged){int w,h;glfwGetWindowSize(win,&w,&h);ui.pan-=delta*ui.w/(max(w,1)*ui.zoom);}
  }
 }
 void button(int action){
  if(ui.panel==PLAY)return;
  if(action==GLFW_PRESS){
   int w,h;glfwGetWindowSize(win,&w,&h);
   dragStart=pointer;dragged=false;
   if(ui.panel==FLOORPLAN){
    float px=pointer.x*ui.w/max(1,w),py=pointer.y*ui.h/max(1,h);
    drag=px>FloorMap::left+16&&px<ui.w-70&&py>84&&py<ui.h-111;return;
   }
   if(ui.panel==ATLAS){
    float px=pointer.x*ui.w/max(1,w),py=pointer.y*ui.h/max(1,h);
    drag=px>CityMap::left+12&&px<ui.w-70&&py>70&&py<ui.h-(ui.atlas.selected.rail()?168.f:ui.atlas.selected?125.f:35.f);return;
   }
   drag=ui.panel==MAP&&pointer.x*ui.w/max(1,w)>322&&pointer.y*ui.h/max(1,h)<ui.h-96;
  }else{if(!dragged){click=true;clickAt=pointer;}drag=dragged=false;}
 }
 void wheel(float amount){
  if(ui.panel==PLAY)field(-amount*2);
  if(ui.panel==MAP)ui.wheel(amount);
  if(ui.panel==SURFACE&&amount)ui.services.scroll(amount,ui.mouse.x<surface::Planner::left);
  if(ui.panel==FLOORPLAN&&amount){
   int w,h;glfwGetWindowSize(win,&w,&h);
   ui.indoorMap.wheel(amount,pointer*vec2(ui.w/max(1,w),ui.h/max(1,h)),ui.w,ui.h);
  }
  if(ui.panel==ATLAS&&amount){
   int w,h;glfwGetWindowSize(win,&w,&h);
   ui.atlas.wheel(amount,pointer*vec2(ui.w/max(1,w),ui.h/max(1,h)),ui.w,ui.h);
   ui.atlas.settling=ui.now+.112f;
  }
  if(ui.panel==FINDER&&amount)ui.directory.move(amount>0?-1:1);
 }
 Controls input(){
  Controls c;
  c.fwd=key(GLFW_KEY_W)-key(GLFW_KEY_S);c.strafe=key(GLFW_KEY_D)-key(GLFW_KEY_A);
  c.sprint=key(GLFW_KEY_LEFT_SHIFT)||key(GLFW_KEY_RIGHT_SHIFT);
  c.super=key(GLFW_KEY_Q)||(c.sprint&&key(GLFW_KEY_LEFT_ALT));
  c.duck=key(GLFW_KEY_C)||key(GLFW_KEY_LEFT_CONTROL);
  c.vertical=key(GLFW_KEY_SPACE)-c.duck;c.jump=jump;
#ifdef __EMSCRIPTEN__
  c.fwd=clamp(c.fwd+pad.fwd,-1.f,1.f);c.strafe=clamp(c.strafe+pad.strafe,-1.f,1.f);
  c.vertical=clamp(c.vertical+pad.vertical,-1.f,1.f);
  c.sprint|=pad.sprint;c.super|=pad.super;c.duck|=pad.duck;
#endif
  return c;
 }
 void render(){
  double now=glfwGetTime();float delta=clamp(float(now-last),0.f,.18f);last=now;
#ifdef __EMSCRIPTEN__
  // Both the animation frame after start() and the browser's first
  // compilation of this function belong to loading. A pair of adjacent
  // clock reads can still be several physics steps apart at this point.
  if(!frame)delta=0;
#endif
  fpsFrames++;
  if(now-lastFPS>.55){ui.fps=fpsFrames/(now-lastFPS);fpsFrames=0;lastFPS=now;}
  int w,h,ww,hh;glfwGetFramebufferSize(win,&w,&h);glfwGetWindowSize(win,&ww,&hh);
  if(w<=0||h<=0||ww<=0||hh<=0)return;
  ui.now=options.batch()?frame/double(options.filmRate):now-startup;ui.start(w,h,(click?clickAt:pointer)*vec2(float(w)/ww,float(h)/hh),click);click=false;
#ifndef __EMSCRIPTEN__
  // A scripted map toggle can change which layer needs drawing this frame.
  Controls scripted;
  if(record.active())scripted=record.apply(*this);
#endif
  // Keep the last world texture behind the pause controls. Applying
  // Ultra or resizing a Retina window must not redraw an entire city
  // for every pointer movement. The next live frame resizes the scene.
  bool frozen=ui.panel==MENU&&pausedScene&&!options.batch();
  bool world=ui.panel==PLAY||(ui.panel==MENU&&!frozen);
  if(world){
   if(!options.batch()&&ui.panel==PLAY&&scaling.update(delta,r.ratio,r.quality))r.temporal.reset();
   r.resize(w,h);
  }else{r.sw=w;r.sh=h;}
  if(ui.panel==SURFACE&&!options.batch()&&!surfaceActive()&&!drive.active&&!riding()&&!gondola.aboard()){
   // The departure board advances with the same clock as street pickups.
   r.time+=delta;rail.tick(delta);
  }
  if(ui.panel==PLAY){
   auto in=input();
#ifndef __EMSCRIPTEN__
   if(record.active())in=scripted;
#endif
   if(options.benchmarkWalk){in.fwd=1;in.sprint=true;}
   constexpr double dt=1./120;
   if(options.batch()){
    if(frame>0)for(int step=0;step<120/options.filmRate;step++){
#ifndef __EMSCRIPTEN__
     record.substep(in,frame,step);
#endif
     tick(in,float(dt));in.jump=jump=false;
    }
   }else{
    acc+=delta;
    while(acc>=dt){tick(in,float(dt));acc-=dt;in.jump=jump=false;}
   }
#ifndef __EMSCRIPTEN__
   if(record.active())record.afterStep(*this);
#endif
   trim();updateWaypoint(options.batch()?1.f/options.filmRate:delta);
   sound.motor.update(drive);
   sound.transit.update(surfaceDriver,surfaceRide);
  }
#ifndef __EMSCRIPTEN__
  // Sparse proof streams still run every physics step. The game loop owns
  // frame numbering, so advance it here when the render pass is omitted.
  if(record.active()&&frame%record.skip!=0&&frame+1<int(record.track.size())){
   camera();++frame;return;
  }
#endif
  if(world){
#ifdef HARBOUR_FILM_MASTER
   filmUnit.start(frame,options.filmRate);
#endif
   camera();
#ifdef HARBOUR_FILM_MASTER
   filmUnit.operate(r.cam,surfaceRide);
#endif
   r.profile=frame==6&&std::getenv("HARBOUR_PROFILE");
   bool still=!options.capture.empty()&&options.frames==0;
   int samples=still&&r.temporal.enabled&&r.quality>0?
     (options.samples?options.samples:r.quality==3?8:r.quality==2?4:2):1;
   r.temporal.total=samples;
   r.optics.mounted=riding()||surfaceActive()||gondola.aboard()||drive.active;
   for(int pass=0;pass<samples;pass++){
    r.temporal.still=still?pass+1:0;
    r.begin();if(rooms.active())rooms.draw(r);else{city.draw(r);drive.draw(r,city);surfaceDriver.draw(r,city);}
#ifdef HARBOUR_FILM_MASTER
    filmUnit.draw(r);
#endif
    r.finish();
   }
   pausedScene=r.optics.target?r.optics.image:r.temporal.active?r.temporal.colour[0]:r.scene;
  }else{
   glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,w,h);glDisable(GL_DEPTH_TEST);
   if(frozen){
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,pausedScene);
    r.ui.use();r.ui.set("atlasMap",1);
    ui.m.rect({ui.w*.5f,ui.h*.5f,0},X*ui.w,-Y*ui.h,{0xffffff,70,1},{0,1},{1,0});
   }
  }
  if(sound.active){
   if(ui.panel==PLAY)sound.update(*this,presets[r.weather],nature::habitat(),mobility::detail::fleet);
   sound.paused=ui.panel!=PLAY;
  }
  display();
  if(ui.soundToggle){sound.toggle();ui.soundToggle=false;}
  if(ui.action!=NONE){auto a=ui.action;ui.action=NONE;act(a);}
  if(options.batch())glFinish();
  if(frame==0&&options.batch())std::cerr<<r.triangles<<" triangles, "<<r.draws<<" draws, GL "<<glGetError()<<", first frame "<<(glfwGetTime()-now)*1000<<" ms\n";
#ifndef __EMSCRIPTEN__
  if(frame==0&&options.batch()&&std::getenv("HARBOUR_MESH_STATS"))GPU::report();
  if(record.shooting)record.photo(r,ui);
  if(record.active()){
   record.write(r,sound);
   if(size_t(frame+1)>=record.track.size())glfwSetWindowShouldClose(win,GLFW_TRUE);
  }
#endif
  if(frame>=3&&options.frames>0)frameTimes.push_back((glfwGetTime()-now)*1000);
  if(options.film.empty()&&options.batch()&&(options.frames==0||frame>=options.frames+2)){
   if(!options.capture.empty())r.capture(options.capture);
   if(frameTimes.size()){
    if(options.benchmarkWalk)std::cerr<<"Final position "<<player.p.x<<" "<<player.p.y<<" "<<player.p.z<<"\n";
    std::sort(frameTimes.begin(),frameTimes.end());
    double ms=std::accumulate(frameTimes.begin(),frameTimes.end(),0.)/frameTimes.size();
    std::cout<<r.w<<" × "<<r.h<<"  "<<frameTimes.size()<<" samples  "<<1000/ms<<" FPS  average "<<ms<<" ms  p95 "<<frameTimes[size_t(.95*frameTimes.size())]<<" ms\n";
   }
   glfwSetWindowShouldClose(win,GLFW_TRUE);
  }
  glfwSwapBuffers(win);frame++;ignoreM=false;
 }
};
#include "browser.hpp"
Harbour* app(GLFWwindow*w){
#ifdef __EMSCRIPTEN__
 // The event loop also runs between setup steps and after a GPU reset.
 return webGame;
#else
 return static_cast<Harbour*>(glfwGetWindowUserPointer(w));
#endif
}
int run(int argc,char**argv){
 auto g=std::make_unique<Harbour>();
 auto&o=g->options;o.parse(argc,argv);
 if(o.help){std::cout<<usage;return 0;}
#ifndef __EMSCRIPTEN__
 if(o.listScenes){
  for(auto&s:sceneStarts)std::cout<<s.id<<'\t'<<s.title<<'\n';
  return 0;
 }
#endif
 glfwSetErrorCallback([](int code,const char*description){std::cerr<<"GLFW "<<code<<"  "<<description<<"\n";});
 if(!glfwInit())throw std::runtime_error("Unable to start GLFW. Use a graphical session or xvfb-run for captures.");
#ifndef __EMSCRIPTEN__
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
 glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 if(o.batch())glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
#else
 glfwWindowHint(GLFW_CLIENT_API,GLFW_OPENGL_ES_API);
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,0);
 // Depth belongs to the offscreen scene. The canvas only receives the
 // final colour pass and HUD, even when temporal reconstruction is off.
 glfwWindowHint(GLFW_DEPTH_BITS,0);glfwWindowHint(GLFW_STENCIL_BITS,0);
 glfwWindowHint(GLFW_ALPHA_BITS,0);glfwWindowHint(GLFW_SAMPLES,0);
#endif
 GLFWwindow*win=g->win=glfwCreateWindow(o.width,o.height,"Harbour   香港",nullptr,nullptr);
#ifdef __EMSCRIPTEN__
 if(!win)throw std::runtime_error("Unable to create a WebGL 2 graphics context");
#else
 if(!win)throw std::runtime_error("Unable to create an OpenGL 3.3 window");
#endif
 glfwMakeContextCurrent(win);
#ifndef __EMSCRIPTEN__
 glewExperimental=GL_TRUE;
 if(glewInit()!=GLEW_OK)throw std::runtime_error("Could not initialize GLEW");
 glGetError();
 glfwSwapInterval(o.batch()?0:1);
#endif
 glfwSetWindowUserPointer(win,g.get());
 glfwSetKeyCallback(win,[](GLFWwindow*w,int k,int sc,int action,int mods){if(auto*g=app(w))g->press(k,action,mods);});
 glfwSetCharCallback(win,[](GLFWwindow*w,unsigned int c){if(auto*g=app(w))g->type(c);});
#ifndef __EMSCRIPTEN__
 glfwSetCursorPosCallback(win,[](GLFWwindow*w,double x,double y){app(w)->cursor(x,y);});
 glfwSetMouseButtonCallback(win,[](GLFWwindow*w,int button,int action,int mods){if(button==GLFW_MOUSE_BUTTON_LEFT)app(w)->button(action);});
 glfwSetScrollCallback(win,[](GLFWwindow*w,double dx,double dy){app(w)->wheel(dy);});
#endif
 glfwSetWindowFocusCallback(win,[](GLFWwindow*w,int focus){
  auto*g=app(w);if(g&&!focus&&g->ui.panel==PLAY&&!g->options.batch())g->panel(MENU);
 });
#ifdef __EMSCRIPTEN__
 emscripten_set_main_loop_arg(webFrame,g.release(),0,1);
#else
 double loading=glfwGetTime();
 g->prepare();g->r.init();g->start(loading);
 while(!glfwWindowShouldClose(win)){glfwPollEvents();g->render();}
#ifdef HARBOUR_FILM_MASTER
 keepsake::reset();
#endif
 g.reset();skyline.reset();skyline.landmarks.clear();glfwDestroyWindow(win);glfwTerminate();
#endif
 return 0;
}
int main(int argc,char**argv){
 try{return run(argc,argv);}
 catch(const std::exception&e){
  std::cerr<<"Harbour failed to start. "<<e.what()<<std::endl;
#ifdef __EMSCRIPTEN__
  EM_ASM({Module['failure'](UTF8ToString($0));},e.what());
#endif
  return 1;
 }
}
