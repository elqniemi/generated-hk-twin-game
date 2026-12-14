#include "driving.hpp"

namespace {
void require(bool valid,const string&what){if(!valid)throw std::runtime_error(what);}
vector<vec3> curve(std::initializer_list<pair<Key,u32>> parts){
 vector<vec3> points;
 for(auto part:parts){
  auto tile=part.first;auto id=part.second;
  auto roads=highways::load(tile);
  bool found=false;
  for(auto&f:roads)if(f.id==id&&(f.flags&32)){
   if(!points.empty()&&distance(points.back(),f.p.front())>.005f)continue;
   found=true;
   for(auto q:f.p)if(points.empty()||dist(points.back(),q)>.05f)points.push_back(q);
  }
  require(found,"missing or disconnected flyover "+to_string(id));
 }
 // Start and finish on ordinary streets to exercise both transitions.
 points.insert(points.begin(),points[0]-unit(horiz(points[1]-points[0]))*7.f);
 points.push_back(points.back()+unit(horiz(points.back()-points[points.size()-2]))*6.f);
 return points;
}
// Pursue a short lookahead using the normal driving inputs. Never teleport
// across a bad contact, force the next surface or steer by setting yaw.
void travel(string name,vector<vec3> route,bool onDeck,float speed,int changes,float minRise=5.5f){
 City city;Driving car;Walker w;
 vector<float>s{0};
 for(size_t i=1;i<route.size();i++)s.push_back(s.back()+dist(route[i],route[i-1]));
 car.p=route[0];car.streets.collect(car.p);
 car.p.y=onDeck?car.p.y+.064f:car.streets.ground(car.p);
 car.trail=car.yaw=yawOf(route[1]-route[0]);
 car.speed=speed;car.active=true;car.deck=onDeck;
 int transitions=0;float at=0,rise=0;
 for(int j=0;j<240*(s.back()/speed+1)&&at<s.back()-1;j++){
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
 require(at>=s.back()-1&&transitions==changes&&car.deck==(onDeck!=bool(changes%2)),name+" level transitions");
 require((changes||onDeck)?rise>minRise:rise<.2f,name+" vertical clearance");
 std::cout<<name<<" "<<at<<" m, "<<transitions<<" transitions\n";
}
// Cast a vertical line through the actual road triangles, including the
// underside. A drivable centre line alone used to pass through the car.
float underside(const Mesh&mesh,vec3 p){
 float y=1e6f;
 for(size_t i=0;i<mesh.idx.size();i+=3){
  vec3 a=mesh.v[mesh.idx[i]].pos,b=mesh.v[mesh.idx[i+1]].pos,c=mesh.v[mesh.idx[i+2]].pos;
  vec3 u=b-a,v=c-a;
  float det=cross(u,v).y;
  if(abs(det)<1e-6f)continue;
  float s=cross(p-a,v).y/det,t=cross(u,p-a).y/det;
  if(s>=0&&t>=0&&s+t<=1)y=min(y,a.y+u.y*s+v.y*t);
 }
 return y;
}
void crossings(){
 struct Crossing {u32 id;float x,z;};
 // All named surface carriageways crossing a flyover on Gloucester Road,
 // including the outside lane where the Arsenal Street ramp curves away.
 Crossing samples[]={
  {41501958,469.9,4397.5},{41501958,485.7,4386.1},{41501958,499.1,4383.6},
  {88261016,1023.1,4371.8},{88261016,1026.4,4387.5},{88261016,1029.2,4399.5},
  {704882662,1033.1,4370.8},{704882662,1032.8,4386.8},{704882662,1033.3,4399.3},
  {866755188,1344.9,4310.8},{46108741,1511.7,4251.6},{86325230,1493,4264.9},
  {86325230,1499.4,4281.8},{86325230,1503.6,4293},{46108739,1632.1,4200.9},
  {87148775,1622.5,4203.6},{295102559,1649,4234.9},{1194693250,1666.8,4227.5},
  {1194693251,1659.6,4230.5},{46615959,2359.4,4332.4},{46615965,2361.8,4340.9},
  // Short bridge tags on the Yuen Long Highway, the Pok Oi roundabout,
  // both directions across Light Rail and a driveway over Long Lok Road.
  {1307234502,-16577,-12739},{833777216,-15327,-13147},
  {302152937,-14399,-12835},{302152942,-13782,-12746},
  {804640653,-12922,-13895},{804640654,-12835,-13883},
  {41708395,-13564.06,-13982.62},{302152953,-13569.91,-13975.63},
  {991422398,-13467,-14028},
  // The outside lanes slope uphill under both Tsuen King Circuit
  // flyovers. Centreline checks alone miss the low northern rims.
  {494744586,-5887.94f,-6279.1f},{151834907,-5881.18f,-6279.f},
  // The upper lane overhangs the lower carriageway without either
  // centreline crossing the other at Man Yue Street and West Kowloon.
  {1518755736,2524.1f,1122.45f},{1178115528,-841.55f,-1146.8f}
 };
 map<u32,Mesh> meshes;
 for(auto&test:samples)meshes.try_emplace(test.id);
 std::set<Key> tiles;
 for(auto&c:samples){
  auto k=key({c.x,0,c.z});
  for(int x=-2;x<=2;x++)for(int z=-2;z<=2;z++)tiles.emplace(k.first+x,k.second+z);
 }
 for(auto k:tiles)for(auto&f:highways::load(k))
  if((f.flags&32)&&meshes.count(f.id))Surface::road(meshes.at(f.id),f,1);
 driving_detail::Streets street;
 for(auto test:samples){
  vec3 p{test.x,0,test.z};street.collect(p);
  p.y=street.ground(p);
  float h=underside(meshes.at(test.id),p)-p.y;
  string where=to_string(test.id)+" at x="+to_string(p.x);
  require(h<30&&h>4.8f,where+" headroom "+to_string(h));
  auto under=street.support(p,X,false);
  if(test.id!=41708395&&test.id!=302152953)
   require(under.valid&&!under.deck,where+" lost street");
  auto top=street.support(p+Y*(h+.774f),X,true);
  require(top.valid&&top.deck&&abs(top.height-p.y-h-.774f)<.16f,where+" mismatched upper road");
 }
}
void orbit(){
 // The outside lane at Arsenal Street. Test the returned camera ray,
 // including when looking back at the nose of a reversing car.
 Driving car;car.active=true;car.p={499.1f,0,4385.3f};
 car.streets.collect(car.p);car.p.y=car.streets.ground(car.p);
 car.trail=car.yaw=1.818f;car.offsetYaw=-1.006f-car.trail;
 Mesh mesh;
 for(auto k:{Key{2,27},Key{3,27}})for(auto&f:highways::load(k))
  if(f.id==41501958)Surface::road(mesh,f,1);
 for(float pitch:{.014f,-.89f})for(int i=0;i<16;++i){
  Camera c;car.offsetPitch=pitch;car.camera(c);
  for(int k=0;k<=20;k++){
   vec3 q=mix(car.p+Y*.74f,c.eye,k/20.f);
   require(underside(mesh,q)>q.y+.12f,"camera intersects Arsenal Street slab");
  }
  car.offsetYaw+=6.2831853f/16;
 }
}
void guards(){
 // Approach a solid section of parapet transversely, then repeat the
 // contact probe below it on Gloucester Road. Restrict the test to the
 // deck edges so a lamp or pier cannot stand in for a missing wall.
 driving_detail::Streets street;
 vec3 q{495.f,0,4382.5f};
 street.collect(q);
 auto&walls=street.walls;
 walls.erase(std::remove_if(walls.begin(),walls.end(),[](auto w){return !w->roadEdge;}),walls.end());
 bool tested=false;
 for(auto w:walls){
  auto edge=(w->a+w->b)*.5f;
  if(dist(edge,q)>5||edge.y-street.ground(edge)<5)continue;
  auto d=out(unit(horiz(w->b-w->a)));
  vec3 p=edge+Y*.064f-d*1.72f;
  require(street.contact(p,d,0,false,true).depth>.35f,"missing flyover parapet");
  p.y=street.ground(p);
  require(street.contact(p,d,0,false).depth==0,"parapet blocks road below");
  tested=true;
 }
 require(tested,"no guard near Arsenal Street crossing");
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
 for(auto q:{vec3(2413.38f,0,4337.30f),vec3(2434.04f,0,4325.90f)})
  require(highways::lampHeight(q)==0,"lamp occupies a Gloucester Road traffic lane");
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
  db.init();surface::load();survey();taper();crossings();orbit();guards();
  travel("Arsenal Street Flyover",curve({{{2,27},963983494},{{2,27},41501958},{{3,27},41501958}}),false,9,2);
  travel("Gloucester westbound",{{554,0,4394.8},{514.1,0,4391.6},{459.1,0,4379.8}},false,12,0);
  travel("Fleming Road underpass",{{981,0,4376.2},{1068,0,4367.1}},false,12,0);
  travel("Tonnochy Road flyover",curve({{{9,26},1194667115},{{8,26},866755189},
     {{8,26},866755188},{{8,26},210545789},{{8,26},866755190}}),false,7,2);
  travel("Long Yip Street",curve({{{-86,-88},41708395},{{-85,-88},41708395},
      {{-85,-88},302152470},{{-85,-87},302152470}}),false,9,2);
  travel("Yuen Long Highway",curve({{{-90,-81},172848324},{{-90,-81},302152937},
      {{-91,-81},114397975}}),false,11,2);
  travel("Castle Peak Road",{{-12935,0,-13894.9},{-12916.4,0,-13894.5}},false,9,0);
  travel("Tan Kwai Tsuen Road",{{-17316,0,-11649.6},{-17302.9,0,-11627.6},
      {-17292.6,0,-11611.7}},false,10,0);
  travel("Ping Shan westbound",{{-15186,0,-13835.1},{-15202.7,0,-13832.9},
      {-15214.8,0,-13832.2},{-15226.3,0,-13832.4},{-15239.6,0,-13829.8}},false,9,0);
  travel("Ping Shan eastbound",{{-15213.7,0,-13867.9},{-15206.5,0,-13869},
      {-15196.7,0,-13869.7},{-15187,0,-13869.4}},false,9,0);
  travel("Castle Peak Road by the tram island",{{-14343,0,-13898.2},{-14358.7,0,-13898.7},
      {-14373.7,0,-13898.5},{-14384,0,-13899.1},{-14396,0,-13899.3}},false,9,0);
  // The Tai Hang ramp used to enter two low buildings at roof level.
  vector<vec3> taiHang;
  for(auto&f:highways::load({14,26}))if(f.id==46615959&&f.b==0){
   auto start=std::find_if(f.p.begin(),f.p.end(),[](vec3 p){return p.x>2370;});
   taiHang.assign(start,f.p.end());
  }
  require(taiHang.size()>4,"missing Tai Hang Road Flyover");
  travel("Tai Hang over roofs",taiHang,true,8,0);
  // Short secondary lanes keep their connection when the main highway
  // reaches grade a few metres earlier or later than the slip road.
  travel("Tuen Mun slip",{{-19176.63,8.67,-7896.16},{-19179.03,9.68,-7890.73},
      {-19180.15,9.58,-7883.79},{-19180.29,9.97,-7868.94},{-19180.35,0,-7862}},true,6,1,2.4f);
  travel("Gloucester beneath Tai Hang",{{2396.1,0,4346.16},{2410.38,0,4338.07},
      {2423.15,0,4329.88},{2430.55,0,4326.13},{2435.95,0,4324.97}},false,6,0);
  travel("Waterloo Road beside flyover",{{1452.88,0,-1060},{1452.36,0,-1050.62},
      {1451.72,0,-1038.85},{1450.65,0,-1019.55}},false,9,0);
  travel("Lok King Street",{{3330.07,0,-8116.7},{3334.29,0,-8110.52},
      {3336.4,0,-8107.43},{3341.1,0,-8103.02},{3346.78,0,-8099.71},{3353.18,0,-8097.93}},false,6,1,.75f);
  travel("Po Kong slip",{{3476.9,0,-2456.1},{3477.8,0,-2461.4},{3476.5,0,-2465.1},
      {3475.2,0,-2468.7},{3473.9,0,-2472.3},{3470.4,0,-2479.3}},false,5,1,.4f);
  // Follow each incoming lane through a two-to-one elevated merge.
  travel("Tai Hang outer merge",{{2526.87,13.85,4352.91},{2522.35,13.71,4349.10},
      {2519.71,13.48,4346.94},{2516.12,12.98,4342.81},{2510.2,12.38,4336.73}},true,6,0);
  travel("Tai Hang inner merge",{{2520.31,13.85,4356.06},{2517.98,13.59,4351.2},
      {2517.01,13.48,4349.09},{2513.95,12.98,4344.49},{2509.05,12.38,4337.56}},true,6,0);
  // Newly lifted highway junctions have a shared surface for the whole
  // merge, even where an arm continues across another source fragment.
  travel("Kong Sham slip",{{-17450.13,27.58,-11553.37},{-17442.45,26.84,-11558.19},
      {-17430.82,25.88,-11564.98},{-17420.22,25.04,-11571.16},{-17416.86,24.88,-11573.13}},true,8,0,3.f);
  travel("Kong Sham through",{{-17446.08,27.71,-11548.62},{-17435.48,26.62,-11557.71},
      {-17424.64,25.56,-11566.68},{-17416.86,24.88,-11573.13}},true,9,0,3.f);
  travel("Tai Hang slip",{{2604.99,13.58,4477.8},{2614.11,14.45,4478.8},
      {2621.87,14.72,4479.65},{2626.7,14.51,4481.2},{2629.89,14.30,4482.35},
      {2635.1,12.8,4486.43}},true,6,0,4.7f);
  travel("Tai Hang through",{{2611.66,13.69,4461.15},{2620.49,15.2,4471.9},
      {2624.91,14.76,4477.28},{2629.89,14.30,4482.35},{2635.1,12.8,4486.43}},true,6,0);
  travel("underpass",{{1317,0,4322},{1325.6,0,4319.3},{1347.6,0,4309.6},{1359.2,0,4303.2},
      {1384.1,0,4293.3},{1406.1,0,4284.6},{1437.4,0,4270.9}},false,12,0);
  travel("main deck",{{1689,7.77,4078.8},{1696,8.1,4079.2},{1710,9,4081},{1730,10,4085.3},
      {1750,10,4092},{1760,10,4094},{1778,9,4101},{1796,7,4106},{1804,5,4107.7},{1815,5,4108.7}},true,10,1);
  travel("joining ramp",{{1686.59,7.62,4085.86},{1693.39,7.99,4084.78},{1696,8.14,4084.34},
      {1704,9,4084.55},{1720,9.5,4086.7},{1750,10,4095},{1778,9,4104},{1796,7,4109},
      {1804,5,4110},{1815,5,4109}},true,9,1);
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
}
