#include "../src/exploration.hpp"
#include <iostream>

// CPU-only station assembly. The real navigation regression remains in
// transit.cpp. Do not initialize a GL context or upload these meshes.
int main(){
 Explore game;game.init();auto&rail=game.rail;
 int bad=0,stops=0,departures=0,glazed=0,openings=0,escalators=0;
 int total=0,maxTris=0,details=0,clear=0,maps=0,mapNames=0;
 for(int i=0;i<int(db.stations.size());i++){
  game.city.stations.clear();
  game.city.stations.emplace_back(std::make_unique<Metro>());
  auto&m=*game.city.stations.back();m.load(i,false);m.compose();
  WalkGraph graph(m);
  auto test=[&](bool ok,const string&what){if(!ok){bad++;std::cerr<<m.s.code<<" "<<what<<"\n";}};
  test(m.survey.boards.size()==rail.departures[i].size(),"wrong service count");
  test(m.tileColor!=lineColor(m.s.lines.substr(0,3)),"missing station colour");
  test(!m.survey.paths.empty(),"no wayfinding samples");
  if(m.s.code=="SYP"){
   // The outdoor line at A1 passes through the lift hall at pavement
   // height. Its walkers previously held umbrellas through the lobby.
   for(vec3 p:{vec3(-2067.22f,7.339f,3530.45f),vec3(-2070.01f,7.031f,3526.19f),
               vec3(-2068.29f,7.377f,3529.96f)}){
    test(City::stationPedestrian(m,p),"outdoor crowd leaks into A1");
    test(!City::stationPedestrian(m,p+Y*8.f),"unrelated upper route hidden");
   }
   test(!City::stationPedestrian(m,{-2068.022f,7.276f,3539.211f}),"public pavement hidden");
  }
  auto&map=m.neighbourhood;
  test(map.mounted&&map.segments>100&&map.labels<=7,"missing local street map");
  if(map.mounted)maps++;
  std::set<string> names;
  for(auto f:m.entries){
   auto label=exitCode(f->name);
   if(label!="EXIT"&&label!="MTR")names.insert(label);
  }
  test(int(names.size())==map.exits,"missing map exit callout");
  mapNames+=map.exits;
  for(auto&f:m.survey.fixtures){
   test(f.sub==6||(f.p.size()>=2&&dist(f.p[0],f.p[1])>.01f),"degenerate fitting");
   if(f.sub==1||f.sub==3){
    auto outward=out(unit(f.p[1]-f.p[0]));
    test(dot(f.p[2]-f.p[0],outward)<.01f,"inverted room opening");
   }
   for(auto ch:utf8(f.name))test(ch=='|'||db.glyphs.count(ch),"missing fixture glyph");
   openings+=f.sub==1||f.sub==2;
  }
  for(const auto&b:m.survey.boards){
   auto&svc=rail.services.at(b.service);
   auto&stop=svc.stops.at(b.index);
   string err=svc.branch+" "+svc.direction+" "+b.number;
   test(stop.number==b.number&&stop.station==i&&b.line==svc.line,"service "+err);
   test(distance(b.pad,stop.pad)<.01f&&distance(b.track,svc.pos(stop.s))<.015f&&
        dot(b.travel,svc.dir(stop.s))>.999f,"pose "+err);
   test(b.stops.size()==svc.stops.size(),"length "+err);
   for(size_t j=0;j<b.stops.size();j++)test(b.stops[j]==svc.stops.at(j).station,"stop sequence "+err);
   vec3 portal=b.track+unit(b.pad-b.track)*1.72f;
   const Feature*face=nullptr;float closest=.035f;
   for(auto f:m.walls)if(f->sub==1){
    auto point=foot(portal,f->p[0],f->p[1]);float gap=distance(portal,point);
    auto normal=out(unit(f->p[0]-f->p[1]));
    if(gap<closest&&dot(normal,b.pad-b.track)>2.966f){face=f;closest=gap;}
   }
   test(face!=nullptr,"no screen "+err);
   bool meeting=false;
   for(auto&[key,part]:m.rooms.parts)for(auto&v:part.m.v)
    if((v.color>>24)==33&&distance(v.pos,portal)<.12f)meeting=true;
   test(meeting,"no centre door at boarding point "+err);
   if(face){
    auto d=m.survey.destination(*face);
    test(d.run&&d.run->line==svc.line&&b.number==d.run->number,"wrong platform "+err);
    if(b.departing()){
     departures++;
     test(std::find(d.next.begin(),d.next.end(),svc.stops[b.index+1].station)!=d.next.end(),"wrong next stop "+err);
     test(std::find(d.termini.begin(),d.termini.end(),svc.stops.back().station)!=d.termini.end(),"wrong terminal "+err);
     for(auto term:d.termini){
      bool leaves=false;for(auto ref:rail.departures[i]){
       auto&r=rail.services[ref.line];auto&s=r.stops[ref.index];
       if(s.number==b.number&&r.line==svc.line&&ref.index+1<int(r.stops.size())&&
          r.stops.back().station==term)leaves=true;
      }
      test(leaves,"spurious terminal "+err);
     }
    }
    for(auto ch:utf8(d.caption()))test(ch=='|'||db.glyphs.count(ch),"unsupported destination glyph");
   }
   stops++;
  }
  int panes=0,cut=0,tris=0;
  auto finite=[](vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);};
  for(auto&[key,part]:m.rooms.parts){
   auto&mesh=part.m;
   auto tri=int(mesh.boxes.size()*12+(mesh.idx.size()+mesh.transparent.size())/3);
   tris+=tri;if(part.closeDetail)details+=tri;
   for(auto&v:mesh.v){
    if(!finite(v.pos)||!std::isfinite(v.uv.x)||!std::isfinite(v.uv.y))test(false,"invalid vertex");
    part.include(v.pos);cut+=v.color>>24==33;
   }
   for(auto j:mesh.idx)if(j>=mesh.v.size())test(false,"index overrun");
   for(auto j:mesh.transparent){
    auto mat=mesh.v.at(j).color>>24;
    if(mat!=32&&mat!=47)test(false,"opaque pane");
    panes+=mat==32;
   }
   for(auto&u:mesh.boxes){
    if(!finite(u.center)||!finite(u.r)||!finite(u.u)||!finite(u.n))test(false,"invalid box");
    vec3 extent=(abs(u.r)+abs(u.u)+abs(u.n))*.5f;
    part.include(u.center-extent);part.include(u.center+extent);
   }
  }
  // Test actual render triangles and oriented boxes along the production
  // guide, starting at the same platform spawn as transit.cpp. A lift ride
  // changes levels directly, so no ray passes through its roof.
  for(auto ref:rail.departures[i]){
   game.platform(ref,-4);
   vec3 a=game.player.p;
   auto path=graph.exit(m,a);bool free=!path.points.empty();
   for(auto b:path.points){
    bool ride=false;
    if(abs(a.y-b.y)>.26f)for(auto f:m.lifts)for(int side:{0,1})
     if(distance(a,f->p[side])<.81f&&distance(b,f->p[1-side])<.15f)ride=true;
    if(!ride&&dist(a,b)>.095f){
     fitout::Passage aisle(a,b);
     for(const auto&[key,part]:m.rooms.parts)if(aisle.overlaps(part.lo,part.hi)&&aisle.obstructed(part.m)){
      std::cerr<<m.s.code<<" geometry across walk from "<<a.x<<" "<<a.y<<" "<<a.z<<" to "<<b.x<<" "<<b.y<<" "<<b.z<<"\n";
      free=false;break;
     }
    }
    a=b;
   }
   test(free,"blocked guide");clear+=free;
  }
  for(auto g:m.ramps)escalators+=g->sub==8;
  total+=tris;maxTris=max(maxTris,tris);
  test(panes&&cut,"missing cuttable screen glass or hardware");
  glazed+=panes>0;
 }
 std::cout<<maps<<" neighbourhood maps, "<<mapNames<<" exit labels, "<<glazed<<" glazed stations, "<<stops<<" stop signs, "<<departures<<" departures, "<<clear<<" clear guides, "
          <<openings<<" surveyed lift and gate openings, "<<escalators<<" escalator links\n"
          <<"Offline mesh triangles "<<total<<" (including "<<details<<" close detail), peak "<<maxTris<<" per station. Errors "<<bad<<"\n";
 return bad||glazed!=98||stops!=304||departures!=278||mapNames!=594;
}
