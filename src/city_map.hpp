#pragma once
#include "itinerary.hpp"
#include "drive_map.hpp"

struct CityMap{
 using D=Destination;
 chart::Geography geo;
 Guidance nav;
 AtlasTrip trip;
 Itinerary itinerary;
 int layer=-1;
 vec3 heading{};
 bool inBuilding=false,airborne=false;
 const Guidance&shownRoute()const{return itinerary.open()?itinerary.path:nav;}
 const AtlasTrip&shownTrip()const{return itinerary.open()?itinerary.trip:trip;}
 D selected,parked;
 vector<D> results;
 enum Filter{Discover,Metro,Sights,Bookmarks,Drives};
 Filter filter=Discover;
 bool planHere=false;
 bool railLayer=true,paths=true,buildings=true,northUp=false,editing=false,unlocked=false;
 int index=-1,top=0,visible=7;
 vec2 focus{};
 float zoom=.179f,tilt=1,settling=-1;
 string query;
 vec3 here{};
 HarbourProfile*profile=nullptr;
 static constexpr float left=316;
 static constexpr u32 navy=0x0b1925,slate=0x162b3b,silver=0x94afbd,blue=0x67c8f3,coral=0xff746b;
 static string localName(string s){auto i=s.find('|');return i==string::npos?"":s.substr(0,i);}
 static string keys(string s){
  s=Directory::normal(s);
  for(string token:{"STATIONEXIT","EXIT","站出口","出口"}){
   auto i=s.find(token);if(i!=string::npos)s.erase(i,token.size());
  }
  return s;
 }
 static string units(float d){return wayfinding::distanceText(d);}
 static u32 accent(const D&d){
  if(d.rail())return coral;
  if(d.type==D::Car||d.type==D::Drive||d.code=="macchina")return 0xff994c;
  if(d.type==D::Visit){
   if(d.detail=="Trail"||d.detail=="Lookout"||d.detail=="Park"||d.detail=="Pavilion"||d.detail=="Woodland")return 0x7de2a5;
   if(d.detail=="Mall"||d.detail=="Food court")return 0xd8b2fc;
   if(d.detail=="Ride"||d.detail=="Drone"||d.detail=="Night")return blue;
  }
  if(d.type==D::Label)return 0x9cc4d4;
  return amber;
 }
 static D feature(const Feature&f,int index){
  const char*kind[]={"","City","District","Neighbourhood","Quarter","Village","Summit","Beach","Coast","Attraction","Pier","Park","Street"};
  auto p=f.p.front();
  const char*detail=f.sub==12&&p.y>0?"Promenade":kind[min(int(f.sub),12)];
  return {D::Label,quays::mapPoint(p),wayfinding::nameOf(f.name),localName(f.name),detail,index};
 }
 static D address(const Directory&dir,Directory::Result r){
  auto&b=dir.rows.at(r.idx);auto*p=dir.label(r);
  if(p&&p->kind==Directory::Escalator)
   return {D::Building,hillside::start(),p->title(),b.name(),"Moving walkway",r.idx,r.match,to_string(b.id)};
  if(b.id==ozone::tower)return {D::Building,ozone::street(),b.name(),b.secondary(),"Level 118",r.idx,-1,to_string(b.id)};
  auto title=p?indoor::english(p->name):b.name();
  return {D::Building,db.floorPoint(b.p),title,p?b.name():b.secondary(),
    p?p->title():indoor::useName(b.use),r.idx,r.match,to_string(b.id)};
 }
 D saved(int i)const{
  auto&v=profile->saved.at(i);
  D a{D::Saved,v.position,v.title,"","Saved",i};
  if(unlocked)for(int j=0;j<int(motortrip::choices.size());j++){
   auto item=D::drive(j);
   if(dist(a.at,item.at)<1.9f)return item;
  }
  // Preserve direct travel semantics for favourite exits and landmarks.
  for(int j=0;j<int(places.size());j++){
   auto item=D::place(j);
   if(dist(a.at,item.at)<1.9f&&a.title==item.title)return item;
  }
  for(int j=0;j<int(db.stations.size());j++){
   if(dist(db.stations[j].street,a.at)>680)continue;
   if(auto item=D::station(j);dist(a.at,item.at)<1.9f&&a.title==item.title)return item;
   for(auto&e:entrances.rows(j))if(dist(a.at,e.spawn)<1.9f)return D::station(j,&e);
  }
  return a;
 }
 void search(Directory&dir,bool choose=true){
  itinerary.clear();
  struct Rank{float score;D item;};
  string k=keys(query);vector<Rank> list;
  auto row=[&](D d,string alias,float priority){
   float range=dist(d.at,here);
   if(!k.empty()){
    float score=1000;
    for(auto&name:{d.title,d.subtitle,alias}){
     auto s=keys(name);size_t pos=s.find(k);
     if(pos!=string::npos)score=min(score,s==k?0.f:pos==0?25.f:55.f);
    }
    if(score>100)return;
    priority=score+priority*.09f;
   }
   list.push_back({priority+min(range/(k.empty()?1400.f:10000.f),13.f),d});
  };
  if(unlocked&&(filter==Drives||filter==Discover||filter==Sights)){
   for(int j=0;j<int(motortrip::choices.size());j++){
    auto&spec=motortrip::choices[j];
    row(D::drive(j),string("McLaren Drive ")+spec.code+" "+spec.zh+" "+motortrip::overview(j),filter==Drives?float(j*25):30.f);
   }
  }
  if(filter==Bookmarks){
   for(int i=0;i<int(profile->saved.size());i++)row(saved(i),"",i*24.f);
  }else if(filter!=Drives){
   if(filter!=Metro){
    if(parked)row(parked,"car",-2);
    for(int id:{12,14,0,8,1,3,4,11,15,2,5,13,6,7,9,10}){
     auto d=D::place(id);
     row(d,d.code,k.empty()?float(list.size())*1.6f:2.f);
    }
    if(filter==Sights||!k.empty())for(int i:geo.promenades)
     row(feature(geo.names[i],i),"Promenade",7.f);
   }
   if(filter!=Sights){
    for(int j=0;j<int(db.stations.size());j++){
     auto&s=db.stations[j];
     row(D::station(j),s.code,k.empty()?(filter==Metro?0.f:3.f):0.f);
     if(!k.empty()&&k.size()>=2){
      auto name=keys(s.en);
      if(k.find(s.code)!=0&&k.find(name)!=0&&k.find(s.zh)!=0)continue;
      for(auto&e:entrances.rows(j)){
       if(k==s.code||k==name||k==s.zh)break;
       auto d=D::station(j,&e);
       row(d,k.find(s.zh)==0?s.zh+e.label:s.code+e.label,1);
      }
     }
    }
   }
   if(!k.empty()&&filter!=Metro){
    for(int i=0;i<int(geo.names.size());i++){
     auto&f=geo.names[i];
     if(keys(f.name).find(k)==string::npos)continue;
     row(feature(f,i),"",14);
    }
    if(!dir.rows.empty()&&k.size()>=2){
     dir.origin=horiz(here);dir.query=query;dir.search();
     for(size_t i=0;i<dir.results.size()&&i<32;i++)row(address(dir,dir.results[i]),"",11);
    }
   }
  }
  std::stable_sort(list.begin(),list.end(),[](auto&a,auto&b){return a.score<b.score;});
  results.clear();std::set<string>seen;
  for(auto&item:list){
   if(!seen.insert(keys(item.item.title)).second&&item.item.type!=D::Saved&&!item.item.rail())continue;
   results.push_back(std::move(item.item));if(results.size()>=160)break;
  }
  index=-1;top=0;
  if(choose&&!k.empty()){
   if(results.empty())selected={};
   else pick(0);
  }
 }
 void open(HarbourProfile&settings,Directory&dir,vec3 p,bool drive,bool keep=false){
  geo.open();entrances.load();profile=&settings;here=p;unlocked=settings.discovered;
  if(!keep){
   query.clear();filter=Discover;index=-1;top=0;editing=false;
   focus=flat(p);zoom=drive?.48f:.29f;
   selected=nav.goal;
   if(nav.active())frameRoute(1120,700);
  }
  search(dir,false);
 }
 void pick(int id){
  if(results.empty())return;
  index=clamp(id,0,int(results.size())-1);selected=results[index];
  top=clamp(top,index-visible+1,index);top=max(0,top);
  focus=flat(selected.at);
  if(selected.type==D::Drive){frameRoute(1060,683);return;}
  zoom=selected.type==D::Exit?2.45f:selected.type==D::Building?3.6f:selected.rail()?.84f:.76f;
 }
 void clampView(){
  zoom=clamp(zoom,.012f,9.5f);
  focus=clamp(focus,vec2(-34650,-27700),vec2(28600,19600));
 }
 vec2 centre(float w,float h)const{return {(w+left)*.5f-3,h*.48f-(selected?28.f:0.f)};}
 chart::Projection projection(float w,float h)const{
  auto c=centre(w,h);
  chart::Projection v{focus,c,max(c,vec2(w,h)-c),zoom,0,tilt*smoothstep(.48f,1.27f,zoom)};
  v.lo={0,0};v.hi={w,h};return v;
 }
 void magnify(float amount,vec2 at,float w,float h){
  auto point=projection(w,h).world(at);
  zoom*=exp(clamp(amount,-6.f,6.f)*.237f);clampView();
  focus+=point-projection(w,h).world(at);clampView();
 }
 void wheel(float amount,vec2 p,float w,float h){
  if(p.x<left+9){if(itinerary.open()){itinerary.scroll(amount>0?-2:2);return;}top=clamp(top+(amount>0?-2:2),0,max(0,int(results.size())-visible));return;}
  magnify(amount,p,w,h);
 }
 void move(vec2 delta,float w,float h){
  auto v=projection(w,h);focus-=v.world(v.centre+delta)-focus;clampView();
 }
 void directions(const Railway&rail,bool byRail,bool driving,float w,float h){
  if(!selected||airborne)return;
  itinerary.build(nav,rail,layer,here,heading,selected,byRail,driving,inBuilding);
  editing=false;
  if(itinerary.open())frameRoute(w,h);
 }
 void frameRoute(float w,float h){
  const auto&nav=shownRoute();const auto&trip=shownTrip();
  vec2 low=flat(here),high=low;
  auto add=[&](vec2 p){low=min(low,p);high=max(high,p);};
  if(selected.type==D::Drive){
   low=high=flat(selected.at);
   for(auto&s:motortrip::bore(selected.index).sections)add(flat(s.p));
  }else if(nav.active()){
   add(flat(nav.goal.at));
   if(!trip.underway)for(auto&q:nav.path.points)add(flat(q.p));
   trip.bounds(add);
  }else if(selected)add(flat(selected.at));
  focus=(low+high)*.5f;
  zoom=clamp(min((w-left-196)/max(1.f,high.x-low.x),(h-289)/max(1.f,high.y-low.y)),.013f,1.9f);
 }
 // Small line drawings use the same metre-independent UI mesh as text.
 static void glyph(Canvas&c,vec2 p,float size,string code,u32 col){
  float s=size/12.f;
  auto l=[&](float a,float b,float x,float y,float w=1.84f){c.line(p+vec2(a,b)*s,p+vec2(x,y)*s,w*s,col);};
  auto o=[&](float x,float y,float r){c.dot(p+vec2(x,y)*s,r*s,col);};
  auto arc=[&](float x,float y,float r,float a=0,float b=2*PI){
   for(int i=1;i<=16;i++){
    float u=mix(a,b,float(i-1)/16),v=mix(a,b,float(i)/16);
    l(x+r*cos(u),y+r*sin(u),x+r*cos(v),y+r*sin(v),1.6f);
   }
  };
  if(code=="macchina"){
   l(-8,-3,5,-3);l(-7,-3,-5,6);l(4,-3,2,6);l(-5,6,2,6);l(-9,8,7,8);
   l(4,-2,8,-2);l(8,-2,7,2);l(7,2,3,2);l(-4,-6,-3,-9);l(1,-6,2,-9);
  }else if(code=="wheel"||code=="location"||code=="focus"){
   arc(0,0,7);o(0,0,2);
   if(code=="wheel"){
    for(int i=0;i<8;i++){float a=i*PI/4;o(7*cos(a),7*sin(a),1.44f);}
    l(0,0,4,10);l(0,0,-4,10);
   }else for(float j:{-1.f,1.f}){l(j*5,0,j*10,0);l(0,j*5,0,j*10);}
  }else if(code=="save"||code=="saved"){
   for(int i=0;i<10;i++){
    float a=PI*.2f*i,b=a+PI*.2f;
    vec2 a0(sin(a),-cos(a)),a1(sin(b),-cos(b));a0*=i%2?4.6f:9.f;a1*=i%2?9.f:4.6f;
    l(a0.x,a0.y,a1.x,a1.y,1.9f);
    if(code=="saved")c.m.tri({p,0},{p+a0*s,0},{p+a1*s,0},{col,UI,1});
   }
  }else if(code=="zoom"){
   arc(-2,-2,6);l(2,2,9,9,2.4f);
  }else if(code=="car"){
   l(-9,1,-5,-5);l(-5,-5,5,-5);l(5,-5,9,1);l(-9,0,9,0);l(-9,1,-9,6);l(9,1,9,6);l(-9,6,9,6);
   for(float j:{-1.f,1.f}){l(j*7,6,j*7,9,3);o(j*6,3,1.35f);}
  }else if(code=="pin"){
   arc(0,-2,6.6f,PI*.22f,PI*2.78f);o(0,-2,2.1f);l(-5.4f,2,0,9);l(5.4f,2,0,9);
  }else if(code=="bag"||code=="dragon"||code=="mikiki"){
   l(-7,-3,7,-3);l(-7,-3,-8,8);l(7,-3,8,8);l(-8,8,8,8);arc(0,-3,3.8f,PI,2*PI);
  }else if(code=="peak"||code=="braemar"||code=="lugard"||code=="summit"||code=="cecil"||code=="court"){
   l(-10,7,-2,-7);l(-2,-7,7,7);l(1,-1,5,-5);l(5,-5,11,7);l(-10,7,11,7);l(-6,0,-2,2);l(-2,2,1,-1);
  }else if(code=="close"){
   l(-6,-6,6,6);l(-6,6,6,-6);
  }else if(code=="harbour"||code=="clock"){
   for(int j:{-3,3})for(int i=-2;i<2;i++)l(i*4.4f,float(j)+(i%2?2:-1),(i+1)*4.4f,float(j)+(i%2?-1:2));
  }else if(code=="route"){
   arc(-6,5,2.8f);arc(6,-6,2.8f);l(-3,5,5,5);arc(5,2,3,-PI*.5f,PI*.5f);l(5,-1,-5,-1);arc(-5,-3.5,2.5,PI*.5f,PI*1.5f);l(-5,-6,3,-6);
  }else if(code=="north"){c.mark(p,9*s,col,0);}
  else{
   l(-9,8,9,8);l(-7,8,-7,-5);l(-7,-5,2,-9);l(2,-9,2,8);
   l(2,-3,7,-3);l(7,-3,7,8);l(-4,1,-1,1);l(-4,-3,-1,-3);l(-4,5,-1,5);
  }
 }
 static void icon(Canvas&c,vec2 p,float radius,const D&d){
  if(d.rail()){c.icon(p.x,p.y,radius);return;}
  c.dot(p,radius,accent(d));
  glyph(c,p,radius*.79f,(d.type==D::Car||d.type==D::Drive)?"car":d.type==D::Saved?"saved":d.type==D::Pin?"pin":d.code,navy);
 }
 static void beacon(Canvas&c,vec2 p,float r,u32 col){
  c.m.tri({p.x-r*.65f,p.y-1.11f*r,0},{p.x+r*.65f,p.y-1.11f*r,0},{p.x,p.y,0},{col,UI,1});
  c.dot(p-vec2(0,1.65f*r),r,col);c.dot(p-vec2(0,1.65f*r),r*.43f,navy);
 }
 static void user(Canvas&c,vec2 p,float yaw,float now,float size=11){
  c.dot(p,size*(2.25f+sin(now*2)*.31f),mint,.115f);
  c.dot(p,size*1.63f,0x102736);c.dot(p,size*1.46f,paper);c.dot(p,size*1.28f,0x117d77);
  c.mark(p,size,0xffffff,yaw);
 }
 struct Box{vec2 a,b;};
 vector<Box> occupied;
 bool reserve(vec2 a,vec2 b,bool force=false){
  if(!force)for(auto&r:occupied)if(a.x<r.b.x&&b.x>r.a.x&&a.y<r.b.y&&b.y>r.a.y)return false;
  occupied.push_back({a,b});return true;
 }
 static void caption(Canvas&c,vec2 p,string text,float size,u32 color,float limit=220){
  for(auto off:{vec2(-1.3f,-.5f),vec2(1.3f,-.5f),vec2(0,1.45f),vec2(0,-1.45f)})
   c.center(p.x+off.x,p.y+off.y,size,text,0x091b29,limit);
  c.center(p.x,p.y,size,text,color,limit);
 }
 D pointAt(vec2 w)const{
  auto spot=quays::mapPoint(xyz(w));auto pin=D::pin(spot);
  if(zoom<.57f)return pin;
  for(auto&[key,t]:geo.tiles)if(t.touch==geo.frame){
   for(auto&block:t.blocks){
    if(w.x<block.lo.x||w.x>block.hi.x||w.y<block.lo.y||w.y>block.hi.y)continue;
    auto source=db.blocks.load(key);auto&f=source.at(block.index);
    if(!insidePoly(f.p,spot))continue;
    if(f.id==macchina::block)return D::place(12);
    auto name=wayfinding::nameOf(f.name);
    if(name.empty()&&!f.shops.empty())name=wayfinding::nameOf(f.shops.front().name);
    if(name.empty())name="Building "+to_string(f.id);
    return {D::Building,spot,name,localName(f.name),to_string(max(1,int(round(f.b-f.a))))+" m building",-1,-1,to_string(f.id)};
   }
  }
  return pin;
 }
 void tracks(Canvas&c,const chart::Projection&v,const Railway&rail){
  if(railLayer){
   float lineWidth=zoom<.08f?1.85f:zoom<.55f?2.45f:3.26f;
   for(int pass:{0,1})for(auto&s:rail.services){
    if(s.direction!="DT"||s.path.empty())continue;
    vec2 a=v(s.path.front().p);
    for(auto&point:s.path){
     vec2 b=v(point.p);if(distance(a,b)<4.f)continue;
     if(v.hits(a,b,5)){
      float w=lineWidth+(pass?0:2.4f);
      u32 tint=pass?lineColor(s.line):0x0b1c2a;
      float f=shownRoute().active()||zoom>.57f?.53f:.92f;
      c.line(a,b,w,tint,f);
      if(zoom>=.18f)c.dot(b,w*.51f,tint,f);
     }a=b;
    }
   }
  }
 }
 D markers(Canvas&c,const chart::Projection&v,const Railway&rail,float yaw,float now,bool live){
  const auto&nav=shownRoute();const auto&trip=shownTrip();
  if(selected.type==D::Drive)motortrip::overlay(c,v,selected.index,now);
  else{
   if(!trip.underway)chart::route(c,v,nav,now);
   if(nav.active())trip.draw(c,v,here,nav.goal.at);
  }
  occupied.clear();D hovered;
  vec2 me=v(here);
  reserve(me-vec2(16),me+vec2(16));
  if(selected){auto p=v(selected.at);reserve(p-vec2(34,47),p+vec2(34,7),true);}
  auto active=[&](vec2 p){return p.x>left+16&&p.x<c.w-9&&p.y>4&&p.y<c.h-8;};
  auto over=[&](const D&d,vec2 p,float r){
   if(live&&distance(p,c.mouse)<r)hovered=d;
  };
  auto placePin=[&](D d,bool required=false){
   auto p=v(d.at);if(!active(p)||selected.same(d))return;
   float rad=d.type==D::Car?18.f:zoom>.058f?13.f:10.f;
   bool hover=live&&distance(c.mouse,p)<rad+4;
   if(!reserve(p-vec2(rad+3),p+vec2(rad+3),required||hover))return;
   c.dot(p,rad+3.1f,0x04111b);if(hover)c.dot(p,rad+2.6f,paper);
   icon(c,p,rad,d);over(d,p,rad+4);
   if(zoom<.055f&&!required)return;
   float w=min(142.f,width(d.title)*14.4f),y=p.y+rad+12;
   if(reserve({p.x-w*.5f-3,y-9},{p.x+w*.5f+3,y+9}))caption(c,{p.x,y},d.title,14.4f,paper,w);
  };
  if(parked)placePin(parked,true);
  for(int j=0;j<int(profile->saved.size());j++){
   auto&a=profile->saved[j];auto p=v(a.position);
   if(!active(p)||dist(selected.at,a.position)<1.9f)continue;
   c.dot(p,15,0x1d2b31);c.dot(p,12,amber);glyph(c,p,9,"saved",ink);
   reserve(p-vec2(16),p+vec2(16),true);over(saved(j),p,17);
  }
  if(filter!=Metro)for(int j:{12,14,1,8,4,0,13,5,9,10,2,7,3,6,15,11})placePin(D::place(j));
  if(railLayer||filter==Metro)for(int j=0;j<int(db.stations.size());++j){
   auto&s=db.stations[j];auto p=v(s.platform);
   if(!active(p)&&zoom<.53f)continue;
   bool chosen=selected.rail()&&selected.index==j;
   bool hub=s.lines.find(',')!=string::npos;
   float rad=zoom<.061f?(hub?4.8f:3.25f):zoom<.15f?(hub?6.7f:5.2f):9.2f;
   bool hover=live&&distance(p,c.mouse)<max(rad+3,8.f);
   if(active(p)){
    // At a station spawn the player occupies the centre. Retain the
    // station caption and its hit target next to the player arrow.
    bool atPlayer=distance(p,me)<rad+17;
    bool free=reserve(p-vec2(rad+1),p+vec2(rad+1),chosen||hover||hub||atPlayer);
    if(free){
     if(!atPlayer){
      c.dot(p,rad+2.1f,hover?amber:0x09161e);
      if(rad>8)c.icon(p.x,p.y,rad);else{c.dot(p,rad,paper);c.dot(p,rad*.54f,0x182b3a);}
     }
     over(D::station(j),p,max(9.f,rad+4));
     if(zoom>.058f||hub||hover||chosen||atPlayer){
      float a=zoom<.1f?12.5f:14.5f,w=width(s.en)*a;
      const auto root=atPlayer?me:p;
      float r=atPlayer?21.f:rad;
      for(auto off:{vec2(w*.5f+r+6,0),vec2(-w*.5f-r-6,0),vec2(0,-r-15),vec2(0,r+15)}){
       vec2 q=root+off;
       if(q.x-w*.5f<left+9||q.x+w*.5f>c.w-14)continue;
       if(!reserve(q-vec2(w*.5f+3,9),q+vec2(w*.5f+3,9)))continue;
       caption(c,q,s.en,a,hub?paper:0xd9e8ef);
       if(live&&c.hover(q.x-w*.5f,q.y-9,w,18))hovered=D::station(j);break;
      }
     }
    }
   }
   if((zoom>=1.f||(chosen&&zoom>=.42f))&&v.inside(p,zoom*650.f)){
    for(auto&e:entrances.rows(j)){
     auto q=v(e.at);if(!active(q))continue;
     float w=max(22.f,width(e.label)*13+9);
     bool hot=live&&c.hover(q.x-w*.5f,q.y-10,w,20);
     if(!reserve(q-vec2(w*.5f+1,10),q+vec2(w*.5f+1,10),hot))continue;
     c.round(q.x-w*.5f-1,q.y-10,w+2,20,5,hot?amber:0x132732);
     c.round(q.x-w*.5f,q.y-9,w,18,4,hot?amber:0x205689);c.center(q.x,q.y,12.5f,e.label,hot?ink:paper);
     if(hot)hovered=D::station(j,&e);
    }
   }
  }
  // Labels yield to destinations and use the geographic hierarchy at
  // district scale. Streets appear only after zooming into a neighbourhood.
  for(int i=0;i<int(geo.names.size());i++){
   auto&item=geo.names[i];int k=item.sub;
   if(k==12&&(zoom<.37f||item.a*zoom<94))continue;
   if((k==1&&zoom>.039f)||(k==2&&(zoom<.013f||zoom>.61f))||
      (k==3&&(zoom<.049f||zoom>.94f))||(k==4&&zoom<.128f)||(k==5&&zoom<.184f)||
      ((k==6||k==9||k==10)&&zoom<.13f)||(k==7&&zoom<.22f)||(k==8&&zoom<.067f)||
      (k==11&&(zoom<.1f||item.a*zoom<28)))continue;
   auto p=v(item.p.front());if(!active(p))continue;
   bool large=k<4;
   string title=wayfinding::nameOf(item.name);
   if(title.empty()||keys(title)==keys(selected.title))continue;
   if(large)title=upper(title);
   float sz=k==1?24:k==2?17.5f:k==3?15.6f:k==12?13.5f:14;
   float span=width(title)*sz;if(span>221||p.x-span*.5f<left+16||p.x+span*.5f>c.w-7)continue;
   if(!reserve(p-vec2(span*.5f+10,large?14:10),p+vec2(span*.5f+10,large?14:10)))continue;
   u32 color=k==11||k==6?0x88cdb9:k==12?0xacc5d3:k==8?0x6199bc:large?0xc7d5de:0x99b9c9;
   bool hit=live&&c.hover(p.x-span*.5f,p.y-sz*.6f,span,sz*1.2f);
   caption(c,p,title,sz,hit?amber:color);
   if(hit)hovered=feature(item,i);
  }
  if(nav.active()&&selected.type!=D::Drive){
   vec2 p=v(nav.goal.at);
   if(v.inside(p,40)){c.dot(p,10,mint,.22f);c.dot(p,4,mint);beacon(c,p,12,mint);over(nav.goal,p-vec2(0,20),15);}
   if(nav.via){auto q=v(nav.via.at);if(v.inside(q,40))beacon(c,q,11,0xf1d697);}
  }
  if(selected&&(!nav.active()||!nav.goal.same(selected))){
   auto p=v(selected.at);
   if(v.inside(p,30)){
    c.dot(p,17,amber,.14f);c.dot(p,8.5f,amber,.31f);c.dot(p,3.8f,amber);
    beacon(c,p-vec2(0,4),16,amber);
    auto q=p-vec2(0,65);
    float span=clamp(width(selected.title)*16+27,62.f,238.f);
    c.round(q.x-span*.5f,q.y-15,span,30,7,0x0b1821,.96f);
    c.center(q.x,q.y,16,selected.title,amber,span-16);
   }
  }
  if(v.inside(me,22))user(c,me,yaw,now);
  if(hovered&&!selected.same(hovered)){
   float span=clamp(width(hovered.title)*16+36,94.f,243.f);
   float x=clamp(c.mouse.x-span*.5f,left+19,c.w-span-7),y=max(8.f,c.mouse.y-50);
   c.round(x,y,span,31,6,0x040d18,.95f);
   c.center(x+span*.5f,y+15,16,hovered.title,amber,span-17);
  }
  return hovered;
 }
 Action directionsPanel(Canvas&c,const Railway&rail,bool driving,Action act);
 struct Layer{
  vec2 focus{},centre{};float zoom=0,tilt=0;
  bool tracks=false,paths=false,guidance=false;
  u32 block=0;int frame=-1;
 } cached;
 Action draw(Canvas&c,const Railway&rail,float yaw,float now,Directory&dir,bool driving,Renderer*renderer=nullptr){
  const auto&nav=shownRoute();const auto&trip=shownTrip();
  float w=c.w,h=c.h;
  Action act=NONE;
  auto v=projection(w,h);
  u32 selectedBlock=selected.type==D::Building?u32(strtoul(selected.code.c_str(),nullptr,10)):0;
  if(!buildings&&v.zoom>.57f)v.tilt=0;
  bool compatible=renderer&&renderer->atlasReady()&&cached.frame==geo.frame&&
    cached.tracks==railLayer&&cached.paths==paths&&cached.guidance==nav.active()&&cached.block==selectedBlock;
  bool reused=compatible&&cached.focus==focus&&cached.centre==v.centre&&cached.zoom==zoom&&cached.tilt==v.tilt;
  vec2 scale(1),translation(0);
  // Follow the pointer on every frame, reprojecting the previous street
  // layer while the wheel or trackpad is in motion. Fill newly exposed
  // edges with the geographic base image. Rebuild vectors when it settles.
  if(compatible&&!reused&&now<settling){
   auto s=vec2(1,(1.f-.26f*v.tilt)/(1.f-.26f*cached.tilt))*(zoom/cached.zoom);
   auto shift=v(cached.focus)-s*cached.centre;
   if(s.x>.58f&&s.x<1.78f&&length((v(cached.focus)-v.centre)/vec2(w,h))<.32f){
    scale=s;translation=shift;reused=true;
    geo.relief(c,v);renderer->hud(c.m,{w,h});c.m.clear();
   }
  }
  if(!reused){
   geo.streets(c,v,paths,selectedBlock);tracks(c,v,rail);
   if(renderer&&renderer->storeAtlas(c.m,{w,h})){
    cached={focus,v.centre,zoom,v.tilt,railLayer,paths,nav.active(),selectedBlock,geo.frame};reused=true;
   }
  }
  if(reused)renderer->showAtlas(c.m,{w,h},translation,scale);
  bool onMap=!itinerary.open()&&c.mouse.x>left+13&&c.mouse.x<w-73&&c.mouse.y>76&&
    c.mouse.y<(selected.rail()?h-168:selected?h-130:h-55);
  D hover=markers(c,v,rail,yaw,now,onMap);
  if(c.click&&onMap){
   auto p=v.world(c.mouse);
   if(p.x>-34850&&p.x<28600&&p.y>-27750&&p.y<19600){
    selected=hover?hover:pointAt(p);index=-1;editing=false;
   }
  }
  auto plate=[&](float x,float y,float a,float b,float r=11.f){
   c.round(x-2,y+2,a+4,b+4,r+2,0x04111b,.43f);
   c.round(x-1,y-1,a+2,b+2,r+1,0x375261,.86f);
   c.round(x,y,a,b,r,navy,.986f);
  };
  auto button=[&](float x,float y,float a,float b,string title,bool chosen=false,u32 tint=0)->bool{
   bool hot=c.hover(x,y,a,b);
   c.round(x,y,a,b,6,tint?(hot?0xffe399:tint):chosen?0x224c52:hot?0x284152:slate);
   c.center(x+a*.5f,y+b*.5f,15.5f,title,tint?navy:chosen?mint:paper,a-11);
   return hot&&c.click;
  };
  auto tool=[&](float x,float y,string iconOrText,string title,bool chosen=false){
   bool hot=c.hover(x,y,40,40);
   c.round(x,y,40,40,8,hot?0x2a4357:chosen?0x20424b:navy,.97f);
   if(iconOrText.size()>3&&iconOrText!="Walk")glyph(c,{x+20,y+20},13,iconOrText,hot?amber:chosen?mint:paper);
   else c.center(x+20,y+20,iconOrText.size()==1?25:16,iconOrText,chosen?mint:paper,35);
   if(hot&&!title.empty()){
    float span=width(title)*15+21;c.round(x-10-span,y+5,span,30,6,navy);
    c.center(x-10-span*.5f,y+20,15,title,paper);
   }
   return hot&&c.click;
  };
  // Floating tabs leave the map continuous beneath the instruments.
  float leftX=left+22;
  plate(leftX,19,388,43,9);
  c.round(leftX+4,23,84,35,6,0x20414b);
  c.center(leftX+46,40,16,"City",mint);
  if(button(leftX+92,23,108,35,"Rail network"))act=OPENMAP;
  if(button(leftX+204,23,78,35,"Places"))act=OPENPLACES;
  if(button(leftX+286,23,98,35,"Buildings"))act=OPENFINDER;
  if(selected&&selected.type!=D::Drive&&!selected.airborne()&&!airborne){
   plate(leftX+402,19,139,43,9);
   if(button(leftX+406,23,131,35,itinerary.open()?"Back to map":"Directions",true)){
    if(itinerary.open())itinerary.clear();
    else directions(rail,selected.rail()||dist(here,selected.at)>1400.f,driving,w,h);
    return NONE;
   }
  }
  if(selected.rail()||planHere){
   plate(w-175,19,104,43,9);
   if(button(w-171,23,96,35,"Floor plan",true))act=OPENPLAN;
  }
  if(tool(w-58,19,"close","Close   Esc"))act=RESUME;
  if(tool(w-58,84,"+","Zoom in"))magnify(1.75f,v.centre,w,h);
  if(tool(w-58,129,"-","Zoom out"))magnify(-1.75f,v.centre,w,h);
  if(tool(w-58,174,"focus","Recenter   Home"))focus=flat(here),zoom=.97f;
  if(tool(w-58,219,"HK","All Hong Kong"))focus={-4300,-6020},zoom=min((w-left-60)/60200.f,(h-168)/38200.f);
  if(nav.active()&&tool(w-58,264,"route","Fit route"))frameRoute(w,h);
  if(tool(w-58,nav.active()?324:280,tilt>.1f?"3D":"2D","Tilt buildings",tilt>.1f))tilt=tilt>.1f?0.f:1.f;
  if(tool(w-58,nav.active()?369:325,"MTR","Rail lines",railLayer))railLayer=!railLayer;
  if(tool(w-58,nav.active()?414:370,"Walk","Footpaths",paths))paths=!paths;
  float barY=h-(itinerary.open()?139:selected.rail()?181:selected?140:46);
  float unit=1;for(float span:{1,2,5,10,20,50,100,200,500,1000,2000,5000,10000})
   if(span*zoom<122)unit=span;
  float span=unit*zoom;
  c.line({leftX,barY},{leftX+span,barY},2.1f,paper);
  for(float x:{leftX,leftX+span})c.line({x,barY-5},{x,barY+1},2,paper);
  caption(c,{leftX+span*.5f,barY-15},units(unit),13,0xe5f1f3);
  c.dot({w-38,barY-19},20,navy,.93f);glyph(c,{w-38,barY-15},11,"north",paper);
  c.center(w-38,barY-30,10,"N",mint);
  c.text(leftX,h-15,12,"© OpenStreetMap contributors    /    Lands Department, HKSAR    /    MTR",silver,w-left-185);
  if(itinerary.open())return directionsPanel(c,rail,driving,act);
  if(selected){
   float y=h-117,a=w-leftX-18;
   if(selected.rail()){
    // Keep every named exit reachable when adjacent markers overlap
    // (Central J1/J2/J3, for instance), regardless of the current scale.
    int station=selected.index;
    auto&entries=entrances.rows(station);
    float step=min(45.f,(a-76)/max(1,int(entries.size())));
    float b=73+step*entries.size();
    plate(leftX,y-45,b,38,7);
    c.text(leftX+13,y-26,13,"EXITS",silver,49);
    for(size_t j=0;j<entries.size();++j){
     const auto&e=entries[j];float x=leftX+68+step*j;
     if(button(x,y-41,step-4,30,e.label,e.label==selected.code)){
      selected=D::station(station,&e);focus=flat(selected.at);
      zoom=2.45f;index=-1;editing=false;
     }
    }
   }
   plate(leftX,y,a,87);
   icon(c,{leftX+34,y+43},20,selected);
   bool savedNow=profile->index(selected.at)>=0;
   float x=leftX+a-400;
   if(c.hover(x,y+21,39,44))c.round(x,y+21,39,44,7,slate);
   glyph(c,{x+19,y+43},13,savedNow?"saved":"save",savedNow?amber:silver);
   if(c.hit(x,y+21,39,44)){
    profile->toggle(selected.at,selected.title);
    if(filter==Bookmarks)search(dir,false);
   }
   float length=x-leftX-66;
   c.text(leftX+67,y+31,22,selected.title,paper,length);
   string sub=selected.detail+"   ·   "+units(dist(here,selected.at));
   if(selected.type==D::Drive)sub=motortrip::overview(selected.index)+"    ·    "+units(motortrip::bore(selected.index).length);
   else if(nav.active()&&nav.goal.same(selected)&&trip.active()){
    sub=trip.start?"Via "+trip.start.title:"MTR to "+db.stations.at(trip.journey.destination).en;
    if(trip.exit.type==D::Exit)sub+="   ·   Exit "+trip.exit.code;
   }else if(nav.active()&&nav.goal.same(selected)&&nav.connected()&&!nav.via)
    sub=units(nav.remaining)+"   ·   "+wayfinding::timeText(nav.seconds())+(driving?" drive":" walk");
   else if(!selected.subtitle.empty())sub=selected.subtitle+"   ·   "+sub;
   c.text(leftX+67,y+58,14,sub,silver,length);
   bool same=nav.active()&&nav.goal.same(selected);
   bool showMore=selected.rail()||selected.type==D::Building||selected.code=="macchina";
   if(showMore){
    if(button(x+44,y+22,92,44,selected.rail()?"Platform":"Go inside"))act=MAPENTRY;
   }else if(button(x+44,y+22,92,44,"Fit"))frameRoute(w,h);
   if(selected.type==D::Drive){
    if(button(x+141,y+22,119,44,"Reverse trip")){
     selected=D::drive(selected.index^1);frameRoute(w,h);
    }
    if(button(x+265,y+22,122,44,"Start drive",false,amber))act=MAPWARP;
   }else{
   if(button(x+141,y+22,119,44,same?"End route":"Set waypoint",same))act=same?CLEARNAV:SETNAV;
   if(button(x+265,y+22,122,44,selected.type==D::Exit?"Exit "+selected.code:selected.rail()?"Street":"Fast travel",false,amber))act=MAPWARP;
   }
  }else{
   float a=min(406.f,w-leftX-225),x=leftX+(w-leftX-a)*.5f;
   c.round(x,h-71,a,35,7,navy,.94f);
   c.center(x+a*.5f,h-54,14,"Click to drop a pin     ·     Drag to pan     ·     Scroll to zoom",paper,a-18);
  }
  plate(16,16,left-12,h-32,14);
  // A local, editable directory. Exact bilingual matches take precedence.
  float a=left-42,x=31;
  c.dot({x+18,51},18,amber);glyph(c,{x+18,51},15,"pin",navy);
  c.text(x+48,44,24,"Hong Kong   香港",paper,a-54);
  c.text(x+49,65,11.8f,"CITY MAP     /     HK1980",silver);
  bool hovering=c.hover(x,88,a,41);
  if(editing||hovering)c.round(x-1,87,a+2,43,8,editing?mint:silver);
  c.round(x,88,a,41,7,slate);glyph(c,{x+19,108.5f},11,"zoom",silver);
  c.text(x+38,108.5f,16,query.empty()?(editing?"Type a name or station code":"Search places, streets, exits"):query,query.empty()?silver:paper,a-64);
  if(!query.empty())glyph(c,{x+a-18,108},10,"close",silver);
  if(c.click&&hovering){
   editing=true;
   if(c.mouse.x>x+a-32){query.clear();search(dir);selected={};}
  }
  float offset=x;
  const char*labels[]={"All","MTR","Sights","Saved"};
  const int widths[]={50,58,72,76};
  for(int j=0;j<4;j++){
   if(button(offset,139,widths[j],31,labels[j],int(filter)==j)){
    filter=Filter(j);if(!query.empty())selected={};search(dir);editing=false;
    if(filter==Metro)railLayer=true;
   }
   offset+=widths[j]+6;
  }
  c.text(x+1,194,12,query.empty()?filter==Drives?"HARBOUR DRIVES":filter==Bookmarks?"SAVED PINS":filter==Metro?"STATIONS BY DISTANCE":filter==Sights?"HIGHLIGHTS":"EXPLORE":"SEARCH RESULTS",mint,a-99);
  c.text(x+a-3,194,12,results.empty()?"0":to_string(top+1)+" – "+to_string(min(top+visible,int(results.size())))+"  /  "+to_string(results.size()),silver,93,1);
  visible=max(1,int((h-343)/53));top=clamp(top,0,max(0,int(results.size())-visible));
  for(int j=top;j<int(results.size())&&j<top+visible;j++){
   auto&item=results[j];float y=210+(j-top)*53.f;
   bool hot=c.hover(x-5,y,a+6,50);
   if(hot||selected.same(item))c.round(x-6,y,a+10,50,7,hot?0x284252:0x1b3544);
   icon(c,{x+14,y+25},12.5f,item);
   bool chosen=selected.same(item);
   c.text(x+38,y+16,16.3f,item.title,chosen?amber:paper,a-99);
   string detail=item.detail+(item.subtitle.empty()?"":"   ·   "+item.subtitle);
   c.text(x+38,y+36,13,detail,silver,a-47);
   c.text(x+a-3,y+17,12.5,units(dist(item.at,here)),chosen?amber:silver,57,1);
   if(c.click&&hot){pick(j);editing=false;}
  }
  if(results.empty()){
   glyph(c,{x+a*.5f,256},19,filter==Bookmarks?"save":"zoom",silver);
   c.center(x+a*.5f,292,17,filter==Bookmarks?"No saved pins":"No matching places",paper);
   c.center(x+a*.5f,318,14,filter==Bookmarks?"Use the star beside a destination.":"Try a building or shop search below.",silver,a);
  }
  if(int(results.size())>visible){
   float b=visible*53.f;
   c.rect(left-3,211+top*b/results.size(),2,b*visible/results.size(),0x608896,.9f);
  }
  c.rect(x,h-128,a,1,0x2e414e);
  if(button(x,h-116,a-105,35,query.empty()?"Buildings & shops":"Search “"+query+"”"))act=MAPFIND;
  if(button(x+a-99,h-116,99,35,"Transit"))act=OPENSURFACE;
  if(unlocked&&button(x+a-109,h-74,109,43,"Drives",filter==Drives)){
   query.clear();filter=Drives;editing=false;search(dir,false);pick(0);frameRoute(w,h);
  }
  if(button(x,h-74,unlocked?a-115:a,43,driving?"Park McLaren":unlocked?"Call McLaren   U":"Discover McLaren at Macchina",unlocked)){
   if(unlocked)act=CALLCAR;
   else selected=D::place(12),focus=flat(selected.at),zoom=2.2f,index=-1;
  }
  return act;
 }
};

#include "itinerary_draw.hpp"
