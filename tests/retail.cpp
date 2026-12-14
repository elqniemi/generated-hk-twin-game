#include "exploration.hpp"
#include <iostream>

// CPU-only. Exercise the same frontage packing, public approach, sliding
// leaves, furniture collision and lobby exchange as the running city.
namespace {
using namespace retail;
void check(bool value,const char*message){
 if(!value)throw std::runtime_error(message);
}

void convenienceDoor(const Plan&v){
 Mesh m;
 RoomMesh(m,v,2).glazing();
 bool wrap=false,seen=false;
 for(auto&piece:m.boxes){
  auto q=v.local(piece.center);
  float x=.5f*(abs(dot(piece.r,v.r))+abs(dot(piece.u,v.r))+abs(dot(piece.n,v.r)));
  float y=.5f*(abs(piece.r.y)+abs(piece.u.y)+abs(piece.n.y));
  // No fixed jamb, window offer or payment plaque may narrow the door.
  if(q.y-y<v.head()-.086f&&q.y+y>.014f)
   check(abs(q.x-v.door)-x>v.gap*.5f-.003f,"fixed panel crosses a sliding door");
  wrap|=piece.color==Paint(convenience::surround).pack()&&y>.49f;
 }
 for(auto&vert:m.v){
  auto q=v.local(vert.pos);
  seen|=q.y>1.3f&&(vert.color>>24)==LABEL;
  check(q.x>=-v.width*.5f-v.leftPier-.025f&&q.x<=v.width*.5f+v.rightPier+.025f,
        "glazing detail crossed the neighbouring frontage");
 }
 check(wrap&&seen,"missing 7-Eleven surround or notices");
}

void dimensions(const Plan&v){
 if(v.seven)convenienceDoor(v);
 check(v.gap>=1.f&&abs(v.door)+v.gap<v.width*.5f-.144f,"door runs outside its returns");
 check(v.front>=2.15f&&v.ceiling>=v.front&&v.depth>=2.72f,"low or shallow shop");
 check(std::abs(v.height(v.door,0)-v.p.y)<.001f,"floating sill");
 for(auto&piece:v.furniture){
  check(piece.w>.31f&&piece.d>.31f&&abs(piece.x)+piece.halfX()<v.width*.5f-.092f&&
        piece.z-piece.halfZ()>.399f&&piece.z+piece.halfZ()<v.depth-.1f,"fixture crosses wall");
  check(!v.shopFloor({piece.x,0,piece.z}),"fixture has no collision");
  for(auto&other:v.furniture)if(&piece!=&other)check(!piece.intersects(other),"stock overlaps another fixture");
 }
 for(float z=.06f;z<v.depth-.37f;z+=.124f){
  check(v.shopFloor({v.door,0,z},.274f),"blocked aisle");
  check(v.owns(v.entry(z)),"main aisle outside room");
 }
 check(!v.shopFloor({v.door,0,v.depth-.15f}),"walk through lobby wall");
 check(!v.shopFloor({v.width*.5f-.15f,0,1.34f}),"walk through return wall");
}

void neighbourhood(City&city,vec3 p);
void world(){
 int stores=0,fronts=0,sevens=0,supermarkets=0,returns=0;
 for(auto&tile:db.blocks.index)for(auto&f:db.blocks.load(tile.first)){
  if(f.sub==3||f.sub>=10||f.p.size()<3)continue;
  Architecture t(f);
  auto lots=allot(f,t);
  for(auto&shop:lots){
   for(auto&other:lots)if(&other!=&shop)check(!shop.overlaps(other),"two tenants occupy the same space");
   dimensions(Plan(shop));++stores;
   fronts+=shop.measured;sevens+=shop.seven;supermarkets+=shop.supermarket;returns+=shop.span()>shop.width;
  }
 }
 std::cout<<stores<<" fitted bays, "<<fronts<<" measured signs, "<<sevens<<" 7-Elevens, "
          <<supermarkets<<" supermarkets, "<<returns<<" adapted corners before street clearance\n";
 check(stores>80000&&fronts>5000&&sevens>200&&supermarkets>500&&returns>100,"lost walk-in inventory");
 Explore game;game.rooms.init();surface::load();
 auto&dir=game.ui.directory;
 dir.open(game.rooms.data,{549.8f,5.1f,-104.f},"7-Eleven");
 auto*shop=dir.selected();
 check(shop&&shop->kind==Directory::Frontage,"finder lost nearest street shop");
 neighbourhood(game.city,shop->p);
 bool found=false;
 for(auto&v:game.city.stores.candidates)if(v.seven&&v.measured&&std::get<0>(v.key)==dir.current()->id)found=true;
 check(found,"finder selected an inaccessible corner");
}

void neighbourhood(City&city,vec3 p){
 for(float x:{-48.f,0.f,48.f})for(float z:{-48.f,0.f,48.f}){
  Key k=key(p+vec3(x,0,z));
  auto&t=city.tiles[k];if(t)continue;
  t=std::make_unique<Tile>();t->k=k;t->lod=2;
  t->buildings=highways::streetBlocks(k);t->roads=highways::load(k);
  t->buildings.erase(std::remove_if(t->buildings.begin(),t->buildings.end(),natureOpenBay),t->buildings.end());
  t->loops=db.traffic.load(k);t->survey.load(k);t->bank.load(k);t->bank.fit(t->buildings);
  t->bank.filter(t->roads);
  streets::Layout{t->survey,{}}.physical(t->roads,t->posts.items,t->shopLimits);
  bearings::survey().collision(k,[&](vec3 a,vec3 b,float radius,float height){
   t->shopLimits.push_back({a,b,radius,height});
  });
  t->footway.build(t->posts.items,t->shopLimits);
  t->bridges.ensure(k);
  t->survey.discardVectors();
 }
 p=city.surfacePoint(p);
 city.stores.collect(city,City::focusOf(p),p+Y*1.63f);
}

// Optional citywide replay. Only a small neighbourhood of survey and
// collision tiles is resident, with no textures, graphics driver or GL.
void grocers(){
 Explore game;auto&city=game.city;
 game.rooms.init();surface::load();skyline.init();
 int surveyed=0,allotted=0,active=0,sevens=0,markets=0;
 std::set<StoreId> visited;
 for(auto&tile:db.blocks.index)for(auto&f:db.blocks.load(tile.first)){
  if(f.sub==3||f.sub>=10||f.p.size()<3)continue;
  for(auto&s:f.shops)if(retail::sevenEleven(upperAscii(s.name)))++surveyed;
  for(auto&shop:allot(f,Architecture(f))){
   if(!shop.measured||shop.trade!=Grocery||!visited.insert(shop.key).second)continue;
   ++allotted;
   if(city.tiles.size()>18)for(auto it=city.tiles.begin();it!=city.tiles.end();){
    if(dist(center(it->first),shop.p)>240.f)it=city.tiles.erase(it);
    else ++it;
   }
   neighbourhood(city,shop.p);
   auto&street=city.stores;
   auto found=street.live.find(shop.key);
   if(found==street.live.end())continue;
   auto&site=*found->second;auto&v=site.plan;
   auto start=city.surfacePoint(v.entry(-1.27f));
   auto&w=game.player;w.place(start,yawOf(-v.n));
   site.door={};street.tick(start,.57f);
   check(site.door.open()==1.f,"grocery entrance sensor missed walker");
   if(!w.move(city,-v.n*2.26f)||street.inside(w.p)!=&site||
      !w.move(city,v.n*2.26f)||dist(w.p,start)>.01f)
    throw std::runtime_error("blocked shop "+to_string(f.id)+" "+v.name);
   ++active;sevens+=v.seven;markets+=v.supermarket;
  }
 }
 std::cout<<active<<" mapped grocery round trips ("<<allotted<<" candidate bays), "
          <<sevens<<" 7-Elevens ("<<surveyed<<" survey labels), "<<markets<<" supermarkets\n";
 check(active>650&&sevens>350&&markets>145,"lost a district of mapped groceries");
}

size_t geometry(const Plan&v,int lod){
 Mesh m;RoomMesh room(m,v,lod);room.build();room.leaves(.46f);
 check(m.lights.size()>=2,"missing interior lights");
 check(!m.transparent.empty(),"missing glazing");
 int packs=0;
 for(auto&vert:m.v){
  int mat=int(vert.color>>24);
  check(mat!=SHOP,"photographed aisle in walk-in room");
  if(mat==packageMat){
   check(vert.uv.x>.0f&&vert.uv.x<1.f&&vert.uv.y>.0f&&vert.uv.y<1.f,"package bleeds out of atlas");
   ++packs;
  }
  check(std::isfinite(vert.pos.x+vert.pos.y+vert.pos.z+vert.emit),"invalid room vertex");
 }
 for(auto i:m.idx)check(i<m.v.size(),"invalid stock index");
 for(auto i:m.transparent)check(i<m.v.size(),"invalid pane index");
 if(v.trade==Grocery)check(packs>120,"unstocked grocery store");
 return (m.idx.size()+m.transparent.size())/3+m.boxes.size()*12;
}

void obstruction(City&city,const Plan&v){
 auto&tile=*city.tiles.at(key(v.entry(-.71f)));
 // A pole can move the door within the bay, without moving the survey.
 auto site=Lot(v);
 auto pole=v.entry(-.62f);
 tile.shopLimits.push_back({pole+Y*4.f,pole+Y*4.f,.17f});
 check(entranceClear(city,site),"unrelated upper-level obstacle closes entrance");
 tile.shopLimits.pop_back();
 tile.shopLimits.push_back({pole,pole,.17f});
 check(!entranceClear(city,site),"post blocks the entrance");
 check(fitStreet(city,site)&&abs(v.door-site.door)>.614f,"did not use the other hand of the door");
 tile.shopLimits.pop_back();
 auto a=v.at(-v.width,0,-1),b=v.at(v.width,0,-1);
 tile.shopLimits.push_back({a,b,.126f});
 site=v;
 check(!fitStreet(city,site),"railing across whole frontage");
 tile.shopLimits.pop_back();
 Feature lane=tile.buildings.at(0);lane.p={a-v.n*.42f,b-v.n*.42f};
 tile.loops.push_back(lane);
 site=v;
 check(!fitStreet(city,site),"entrance in a traffic lane");
 tile.loops.pop_back();
 Feature wall=lane;wall.id=44922;wall.a=v.p.y-.28f;wall.b=v.p.y+3.f;
 wall.p={a,b,b+v.n*.42f,a+v.n*.42f};
 tile.buildings.push_back(wall);
 site=v;check(!fitStreet(city,site),"neighbouring kiosk seals the entrance");
 tile.buildings.pop_back();
 wall.p={v.at(-v.width,0,4.f),v.at(v.width,0,4.f),v.at(v.width,0,7.f),v.at(-v.width,0,7.f)};
 tile.buildings.push_back(wall);
 site=v;check(fitStreet(city,site)&&site.depth<4&&site.depth>3.7f,"rear wall not clipped");
 tile.buildings.pop_back();
 for(float s:{-1.f,1.f}){
  float x=s*v.width*.5f;
  wall.p={v.at(x,0,0),v.at(x+s,0,0),v.at(x+s,0,v.depth),v.at(x-s*.073f,0,v.depth)};
  tile.buildings.push_back(wall);
 }
 site=v;
 check(fitStreet(city,site)&&site.leftPier>0&&site.rightPier>0,"party walls need two narrow returns");
 check(dist(site.frontage(),v.frontage())<.001f&&abs(site.span()-v.span())<.001f,
       "a fitted return moved a surveyed sign");
 tile.buildings.pop_back();tile.buildings.pop_back();
}

void sight(const Plan&v){
 Camera c;
 c.eye=v.entry(1.34f)+Y*1.63f;
 for(float aspect:{.622f,1.4f,2.4f}){
  c.dir=-v.n;c.update(aspect);
  check(Street::enclosed(c,v),"retained outdoor geometry while looking down a closed aisle");
  for(float x:{-.45f,0.f,.45f}){
   c.dir=unit(v.at(x*v.width,1.17f,0)-c.eye);c.update(aspect);
   check(!Street::enclosed(c,v),"culled a visible part of the window");
  }
 }
 c.eye=v.entry(.14f)+Y*1.63f;c.dir=-v.n;c.update(1.6f);
 check(!Street::enclosed(c,v),"culled city while straddling a door");
}

void singleLeaf(){
 Lot v;v.width=5.56f;v.trade=Electronics;
 for(float side:{-1.f,1.f}){
  check(v.setDoor(side*.75f)&&v.slide()==-side,"sliding panel lacks a pocket");
  Door door;door.travel=.5f;
  vec3 center{v.door,0,.083f};
  check(!door.clear(v,center),"half open panel let walker pass through centre");
  check(door.clear(v,center+X*(side*v.gap*.25f)),"empty side of single door blocked");
  door.travel=1;
  check(door.clear(v,center),"single leaf failed to retract");
  // A passer-by steps back into the opening during closure. The motor
  // must reverse, even in manual mode and from either side of the glass.
  for(bool automatic:{false,true})for(float z:{-.18f,.31f}){
   door={};door.travel=.581f;door.latched=false;
   float before=door.open();
   door.advance(v,v.entry(z),.05f,automatic);
   check(door.open()>before,"closing panel hit returning walker");
   door.advance(v,v.entry(z),.56f,automatic);
   check(door.clear(v,center),"closing door failed to reopen");
   door.latched=true;
   check(!door.operate(v,v.entry(z),false)&&door.latched,"manual door ignored safety beam");
  }
 }
}

void mappedStock(){
 // Mall and upper-floor shops share physical stock with street rooms.
 // Test the reduced economy mesh as well as both streamed cell LODs.
 for(int kind:{indoor::Market,indoor::Pharmacy,indoor::Produce,indoor::Electronics})
  for(int object:{indoor::Shelf,indoor::Display}){
   indoor::Fixture item{{0,0,0},X,1.756f,.782f,object,kind,81173};
   for(bool detail:{true,false})for(bool glass:{true,false}){
    Mesh m;
    indoor::Furniture(m,item,detail,glass).draw();
    int packs=0;
    for(auto&v:m.v){
     auto material=v.color>>24;
     check(material!=SHOP,"photographed stock in mall");
     packs+=material==packageMat;
    }
    if(detail&&(kind==indoor::Market||kind==indoor::Pharmacy))
     check(packs>70,"empty market shelf");
    if(!glass)check(m.transparent.empty(),"glass present on economy shelf");
    if(!detail)check(m.idx.size()/3+m.boxes.size()*12<200,"distant market cell budget");
    if(object==indoor::Display&&(kind==indoor::Market||kind==indoor::Pharmacy))
     for(auto&b:m.boxes)check(length(b.u)<.82f||length(b.n)<.08f||length(b.r)<.08f||!detail,"pedestal obscures island stock");
   }
  }
}

void walk(Explore&game,retail::Shop&shop,bool automatic){
 auto&city=game.city;auto&w=game.player;auto&v=shop.plan;
 auto&door=shop.door;door={};
 game.automaticDoors=city.stores.automaticDoors=automatic;
 w.place(city.surfacePoint(v.entry(-1.27f)),yawOf(-v.n));
 check(game.streetShop()==&shop,"street interaction lost door");
 auto street=w.p;
 check(!w.move(city,-v.n*2.f)&&distance(street,w.p)<.001f,"tunnel through closed door");
 string prompt,sub;game.shopPrompt(shop,prompt,sub);
 if(!automatic){
  city.stores.tick(w.p,.79f);
  check(door.travel==0&&prompt.find("Open shop door")!=string::npos,"manual door sensed a passer-by");
  check(game.shopUse()&&door.latched,"manual control failed");
 }
 for(int j=0;j<57;j++)city.stores.tick(w.p,1.f/120);
 check(door.open()==1.f,"door failed to open");
 check(w.move(city,-v.n*1.39f)&&city.stores.inside(w.p)==&shop,"could not walk over the sill");
 check(abs(w.p.y-v.p.y)<.001f,"walking height differs from floor");
 if(!automatic)check(game.shopUse()&&door.latched,"manual door closed on occupant");
 city.stores.tick(w.p,3.f);
 check(door.open()==1.f,"door closed on occupant");
 check(w.move(city,-v.n*.98f),"failed to clear door");
 w.yaw=yawOf(v.n);
 if(!automatic)check(game.shopUse()&&!door.latched,"cannot close door from inside");
 check(w.move(city,-v.n*1.49f),"could not reach aisle");
 for(int j=0;j<120;j++)city.stores.tick(w.p,1.f/60);
 check(door.open()==0.f,"door failed to shut");
 check(!w.move(city,v.r*v.width)&&!w.move(city,-v.r*v.width),"walked through stock or side wall");
 check(w.move(city,-v.n*(v.depth-3.34f))&&shop.rear(w.p),"main aisle inaccessible");
 auto last=w.p;
 check(!w.move(city,-v.n*1.63f)&&distance(last,w.p)<.001f,"tunnel through rear wall");
 for(int quality:{0,1,2,3}){
  city.stores.select(w.p+Y*1.62f,quality);
  check(city.stores.inside(w.p)==&shop,"quality change evicted occupied shop");
 }
 if(automatic){
  w.yaw=yawOf(-v.n);
  check(game.shopUse()&&game.rooms.active(),"missing lobby access");
  game.leaveBuilding();
  check(!game.rooms.active()&&distance(w.p,last)<.01f,"lobby returned to wrong side of store");
 }
 check(w.move(city,v.n*(v.depth-1.92f)),"cannot reach exit");
 if(!automatic)check(game.shopUse()&&door.latched,"cannot reopen from inside");
 city.stores.tick(w.p,.61f);
 check(w.move(city,v.n*2.44f)&&distance(street,w.p)<.037f,"failed to return to street");
 w.place(v.entry(.874f),yawOf(v.n));
 check(game.leaveShop()&&distance(street,w.p)<.011f,"recovery left walker in building");
}

void sidewalk(){
 Explore game;auto&city=game.city;
 game.home();
 auto cold=game.player.p;
 neighbourhood(city,cold);
 game.visitPlace(places.front());
 auto&walker=game.player;
 check(distance(walker.p,cold)<.003f,"Mong Kok start depends on tile residency");
 check(distance(city.surfacePoint(cold),cold)<.003f,"Mong Kok above or below pavement");
 Controls command;command.fwd=1;
 for(int i=0;i<800;i++){
  auto p=walker.p;
  check(streets::raised(city.tiles.at(key(p))->survey.atPoint(p)),"opening jog leaves the pavement");
  walker.tick(city,command,1.f/120);
  check(abs(walker.p.y-p.y)<.01f,"unlevel opening step");
 }
 check(dist(cold,walker.p)>25.f,"opening route obstructed");
}
void approach(Explore&game){
 auto&city=game.city;auto&street=city.stores;
 vec3 pos{::sevenEleven.x,0,::sevenEleven.z};
 game.visitPlace(::sevenEleven);
 auto cold=game.player.p;
 neighbourhood(city,pos);
 auto start=city.surfacePoint(pos),dir=forward(::sevenEleven.yaw);
 check(distance(start,cold)<.003f,"launcher height differs from streamed footway");
 check(streets::raised(city.tiles.at(key(start))->survey.atPoint(start)),"store spawn is in road");
 for(int q:{0,1,2,3}){
  city.quality=q;street.clear();
  retail::Shop*tracked=nullptr;
  float reach=q==0?10.f:q==1?15.f:18.f;
  // Drive the real focus and half-metre selection logic from the far
  // pavement into the aisle and back. The shop must not be rematerialized
  // (or lose its door state) during the crossing, even at low quality.
  for(int step=-80;step<=80;step++){
   float d=(reach+1.6f)*abs(step)/80.f-1.6f;
   vec3 eye=start+dir*(4.1f-d)+Y*1.65f;
   street.collect(city,City::focusOf(eye),eye);
   check(int(street.live.size())<=Street::capacity(q),"live retail budget");
   retail::Shop*current=nullptr;
   for(auto&[id,s]:street.live)if(s->plan.seven)current=s.get();
   check(current&&(!tracked||tracked==current),"store unloaded while crossing street");
   if(!tracked){tracked=current;tracked->door.travel=.496f;}
   check(current->door.travel==.496f,"door motion lost while streaming");
  }
  street.collect(city,City::focusOf(start),start+Y*1.63f);
  game.player.place(start,::sevenEleven.yaw);
  check(game.player.move(city,dir*2.74f)&&game.streetShop()&&game.streetShop()->plan.seven,
        "launcher does not lead to shop door");
 }
 city.quality=2;
}

void district(Explore&game){
 auto&city=game.city;auto&street=city.stores;
 vec3 p{places[0].x,0,places[0].z};
 neighbourhood(city,p);
 auto local=street.candidates;
 int doors=0,returns=0;
 for(auto&v:local){
  if(dist(v.p,p)>21)continue;
  auto start=city.surfacePoint(v.entry(-1.27f));
  street.select(start+Y*1.66f,2);
  auto*site=street.facing(start,-v.n);
  check(site&&site->plan.key==v.key,"no interaction on default street");
  site->door.travel=1;
  auto&w=game.player;
  w.place(start,yawOf(-v.n));
  check(w.move(city,-v.n*2.26f)&&street.inside(w.p)==site,"door blocked in Mong Kok");
  check(w.move(city,v.n*2.26f)&&dist(w.p,start)<.005f,"impossible exit in Mong Kok");
  ++doors;
  if(v.leftPier>0&&v.rightPier>0)++returns;
 }
 check(doors>=7&&returns>=1,"lost accessible businesses near the rainy street start");
 std::cout<<doors<<" doors walked on the starting street, "<<returns<<" with two fitted returns\n";
}

void passage(const Plan&v){
 auto trim=[&](float a,float b){
  auto site=Lot(v);
  walkway::Strip deck{v.at(-v.width,a,4.f),v.at(v.width,b,4.f),.61f,0,1,10};
  check(reservePassage(site,deck,[&](vec3 x,vec3 y){site.clipLocal(x,y,.054f);}),"wrong end of reserved walkway");
  return site.depth;
 };
 check(trim(.1f,.1f)<3.35f&&trim(.1f,.1f)>3.06f,"rail crossed fitted room");
 check(trim(-4.6f,-4.6f)==v.depth&&trim(7.33f,7.33f)==v.depth,"wrong storey reserved");
 check(trim(-5.4f,6.f)<3.35f,"rising walkway went through shop");
}

void yielding(){
 using pedestrians::Clearance;
 auto allow=[](vec3){return true;};
 vec2 shift;
 vec3 last{};
 for(int i=-48;i<=48;i++){
  vec3 p{.071f,0,.04f*i};
  Clearance lane(p,Z,false);
  lane.segment({}, {},.132f,1.52f);
  check(lane.choose(42,shift,allow),"failed to pass a single pole");
  auto q=p+lane.r*shift.x;
  check(dist(q,{})>.449f,"pedestrian through pole");
  if(i>-48)check(distance(q,last)<.069f,"jerky pedestrian sidestep");
  last=q;
 }
 // Near a route end, the sidestep must stay on the same side in
 // both directions, including at a symmetric obstruction.
 for(auto id:{36u,37u})for(float end:{0.f,6.f}){
  vec3 previous{};
  for(int j=-50;j<=50;j++){
   pedestrians::Step step(fmod(end+12.f+j*.011f,12.f),6.f,id);
   auto d=step.returning?-Z:Z;
   auto face=pedestrians::Step::facing(d,step.turn);
   if(j>-50)check(dot(face,previous)>.996f,"abrupt pedestrian turnaround");
   previous=face;
   Clearance pole({},d,false);
   pole.segment({},{},.16f,1.51f);
   check(pole.choose(id,shift,allow),"failed to yield at route end");
   check(((shift.x>0)!=(d.z<0))==bool(id&1u),"flipped across post on reverse");
  }
 }
 for(bool wet:{false,true}){
  Clearance high({},Z,wet);high.segment(3.f*Y,3.f*Y,.15f,1.f);
  check(high.choose(33,shift,allow)&&shift==vec2(0),"walkers avoided a different deck");
  Clearance rail({},Z,wet);rail.segment(-4.f*X,4.f*X,.05f,1.35f);
  check(rail.choose(33,shift,allow)&&shift.y<-.36f,"walker did not wait for blocked route");
  Clearance car(.61f*X,Z,wet);
  car.vehicle({},Z,2.46f,1.1f);
  check(car.choose(91,shift,allow)&&abs(shift.x)>.84f&&shift.y==0,"pedestrian through parked car");
 }
}

// Use the actual posed rim, including hand sway, build and side of
// carriage. Two umbrellas passing at minimum character separation must
// keep all eight gores on their own side of the separating plane.
void rainClearance(const Crowd&crowd){
 using pedestrians::Canopy;
 Mesh m;
 for(int k:{0,1})for(int lod:{0,1,2})for(int i:{0,6,9,16,23,27,31,34}){
  auto&rig=crowd.people[k];
  for(int j=0;j<24;j++){
   float angle=2*PI*j/24.f;
   auto axis=vec3(sin(angle),0,cos(angle));
   float t=i*.14159f+j*.059f;
   anatomy::CanopySpace target=[&](vec3 p,vec3 rim,float width){
    Canopy area(p,rim,width);area.person(axis*.861f,true);
    return area.opening();
   };
   m.clear();
   rig.draw(m,{},mat3(1),t,i+7,k,lod,Cycle::Rain,0,false,nullptr,0,nullptr,1.f,&target);
   auto start=m.v.size()-rig.mesh[lod][Cycle::Umbrella].samples.size();
   for(size_t n=start;n<m.v.size();n++)if((m.v[n].color>>24)==Cycle::Canopy)
    check(dot(m.v[n].pos,axis)<.431f,"umbrella entered neighbour's half of a pass");
  }
 }
 // The roof carries a raised return, so use the fitted offset and
 // distinguish its covered deck from an unrelated path at street level.
 walkway::Strip deck{-Z*5.f,Z*5.f,1.f,1,1,8,.35f};
 auto checkRoof=[&](float side,float height){
  auto p=out(deck.axis())*side+Y*height;
  Canopy area(p,p+1.79f*Y,.581f);area.deck(deck);
  return area.opening();
 };
 check(checkRoof(1.13f,0)==0&&checkRoof(-1.13f,0)>.1f,"ignored shifted canopy edge");
 check(checkRoof(0,3.f)==1.f&&checkRoof(0,-3.f)==0,"missed raised deck shelter");
 deck.flags=0;
 check(checkRoof(0,0)==1.f,"closed umbrella on uncovered walk");
}

void pedestriansAtShop(City&city,const Plan&v){
 struct Body{vec3 a,b;float width;};
 struct Ped{vec3 p,d;bool wet;u32 id;bool inside=false,idle=false;float phase=.25f;};
 vector<Body> cars;
 for(bool wet:{false,true}){
  // A line grazing a glazed door should continue on the pavement, never
  // through the sidelight, register or opening, even when it is open.
  for(int j=-7;j<=7;j++){
   Ped w{v.at(v.door+j*.14f,0,.063f),v.r,wet,37};
   check(pedestrians::place(city,cars,w),"walker lost on clear footway");
   auto q=v.local(w.p);
   check(q.z<-.418f&&(abs(q.x-v.door)>v.gap*.5f||q.z<-.784f),"pedestrian in live doorway");
  }
 }
 for(float z:{-.524f,-1.69f,v.depth+1.18f}){
  auto point=v.entry(z);
  pedestrians::Canopy cover(point,point+Y*1.78f,.591f);
  cover.shop(v);
  if(z==-.524f)check(cover.opening()<.51f,"canopy in shop threshold");
  else check(cover.opening()==1.f,"closed umbrella beyond shop");
 }
 auto point=city.surfacePoint(v.entry(-1.67f));
 auto&t=*city.tiles.at(key(point));
 t.shopLimits.push_back({point,point,.079f,2.12f});
 t.footway.build(t.posts.items,t.shopLimits);
 Ped person{point,v.r,false,42};
 check(pedestrians::place(city,cars,person)&&dist(point,person.p)>.396f,"walker hit street furniture");
 t.shopLimits.pop_back();
 t.footway.build(t.posts.items,t.shopLimits);
 // Exercise the player-car path independently of rendered moving cars.
 auto car=city.surfacePoint(v.entry(-2.31f));
 roadflow::player(0,car,v.r,{},2.46f,1.1f,true);
 Ped nearCar{city.surfacePoint(v.entry(-1.35f)),v.r,false,42};
 check(pedestrians::place(city,cars,nearCar)&&abs(dot(nearCar.p-car,v.n))>=1.47f,
       "walker hit parked car");
 roadflow::clearPlayer();
}

void checkoutMotion(){
 Crowd crowd;crowd.load();rainClearance(crowd);
 for(bool female:{false,true}){
  auto&rig=crowd.people[female];
  vec3 last{};
  float x0=1,x1=-1,tap=0;
  for(int i=0;i<=120;i++){
   float t=i/120.f;
   Cashier sale(rig,female,t,-.2573f);
   auto&pose=sale.pose;
   if(i==63){
    Mesh m;
    rig.draw(m,{},mat3(1),t,714,female,0,Cycle::Idle,0,false,&pose);
    auto before=m.v;
    sale.forearmRoll(m,0,rig,mat3(1),female);
    auto&body=rig.mesh[0][Cycle::Body].samples;
    int roll[2]{};
    for(size_t j=0;j<body.size();j++){
     auto&s=body[j];
     if((s.a!=6&&s.a!=13)||s.w>.7f)continue;
     bool right=s.a==13;
     auto arm=anatomy::arm(female,right?-1.f:1.f);
     auto axis=unit(arm.tip-arm.hinge);
     // Remove the contribution of the neighbouring joint before
     // checking the rotation radius of this weighted forearm sample.
     auto radius=[&](vec3 p){
      auto armPoint=(p-pose[s.b]*vec4(s.p,1)*s.w)/(1.f-s.w);
      vec3 rest=transpose(mat3(pose[s.a]))*(armPoint-vec3(pose[s.a][3]))-arm.hinge;
      return length(cross(rest,axis));
     };
     check(abs(radius(before[j].pos)-radius(m.v[j].pos))<.0002f,"wrist lost volume during turn");
     roll[right]+=distance(before[j].pos,m.v[j].pos)>.002f;
    }
    check(roll[0]>=5&&roll[1]>=5,"forearm turn missing");
   }
   for(int side:{0,1}){
    auto arm=anatomy::arm(female,side?-1.f:1.f);
    int j=side?12:5;
    auto offset=[&](int a,int b,vec3 p){return length((pose[a]-pose[b])*vec4(p,1));};
    check(offset(2,j,arm.root)<.001f&&offset(j,j+1,arm.hinge)<.001f&&offset(j+1,j+2,arm.tip)<.001f,
          "disconnected cashier arm");
   }
   auto p=sale.item;
   // Check the skinned finger pads against the packet and the keys.
   // The two adult models have different palm and phalanx lengths.
   float skin=1,keys=3;
   vec3 fingertip{};
   for(auto&v:rig.mesh[0][Cycle::Body].samples){
    if(v.slot!=Cycle::Skin)continue;
    auto q=mix(pose[v.a]*vec4(v.p,1),pose[v.b]*vec4(v.p,1),v.w);
    if(v.a==14||v.a==15||v.a==23){
     if(q.y<keys){keys=q.y;fingertip=q;}
    }else if(v.a==7||v.a==8||v.a==22||v.a==24){
     auto d=abs(q-p)-vec3(.0415f,.047f,.0205f);
     skin=min(skin,length(max(d,vec3(0)))+min(max(d.x,max(d.y,d.z)),0.f));
    }
   }
   check(skin>-.0012f&&skin<.0019f,"grip misses or penetrates the package");
   check(keys>.996f,"fingertips under keycaps");
   if(sale.tap>.97f)
    check(keys<1.001f&&abs(fingertip.x+.2573f)<.108f&&abs(fingertip.z-.343f)<.013f,
          "typing finger missed the keys");
   if(i)check(distance(p,last)<.03f,"cashier animation pops");
   check(p.y-.054f>1.f&&p.z>.39f&&p.z<.639f,"stock penetrated scanner or till");
   x0=min(x0,p.x);x1=max(x1,p.x);tap=max(tap,sale.tap);
   last=p;
  }
  check(x0<.04f&&x1>.213f&&tap>.94f,"cashier did not scan and key a price");
 }
}

void checkoutDisplay(const Plan&v){
 auto it=std::find_if(v.furniture.begin(),v.furniture.end(),[](auto&piece){return piece.kind==Fixture::Checkout;});
 check(it!=v.furniture.end(),"missing checkout");
 Mesh m;
 FixtureMesh counter(m,v,*it,2);
 check(counter.staffed(),"no room behind convenience counter");
 Crowd crowd;crowd.load();
 for(bool female:{false,true})for(float t:{0.f,.25f,.54f,.811f}){
  m.clear();
  Cashier sale(crowd.people[female],female,t,counter.tillX());
  sale.draw(crowd,counter,it->id,female,0,t);
  bool total=false,feed=false,scan=false,pack=false;
  for(auto&vtx:m.v){
   check(std::isfinite(vtx.pos.x+vtx.pos.y+vtx.pos.z+vtx.emit),"invalid register pose");
   total|=vtx.color==Paint(0x143e47).pack();
   feed|=vtx.color==Paint(0xf5f2e7).pack();
   scan|=vtx.color==Paint(0xff1a12).pack()&&vtx.emit>1.f;
   pack|=(vtx.color>>24)==packageMat;
  }
  check(pack&&scan==(t==.25f),"scanner did not fire exclusively on the sale stroke");
  check(total==(t>.5f)&&feed==(t>.8f),"register display out of phase");
  auto clip=std::find_if(m.boxes.begin(),m.boxes.end(),[](auto&b){return b.color==Paint(0xf6ebd9).pack();});
  check(clip!=m.boxes.end()&&abs(length(clip->r)-.087f)<.001f,"missing staff name plate");
 }
}

void businesses(Explore&game){
 // Actual map names and camera poses. Keep the routes discoverable at
 // normal walking height on the production surfaces, including two tight
 // party walls at a small roadside shop and the public passage behind the
 // western row of the rainy Mong Kok walk.
 struct Visit{u32 block;const char*name;float x,z,yaw;};
 Visit checkouts[]={
  {1108247018,"PARKnSHOP",308.66653f,1255.63403f,1.80933f},
  {1108246619,"Wellcome",468.92413f,420.03110f,-.18379f},
  {1103123482,"Yiu Fung Store",-1151.88025f,3792.65503f,-2.40286f},
  {1108246239,"Kam Hoi Supermarket",540.61591f,-103.24031f,-1.76469f},
  {1108234518,"Dr Plant",555.72308f,-86.2411f,1.38260f},
  {1108234444,"G1 Catch",554.14264f,-94.57848f,1.38258f},
  {1108246331,"Mirabell",511.73163f,-7.61954f,1.38109f}
 };
 auto&city=game.city;auto&street=city.stores;
 for(auto&branch:checkouts){
  city.tiles.clear();street.clear();
  vec3 start{branch.x,0,branch.z};neighbourhood(city,start);
  retail::Shop*shop=nullptr;
  for(auto&[id,s]:street.live)
   if(std::get<0>(id)==branch.block&&s->plan.name.find(branch.name)!=string::npos)shop=s.get();
  if(!shop)throw std::runtime_error(string("lost mapped shop ")+branch.name);
  auto&v=shop->plan;
  if(branch.block==1108246239)check(v.depth>3.74f&&v.depth<4.26f,"walkway through Kam Hoi");
  else check(v.measured,"missing observation");
  if(branch.block==1103123482)check(v.leftPier>0&&v.rightPier>0,"roadside corner returns missing");
  if(branch.block==1108234444)check(v.arcade,"lost crane arcade");
  if(branch.block==1108234518)check(v.trade==Beauty,"lost beauty counter");
  if(branch.block==1108246331)check(v.footwear,"lost shoe boutique");
  if(branch.block==1108247018||branch.block==1108246619){
   check(v.supermarket&&v.trade==Grocery,"mapped grocer misclassified");
   passage(v);
  }
  dimensions(v);
  check(dist(v.entry(-3.1f),start)<.018f&&dot(-v.n,forward(branch.yaw))>.9999f,"camera misses doorway");
  auto count=geometry(v,2);
  check(count<93000&&geometry(v,0)<17000,"specialty store geometry budget");
  std::cout<<v.name<<"  "<<v.width<<" x "<<v.depth<<" m, "<<count<<" triangles\n";
  walk(game,*shop,false);
 }
}

void local(){
 Explore game;auto&city=game.city;
 game.rooms.init();surface::load();
 singleLeaf();
 yielding();
 checkoutMotion();
 mappedStock();
 approach(game);district(game);
 for(int market=0;market<2;market++){
  vec3 p=market?vec3(490.175f,0,-120.942f):vec3(509.261f,0,-19.958f);
  neighbourhood(city,p);
  auto*site=city.stores.facing(city.surfacePoint(p+forward(1.381f)*1.95f),forward(1.381f));
  check(site&&(market?site->plan.supermarket:site->plan.seven),"lost mapped grocery entrance");
  auto&v=site->plan;
  check(v.trade==Grocery&&(market||v.measured),"lost measured grocery name");
  dimensions(v);
  sight(v);
  auto pieces=[&](Fixture kind){
   return std::count_if(v.furniture.begin(),v.furniture.end(),[&](const Piece&piece){return piece.kind==kind;});
  };
  check(pieces(Fixture::Checkout)&&pieces(Fixture::Chiller)&&pieces(Fixture::Shelves),"grocery fixtures missing");
  if(market)check(pieces(Fixture::Produce)&&pieces(Fixture::Island),"missing supermarket aisles");
  else{
   check(pieces(Fixture::HotDrinks)&&pieces(Fixture::Baskets),"missing convenience store counter");
   pedestriansAtShop(city,v);
   checkoutDisplay(v);
  }
  auto far=geometry(v,0),mid=geometry(v,1),near=geometry(v,2);
  check(far<mid&&mid<near&&near<90000&&far<16000,"room draw budget");
  std::cout<<v.name<<"  "<<v.width<<" x "<<v.depth<<" m, "<<far<<" / "<<mid<<" / "<<near<<" triangles\n";
  obstruction(city,v);
  walk(game,*site,true);
  walk(game,*site,false);
 }
 businesses(game);
}
}
int main(int argc,char**argv){
 db.init();
 if(argc==2&&string(argv[1])=="--world")world();
 else if(argc==2&&string(argv[1])=="--grocers")grocers();
 else{check(argc==1,"usage: harbour_retail [--world|--grocers]");sidewalk();local();}
 return 0;
}
