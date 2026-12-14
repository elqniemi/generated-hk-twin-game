#pragma once
#include "surface_directions.hpp"

// Canvas and Action are shared with the existing MTR and street maps.
namespace surface {
inline u32 colour(Kind k){
 const u32 swatch[]={0x77decd,0xffac66,0xa7df83,0x92c4ff,0x6fdcff};
 return swatch[int(k)];
}
inline string concise(string text){
 for(string suffix:{" Bus Terminus"," Terminus"," Station"}){
  if(text.size()>suffix.size()&&text.compare(text.size()-suffix.size(),suffix.size(),suffix)==0)
    return text.substr(0,text.size()-suffix.size());
 }
 return text;
}
inline string direction(const Route&line){
 return concise(line.destination)+(line.reverse<0?" loop":"");
}
struct Planner{
 int route=0,from=0,to=1,top=0,firstRoute=0,visible=9,serviceRows=8;
 bool choosingTo=false;
 Connection connection;
 string query;
 bool finding=false;
 int cursor=0;
 vector<Call> hits;
 void search(){
  hits.clear();cursor=firstRoute=0;
  auto key=Directory::normal(query);
  if(key.empty())return;
  // A pickup can come from either direction. A drop-off must lie
  // downstream on the chosen service, including on circular routes.
  for(int id=0;id<int(routes.size());id++){
   auto&item=routes[id];
   if(choosingTo?id!=route:item.kind!=line().kind)continue;
   if(!choosingTo&&Directory::normal(item.code).find(key)==0){
    hits.push_back({id,0});continue;
   }
   for(int j=choosingTo?from+1:0;j<int(item.stops.size())-(choosingTo?0:1);j++){
    auto&stop=item.stops[j];
    if(Directory::normal(stop.name).find(key)!=string::npos||stop.zh.find(key)!=string::npos)
     hits.push_back({id,j});
   }
  }
 }
 void endSearch(){
  if(!finding)return;
  finding=false;query.clear();hits.clear();cursor=0;reveal();
#ifdef __EMSCRIPTEN__
  EM_ASM({if(Module['clearTransitSearch'])Module['clearTransitSearch']();});
#endif
 }
 void chooseHit(int index){
  if(index<0||index>=int(hits.size()))return;
  auto call=hits[index];endSearch();
  if(choosingTo){to=call.stop;reveal();}
  else select(call.route,call.stop);
 }
 void moveHit(int delta){
  if(hits.empty())return;
  cursor=clamp(cursor+delta,0,int(hits.size())-1);
  firstRoute=clamp(firstRoute,cursor-serviceRows+1,cursor);
 }
 void toggleEnd(bool exit){
  choosingTo=exit;reveal();if(finding)search();
 }
 bool linked()const{return connection.matches(route,from,to);}
 void propose(const Connection&offer){
  connection=offer;select(offer.route,offer.from,offer.to);
 }
 static constexpr float left=283,right=297,header=76,footer=115;
 const Route& line()const{return routes.at(route);}
 Call boarding()const{return {route,from};}
 vector<int> services()const{
  vector<int> list;
  for(int i=0;i<int(routes.size());i++)if(routes[i].kind==line().kind&&
     (routes[i].reverse<0||i<routes[i].reverse))list.push_back(i);
  return list;
 }
 int row(const vector<int>&list)const{
  for(int i=0;i<int(list.size());i++)if(list[i]==route||list[i]==line().reverse)return i;
  return 0;
 }
 void reveal(){
  top=clamp((choosingTo?to:from)-visible/2,0,max(0,int(line().stops.size())-visible));
  auto list=services();
  firstRoute=clamp(row(list)-serviceRows/2,0,max(0,int(list.size())-serviceRows));
 }
 void select(int i,int stop=0,int dest=-1){
  endSearch();route=i;int n=int(line().stops.size());
  from=clamp(stop,0,n-2);to=dest>from&&dest<n?dest:n-1;
  choosingTo=false;reveal();
 }
 void switchMode(int kind){
  for(int i=0;i<int(routes.size());i++)if(int(routes[i].kind)==kind){select(i);return;}
 }
 void nearMe(vec3 p,float time){
  auto call=nearby(p,time,1.e5f,{},int(line().kind));if(call.valid())select(call.route,call.stop);
 }
 void reverse(){
  int rev=line().reverse;if(rev<0)return;
  auto&ret=routes[rev];
  auto nearest=[&](vec3 p,int start,int end){
   float best=1.e7f;int result=start;
   for(int i=start;i<=end;i++){
    float d=distance(ret.stops[i].p,p);if(d<best)best=d,result=i;
   }
   return result;
  };
  int n=int(ret.stops.size());
  int start=to+1==int(line().stops.size())?0:nearest(line().stops[to].p,0,n-2);
  int end=from==0?n-1:nearest(line().stops[from].p,start+1,n-1);
  select(rev,start,end);
 }
 void pick(int stop){
  int n=int(line().stops.size());
  if(choosingTo){
   if(stop<=from)return;
   to=stop;
  }else{
   if(stop>=n-1)return;
   from=stop;if(to<=from)to=n-1;
  }
 }
 void move(int delta){
  if(choosingTo)to=clamp(to+delta,from+1,int(line().stops.size())-1);
  else pick(clamp(from+delta,0,int(line().stops.size())-2));
  reveal();
 }
 void change(int delta){
  auto list=services();
  select(list[(row(list)+delta+int(list.size()))%list.size()]);
 }
 void scroll(float delta,bool leftPanel){
  int d=delta>0?-2:2;
  if(leftPanel){
   int rows=finding&&!query.empty()?int(hits.size()):int(services().size());
   firstRoute=clamp(firstRoute+d,0,max(0,rows-serviceRows));
  }
  else top=clamp(top+d,0,max(0,int(line().stops.size())-visible));
 }
 void diagram(Canvas&c,chart::Geography&geo,vec3 here,float clock){
  auto&l=line();
  vec2 low(left,header),high(c.w-right,c.h-footer);
  auto span=high-low;
  auto boundsLow=l.low,boundsHigh=l.high;
  if(linked())for(auto*leg:{&connection.approach,&connection.onward})for(auto p:leg->points){
   boundsLow=min(boundsLow,flat(p));boundsHigh=max(boundsHigh,flat(p));
  }
  float zoom=min((span.x-104)/max(boundsHigh.x-boundsLow.x,1.f),(span.y-178)/max(boundsHigh.y-boundsLow.y,1.f));
  chart::Projection v((boundsHigh+boundsLow)*.5f,(low+high)*.5f+vec2(0,8),span*.5f,clamp(zoom,.005f,.28f));
  geo.open();geo.streets(c,v,false);
  c.rect(left,header,span.x,span.y,0x03121f,.31f);
  // Scatter only the major place labels, leaving the route and endpoints
  // legible even when several stations share the same neighbourhood.
  vector<vec2> shown;
  for(auto&f:geo.names){
   if(f.sub<2||f.sub>4||f.p.empty())continue;
   vec2 p=v(f.p.front());
   if(p.x<low.x+62||p.x>high.x-62||p.y<low.y+84||p.y>high.y-65)continue;
   if(std::any_of(shown.begin(),shown.end(),[&](vec2 q){return abs(q.x-p.x)<120&&abs(q.y-p.y)<35;}))continue;
   if(std::any_of(l.stops.begin(),l.stops.end(),[&](auto&stop){return distance(v(stop.p),p)<36;}))continue;
   c.center(p.x,p.y,13,wayfinding::nameOf(f.name),0x9ab3c5,110);shown.push_back(p);
  }
  auto paint=[&](int a,int b,float size,u32 color){
   vec2 p=v(l.path[a]);
   for(int i=a+1;i<=b;i++){
    auto q=v(l.path[i]);if(i!=b&&distance(p,q)<2.1f)continue;
    c.line(p,q,size,color);c.dot(q,size*.5f,color);p=q;
   }
  };
  auto&a=l.stops[from];auto&b=l.stops[to];auto tint=colour(l.kind);
  paint(0,int(l.path.size())-1,8.5f,0x0b1621);
  paint(0,int(l.path.size())-1,4.6f,0x59707b);
  paint(a.point,b.point,5.5f,tint);
  if(linked()){
   for(auto*leg:{&connection.approach,&connection.onward}){
    for(size_t j=1;j<leg->points.size();j++){
     auto p=v(leg->points[j-1]),q=v(leg->points[j]);
     if(distance(p,q)<.08f)continue;
     c.line(p,q,4.4f,ink);c.line(p,q,2.4f,paper);
    }
   }
   auto point=v(connection.goal.at);
   c.dot(point,8,ink);c.dot(point,5.7f,amber);c.dot(point,2.7f,ink);
  }
  for(float s=a.s+45/v.zoom;s<b.s-24/v.zoom;s+=91/v.zoom){
   auto p=v(l.pos(s));auto yaw=yawOf(l.dir(s));c.mark(p,5.5f,ink,yaw);
  }
  int hover=-1;float best=12;
  for(int j=0;j<int(l.stops.size());j++){
   auto p=v(l.stops[j].p);
   bool key=j==from||j==to;
   float gap=distance(c.mouse,p);
   if(gap<best){best=gap;hover=j;}
   c.dot(p,key?8.8f:4.7f,ink);
   c.dot(p,key?6.6f:2.7f,j==from?mint:j==to?amber:j<from||j>to?muted:paper);
  }
  l.runs(clock,[&](float start,State state){
   auto point=v(l.pos(state.s));auto yaw=yawOf(l.dir(state.s));
   c.dot(point,8.8f,ink);c.mark(point,6.6f,paper,yaw);
  });
  auto labelAt=[&](int j,bool above){
   auto p=v(l.stops[j].p);
   auto text=concise(l.stops[j].name);
   float w=clamp(width(text)*14+20,66.f,min(span.x-12,203.f));
   auto x=clamp(p.x-w*.5f,low.x+5,high.x-w-5),y=p.y+(above?-39.f:13.f);
   c.round(x,y,w,26,6,0x07121e,.97f);
   c.center(x+w*.5f,y+13,14,text,j==from?mint:j==to?amber:paper,w-12);
  };
  labelAt(from,true);labelAt(to,false);
  if(hover>=0){if(hover!=from&&hover!=to)labelAt(hover,true);if(c.click){endSearch();pick(hover);reveal();}}
  auto p=v(here);
  if(v.inside(p,-15)){c.dot(p,7,ink);c.dot(p,5,paper);c.dot(p,3,0x318cff);}
  c.round(left+15,header+13,span.x-30,44,7,ink,.91f);
  c.text(left+31,header+35,16,l.code+"    →    "+direction(l),paper,span.x-174);
  if(l.reverse>=0){
   if(c.button(high.x-119,header+18,98,34,"Reverse"))reverse();
  }else c.text(high.x-30,header+35,13,"CIRCULAR",mint,90,1);
  c.round(left+15,high.y-47,span.x-30,32,6,ink,.92f);
  c.mark({left+33,high.y-31},5.7f,paper,.76f);
  c.text(left+48,high.y-31,13,"In service",muted,80);
  c.dot({left+145,high.y-31},4.6f,mint);c.text(left+157,high.y-31,13,"Board",muted,64);
  c.dot({left+222,high.y-31},4.6f,amber);c.text(left+234,high.y-31,13,"Exit",muted,50);
  c.text(high.x-27,high.y-31,13,CityMap::units(l.length),paper,max(10.f,span.x-305),1);
 }
 Action draw(Canvas&c,chart::Geography&geo,vec3 here,float time){
  float w=c.w,h=c.h,rightX=w-right,bottom=h-footer;
  visible=max(1,int((bottom-header-115)/39));
  serviceRows=max(1,int((bottom-header-104)/54));
  diagram(c,geo,here,time);
  // Mode tabs, line index, and a scrollable stop board sit over the map.
  c.rect(0,0,w,header,0x0b1925);c.rect(0,header,left,bottom-header,0x10232f);
  c.rect(rightX,header,right,bottom-header,0x10232f);
  c.rect(0,header-1,w,1,0x324855);
  c.text(21,29,25,"Transit",paper);
  c.text(22,53,13,"HONG KONG    /    香港",muted);
  float tab=(w-292)/5;
  for(int i=0;i<5;i++){
   float x=173+tab*i;auto k=Kind(i);
   bool on=k==line().kind,hot=c.hover(x,9,tab-5,58);
   if(on||hot)c.round(x,9,tab-5,58,8,on?0x28414f:0x1d3443);
   c.dot({x+17,30},4.6f,colour(k));
   c.text(x+30,30,17,mode(k),on?paper:muted,tab-40);
   static const char*names[]={"香港電車","輕鐵","專綫小巴","雙層巴士","渡輪"};
   c.text(x+30,51,13,names[i],on?colour(k):muted,tab-40);
   if(on)c.rect(x+10,header-3,tab-25,3,colour(k));
   if(c.click&&hot)switchMode(i);
  }
  if(c.button(w-98,19,78,38,connection?"Map":c.touch?"Back":"Esc")){
   if(finding)endSearch();
   else return RESUME;
  }
  if(c.touch){
   c.text(20,header+29,13,finding?"SEARCH RESULTS":"SERVICES",mint,137);
  }else{
   bool hot=c.hover(15,header+11,144,34);
   if(finding)c.round(14,header+10,146,36,7,mint);
   c.round(15,header+11,144,34,6,hot?0x304958:0x1d3443);
   c.text(25,header+28,14,query.empty()?(choosingTo?"Find exit stop":"Stop or line"):query,query.empty()?muted:paper,103);
   c.center(143,header+28,15,finding?"×":"F",finding?mint:muted,15);
   if(c.click&&hot){
    if(finding&&c.mouse.x>129)endSearch();
    else finding=true;
   }
  }
  if(c.button(left-116,header+12,97,32,"Near me"))nearMe(here,time);
  auto list=services();
  bool filter=finding&&!query.empty();
  int rows=filter?int(hits.size()):int(list.size());
  firstRoute=clamp(firstRoute,0,max(0,rows-serviceRows));
  if(!rows){
   c.center(left*.5f,header+94,17,"No matching stops",paper,left-34);
   c.center(left*.5f,header+122,14,choosingTo?"Try a later stop on this line":"Try another line or mode",muted,left-28);
  }
  for(int i=firstRoute;i<min(firstRoute+serviceRows,rows);i++){
   float y=header+55+(i-firstRoute)*54;
   bool selected=filter?i==cursor:route==list[i]||line().reverse==list[i];
   auto&item=filter?hits[i].line():routes[selected?route:list[i]];
   bool hot=c.hover(10,y,left-20,50);
   if(selected||hot)c.round(10,y,left-20,50,6,selected?0x264452:0x1e3544);
   if(selected)c.rect(10,y+6,3,38,colour(item.kind));
   c.round(22,y+12,51,26,6,selected?colour(item.kind):0x304958);
   c.center(47.5f,y+25,14.4f,item.code,selected?ink:paper,46);
   string end=concise(item.destination);
   if(item.reverse<0)end=item.kind==Kind::LightRail?"Tin Shui Wai loop":"Sai Wan loop";
   c.text(83,y+16,14,filter?hits[i].platform().name:concise(item.origin),muted,left-102);
   auto detail=filter&&choosingTo?hits[i].platform().zh:"→  "+end;
   c.text(83,y+35,16,detail,selected?paper:0xc2d5dd,left-102);
   if(hot&&c.click){
    if(filter)chooseHit(i);else select(selected?route:list[i]);
    break;
   }
  }
  auto pages=[&](float x,float a,int n,int&first,int rows){
   c.center(x+a*.5f,bottom-26,13,to_string(first+1)+" – "+to_string(min(first+rows,n))+"  /  "+to_string(n),muted);
   if(n>rows){
    if(c.button(x,bottom-43,46,32,"↑"))first=max(0,first-rows);
    if(c.button(x+a-46,bottom-43,46,32,"↓"))first=min(n-rows,first+rows);
   }
  };
  if(rows){
   pages(20,left-40,rows,firstRoute,serviceRows);
   if(filter)cursor=clamp(cursor,firstRoute,min(firstRoute+serviceRows,rows)-1);
  }
  auto&l=line();
  auto tint=colour(l.kind);
  int n=int(l.stops.size());
  if(c.button(rightX+15,header+14,129,34,"Board here",false,!choosingTo))toggleEnd(false);
  if(c.button(rightX+151,header+14,130,34,"Get off",false,choosingTo))toggleEnd(true);
  top=clamp(top,0,max(0,n-visible));
  for(int j=top;j<min(n,top+visible);j++){
   float y=header+60+(j-top)*39;
   auto&s=l.stops[j];
   bool possible=choosingTo?j>from:j!=n-1,active=from==j||to==j;
   bool over=possible&&c.hover(rightX+9,y,right-19,38);
   if(over||active)c.round(rightX+9,y,right-19,38,5,over?0x2a4554:0x213a49);
   auto paint=j==from?mint:j==to?amber:possible?paper:0x7d919e;
   if(j+1<n)c.rect(rightX+25,y+19,2,39,j>=from&&j<to?tint:0x456272);
   c.dot({rightX+26,y+19},active?6.8f:5.1f,ink);
   c.dot({rightX+26,y+19},active?5.1f:3.1f,active?paint:tint);
   c.text(rightX+41,y+19,15,s.name,paint,right-119);
   if(j>=from){
    string value=j==from?"Board":"+"+duration(s.arrival-l.stops[from].departure);
    c.text(w-19,y+19,13,value,active?paint:muted,59,1);
   }
   if(c.click&&over){endSearch();pick(j);}
  }
  pages(rightX+18,right-36,n,top,visible);
  c.rect(0,bottom,w,footer,0x081722);c.rect(0,bottom,w,1,0x36505d);
  auto&a=l.stops[from];auto&b=l.stops[to];
  auto wait=l.wait(from,time);
  string due=boarding().open(time)?"Boarding":wait<1?"Arriving":duration(wait);
  c.text(21,bottom+24,13,"SIMULATED ARRIVALS    /    MINS",tint,209);
  c.text(21,bottom+55,24,due,paper,114);
  c.text(145,bottom+56,17,duration(wait+l.interval),muted,75);
  c.rect(239,bottom+18,1,57,0x345060);
  float action=w-419;
  c.text(261,bottom+(linked()?20:30),18,a.name+"  →  "+b.name,paper,action-276);
  auto ride=to_string(to-from)+(to-from==1?" stop":" stops")+"    ·    "+duration(b.arrival-a.departure)+" ride";
  if(l.kind==Kind::Ferry)ride=string(ferry::spec(l.crossing).name)+"    ·    "+duration(b.arrival-a.departure);
  if(linked()){
   c.text(261,bottom+44,14,"Walk "+CityMap::units(connection.approach.metres)+"    ·    "+ride,muted,action-276);
   c.text(261,bottom+67,14,"Walk "+CityMap::units(connection.onward.metres)+" to "+connection.goal.title,amber,action-276);
  }else c.text(261,bottom+58,14,CityMap::units(b.s-a.s)+"    ·    "+ride,muted,action-276);
  c.text(21,h-16,12,"© OpenStreetMap contributors    /    Lands & Transport Departments, HKSAR    /    MTR",muted,w-468);
  c.text(w-20,h-16,12,c.touch?"Choose stops on the map or in the list":finding?"↑ ↓  Match       Enter  Select       Esc  Clear search":"← →  Route       ↑ ↓  Stop       Tab  Board / exit       R  Reverse       Enter  Ride",muted,423,1);
  if(c.button(action,bottom+20,85,49,linked()?"Guide":"Walk"))return WALKSURFACE;
  if(c.button(action+92,bottom+20,103,49,l.kind==Kind::Ferry?"Visit pier":"Visit stop"))return VISITSURFACE;
  if(l.kind==Kind::Ferry){
   if(c.button(action+202,bottom+20,90,49,"Reverse")){reverse();return NONE;}
  }else if(c.button(action+202,bottom+20,90,49,"Drive"))return DRIVESURFACE;
  if(c.button(action+299,bottom+20,100,49,"Ride now",true))return RIDESURFACE;
  return NONE;
 }
};
}
