#include "navigation.hpp"
#include "places.hpp"
#include <iostream>

namespace {
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}

// The existing one-way road and the two side lanes have real moving traffic
// and pedestrians. Check their centre strips before uploading the meshes.
void passage(vec3 p){
 float u=dot(p-lkf::origin,lkf::U),v=dot(p-lkf::origin,lkf::V);
 require(std::isfinite(u+v+p.y)&&abs(u)<50&&abs(v)<23&&p.y>15&&p.y<65,"invalid fixture coordinates");
 if(abs(v)<2.57f)require(p.y-db.ground(p)>4.4f,"intrusion into D'Aguilar Street");
 if(abs(u-.4f)<1.17f)require(p.y-db.ground(p)>2.35f,"intrusion into the crossing");
}
size_t render(int quality){
 Groups block;
 lkf::build(block,{-6,25},quality);
 lkf::build(block,{-7,26},quality);
 require(block.parts.empty(),"fixture spill into adjacent tiles");
 lkf::build(block,{-6,26},quality);
 size_t lamps=0,panels=0,triangles=0;
 for(auto&[k,part]:block.parts){
  const auto&m=part.m;
  lamps+=m.lights.size();
  for(auto&light:m.lights)require(light.radius>0&&std::isfinite(light.radius+length(light.color)),"invalid light");
  for(auto&v:m.v){
   passage(v.pos);
   require(std::isfinite(v.uv.x+v.uv.y+v.emit),"invalid shader input");
   require(abs(length(vec3(unpackSnorm4x8(v.normal)))-1.f)<.018f,"malformed normal");
   if((v.color>>24)==LED){
    panels++;
    require(v.uv.x>=0&&v.uv.x<=7&&v.uv.y>=0&&v.uv.y<=1&&v.emit>0,"invalid LED panel");
   }
  }
  for(auto*index:{&m.idx,&m.transparent}){
   require(index->size()%3==0,"incomplete triangle");
   for(auto i:*index)require(i<m.v.size(),"invalid geometry index");
   for(size_t j=0;j<index->size();j+=3){
    auto p=[&](int k){return m.v[(*index)[j+k]].pos;};
    require(length(cross(p(1)-p(0),p(2)-p(0)))>1e-8f,"zero area triangle");
   }
   triangles+=index->size()/3;
  }
  for(auto&b:m.boxes){
   require(dot(cross(b.r,b.u),b.n)>1e-9f,"zero volume fixture");
   for(float r:{-.5f,.5f})for(float y:{-.5f,.5f})for(float z:{-.5f,.5f})passage(b.center+b.r*r+b.u*y+b.n*z);
   triangles+=12;
  }
 }
 require(panels>=4*12&&panels%4==0&&lamps>0,"missing screens or lights");
 std::cout<<"Quality "<<quality<<", "<<panels/4<<" panels, "<<lamps<<" light sources, "<<triangles<<" triangles\n";
 return triangles;
}
struct Ped {vec3 p,d;float phase,dist;u32 id;bool wet,inside,idle;};
struct Scene {vec3 surfacePoint(vec3 p)const{return db.floorPoint(p);}};
vector<Ped> sample(float t){
 Camera c;
 c.eye=lkf::site(-9,0,32.51f);
 c.dir=lkf::U;
 c.update(16.f/9.f);
 vector<Ped> people;
 lkf::nightlife(people,c,t,3,Scene{});
 bool walkers=false,groups=false;
 for(auto&w:people){
  float v=dot(w.p-lkf::origin,lkf::V);
  require(abs(v)>3.15f&&abs(w.p.y-db.ground(w.p)-.013f)<.002f,"street crowd outside pavement");
  if(!w.idle)require(!lkf::blocked(w.p),"pedestrian walked into street furniture");
  require(abs(length(w.d)-1.f)<.001f&&std::isfinite(w.phase),"invalid pedestrian motion");
  walkers|=!w.idle;groups|=w.idle;
 }
 require(walkers&&groups,"missing walking or idle crowd");
 c.eye.x+=200;
 auto count=people.size();
 lkf::nightlife(people,c,t,3,Scene{});
 require(people.size()==count,"crowd outside local district");
 return people;
}
void walking(){
 using namespace lkf;
 for(auto glyph:utf8("蘭桂坊中環香港加州大廈"))require(db.glyphs.count(glyph),"missing bilingual sign glyph");
 auto start=std::find_if(places.begin(),places.end(),[](auto&v){return v.code=="lkf";});
 require(start!=places.end(),"missing starting place");
 City city;
 for(Key k: {Key(-6,26),Key(-7,26)}){
  auto tile=std::make_unique<Tile>();tile->k=k;tile->lod=2;
  tile->buildings=db.blocks.load(k);tile->roads=db.streets.load(k);
  tile->survey.load(k);
  city.tiles.emplace(k,std::move(tile));
 }
 Walker w;
 w.place(city.surfacePoint({start->x,0,start->z}),start->yaw);
 w.pitch=start->pitch;
 require(!w.insideBuilding(city,w.p,.33f)&&!blocked(w.p),"blocked arrival");
 Camera camera;
 w.setCamera(camera,0,66);camera.update(1.6f);
 for(auto p:{site(3.57f,4.633f,35.6f),site(3.41f,-7.f,43.f)})
  require(camera.intersects(p-vec3(.11f),p+vec3(.11f)),"arrival misses street plate or digital corner");
 for(int i=0;i<80;i++)require(w.move(city,forward(start->yaw)*.075f),"cannot walk to the junction");
 for(float u=-12;u<=44;u+=.25f)
  for(float v:{-3.88f,0.f,3.38f})require(!blocked(site(u,v)),"obstructed through path");
 for(float v=-16;v<=15;v+=.25f)require(!blocked(site(0,v)),"obstructed crossing");
 w.place(city.surfacePoint(site(5.45f,4.1f)),yawOf(V));
 for(int i=0;i<42;i++)if(!w.move(city,V*.075f))break;
 float v=dot(w.p-origin,V);
 require(v>6.24f&&v<6.35f,"unable to approach café tables or walked through them");
}
}
int main(){
 db.init();
 auto fast=render(0);
 render(1);render(2);
 auto ultra=render(3);
 require(ultra>fast&&ultra<60000,"unexpected fixture detail");
 walking();
 for(float t:{2.f,158.28f,160.2f,161.78f}){
  auto a=sample(t);sample(t+67);auto b=sample(t);
  require(a.size()==b.size(),"crowd changed on replay");
  for(size_t i=0;i<a.size();i++)
   require(a[i].id==b[i].id&&a[i].p==b[i].p&&a[i].phase==b[i].phase,"non-deterministic crowd");
 }
}
