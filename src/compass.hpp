#pragma once
#include "floor_drawing.hpp"
#include "surface_transit.hpp"

// Clip the local geometry on the GPU, including the ends of wide roads
// and building tops. The player ring and cardinal marks stay razor sharp.
struct Compass{
 FloorDrawing floors;
 int range=1,service=-1;float travelled=0;
 string road;
 void draw(Canvas&c,CityMap&map,City&city,const Walker&player,const Camera&cam,
           const Path&guide,const Interiors&rooms,bool driving,float now){
  const vec2 p(128,c.touch?128.f:c.h-132);
  bool indoors=rooms.active()||player.mode>=0;
  float yaw=map.northUp?0:yawOf(cam.dir);
  float zoom=rooms.active()?5.6f:player.mode>=0?3.75f:driving?.72f:player.flying?.5f:1.04f;
  zoom*=range==0?.58f:range==2?1.77f:1.f;
  if(driving)zoom*=mix(1.f,.56f,smoothstep(12.f,37.f,length(player.v)));
  chart::Projection proj(flat(player.p),p,{98,98},zoom,yaw,0,true);
  auto stroke=[&](vec3 a,vec3 b,float w,u32 color,float alpha=1.f){
   auto l=proj(a),r=proj(b);if(proj.hits(l,r,w))c.line(l,r,w,color,alpha);
  };
  c.dot(p,108,0x030916,.48f);c.dot(p,105,0x091725,.94f);
  c.dot(p,98.5f,0x5a7987);c.dot(p,97.f,0x132331);
  size_t first=c.m.v.size();
  road.clear();
  if(rooms.active()){
   auto&plan=rooms.plan;
   floors.room(plan);floors.draw(c,proj,player.p.y);
   vec2 previousGate(-100,-100);
   auto gate=[&](const indoor::Gate&g,string title,u32 col){
    if(!g.valid)return;auto q=proj(g.p);
    if(distance(q,p)>85)q=p+normalize(q-p)*85.f;
    if(distance(previousGate,q)<21){
     vec2 along=normalize(previousGate-p+vec2(.01f,.01f));
     vec2 side(-along.y,along.x);
     q=previousGate+side*(dot(q-previousGate,side)<0?-21.f:21.f);
    }
    previousGate=q;
    c.dot(q,10,ink);c.dot(q,8,col);c.center(q.x,q.y,12,title,ink);
   };
   gate(plan.exit,"E",mint);gate(plan.lift,"L",amber);road=indoor::floorName(plan.level);
  }else if(auto*m=city.station(player.mode)){
   floors.metro(*m);floors.draw(c,proj,player.p.y);
   for(auto&door:m->doorways)if(abs(door.p.y-player.p.y)<1.87f){
    auto q=proj(door.p);if(distance(p,q)>85)continue;
    c.round(q.x-11,q.y-8,22,16,3,0x28659c);c.center(q.x,q.y,11,door.label,paper,20);
   }
   float nearest=1e7f;string title;
   vector<vec2> shown;
   for(auto&stop:m->survey.boards)if(abs(stop.pad.y-player.p.y)<1.17f){
    float gap=dist(stop.pad,player.p);
    if(gap<nearest){nearest=gap;title=stop.line+"    /    Platform "+stop.number;}
    auto q=proj(stop.pad);if(distance(p,q)>88)continue;
    if(distance(p,q)<21){
     vec2 offset=proj(stop.track)-q;
     if(length(offset)>.05f)q=p+normalize(offset)*24.f;
    }
    if(std::any_of(shown.begin(),shown.end(),[&](vec2 v){return distance(q,v)<14;}))continue;
    shown.push_back(q);
    c.dot(q,10,ink);c.dot(q,8.5f,lineColor(stop.line));c.center(q.x,q.y,12,stop.number,paper,14);
   }
   road=nearest<26?title:m->s.en+"    /    MTR";
  }else{
   auto tunnel=driving?road_tunnels::locate(player.p):road_tunnels::Position{};
   if(tunnel.level(player.p)&&tunnel.depth()>0){
    // Suppress unrelated streets above a covered motorway. Paint the
    // carriageway at its own elevation, with the lane separators in scale.
    auto&b=*tunnel.bore;
    for(size_t j=1;j<b.sections.size();j++){
     auto&a=b.sections[j-1];auto&d=b.sections[j];
     if(!proj.hits(proj(a.p),proj(d.p),16))continue;
     vec2 lo=proj(a.point(-b.half)),hi=proj(a.point(b.half));
     vec2 next=proj(d.point(-b.half)),far=proj(d.point(b.half));
     c.m.quad({lo,0},{hi,0},{far,0},{next,0},{0x405969,UI,1});
     c.line(lo,next,1.7f,amber);c.line(hi,far,1.7f,amber);
     for(int lane=1;lane<b.lanes;lane++){
      float x=(lane-b.lanes*.5f)*3.44f;
      stroke(a.point(x),d.point(x),.87f,0x9ab3bd);
     }
    }
    float bearing=yawOf(b.direction(tunnel.s))-yaw;
    for(float side:{-1.f,1.f}){
     vec2 q=proj(b.sample(tunnel.s+side*58.f/zoom).p);
     if(distance(q,p)>35)c.mark(q,6.1f,0x6ba4b5,bearing);
    }
    road=CityMap::units(b.exit-tunnel.s)+" to tunnel exit";
   }else{
    map.geo.streets(c,proj,!driving&&map.paths);road=map.geo.nearest(player.p);
    for(auto&m:city.stations)for(auto&t:m->doorways){
     auto q=proj(t.p);if(distance(p,q)>92)continue;
     c.icon(q.x,q.y,6.9f);
     if(distance(p,q)<75&&zoom>.86f)c.center(q.x,q.y-12,11.8f,t.label,paper,24);
    }
    if(map.profile)for(auto&item:map.profile->saved){
     auto q=proj(item.position);if(distance(q,p)<93)CityMap::glyph(c,q,8.5f,"saved",amber);
    }
    for(int i=0;i<int(places.size());i++)if(places[i].code!="train"){
     auto d=Destination::place(i);auto q=proj(d.at);
     if(distance(p,q)>88||distance(p,q)<18)continue;
     CityMap::icon(c,q,9.3f,d);
    }
    if(map.parked){
     auto q=proj(map.parked.at);
     if(distance(q,p)<89)CityMap::icon(c,q,10,map.parked);
    }
   }
   if(service>=0){
    auto&line=surface::routes[service];
    // Clip to the local stretch so nearby loops and fast-moving buses
    // show the next bend rather than the return service on the other side.
    float radius=157.f/zoom;
    auto firstPoint=std::lower_bound(line.chain.begin(),line.chain.end(),travelled-radius);
    int j=max(1,int(firstPoint-line.chain.begin()));
    for(;j<int(line.chain.size())&&line.chain[j]<travelled+radius;j++){
     if(j%2&&j+1<int(line.chain.size()))continue;
     auto a=line.path[max(0,j-2)],b=line.path[j];
     stroke(a,b,4.7f,ink);stroke(a,b,2.8f,line.chain[j]<travelled?0x476879:mint);
    }
    for(auto&stop:line.stops)if(abs(stop.s-travelled)<radius){
     auto q=proj(line.pos(stop.s));
     if(distance(q,p)>95)continue;
     c.dot(q,5.8f,ink);c.dot(q,3.8f,stop.s+.5f<travelled?muted:amber);
    }
    road=line.code+"   ·   "+line.destination;
   }else if(!player.flying)chart::route(c,proj,map.nav,now);
  }
  if(!guide.points.empty()){
   vec3 last=player.p;
   for(auto&v:guide.points){
    if(abs(v.y-player.p.y)<2.4f){stroke(last,v,4.7f,ink);stroke(last,v,2.73f,mint);}
    last=v;
   }
  }
  auto marker=[&](vec3 at,u32 color){
   vec2 q=proj(at),d=q-p;
   if(length(d)>82)q=p+normalize(d)*82.f;
   if(distance(q,p)>17){
    c.dot(q,10,0x0b2530);c.dot(q,7.7f,color);c.dot(q,3.8f,ink);
    if(length(d)>82)c.mark(q+normalize(d)*9.f,4.5f,color,atan2(d.x,-d.y));
   }
  };
  if(!guide.points.empty())marker(guide.points.back(),amber);
  else if(map.nav.active())marker(map.nav.target().at,mint);
  float angle=yawOf(cam.dir)-yaw;
  auto rotate=[&](float a,float r){return p+vec2(sin(a),-cos(a))*r;};
  for(int j=0;j<11;j++){
   float a=angle+radians(cam.fov*.62f)*(j-5.5f)/5.5f,b=a+radians(cam.fov*.62f)/5.5f;
   c.m.tri({p,0},{rotate(a,42),0},{rotate(b,42),0},{0xccffef,UI,.14f});
  }
  for(size_t j=first;j<c.m.v.size();++j)c.m.v[j].pos.z=c.touch?-2.f:-1.f;
  for(int i=0;i<36;i++){
   float a=i*PI/18-yaw;
   c.line(rotate(a,98.2f),rotate(a,i%9?101.3f:104.5f),i%9?1.1f:2.f,0xa0b9c9,i%9?.36f:.91f);
  }
  vec2 north=rotate(-yaw,98.5f);
  c.dot(north,10.5f,0x0a1926);c.center(north.x,north.y,13,"N",amber);
  c.dot(p,13.4f,0x051323,.92f);c.mark(p,10.1f,paper,angle);c.mark(p,8.6f,amber,angle);
  if(road.empty())road=indoors?"Indoor":driving?"McLaren":player.flying?"Drone":"Hong Kong";
  float size=clamp(width(road)*14.f+31,91.f,223.f);
  c.round(p.x-size*.5f,p.y+100,size,25,6,0x071624,.92f);
  c.center(p.x,p.y+112.5f,14.f,road,paper,size-19);
 }
 void directions(Canvas&c,const CityMap&map,const Walker&player,const Renderer&r,bool driving){
  using Cue=wayfinding::Cue;
  const auto&nav=map.nav;
  if(!nav.active())return;
  auto&cam=r.cam;
  bool drone=player.flying;
  vec3 target=nav.target().at;
  float distanceLeft=drone?dist(player.p,target):nav.remaining;
  float bearing=yawOf(target-player.p)-yawOf(cam.dir);
  auto cue=nav.cue();
  if(!drone&&nav.connected()){
   const auto&points=nav.path.points;
   vec3 prev=nav.projected;float phase=driving?6.15f:1.75f;
   float limit=driving?158.f:81.f;
   for(int j=nav.head+1;j<int(points.size());j++){
    vec3 q=points[j].p;
    float l=distance(q,prev);if(l<.001f)continue;
    while(phase<=l){
     auto p=mix(prev,q,phase/l)+Y*.17f;
     vec4 clip=cam.vp*vec4(p-cam.eye,1.f);
     if(clip.w>1.3f){
      vec2 xy=(vec2(clip.x,-clip.y)/clip.w+1.f)*.5f*vec2(c.w,c.h);
      float rad=clamp((driving?39.f:24.f)/clip.w,1.52f,5.48f);
      c.dot(xy,rad+1.6f,ink,.5f,clip.w);c.dot(xy,rad,mint,.87f,clip.w);
     }
     phase+=driving?3.7f:1.78f;
    }
    prev=q;limit-=l;phase-=l;if(limit<0)break;
   }
  }
  float y=r.lens?107:24,x=c.w-303;
  c.round(x,y,279,104,10,0x081924,.925f);
  c.round(x+12,y+13,54,51,8,0x163b42);
  vec2 p{x+39,y+38};
  if(drone||!nav.connected()){
   c.mark(p,15,mint,bearing);
  }else if(cue.direction==Cue::Arrive){
   CityMap::beacon(c,p+vec2(0,14),10.5f,mint);
  }else{
   vec2 dir(0,-1);
   if(cue.direction==Cue::Right||cue.direction==Cue::KeepRight)dir={1,0};
   if(cue.direction==Cue::Left||cue.direction==Cue::KeepLeft)dir={-1,0};
   if(cue.direction==Cue::KeepRight||cue.direction==Cue::KeepLeft)dir=normalize(dir+vec2(0,-1));
   if(cue.direction==Cue::Reverse)dir={0,1};
   vec2 shift=dir.x!=0?vec2(-dir.x*7,-5):vec2(0,0);
   vec2 head=p+shift+dir*(dir.x!=0?17.f:14.f),side{-dir.y,dir.x};
   if(dir.x)c.line(p+shift+vec2(0,19),p+shift,4.2f,mint);
   c.line(p+shift-(dir.x!=0?dir:dir*14.f),head,4.2f,mint);
   for(float d:{1.f,-1.f})c.line(head+dir,head-dir*8.4f+side*d*8.4f,3.8f,mint);
  }
  string instruction=drone?"Fly to pin":nav.connected()?cue.text():"Follow bearing";
  if(!drone&&nav.connected()&&cue.direction!=Cue::Arrive&&cue.distance>3){
   if(cue.direction==Cue::Cross)instruction="Cross";
   if(cue.direction==Cue::StepsDown)instruction="Go down";
   if(cue.direction==Cue::StepsUp)instruction="Go up";
   instruction+=(cue.direction==Cue::Ahead?"   ":" in ")+wayfinding::distanceText(cue.distance);
  }
  c.text(x+79,y+25,17.1f,instruction,paper,188);
  string second=cue.road;
  if(nav.via&&distanceLeft<50)second="MTR to "+db.stations.at(nav.to).en;
  if(second.empty()||drone||!nav.connected())second=nav.target().title;
  c.text(x+79,y+48,14.4f,second,mint,187);
  c.rect(x+13,y+72,253,2,0x30414d);
  if(nav.total>.5f)c.rect(x+13,y+72,253*(1-clamp(distanceLeft/nav.total,0.f,1.f)),2,mint);
  string final=wayfinding::distanceText(distanceLeft);
  if(!drone&&nav.connected())final+="    ·    "+wayfinding::timeText(nav.seconds());
  if(nav.via)final+="    ·    then MTR";
  c.text(x+14,y+88,13.3f,final,muted,188);
  c.text(x+263,y+88,13.3f,"J   Cancel",paper,60,1);
  // Free the centre of the screen and keep the destination visible at
  // the edge of the viewport when the player looks away.
  vec4 clip=cam.vp*vec4(target+Y*2.35f-cam.eye,1);
  vec2 q=(vec2(clip.x,-clip.y)/max(.001f,clip.w)+1.f)*.5f*vec2(c.w,c.h);
  float lower=driving?c.h*.62f:c.h*.72f;
  bool edge=clip.w<=0||q.x<42||q.x>c.w-42||q.y<120||q.y>lower;
  if(edge){
   q.x=clamp(q.x,45.f,c.w-45);
   if(clip.w<0)q.x=sin(bearing)>0?c.w-45:45.f;
   q.y=clip.w<0?c.h*.48f:clamp(q.y,r.lens?241.f:161.f,lower);
   c.dot(q,14,ink,.92f);c.mark(q,10,mint,clip.w<0?(sin(bearing)>0?PI*.5f:-PI*.5f):bearing);
  }else{
   c.dot(q,9,mint,.28f);CityMap::beacon(c,q,11.3f,mint);
  }
  auto metres=wayfinding::distanceText(dist(player.p,target));
  c.round(q.x-33,q.y+15,66,21,6,ink,.9f);c.center(q.x,q.y+25.5f,13.5f,metres,paper,59);
 }
};
