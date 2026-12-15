#pragma once
#include "interiors.hpp"
#include "places.hpp"
#include "journey.hpp"
#include "entrances.hpp"
#include <cctype>
const u32 paper=0xf5f4e9,muted=0xa7bbc5,ink=0x0b1621,amber=0xffce52,red=0xe34847,mint=0x79ebce;
const map<string,string> lineNames={{"AEL","Airport Express"},{"TWL","Tsuen Wan"},{"KTL","Kwun Tong"},{"ISL","Island"},{"TML","Tuen Ma"},{"EAL","East Rail"},{"DRL","Disneyland Resort"},{"TKL","Tseung Kwan O"},{"TCL","Tung Chung"},{"SIL","South Island"}};
string upper(string s){for(auto&c:s)if(c>='a'&&c<='z')c-=32;return s;}
string integer(int n){return to_string(n);}
string digits(int n){return (n<10?"0":"")+to_string(n);}
string duration(float t){int s=max(0,int(ceil(t)));return digits(s/60)+":"+digits(s%60);}
string label(const string&name){auto t=split(name,'|');return t.empty()?"":t.back();}
struct Canvas{
 Mesh m;float w=0,h=0;
 bool touch=false;
 vec2 mouse{};bool click=false;
 void start(int width,int height,vec2 pointer,bool pressed){
  m.clear();float scale=min(width/1060.f,height/683.f);
  scale=min(1.6f,max(.3f,scale));w=width/scale;h=height/scale;mouse=pointer/scale;click=pressed;
 }
 void rect(float x,float y,float a,float b,u32 color,float alpha=1){
  m.rect({x+a*.5f,y+b*.5f,0},X*a,-Y*b,{color,UI,alpha});
 }
 void round(float x,float y,float a,float b,float radius,u32 color,float alpha=1){
  radius=min(radius,min(a,b)*.5f);
  rect(x+radius,y,a-2*radius,b,color,alpha);
  for(float u:{x+radius,x+a-radius}){
   float side=u==x+radius?-1.f:1.f;
   rect(min(u,u+side*radius),y+radius,radius,b-2*radius,color,alpha);
   for(float v:{y+radius,y+b-radius}){
    float sign=v==y+radius?-1.f:1.f;
    m.rect({u+side*radius*.5f,v+sign*radius*.5f,0},X*side*radius,-Y*sign*radius,{color,UICIRCLE,alpha},{.5f,.5f},{1,1});
   }
  }
 }
 void dot(vec2 c,float radius,u32 color,float alpha=1,float range=0){m.rect(vec3(c,range),X*radius*2.f,-Y*radius*2.f,{color,UICIRCLE,alpha});}
 void line(vec2 a,vec2 b,float width,u32 color,float alpha=1){
  vec2 d=b-a;if(length(d)<.1f)return;
  auto n=normalize(vec2(-d.y,d.x))*width;
  m.rect(vec3((a+b)*.5f,0),vec3(d,0),vec3(n,0),{color,UI,alpha});
 }
 void text(float x,float y,float size,string s,u32 c=paper,float maxw=1e5f,int align=-1,float opacity=1){
  m.text({x,y,0},X,-Y,size,s,{c,UITEXT,opacity},maxw,align);
 }
 void center(float x,float y,float size,string s,u32 c=paper,float maxw=1e5f){text(x,y,size,s,c,maxw,0);}
 void badge(float x,float y,string s,u32 col=paper){
  float w=max(23.f,9.f*s.size()+10.f);
  round(x,y-10,w,20,4,col,.94f);center(x+w*.5f,y,14,s,ink,w-5);
 }
 bool hover(float x,float y,float a,float b){return mouse.x>=x&&mouse.y>=y&&mouse.x<x+a&&mouse.y<y+b;}
 bool hit(float x,float y,float a,float b){return click&&hover(x,y,a,b);}
 bool button(float x,float y,float a,float b,string title,bool primary=false,bool chosen=false){
  bool over=hover(x,y,a,b);
  u32 c=primary?(over?0xffe399:amber):chosen?0x365568:over?0x324853:0x20323f;
  round(x,y,a,b,6,c);center(x+a*.5f,y+b*.5f,17,title,primary?ink:chosen?amber:paper,a-14);
  return over&&click;
 }
 void mark(vec2 p,float size,u32 col,float yaw){
  vec2 d(sin(yaw),-cos(yaw)),r(-d.y,d.x);
  for(float s:{-1.f,1.f})m.tri(vec3(p+d*size,0),vec3(p-d*size*.8f+r*s*size*.75f,0),vec3(p-d*size*.42f,0),{col,UI,1});
 }
 void icon(float x,float y,float rad){
  dot({x,y},rad,0xe44945);
  line({x,y-rad*.69f},{x,y+rad*.69f},rad*.18f,paper);
  for(float a:{-1.f,1.f})for(float b:{-1.f,1.f}){
   vec2 prev{x+a*rad*.64f,y+b*rad*.54f};
   for(int i=1;i<=5;i++){
    float q=i/5.f;vec2 next{x+rad*a*.64f*(1-q*q),y+b*rad*.54f*sq(1-q)};
    line(prev,next,rad*.153f,paper);prev=next;
   }
  }
 }
};
#include "directory_map.hpp"
enum Panel{PLAY,MAP,MENU,PLACES,FINDER,ATLAS,FLOORPLAN,SURFACE};
enum Action{NONE,RESUME,TRAVEL,STREET,APPLY,WEATHER,QUALITY,RESET,EXIT,OPENMAP,CHANGESEED,GUIDE,SKIP,BOARD,LIFT,LENS,FIELD,BOB,SOFTNESS,CAMSHUTTER,SHOPDOORS,HILLSIDE,DRONE,OPENPLACES,VISIT,PLANTRIP,OPENFINDER,FINDSTREET,FINDENTRY,OPENATLAS,MAPENTRY,MAPWARP,SETNAV,SETTRANSIT,CLEARNAV,MAPFIND,CALLCAR,DIRPIN,OPENPLAN,CLOSEPLAN,JUMPPLAN,GUIDEPLAN,AUTOSCALE,CYCLESCALE,OPENSURFACE,WALKSURFACE,VISITSURFACE,RIDESURFACE,DRIVESURFACE,ROUTESURFACE};
#include "compass.hpp"
#include "floor_map.hpp"
#include "walking_hud.hpp"
#include "surface_planner.hpp"
struct Interface:Canvas{
 CityMap atlas;
 surface::Planner services;
 FloorMap indoorMap;
 Journey journey;
 bool frameRoute=false;
 Panel panel=PLAY;Action action=NONE;bool debug=false,hidden=false,editSeed=false;
 float zoom=.025f,scroll=0;int selected=0,departure=0,spot=0;
 const Railway*network=nullptr;
 string filter="",query="",seedInput="852",toast="";float until=0;
 bool exitMenu=false;
 string exitChoice;
 vec2 pan{0,0};int hoverStation=-1;
 float fps=0,now=0;int frameNo=0;
 void notify(string t,float seconds=3){toast=t;until=now+seconds;}
 void showMap(int station){
  selected=station;filter=query=exitChoice="";panel=MAP;scroll=0;departure=0;exitMenu=false;
  fit();
 }
 void fit(){
  frameRoute=false;
  zoom=min((w-477)/33900.f,(h-193)/32600.f);pan={-7800,-7410};
 }
 static string stationKey(string s){
  s=upper(s);
  s.erase(std::remove_if(s.begin(),s.end(),[](char c){return c==' '||c=='-'||c=='.'||c=='\'';}),s.end());
  return s;
 }
 string exitQuery(int j){
  if(query.empty())return {};
  auto&s=db.stations[j];auto q=stationKey(query);
  for(auto prefix:{s.code,stationKey(s.en),s.zh}){
   if(q.size()<=prefix.size()||q.compare(0,prefix.size(),prefix))continue;
   auto name=q.substr(prefix.size());if(name.rfind("EXIT",0)==0)name.erase(0,4);
   if(!name.empty()&&entrances.byName(j,name))return name;
  }
  return {};
 }
 vector<int> matches(){
  vector<int> choices;auto q=stationKey(query);
  for(int j=0;j<int(db.stations.size());j++){
   auto&s=db.stations[j];if(filter.size()&&s.lines.find(filter)==string::npos)continue;
   if(!q.empty()&&stationKey(s.code+"|"+s.en+"|"+s.zh).find(q)==string::npos&&exitQuery(j).empty())continue;
   choices.push_back(j);
  }
  return choices;
 }
 vec2 mapCenter()const{return {(w+322)*.5f,(h-96)*.5f};}
 vec2 mapAt(vec3 p)const{return mapCenter()+(flat(p)-pan)*zoom;}
 void wheel(float amt){
  if(panel!=MAP)return;
  if(mouse.x<322){scroll=max(0.f,scroll-amt*2);return;}
  auto a=mouse-mapCenter();
  float before=zoom;zoom=clamp(zoom*pow(1.18f,amt),.011f,.63f);pan+=a*(1/before-1/zoom);
 }
 void choose(int i,bool focus){
  selected=i;departure=0;exitChoice=exitQuery(i);exitMenu=false;
  if(network&&!filter.empty()){
   auto&deps=network->departures.at(i);
   for(size_t n=0;n<deps.size();n++)if(network->services[deps[n].line].line==filter){departure=n;break;}
  }
  frameRoute=focus;
 }
 void fitTrip(const Railway&r,const Journey&trip){
  vec2 low(1e6f),high(-1e6f);
  if(trip.active())for(auto id:{trip.origin,trip.destination}){
   auto p=flat(db.stations[id].platform);low=min(low,p);high=max(high,p);
  }
  for(auto&leg:trip.legs){
   auto&svc=r.services[leg.from.line];
   for(int k=leg.start(r).point;k<=leg.end(r).point;k+=4){
    vec2 p=flat(svc.path[k].p);low=min(low,p);high=max(high,p);
   }
   for(int i:{leg.start(r).station,leg.end(r).station}){
    auto p=flat(db.stations[i].platform);low=min(low,p);high=max(high,p);
   }
  }
  if(trip.active()){
   zoom=clamp(min((w-571)/max(10.f,high.x-low.x),(h-316)/max(10.f,high.y-low.y)),.009f,.28f);
   pan=(low+high)*.5f+vec2(8,40)/zoom;
  }else{
   pan=flat(db.stations[selected].platform);zoom=max(zoom,.08f);
  }
  frameRoute=false;
 }
 // Draw the proposed ride over the geographic alignment, before station
 // dots and labels. Keep the line colour visible on the dark map.
 void tripTrace(const Railway&rail,const Journey&trip){
  auto here=trip.origin;
  auto passage=[&](int to){
   if(!interchange::linked(here,to))return;
   vec2 a=mapAt(db.stations[here].platform),b=mapAt(db.stations[to].platform);
   float span=distance(a,b);
   for(float h=0;h<span;h+=7.5f)dot(mix(a,b,h/span),2.6f,mint);
  };
  for(const auto&leg:trip.legs){
   if(rail.riding<0||&leg!=&trip.legs.front())passage(leg.start(rail).station);
   here=leg.end(rail).station;
   auto&svc=rail.services[leg.from.line];
   int start=leg.start(rail).point,end=leg.end(rail).point;
   for(int pass=0;pass<2;pass++){
    vec2 a=mapAt(svc.path[start].p);
    for(int k=start+1;k<=end;++k){
     vec2 b=mapAt(svc.path[k].p);
     if(k!=end&&distance(a,b)<2.2f)continue;
     if(max(a.x,b.x)>317&&min(a.x,b.x)<w+6&&min(a.y,b.y)<h+6&&max(a.y,b.y)>-6){
      float size=pass?5.f:8.f;u32 color=pass?lineColor(svc.line):paper;
      line(a,b,size,color);dot(b,size*.5f,color);
     }
     a=b;
    }
   }
   for(auto i:{leg.start(rail).station,leg.end(rail).station}){
    auto p=mapAt(db.stations[i].platform);dot(p,10,amber);dot(p,8,ink);
   }
  }
  if(trip.finalWalk>0)passage(trip.destination);
 }
 void tripPreview(const Railway&rail,const Journey&trip,bool moving){
  if(!trip.active())return;
  float x=322,y=h-170;
  rect(x,y,w-x,74,0x192f3d,.99f);
  rect(x,y,w-x,1,0x375667);
  string origin=rail.riding>=0?"On this train":moving?"From here":"Start at "+db.stations[trip.origin].en+" entrance";
  int minutes=max(1,int(ceil(trip.duration()/60)));
  string change=trip.walking()?"On foot":trip.changes()==0?"Direct":to_string(trip.changes())+(trip.changes()==1?" change":" changes");
  text(x+21,y+21,16,origin+"    ·    "+to_string(minutes)+" min    ·    "+change,paper,w-x-218);
  string steps;
  int here=trip.origin;
  for(auto&leg:trip.legs){
   const auto&line=rail.services[leg.from.line];
   if(!steps.empty())steps+="    /    ";
   if(here!=leg.start(rail).station&&(rail.riding<0||&leg!=&trip.legs.front()))
    steps+="Walk to "+db.stations[leg.start(rail).station].en+"    /    ";
   here=leg.end(rail).station;
   steps+=line.line+"   "+db.stations[leg.end(rail).station].en;
  }
  if(trip.finalWalk>0)steps+=(steps.empty()?"":"    /    ")+string("Walk to ")+db.stations[trip.destination].en;
  text(x+21,y+48,15,steps,mint,w-x-218);
  if(button(w-193,y+16,174,42,rail.riding>=0||moving?(trip.walking()?"Guide my walk":"Guide my ride"):"Start at entrance",true))action=PLANTRIP;
 }
 void tripStatus(const Railway&rail,int station){
  if(!journey.active())return;
  if(journey.walking()){
   round(23,99,332,88,8,ink,.91f);
   rect(23,111,3,64,mint);
   text(41,118,17,"Walk to "+db.stations[journey.destination].en,paper,302);
   text(41,143,16,"Connecting concourse",mint,302);
   text(41,168,13,"G   Guide     /     J   End trip",muted,302);
   return;
  }
  auto&leg=journey.legs.front();auto&svc=rail.services.at(leg.from.line);
  bool aboard=rail.riding>=0;
  bool arrived=aboard&&rail.onboard.stop==leg.last;
  string goal=db.stations[journey.destination].en;
  string dest=db.stations[leg.end(rail).station].en;
  string instruction;
  if(aboard){
   int stops=leg.last-rail.onboard.next+(rail.onboard.stop<0?1:0);
   instruction=arrived?(rail.onboard.open>.65f?"E   Leave at ":"Arriving at ")+dest:
              to_string(stops)+(stops==1?" stop to ":" stops to ")+dest;
  }else{
   auto number=leg.start(rail).number;
   instruction=svc.line+(number.empty()?string():"   P"+number)+"   /   "+svc.terminal();
  }
  string note;
  if(aboard&&journey.legs.size()>1){
   auto&next=journey.legs[1];
   note=next.start(rail).station==leg.end(rail).station?"Change to "+rail.services[next.from.line].line:
       "Walk to "+db.stations[next.start(rail).station].en;
   if(!next.start(rail).number.empty())note+="   P"+next.start(rail).number;
  }else if(aboard&&journey.finalWalk>0)note="Walk to "+goal;
  else if(!aboard&&leg.start(rail).station!=(station>=0?station:journey.origin))
   note="Walk to "+db.stations[leg.start(rail).station].en;
  else if(!aboard&&journey.changes())note="Change at "+dest;
  else note=aboard?"Final leg":"Direct service";
  float widthPx=clamp(54.f+max(width(instruction)*16,width(goal)*18),248.f,370.f);
  round(23,99,widthPx,88,8,ink,.91f);
  rect(23,111,3,64,lineColor(svc.line));
  text(41,118,17,"To "+goal,paper,widthPx-30);
  text(41,143,16,instruction,arrived?amber:mint,widthPx-30);
  text(41,168,13,note+"     /     J   End trip",muted,widthPx-30);
 }
 void mapScreen(City&city,Walker&player){
  auto&rail=city.rail;network=&rail;
  bool popupPressed=click&&exitMenu;
  if(exitMenu)click=false;
  const float side=322;
  int origin=Journey::source(rail,player.mode,player.p);
  auto proposed=Journey::plan(rail,origin,selected,player.p,player.mode<0);
  if(frameRoute)fitTrip(rail,proposed);
  float lower=h-(proposed.active()?170:96);
  rect(0,0,w,h,0x091724);
  auto top=mapAt({-35000,0,-28000});
  float tw=63780*zoom,th=48030*zoom;
  m.rect(vec3(top+vec2(tw,th)*.5f,0),X*tw,-Y*th,{0xffffff,67,1});
  for(float dx=mod(mapCenter().x-pan.x*zoom,90.f);dx<w;dx+=90)rect(dx,0,1,h,0x7796a7,.058f);
  for(float dy=mod(mapCenter().y-pan.y*zoom,90.f);dy<h;dy+=90)rect(0,dy,w,1,0x7796a7,.058f);
  // Geographic rail geometry is retained on the map, including the branches.
  for(auto&svc:rail.services){
   if(svc.direction!="DT"||(!filter.empty()&&svc.line!=filter))continue;
   vec2 a=mapAt(svc.path.front().p);
   for(auto&t:svc.path){
    vec2 b=mapAt(t.p);if(length(b-a)<2.7f)continue;
    if(max(a.x,b.x)>side-5&&min(a.x,b.x)<w+5&&min(a.y,b.y)<h+5&&max(a.y,b.y)>-5){
     float opacity=proposed.active()?.44f:1.f;
     line(a,b,3.8f,lineColor(svc.line),opacity);dot(b,1.9f,lineColor(svc.line),opacity);
    }a=b;
   }
  }
  tripTrace(rail,proposed);
  int hoverId=-1;float best=12;int current=player.mode>=0?player.mode:db.nearest(player.p);
  auto choices=matches();
  for(int j=0;j<int(db.stations.size());j++){
   auto&s=db.stations[j];vec2 p=mapAt(s.platform);
   if(p.x<side||p.x>w+10||p.y<-8||p.y>lower+5)continue;
   bool ok=filter.empty()||s.lines.find(filter)!=string::npos;
   if(!ok)continue;
   float rad=s.lines.size()>3?5.f:3.85f;
   dot(p,rad+1.25f,ink);dot(p,rad,paper);if(rad>4)dot(p,rad*.48f,ink);
   float d=distance(p,mouse);if(d<best){best=d;hoverId=j;}
  }
  if(hoverId>=0&&click&&mouse.x>side&&mouse.y<lower-1)choose(hoverId,true);
  hoverStation=hoverId;
  vector<vec4> labels={{side,0,side+406,61},{w-70,12,w,proposed.active()?243.f:202.f}};
  // Reserve the station symbols first, then fit each label on a free side.
  // The selected station and the one under the pointer take priority.
  vector<vec2> reserved;
  for(int j=0;j<int(db.stations.size());j++){
   auto&s=db.stations[j];
   if(filter.empty()||s.lines.find(filter)!=string::npos)reserved.push_back(mapAt(s.platform));
  }
  std::set<int> labelled;
  auto name=[&](int i,bool important,bool landmark=false){
   if(i<0)return;auto&s=db.stations[i];auto p=mapAt(s.platform);
   if(!labelled.insert(i).second)return;
   if(p.x<side||p.x>w+1||p.y<14||p.y>lower-4)return;
   if(!filter.empty()&&s.lines.find(filter)==string::npos)return;
   float fs=important?17.f:14.f;float widthPx=width(s.en)*fs;
   vec2 base;
   bool placed=false;
   for(vec2 v:{vec2(11,0),vec2(-widthPx-11,0),vec2(9,-15),vec2(9,15),
               vec2(-widthPx-9,15),vec2(-widthPx-9,-15),vec2(-widthPx*.5f,-20),vec2(-widthPx*.5f,20)}){
    float x=p.x+v.x,y=p.y+v.y;
    if(x<side+6||x+widthPx>w-7||y<14||y>lower-14)continue;
    bool ok=true;
    for(auto l:labels)if(x<l.z+5&&x+widthPx>l.x-5&&y>l.y-10&&y<l.w+10)ok=false;
    if(!important)for(auto q:reserved)if(q.x>x-8&&q.x<x+widthPx+8&&abs(q.y-y)<13)ok=false;
    if(ok){base={x,y};placed=true;break;}
   }
   if(!placed&&landmark){
    for(int ring=1;ring<=3&&!placed;ring++)for(float a:{-1.f,1.f})for(float b:{-1.f,1.f}){
     float x=p.x+(a<0?-widthPx-14:14),y=p.y+b*(10+ring*17);
     if(x<side+6||x+widthPx>w-7||y<14||y>lower-14)continue;
     bool ok=true;
     for(auto l:labels)if(x<l.z+5&&x+widthPx>l.x-5&&y>l.y-10&&y<l.w+10)ok=false;
     for(auto q:reserved)if(q.x>x-8&&q.x<x+widthPx+8&&abs(q.y-y)<13)ok=false;
     if(ok&&!placed){base={x,y};placed=true;line(p,{a<0?x+widthPx:x,y},1.2f,muted,.85f);}
    }
   }
   if(!placed&&!important)return;
   if(!placed)base={clamp(p.x+12,side+8,w-12-widthPx),clamp(p.y-17,14.f,lower-14)};
   float x=base.x,y=base.y;
   labels.push_back({x,y-9,x+widthPx,y+9});
   if(important){dot(p,9,amber);dot(p,5,ink);}
   round(x-3,y-(important?12:9),widthPx+7,important?24:18,4,0x0b1c28,important?.98f:.79f);
   text(x,y,fs,s.en,important?amber:paper);
   if(hit(x-3,y-10,widthPx+7,20))choose(i,true);
  };
  if(hoverId!=selected)name(hoverId,true);
  name(selected,true);
  for(auto code:{"CEN","TST","ADM","HOK","SYP","MOK","CAB","AIR","HUH","KOT","TUC","WAC","TWW","WKS"})
   name(db.ids.at(code),false,true);
  for(auto&leg:proposed.legs){
   int id=leg.start(rail).station;
   if(id!=hoverId&&id!=selected)name(id,false);
  }
  for(int pass=0;pass<2;pass++)for(int j:choices)if(j!=selected&&j!=hoverId&&!std::any_of(proposed.legs.begin(),proposed.legs.end(),[&](const Journey::Leg&leg){return leg.start(rail).station==j;})&&((db.stations[j].lines.size()>3)==(pass==0)))name(j,false);
  auto me=mapAt(player.p);dot(me,9,ink);mark(me,7,mint,player.yaw);
  round(side+18,18,231,38,7,ink,.96f);text(side+32,37,15,"HONG KONG   /   港鐵網絡",paper,209);
  if(button(side+260,18,140,38,"Trams & buses"))action=OPENSURFACE;
  if(button(w-64,18,45,38,"×"))action=RESUME;
  if(button(w-64,69,45,38,"+"))zoom=min(.63f,zoom*1.38f);
  if(button(w-64,112,45,38,"−"))zoom=max(.011f,zoom/1.38f);
  if(button(w-64,155,45,38,"Fit"))fit();
  if(proposed.active()&&button(w-64,198,45,38,"Trip"))frameRoute=true;
  // Search and line filters
  rect(0,0,side,h,0x101d28);
  icon(34,37,17);text(63,31,23,"Rail network");text(63,53,13,"98 STATIONS    /    10 LINES",muted);
  if(button(216,19,88,40,"Places"))action=OPENPLACES;
  round(17,79,side-34,39,7,0x223541);
  dot({35,97},7,muted);dot({35,97},5,0x223541);line({39,101},{44,106},2,muted);
  text(56,99,16,query.empty()?"Type a station name or code":query,query.empty()?muted:paper,224);
  if(!query.empty()){center(284,99,18,"×");if(hit(263,80,40,38)){query=exitChoice="";scroll=0;}}
  int slot=0;
  for(auto&[code,n]:lineNames){
   float x=17+(slot%5)*58.f,y=128+(slot/5)*31.f;
   bool chosen=filter==code;
   round(x,y,53,26,4,chosen?lineColor(code):0x213340);
   if(!chosen)rect(x+5,y+6,3,14,lineColor(code));
   center(x+28,y+13,13.5f,code,chosen?ink:paper);
   if(hit(x,y,53,26)){
    filter=chosen?"":code;scroll=0;query="";fit();
    if(!filter.empty()){
     auto options=matches();
     if(!options.empty()&&std::find(options.begin(),options.end(),selected)==options.end())choose(options.front(),false);
     auto&list=rail.departures[selected];
     for(size_t n=0;n<list.size();n++)if(rail.services[list[n].line].line==filter){departure=n;break;}
    }
   }
   slot++;
  }
  text(18,208,14,filter.empty()?"ALL STATIONS":upper(lineNames.at(filter))+" LINE",muted);
  text(side-17,208,14,to_string(choices.size()),muted,80,1);
  int visible=max(1,int((h-270)/44));scroll=clamp(scroll,0.f,float(max(0,int(choices.size())-visible)));
  if(choices.empty())text(18,257,17,"No matching station",muted);
  for(int j=0;j<visible&&j+int(scroll)<int(choices.size());j++){
   int i=choices[j+int(scroll)];auto&s=db.stations[i];float y=225+j*44.f;
   bool over=hover(9,y,side-18,43);
   if(i==selected||over)round(9,y,side-18,43,5,i==selected?0x304755:0x1f3240);
   auto colors=split(s.lines,',');
   for(int k=0;k<int(colors.size());k++)rect(17+k*4,y+11,3,21,lineColor(colors[k]));
   text(40,y+21,17,s.en,i==selected?amber:paper,151);
   text(198,y+21,15,s.zh,muted,68);
   text(side-22,y+21,13,i==current?"YOU":s.code,i==current?mint:muted,38,1);
   if(click&&over)choose(i,true);
  }
  rect(15,h-43,side-30,1,0x354854);
  if(button(16,h-39,41,33,"‹"))scroll=max(0.f,scroll-visible);
  if(button(side-57,h-39,41,33,"›"))scroll+=visible;
  center(side*.5f,h-23,14,choices.empty()?"No matches":integer(int(scroll)+1)+"  –  "+integer(min(int(choices.size()),int(scroll)+visible))+"   /   "+integer(choices.size()),muted);
  tripPreview(rail,proposed,player.mode>=0);
  auto&st=db.stations[selected];auto&deps=rail.departures[selected];
  if(deps.empty()){text(side+24,h-50,18,"No platform service");return;}
  if(departure>=int(deps.size()))departure=0;
  auto ref=deps[departure];auto&svc=rail.services[ref.line];auto&stop=svc.stops[ref.index];
  rect(side,h-96,w-side,96,0x0d1a26,.98f);
  rect(side,h-96,w-side,3,lineColor(svc.line));
  text(side+21,h-66,23,st.en+"   "+st.zh,paper,w-side-468);
  string number=stop.number.empty()?"Platform":("Platform "+stop.number);
  string detail=svc.line+"  /  "+number+"  ·  "+(ref.index+1==int(svc.stops.size())?"Terminus":svc.terminal());
  text(side+21,h-33,16,detail,muted,w-side-467);
  if(button(w-442,h-67,40,41,"‹"))departure=(departure+int(deps.size())-1)%deps.size();
  if(button(w-397,h-67,40,41,"›"))departure=(departure+1)%deps.size();
  if(button(w-346,h-67,85,41,"Exits",false,exitMenu))exitMenu=true;
  if(button(w-255,h-67,98,41,exitChoice.empty()?"Street":"Exit "+exitChoice))action=STREET;
  if(button(w-148,h-67,129,41,"Go to platform",true))action=TRAVEL;
  if(exitMenu){
   const auto&rows=entrances.rows(selected);
   float x=w-392,y=h-103-85-43*ceil(rows.size()/5.f);
   round(x-5,y-4,370,h-y-88,10,0x030b11,.68f);
   round(x,y,360,h-y-96,8,0x152a39);
   text(x+17,y+24,18,st.en+"   /   Exits",paper,294);
   center(x+337,y+24,19,"×");
   if(popupPressed){exitMenu=false;click=true;}
   for(int i=0;i<int(rows.size());i++){
    const auto&e=rows[i];float a=x+14+i%5*67,b=y+48+i/5*43;
    if(button(a,b,62,37,e.label+(e.grade<4?" *":""),false,e.label==exitChoice)){
     exitChoice=e.label;action=STREET;
    }
   }
   text(x+15,h-117,13,"Choose an exit   ·   * Platform walk unverified",muted,329);
   click=false;
  }
 }
 Directory directory;
 DirectoryMap neighbourhood;
 void directoryScreen(){
  auto&d=directory;
  constexpr u32 slate=0x172b3a;
  rect(0,0,w,h,ink);
  float ww=min(w-60,1280.f),hh=min(h-38,799.f),x=(w-ww)*.5f,y=(h-hh)*.5f;
  float list=ww*.385f,left=x+list+21,cw=ww-list-21;
  text(x,y+24,31,"Find a building",paper);
  text(x+221,y+25,20,"樓宇搜尋",amber);
  if(button(x+ww-316,y+3,111,41,"Places"))action=OPENPLACES;
  if(button(x+ww-195,y+3,137,41,"Rail network"))action=OPENMAP;
  if(button(x+ww-48,y+3,48,41,"×"))action=RESUME;
  round(x,y+64,list,47,7,0x243b4c);
  rect(x,y+70,3,35,amber);
  text(x+18,y+87,17,d.query.empty()?"Name, shop, address or ID":d.query,d.query.empty()?muted:paper,list-68);
  if(!d.query.empty()){
   center(x+list-25,y+87,20,"×",paper);
   if(hit(x+list-49,y+64,49,47)){d.query.clear();d.search();}
  }
  int n=int(d.results.size());
  text(x+2,y+136,14,d.query.empty()?"NEARBY":"RESULTS",amber);
  text(x+list-2,y+136,14,(n?integer(d.selection+1):"0")+"   /   "+integer(n),muted,list-101,1);
  if(n==0){
   round(left,y+64,cw,hh-81,9,slate);
   center(left+cw*.5f,y+hh*.44f,27,"No matching buildings");
   center(left+cw*.5f,y+hh*.44f+43,17,"Try a shorter name or remove the street number.",muted,cw-40);
   if(button(left+cw*.5f-83,y+hh*.44f+80,166,43,"Show nearby",true)){d.query.clear();d.search();}
   return;
  }
  float row=(hh-209)/d.page;
  for(int j=0;j<d.page;j++){
   int i=d.top+j;if(i>=n)break;
   auto&item=d.results[i];auto&v=d.rows[item.idx];
   float a=y+155+j*row;
   bool on=d.selection==i,over=hover(x,a,list,row-5);
   round(x,a,list,row-5,6,on?0x2d4556:over?0x233d4e:0x142632);
   if(on)rect(x,a+9,3,row-23,amber);
   text(x+15,a+row*.31f,18,v.name(),on?amber:paper,list-106);
   text(x+list-14,a+row*.31f,14,neighbourhood.distanceText(item.distance),muted,74,1);
   auto*match=d.label(item);
   text(x+15,a+row*.68f,14,match?match->title():v.secondary(),match?mint:muted,list-29);
   if(over&&click)d.selection=i;
  }
  if(button(x,y+hh-43,43,37,"‹"))d.move(-d.page);
  if(button(x+list-43,y+hh-43,43,37,"›"))d.move(d.page);
  center(x+list*.5f,y+hh-24,14,"↑ ↓   Select     ·     Scroll to browse",muted,list-100);
  auto&v=*d.current();
  round(left,y+64,cw,hh-70,9,slate);
  neighbourhood.draw(*this,d,{left+1,y+65},{cw-2,hh-290});
  float base=y+hh-196;
  string title=v.name(),zh="";
  auto pos=v.title.find('|');if(pos!=string::npos)zh=v.title.substr(0,pos);
  string type=d.escalator()?"Walkway":v.id==ozone::tower?"Sky bar":v.cafe?"Café":indoor::useName(v.use);
  text(left+20,base,25,title,paper,cw-194);
  text(left+cw-20,base,15,type,amber,145,1);
  string addr=indoor::english(v.address);
  if(addr==title)addr="";
  text(left+20,base+30,16,zh+(zh.empty()||addr.empty()?"":"   /   ")+addr,muted,cw-44);
  text(left+20,base+61,15,"Building "+to_string(v.id)+"   ·   #"+to_string(d.results[d.selection].idx+1),paper,cw*.50f);
  string plan=d.escalator()?"19 moving sections":v.id==ozone::tower?"Level 118 · Terrace":v.cafe?"Photo reconstruction":v.rooms?integer(v.rooms)+" mapped rooms":"Generated rooms";
  text(left+cw-20,base+61,15,plan,v.cafe||v.rooms?mint:muted,cw*.44f,1);
  const auto&station=db.stations.at(db.nearest(v.p));
  auto*match=d.selected();
  if(match&&match->kind!=Directory::Alternative){
   auto location=d.escalator()?"Walkway":match->kind==Directory::Frontage?"Shopfront":match->kind==Directory::Room?"Mapped room":"Tenant";
   text(left+20,base+96,16,string(location)+"   /   "+match->title(),mint,cw-44);
  }else{
   icon(left+31,base+96,10);text(left+51,base+96,16,station.en+"   "+station.zh+"    ·    "+neighbourhood.distanceText(dist(v.p,station.street)),muted,cw-83);
  }
  float bw=(cw-64)/3;
  if(button(left+20,base+125,bw,44,"Set waypoint"))action=DIRPIN;
  if(button(left+32+bw,base+125,bw,44,"Street"))action=FINDSTREET;
  if(button(left+44+2*bw,base+125,bw,44,d.escalator()?"Ride":"Go inside",true))action=FINDENTRY;
 }
 void placeScreen(){
  rect(0,0,w,h,0x0b1621);
  float usable=min(w-76.f,(h-145.f)*1.59f);
  float x=(w-usable)*.5f,y=(h-usable/1.59f-115.f)*.5f+6;
  text(x,y+21,33,"Explore Hong Kong",paper);
  text(x+270,y+21,21,"香港",amber);
  if(button(x+usable-368,y,149,42,"Buildings   L"))action=OPENFINDER;
  if(button(x+usable-209,y,152,42,"Rail network"))action=OPENMAP;
  if(button(x+usable-46,y,46,42,"×"))action=RESUME;
  float cell=(usable-56.f)/5.f;
  float height=(usable/1.59f-39.f)/4.f;
  for(int j=0;j<int(places.size());j++){
   auto&p=places[j];
   float left=x+(j%5)*(cell+14),top=y+62+(j/5)*(height+13);
   bool over=hover(left,top,cell,height);
   if(over&&click){spot=j;action=VISIT;}
   u32 tint=over?0x34505e:j==spot?0x2a4354:0x172b3a;
   if(j==spot||over)round(left-2,top-2,cell+4,height+4,6,over?paper:amber);
   round(left,top,cell,height,5,tint);
   // Centre-crop each 2:1 picture to the visible card at any UI scale.
   float picture=height-50,aspect=cell/picture;
   vec2 uv=(vec2(j%5,j/5)+.5f)/vec2(5,4);
   vec2 half=vec2(.1f*min(1.f,aspect*.5f),.125f*min(1.f,2.f/aspect))-.0012f;
   m.rect({left+cell*.5f,top+picture*.5f,0},X*cell,-Y*picture,{0xffffff,68,1},uv-half,uv+half);
   float tag=width(p.kind)*13+20;
   round(left+9,top+9,tag,22,4,ink,.88f);center(left+9+tag*.5f,top+20,13,p.kind,paper);
   text(left+11,top+height-32,18,p.name,paper,cell-22);
   text(left+11,top+height-14,13,p.zh,muted,cell-92);
   text(left+cell-10,top+height-14,13,skies[p.weather],j==spot?amber:muted,87,1);
  }
  text(x,y+usable/1.59f+89,15,"Arrow keys to select    /    Enter to visit    /    Esc to return",muted);
  text(x+usable,y+usable/1.59f+89,15,"Seed  "+to_string(seed),amber,185,1);
 }
 void menu(int quality,int weather,bool mutedAudio,int viewMode,float fov,float bob,bool drone,float ratio,bool autoScale,bool automaticDoors,cameraMode::Filter filter,bool operatorView=false,bool passenger=false,string escalator={},bool ferry=false){
  rect(0,0,w,h,0x06121c,.76f);
  float x=w*.5f-391,y=h*.5f-294;
  round(x,y,782,588,13,0x101e29,.98f);rect(x+27,y+87,728,1,0x405057);
  icon(x+51,y+45,23);text(x+91,y+35,30,"Harbour   香港");text(x+92,y+64,14,"HONG KONG    /    WORLD SETTINGS",muted);
  if(button(x+356,y+25,106,40,"Transit   Y"))action=OPENSURFACE;
  if(button(x+474,y+25,141,40,driving?"Park the car":"City map"))action=driving?CALLCAR:OPENATLAS;
  if(button(x+627,y+25,127,40,"Resume",true))action=RESUME;
  text(x+28,y+119,16,operatorView?"DRIVING A SERVICE":ferry?"ON THE FERRY":passenger?"ON BOARD":driving?"McLAREN":"EXPLORATION",amber);
  static vector<pair<string,string>> keys={{"WASD / Mouse","Move / Look"},{"1 / Shift / Q","Walk toggle / Sprint / Boost"},{"Space","Jump"},{"Ctrl or C","Crouch or slide at speed"},{"E","Doors, boarding and lifts"},{"M / K / P / L","Map / MTR / Places / Shops"},{"I / G / J","Floor plan / Guide / Cancel"},{"Z / O","Minimap zoom / Orientation"},{"T","Wait for service / Speed up ride"},{"V","Cycle weather"},{"H / F3","Hide HUD / Performance"},{"F / B","Drone / Camera mode"},{"[   ]   or wheel","Adjust FOV"},{"X / PgUp / PgDn","Sit or stand / Change floor"},{"R / U","Return to street / Call car"}};
  static vector<pair<string,string>> carKeys={{"W / S","Throttle / Brake or reverse"},{"A / D","Steer left / right"},{"Space","Handbrake"},{"C","Chase / Cockpit / Nose"},{"Mouse","Look around"},{"E / U","Park and exit"},{"R","Recover on a clear lane"},{"M / K","City map / Rail network"},{"J","End route"},{"Z / O","Minimap zoom / Orientation"},{"V","Cycle weather"},{"H / F3","Hide HUD / Performance"},{"F / B","Drone (park first) / Lens"},{"[   ]   or wheel","Adjust FOV"},{"N","Toggle sound"}};
  static const vector<pair<string,string>> operatorKeys={
   {"W / S","Throttle / Brake"},{"Space","Handbrake"},{"A / D","Steer a bus manually"},
   {"E","Open or close doors at stop"},{"U","Exit when stationary"},{"R","Recover / Return service"},
   {"C","Chase / Cab / Nose"},{"Mouse","Look around"},{"Y","Transit directions"},
   {"M / K","City map / Rail network"},{"Z / O","Minimap zoom / Orientation"},
   {"V","Cycle weather"},{"H / F3","Hide HUD / Performance"},{"B","Camera mode"},{"N","Toggle sound"}};
  static const vector<pair<string,string>> passengerKeys={
   {"E","Request next stop / Cancel"},{"E at a stop","Leave the vehicle"},
   {"T","Normal speed / 4× speed"},{"C","Front / Side / Chase"},
   {"Mouse","Look around"},{"Y","Transit directions"},{"M / K","City map / Rail network"},
   {"Z / O","Minimap zoom / Orientation"},{"V","Cycle weather"},{"N","Toggle sound"},
   {"H / F3","Hide HUD / Performance"},{"B","Camera mode"},
   {"2","Land transit / Rain focus"}};
  static const vector<pair<string,string>> ferryKeys={
   {"WASD / Mouse","Move on deck / Look"},{"1 / Shift","Walk toggle / Sprint"},
   {"C","Deck / Rail / Wake"},{"X","Sit or stand on deck"},
   {"T","Speed up / Normal speed"},{"E at a pier","Disembark"},
   {"Y","Transit directions"},{"M / K","City map / Rail network"},
   {"Z / O","Minimap zoom / Orientation"},{"V","Cycle weather"},
   {"N","Toggle sound"},{"H / F3","Hide HUD / Performance"},
   {"B","Camera mode"},{"[   ]   or wheel","Adjust FOV"}};
  int row=0;
  auto&instructions=operatorView?operatorKeys:ferry?ferryKeys:passenger?passengerKeys:driving?carKeys:keys;
  for(auto&[key,action]:instructions){
   float v=y+149+row++*22;text(x+29,v,15,key,paper,138);text(x+174,v,15,action,muted,203);
  }
  float a=x+419;rect(x+393,y+112,1,403,0x364853);
  text(a,y+119,16,"WORLD SEED",amber);
  round(a,y+138,201,40,6,editSeed?0x3b5664:0x243541);
  text(a+14,y+158,19,seedInput+(editSeed?"_":""));
  if(hit(a,y+138,201,40)){editSeed=true;seedInput="";}
  if(button(a+210,y+138,116,40,"Regenerate"))action=APPLY;
  text(a,y+205,16,"SKY & WEATHER",amber);
  for(int i=0;i<int(std::size(skies));i++)if(button(a+(i%3)*112.f,y+219+(i/3)*37.f,105,34,skies[i],false,weather==i)){option=i;action=WEATHER;}
  text(a,y+308,16,"QUALITY",amber);
  if(button(a+95,y+295,100,26,"Auto 30",false,autoScale))action=AUTOSCALE;
  if(button(a+201,y+295,125,26,"Scale "+integer(int(ratio*100+.5f))+"%"))action=CYCLESCALE;
  const string levels[]={"Fast","Balanced","High","Ultra"};
  const int widths[]={65,99,69,75};float start=a;
  for(int i=0;i<4;i++){if(button(start,y+325,widths[i],33,levels[i],false,quality==i)){option=i;action=QUALITY;}start+=widths[i]+6;}
  text(a,y+380,16,"VIEWPOINT",amber);
  const char* labels[]={"Eyes","Tape","Body cam","35 mm"};
  const int widthsLens[]={50,53,78,65};
  float xLens=a;
  for(int mode=0;mode<cameraMode::Count;mode++){
   if(button(xLens,y+395,widthsLens[mode],33,labels[mode],false,viewMode==mode&&!drone)){option=mode;action=LENS;}
   xLens+=widthsLens[mode]+5;
  }
  if(button(xLens,y+395,60,33,"Drone",false,drone))action=DRONE;
  if(button(a,y+438,36,32,"−")){option=-4;action=FIELD;}
  center(a+83,y+454,16,"FOV "+integer(int(fov))+"°");
  if(button(a+129,y+438,36,32,"+")){option=4;action=FIELD;}
  if(button(a+177,y+438,150,32,"Sway   "+integer(int(bob*100))+"%"))action=BOB;
  string focus=filter.softness?integer(filter.softness)+"%":"Off";
  string shutter=filter.degrees>0?integer(int(filter.degrees+.5f))+"°":"Off";
  if(button(a,y+481,154,32,"Softness  "+focus))action=SOFTNESS;
  if(button(a+160,y+481,166,32,"Motion blur  "+shutter))action=CAMSHUTTER;
  if(button(x+27,y+481,92,32,mutedAudio?"Sound off":"Sound on"))soundToggle=true;
  if(button(x+125,y+481,117,32,automaticDoors?"Doors  Auto":"Doors  Use"))action=SHOPDOORS;
  if(button(x+248,y+481,52,32,"MTR"))action=OPENMAP;
  if(button(x+306,y+481,63,32,"Places"))action=OPENPLACES;
  if(button(x+491,y+529,254,38,"Mid-Levels   "+escalator))action=HILLSIDE;
  text(x+29,y+541,13,"© OpenStreetMap contributors  /  Lands Department, HKSAR  /  MTR Corporation  /  Wheels",muted,450);
  text(x+29,y+562,13,"Generated scenery and service timings. For exploration only.",muted);
 }
 int option=0;bool soundToggle=false;
 Compass compass;
 bool driving=false;
 template<class Car>void dash(const Car&c){
  float x=touch?(w-231)*.5f:w-255,y=h-123;
  round(x,y,231,99,13,0x08131e,.92f);
  for(int i=0;i<27;i++)rect(x+15+i*7.53f,y+14,5.52f,7,
     c.rpm>float(i)*11800.f/27?(i>23?0xff5842:i>18?amber:mint):0x314453);
  text(x+16,y+55,47,integer(int(abs(c.speed)*3.6f+.5f)),paper,96);
  text(x+101,y+64,15,"km/h",muted);
  round(x+168,y+31,46,43,9,c.gear<0?amber:0xd9e6ef);
  center(x+191,y+52,30,c.gear<0?"R":integer(c.gear),ink);
  text(x+17,y+84,12,"McLAREN     /     "+integer(int(c.rpm/10+.5f)*10)+" rpm",muted,154);
  text(x+190,y+85,12,"GEAR",muted,48,0);
 }
 void hud(City&city,Walker&player,Renderer&r,const Path&guide,string prompt,string under,const Interiors&rooms,int approachStation){
  if(panel==MAP){mapScreen(city,player);return;}
  if(panel==PLACES){placeScreen();return;}
  if(panel==FINDER){directoryScreen();return;}
  if(hidden)return;
  auto&rail=city.rail;
  int station=player.mode>=0?player.mode:approachStation;
  string name;
  if(station>=0){
   auto&s=db.stations[station];name=s.en+"   "+s.zh;
  }else if(!rooms.active()&&rail.riding<0){
   if(driving){
    auto t=road_tunnels::locate(player.p);
    if(t.level(player.p)){
     auto&b=motortrip::choices.at(t.bore->id);
     name=string(b.name)+"   "+b.zh;
    }
   }
   if(name.empty())name=atlas.geo.area(player.p);
   if(name.empty())name="Hong Kong   香港";
  }
  string sub=under;
  if(rail.riding>=0){
   auto&svc=rail.services[rail.riding];auto&tr=rail.onboard;
   int j=tr.next;auto&to=db.stations[svc.stops[j].station];name=to.en+"   "+to.zh;
   sub=svc.line+"    /    "+(tr.stop<0?"Next stop":"At station")+"   "+duration(tr.remaining)+(rail.express?"    ×4":"");
   float left=54,span=w-108;
   round(26,h-98,w-52,78,8,ink,.91f);
   rect(left,h-65,span,4,lineColor(svc.line));
   for(int a=0;a<int(svc.stops.size());a++){
    float x=left+span*float(a)/(svc.stops.size()-1);
    dot({x,h-63},a==j?7:4,a==j?amber:paper);
    if(abs(a-j)<4)center(x,h-42,14,db.stations[svc.stops[a].station].en,a==j?amber:paper,span/(svc.stops.size()-1)-4);
   }
   center(w*.5f,h-82,14,lineNames.at(svc.line)+"   /   "+svc.terminal(),paper);
  }else{
   if(rooms.active()){name=rooms.title();sub=rooms.subtitle();}
   else if(!driving&&!player.flying&&station<0&&player.mode==-3&&choi_hung::onDeck(player.p)){
    // The roof and the two footbridges share a walking layer.
    name="Choi Hung Estate   彩虹邨";sub=skies[r.weather]+"   /   Rooftop courts";
   }
   else if(!driving&&player.mode==-1&&!player.flying&&macchina::forecourt(player.p)){
    name="Macchina    中怡大廈";sub="Shop 4    /    Centre Point    ·    Wan Chai";
   }
   compass.draw(*this,atlas,city,player,r.cam,guide,rooms,driving,now);
   if(!rooms.active()&&player.mode<0&&guide.points.empty()&&!journey.active())compass.directions(*this,atlas,player,r,driving);
  }
  float header=clamp(max(width(name)*22.f,width(sub)*14.f)+82.f,214.f,390.f);
  float x0=touch&&rail.riding<0?252.f:23.f;
  round(x0,23,header,67,8,ink,.84f);rect(x0,33,3,47,amber);
  if(player.mode>=0||rail.riding>=0)icon(x0+30,56,16);
  else{
   dot({x0+28,54},11,amber);dot({x0+28,54},5,ink);
   m.tri({x0+18,58,0},{x0+38,58,0},{x0+28,71,0},{amber,UI,1});dot({x0+28,54},4,ink);
  }
  text(x0+58,45,22,name,paper,header-95);text(x0+58,70,14,sub,muted,header-94);
  if(!player.flying&&!rooms.active())tripStatus(rail,player.mode);
  if(!player.flying&&!driving){dot(vec2(w,h)*.5f,2.4f,ink,.66f);dot(vec2(w,h)*.5f,1.45f,paper,.9f);}
  bool showPlan=player.mode>=0||rooms.active()||approachStation>=0;
  if(!touch&&rail.riding<0&&!driving){
   if(showPlan){
    round(w-542,h-58,135,34,6,ink,.82f);badge(w-531,h-41,"I");text(w-502,h-41,15,"Floor plan",paper,85);
   }
   round(w-399,h-58,374,34,6,ink,.82f);badge(w-389,h-41,"M");text(w-360,h-41,15,"Map");
   badge(w-315,h-41,"K");text(w-286,h-41,15,"MTR");badge(w-239,h-41,"Y");text(w-210,h-41,15,"Transit");badge(w-139,h-41,"Esc");text(w-92,h-41,15,"Controls",paper,62);
  }
  if(!touch&&!prompt.empty()){
   float widthPx=min(w-535.f,width(prompt)*17.f+38);
   // Keep the centred prompt clear of the right-hand key hints on
   // narrow canvases. Use the actual text width, including local names.
   bool crowded=(w-widthPx)*.5f<(showPlan?542.f:399.f)+8.f;
   float y=rail.riding>=0?h-124:driving?h-37:crowded?h-85:h-62;
   round((w-widthPx)*.5f,y-19,widthPx,38,7,ink,.95f);
   center(w*.5f,y,17,prompt,amber,widthPx-16);
  }
  if(!guide.points.empty()){
   auto cues=WalkingCue::find(guide,player.p,r.cam.dir,city.station(station));
   walkingCard(*this,cues,guide,false);
   vec3 last=player.p;float d=0;
   for(size_t j=0;j<guide.points.size();j++){
    auto q=guide.points[j];float l=distance(last,q);
    if(d>50)break;
    int count=max(1,int(l/1.6f));
    for(int k=1;k<=count;k++){
     vec3 pos=mix(last,q,float(k)/count)+Y*.15f;
     vec4 clip=r.cam.vp*vec4(pos-r.cam.eye,1);if(clip.w<.5f)continue;
     vec2 pix=(vec2(clip.x,-clip.y)/clip.w+1.f)*.5f*vec2(w,h);
     float radius=clamp(23.f/clip.w,1.5f,6.f);
     dot(pix,radius+1.6f,ink,.58f,clip.w);dot(pix,radius,mint,.95f,clip.w);
    }last=q;d+=l;
   }
  }
  if(until>now){float a=min(width(toast)*16.f+42,w*.72f);round(w*.5f-a*.5f,32,a,37,8,ink,.92f);center(w*.5f,50,16,toast,paper,a-22);}
  if(debug){
   round(23,100,318,110,6,ink,.87f);
   text(35,119,15,integer(int(fps+.5f))+" FPS    "+integer(r.w)+" × "+integer(r.h)+"   "+integer(r.triangles/1000)+"k triangles",mint);
   text(35,143,14,"HK1980   "+integer(int(835000+player.p.x))+" E    "+integer(int(820000-player.p.z))+" N    "+integer(int(player.p.y))+" m");
   text(35,191,14,string(r.hdr?"HDR":"SDR")+(r.quality&&r.indirect.enabled&&r.cam.interior<.99f?"    GI":"")+"    "+cameraMode::name[r.lens]+"    "+integer(int(r.draws))+" draws",muted);
   text(35,168,14,"Seed "+to_string(seed)+"    "+skies[r.weather]+"    "+integer(int(length(player.v)*3.6f))+" km/h",muted);
  }
 }
};
