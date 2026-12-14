#include "pedestrian_tiles.hpp"

namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}
using namespace streets;

// A sloping lane, an island cut out of its middle, a high kerb and a
// separate cycle track. A point on the edge tests both support planes.
void clipping(){
 Map map;map.origin=corner({3,0});
 auto point=[&](float x,float z){return map.origin+vec3(x,0,z);};
 auto patch=[&](int type,float x,float end){
  Shape f{Land,type,{point(x,4),point(end,4),point(end,18),point(x,18)},{4}};
  if(type==10){
   f.p.insert(f.p.end(),{point(4,9),point(4,11),point(5,11),point(5,9)});
   f.ends.push_back(8);f.finish=2;
  }
  map.fill(f);map.paths.push_back(f);
 };
 patch(10,3,6);patch(3,6,9);patch(8,9,12);patch(1,12,15);
 for(float x:{4.5f,10.5f,13.5f}){
  map.paths.push_back({Channel,1,{point(x,4.5f),point(x,17.5f)},{}});
  map.counts[Channel]++;
 }
 map.marks.push_back({point(6,7),Drain,0});
 map.marks.push_back({point(13.5f,6),Drain,1});
 map.counts[Drain]=2;
 Groups roads,fixtures,nearby;
 Build render(map,roads,fixtures,nearby,2);
 Drainage water(render,{},nearby,{});
 for(auto&f:map.paths)if(f.layer==Land)render.patch(f,&water);
 float run=0,cycle=0,gully=0,cover=0;
 for(auto&group:nearby.parts){
  auto&m=group.second.m;
  for(size_t i=0;i<m.idx.size();i+=3){
   auto&a=m.v.at(m.idx[i]);auto b=m.v.at(m.idx[i+1]).pos,c=m.v.at(m.idx[i+2]).pos;
   auto p=(a.pos+b+c)/3.f-map.origin;
   float area=abs(Drainage::area(flat(b-a.pos),flat(c-a.pos)))*.5f;
   require(area>0&&std::isfinite(area),"degenerate iron triangle");
   float lift;
   if(a.emit==0){run+=area;lift=top(10)+.004f;require(p.x<6&&(p.z<9||p.z>11),"channel over road or hole");}
   else if(a.emit==-2){cycle+=area;lift=top(8)+.004f;require(p.x>9&&p.x<12,"cycle grating misplaced");}
   else if(a.emit==-3){cover+=area;lift=roadway+.0095f;}
   else{gully+=area;lift=top(p.x<6?10:3)+.008f;}
   for(auto q:{a.pos,b,c,(a.pos+b+c)/3.f})
    require(abs(q.y-db.ground(q)-lift)<.0006f,"iron crosses a kerb, floats or clips through the grade");
  }
 }
 require(abs(run-11*2*Drainage::channelHalf)<.001f&&abs(cycle-13*2*Drainage::channelHalf)<.001f,"incomplete channel");
 require(abs(gully-.54f*.614f)<.001f&&abs(cover-.694f*.694f)<.001f,"incomplete utility cover");
}

struct Lane {
 string district;
 vec3 a,b;
 int finish=2;
};
void exercise(City&city,Lane lane){
 auto a=lane.a,b=lane.b;
 city.tiles.clear();pedestrianTiles(city,a);pedestrianTiles(city,b);
 int channels=0,panels=0,poles=0,collars=0;
 for(auto&entry:city.tiles){
  Key k=entry.first;
  if(k!=key(a)&&k!=key(b))continue;
  auto&t=*entry.second;
  t.survey=Map();t.survey.load(k);
  t.roads=highways::load(k);t.bank.filter(t.roads);
  Groups roads,fixtures,nearby;
  Build{t.survey,roads,fixtures,nearby,2}.create(t.roads,&t.posts.items,&t.shopLimits);
  bearings::survey().collision(k,[&](vec3 a,vec3 b,float radius,float height){
   t.shopLimits.push_back({a,b,radius,height});
  });
  t.footway.build(t.posts.items,t.shopLimits);
  auto near=[&](vec3 p){return dist(foot(p,a,b),p)<3.f;};
  for(auto&f:t.survey.paths)if(f.layer==Land&&f.type==10&&f.finish==lane.finish){
   for(auto p:f.p)if(near(p)){panels++;break;}
  }
  for(auto&group:nearby.parts)for(auto&v:group.second.m.v)if((v.color>>24)==DRAIN_IRON&&near(v.pos)){
   require(std::isfinite(v.uv.x)&&std::isfinite(v.uv.y),"non-finite ironwork UV");
   if(v.emit==0){
    channels++;
    require(abs(v.uv.x)<=Drainage::channelHalf+.001f,"off-axis slot");
   }
   if(v.emit==-4&&dist(v.pos,{-211.94f,0,-1332.44f})<.38f)collars++;
  }
  for(auto&p:t.posts.items)if(p.kind==Lamp&&p.name=="AF3549"){
   require(!LaneClearance::blocksTraffic(p.p,.14f,6.3f),"lamp intersects traffic");
   require(dist(p.p,{-211.94f,0,-1332.44f})<.015f,"moved measured lamp");
   poles++;
  }
 }
 std::cout<<lane.district<<" "<<channels<<" channel vertices, "<<panels<<" lane patches\n";
 require(channels>24&&panels,lane.district+" missing measured lane surface");
 if(lane.district=="Sham Shui Po")require(poles==1&&collars>0,"channel slots through AF3549");
 for(int direction=0;direction<2;direction++){
  Walker w;w.place(city.surfacePoint(a),yawOf(b-a));
  int n=int(ceil(dist(a,b)/.061f));
  for(int i=1;i<=n;++i){
   auto q=mix(a,b,float(i)/n);auto p=w.p;
   bool ok=w.move(city,horiz(q-w.p));
   require(ok&&dist(q,w.p)<.026f&&abs(w.p.y-p.y)<.16f,
           lane.district+" interrupted at "+to_string(p.x)+" "+to_string(p.z));
  }
  std::swap(a,b);
 }
}
}
int main(){
 db.init();clipping();
 City city;city.rail.load();
 exercise(city,{"Mong Kok",{536.24f,0,-5.67f},{548.2f,0,58.11f}});
 exercise(city,{"Mong Kok east",{592.15f,0,-16.3f},{604.46f,0,47.32f}});
 exercise(city,{"Central",{-892.27f,0,4214.04f},{-886.79f,0,4221.72f}});
 exercise(city,{"Tsim Sha Tsui",{697.93f,0,2562.65f},{729.99f,0,2558.37f},4});
 exercise(city,{"Tsim Sha Tsui east",{866.83f,0,2473.05f},{887.82f,0,2471.59f}});
 exercise(city,{"Sham Shui Po",{-216.22f,0,-1335.26f},{-195.55f,0,-1317.18f}});
}
