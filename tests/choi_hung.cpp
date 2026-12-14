#include "navigation.hpp"
#include "places.hpp"

namespace {
void require(bool ok,const char* why){
 if(!ok)throw std::runtime_error(string("Choi Hung: ")+why);
}
void geometry(){
 using namespace choi_hung;
 for(int quality=0;quality<=3;quality++){
  Groups groups;
  build(groups,{27,-12},quality);
  require(groups.parts.empty(),"geometry appears twice across tiles");
  build(groups,key(origin),quality);
  int boxes=0,triangles=0;
  for(const auto&[cell,part]:groups.parts){
   auto&m=part.m;
   for(auto&v:m.v)require(std::isfinite(dot(v.pos,v.pos)),"invalid static vertex");
   for(auto j:m.idx)require(j<m.v.size(),"invalid triangle index");
   for(auto&b:m.boxes)require(abs(dot(cross(b.r,b.u),b.n))>1.e-9f,"zero volume box");
   boxes+=int(m.boxes.size());triangles+=int(m.idx.size()/3);
  }
  std::cout<<"Preset "<<quality<<" "<<boxes<<" boxes, "<<triangles<<" faces\n";
  require(boxes>1200&&triangles>1000&&boxes<20000&&triangles<90000,"static geometry budget");
 }
}
void garageAccess(){
 using namespace choi_hung;
 City city;
 auto tile=std::make_unique<Tile>();tile->k=key(origin);tile->lod=2;
 tile->buildings=highways::streetBlocks(tile->k);
 tile->bridges.ensure(tile->k);
 city.tiles.emplace(key(origin),std::move(tile));
 Walker visitor;
 auto p=city.surfacePoint({4389.86f,0,-1700.2f});
 require(visitor.insideBuilding(city,p),"street cuts through solid parking bays");
 require(!visitor.insideBuilding(city,at(p,level)),"roof over visitor");
 auto edge=city.surfacePoint(point(18.75f,0,29));
 visitor.place(edge,yawOf(-back));
 for(int i=0;i<80;i++)visitor.move(city,-back*.096f);
 float depth=local(visitor.p).y;
 require(depth>23.85f&&depth<24.27f,"wrong parking wall clearance");
 Groups groups;
 parking(groups,2);
 int lights=0;
 for(auto&entry:groups.parts){
  auto&m=entry.second.m;
  for(auto&v:m.v){
   auto p=local(v.pos);
   require(abs(p.x)<42.78f&&abs(p.y)<23.824f&&v.pos.y<level-.217f,"fittings outside garage");
  }
  for(auto&l:m.lights){
   auto p=local(l.p);
   require(abs(p.x)<34.f&&abs(p.y)<23.f&&l.p.y<level-.34f,"garage lamp escaped");
   lights++;
  }
 }
 require(lights>3&&lights<26,"parking light budget");
}
void movement(){
 using namespace choi_hung;
 City city;
 auto pos=std::find_if(places.begin(),places.end(),[](auto&p){return p.code=="choi-hung";});
 require(pos!=places.end(),"missing starting point");
 Walker w;
 w.place({pos->x,level,pos->z},pos->yaw,-3);
 require(onDeck(w.p)&&clear(w.p),"blocked arrival");
 for(int i=0;i<115;i++)require(w.move(city,.15f*forward(w.yaw)),"centre line blocked");
 require(w.mode==-3&&abs(w.p.y-level)<.001f,"left the rooftop");
 auto before=w.p;
 require(!w.move(city,-back*8.f)&&w.p==before,"walked through basket support");
 w.place(point(10,0,20),0,-3);
 require(!w.move(city,back*5.f),"walked off podium");
 w.place(point(-17.6f,0,-20.3f),0,-3);
 auto tile=std::make_unique<Tile>();tile->k=key(w.p);tile->lod=2;
 tile->bridges.edges=db.structures.load(tile->k);
 tile->buildings=db.blocks.load(tile->k);
 city.tiles.emplace(key(w.p),std::move(tile));
 for(int i=0;i<38;i++)if(!w.move(city,-back*.14f)){
  std::cerr<<"Blocked at "<<i<<": "<<local(w.p).x<<" / "<<w.p.y<<" / "<<local(w.p).y<<"\n";
  require(false,"blocked on Tse Wai Avenue steps");
 }
 require(w.mode==-3&&w.p.y>11.94f,"missed raised bridge");
 for(int i=0;i<54;i++)require(w.move(city,back*.14f),"could not return to podium");
 require(abs(w.p.y-level)<.002f,"wrong return height");
}
void animation(){
 using namespace choi_hung;
 Crowd crowd;crowd.load();
 Camera camera;
 camera.eye=point(-1.6f,1.66f,7);camera.dir=-back;camera.update(1.7778f);
 Mesh actors;
 for(int i=0;i<36;i++){
  actors.clear();practice(actors,crowd,camera,i*.025f,3);
  require(!actors.v.empty(),"empty court");
  for(auto&v:actors.v)require(std::isfinite(dot(v.pos,v.pos))&&distance(v.pos,origin)<50,"invalid player pose");
 }
 camera.eye=origin+X*120.f;actors.clear();practice(actors,crowd,camera,0,3);
 require(actors.v.empty()&&actors.boxes.empty(),"courts visible outside district");
}
}
int main(){db.init();geometry();garageAccess();movement();animation();}
