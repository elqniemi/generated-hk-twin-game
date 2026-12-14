#pragma once
#include "city_map.hpp"

// Metre-space floor geometry for both the heading-up dial and floor plans.
// Keep the cut-outs in the survey. A shaft is not part of the floor above it.
struct FloorDrawing{
 struct Face{
  vector<vec2> ring;
  vector<u32> tris;
  vec2 low{},high{};
  float y;
  u32 color;
  Face(const vector<vec3>&points,u32 paint,const vector<u16>&ends={}):y(points.front().y),color(paint){
   low=high=flat(points.front());vector<vector<array<float,2>>> rings(1);
   size_t j=0;
   for(auto p:points){
    if(j<ends.size()&&ring.size()==ends[j]){++j;rings.emplace_back();}
    vec2 v=flat(p);ring.push_back(v);rings.back().push_back({v.x,v.y});
    low=min(low,v);high=max(high,v);
   }
   tris=mapbox::earcut<u32>(rings);
  }
  void paint(Canvas&c,const chart::Projection&v,u32 tint=0)const{
   if(!v.inside(v((low+high)*.5f),length(high-low)*v.zoom*.51f))return;
   u32 base=u32(c.m.v.size());
   for(auto p:ring)c.m.vertex(vec3(v(p),0),Z,{},Paint(tint?tint:color,UI,1));
   for(auto i:tris)c.m.idx.push_back(base+i);
  }
 };
 struct Edge{vec3 a,b;float width;u32 color;};
 struct Track{vec3 a,b;u32 color;bool along;};
 struct Ramp{vec3 a,b;float width;};
 vector<Face> faces;
 vector<Edge> edges;
 vector<Track> tracks;
 vector<Ramp> ramps;
 vector<vec3> lifts;
 vector<float> levels;
 vec2 lo{1e8f},hi{-1e8f};
 int station=-2,level=0;
 u32 building=0,builtSeed=0;
 void add(vec3 p){
  lo=min(lo,flat(p));hi=max(hi,flat(p));
 }
 void addLevel(float y){
  for(float h:levels)if(abs(h-y)<.82f)return;
  levels.push_back(y);
 }
 int nearest(float y)const{
  int i=0;
  for(size_t j=1;j<levels.size();j++)if(abs(levels[j]-y)<abs(levels[i]-y))i=int(j);
  return i;
 }
 void room(const indoor::Plan&plan){
  if(station==-1&&plan.id==building&&level==plan.level&&seed==builtSeed)return;
  *this={};station=-1;level=plan.level;building=plan.id;builtSeed=seed;
  levels={plan.y};
  if(plan.shell.size()>2)faces.emplace_back(plan.shell,0x365364);
  vec3 last=plan.shell.empty()?vec3(0):plan.shell.back();
  for(auto q:plan.shell){add(q);edges.push_back({last,q,.27f,0xabc6cd});last=q;}
  for(auto&u:plan.units)if(u.p.size()>2){
   using namespace indoor;
   u32 color=meals(u.kind)?0x6a5246:u.kind==Stairs||u.kind==Elevator?0x2a5c62:
    u.kind==Washroom?0x365977:u.kind==Bed?0x4c4460:u.kind==Work?0x3e5268:
    u.id&1?0x233d50:0x263e53;
   faces.emplace_back(u.p,color);
   if(u.gap>.08f&&!u.open)edges.push_back({u.door-u.r*u.gap*.5f,u.door+u.r*u.gap*.5f,.135f,0x7cdfc6});
  }
  for(auto&wall:plan.partitions)edges.push_back({wall.a,wall.b,wall.front?.21f:.14f,wall.front?0x9eb7c5u:0x678794u});
  // The fit-out is already collision tested by Plan. Show its true extent.
  if(plan.props.size()<6500)for(auto&f:plan.props){
   if(min(f.w,f.d)<.16f)continue;
   auto r=f.r*(f.w*.5f),n=out(f.r)*(f.d*.5f);
   faces.emplace_back(vector<vec3>{f.p-r-n,f.p+r-n,f.p+r+n,f.p-r+n},
      f.type==indoor::Plant?0x519582u:0x506778u);
  }
 }
 void metro(const Metro&m){
  if(station==m.id)return;
  *this={};station=m.id;
  for(auto f:m.floors){
   if(f->p.size()<3)continue;
   faces.emplace_back(f->p,f->flags?0x345766u:0x30495bu,f->ends);
   for(auto p:f->p)add(p);
   addLevel(f->p.front().y);
   size_t start=0;
   for(auto end:f->ends){
    if(end<=start||end>f->p.size())continue;
    auto last=f->p[end-1];
    for(size_t i=start;i<end;i++){
     auto p=f->p[i];edges.push_back({last,p,.105f,0x577482});last=p;
    }
    start=end;
   }
  }
  for(auto&t:m.doorways){add(t.p);addLevel(t.p.y);}
  for(auto&b:m.survey.boards){add(b.pad);addLevel(b.pad.y);}
  if(levels.empty())levels.push_back(m.s.platform.y);
  std::sort(levels.begin(),levels.end(),std::greater<float>());
  for(auto f:m.walls){
   auto a=f->p[0],b=f->p[1];
   if(f->sub==1){
    auto d=m.survey.destination(*f);
    if(auto board=d.run){
     auto off=out(unit(a-b))*dot(board->track-a,out(unit(a-b)));
     tracks.push_back({a+off,b+off,lineColor(board->line),dot(b-a,board->travel)>0});
    }
   }
   edges.push_back({a,b,f->sub==1?.36f:.25f,f->sub==1?amber:0x9bb7c8u});
  }
  for(auto f:m.ramps){
   auto a=f->p[0],b=f->p[1];if(a.y>b.y)std::swap(a,b);
   ramps.push_back({a,b,f->a});
  }
  for(auto f:m.lifts)for(int j:{0,1})lifts.push_back(f->p[j]);
  for(auto f:m.links)if(f->p.size()>=2&&abs(f->p[0].y-f->p[1].y)<.28f)
   edges.push_back({f->p[0],f->p[1],.165f,0x477080});
 }
 void draw(Canvas&c,const chart::Projection&v,float height)const{
  if(levels.empty())return;
  float y=levels[nearest(height)];
  auto atLevel=[&](float h){return station<0||abs(h-y)<.86f;};
  if(!v.mini&&station>=0)for(auto&f:faces)if(!atLevel(f.y))f.paint(c,v,0x1f3546);
  for(auto&e:tracks)if(atLevel(e.a.y)){
   vec2 a=v(e.a),b=v(e.b);if(!v.hits(a,b,24))continue;
   float thick=clamp(v.zoom*2.85f,4.4f,30.f);
   c.line(a,b,thick,0x08131f);
   c.line(a,b,thick*.48f,e.color,.72f);
   float span=distance(a,b);
   if(span>14){
    vec2 d=(b-a)/span;
    float angle=atan2(d.x,-d.y)+(e.along?0:PI);
    int n=max(1,int(span/56));
    for(int j=0;j<n;j++){
     auto p=mix(a,b,(j+.5f)/n);
     if(v.inside(p))c.mark(p,clamp(thick*.49f,3.8f,7.f),paper,angle);
    }
   }
  }
  for(auto&f:faces)if(atLevel(f.y))f.paint(c,v);
  for(auto&e:edges)if(atLevel(e.a.y)){
   vec2 a=v(e.a),b=v(e.b);if(!v.hits(a,b,4))continue;
   bool screen=e.color==amber;
   c.line(a,b,clamp(e.width*v.zoom,screen?1.86f:.94f,screen?4.7f:5.7f),e.color);
  }
  for(auto&e:ramps){
   if(!(height>=e.a.y-.64f&&height<=e.b.y+.64f)&&!atLevel(e.a.y)&&!atLevel(e.b.y))continue;
   vec2 a=v(e.a),b=v(e.b),d=b-a;
   float span=length(d);if(span<.7f||!v.hits(a,b,12))continue;
   float thick=clamp(e.width*v.zoom,6.6f,28.f);
   c.line(a,b,thick+2,0x0d2937);c.line(a,b,thick,0x75572b);
   vec2 step=vec2(-d.y,d.x)*(.46f*thick/span);
   for(float i=0;i<span;i+=clamp(v.zoom*.33f,3.4f,7.f)){
    vec2 p=a+d*(i/span);if(v.inside(p,thick))c.line(p-step,p+step,1.3f,amber);
   }
   if(span>14&&v.inside((a+b)*.5f)){
    float angle=atan2(d.x,-d.y);
    c.mark((a+b)*.5f,6.3f,ink,angle);c.mark((a+b)*.5f,4.3f,paper,angle);
   }
  }
  for(auto q:lifts)if(atLevel(q.y)){
   auto p=v(q);if(!v.inside(p,7))continue;
   c.round(p.x-6.5f,p.y-6.5f,13,13,3,0x8dd3f2);
   c.center(p.x,p.y,11,"L",ink);
  }
 }
};
