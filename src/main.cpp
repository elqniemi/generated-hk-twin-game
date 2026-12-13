#include "exploration.hpp"
#include "recording.hpp"
#include <iomanip>
#include <limits>
#include <optional>

struct Options {
 int samples=0;bool temporal=true;
 int width=1440,height=900,frames=0,quality=2,weather=0;
 bool benchmarkWalk=false,choosePlaces=false,chooseDirectory=false,enter=false,atmosphere=false,seated=false,street=false,map=false,menu=false,drone=false,hide=false,stats=false,help=false,mute=false,guide=false;
 string film,audio;int filmRate=30,filmStride=1;bool trace=false;
 string capture,station,line,platform,branch,layer,place,destination,room,find;
 int floor=0;bool floorSpecified=false;
 std::optional<float> ride,dwell,time,yaw,pitch,scale,wheelTime;
 float fov=66,bob=1,shutter=0;int lens=0;
 std::optional<vec3> position;
 void parse(int argc,char** argv){
#ifdef __EMSCRIPTEN__
  quality=1;
#endif
  int i=1;
  auto value=[&]()->string{if(i>=argc)throw std::runtime_error(string("Missing argument after ")+argv[i-1]);return argv[i++];};
  auto number=[&](){auto f=stof(value());if(!std::isfinite(f))throw std::runtime_error("Expected a finite number");return f;};
  while(i<argc){
   string opt=value();
   if(opt=="--size"){width=clamp(stoi(value()),320,8192);height=clamp(stoi(value()),240,8192);}
   else if(opt=="--help"||opt=="-h")help=true;
   else if(opt=="--capture")capture=value();
#ifndef __EMSCRIPTEN__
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
   else if(opt=="--shutter")shutter=clamp(number(),0.f,360.f)/360.f;
   else if(opt=="--quality")quality=clamp(stoi(value()),0,2);
   else if(opt=="--samples")samples=clamp(stoi(value()),1,16);
   else if(opt=="--no-taa")temporal=false;
   else if(opt=="--scale")scale=clamp(number(),.25f,2.f);
   else if(opt=="--weather"){weather=clamp(stoi(value()),0,4);atmosphere=true;}
   else if(opt=="--place")place=value();
   else if(opt=="--room")room=upper(value());
   else if(opt=="--find")find=value();
   else if(opt=="--directory")chooseDirectory=true;
   else if(opt=="--wheel")wheelTime=number();
   else if(opt=="--places")choosePlaces=true;
   else if(opt=="--enter")enter=true;
   else if(opt=="--floor"){enter=floorSpecified=true;floor=clamp(stoi(value()),-20,160);}
   else if(opt=="--seed")seed=u32(stoul(value()));
   else if(opt=="--station")station=upper(value());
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
   else if(opt=="--map")map=true;
   else if(opt=="--menu")menu=true;
   else if(opt=="--drone")drone=true;
   else if(opt=="--camcorder")lens=1;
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
  --shutter DEGREES  Camera motion blur, 0 to 360, default off
  --directory        Browse buildings, shops and street addresses
  --find NAME        Go to a matching interior, or use --street for outside
  --places           Open the illustrated destination browser
  --place CODE       macchina, mong-kok, braemar, lugard, harbour, mikiki, dragon,
                     office, home, peak, cecil, summit, train, court, wheel, clock
  --enter [--floor N]   Enter the building in front of the current position
  --room TYPE        Start inside a room on this floor, e.g. bedroom, kitchen
  --station MOK [--line TWL --platform 2 --branch TWL] [--street]
  --to CODE          Guide a trip or preview it with --map
  --ride SECONDS     Travel on the selected service, from the arrival time
  --wheel SECONDS    Ride the Observation Wheel, seconds from the bottom
  --seated           Sit on the nearest bench during --ride
  --dwell SECONDS    Stand on the platform at this offset from arrival
  --ground X Z YAW PITCH   Set position at terrain level, angles in radians
  --at X Y Z YAW PITCH     Coordinates in metres relative to HK1980 835000 E,
                          820000 N, positive Z south, height in HKPD
  --layer MOK        Use the specified station floor with --at
  --seed N --time SEC --weather 0..4 --quality 0..2 --scale 0.25..2
  --size WIDTH HEIGHT --fov 35..108 --bob 0..1.5 --yaw RAD --pitch RAD
  --drone --camcorder --map --menu --guide --no-hud --stats --mute
  --capture FILE.png [--samples 1..16] --no-taa
  --benchmark FRAMES --benchmark-walk FRAMES
)";

struct Harbour: Explore {
#ifndef __EMSCRIPTEN__
 Recording record;
#endif
 GLFWwindow* win=nullptr;
 Options options;
 double last=0,startup=0,lastFPS=0,acc=0;
 int fpsFrames=0,frame=0;
 bool jump=false,click=false,drag=false,dragged=false,ignoreM=false,ignoreL=false,firstLook=true,paused=false;
 vec2 pointer{},dragStart{};
 vector<double> frameTimes;
 int savedX=0,savedY=0,savedW=0,savedH=0;
 bool key(int k)const{return glfwGetKey(win,k)==GLFW_PRESS;}
 int stationId(const string&name){
  auto it=db.ids.find(name);
  if(it==db.ids.end())throw std::runtime_error("Unknown station "+name);
  return it->second;
 }
 void start(){
  double loading=glfwGetTime();
  init();r.init();
  r.temporal.enabled=options.temporal;
  setQuality(options.quality);r.weather=options.weather;if(options.scale)r.ratio=*options.scale;
  view=options.fov;bob=options.bob;lens=options.lens;
  int w,h;glfwGetFramebufferSize(win,&w,&h);r.resize(w,h);ui.start(w,h,{},false);
  ui.hidden=options.hide;ui.debug=options.stats;
  home();
  if(!options.place.empty()){
   auto it=std::find_if(places.begin(),places.end(),[&](auto&t){return t.code==options.place;});
   if(it==places.end())throw std::runtime_error("Unknown place "+options.place);
   visitPlace(it-places.begin());
   if(options.atmosphere)r.weather=options.weather;
  }
  if(!options.station.empty()||options.ride){
   int id=stationId(options.station.empty()?"MOK":options.station);
   if(options.street)visitStreet(id);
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
   player.place(p.y<-99999?db.floorPoint(p):p,0,layer);
  }
  if(!options.find.empty()){
   ui.directory.open(rooms.data,player.p,options.find);
   if(!options.chooseDirectory&&!visitBuilding(options.street))throw std::runtime_error("No building matched "+options.find);
   if(rooms.active()&&options.floorSpecified)floorStep(options.floor-rooms.plan.level);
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
   if(!rooms.active()){city.update(player.p,true);if(!rooms.interact(city,player))throw std::runtime_error("No building is facing this position");}
   if(options.floor!=rooms.plan.level)floorStep(options.floor-rooms.plan.level);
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
  if(options.drone&&!player.flying){drone();ui.until=0;}
  if(!options.destination.empty()&&!options.map)routeTo(stationId(options.destination));
  camera();
  if(options.map){
   ui.showMap(Journey::source(rail,player.mode,player.p));
   if(!options.destination.empty())ui.choose(stationId(options.destination),true);
  }
  if(options.menu)ui.panel=MENU;
  if(options.choosePlaces)ui.panel=PLACES;
  if(options.chooseDirectory){
   if(options.find.empty())ui.directory.open(rooms.data,player.p);
   ui.panel=FINDER;
  }
  if(options.guide)directions();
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
  if(options.batch())return;
  bool look=ui.panel==PLAY;
  glfwSetInputMode(win,GLFW_CURSOR,look?GLFW_CURSOR_DISABLED:GLFW_CURSOR_NORMAL);
#ifndef __EMSCRIPTEN__
  if(look&&glfwRawMouseMotionSupported())glfwSetInputMode(win,GLFW_RAW_MOUSE_MOTION,GLFW_TRUE);
  if(!look)glfwSetCursorPos(win,savedW>0?savedW/2:r.sw*.5f,savedH>0?savedH/2:r.sh*.5f);
#endif
 }
 void panel(Panel p){
  if(p==MAP){
   int id=Journey::source(rail,player.mode,player.p);
   ui.showMap(id);
   if(ui.journey.active())ui.choose(ui.journey.destination,true);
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
   case RESUME:panel(PLAY);break;
   case OPENMAP:panel(MAP);break;
   case OPENPLACES:panel(PLACES);break;
   case OPENFINDER:panel(FINDER);break;
   case FINDSTREET:case FINDENTRY:
    if(visitBuilding(a==FINDSTREET))panel(PLAY);
    break;
   case VISIT:visitPlace(ui.spot);ui.notify(places.at(ui.spot).name);panel(PLAY);break;
   case PLANTRIP:if(routeTo(ui.selected))panel(PLAY);break;
   case TRAVEL:platform(rail.departures.at(ui.selected).at(ui.departure));panel(PLAY);break;
   case STREET:visitStreet(ui.selected);panel(PLAY);break;
   case RESET:home();panel(PLAY);break;
   case WEATHER:r.weather=ui.option;break;
   case QUALITY:setQuality(ui.option);city.reset();break;
   case APPLY:
    if(ui.seedInput.empty())ui.seedInput=to_string(seed);
    seed=u32(std::min(std::strtoull(ui.seedInput.c_str(),nullptr,10),4294967295ULL));
    ui.seedInput=to_string(seed);ui.editSeed=false;city.reset();reload=true;panel(PLAY);
    ui.notify("Generated seed "+ui.seedInput);break;
   case LENS:
    if(player.flying)drone();
    lens=ui.option;break;
   case BOB:bob=bob>=1?0:bob+.5f;break;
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
  for(auto j:v)if(db.stations[j].code==upper(ui.query)||upper(db.stations[j].en)==upper(ui.query))id=j;
  ui.choose(id,true);
 }
 void type(u32 c){
  if((ui.panel==MAP||ui.panel==FINDER)&&c>=32&&c<0x110000){
   if(ignoreL&&(c=='L'||c=='l')){ignoreL=false;return;}
   ignoreL=false;
   if(ignoreM&&(c=='M'||c=='m')){ignoreM=false;return;}
   auto&dest=ui.panel==FINDER?ui.directory.query:ui.query;
   if(dest.size()>=96)return;
   if(c<128)dest+=char(c);
   else if(c<2048){dest+=char(192|(c>>6));dest+=char(128|(c&63));}
   else if(c<65536){dest+=char(224|(c>>12));dest+=char(128|((c>>6)&63));dest+=char(128|(c&63));}
   if(ui.panel==FINDER)ui.directory.search();else search();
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
  if(action==GLFW_RELEASE){if(code==GLFW_KEY_L)ignoreL=false;if(code==GLFW_KEY_M)ignoreM=false;return;}
  bool repeat=action==GLFW_REPEAT;
#ifndef __EMSCRIPTEN__
  if(code==GLFW_KEY_F12&&!repeat){record.shooting=true;return;}
#endif
  if(code==GLFW_KEY_F11&&!repeat){fullscreen();return;}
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
   int delta=code==GLFW_KEY_LEFT?-1:code==GLFW_KEY_RIGHT?1:code==GLFW_KEY_DOWN?4:code==GLFW_KEY_UP?-4:0;
   ui.spot=(ui.spot+int(places.size())+delta)%int(places.size());return;
  }
  if(ui.panel==MAP){
   if(code==GLFW_KEY_ESCAPE){panel(PLAY);return;}
   if(code==GLFW_KEY_ENTER&&!repeat&&!ui.matches().empty()){act((mods&GLFW_MOD_CONTROL)?PLANTRIP:(mods&GLFW_MOD_SHIFT)?STREET:TRAVEL);return;}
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
   if(code==GLFW_KEY_ESCAPE)panel(PLAY);
   if(code==GLFW_KEY_ENTER&&!repeat)act(ui.editSeed?APPLY:RESUME);
   if(code==GLFW_KEY_BACKSPACE&&ui.editSeed&&!ui.seedInput.empty())ui.seedInput.pop_back();
   return;
  }
  if(code==GLFW_KEY_LEFT_BRACKET)field(-2);
  if(code==GLFW_KEY_RIGHT_BRACKET)field(2);
  if(repeat)return;
  switch(code){
   case GLFW_KEY_SPACE:jump=true;break;
   case GLFW_KEY_ESCAPE:panel(MENU);break;
   case GLFW_KEY_M:ignoreM=true;panel(MAP);break;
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
   case GLFW_KEY_J:endJourney();break;
   case GLFW_KEY_B:lens=1-lens;ui.notify(lens?"Camcorder":player.flying?"Drone":"Eyes");break;
   case GLFW_KEY_R:if(rooms.active())leaveBuilding();else visitStreet(player.mode>=0?player.mode:db.nearest(player.p));break;
   case GLFW_KEY_V:r.weather=(r.weather+1)%5;ui.notify(skies[r.weather]);break;
   case GLFW_KEY_N:sound.toggle();ui.notify(sound.enabled?"Sound on":"Sound off");break;
   default:break;
  }
 }
 void look(vec2 delta){
  float gain=.00225f*view/66.f;
  player.yaw+=delta.x*gain;player.pitch=clamp(player.pitch-delta.y*gain,-1.546f,1.546f);
 }
 void cursor(double x,double y){
  vec2 pos(x,y),delta=pos-pointer;pointer=pos;
  if(firstLook){firstLook=false;return;}
  if(ui.panel==PLAY)look(delta);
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
   drag=ui.panel==MAP&&pointer.x*ui.w/max(1,w)>322&&pointer.y*ui.h/max(1,h)<ui.h-96;
  }else{if(!dragged)click=true;drag=dragged=false;}
 }
 void wheel(float amount){
  if(ui.panel==PLAY)field(-amount*2);
  if(ui.panel==MAP)ui.wheel(amount);
  if(ui.panel==FINDER&&amount)ui.directory.move(amount>0?-1:1);
 }
 Controls input(){
  Controls c;
  c.fwd=key(GLFW_KEY_W)-key(GLFW_KEY_S);c.strafe=key(GLFW_KEY_D)-key(GLFW_KEY_A);
  c.sprint=key(GLFW_KEY_LEFT_SHIFT)||key(GLFW_KEY_RIGHT_SHIFT);
  c.super=key(GLFW_KEY_Q)||(c.sprint&&key(GLFW_KEY_LEFT_ALT));
  c.duck=key(GLFW_KEY_C)||key(GLFW_KEY_LEFT_CONTROL);
  c.vertical=key(GLFW_KEY_SPACE)-c.duck;c.jump=jump;return c;
 }
 void render(){
  double now=glfwGetTime();float delta=clamp(float(now-last),0.f,.18f);last=now;
  fpsFrames++;
  if(now-lastFPS>.55){ui.fps=fpsFrames/(now-lastFPS);fpsFrames=0;lastFPS=now;}
  int w,h,ww,hh;glfwGetFramebufferSize(win,&w,&h);glfwGetWindowSize(win,&ww,&hh);
  if(w<=0||h<=0||ww<=0||hh<=0)return;
  ui.now=options.batch()?frame/double(options.filmRate):now-startup;ui.start(w,h,pointer*vec2(float(w)/ww,float(h)/hh),click);click=false;
  r.resize(w,h);
#ifndef __EMSCRIPTEN__
  // Map toggles still run while the overlay has paused the simulation.
  Controls scripted;
  if(record.active())scripted=record.apply(*this);
#endif
  if(ui.panel==PLAY){
   auto in=input();
#ifndef __EMSCRIPTEN__
   if(record.active())in=scripted;
#endif
   if(options.benchmarkWalk){in.fwd=1;in.sprint=true;}
   constexpr double dt=1./120;
   if(options.batch()){
    if(frame>0)for(int step=0;step<120/options.filmRate;step++){
     tick(in,float(dt));in.jump=jump=false;
    }
   }else{
    acc+=delta;
    while(acc>=dt){tick(in,float(dt));acc-=dt;in.jump=jump=false;}
   }
#ifndef __EMSCRIPTEN__
   if(record.active())record.afterStep(*this);
#endif
   trim();
  }
#ifndef __EMSCRIPTEN__
  // Sparse proof streams still run every physics step. The game loop owns
  // frame numbering, so advance it here when the render pass is omitted.
  if(record.active()&&frame%record.skip!=0&&frame+1<int(record.track.size())){
   camera();++frame;return;
  }
#endif
  if(ui.panel!=MAP&&ui.panel!=PLACES&&ui.panel!=FINDER){
   camera();r.profile=frame==6&&std::getenv("HARBOUR_PROFILE");
   bool still=!options.capture.empty()&&options.frames==0;
   int samples=still&&r.temporal.enabled&&r.quality>0&&r.lens==0?
     (options.samples?options.samples:r.quality==2?4:2):1;
   r.temporal.total=samples;
   r.temporal.shutter=riding()||gondola.aboard()?0.f:options.shutter;
   for(int pass=0;pass<samples;pass++){
    r.temporal.still=still?pass+1:0;
    r.begin();if(rooms.active())rooms.draw(r);else city.draw(r);r.finish();
   }
  }else{glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,w,h);glDisable(GL_DEPTH_TEST);}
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
Harbour* app(GLFWwindow*w){return static_cast<Harbour*>(glfwGetWindowUserPointer(w));}
int run(int argc,char**argv){
 auto g=std::make_unique<Harbour>();
 auto&o=g->options;o.parse(argc,argv);
 if(o.help){std::cout<<usage;return 0;}
 glfwSetErrorCallback([](int code,const char*description){std::cerr<<"GLFW "<<code<<"  "<<description<<"\n";});
 if(!glfwInit())throw std::runtime_error("Unable to start GLFW. Use a graphical session or xvfb-run for captures.");
#ifndef __EMSCRIPTEN__
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
 glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 if(o.batch())glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
#else
 glfwWindowHint(GLFW_CLIENT_API,GLFW_OPENGL_ES_API);
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,0);
#endif
 GLFWwindow*win=g->win=glfwCreateWindow(o.width,o.height,"Harbour   香港",nullptr,nullptr);
 if(!win)throw std::runtime_error("Unable to create an OpenGL 3.3 window");
 glfwMakeContextCurrent(win);
#ifndef __EMSCRIPTEN__
 glewExperimental=GL_TRUE;
 if(glewInit()!=GLEW_OK)throw std::runtime_error("Could not initialize GLEW");
 glGetError();
 glfwSwapInterval(o.batch()?0:1);
#endif
 glfwSetWindowUserPointer(win,g.get());
 glfwSetKeyCallback(win,[](GLFWwindow*w,int k,int sc,int action,int mods){app(w)->press(k,action,mods);});
 glfwSetCharCallback(win,[](GLFWwindow*w,unsigned int c){app(w)->type(c);});
 glfwSetCursorPosCallback(win,[](GLFWwindow*w,double x,double y){app(w)->cursor(x,y);});
 glfwSetMouseButtonCallback(win,[](GLFWwindow*w,int button,int action,int mods){if(button==GLFW_MOUSE_BUTTON_LEFT)app(w)->button(action);});
 glfwSetScrollCallback(win,[](GLFWwindow*w,double dx,double dy){app(w)->wheel(dy);});
 glfwSetWindowFocusCallback(win,[](GLFWwindow*w,int focus){
  auto*g=app(w);if(!focus&&g->ui.panel==PLAY&&!g->options.batch())g->panel(MENU);
 });
 g->start();
#ifdef __EMSCRIPTEN__
 emscripten_set_main_loop_arg(webFrame,g.release(),0,1);
#else
 while(!glfwWindowShouldClose(win)){glfwPollEvents();g->render();}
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
