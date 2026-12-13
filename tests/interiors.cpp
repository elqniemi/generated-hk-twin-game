// Standalone production integration tests. See docs/interiors.md for commands.
#include "interiors.hpp"
#include <chrono>
#include <iomanip>

namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}
double seconds(){
 return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
struct Site{Key tile;u32 id;int use;};
const Site mikiki{{20,-11},1810061182,indoor::Mall},dragon{{-4,-9},1108245695,indoor::Mall},
 temple{{19,-16},1109609301,indoor::Mall},office{{0,26},1810069947,indoor::Office},
 home{{3,-1},1108234277,indoor::Home},retail{{3,-1},1108246239,indoor::Mall},
 hotel{{8,13},1108247334,indoor::Hotel};
struct Test {
 City city;Walker w;Interiors rooms;
 int cases=0,doors=0,layouts=0;
 void init(){db.init();rooms.init();require(!rooms.data.index.empty(),"missing indoor pack");}
 Feature&load(Site site){
  rooms.reset();city.tiles.clear();
  for(int x=site.tile.first-1;x<=site.tile.first+1;x++)
   for(int z=site.tile.second-1;z<=site.tile.second+1;z++){
    auto&t=city.tiles[{x,z}];t=std::make_unique<Tile>();t->k={x,z};t->lod=2;
    t->buildings=db.blocks.load(t->k);
   }
  for(auto&f:city.tiles[site.tile]->buildings)if(f.id==site.id)return f;
  throw std::runtime_error("missing block "+to_string(site.id));
 }
 void arrive(Site site){
  auto&f=load(site);
  // Start on a real piece of unoccupied ground, facing the target.
  for(size_t j=0;j<f.p.size();j++){
   vec3 a=f.p[j],b=f.p[(j+1)%f.p.size()];
   if(dist(a,b)<1.5f)continue;
   vec3 normal=out(unit(horiz(a-b)));
   for(float t:{.5f,.2f,.8f}){
    vec3 q=db.floorPoint(mix(a,b,t)+normal*1.35f);
    if(w.insideBuilding(city,q,.26f))continue;
    w.place(q,yawOf(-normal));
    if(rooms.near(city,w).f!=&f)continue;
    std::cout<<"--ground "<<std::setprecision(4)<<q.x<<" "<<q.z<<" "<<w.yaw<<" 0    "<<rooms.prompt(city,w)<<"\n";
    w.flying=true;require(rooms.prompt(city,w).empty(),"flight entry");w.flying=false;
    w.mode=0;require(rooms.prompt(city,w).empty(),"station entry");w.mode=-1;
    require(!rooms.prompt(city,w).empty(),"no prompt");
    require(rooms.interact(city,w)&&rooms.active(),"could not enter");
    require(rooms.survey.use==site.use,"wrong building category "+to_string(site.id));
    require(rooms.plan.free(w.p)&&rooms.atExit(w.p),"invalid street arrival");
    require(!rooms.title().empty()&&!rooms.subtitle().empty(),"no HUD");
    Camera cam;w.setCamera(cam);rooms.camera(cam);require(cam.interior==1,"weather intrusion");
    cases++;return;
   }
  }
  throw std::runtime_error("no street access "+to_string(site.id));
 }
 void exit(){
  auto original=rooms.street.p;
  w.place(rooms.plan.exit.spawn(),0);
  require(rooms.interact(city,w)&&!rooms.active(),"E exit");
  require(distance(original,w.p)<.001f&&w.mode==-1,"incorrect street return");
  require(rooms.title().empty()&&rooms.subtitle().empty(),"stale title");
 }
 void walkRoute(const Path&path){
  require(!path.points.empty(),"no indoor route");
  for(vec3 q:path.points){
   vec3 delta=q-w.p;
   int count=max(1,int(ceil(length(delta)/.07f)));
   for(int i=0;i<count;i++)require(rooms.plan.advance(w.p,delta/float(count)),"route obstructed");
   require(dist(w.p,q)<.031f,"route drift");
   w.p=q;
  }
 }
 void thresholds(){
  // Give an isolated long block to a distant, low-detail tile. No other
  // shop fronts should influence the distance and facing tests.
  auto f=load(home);
  city.tiles.clear();Key k{78,72};
  f.id=0x5ca7a26f;f.sub=0;f.shops.clear();f.name="";f.a=0;f.b=16;f.flags=5;
  f.p={{11,0,6},{-11,0,6},{-11,0,-6},{11,0,-6}};
  auto&t=city.tiles[k];t=std::make_unique<Tile>();t->lod=0;t->k=k;t->buildings.push_back(f);
  for(size_t i=0;i<f.p.size();i++){
   auto a=f.p[i],b=f.p[(i+1)%f.p.size()],normal=out(unit(a-b));
   auto mid=(a+b)*.5f;
   w.place(mid+normal*3.451f,yawOf(-normal));
   require(!rooms.near(city,w).f,"entry beyond range");
   w.place(mid+normal*3.449f,yawOf(normal));
   require(!rooms.near(city,w).f,"entry facing away");
   w.yaw=yawOf(-normal);
   auto target=rooms.near(city,w);
   require(target.f&&target.f->id==f.id&&dist(target.p,mid)<.002f,"missed loaded edge");
   w.mode=-2;require(!rooms.near(city,w).f,"underground street entry");
   w.mode=-1;w.p.y=17;require(!rooms.near(city,w).f,"entry above roof");
   w.p.y=-3.12f;require(!rooms.near(city,w).f,"entry below foundation");
   w.place(mid+normal*.42f+Y*6.4f,yawOf(-normal),i%2?-4:-3);
   Walker before=w;
   require(rooms.interact(city,w)&&rooms.plan.level==2,"elevated floor entry");
   require(rooms.plan.free(w.p)&&rooms.atExit(w.p),"unsafe bridge landing");
   require(rooms.interact(city,w)&&!rooms.active(),"immediate E departure");
   require(w.mode==before.mode&&distance(w.p,before.p)<.001f&&dot(forward(w.yaw),normal)>.999f,
           "lost return deck or orientation");
  }
  // Standing behind a partition cannot operate a nearby lift or exit.
  auto&p=rooms.plan;p.shell=f.p;
  p.add(Z*1.371f,X,8,.117f);
  p.exit={vec3(0),Z,true};p.landings.push_back(p.exit);
  require(rooms.atExit(Z*.87f)&&rooms.atLift(Z*.87f),"missing clear interaction");
  require(p.free(Z*1.717f)&&!rooms.atExit(Z*1.717f)&&!rooms.atLift(Z*1.717f),"interaction through wall");
  vec3 start=Z*.674f;
  p.advance(start,Z*3.71f);
  require(start.z<1.097f&&p.free(start),"large movement crossed partition");
  rooms.reset();city.tiles.clear();
 }
 void shopFixtures(){
  // Large synthetic bays isolate trade inference from the live tenant list.
  struct Case{const char*name;int trade,service,fixture;};
  for(auto spec:{Case{"Bank of Example",indoor::Market,indoor::Branch,indoor::CashMachine},
                 Case{"洗衣店",indoor::Market,indoor::Laundry,indoor::WasherDryer},
                 Case{"Hair Salon",indoor::Fashion,indoor::Salon,indoor::SalonChair},
                 Case{"書局",indoor::Market,indoor::Bookshop,indoor::Books},
                 Case{"Burger",indoor::Takeaway,indoor::FastFood,indoor::Counter}}){
   indoor::Plan plan;
   indoor::Unit u;
   u.name=spec.name;u.kind=spec.trade;u.service=indoor::business(u.name,u.kind);
   require(u.service==spec.service,"incorrect shop fit-out "+u.name);
   u.w=6;u.d=8;u.r=X;u.n=out(u.r);u.id=9001;u.gap=2;
   u.p={u.local(-3,0),u.local(3,0),u.local(3,8),u.local(-3,8)};
   plan.shell=u.p;plan.furnish(u);
   bool found=false;
   for(auto&f:plan.props){
    if(f.type==spec.fixture&&f.service==spec.service&&f.owner==u.id)found=true;
    require(!indoor::Solid{f.p,f.r,f.w*.5f,f.d*.5f}.hits(u.local(0,.52f),.31f),"blocked shop "+u.name);
   }
   require(found,"missing shop fixture "+u.name);
  }
 }
 void transfer(){
  // Try the real surveyed stairs in a mapped shopping centre. Copy a
  // gate before changing floors since loadFloor replaces the whole plan.
  auto&p=rooms.plan;
  for(auto g:p.landings)if(g.stairs){
   w.place(g.spawn(),yawOf(-g.n));
   auto here=rooms.landing(w.p);if(!here||!here->stairs)continue;
   int level=p.level,dest=rooms.destination(g,w.p);
   require(!rooms.atExit(w.p)&&rooms.prompt(city,w).find("Stairs")!=string::npos,"stair prompt");
   require(rooms.interact(city,w)&&rooms.plan.level==dest&&abs(dest-level)==1,"stair transition");
   require(p.free(w.p)&&!rooms.route(w).points.empty(),"no egress from stair arrival");
   rooms.floor(city,w,level-dest);
   require(p.level==level&&p.free(w.p),"return from stair transition");
   stairsChecked++;return;
  }
 }
 void privateRooms(bool hotel){
  auto&p=rooms.plan;
  int tested=0;
  for(auto&u:p.units)if(u.privateRoom&&u.ensuite==hotel){
   vec3 q=u.local(0,.52f);
   require(p.free(q),"blocked private room");
   w.place(q,yawOf(u.n));rooms.update(city,w);
   require(rooms.room>=0&&p.units[rooms.room].id==u.id,"incorrect private-room title");
   if(hotel){
    std::set<int> fittings;
    for(auto&f:p.props)if(f.owner==u.id)fittings.insert(f.type);
    require(fittings.count(indoor::Shower)&&fittings.count(indoor::WC)&&fittings.count(indoor::Vanity),
            "incomplete hotel washroom");
    require(p.segment(u.local(0,-.497f),q),"suite door blocked");
   }else require(u.suite>0&&!u.gap,"second public door to private room");
   walkRoute(rooms.route(w));require(rooms.atExit(w.p),"private egress");
   tested++;
  }
  require(tested>0,hotel?"missing hotel en-suite":"missing linked rooms");
  std::cout<<tested<<(hotel?" hotel en-suites":" linked rooms")<<" walked to exit\n";
 }
 int stairsChecked=0;
 void towerTransfers(){
  auto&p=rooms.plan;
  auto landings=p.landings;
  int visited=0;
  for(auto g:landings)if(g.tower>=0){
   auto&upper=rooms.towers.parts.at(g.tower);
   w.place(g.spawn(),yawOf(g.n));
   require(p.free(w.p)&&rooms.atLift(w.p)&&!rooms.atExit(w.p),"unsafe podium transfer");
   require(!rooms.route(w).points.empty(),"transfer outside exit network");
   auto name=indoor::english(p.towerNames.at(g.tower));
   require(rooms.prompt(city,w).find(name)!=string::npos,"missing tower label");
   require(rooms.interact(city,w)&&p.level==upper.survey.first,"failed tower lift");
   require(rooms.currentBuilding().id==upper.building.id&&abs(p.y-upper.building.a)<.01f,"wrong tower footprint or height");
   require(p.free(w.p)&&!rooms.route(w).points.empty(),"tower arrival unreachable");
   rooms.floor(city,w,-1);
   require(rooms.currentBuilding().id==mikiki.id&&p.free(w.p),"tower missed its podium");
   rooms.floor(city,w,-999);
   if(p.level!=0)rooms.floor(city,w,-p.level);
   require(!p.level&&rooms.towers.current<0,"tower return to street deck");
   visited++;
  }
  require(visited>0,"missing towers above mall");
  std::cout<<visited<<" podium to tower transfers and returns\n";
 }
 void checkFloor(int mapped=0){
  auto&p=rooms.plan;
  // A new public survey may fill previously blank wings. Verify both
  // the original coverage floor and the entire current set of observations.
  int observed=0;
  auto&source=rooms.currentSurvey();
  auto it=source.observations.find(p.level-source.first);
  if(it!=source.observations.end())for(const auto&f:it->second)if(f.k==indoor::Room)observed++;
  require(p.mapped>=mapped&&p.mapped==observed,"mapped room count "+rooms.title()+" got "+to_string(p.mapped));
  require(p.exit.valid&&p.free(w.p)&&!p.props.empty(),"empty or invalid floor");
  indoor::Plan::Grid grid(p);
  int region=grid.component(p.exit.spawn());require(region>0,"invalid exit");
  if(p.lift.valid){
   require(grid.component(p.lift.spawn())==region,"lift cut off");
   require(rooms.atLift(p.lift.spawn())&&!rooms.atExit(p.lift.spawn()),"ambiguous lift action");
   w.place(p.exit.spawn(),yawOf(p.exit.n));
   walkRoute(rooms.route(w,true));require(rooms.atLift(w.p),"wrong lift route target");
   walkRoute(rooms.route(w));require(rooms.atExit(w.p),"no lift egress");
  }
  int checked=0;
  for(auto&u:p.units){
   if(u.kind==indoor::Stairs||u.kind==indoor::Elevator||u.open)continue;
   auto q=u.local(0,.52f);
   require(grid.component(q)==region,"isolated room "+u.name+" "+rooms.title());
   doors++;checked++;
  }
  require(checked>0,"missing rooms");
  // Move inside a real room with the same collision resolver as tick, then
  // follow the generated egress path back out to the door.
  for(auto&u:p.units)if(!u.open&&u.gap>.94f&&p.segment(u.local(0,-.52f),u.local(0,.54f))){
   w.place(u.local(0,-.52f),yawOf(-u.n));
   Controls go;go.fwd=1;
   for(int i=0;i<17;i++)rooms.tick(city,w,go,1.f/45);
   rooms.update(city,w);
   require(insidePoly(u.p,w.p)&&rooms.room>=0,"door not walkable");
   require(rooms.atExit(w.p)||!rooms.exitHint.empty(),"missing exit direction");
   walkRoute(rooms.route(w));
   require(rooms.atExit(w.p),"wrong path target");break;
  }
  for(int j=0;j<20;j++){
   w.yaw=j*1.04f;Controls move;move.fwd=1;move.super=true;move.jump=(j%3)==1;move.duck=(j%7)==0;
   for(int i=0;i<32;i++){
    rooms.tick(city,w,move,1.f/30);
    require(p.free(w.p),"escaped or intersecting solid "+to_string(w.p.x)+" "+to_string(w.p.z));
    require(abs(w.p.y-p.y)<.001f,"left floor height");
   }
  }
  std::cout<<rooms.title()<<"  "<<checked<<" accessible rooms, "<<p.props.size()<<" fixtures\n";
  layouts++;
 }
 // Exercise the real GPU upload path, the distance-limited cache and the
 // shared shaders. Run only on request, leaving the default test headless.
 void render(bool captures,int frames){
  require(glfwInit(),"GLFW init");
  glfwWindowHint(GLFW_VISIBLE,0);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
  const int width=1280,height=768;
  auto*window=glfwCreateWindow(width,height,"Indoor test",nullptr,nullptr);require(window,"no GL window");
  glfwMakeContextCurrent(window);glewExperimental=true;require(glewInit()==GLEW_OK,"GLEW init");
  while(glGetError()!=GL_NO_ERROR){}
  {
   Renderer r;r.init();r.resize(width,height);r.weather=1;r.time=3;
   city.crowd.load();
   auto frame=[&](){
    PacketList::enabled=r.quality==0&&!std::getenv("HARBOUR_NO_PACKETS");
    rooms.update(city,w);w.setCamera(r.cam,0,70);rooms.camera(r.cam);
    r.begin();rooms.draw(r);r.finish();glFinish();
    require(glGetError()==GL_NO_ERROR,"GL error");
    require(r.triangles>500&&r.triangles<400000&&r.draws<205,"geometry budget");
    require(rooms.scene.resident<115,"excessive streamed cells");
   };
   auto scene=[&](string name){
    require(rooms.plan.free(w.p),"camera in object "+name);
    r.quality=2;r.ratio=1;r.time=3;r.resize(width,height);
    frame();
    if(captures)r.capture("shots/interiors-"+name+".png");
    std::cout<<name<<"  "<<r.triangles<<" triangles, "<<r.draws<<" draws, "<<rooms.scene.resident<<" cells\n";
    if(!frames)return;
    for(int quality:{0,2}){
     r.quality=quality;r.ratio=quality?1:.58f;r.resize(width,height);
     frame();frame();
     double start=seconds();
     for(int j=0;j<frames;j++){
      r.time+=1.f/30;frame();require(!rooms.scene.rebuilt,"unnecessary static rebuild");
     }
     double dt=seconds()-start;
     std::cout<<"  Q"<<quality<<"  "<<r.w<<"x"<<r.h<<"  "<<dt*1000/frames<<" ms/frame, "<<frames/dt<<" fps\n";
    }
   };
   auto place=[&](const indoor::Unit&u,float x,float depth,float yaw,float pitch){
    w.place(u.local(x,u.privateRoom?max(depth,.42f):depth),yawOf(-u.n)+yaw);w.pitch=pitch;
   };
   auto unit=[&](int kind)->const indoor::Unit&{
    for(auto&u:rooms.plan.units)
     if(u.kind==kind&&u.w>3.64f&&u.d>3.15f&&rooms.plan.free(u.local(0,u.privateRoom?.42f:.24f)))return u;
    throw std::runtime_error("no camera bay");
   };
   arrive(mikiki);
   auto&cafe=rooms.plan.units.at(4);
   place(cafe,-1,-2.35f,1.37f,-.059f);scene("mall");
   place(cafe,0,.37f,0,-.14f);scene("cafe");
   place(rooms.plan.units.at(27),.3f,-3.1f,.1f,.04f);scene("tea");
   // Move across cell boundaries and turn around on the way to the exit.
   // This exercises eviction, re-entry and the visible room set on a live
   // floor, separately from the warmed, fixed-camera benchmark samples.
   {
    auto route=rooms.route(w);
    require(route.points.size()>2,"empty rendered egress");
    r.quality=0;r.ratio=.58f;r.resize(width,height);
    size_t rebuilds=0;
    for(size_t i=1;i<route.points.size();i++){
     vec3 a=route.points[i-1],b=route.points[i];
     w.place(b,yawOf(i%2?a-b:b-a));frame();
     rebuilds+=rooms.scene.rebuilt;
    }
    require(rooms.atExit(w.p)&&rebuilds,"egress streaming");
   }
   arrive(dragon);rooms.floor(city,w,8);
   place(rooms.plan.units.at(6),-.5f,-2.26f,.23f,-.013f);scene("food");
   arrive(office);rooms.floor(city,w,3);
   place(unit(indoor::Work),0,.24f,.16f,-.148f);scene("office");
   place(unit(indoor::Meeting),0,.24f,-.1f,-.164f);scene("meeting");
   arrive(home);rooms.floor(city,w,1);
   place(unit(indoor::Living),0,.24f,-.16f,-.19f);scene("home");
   place(unit(indoor::Bed),0,.24f,.17f,-.16f);scene("bedroom");
   if(captures){
    place(unit(indoor::Kitchen),0,.24f,0,-.14f);scene("kitchen");
    place(unit(indoor::Washroom),0,.24f,0,-.16f);scene("bath");
    for(auto&u:rooms.plan.units)if(u.studio&&rooms.plan.free(u.local(0,.224f))){
     place(u,0,.224f,0,-.157f);scene("studio");break;
    }
    auto g=rooms.plan.lift;
    require(g.valid,"missing residential lift");
    for(float d:{4.1f,3.54f,2.95f,2.48f,1.98f}){
     vec3 pos=g.p+g.n*d;
     if(!rooms.plan.free(pos,.35f)||!rooms.plan.segment(pos,g.spawn()))continue;
     w.place(pos,yawOf(-g.n));w.pitch=-.11f;scene("lift");break;
    }
    arrive(hotel);scene("hotel-lobby");
    place(unit(indoor::Reception),0,.24f,0,-.153f);scene("reception");
    rooms.floor(city,w,4);
    place(unit(indoor::Bed),0,.24f,0,-.153f);scene("suite");
    for(auto&u:rooms.plan.units)if(u.ensuite&&rooms.plan.free(u.local(0,-.78f))){
     w.place(u.local(0,-.78f),yawOf(-u.n));w.pitch=-.19f;scene("ensuite");break;
    }
   }
   rooms.reset();
  }
  glfwDestroyWindow(window);glfwTerminate();
 }
 void mapped(){
  int levels=0,roomsLoaded=0;
  for(auto&[key,dir]:rooms.data.index){
   std::set<u32> members;
   u32 id=0;
   for(auto&v:rooms.data.load(key)){
    if(v.k==indoor::Building)id=v.id;
    if(v.k==indoor::Room)members.insert(id);
   }
   if(members.empty())continue;
   for(auto&f:db.blocks.load(key))if(members.count(f.id)){
    indoor::Survey survey;survey.read(rooms.data,key,f);
    for(auto&[level,observations]:survey.observations){
     int count=0;for(auto&r:observations)if(r.k==indoor::Room)count++;
     if(!count)continue;
     auto&p=rooms.plan;p.build(f,survey,level,f.p[0]);
     require(p.mapped==count,"lost mapped room in "+survey.name);
     int slot=0;
     for(const auto&v:observations)if(v.k==indoor::Room){
      auto&u=p.units.at(slot++);
      require(u.mapped&&u.id==v.id&&u.p.size()==v.p.size(),"replaced source polygon");
      require(v.name.empty()||u.name==v.name,"changed survey label "+v.name);
      require(u.front==int(v.a)&&dist(u.door,mix(v.p[u.front],v.p[(u.front+1)%v.p.size()],v.b))<.001f,
              "shifted surveyed doorway "+v.name);
      for(size_t j=0;j<v.p.size();j++)require(dist(v.p[j],u.p[j])<.001f,"shifted survey vertex");
     }
     require(p.exit.valid&&p.free(p.exit.spawn()),"invalid mapped spawn in "+survey.name);
     require(rooms.atExit(p.exit.spawn()),"unusable mapped departure "+survey.name);
     if(p.lift.valid){
      require(rooms.atLift(p.lift.spawn())&&!rooms.atExit(p.lift.spawn()),"ambiguous surveyed lift "+survey.name);
      require(!p.route(p.lift.spawn()).points.empty(),"no return from mapped lift "+survey.name);
      require(!p.route(p.exit.spawn(),true).points.empty(),"no route to mapped lift "+survey.name);
     }
     indoor::Plan::Grid grid(p);
     int region=grid.component(p.exit.spawn());
     require(region>0,"invalid mapped exit in "+survey.name);
     for(auto&u:p.units)if(u.mapped&&u.kind!=indoor::Elevator&&u.kind!=indoor::Stairs)
      require(grid.component(u.local(0,.52f))==region,"isolated "+u.name+" in "+survey.name);
     roomsLoaded+=p.mapped;levels++;
    }
   }
  }
  std::cout<<levels<<" mapped floors, "<<roomsLoaded<<" retained room polygons\n";
  require(levels>=5465&&roomsLoaded>=23146,"incomplete surveyed floors");
  rooms.reset();
 }
 void hotels(){
  int floors=0,beds=0,baths=0;
  for(auto&[key,dir]:db.blocks.index)for(auto&f:db.blocks.load(key)){
   if(f.b-f.a<5.4f&&f.name.empty())continue;
   indoor::Survey survey;survey.read(rooms.data,key,f);
   if(survey.use!=indoor::Hotel)continue;
   for(int l=1;l<=survey.high;l++){
    auto&p=rooms.plan;p.build(f,survey,l,f.p.front());floors++;
    indoor::Plan::Grid nav(p);int region=nav.component(p.exit.spawn());
    require(region>0&&p.exit.valid,"no hotel exit "+survey.name);
    for(auto&u:p.units)if(u.ensuite||u.kind==indoor::Bed){
     std::set<int> fittings;
     for(auto&x:p.props)if(x.owner==u.id)fittings.insert(x.type);
     if(u.ensuite){
      require(fittings.count(indoor::WC)&&fittings.count(indoor::Vanity)&&fittings.count(indoor::Shower),
              "incomplete en-suite "+survey.name);
      require(p.segment(u.local(0,-.478f),u.local(0,.52f))&&nav.component(u.local(0,.52f))==region,
              "isolated en-suite "+survey.name);
      baths++;
     }else{
      require(fittings.count(indoor::Bedstead),"unfurnished hotel bedroom "+survey.name);
      beds++;
     }
    }
   }
  }
  require(beds&&baths&&floors,"missing hotel coverage");
  std::cout<<floors<<" hotel floors, "<<beds<<" furnished bedrooms, "<<baths<<" connected en-suites\n";
  rooms.reset();
 }
 void world(){
  int count=0,compact=0,multi=0,noLift=0,stops=0,stairs=0,linked=0;double worst=0;
  for(auto&[key,dir]:db.blocks.index){
   for(auto&f:db.blocks.load(key)){
    indoor::Survey survey;survey.read(rooms.data,key,f);
    auto&plan=rooms.plan;
    double start=seconds();plan.build(f,survey,0,f.p[0]);worst=std::max(worst,seconds()-start);
    require(plan.exit.valid&&plan.free(plan.exit.spawn()),"invalid spawn "+to_string(f.id));
    require(rooms.atExit(plan.exit.spawn()),"no exit prompt "+to_string(f.id));
    if(plan.multi)multi++;
    if(plan.lift.valid){
     vec3 q=plan.lift.spawn();
     require(plan.free(q)&&rooms.atLift(q)&&!rooms.atExit(q),"invalid lift "+to_string(f.id));
     require(!plan.route(q).points.empty()&&!plan.route(plan.exit.spawn(),true).points.empty(),
             "no two-way lift route "+to_string(f.id));
    }else if(plan.multi)noLift++;
    for(auto&g:plan.landings){stops++;if(g.stairs)stairs++;}
    for(auto&u:plan.units)if(u.privateRoom)linked++;
    if(plan.props.empty())compact++;
    count++;
   }
  }
  std::cout<<count<<" ground-floor parts with valid spawns, "<<compact<<" without freestanding furniture, slowest generation "<<worst*1000<<" ms\n";
  std::cout<<stops<<" stops, "<<stairs<<" stairs, "<<linked<<" linked rooms, "<<noLift<<" of "<<multi<<" multi-storey parts without a separate landing\n";
  require(count>200000&&multi&&stops&&stairs&&linked,"incomplete block atlas");
  rooms.reset();
 }
 void audit(){
  int count=0,roomsChecked=0,failed=0;
  auto check=[](const indoor::Plan&p,float step){
   // Independent flood from the actual spawn, sampled in floor coordinates.
   // Cap the flood box at large airport footprints, audited separately.
   int nx=int(p.w/step)+3,nz=int(p.d/step)+3;
   vector<int8_t>walk((nx*2+1)*(nz*2+1),0);
   auto key=[&](int x,int z){return (x+nx)*(nz*2+1)+z+nz;};
   vector<Key>todo{{0,0}};vec3 start=p.exit.spawn();
   for(size_t i=0;i<todo.size();i++){
    auto [x,z]=todo[i];if(abs(x)>=nx||abs(z)>=nz)continue;
    auto&v=walk[key(x,z)];if(v)continue;
    v=-1;if(!p.free(start+p.r*(step*x)+p.n*(step*z)))continue;
    v=1;
    for(auto [a,b]:{Key{1,0},Key{0,1},Key{-1,0},Key{0,-1}})todo.push_back({x+a,z+b});
   }
   auto reached=[&](vec3 q){
    int x=int(round(dot(q-start,p.r)/step)),z=int(round(dot(q-start,p.n)/step));
    for(int i=x-1;i<=x+1;i++)for(int j=z-1;j<=z+1;j++)
     if(abs(i)<nx&&abs(j)<nz&&walk[key(i,j)]==1)return true;
    return false;
   };
   for(auto&u:p.units)if(!u.open&&u.kind!=indoor::Elevator&&u.kind!=indoor::Stairs&&!reached(u.local(0,.52f)))return false;
   return !p.lift.valid||reached(p.lift.spawn());
  };
  std::set<Key> keys={{20,-11},{-4,-9},{19,-16},{3,-1},{0,26},{-148,2}};
  for(auto&[k,d]:db.blocks.index)if(hash32(411*k.first+k.second)%128==0)keys.insert(k);
  double maxTime=0;
  for(auto k:keys){
   auto&t=city.tiles[k];t=std::make_unique<Tile>();t->lod=2;t->buildings=db.blocks.load(k);
   for(auto&f:t->buildings){
    rooms.survey.read(rooms.data,k,f);rooms.entry=f.p[0];rooms.join(city,f);
    indoor::Plan p;double begin=seconds();p.build(f,rooms.survey,0,f.p[0]);maxTime=std::max(maxTime,seconds()-begin);
    count++;require(p.exit.valid&&p.free(p.exit.spawn()),"invalid spawn "+to_string(f.id));
    if(p.w>450||indoor::area(f.p)>50000)continue;
    if(p.lift.valid){
     require(!p.route(p.lift.spawn()).points.empty(),"sampled lift without egress "+to_string(f.id));
     require(!p.route(p.exit.spawn(),true).points.empty(),"sampled exit without lift route "+to_string(f.id));
    }
    if(!check(p,.345f)&&!check(p,.136f)){failed++;std::cerr<<"inaccessible unit or lift "<<f.id<<"\n";}
    for(auto&u:p.units)if(!u.open&&u.kind!=indoor::Elevator&&u.kind!=indoor::Stairs)roomsChecked++;
   }
   city.tiles.clear();
  }
  std::cout<<count<<" sampled ground floors, "<<roomsChecked<<" room approaches, "<<failed<<" issues, worst plan "<<maxTime*1000<<" ms\n";
  require(!failed&&count>1000,"wide audit");
 }
 void test(){
  thresholds();shopFixtures();
  arrive(mikiki);
  bool found=false;for(auto&u:rooms.plan.units)if(u.mapped&&u.name.find("Maxim's Cakes")!=string::npos)found=true;
  require(found,"mapped shop name lost");
  checkFloor(50);transfer();towerTransfers();
  require(rooms.plan.lift.valid,"no lift");
  w.place(rooms.plan.lift.spawn(),0);
  require(rooms.interact(city,w)&&rooms.plan.level==1,"E lift");
  checkFloor(37);transfer();
  rooms.floor(city,w,-1);require(!rooms.plan.level,"Page Down");
  exit();
  arrive(dragon);rooms.floor(city,w,8);checkFloor(82);transfer();
  found=false;for(auto&u:rooms.plan.units)if(u.mapped&&u.name=="Curry Corner")found=true;
  require(found,"Dragon Centre podium join");exit();
  arrive(temple);checkFloor(34);transfer();
  rooms.floor(city,w,-1);checkFloor(12);transfer();
  rooms.floor(city,w,-99);require(rooms.plan.level==rooms.survey.low,"lower bound");exit();
  arrive(office);rooms.floor(city,w,3);checkFloor();
  rooms.floor(city,w,999);require(rooms.plan.level==rooms.survey.high,"upper bound");
  require(rooms.plan.lift.valid,"penthouse lift");
  w.place(rooms.plan.lift.spawn(),0);
  require(rooms.interact(city,w)&&rooms.plan.level==rooms.survey.low&&rooms.plan.free(w.p),"lift wraparound");
  exit();
  arrive(home);rooms.floor(city,w,1);checkFloor();privateRooms(false);
  bool studio=false;
  for(auto&u:rooms.plan.units)if(u.studio){
   bool sleep=false,cook=false;
   for(auto&prop:rooms.plan.props)if(prop.owner==u.id){
    if(prop.type==indoor::Bedstead)sleep=true;
    if(prop.type==indoor::Kitchenette||prop.type==indoor::Pantry)cook=true;
   }
   if(cook&&sleep)studio=true;
  }
  require(studio,"no furnished studio");
  std::set<int> spaces;for(auto&u:rooms.plan.units)spaces.insert(u.kind);
  require(spaces.count(indoor::Bed)&&spaces.count(indoor::Living),"residential programme");
  auto fixtures=rooms.plan.props;
  rooms.floor(city,w,1);rooms.floor(city,w,-1);
  require(fixtures.size()==rooms.plan.props.size(),"return count");
  for(size_t j=0;j<fixtures.size();j++){
   auto&a=fixtures[j];auto&b=rooms.plan.props[j];
   require(a.id==b.id&&a.type==b.type&&a.p==b.p&&a.r==b.r,"unstable fixture");
  }
  u32 originalSeed=seed;
  seed=hash32(seed);rooms.update(city,w);
  require(rooms.builtSeed==seed&&rooms.plan.free(w.p),"seed refresh");
  seed=originalSeed;rooms.update(city,w);
  require(rooms.plan.props.size()==fixtures.size()&&rooms.plan.props[0].id==fixtures[0].id,"seed repeatability");
  exit();arrive(retail);
  checkFloor();exit();
  arrive(hotel);
  require(rooms.towers.primary>=0,"street hotel missing upper part");
  if(!rooms.plan.mapped){
   int desks=0,lobbies=0;
   for(auto&u:rooms.plan.units)if(u.kind==indoor::Reception)lobbies++;
   for(auto&f:rooms.plan.props)if(f.type==indoor::ReceptionDesk&&f.service==indoor::Guest)desks++;
   require(lobbies==1&&desks==1,"missing or repeated hotel reception");
  }
  checkFloor();
  rooms.floor(city,w,3);
  require(rooms.currentBuilding().id==hotel.id&&rooms.plan.lift.valid,"missing hotel lobby lift");
  w.place(rooms.plan.lift.spawn(),0);
  require(rooms.interact(city,w)&&rooms.plan.level==4&&rooms.currentBuilding().id==1108243761,
          "lift missed the upper hotel part");
  require(abs(rooms.plan.y-rooms.currentBuilding().a)<.01f,"upper hotel elevation");
  checkFloor();privateRooms(true);
  rooms.floor(city,w,-1);
  require(rooms.currentBuilding().id==hotel.id&&rooms.plan.level==3,"failed descent to lower hotel");
  exit();
  // Exercise an omitted indoor pack without moving any of the real data.
  auto&flat=load(home);
  indoor::Survey procedural;procedural.read(Pack{},home.tile,flat);
  require(procedural.observations.empty(),"missing-pack fallback");
  indoor::Plan plan;plan.build(flat,procedural,1,flat.p[0]);
  require(plan.exit.valid&&plan.free(plan.exit.spawn())&&!plan.props.empty(),"procedural fallback");
  for(auto [use,kind]:{Key{indoor::School,indoor::Class},Key{indoor::Hotel,indoor::Bed},
                       Key{indoor::Medical,indoor::Clinic},Key{indoor::Industry,indoor::Storage}}){
   procedural.use=use;plan.build(flat,procedural,1,flat.p[0]);
   bool found=false;for(auto&u:plan.units)if(u.kind==kind)found=true;
   require(found&&plan.exit.valid&&plan.free(plan.exit.spawn())&&!plan.props.empty(),"alternate building use");
  }
  rooms.building=std::make_unique<Feature>(flat);rooms.survey=procedural;rooms.survey.use=indoor::Hotel;
  rooms.entry=flat.p[0];require(rooms.loadFloor(w,1,false),"hotel floor unavailable");privateRooms(true);
  rooms.reset();rooms.leave(city,w);rooms.floor(city,w,1);
  require(!rooms.active(),"reset");
  require(stairsChecked>0,"no mapped stair exercised");
  std::cout<<cases<<" street entries, "<<layouts<<" floors, "<<doors<<" room approaches\n";
 }
};
}
int main(int argc,char**argv){
 try{
  std::cout<<std::fixed;
  Test t;t.init();t.test();
  bool capture=false;int frames=0;
  for(int j=1;j<argc;j++){
   string arg=argv[j];
   if(arg=="--capture")capture=true;
   else if(arg=="--audit")t.audit();
   else if(arg=="--mapped")t.mapped();
   else if(arg=="--hotels")t.hotels();
   else if(arg=="--world")t.world();
   else if(arg=="--benchmark"&&j+1<argc)frames=std::stoi(argv[++j]);
   else throw std::runtime_error("use --capture, --world, --mapped, --hotels, --audit or --benchmark FRAMES");
  }
  if(capture||frames)t.render(capture,frames);
  return 0;
 }catch(const std::exception&e){std::cerr<<"Interiors test failure: "<<e.what()<<"\n";return 1;}
}
