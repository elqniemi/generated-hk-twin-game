#include "driving.hpp"

namespace {
void require(bool valid,const string&what){if(!valid)throw std::runtime_error(what);}
vector<vec3> curve(){
 vector<vec3> points;
 auto roads=highways::load({8,26});
 for(u32 id:{866755189u,866755188u}){
  auto it=std::find_if(roads.begin(),roads.end(),[&](auto&f){return f.id==id;});
  require(it!=roads.end(),"missing flyover");
  if(!points.empty())require(distance(points.back(),it->p.front())<.005f,"flyover seam");
  for(auto q:it->p)if(points.empty()||dist(points.back(),q)>.05f)points.push_back(q);
 }
 // Start and finish on ordinary streets to exercise both transitions.
 points.insert(points.begin(),points[0]-unit(horiz(points[1]-points[0]))*7.f);
 points.push_back(points.back()+unit(horiz(points.back()-points[points.size()-2]))*6.f);
 return points;
}
// Pursue a short lookahead using the normal driving inputs. Never teleport
// across a bad contact, force the next surface or steer by setting yaw.
void travel(string name,vector<vec3> route,bool onDeck,float speed,int changes){
 City city;Driving car;Walker w;
 vector<float>s{0};
 for(size_t i=1;i<route.size();i++)s.push_back(s.back()+dist(route[i],route[i-1]));
 car.p=route[0];car.streets.collect(car.p);
 car.p.y=onDeck?car.p.y+.064f:car.streets.ground(car.p);
 car.trail=car.yaw=yawOf(route[1]-route[0]);
 car.speed=speed;car.active=true;car.deck=onDeck;
 int transitions=0;float at=0,rise=0;
 for(int j=0;j<3600&&at<s.back()-1;j++){
  float best=1e6f;
  for(size_t i=1;i<route.size();i++){
   auto a=route[i-1],q=foot(car.p,a,route[i]);
   if(dist(car.p,q)<best){best=dist(car.p,q);at=s[i-1]+dist(q,a);}
  }
  require(best<.8f,name+" left lane");
  float aim=min(at+5.7f,s.back());
  int index=int(std::lower_bound(s.begin(),s.end(),aim)-s.begin());
  vec3 target=mix(route[index-1],route[index],(aim-s[index-1])/(s[index]-s[index-1]));
  vec3 delta=horiz(target-car.p);
  Controls in;in.fwd=clamp((speed-car.speed)*.74f+sin(car.pitch)+.08f,0.f,1.f);
  in.strafe=clamp(atan(2*car.base*dot(delta,out(forward(car.yaw)))/len2(delta))/.58f,-1.f,1.f);
  bool prev=car.deck;
  car.tick(city,w,in,1.f/120,2+j/120.f);
  if(prev!=car.deck)transitions++;
  rise=max(rise,car.p.y-db.ground(car.p));
  require(car.impact==0,name+" blocked near "+to_string(car.p.x)+", "+to_string(car.p.z));
 }
 require(at>=s.back()-1&&transitions==changes&&!car.deck,name+" level transitions");
 require(changes?rise>5.5f:rise<.2f,name+" vertical clearance");
 std::cout<<name<<" "<<at<<" m, "<<transitions<<" transitions\n";
}
void survey(){
 // The owner of this eastbound road stops at X=1440. Its final fragment
 // previously added a second set of dashes on the adjacent tile's paint.
 streets::Map sector;sector.load({8,26});bool found=false;
 for(auto&f:highways::load({8,26}))if(f.id==32551394&&f.b>0){
  Mesh mesh;
  Surface::road(mesh,f,1,&sector);
  require(mesh.idx.empty(),"duplicate cross-tile highway markings");
  found=true;
 }
 require(found,"Gloucester Road control segment");
 require(highways::lampHeight({1778.f,0,4101.46f})==0,"lamp pokes through merge");
 require(highways::lampHeight({1751.82f,0,4093.94f})>3.6f&&
         highways::lampHeight({1751.82f,0,4093.94f})<5.5f,"low deck lighting");
 for(auto&f:highways::load({9,26}))if(f.id==46108741&&f.b==0){
  highways::supports(f,[&](vec3 base,vec3,vec3 r,float,float width){
   for(float x:{-.5f,0.f,.5f})require(sector.atWorld(base+r*x*width)!=1,"pier in surveyed lane");
  });
 }
}
void taper(){
 // On the Canal Road Flyover the exit lane grows alongside two lanes
 // continuing straight ahead. Check both the deck mesh and wheel support
 // in the new lane, beyond the original two-lane road footprint.
 constexpr u32 canal=1194711697;
 auto roads=highways::load({10,28});
 auto it=std::find_if(roads.begin(),roads.end(),[](auto&f){return f.id==canal;});
 require(it!=roads.end(),"Canal Road split missing");
 auto&f=*it;
 auto plan=highways::plan(f);
 require(plan&&plan->taper.size()==f.p.size(),"taper geometry");
 float gain=plan->gain(f.p.size()-1);
 require(abs(gain+3.45f)<.01f&&plan->gain(0)==0,"extra lane on left");
 Mesh deck;Surface::road(deck,f,1);
 auto tip=f.p.back();
 auto dir=unit(horiz(tip-f.p[f.p.size()-2]));
 auto side=dot(plan->last,out(dir))<0.f?-plan->last:plan->last;
 auto edge=tip-side*((f.a+abs(gain))*.5f);
 float gap=1.e6f;
 for(auto&v:deck.v)gap=min(gap,dist(edge,v.pos));
 require(gap<.15f,"tapered deck edge");
 auto lane=tip-dir*.69f-side*3.47f;
 driving_detail::Streets street;street.collect(lane);
 auto floor=street.support(lane,dir,true);
 require(floor.valid&&floor.deck&&abs(floor.height-tip.y)<.22f,"exit lane has no deck");
}
}
int main(){
 try{
  db.init();surface::load();survey();taper();
  travel("Gloucester flyover",curve(),false,7,2);
  travel("underpass",{{1317,0,4322},{1325.6,0,4319.3},{1347.6,0,4309.6},{1359.2,0,4303.2},
      {1384.1,0,4293.3},{1406.1,0,4284.6},{1437.4,0,4270.9}},false,12,0);
  travel("main deck",{{1689,7.77,4078.8},{1696,8.1,4079.2},{1710,9,4081},{1730,10,4085.3},
      {1750,10,4092},{1760,10,4094},{1778,9,4101},{1796,7,4106},{1804,5,4107.7},{1815,5,4108.7}},true,10,1);
  travel("joining ramp",{{1686.59,7.62,4085.86},{1693.39,7.99,4084.78},{1696,8.14,4084.34},
      {1704,9,4084.55},{1720,9.5,4086.7},{1750,10,4095},{1778,9,4104},{1796,7,4109},
      {1804,5,4110},{1815,5,4109}},true,9,1);
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
}
