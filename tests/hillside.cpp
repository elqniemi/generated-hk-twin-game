#include "navigation.hpp"
#include "pedestrian_tiles.hpp"
#include <iostream>

namespace {
using namespace hillside;
int trips=0,samples=0,steps=0,probes=0;
void check(bool good,const string&what){if(!good)throw std::runtime_error(what);}

// Independent centreline checkpoints on the existing public footbridges,
// switchbacks, zebra crossings and at-grade landings between drive units.
vector<vec3> bridge(int n,int next){
 auto&a=machine(n);auto&b=machine(next);
 vector<vec3> path{a.point(a.run+.22f)};
 switch(n){
  case 6:path.insert(path.end(),{{-1094.239f,31.972f,4023.077f},{-1094.847f,31.972f,4022.423f},{-1097.973f,31.972f,4025.44f},{-1097.745f,31.972f,4028.664f},{-1097.158f,31.972f,4045.818f}});break;
  case 7:path.insert(path.end(),{{-1102.072f,42.207f,4088.602f},{-1104.485f,42.207f,4090.665f},{-1109.973f,42.207f,4093.925f},{-1142.90f,42.207f,4080.09f},b.point(-1.6f)});break;
  case 8:case 9:path.insert(path.end(),{a.point(a.run+1.6f),b.point(-1.5f)});break;
  case 11:path.insert(path.end(),{a.point(a.run+1.55f),{-1184.7f,44.639f,4123.265f},{-1187.088f,44.68f,4125.894f},b.point(-1.7f)});break;
  case 13:path.insert(path.end(),{a.point(a.run+1.74f),{-1226.301f,56.577f,4171.234f},{-1229.549f,56.651f,4173.728f},b.point(-1.86f)});break;
  case 14:path.insert(path.end(),{{-1247.406f,67,4194.688f},{-1248.774f,67,4193.371f},{-1241.955f,67,4186.196f},{-1243.264f,67,4184.886f}});break;
  case 15:path.insert(path.end(),{{-1258.274f,73.4f,4201.784f},{-1263.618f,73.70f,4208.292f},{-1264.676f,73.7f,4212.049f},{-1285.208f,75.841f,4233.269f}});break;
  case 18:path.insert(path.end(),{a.point(a.run+1.99f),{-1350.774f,94.556f,4296.775f},{-1351.524f,94.556f,4297.547f},{-1354.964f,94.68f,4301.088f},b.point(-1.55f)});break;
  case 19:path.push_back({-1403.955f,108.249f,4308.169f});break;
  case 21:path.insert(path.end(),{{-1432.853f,124.178f,4363.213f},{-1419.941f,124.178f,4375.384f},{-1407.662f,124.178f,4382.67f}});break;
 }
 path.push_back(b.point(-.22f));return path;
}
void walk(City&city,Walker&w,vec3 dest){
 auto a=w.p;
 int count=max(1,int(ceil(dist(a,dest)/.064f)));
 for(int i=1;i<=count;i++){
  auto p=w.p,q=at(mix(a,dest,float(i)/count),p.y);
  if(!w.move(city,q-p)||abs(w.p.y-p.y)>.36f){
   std::cerr<<"Blocked at "<<p.x<<" "<<p.y<<" "<<p.z<<" to "<<q.x<<" "<<q.z<<" mode "<<w.mode<<"\n";
   check(false,"broken walkway connection");
  }
  steps++;
 }
}

void probe(City&city,const Machine&m){
 for(float side:{-.36f,0.f,.36f}){
  profile(m,[&](vec3 a,vec3 b){
   a+=m.r*side;b+=m.r*side;
   fitout::Passage lane(a,b);
   for(auto&[k,t]:city.tiles)if(dist(a,center(k))<186)
    for(auto&[id,cell]:t->bridges.elevated.parts)
     check(!lane.obstructed(cell.m),"head or torso obstruction on "+to_string(m.number));
   probes++;
  });
 }
 for(float s=0;s<m.run;s+=.128f)for(float side:{-.58f,.0f,.58f}){
  auto p=m.point(s,side);
  float road=db.ground(p)+streets::top(streets::Map::coverage(p));
  check(p.y>road+.038f,"terrain cuts machine "+to_string(m.number));
 }
}
// The only repositioning in this journey is at the chosen starting point.
// Walk on, release the controls, ride to the plate, walk to the next unit.
void route(City&city,int direction){
 service(direction);
 Walker w;w.place(start(),yaw(),-3);
 vector<int> order;
 for(int n=5;n<=23;n++)if(n!=(direction>0?9:8))order.push_back(n);
 if(direction<0)std::reverse(order.begin(),order.end());
 int previous=0;
 for(int n:order){
  auto&m=machine(n);
  if(previous){
   auto path=bridge(min(n,previous),max(n,previous));
   if(direction<0)std::reverse(path.begin(),path.end());
   for(auto target:path)walk(city,w,target);
  }
  auto entry=direction>0?m.point(-.22f):m.point(m.run+.22f);
  walk(city,w,entry);
  check(distance(entry,w.p)<.052f&&w.mode==-3,"entry height "+to_string(n));
  walk(city,w,direction>0?m.point(.3f):m.point(m.run-.3f));
  float t=0;
  while(underfoot(w.p)&&t<m.run/m.speed+.55f){
   float dt=1.f/(direction>0?60:37);
   auto p=w.p;
   w.tick(city,{},dt);
   if(underfoot(w.p)){
    check(abs(dist(p,w.p)-m.speed*dt)<.001f,"tread drift");
    float s=float(w.conveyor.station);
    check(abs(w.p.y-m.height(s,w.conveyor.time))<.0002f,"feet left tread");
   }
   check(w.mode==-3&&w.phase==0&&w.jump==0,"standing rider gained a stride");
   t+=dt;samples++;
  }
  auto exit=direction>0?m.b:m.a;
  check(!underfoot(w.p)&&abs(m.along(w.p)-m.along(exit))<.021f&&abs(w.p.y-exit.y)<.003f&&
        abs(m.side(w.p))<=walkHalf+.001f,"failed to disembark "+to_string(n));
  w.tick(city,{},.06f);check(!underfoot(w.p),"pulled back through comb");
  previous=n;trips++;
 }
 walk(city,w,start(-direction));
 check(distance(w.p,start(-direction))<.032f,"lost final landing");
}

void transferChecks(City&city,int dir){
 service(0);
 auto&transfers=line().transfers[dir<0];
 check(transfers.size()==17,"incomplete transfer count");
 for(auto&walkway:transfers){
  check(walkway.length/walkway.duration<1.261,"rushing through a landing");
  Walker w;w.place(walkway.path.front(),0,-3);
  for(auto p:walkway.path){
   walk(city,w,p);
   check(abs(w.p.y-p.y)<.22f,"passenger off the landing");
  }
  check(w.mode==-3,"passenger missed a comb");
 }
}
void machineChecks(City&city,const Machine&m){
 probe(city,m);
 for(int dir:{-1,1}){
  service(dir);
  for(double clock:{.0,.11,312.891,95'000.376}){
   float distance=0;
   pallets(m,clock,[&](vec3 a,vec3 b,float s,float t,int){
    check(abs(s-distance)<.001f&&t>s,"visible pallet gap");
    check(abs((a.y+b.y)*.5f-m.height((s+t)*.5f,clock))<.0002f,"rider and mesh disagree");
    distance=t;
   });
   check(abs(distance-m.run)<.001f,"incomplete tread chain");
   m.riders(clock,[&](float s,float side,u32){
    float onStep=s-m.split(s,clock);
    check(abs(onStep-.5f*m.pitch)<.012f&&side*dir>0,"passenger slid off step");
   });
  }
 }
 // The full exposed tread width needs to be free of adjacent stair
 // rails. A test along the centreline alone misses diagonal posts.
 for(float s=.08f;s<m.run;s+=.089f)for(float side:{-.42f,.42f}){
  auto p=m.point(s,side);
  for(auto&[k,t]:city.tiles)if(dist(p,center(k))<196)
   for(auto&bar:t->bridges.barriers){
    auto q=foot(p,bar.a,bar.b);
    if(p.y<q.y+bar.top&&p.y+1.79f>q.y+bar.base)
     check(dist(p,q)>bar.width+.172f,"rail crossed tread "+to_string(m.number));
   }
 }
 for(int sign:{1,-1}){
  service(sign);
  int d=m.sign();
  if(m.hollywood())check(d==(m.number==8?1:-1),"Hollywood direction");
  Walker player;
  player.place(m.tread(d>0?.25f:m.run-.25f,0,-.292f*d),yawOf(m.d*float(d)),-3);
  auto original=player.p;
  for(int j=0;j<90;j++)player.tick(city,{},1.f/45);
  check(abs(dist(original,player.p)-m.speed*2)<.001f,"clock changed run speed");
  check(abs(m.side(player.p)+.292f*d)<.001f,"rider slid sideways");
  check(!player.move(city,m.r*.87f),"walked through guard");
  int count=0;
  while(underfoot(player.p)&&count++<int(m.run/.043f)){
   Controls in{};in.fwd=1;in.walk=true;player.tick(city,in,1.f/30);
  }
  check(!underfoot(player.p)&&count<int(m.run/.048f),"unable to walk past a rider");
  check(player.mode==-3&&abs(m.along(player.p)-(d>0?m.run:0.f))<.095f&&
        abs(player.p.y-(d>0?m.b.y:m.a.y))<.046f,"dropped from raised landing "+to_string(m.number));
  trips++;
 }
 service(0);
 Walker stopped;auto p=m.tread(m.run*.42f,0);
 stopped.place(p,0,-3);
 for(int j=0;j<120;j++)stopped.tick(city,{},1.f/30);
 check(distance(p,stopped.p)<.001f,"closed escalator moved");
}
}

int main(){
 db.init();surface::load();City city;
 check(scheduled(0)==0&&scheduled(359)==0&&scheduled(360)==-1&&scheduled(599)==-1&&
       scheduled(600)==1&&scheduled(1439)==1&&scheduled(1440)==0,"service timetable");
 int stairs=0,belts=0;
 for(auto&m:line().machines){
  pedestrianTiles(city,m.mid());if(m.travelator())belts++;else stairs++;
 }
 check(stairs==16&&belts==3,"wrong machine count");
 for(auto&[k,t]:city.tiles)t->bridges.ensure(k);
 auto&net=walkway::network();int visible=0;
 for(auto&[k,t]:city.tiles)for(auto i:t->bridges.decks){
  auto&s=net.strips[i];if(s.flags&conveyor)visible++;
  else if(!(s.flags&landing))check(!replaces(s.id),"old survey strip still drawn");
 }
 check(visible==19&&!net.driveBearings.empty(),"drive indexing");
 for(auto&m:line().machines)machineChecks(city,m);
 route(city,1);route(city,-1);
 transferChecks(city,1);transferChecks(city,-1);
 std::cout<<stairs<<" escalators, "<<belts<<" travelators, "<<trips<<" ride and walk-throughs, "
          <<samples<<" standing ticks, "<<steps<<" landing samples, "<<probes<<" three-lane clearance probes\n";
}
