#pragma once
#include "floor_drawing.hpp"

// Floor plans use the walkable game's metres, service references and waypoints.
// A remote preview only reads a station's survey. It never streams its city
// tiles, mutates the player or occupies a live station slot.
struct FloorMap{
 enum Kind{Platform,Gate,Unit,Outside,Lift,Stair};
 struct Point{
  Kind kind;
  vec3 p;
  string title,detail,badge;
  u32 color;
  ServiceRef service{};
  int unit=-1;
 };
 vector<Point> points;
 FloorDrawing floor;
 std::unique_ptr<Metro> copy;
 std::unique_ptr<WalkGraph> graph;
 std::unique_ptr<indoor::Plan::Grid> grid;
 const indoor::Plan*room=nullptr;
 vec3 origin{};
 vec2 focus{};
 Path route;
 int station=-1,item=-1,level=0,top=0,visible=8,filter=0;
 vector<int> visibleList;
 float zoom=1,fitScale=1,lastW=1060,lastH=683;
 bool here=false,fromStreet=false;
 string name,sub,source;
 Panel previous=PLAY;
 static constexpr float left=303;
 static constexpr u32 navy=0x0b1925,slate=0x152b3b,silver=0x9cb4bd,cyan=0x77c8ff;
 bool building()const{return station<0;}
 bool valid()const{return item>=0&&item<int(points.size());}
 bool canGuide()const{return valid()&&(!here||!route.points.empty());}
 vec2 center(float w,float h)const{return {(left+w-39)*.5f,(h-28)*.5f};}
 chart::Projection projection(float w,float h)const{
  auto middle=center(w,h);
  return {focus,middle,{(w-left)*.52f,h*.51f},zoom};
 }
 void fit(float w,float h){
  lastW=w;lastH=h;
  vec2 lo=floor.lo,hi=floor.hi;
  if(!building()&&floor.levels.size()>1){
   vec2 low(1e8f),high(-1e8f);
   auto include=[&](vec2 p){low=min(low,p);high=max(high,p);};
   for(auto&f:floor.faces)if(floor.nearest(f.y)==level){include(f.low);include(f.high);}
   for(auto&q:points)if(floor.nearest(q.p.y)==level)include(flat(q.p));
   // Leave enough context at street doors and lift-only landings.
   if(low.x<=high.x){
    lo=max(lo,min(low,(low+high)*.5f-vec2(35)));
    hi=min(hi,max(high,(low+high)*.5f+vec2(35)));
   }
  }
  vec2 extent=max(hi-lo,vec2(4));
  focus=(hi+lo)*.5f;
  fitScale=clamp(min((w-left-153)/extent.x,(h-263)/extent.y),.16f,52.f);
  zoom=fitScale;
 }
 void bounds(){
  auto padding=vec2(24)+.34f*(floor.hi-floor.lo);
  focus=clamp(focus,floor.lo-padding,floor.hi+padding);
 }
 void scale(float steps,vec2 pointer,float w,float h){
  auto before=projection(w,h).world(pointer);
  zoom=clamp(zoom*exp(clamp(steps,-7.f,7.f)*.205f),fitScale*.68f,max(36.f,fitScale*3));
  focus+=before-projection(w,h).world(pointer);bounds();
 }
 void wheel(float amount,vec2 pointer,float w,float h){
  if(pointer.x<left)top=clamp(top+(amount>0?-2:2),0,max(0,int(visibleList.size())-visible));
  else scale(amount,pointer,w,h);
 }
 void pan(vec2 delta){focus-=delta/zoom;bounds();}
 void list(int selection){
  filter=selection;top=0;visibleList.clear();
  for(size_t j=0;j<points.size();j++){
   auto kind=points[j].kind;
   bool main=building()?kind==Unit:kind==Platform;
   if(!filter||(filter==1)==main)visibleList.push_back(int(j));
  }
 }
 void buildRoute(const Railway&rail){
  route={};if(!valid())return;
  auto&q=points[item];
  if(graph){
   if(q.kind==Platform){
    auto ref=q.service;
    route=graph->toTrain(origin,rail.services.at(ref.line).stops.at(ref.index),q.title);
   }else{
    route=graph->route(origin,{{q.p,q.title}});
    if(!route.points.empty()&&distance(route.points.back(),q.p)>.024f){
     route.length+=distance(route.points.back(),q.p);route.points.push_back(q.p);
    }
   }
   if(!route.points.empty()&&distance(route.points.front(),origin)>.03f){
    route.length+=distance(route.points.front(),origin);
    route.points.insert(route.points.begin(),origin);
   }
  }else if(room&&grid){
   auto pathTo=[&](vec3 at){
    auto cell=grid->nearest(at);
    if(!cell)return Path{};
    auto end=room->free(at)?at:grid->pos(cell);
    return room->routePoint(origin,end,q.title,*grid);
   };
   route=pathTo(q.p);
   if(q.kind==Unit&&route.points.empty()){
    auto&u=room->units.at(q.unit);
    for(float a:{-.44f,-.89f,.81f,1.21f,-1.34f}){
     route=pathTo(u.local(0,a));if(!route.points.empty())break;
    }
   }
  }
 }
 void choose(int id,const Railway&rail,bool showLevel=true){
  if(id<0||id>=int(points.size()))return;
  item=id;
  auto it=std::find(visibleList.begin(),visibleList.end(),id);
  if(it==visibleList.end()){list(0);it=std::find(visibleList.begin(),visibleList.end(),id);}
  int row=int(it-visibleList.begin());
  top=max(0,clamp(top,row-visible+1,row));
  if(showLevel){
   int next=floor.nearest(points[item].p.y);
   if(next!=level){level=next;fit(lastW,lastH);}
  }
  buildRoute(rail);
 }
 void move(int delta,const Railway&rail){
  if(visibleList.empty())return;
  auto it=std::find(visibleList.begin(),visibleList.end(),item);
  int i=it==visibleList.end()?(delta>0?-1:int(visibleList.size())):int(it-visibleList.begin());
  choose(visibleList[clamp(i+delta,0,int(visibleList.size())-1)],rail);
 }
 void nextLevel(int step){level=clamp(level+step,0,max(0,int(floor.levels.size())-1));fit(lastW,lastH);}
 bool openStation(int id,const Railway&rail,const Walker&w,int arrival,vec3 door,string exit,
                  float width,float height,ServiceRef wanted={}){
  *this={};station=id;entrances.load();
  copy=std::make_unique<Metro>();copy->load(id,false);auto&m=*copy;
  name=m.s.en;sub=m.s.zh+"    /    "+m.s.code;
  floor.metro(m);graph=std::make_unique<WalkGraph>(m);
  fromStreet=arrival==id&&w.mode!=id;
  here=(w.mode==id||fromStreet)&&!w.flying&&rail.riding<0;
  auto&entry=entrances.arrival(id);
  origin=here?(fromStreet?door:w.p):entry.at;
  source=here?"Your position":"Preview from exit "+entry.label;
  int selected=-1;float least=1e9f;
  for(auto ref:rail.departures.at(id)){
   auto&service=rail.services.at(ref.line);auto&stop=service.stops.at(ref.index);
   bool terminal=ref.index+1>=int(service.stops.size());
   string number=stop.number.empty()?service.line:stop.number;
   float cost=stop.platformDistance(origin)+4.f*abs(origin.y-stop.pad.y);
   if(ref.line==wanted.line&&ref.index==wanted.index)cost=-1;
   if(!terminal&&cost<least){least=cost;selected=int(points.size());}
   points.push_back({Platform,stop.pad,"Platform "+number+"    /    "+service.line,
    terminal?"Arrivals from "+db.stations[service.stops.front().station].en:"To "+service.terminal(),number,lineColor(service.line),ref});
  }
  for(auto&e:entrances.rows(id)){
   if(e.label==exit)selected=int(points.size());
   points.push_back({Gate,e.at,"Exit "+e.label,e.walkway==4?"Pedestrian subway":
     e.walkway==2?"Footbridge":e.walkway?"Concourse":"Street entrance",e.label,0x68bde7});
  }
  list(0);fit(width,height);
  if(points.empty())return false;
  if(here&&exit.empty()&&!fromStreet&&least<2.1f){
   // Show a useful way out by default on arrival, rather than a route
   // of a few metres back to the same boarding pad.
   float best=1e9f;
   for(size_t j=0;j<points.size();j++)if(points[j].kind==Gate){
    float d=distance(points[j].p,origin);
    if(d<best){best=d;selected=int(j);}
   }
  }
  choose(max(0,selected),rail,!here||!exit.empty());
  if(here&&exit.empty())level=floor.nearest(origin.y);
  fit(width,height);
  return true;
 }
 bool openBuilding(const Interiors&inside,const Walker&w,const Railway&rail,float width,float height){
  if(!inside.active())return false;
  *this={};room=&inside.plan;auto&p=*room;
  name=indoor::english(inside.currentSurvey().name);sub=indoor::useName(p.use)+"    /    "+indoor::floorName(p.level);
  if(name.empty())name=indoor::useName(p.use);
  floor.room(p);here=true;origin=w.p;source="Your position";
  grid=std::make_unique<indoor::Plan::Grid>(p);
  if(p.exit.valid)points.push_back({Outside,p.exit.spawn(),"Exit to street","Return to entrance","E",mint});
  if(p.lift.valid)points.push_back({Lift,p.lift.spawn(),"Lift","Change floor","L",amber});
  for(auto&gate:p.landings)if(gate.valid){
   bool duplicate=false;for(auto&q:points)if(distance(q.p,gate.spawn())<1.6f)duplicate=true;
   if(!duplicate)points.push_back({gate.stairs?Stair:Lift,gate.spawn(),gate.stairs?"Stairs":"Lift","Change floor",gate.stairs?"S":"L",amber});
  }
  for(int j=0;j<int(p.units.size());j++){
   auto&u=p.units[j];
   if(u.kind==indoor::Stairs||u.kind==indoor::Elevator)continue;
   auto title=indoor::english(u.name);
   if(title.empty())title=indoor::spaceName(u.kind);
   string badge=u.address(p.level);
   string details=badge+"    /    "+indoor::spaceName(u.kind);
   if(u.mapped){
    // A generated suite index must never masquerade as an official unit
    // number. Use the actual shop code when the survey supplied one.
    bool code=!title.empty()&&title.size()<7&&title.find_first_of("0123456789")!=string::npos;
    for(unsigned char c:title)if(!std::isalnum(c)&&c!='-')code=false;
    badge=code?title:to_string(j+1);
    details=indoor::floorName(p.level)+"    /    Mapped space";
   }
   points.push_back({Unit,u.local(0,.52f),title,details,badge,cyan,{},j});
  }
  list(0);fit(width,height);
  if(points.empty())return false;
  int first=0;
  if(distance(origin,points.front().p)<2.f){
   float far=0;
   for(int j=0;j<int(points.size());j++)if(points[j].kind==Unit){
    float d=distance(origin,points[j].p);
    if(d>far&&d<55.f&&grid->component(origin)&&grid->component(origin)==grid->component(points[j].p))first=j,far=d;
   }
  }
  choose(first,rail);
  if(route.points.empty())choose(0,rail);
  return true;
 }
 string floorLabel(int i)const{
  if(building())return indoor::floorName(floor.level);
  float h=floor.levels.at(i);
  bool gate=false,platform=false;
  for(auto&q:points)if(abs(h-q.p.y)<.86f){
   if(q.kind==Platform)platform=true;
   if(q.kind==Gate)gate=true;
  }
  return (platform?"Platform":gate?"Entrance":"Concourse")+string("   /   ")+
   (h>=0?"+":"")+to_string(int(round(h)))+" m";
 }
 Action draw(Canvas&c,const Railway&rail,float yaw,float now);
};
#include "floor_map_draw.hpp"
