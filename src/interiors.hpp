#pragma once
#include "interior_render.hpp"
#include "interior_towers.hpp"

// Call init after the shared atlas. All CPU work (including interaction,
// collision and floor changes) works without GL. Uploads happen only in draw.
struct Interiors{
 Pack data;
 std::unique_ptr<Feature> building;
 indoor::Survey survey;
 indoor::Towers towers;
 indoor::Plan plan;
 indoor::Scene scene;
 std::unique_ptr<indoor::Plan::Grid> guidance;
 string exitHint;
 Walker street;
 vec3 entry{},outward{};
 u32 builtSeed=0;
 int room=-1;
 void init(){
  reset();
  if(std::ifstream("data/indoor.hk",std::ios::binary))data.open("indoor");
 }
 bool active()const{return bool(building);}
 void reset(){
  scene={};plan={};survey={};towers={};building.reset();guidance.reset();exitHint.clear();room=-1;
 }
 struct Target{const Feature*f=nullptr;Key key{};vec3 p{},normal{};};
 Target near(const City&city,const Walker&w)const{
  Target result;if(w.flying||w.mode>=0||w.mode==-2)return result;
  vec3 direction=forward(w.yaw);
  float best=1e6f;
  for(auto&[k,t]:city.tiles){
   // Even a distant tile can own the entrance edge of a long podium.
   // Test the loaded footprint itself instead of the tile centre.
   if(t->lod<0)continue;
   for(auto&f:t->buildings){
    if(f.p.size()<3||f.b<w.p.y+.38f||f.a>w.p.y+3.1f)continue;
    for(size_t j=0;j<f.p.size();j++){
     vec3 a=f.p[j],b=f.p[(j+1)%f.p.size()];
     if(w.p.x<min(a.x,b.x)-3.5f||w.p.x>max(a.x,b.x)+3.5f||
        w.p.z<min(a.z,b.z)-3.5f||w.p.z>max(a.z,b.z)+3.5f)continue;
     vec3 q=foot(w.p,a,b);
     float distance=dist(w.p,q);if(distance>3.45f||dist(a,b)<.22f)continue;
     vec3 normal=out(unit(horiz(a-b)));
     if(dot(normal,w.p-q)<-.19f)continue;
     float facing=dot(direction,unit(horiz(q-w.p),-normal));
     if(facing<.17f)continue;
     float score=distance+(1-facing)*1.24f+(a.y>0?0.f:.19f)+max(0.f,f.a-w.p.y)*.45f;
     if(score<best){best=score;result={&f,k,at(q,w.p.y),normal};}
    }
   }
  }
  return result;
 }
 string title()const{
  if(!active())return {};
  return indoor::english(currentSurvey().name)+"   /   "+indoor::floorName(plan.level);
 }
 const indoor::Survey&currentSurvey()const{
  return towers.current>=0?towers.parts[towers.current].survey:survey;
 }
 const Feature&currentBuilding()const{
  return towers.current>=0?towers.parts[towers.current].building:*building;
 }
 string subtitle()const{
  if(!active())return {};
  string place=room>=0?indoor::english(plan.units[room].name):indoor::useName(plan.use);
  if(!exitHint.empty())place+="   ·   "+exitHint;
  if(plan.multi)place+="   ·   PgUp / PgDn   Floors";
  return place;
 }
 bool atExit(vec3 p)const{
  auto&g=plan.exit;
  if(!g.valid||dist(p,g.p)>=1.78f||(g.wall&&dot(p-g.p,g.n)<=-.08f))return false;
  return plan.segment(p,g.wall?g.p+g.n*.43f:g.spawn(),.077f)||dist(p,g.spawn())<.35f;
 }
 const indoor::Gate* landing(vec3 p)const{
  const indoor::Gate* result=nullptr;
  float best=1.89f;
  for(auto&g:plan.landings){
   float d=dist(p,g.p);
   if((d>=best&&dist(g.spawn(),p)>=.061f)||(g.wall&&dot(p-g.p,g.n)<=-.08f))continue;
   if(!plan.segment(p,g.button(),.081f))continue;
   // Closely spaced stairs can face the same lift lobby. Standing where
   // the lift just delivered the player must keep its own control usable.
   if(dist(g.spawn(),p)<.061f)return &g;
   best=d;result=&g;
  }
  return result;
 }
 bool atLift(vec3 p)const{auto g=landing(p);return g&&!g->stairs;}
 int destination(const indoor::Gate&g,vec3 p)const{
  if(g.tower>=0)return towers.parts[g.tower].survey.first;
  if(!g.stairs)return nextFloor();
  bool down=plan.level==currentSurvey().high||(plan.level>survey.low&&dot(p-g.p,g.n)<0);
  return plan.level+(down?-1:1);
 }
 int nextFloor()const{return plan.level<currentSurvey().high?plan.level+1:survey.low;}
 string prompt(City&city,Walker&w)const{
  if(!active()){
   auto t=near(city,w);if(!t.f)return {};
   string name=indoor::english(t.f->name);
   if(name.empty()&&t.f->shops.size()==1)name=indoor::english(t.f->shops[0].name);
   if(name.empty())name=indoor::useName(survey.infer(*t.f));
   return "E    Enter "+name;
  }
  if(atExit(w.p))return "E    Exit to street";
  if(auto g=landing(w.p)){
   if(g->tower>=0)return "E    Lift to "+indoor::english(plan.towerNames[g->tower]);
   return string(g->stairs?"E    Stairs to ":"E    Lift to ")+indoor::floorName(destination(*g,w.p));
  }
  return {};
 }
 void join(const City&city,const Feature&f){
  // A LandsD podium and the building above it can be separate parts of
  // one mall. The street part needs the surveyed upper floors as well.
  if(survey.use!=indoor::Mall||survey.name.empty())return;
  auto canonical=[](string name){
   name=indoor::english(name);
   for(auto&c:name)if(c>='a'&&c<='z')c-='a'-'A';
   return name;
  };
  string name=canonical(survey.name);
  for(auto&[k,t]:city.tiles)if(dist(center(k),entry)<410)for(auto&other:t->buildings){
   if(other.id==f.id||other.name.empty()||canonical(other.name)!=name)continue;
   if(!insidePoly(f.p,indoor::mean(other.p))&&!insidePoly(other.p,indoor::mean(f.p)))continue;
   indoor::Survey more;more.read(data,k,other);
   for(auto&[l,obs]:more.observations){
    if(l<0||other.a<f.a-1||l==0)continue;
    bool rooms=false;
    for(auto&v:obs)if(v.k==indoor::Room)rooms=true;
    if(!rooms)continue;
    auto&items=survey.observations[l];
    for(auto&v:obs)if(!v.p.empty()&&insidePoly(f.p,indoor::mean(v.p)))items.push_back(std::move(v));
    survey.high=max(survey.high,l);
   }
  }
 }
 bool loadFloor(Walker&w,int level,bool fromLift,indoor::Gate from={}){
  indoor::Plan next;
  int wing=towers.wing(level,from.tower);
  if(wing>=0){
   auto&upper=towers.parts[wing];
   next.build(upper.building,upper.survey,level,entry);
  }else{
   // A separately named tower can start above the last labelled podium
   // level. Come back to the highest available floor below that slab.
   if(towers.current>=0)level=min(level,survey.high);
   next.build(*building,survey,level,entry);
   towers.links(next);
  }
  if(!next.exit.valid)return false;
  bool partChanged=towers.current!=wing;
  towers.current=wing;
  if(partChanged&&scene.viewSite)scene.backdrop(currentBuilding());
  plan=std::move(next);builtSeed=seed;room=-1;guidance.reset();exitHint.clear();
  scene.cells.clear();scene.walls.parts.clear();scene.shell.reset();
  auto gate=fromLift&&plan.lift.valid?plan.lift:plan.exit;
  if(from.valid){
   // Stay at the same core when the next survey contains a matching
   // landing. Page Up / Down elsewhere still targets the primary lift.
   float best=4.5f;
   for(auto&g:plan.landings)if(g.tower<0&&g.stairs==from.stairs&&dist(g.p,from.p)<best){
    gate=g;best=dist(g.p,from.p);
   }
  }
  w.place(gate.spawn(),yawOf(plan.look(gate)));
  w.pitch=-.04f;return true;
 }
 bool enter(City&city,Walker&w,Target t){
  if(active()||!t.f)return false;
  street=w;entry=t.p;outward=t.normal;building=std::make_unique<Feature>(*t.f);
  survey.read(data,t.key,*building);join(city,*building);towers.read(city,data,*building,survey);
  int level=(w.mode==-3||w.mode==-4)?clamp(int(round((w.p.y-building->a)/survey.pitch(*building))),0,survey.high):0;
  if(!loadFloor(w,level,false)){reset();return false;}
  scene.crowd=&city.crowd;scene.backdrop(city,currentBuilding());return true;
 }
 void floor(City&,Walker&w,int delta){
  if(!active())return;
  int level=clamp(plan.level+delta,survey.low,currentSurvey().high);
  if(level!=plan.level){
   auto g=landing(w.p);
   loadFloor(w,level,true,g?*g:indoor::Gate{});
  }
 }
 void leave(City&,Walker&w){
  if(!active())return;
  w=street;w.yaw=yawOf(outward);w.v=vec3(0);w.slide=w.jump=w.fall=0;
  reset();
 }
 bool interact(City&city,Walker&w){
  if(!active())return enter(city,w,near(city,w));
  if(atExit(w.p)){leave(city,w);return true;}
  if(auto g=landing(w.p))return loadFloor(w,destination(*g,w.p),true,*g);
  return false;
 }
 // Reverse the flood once per visited floor. Aiming at the next visible
 // bend keeps the exit hint useful through a winding mall or a corner flat.
 string directions(const Walker&w){
  if(atExit(w.p))return {};
  if(!guidance){
   guidance=std::make_unique<indoor::Plan::Grid>(plan);
   auto&g=*guidance;
   int goal=g.nearest(plan.exit.spawn());
   if(!goal){g.cells.assign(g.cells.size(),0);return {};}
   for(auto&v:g.cells)if(v)v=-1;
   vector<int>todo{goal};g.cells[goal]=1;
   for(size_t j=0;j<todo.size();j++){
    int a=todo[j];
    for(int b:{a-1,a+1,a-g.nx,a+g.nx})if(g.cells[b]<0&&g.linked(a,b)){
     g.cells[b]=g.cells[a]+1;todo.push_back(b);
    }
   }
   for(auto&v:g.cells)if(v<0)v=0;
  }
  auto&g=*guidance;
  int a=g.nearest(w.p);if(!a)return {};
  vec3 target=plan.exit.p;
  if(g.cells[a]>1){
   // Prefer continuing straight at ties. Walk back along the candidate
   // cells until the walker has a clear line to the indicated waypoint.
   array<int,14> path{};int n=0,previous=a;
   while(g.cells[a]>1&&n<int(path.size())){
    int best=a;
    for(int b:{a-1,a+1,a-g.nx,a+g.nx})
     if(g.cells[b]==g.cells[a]-1&&g.linked(a,b)&&(best==a||b-a==a-previous))best=b;
    if(best==a)break;
    previous=a;a=best;path[n++]=a;
   }
   while(n&&!plan.segment(w.p,g.pos(path[n-1])))n--;
   if(!n)return {};
   target=g.pos(path[n-1]);
  }
  vec3 dir=unit(horiz(target-w.p));
  float facing=dot(dir,forward(w.yaw));
  if(facing>.814f)return "Exit ahead";
  if(facing<-.814f)return "Exit behind";
  return dot(dir,forward(w.yaw+PI*.5f))>0?"Exit right":"Exit left";
 }
 void update(City&city,Walker&w){
  if(!active())return;
  if(builtSeed!=seed&&loadFloor(w,plan.level,false))scene.backdrop(city,currentBuilding());
  room=-1;
  for(int j=0;j<int(plan.units.size());j++){
   const auto&u=plan.units[j];
   if((room<0||u.ensuite)&&insidePoly(u.p,w.p))room=j;
  }
  exitHint=directions(w);
 }
 void tick(City&city,Walker&w,Controls in,float dt){
  if(!active()){w.tick(city,in,dt);return;}
  vec3 side=forward(w.yaw+PI*.5f),wish=forward(w.yaw)*in.fwd+side*in.strafe;
  if(length(wish)>1)wish=normalize(wish);
  vec3 initial=w.v;
  bool walking=in.walk&&!in.sprint&&!in.super;
  float speed=in.duck?(walking?1.04f:1.62f):in.super?7.3f:in.sprint?5.3f:walking?1.6f:3.14f;
  w.v=mix(w.v,wish*speed,1.f-exp(-(length(wish)<.1f?20.f:13.f)*dt));
  if(in.jump&&w.jump<=0)w.fall=4.f;
  w.fall-=16.8f*dt;w.jump+=w.fall*dt;
  if(w.jump<=0){w.jump=0;w.fall=0;}
  if(w.jump>.281f){w.jump=.281f;w.fall=min(0.f,w.fall);}
  vec3 start=w.p;
  int steps=max(1,int(ceil(length(w.v)*dt/.093f)));
  for(int i=0;i<steps;i++)plan.advance(w.p,w.v*(dt/steps));
  float run=dist(start,w.p)/max(.00001f,dt);
  w.motion.integrate(w.yaw,w.pitch,w.v,initial,0.f,dt);
  w.phase+=run*dt*(walking?Motion::cadence(run,true):mix(2.44f,1.58f,smoothstep(3.f,8.f,run)));
  w.lean=mix(w.lean,-dot(w.v,side)*.0023f,1-exp(-11*dt));
  w.fov=mix(w.fov,max(0.f,run-3.14f),1-exp(-6*dt));
  w.eyeH=mix(w.eyeH,in.duck?1.11f:1.66f,1-exp(-15*dt));
 }
 Path route(const Walker&w,bool lift=false)const{return active()?plan.route(w.p,lift):Path{};}
 void camera(Camera&cam)const{if(active())cam.interior=1;}
 void draw(Renderer&r){if(active())scene.draw(plan,r);}
};
