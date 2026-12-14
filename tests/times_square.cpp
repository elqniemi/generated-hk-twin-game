#include "interiors.hpp"
#include "places.hpp"

// CPU checks for Russell Street. There is no OpenGL upload in this test.
namespace {
void require(bool ok,const char* why){
 if(!ok)throw std::runtime_error(string("Times Square: ")+why);
}
struct Count{
 int displays=0,triangles=0;
 void add(const Mesh& m){
  for(const auto&v:m.v){
   require(std::isfinite(v.pos.x+v.pos.y+v.pos.z+v.uv.x+v.uv.y+v.emit),"invalid vertex");
   if(v.color>>24==LED)displays++;
  }
  for(const auto* index:{&m.idx,&m.transparent}){
   require(index->size()%3==0,"incomplete triangle");
   for(auto i:*index)require(i<m.v.size(),"invalid index");
   for(size_t i=0;i<index->size();i+=3){
    auto p=[&](size_t j){return m.v[(*index)[i+j]].pos;};
    require(length(cross(p(1)-p(0),p(2)-p(0)))>1.e-9f,"zero area triangle");
   }
   triangles+=int(index->size()/3);
  }
  for(auto&b:m.boxes){
   require(std::isfinite(b.center.x+b.center.y+b.center.z+b.emit),"invalid box");
   require(dot(cross(b.r,b.u),b.n)>1.e-9f,"collapsed box");
   triangles+=12;
  }
 }
};
void geometry(){
 using namespace times_square;
 int previous=0;
 for(int q=0;q<4;q++){
  Groups groups;
  build(groups,{11,26},q);
  require(groups.parts.empty(),"geometry leaked into neighbouring tile");
  for(int z:{27,28})build(groups,{11,z},q);
  Count count;
  for(auto&[key,part]:groups.parts)count.add(part.m);
  require(count.displays>=20,"missing clock panels or billboard");
  require(count.triangles>=previous&&count.triangles<120000,"unexpected detail budget");
  previous=count.triangles;
  std::cout<<"Preset "<<q<<"   "<<count.triangles<<" triangles\n";
 }
 for(auto ch:utf8("時代廣場銅鑼灣香港"))
  require(db.glyphs.count(ch),"missing sign glyph");
 // A single UV interval spans the three folded faces of the LED clock.
 Mesh m;
 clockTower(m,3);
 vector<Vertex> screen;
 for(auto&v:m.v)if(v.color>>24==LED)screen.push_back(v);
 require(screen.size()==12,"unexpected clock topology");
 for(int i:{4,8})for(int y:{0,1}){
  auto& left=screen[i-3+y];
  auto& right=screen[i+3*y];
  require(left.pos==right.pos&&left.uv==right.uv,"split clock panel");
 }
 Mesh a,b;
 orbits(clockDial(a,3),0);
 orbits(clockDial(b,3),1);
 require(!a.boxes.empty()&&a.boxes.size()==b.boxes.size(),"missing clock sculpture");
 require(distance(a.boxes.front().r,b.boxes.front().r)>.001f,"stationary orbit");
 require(blocked(site(-50,0,6))&&blocked(site(5.37f,0,3.18f))&&blocked(site(11.3f,0,20.06f)),"collision missing");
 for(float z=2.3f;z<23.f;z+=.25f)
  require(!blocked(site(0,0,z)),"main entrance blocked");
}
void arrive(){
 auto place=std::find_if(places.begin(),places.end(),[](auto&v){return v.code=="times-square";});
 require(place!=places.end(),"missing starting place");
 City city;
 for(int x:{11,12})for(int z:{27,28}){
  Key k{x,z};auto tile=std::make_unique<Tile>();tile->k=k;tile->lod=2;
  tile->buildings=db.blocks.load(k);tile->roads=db.streets.load(k);
  tile->survey.load(k);
  city.tiles.emplace(k,std::move(tile));
 }
 Walker w;
 w.place(db.floorPoint({place->x,0,place->z}),place->yaw);w.pitch=place->pitch;
 auto land=city.tiles.at(key(w.p))->survey.atPoint(w.p);
 std::cout<<"Arrival "<<w.p.x<<", "<<w.p.y<<", "<<w.p.z<<" on survey surface "<<land<<"\n";
 require(streets::raised(land),"arrival outside the footway");
 require(!w.insideBuilding(city,w.p,.33f)&&!times_square::blocked(w.p),"blocked arrival");
 Camera camera;
 w.setCamera(camera,0,66);camera.update(1.6f);
 for(auto at:{times_square::site(-52.4f,4.37f,9.19f),times_square::site(-38.3f,18.48f,-10.54f)})
  require(camera.intersects(at-vec3(.11f),at+vec3(.11f)),"arrival misses clock or tower");
 vec3 start=w.p,d=forward(w.yaw);
 for(int i=0;i<72;i++)require(w.move(city,d*.075f),"walk off the pavement obstructed");
 require(dist(w.p,start)>5.25f,"failed to leave start");
 // Keep the new frontage compatible with the city's footprint-based doors.
 // Walk from the north edge of the forecourt to the central lobby.
 w.place(city.surfacePoint(times_square::site(0,0,20)),yawOf(-times_square::street));
 for(int i=0;i<240;i++)
  if(!w.move(city,-times_square::street*.075f))break;
 float z=times_square::local(w.p).y;
 require(z>=2.1f&&z<2.24f,"unable to approach the glazed doors");
 Interiors rooms;
 rooms.init();
 auto target=rooms.near(city,w);
 require(target.f&&target.f->id==1103118087u,"entrance out of reach");
 vec3 outside=w.p;
 require(rooms.interact(city,w)&&rooms.active(),"could not enter Times Square");
 require(rooms.plan.free(w.p)&&rooms.atExit(w.p),"invalid lobby arrival");
 require(rooms.interact(city,w)&&!rooms.active(),"could not exit to the plaza");
 require(dist(w.p,outside)<.01f&&!times_square::blocked(w.p),"blocked after exit");
}
}
int main(){
 db.init();
 geometry();
 arrive();
}
