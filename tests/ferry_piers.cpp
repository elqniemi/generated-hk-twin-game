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

// Simulate public passage without starting a fresh walker at each bend.
// Probe the actual rendered surfaces too. A survey span on its own does
// not establish that its canopy, the adjacent terminal or the quay is open.
void centralWalks(City&city,const Pack&models){
 using ferry::arcade::local;
 using ferry::arcade::point;
 city.tiles.clear();
 auto&pier=ferry::pier::approaches()[4];
 for(auto q:{point(0,0,0),point(-60,0,-62),point(60,0,-55),point(-12,0,153),point(-79,0,310)})
  pedestrianTiles(city,q);
 vector<std::pair<string,Mesh>> meshes;
 for(auto&entry:city.tiles){
  auto k=entry.first;
  if(dist(center(k),point(0,0,0))>240&&dist(center(k),point(-40,0,250))>235)continue;
  auto&t=*entry.second;
  t.bridges.compose(k);
  t.survey=streets::Map();t.survey.load(k);
  t.roads=highways::load(k);t.bank.filter(t.roads);
  Groups roads,fixtures,nearby;
  streets::Build{t.survey,roads,fixtures,nearby,2}.create(t.roads,&t.posts.items,&t.shopLimits);
  for(auto&f:t.roads)if(f.k==2)Surface::road(roads.get(at((f.p.front()+f.p.back())*.5f,0),38.f),f,1,&t.survey);
  bearings::survey().collision(k,[&](vec3 a,vec3 b,float radius,float height){
   t.shopLimits.push_back({a,b,radius,height});
  });
  t.footway.build(t.posts.items,t.shopLimits);
  auto collect=[&](Groups&items,const string&what){
   for(auto&part:items.parts)meshes.emplace_back(what,std::move(part.second.m));
  };
  collect(t.bridges.elevated,"pedestrian deck");
  collect(roads,"road");collect(fixtures,"fixture");collect(nearby,"street");
 }
 for(int layer:{61,62,63}){
  Landmark site;site.layer=layer;site.supports=models.load({layer,1});site.grade=4.1f;site.cornice=15;
  for(int lod:{0,1})meshes.emplace_back("landmark "+to_string(layer)+" lod "+to_string(lod),site.geometry(models,lod,true));
 }
 auto&approach=meshes.emplace_back("approach",Mesh());
 ferry::pierMesh(approach.second,key((pier.stop.shore+pier.stop.gate)*.5f),2);
 int moves=0;
 auto step=[&](Walker&w,vec3 p,float tolerance,u32 id){
  auto before=w.p;
  if(!w.move(city,horiz(p-w.p))||dist(p,w.p)>.013f||abs(w.p.y-p.y)>tolerance||abs(w.p.y-before.y)>.298f){
   auto a=local(before),b=local(p);
   std::cerr<<"route "<<id<<" at local "<<a.x<<" "<<before.y<<" "<<a.y<<" to "
            <<b.x<<" "<<p.y<<" "<<b.y<<" reached "<<w.p.y<<" layer "<<w.mode<<"\n";
   require(false,"blocked public ferry passage");
  }
  ++moves;
 };
 auto checkMesh=[&](vec3 a,vec3 b,u32 id){
  fitout::Passage through(a,b);
  for(auto&m:meshes)if(through.obstructed(m.second)){
   auto p=local(a),q=local(b);
   std::cerr<<m.first<<" crosses route "<<id<<" between "<<p.x<<" "<<a.y<<" "<<p.y
            <<" and "<<q.x<<" "<<b.y<<" "<<q.y<<"\n";
   require(false,"obstruction across ferry walk");
  }
 };
 int strips=0;
 for(auto&s:walkway::network().strips){
  auto p=local(s.mid());
  if(s.id!=290065356&&(abs(p.x)>70||p.y>30||p.y< -71))continue;
  bool ground=ferry::arcade::groundRoute(s.id);
  auto a=ground?city.surfacePoint(s.a):s.a,b=ground?city.surfacePoint(s.b):s.b;
  checkMesh(a,b,s.id);
  for(int dir=0;dir<2;dir++){
   Walker w;w.place(a,0,ground?-1:-3);
   int n=int(ceil(dist(a,b)/.081f));
   for(int i=1;i<=n;i++){
    auto q=mix(a,b,float(i)/n);
    step(w,ground?city.surfacePoint(q):q,ground?.12f:.356f,s.id);
   }
   std::swap(a,b);
  }
  ++strips;
 }
 require(strips>=228,"missing ferry walk links");
 // From the public gangway to the street, then up each return stair.
 // Follow the measured order of links at each change of level, including
 // the full footbridge and a street stair on the far side of the road.
 using Path=vector<vec3>;
 auto chain=[&](Path&path,std::initializer_list<u32> ids){
  for(u32 id:ids){
   vector<const walkway::Strip*> parts;
   for(auto&s:walkway::network().strips)if(s.id==id)parts.push_back(&s);
   require(!parts.empty(),"missing route "+to_string(id));
   bool first=true;
   while(!parts.empty()){
    size_t index=0;float best=1e6f;vec3 from{},to{};
    for(size_t j=0;j<parts.size();j++){
     auto p=parts[j]->a,q=parts[j]->b;
     if(distance(q,path.back())<distance(p,path.back()))std::swap(p,q);
     if(distance(p,path.back())<best){best=distance(p,path.back());index=j;from=p;to=q;}
    }
    if(best>(first?3.4f:.043f))throw std::runtime_error("route join "+to_string(id)+" gap "+to_string(best));
    if(best>.015f)path.push_back(from);
    path.push_back(to);first=false;
    parts.erase(parts.begin()+index);
   }
  }
 };
 auto ground=[&](float x,float z){return city.surfacePoint(point(x,0,z));};
 Path gate=pier.line;gate[0]=pier.stop.gate;
 for(size_t j=1;j<pier.landing.size();j++)gate.push_back(pier.landing[j][2]);
 auto follow=[&](Path path,int label,bool endOnDeck=false){
  for(int direction=0;direction<2;direction++){
   Walker w;w.place(path.front(),0,direction&&endOnDeck?-3:-1);
   for(size_t j=1;j<path.size();j++){
    auto a=path[j-1],b=path[j];
    if(!direction)checkMesh(a,b,label);
    int n=int(ceil(dist(a,b)/.076f));
    for(int i=1;i<=n;i++)step(w,mix(a,b,float(i)/n),.375f,label);
    require(distance(w.p,b)<.206f,"wrong ferry landing "+to_string(label)+" node "+to_string(j));
   }
   std::reverse(path.begin(),path.end());
  }
 };
 auto cityExit=[&](Path&path){
  chain(path,{290065357,290065358,290065356,290065359,290065367,290065364,290065366,
              290065376,290065377,250011393,290066844,250011336,250011887});
  path.push_back(ground(-92.1f,300.f));
 };
 for(int side:{0,1}){
  Path route=gate;
  route.push_back(ground(-58.75f,-19.4f));
  if(!side){
   // Follow the outside of the boarding ramp, then turn behind its
   // guardrail. A direct diagonal would cut through the ticket lane.
   route.push_back(ground(-62.02f,-26.18f));route.push_back(ground(-65.99f,-27.18f));
   chain(route,{250019842,250019837,250019850});
  }else{
   route.push_back(ground(-49.f,-23.3f));route.push_back(ground(-31.59f,-26.7f));
   chain(route,{250019843,250020636,250019844,250019825});
  }
  chain(route,{250019846,250019631,250019849,250019845,250019848,250019836,250019834});
  cityExit(route);follow(route,side?843:842);
 }
 Path street=gate;
 for(auto p:{ground(-58.f,-16.5f),ground(-51.68f,-16.5f),ground(-51.68f,-8.51f),
             ground(-51.7f,-2.71f),ground(-54.15f,-2.69f)})street.push_back(p);
 Path arcade(street.begin(),street.end()-1);
 // Start at the public clock view. The pedestrian railing stops left
 // of the clock. Cross at its open end and turn into the colonnade.
 for(auto p:{ground(-31.f,-2.9f),ground(-8.14f,-3.04f),ground(-8.14f,5.25f),
             ground(-8.14f,13.61f),ground(-8.14f,28.48f),
             city.surfacePoint({-339.72f,0,3647.07f})})arcade.push_back(p);
 follow(arcade,7);
 chain(street,{250019633,250019833});
 cityExit(street);follow(street,633);
 follow({ground(0,13.f),ground(0,6.f),ground(0,-3.15f),ground(0,-12.f),ground(0,-18.f)},491);
 for(auto&landing:ferry::pier::landings){
  if(landing.id==250019843)continue; // included in the return to the city
  float shore=landing.shore(landing.x);
  Path path{ground(landing.x,shore+1.2f),ground(landing.x,.5f*(shore+landing.front))};
  chain(path,{landing.id});
  follow(path,landing.id,true);
 }
 int active=0,upper=0;
 auto&net=walkway::network();
 for(auto&entry:city.tiles)for(auto&f:entry.second->paths){
  if(f.sub!=1||(f.flags&8))continue;
  float l=0;
  for(size_t j=1;j<f.p.size();j++)l+=distance(f.p[j-1],f.p[j]);
  if(l<2.8f)continue; // same eligibility as City::populate
  for(auto index:net.near(entry.first)){
   auto&s=net.strips[index];
   if(f.id!=s.id)continue;
   auto q=local(s.mid());
   if(abs(q.x)>69||q.y>8||q.y< -62||ferry::arcade::groundRoute(s.id))continue;
   for(float shift:{0.f,-.41f,.41f}){
    auto p=s.mid()+out(s.axis())*shift;
    float y=ferry::pier::crowdFloor(f,p,city.surfaceHeight(p));
    require(abs(y-s.height(.5f))<.021f,"passenger sunk into gallery on "+to_string(f.id));
    ++active;if(y>10.f)++upper;
   }
  }
 }
 require(active>180&&upper>90,"incomplete passenger coverage");
 std::cout<<strips<<" public ferry links, "<<moves<<" player movements through Central\n";
}
}
int main(){
 db.init();surface::load();sailing();City city;Pack models;models.open("landmarks");
 for(auto&walk:ferry::pier::approaches())approach(city,walk,models);
 centralWalks(city,models);
}
