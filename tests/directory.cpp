#include "interface.hpp"
#include <iostream>
#include <chrono>
static void expect(bool ok,const char*error){if(!ok)throw std::runtime_error(error);}
int main(){
 db.init();Interiors rooms;rooms.init();Directory d;City city;
 vec3 here={549.8f,5.1f,-104.f};
 auto start=std::chrono::steady_clock::now();
 d.open(rooms.data,here);
 std::cout<<"Index "<<d.rows.size()<<" rows in "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<" seconds\n";
 expect(d.results.size()==d.rows.size(),"nearby coverage");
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
