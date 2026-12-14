#include "exploration.hpp"
#include <iostream>
#include <queue>

namespace {
namespace o=ozone;
void check(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}

void transfers(Explore&game){
 auto&w=game.player;
 game.r.weather=5;
 game.visitOzone(true);
 check(game.lowerLift()&&!o::inside(w.p),"outside the correct lift");
 bool found=false;
 for(auto&building:db.blocks.load(key(o::origin)))if(building.id==o::tower){
  check(insidePoly(building.p,o::arrival()),"arrival outside the surveyed ICC footprint");
  check(abs(building.b-o::level)<.05f,"crown level changed");
  found=true;
 }
 check(found,"ICC survey missing");
 auto n=-forward(o::streetYaw()),r=rightOf(n);
 auto step=[&](float x,float z){w.p=o::threshold()+r*x+n*z;return game.lowerLift();};
 check(!step(0,-.34f)&&!step(2.62f,1.22f)&&!step(0,4.11f),"call sensor extends through wall or across path");
 check(step(1.476f,.41f),"lift unavailable at its call button");
 vector<Light> lights;
 o::lobbyLights(lights,w.p+Y*1.63f);
 check(lights.size()==3&&lights.front().span()>1.4f,"missing entrance canopy sources");
 o::lobbyLights(lights,o::lookout());
 check(lights.size()==3,"carried the street canopy into the rooftop light list");
 game.interact();
 check(o::inside(w.p)&&o::clear(w.p)&&!o::terrace(w.p),"obstructed lounge arrival");
 check(game.r.weather==0,"missing harbour blue hour");
 auto walk=[&](vec2 q){
  vec3 target=o::point(q.x,0,q.y);
  check(w.move(game.city,target-w.p),"interrupted walk at "+to_string(q.x)+" / "+to_string(q.y));
  check(distance(w.p,target)<.001f&&w.mode==-1,"unwanted fall to grade or change of mode");
 };
 walk({0,18.3f});walk(o::local(o::lookout()));
 check(o::terrace(w.p)&&o::inside(w.p+Y*1.68f),"terrace is not on the city floor");
 check(!w.move(game.city,o::south*2.f),"crossed the terrace railing");
 walk({0,18.3f});
 for(float x:{-11.96f,11.96f}){
  walk({x,20.18f});walk({x,o::front+1.f});
  check(o::terrace(w.p),"closed return by the end sofa");
  walk({x,20.18f});walk({0,18.3f});
 }
 walk({o::liftX,18.3f});walk({o::liftX,o::liftZ+.878f});
 check(o::atLift(w.p),"missed lift call button");
 game.interact();
 check(game.lowerLift()&&distance(w.p,o::street())<.002f&&game.r.weather==5,"lost street on return");
}

void accessibility(){
 // Flood all clear 10 cm floor samples. Count reachable unoccupied seats,
 // including the ones flanked by side tables or a neighbouring pillar.
 constexpr int w=342,h=302;
 vector<u8> route(w*h);
 auto pos=[](int i){return o::point(.1f*(i%w-w/2),0,7.3f+.1f*(i/w));};
 int start=0,open=0;
 for(int i=0;i<w*h;i++){
  auto p=pos(i);
  if(!o::clear(p))continue;
  check(o::inside(p),"walkable point outside the room volume");
  route[i]=1;open++;
  if(dist(p,o::arrival())<.081f)start=i;
 }
 check(start&&open>46000,"room disconnected");
 std::queue<int> queue;queue.push(start);route[start]=2;
 int reached=0;
 std::set<pair<int,int>> locations;
 o::Guest visitor;
 Walker player;
 while(!queue.empty()){
  auto i=queue.front();queue.pop();reached++;
  for(int j:{i-1,i+1,i-w,i+w})if(route.at(j)==1){route[j]=2;queue.push(j);}
  player.place(pos(i),0);
  if(!visitor.sit(player))continue;
  auto p=o::local(visitor.target);
  locations.insert({int(round(p.x*100)),int(round(p.y*100))});
  visitor.tick(player,Controls{},.622f);
  check(o::inside(player.p)&&player.eyeH>=1.2f&&player.eyeH<=1.56f,"invalid seat view");
  check(o::inside(player.p+Y*player.eyeH),"seat camera escaped");
  visitor.rise(player);
  check(distance(player.p,pos(i))<.001f&&!visitor.seated&&player.eyeH==1.66f,"seat return position");
 }
 std::cout<<reached<<" / "<<open<<" open samples, "<<locations.size()<<" unoccupied seats\n";
 check(reached==open,"unreachable pocket between tables");
 check(locations.size()==45,"unreachable seat or occupied seat offered");
 for(auto q:o::columns)check(!o::clear(o::point(q.x,0,q.y)),"pillar has no collision");
 for(float x:{-15.f,-6.f,6.f,15.f})check(!o::clear(o::point(x,0,o::front)),"walked through windscreen");
 check(!o::clear(o::point(o::barLeft+1.f,0,o::barFront-.19f)),"walked through bar");
 for(auto q:o::sofas)for(int j:{0,1}){
  vec2 p=q.table(j);check(!o::clear(o::point(p.x,0,p.y)),"table has no collision");
 }
}
void ordering(){
 o::Guest g;
 Walker w;
 w.place(o::point(-1.22f,0,16.79f),yawOf(-o::south));
 check(o::clear(w.p)&&g.bar(w)&&g.sit(w),"unreachable stool at the bar");
 g.tick(w,Controls{},.68f);
 for(int i=0;i<3;i++){
  float t=10.f*i;
  check(g.prompt(w,t).find("Order")!=string::npos,"no service prompt");
  check(g.use(w,t).find("Preparing")!=string::npos&&g.drink==i&&g.ordered,"ordering failed");
  check(g.use(w,t+1.93f).find("Preparing")!=string::npos,"order served too early");
  check(g.prompt(w,t+3.68f).find("Take")!=string::npos,"order ready without a prompt");
  check(g.use(w,t+4.16f).find("Enjoy")!=string::npos&&!g.ordered,"could not take drink");
 }
 Controls forward;forward.fwd=1;
 g.tick(w,forward,.016f);check(!g.seated&&o::clear(w.p),"could not stand");
 w.flying=true;
 check(!g.sit(w)&&g.use(w,84.f).empty(),"flying guest used the bar");
}
void valid(const Mesh&m){
 for(auto&b:m.boxes){
  check(std::isfinite(len2(b.center))&&abs(dot(cross(b.r,b.u),b.n))>1.e-12f,"degenerate box");
 }
 for(auto&v:m.v)check(std::isfinite(len2(v.pos))&&abs(length(vec3(unpackSnorm4x8(v.normal)))-1.f)<.024f,"bad lounge vertex");
 for(auto list:{&m.idx,&m.transparent})for(size_t i=0;i<list->size();i+=3){
  auto&a=m.v.at(list->at(i)),&b=m.v.at(list->at(i+1)),&c=m.v.at(list->at(i+2));
  if(len2(cross(b.pos-a.pos,c.pos-a.pos))<1e-17f)
   throw std::runtime_error("collapsed triangle in material "+to_string(a.color>>24)+" at "+
           to_string(a.pos.x)+" "+to_string(a.pos.y)+" "+to_string(a.pos.z));
 }
}
void geometry(){
 valid(o::design::lobby());
 for(int quality:{0,1,2,3}){
  seed=quality==3?852u:12831u+quality;
  auto m=o::build(quality);valid(m);
  size_t triangles=(m.idx.size()+m.transparent.size())/3+m.boxes.size()*12;
  std::cout<<"Preset "<<quality<<"   "<<triangles<<" faces, "<<m.lights.size()<<" sources\n";
  check(triangles>27000&&triangles<205000,"lounge mesh budget");
  check(!m.transparent.empty()&&m.lights.size()>92,"lost laminated panes or local light sources");
  Irradiance v;o::lightField(v,m.lights,quality);
  check(v.pixels.size()*4<510*1024,"hotel light texture budget");
  auto irradiance=[&](vec3 p){
   auto q=ivec3((p-v.lower)/v.spacing);
   return v.cells.at(v.index(q.x,q.y,q.z)).incoming;
  };
  auto amber=irradiance({-.153f,1.58f,11.723f}),blue=irradiance({0,3.128f,20.823f});
  check(amber.r>amber.b&&blue.b>blue.r&&amber.r>.042f&&blue.b>.043f,"missing indirect separation");
 }
}
}
int main(){
 Explore game;game.init();
 transfers(game);accessibility();ordering();geometry();
}
