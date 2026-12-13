#pragma once
#include "interior_render.hpp"

// Call init after the shared atlas. All CPU work (including interaction,
// collision and floor changes) works without GL. Uploads happen only in draw.
struct Interiors{
 Pack data;
 std::unique_ptr<Feature> building;
 indoor::Survey survey;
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
  scene={};plan={};survey={};building.reset();guidance.reset();exitHint.clear();room=-1;
 }
 struct Target{const Feature*f=nullptr;Key key{};vec3 p{},normal{};};
 Target near(const City&city,const Walker&w)const{
  Target result;if(w.flying||w.mode>=0||w.mode==-2)return result;
  vec3 direction=forward(w.yaw);
  float best=4.4f;
  for(auto&[k,t]:city.tiles){
   if(t->lod<1||dist(center(k),w.p)>384)continue;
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
  return indoor::english(survey.name)+"   /   "+indoor::floorName(plan.level);
 }
 string subtitle()const{
  if(!active())return {};
  string place=room>=0?indoor::english(plan.units[room].name):indoor::useName(plan.use);
  if(!exitHint.empty())place+="   ·   "+exitHint;
  if(plan.multi)place+="   ·   PgUp / PgDn   Floors";
  return place;
 }
 bool atExit(vec3 p)const{
  return plan.exit.valid&&dist(p,plan.exit.p)<1.78f&&dot(p-plan.exit.p,plan.exit.n)>-.08f;
 }
 bool atLift(vec3 p)const{
  if(!plan.multi)return false;
  if(plan.lift.valid&&dist(p,plan.lift.p)<1.89f&&dot(p-plan.lift.p,plan.lift.n)>-.08f)return true;
  for(auto q:plan.lifts)if(dist(p,q)<1.66f)return true;
  return false;
 }
 int nextFloor()const{return plan.level<survey.high?plan.level+1:survey.low;}
 string prompt(City&city,Walker&w)const{
  if(!active()){
   auto t=near(city,w);if(!t.f)return {};
   string name=indoor::english(t.f->name);
   if(name.empty()&&t.f->shops.size()==1)name=indoor::english(t.f->shops[0].name);
   if(name.empty())name=indoor::useName(survey.infer(*t.f));
   return "E    Enter "+name;
  }
  if(atExit(w.p))return "E    Exit to street";
  if(atLift(w.p))return "E    Lift to "+indoor::floorName(nextFloor());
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
 bool loadFloor(Walker&w,int level,bool fromLift){
  indoor::Plan next;
  next.build(*building,survey,level,entry);
  if(!next.exit.valid)return false;
  plan=std::move(next);builtSeed=seed;room=-1;guidance.reset();exitHint.clear();
  scene.cells.clear();scene.walls.parts.clear();scene.shell.reset();
  auto gate=fromLift&&plan.lift.valid?plan.lift:plan.exit;
  w.place(gate.spawn(),yawOf(plan.look(gate)));
  w.pitch=-.04f;return true;
 }
 bool enter(City&city,Walker&w,Target t){
  if(active()||!t.f)return false;
  street=w;entry=t.p;outward=t.normal;building=std::make_unique<Feature>(*t.f);
  survey.read(data,t.key,*building);join(city,*building);
  int level=w.mode==-3?clamp(int(round((w.p.y-building->a)/survey.pitch(*building))),0,survey.high):0;
  if(!loadFloor(w,level,false)){reset();return false;}
  scene.crowd=&city.crowd;scene.backdrop(city,*building);return true;
 }
 void floor(City&,Walker&w,int delta){
  if(!active())return;
  int level=clamp(plan.level+delta,survey.low,survey.high);
  if(level!=plan.level)loadFloor(w,level,true);
 }
 void leave(City&,Walker&w){
  if(!active())return;
  w=street;w.yaw=yawOf(outward);w.v=vec3(0);w.slide=w.jump=w.fall=0;
  reset();
 }
 bool interact(City&city,Walker&w){
  if(!active())return enter(city,w,near(city,w));
  if(atExit(w.p)){leave(city,w);return true;}
  if(atLift(w.p))return loadFloor(w,nextFloor(),true);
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
    for(int b:{a-1,a+1,a-g.nx,a+g.nx})if(g.cells[b]<0){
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
     if(g.cells[b]==g.cells[a]-1&&(best==a||b-a==a-previous))best=b;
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
 void update(City&,Walker&w){
  if(!active())return;
  if(builtSeed!=seed)loadFloor(w,plan.level,false);
  room=-1;
  for(int j=0;j<int(plan.units.size());j++)if(insidePoly(plan.units[j].p,w.p)){room=j;break;}
  exitHint=directions(w);
 }
 void tick(City&city,Walker&w,Controls in,float dt){
  if(!active()){w.tick(city,in,dt);return;}
  vec3 side=forward(w.yaw+PI*.5f),wish=forward(w.yaw)*in.fwd+side*in.strafe;
  if(length(wish)>1)wish=normalize(wish);
  float speed=in.duck?1.62f:in.super?7.3f:in.sprint?5.3f:3.14f;
  w.v=mix(w.v,wish*speed,1.f-exp(-(length(wish)<.1f?20.f:13.f)*dt));
  if(in.jump&&w.jump<=0)w.fall=4.f;
  w.fall-=16.8f*dt;w.jump+=w.fall*dt;
  if(w.jump<=0){w.jump=0;w.fall=0;}
  if(w.jump>.281f){w.jump=.281f;w.fall=min(0.f,w.fall);}
  vec3 start=w.p;
  int steps=max(1,int(ceil(length(w.v)*dt/.093f)));
  for(int i=0;i<steps;i++)plan.advance(w.p,w.v*(dt/steps));
  float run=dist(start,w.p)/max(.00001f,dt);
  w.phase+=run*dt*mix(2.44f,1.58f,smoothstep(3.f,8.f,run));
  w.lean=mix(w.lean,-dot(w.v,side)*.0023f,1-exp(-11*dt));
  w.fov=mix(w.fov,max(0.f,run-3.14f),1-exp(-6*dt));
  w.eyeH=mix(w.eyeH,in.duck?1.11f:1.66f,1-exp(-15*dt));
 }
 Path route(const Walker&w,bool lift=false)const{return active()?plan.route(w.p,lift):Path{};}
 void camera(Camera&cam)const{if(active())cam.interior=1;}
 void draw(Renderer&r){if(active())scene.draw(plan,r);}
};
