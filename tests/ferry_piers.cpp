#include "navigation.hpp"
#include "pedestrian_tiles.hpp"
#include "ferry_piers.hpp"

namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}

void sailing(){
 int probes=0;
 for(int i=0;i<3;i++){
  const auto&route=ferry::routes()[i];const auto&ship=ferry::spec(i);
  require(route.chain.size()==route.path.size()&&route.length>1000,"short sailing");
  for(int end:{0,1}){
   auto&pier=route.stops[end];float s=end?route.length:0;
   require(distance(pier.berth,route.pos(s))<.002f,"displaced berth");
   for(bool back:{false,true})
    require(dot(pier.axis,route.heading(s,back))>.99999f,"wrong bow at terminal");
   auto handoff=pier.boardingPoint(ship),axis=unit(pier.gate-handoff);
   float gap=dist(handoff,pier.gate)-ferry::pier::half;
   require(dot(axis,out(pier.axis))*pier.side>.99999f&&abs(handoff.y-pier.gate.y)<.001f&&
           gap>1.3f&&gap<2.153f,"gangway misses platform");
  }
  // Sweep a rectangular hull including both bows. Sample the live
  // separated tracks and the full turn outside each island berth.
  for(bool back:{false,true}){
   for(float s=0;s<route.length;s+=.9f){
    auto d=route.heading(s,back);
    if(ferry::lane(route,s)>0){
     auto u=unit(ferry::track(route,s+13,back)-ferry::track(route,s-13,back));
     d=dot(d,u)<0?-u:u;
    }
    auto centre=ferry::track(route,s,back);
    float span=ship.length*.5f+1,beam=ship.beam*.5f+.5f;
    int count=int(ceil(2*span/1.3f));
    for(int j=0;j<=count;j++)for(float x:{-beam,0.f,beam}){
     vec3 q=ferry::toWorld(centre,d,{x,0,mix(-span,span,float(j)/count)});
     require(db.ground(q)<.67f,"ship touches terrain");
     probes++;
    }
   }
  }
 }
 std::cout<<probes<<" hull clearance samples in six directions\n";
}

void publicApron(City&city,const ferry::pier::Approach&walk,vector<vec3>&lane){
 auto shore=lane.back(),axis=unit(horiz(shore-lane[lane.size()-2]));
 require(!walk.landing.empty(),"missing ferry threshold");
 auto end=walk.landing.back()[2];
 float peak=0;
 // Cross either side of the ramp as well as the centre. The eastern
 // edge at Pier 6 used to pass through the pavement and end in grass.
 for(float shift:{0.f,-.85f,.85f,-1.23f,1.23f}){
  auto a=shore-axis*2.f+out(axis)*shift,b=end+axis*.82f+out(axis)*shift;
  for(int direction=0;direction<2;direction++){
   Walker w;w.place(city.surfacePoint(a),0);
   int n=int(ceil(dist(a,b)/.05f));
   for(int j=1;j<=n;j++){
    float old=w.p.y;auto p=mix(a,b,float(j)/n);
    require(w.move(city,horiz(p-w.p))&&dist(w.p,p)<.01f&&w.mode==-1,"blocked edge of pier ramp");
    peak=max(peak,abs(w.p.y-old));
   }
   std::swap(a,b);
  }
 }
 require(peak<.03f,walk.stop.name+" abrupt threshold");
 std::cout<<"  worst 5 cm apron step "<<peak<<" m\n";
 if(walk.stop.building==1109182693||walk.stop.building==1103046964){
  float post=1e6f,pad=1e6f;
  auto home=key(walk.stop.shore);
  for(int x=home.first-1;x<=home.first+1;x++)for(int z=home.second-1;z<=home.second+1;z++)
   for(auto&f:db.traffic.load({x,z}))for(size_t i=1;i<f.p.size();i++){
    auto clearance=[&](vec3 p){return dist(p,foot(p,f.p[i-1],f.p[i]));};
    for(auto p:walk.landing.front())post=min(post,clearance(p));
    for(auto p:walk.landing.back())pad=min(pad,clearance(p));
   }
  require(post>3.5f&&post<8&&pad>1.92f&&pad<6,walk.stop.name+" threshold in traffic");
 }
 for(size_t j=1;j<walk.landing.size();j++)lane.push_back(walk.landing[j][2]);
 if(walk.stop.building==1103121430){
  // Follow the public route west of the station along 250016492.
  for(auto p:{vec3(-382.85f,0,3580.91f),vec3(-389.7f,0,3584.2f),vec3(-392.56f,0,3589.06f),
              vec3(-390.52f,0,3593.09f),vec3(-390.19f,0,3597.28f)})
   lane.push_back(city.surfacePoint(p));
 }else lane.push_back(city.surfacePoint(end+axis*(walk.crossing==2?16.f:5.f)));
}

void upperStair(City&city,const vector<Mesh>&objects){
 vector<vec3> path;
 vector<walkway::Strip> strips;
 for(auto&s:walkway::network().strips)if(s.id==ferry::pier::westStair)strips.push_back(s);
 std::sort(strips.begin(),strips.end(),[](auto&a,auto&b){return a.a.x<b.a.x;});
 for(auto&s:strips){
  if(path.empty()){
   path.push_back(city.surfacePoint(s.a-s.axis()*1.08f));path.push_back(s.a);
   require(abs(s.a.y-path[0].y)<.022f,"stair misses Central quay");
  }
  require(distance(path.back(),s.a)<.02f,"west stair disconnected");
  path.push_back(s.b);
  for(float shift:{0.f,-.48f,.48f}){
   auto offset=out(s.axis())*shift;
   fitout::Passage through(s.a+offset,s.b+offset);
   for(auto&object:objects)require(!through.obstructed(object),"Central 7 west stair obstructed");
  }
 }
 require(path.size()>=3,"missing west stair");
 for(int pass=0;pass<2;pass++){
  Walker w;w.place(path.front(),0,pass?-3:-1);
  for(size_t j=1;j<path.size();j++){
   auto a=path[j-1],b=path[j];
   int n=int(ceil(dist(a,b)/.062f));
   for(int i=1;i<=n;i++){
    auto p=mix(a,b,float(i)/n),before=w.p;
    require(w.move(city,horiz(p-w.p))&&dist(p,w.p)<.012f&&abs(w.p.y-before.y)<.22f,
            "blocked west stair at "+to_string(p.x)+" "+to_string(p.z));
   }
  }
  require(distance(w.p,path.back())<.06f&&w.mode==(pass?-1:-3),"west stair arrival");
  std::reverse(path.begin(),path.end());
 }
}

void crowdRoutes(City&city,const ferry::pier::Approach&walk){
 int count=0;
 for(auto&tile:city.tiles)for(auto&f:tile.second->paths){
  if((f.sub!=1&&f.sub!=23)||(f.flags&8))continue;
  auto&line=ferry::pier::crowdPath(f);
  float length=0;
  for(size_t j=1;j<line.size();j++)length+=distance(line[j],line[j-1]);
  if(length<2.8f)continue; // same eligibility as City::populate
  for(size_t j=1;j<line.size();j++){
   auto a=line[j-1],b=line[j];
   if(any(lessThan(max(a,b),walk.lo))||any(greaterThan(min(a,b),walk.hi)))continue;
   auto side=out(unit(horiz(b-a)));
   int n=int(ceil(dist(a,b)/.16f));
   for(int i=0;i<=n;i++)for(float delta:{0.f,-.41f,.41f}){
    auto p=mix(a,b,float(i)/n)+side*delta;
    if(!walk.near(p))continue;
    for(size_t k=1;k<walk.line.size();k++)for(float s:{-1.f,1.f}){
     auto edge=foot(p,walk.line[k-1]+s*walk.rim[k-1],walk.line[k]+s*walk.rim[k]);
     require(abs(p.y-edge.y)>1.5f||dist(p,edge)>.425f,
             walk.stop.name+" crowd crosses rail on "+to_string(f.id));
    }
   }
  }
  if(&line!=&f.p)count++;
 }
 require(count>0,walk.stop.name+" missing public crowd route");
}

void ticketGates(City&city,const ferry::pier::Approach&walk){
 auto&g=walk.ticket;
 Walker jump;jump.place(city.surfacePoint(g.p),0);
 Controls input;input.jump=true;
 float peak=0;
 for(int i=0;i<105;i++){
  jump.tick(city,input,1.f/120);input.jump=false;
  peak=max(peak,jump.eyeH+jump.jump);
 }
 require(peak>1.82f&&peak<2.11f,"jump through ticket board");
 for(float side:{-1.f,1.f}){
  // The blade must clear a sprint on a slow renderer. Test the hold,
  // lingering in the opening, reversing, and arrival after a clock jump.
  ferry::pier::GateMotion motion;
  auto probe=[&](float t,float z){motion.update(g,g.floor(.47f,z*side)+Y*1.63f,t);};
  probe(0,4);require(motion.open==0,"gate open before approach");
  Mesh closed;motion.draw(closed,g);
  fitout::Passage lane(g.floor(.49f,-1.7f),g.floor(.49f,1.7f));
  require(lane.obstructed(closed),"missing closed gate");
  probe(.12f,2.73f);require(motion.open>0&&motion.open<1,"gate snapped open");
  probe(.32f,1.31f);
  require(motion.open==1&&motion.swing==-side,"gate swings into passenger");
  Mesh open;motion.draw(open,g);
  require(!open.transparent.empty(),"missing glass leaves");
  for(float shift:{0.f,-.74f,.74f}){
   auto a=g.floor(shift,side*1.46f),b=g.floor(shift,-side*1.46f);
   require(!fitout::Passage(a,b).obstructed(open),"gate blade into open lane");
   Walker w;w.place(city.surfacePoint(a),0);
   for(int i=1;i<=55;i++){
    auto p=mix(a,b,float(i)/55);
    require(w.move(city,horiz(p-w.p))&&dist(p,w.p)<.012f&&w.mode==-1,"gate passage blocked");
   }
  }
  probe(1.47f,.15f);probe(3.43f,-.89f);probe(4.31f,.23f);
  require(motion.open==1&&motion.swing==-side,"gate closes on reversing passenger");
  probe(5.33f,4);require(motion.open==1,"missing gate hold");
  probe(5.84f,4);require(motion.open>0&&motion.open<1,"gate snapped shut");
  probe(6.41f,4);require(motion.open==0,"gate still open");
  probe(1800,.5f);require(motion.open==1,"arrival inside closed gate");
  Walker w;w.place(city.surfacePoint(g.floor(0,side*.17f)),0);
  bool stopped=false;
  for(int j=0;j<26;j++)if(!w.move(city,g.r*(side*.054f))){stopped=true;break;}
  require(stopped&&dist(w.p,g.p)<1.f,"walker through card reader");
 }
}

void approach(City&city,const ferry::pier::Approach&walk,const Pack&models){
 auto&stop=walk.stop;
 city.tiles.clear();pedestrianTiles(city,stop.shore);pedestrianTiles(city,stop.gate);
 crowdRoutes(city,walk);
 vector<Mesh> objects;
 for(int lod:{0,1,2}){
  auto&pier=objects.emplace_back();
  ferry::pierMesh(pier,key((stop.shore+stop.gate)*.5f),lod);
  require(!pier.idx.empty(),"empty pier");
  if(lod==2)std::cout<<stop.name<<" "<<pier.idx.size()/3<<" faces, "<<pier.boxes.size()<<" fixtures\n";
 }
 int layer=stop.building==1108244376?24:stop.building==1103121045?59:
           stop.building==1103121206?60:stop.building==1103121430?61:0;
 if(layer){
  Landmark site;site.building=stop.building;site.layer=layer;
  site.supports=models.load({layer,1});site.grade=layer==24?3.7f:4.1f;site.cornice=15;
  for(int lod:{0,1})objects.push_back(site.geometry(models,lod,true));
 }

 // Include the public elevated walk network, whose stairs and canopies
 // are generated independently of the waterfront landmark itself.
 for(auto&entry:city.tiles){
  auto k=entry.first;
  if(dist(center(k),stop.shore)>145)continue;
  auto&routes=entry.second->bridges;
  routes.compose(k);
 }
 if(layer==61)upperStair(city,objects);
 ticketGates(city,walk);
 for(auto&entry:city.tiles)for(auto&item:entry.second->bridges.elevated.parts)
  objects.push_back(std::move(item.second.m));
 auto lane=walk.line;lane[0]=stop.gate;
 publicApron(city,walk,lane);
 for(int pass=0;pass<2;pass++){
  Walker w;w.place(lane.front(),0);
  for(size_t j=1;j<lane.size();j++){
   auto a=lane[j-1],b=lane[j];vec3 right=out(unit(horiz(b-a)));
   if(!pass)for(auto offset:{0.f,-.74f,.74f}){
    fitout::Passage open(a+right*offset,b+right*offset);
    int index=0;
    for(auto&object:objects){
     require(!open.obstructed(object),stop.name+" mesh "+to_string(index)+" across approach "+to_string(j));
     index++;
    }
   }
   int count=int(ceil(dist(a,b)/.063f));
   for(int k=1;k<=count;k++){
    auto p=mix(a,b,float(k)/count),q=w.p;
    bool ok=w.move(city,horiz(p-w.p));
    if(!ok||dist(w.p,p)>.02f||abs(w.p.y-q.y)>.05f||w.mode!=-1){
     std::cerr<<stop.name<<" stopped at "<<q.x<<" "<<q.y<<" "<<q.z<<" to "<<p.x<<" "<<w.p.y<<" "<<p.z<<" layer "<<w.mode<<"\n";
     require(false,"disconnected pier");
    }
   }
   require(distance(w.p,b)<.028f,stop.name+" missed landing");
  }
  std::reverse(lane.begin(),lane.end());
 }
 auto handoff=stop.boardingPoint(ferry::spec(walk.crossing));
 auto dir=unit(horiz(handoff-stop.gate));
 // Probe across the waiting bay as well as along the approach. A post
 // beside the ramp can otherwise pass a centreline-only walking test.
 for(float shift:{0.f,-.74f,.74f}){
  auto side=stop.axis*shift;
  fitout::Passage through(stop.gate+side,handoff+side);
  for(auto&object:objects)require(!through.obstructed(object),stop.name+" obstructed boarding bridge");
 }
 Walker w;w.place(stop.gate,0);
 bool stopped=false;
 for(int i=0;i<60;i++)if(!w.move(city,dir*.055f)){stopped=true;break;}
 require(stopped&&dist(w.p,stop.gate)>.65f&&dist(w.p,stop.gate)<1.56f,"unprotected water");
}
}
int main(){
 db.init();surface::load();sailing();City city;Pack models;models.open("landmarks");
 for(auto&walk:ferry::pier::approaches())approach(city,walk,models);
}
