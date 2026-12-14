#include "interface.hpp"
#include <iostream>
#include <chrono>
static void expect(bool ok,const char*error){if(!ok)throw std::runtime_error(error);}
// Exercise the actual entry, exit interaction and return position for each
// part. Keep the public street approach count separate from finder coverage.
// Adjacent tiles include surveyed paving and quays. This CPU test does not
// create passengers, station portals, rendering jobs or the OpenGL context.
static void world(Directory&d,City&city,Interiors&rooms){
 int visits=0,direct=0,front=0,publicGround=0,invalid=0,unoccupied=0,upper=0,chosen=0;
 Key current{};int tileCount=0;
 for(auto&v:d.rows){
  if(v.cafe)continue;
  if(v.tile!=current||!tileCount){
   current=v.tile;++tileCount;
   for(auto it=city.tiles.begin();it!=city.tiles.end();){
    if(abs(it->first.first-current.first)>1||abs(it->first.second-current.second)>1)it=city.tiles.erase(it);
    else ++it;
   }
   for(int x=-1;x<=1;x++)for(int z=-1;z<=1;z++){
    Key k={current.first+x,current.second+z};
    auto&t=city.tiles[k];if(t)continue;
    t=std::make_unique<Tile>();t->k=k;t->lod=2;
    t->buildings=db.blocks.load(k);t->survey.load(k);t->bank.load(k);
   }
  }
  auto&f=city.tiles.at(v.tile)->buildings.at(v.part);
  expect(f.id==v.id,"missing directory part");
  auto a=Directory::arrival(city,f,v);
  Walker w;
  // The actual station exit is covered by harbour_arrivals. Here the
  // station coordinate is only a return token when no open ground exists.
  auto outside=a.good?a.street:db.stations.at(db.nearest(v.p)).street;
  w.place(outside,yawOf(-a.normal));
  Directory::DoorChoice selected;selected.remember(v,f,a);
  if(a.good){
   ++publicGround;
   if(a.nearby)++front;
   if(!w.insideBuilding(city,w.p))++unoccupied;
   if(rooms.near(city,w).f==&f)++direct;
   else if(f.a>w.p.y+3.1f)++upper;
   expect(selected.facing(w)&&selected.target().f->id==v.id,"wrong selected door");
   auto away=w;away.yaw+=PI;expect(!selected.facing(away),"selection behind player");
   away=w;away.p.x+=2;expect(!selected.facing(away),"selection outside range");
   away=w;away.flying=true;expect(!selected.facing(away),"selection in flight");
   ++chosen;
  }else{
   expect(!selected.facing(w)&&!selected.target().f,"remote entrance at station");
  }
  ++visits;
  auto target=a.good?selected.target():Interiors::Target{&f,v.tile,a.door,a.normal};
  if(!rooms.enter(city,w,target)||!rooms.active()||
     !rooms.plan.free(w.p)||!std::isfinite(w.p.x+w.p.y+w.p.z)||!rooms.atExit(w.p)||
     !rooms.interact(city,w)||rooms.active()||length(w.p-outside)>.001f){
   if(invalid<25)std::cerr<<"Entry/exit failure "<<v.id<<" at "<<v.tile.first<<" "<<v.tile.second<<" part "<<v.part<<"\n";
   ++invalid;rooms.reset();
  }
  if(!(visits%25000))std::cout<<visits<<" checked, "<<invalid<<" failed"<<std::endl;
 }
 std::cout<<visits<<" directory round trips, "<<invalid<<" failed. "<<tileCount<<" tiles.\n"
          <<unoccupied<<" unoccupied out of "<<publicGround<<" ground positions, "<<front<<" by facade, "
          <<visits-publicGround<<" station fallbacks.\n"
          <<direct<<" directly selected from outside with E, "<<upper<<" other parts above street reach.\n"
          <<chosen<<" explicit choices preserved at the outside approach.\n"<<std::flush;
 expect(visits>=280434&&!invalid&&unoccupied==publicGround,"building entry regression");
}
int main(int argc,char**argv){
 db.init();Interiors rooms;rooms.init();Directory d;City city;
 vec3 here={549.8f,5.1f,-104.f};
 auto start=std::chrono::steady_clock::now();
 d.open(rooms.data,here);
 std::cout<<"Index "<<d.rows.size()<<" rows in "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<" seconds\n";
 expect(d.results.size()==d.rows.size(),"nearby coverage");
 if(argc==2&&string(argv[1])=="--world"){world(d,city,rooms);return 0;}
 expect(argc==1,"usage: harbour_directory [--world]");
 int addresses=0,cafe=0,count=0,withNames=0,observed=0;
 Key current;vector<Feature> data;
 for(auto&v:d.rows){
  if(v.tile!=current||!data.size()){current=v.tile;data=db.blocks.load(v.tile);}
  expect(v.part<data.size()&&data[v.part].id==v.id,"building identity");
  auto&f=data[v.part];
  expect(std::isfinite(v.p.x+v.p.z)&&f.p.size()>2,"bad coordinate");
  if(v.cafe){++cafe;continue;}
  ++count;addresses+=!v.address.empty();withNames+=!v.title.empty();
  observed+=v.rooms;
 }
 std::cout<<count<<" parts, "<<addresses<<" with addresses, "<<withNames<<" with names, "<<observed<<" mapped rooms\n";
 expect(count>=280434&&cafe==1&&addresses>=129116,"unexpected footprint count");
 for(int i=1;i<int(d.results.size());i++)expect(d.results[i].distance>=d.results[i-1].distance,"result ordering");
 auto lookup=[&](string q){d.query=q;d.search();expect(d.current()!=nullptr,"query not found");auto row=d.current();
  std::cout<<q<<" -> "<<d.results.size()<<" results, first "<<row->id<<" "<<row->name()<<" ("<<row->rooms<<")\n";
  return *row;
 };
 for(auto query:{"mid levels","Central-Mid-Levels Escalator","escalator","半山扶梯"}){
  lookup(query);expect(d.escalator(),"missing Central–Mid-Levels connection");
 }
 lookup("Central Market");expect(!d.escalator(),"market entrance replaced by walkway");
 expect(lookup("mAcChInA").cafe&&d.results.size()==1,"cafe");
 auto coffee=d.results[0].idx;
 expect(lookup("#"+to_string(coffee+1)).cafe,"unique ID");
 expect(lookup("告士打道181-185號").id==macchina::block,"Chinese address");
 d.erase();expect(d.query=="告士打道181-185","UTF-8 backspace");
 expect(lookup("325-335 Jaffe Road").id==macchina::block,"alternate address");
 expect(d.selected()&&d.selected()->kind==Directory::Alternative,"show alternate address");
 expect(lookup("181-185 Gloucester Road").id==macchina::block,"English address");
 expect(lookup("1103127069").id==macchina::block,"BuildingID");
 expect(lookup("MIKIKI").rooms>0,"indoor priority");
 expect(lookup("Sincere House").id==1108234277,"Sincere House");
 expect(lookup("先施大廈").id==1108234277,"Sincere House Chinese");
 lookup("Starbucks");expect(d.results.size()>8,"shop inventory");
 expect(d.selected()&&d.selected()->kind==Directory::Room,"prioritize mapped shops");
 int found=0,upper=0,mapped=0,tenants=0,facade=0;
 for(auto&item:d.results){
  auto*label=d.label(item);
  if(!label)continue;
  expect(Directory::normal(label->name).find("STARBUCKS")!=string::npos,"selected label");
  auto&v=d.rows[item.idx];
  auto objects=db.blocks.load(v.tile);
  auto&f=objects[v.part];
  Walker player;
  player.place(v.p,0);
  rooms.reset();
  expect(rooms.enter(city,player,{&f,v.tile,f.p[0],{0,0,1}}),"no building entrance");
  if(!Directory::atShop(rooms,player,*label))continue;
  expect(rooms.plan.level==label->floor&&rooms.plan.free(player.p),"unsafe shop arrival");
  bool seen=false;
  for(auto&unit:rooms.plan.units)if(unit.name==label->name&&dist(player.p,unit.door)<2.13f){
   if(label->kind==Directory::Room)expect(unit.mapped&&unit.id==label->ref,"wrong actual room");
   seen=true;
  }
  expect(seen,"missed door");
  found++;mapped+=label->kind==Directory::Room;upper+=label->floor!=0;
  tenants+=label->kind==Directory::Tenant;facade+=label->kind==Directory::Frontage;
 }
 std::cout<<found<<" direct coffee shop arrivals, "<<mapped<<" room, "<<tenants<<" tenant, "
          <<facade<<" frontage, "<<upper<<" above/below street\n";
 expect(found>=10&&upper&&mapped&&tenants,"too few shop arrivals");
 rooms.reset();
 lookup("星巴克");expect(d.selected()&&d.selected()->kind==Directory::Room,"Chinese shop search");
 d.move(80);expect(d.top>0&&d.selection<d.top+d.page,"scroll");
 d.move(-100);expect(!d.top&&!d.selection,"return");
 d.query="#99999999999999";d.search();expect(!d.current(),"invalid number");
 int visits=0,street=0;
 for(int i=0;i<240;i++){
  auto v=lookup("#"+to_string(1+hash32(i)%d.rows.size()));
  if(v.cafe)continue;
  rooms.reset();city.tiles.clear();
  auto objects=db.blocks.load(v.tile);
  auto&f=objects[v.part];
  for(int x=-1;x<=1;x++)for(int z=-1;z<=1;z++){
   Key k={v.tile.first+x,v.tile.second+z};
   auto&t=city.tiles[k];t=std::make_unique<Tile>();t->k=k;t->lod=2;t->buildings=db.blocks.load(k);
  }
  auto start=Directory::arrival(city,f,v);
  Walker player;
  player.place(start.street,yawOf(-start.normal));
  if(start.good)expect(!player.insideBuilding(city,player.p),"blocked street");
  street+=start.nearby;
  expect(rooms.enter(city,player,{&f,v.tile,start.door,start.normal}),"enter failed");++visits;
  expect(rooms.plan.free(player.p)&&std::isfinite(player.p.y),"invalid ground floor");
  rooms.leave(city,player);expect(dist(start.street,player.p)<.01f,"street return");
 }
 std::cout<<visits<<" entrances, "<<street<<" on selected facade\n";
}
