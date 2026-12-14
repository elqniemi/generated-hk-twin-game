#include "../src/mobility.hpp"
#include <chrono>

namespace {
void require(bool ok,const char*message){
 if(!ok)throw std::runtime_error(message);
}
size_t triangles(const Mesh&m){return (m.idx.size()+m.transparent.size())/3+12*m.boxes.size();}
bool finite3(vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
void validate(const Mesh&m,bool marine=false){
 require(triangles(m)>0&&m.idx.size()%3==0&&m.transparent.size()%6==0,"invalid triangle lists");
 for(auto&v:m.v)require(finite3(v.pos)&&length(vec3(unpackSnorm4x8(v.normal)))>.94f,"invalid vertex or normal");
 for(u32 i:m.idx)require(i<m.v.size(),"opaque index outside stream");
 for(u32 i:m.transparent){
  require(i<m.v.size(),"glass index outside stream");
  auto&v=m.v[i];u32 mat=v.color>>24;
  require(mat==47||(marine&&mat==SHADOW&&v.pos.y>.69f),"bad pane or submerged wake");
 }
 for(auto&b:m.boxes)require(finite3(b.center)&&abs(dot(cross(b.r,b.u),b.n))>1.e-9f,"degenerate box");
 for(auto&l:m.lights)require(finite3(l.p)&&l.radius>0,"invalid lamp");
}
template<typename T>bool same(const vector<T>&a,const vector<T>&b){
 return a.size()==b.size()&&(a.empty()||std::memcmp(a.data(),b.data(),a.size()*sizeof(T))==0);
}
bool equalMesh(const Mesh&a,const Mesh&b){
 return same(a.v,b.v)&&same(a.idx,b.idx)&&same(a.transparent,b.transparent)&&same(a.boxes,b.boxes)&&same(a.lights,b.lights);
}
Camera view(vec3 eye,vec3 dir){
 Camera c{};c.eye=eye;c.dir=unit(dir);c.update(1.6f);return c;
}
void roads(){
 Mesh scene;
 scene.quad(vec3(0),X,X+Y,Y,0x243241);
 scene.block(X,1,1,1,0x253241);
 scene.light(Y,Z,1);
 auto initial=scene;
 mobility::roadAtSpeed(scene,X,unit(X+Y*.1f),1,134,8,2,2,0);
 validate(scene);
 require(scene.v.front().pos==initial.v.front().pos&&scene.boxes.front().center==X&&scene.lights.front().p==Y,
         "grade transformed the caller's mesh");
 Mesh parked=initial;
 mobility::roadAtSpeed(parked,X,unit(X+Y*.1f),1,134,8,95,2,0);
 require(equalMesh(scene,parked),"stopped vehicle changed");
 for(int kind=0;kind<=3;kind++){
  size_t largest=0,far=0;
  for(u32 id=0;id<30;id++)for(float d:{6.f,18.f,39.f,94.f}){
   auto build=[&](float t,int q){
    Mesh a;mobility::road(a,{543,5,-104},forward(.785f),kind,id,d,t,q);return a;
   };
   auto a=build(12,2);validate(a);
   require(equalMesh(a,build(12,2)),"road replay changed");
   if(d==6){
    require(!a.transparent.empty()&&a.lights.size()==4,"missing near glass or lights");
    require(!equalMesh(a,build(12.05f,2)),"wheels did not rotate");
    largest=std::max(largest,triangles(a));
   }
   if(d==94){
    require(a.transparent.empty()&&a.lights.empty(),"far vehicle still transparent or lit by point lights");
    far=std::max(far,triangles(a));
   }
   require(triangles(build(12,0))<=triangles(a),"fast mode increased vehicle geometry");
  }
  std::cout<<"kind "<<kind<<" maximum near "<<largest<<" far "<<far<<" triangles\n";
  require(largest<14000&&far<900&&far*3<largest,"road LOD budget exceeded");
 }
}
void water(){
 using namespace mobility::detail;
 const auto&boats=fleet();
 require(boats.size()>=24,"incomplete vessel pack");
 float clearance=1e6f,speed=0;
 vector<vec3> positions(boats.size());
 for(int t=0;t<3600;t++){
  for(size_t i=0;i<boats.size();i++){
   auto&v=boats[i];auto a=v.sample(t),b=v.sample(t+1);
   require(finite3(a.p)&&abs(length(a.f)-1)<1e-4f&&a.p.y==.69f,"invalid vessel pose");
   if(t%7==0)require(db.ground(a.p)<.69f,"route crossed terrain");
   speed=max(speed,dist(a.p,b.p));
   positions[i]=a.p;
   for(size_t j=0;j<i;j++){
    float margin=dist(a.p,positions[j])-.5f*(hulls[v.kind].length+hulls[boats[j].kind].length);
    clearance=min(margin,clearance);
   }
  }
 }
 std::cout<<boats.size()<<" vessels, minimum spacing after half-lengths "<<clearance<<" m, fastest step "<<speed<<" m/s\n";
 require(clearance>1&&speed<17,"route speed or spacing invalid");
 for(auto&v:boats){
  auto p=v.sample(33);
  require(dist(p.p,v.sample(3633).p)<.06f,"hourly route did not repeat");
  for(int lod=0;lod<4;lod++){
   Mesh m;Ship ship(m,p,v.kind,127,lod,33);ship.draw();wake(m,view(p.p,p.f),true,v,p,33,lod,25);
   validate(m,true);
  }
 }
 auto c=view({357,26.65f,2979},forward(-2.45f)+Y*.103f);
 auto draw=[&](const Camera&camera,float time){
  Mesh m;mobility::marine(m,camera,time,2);return m;
 };
 auto m=draw(c,2);validate(m,true);
 seed=4507;auto other=draw(c,2);seed=852;
 require(!equalMesh(m,other),"seed did not affect vessels");
 require(!m.transparent.empty()&&equalMesh(m,draw(c,2))&&!equalMesh(m,draw(c,3)),"marine replay or motion failed");
 std::cout<<"harbour camera "<<triangles(m)<<" triangles\n";
 c.interior=1;require(!triangles(draw(c,2)),"indoor boats");
 require(!triangles(draw(view({0,870,0},{.01f,1,0}),2)),"boats above horizon");
 require(!triangles(draw(view({-23000,5,-18400},X),2)),"boats far inland");
}
void benchmark(){
 using clock=std::chrono::steady_clock;
 auto c=view({357,26.65f,2979},forward(-2.45f)+Y*.103f);
 Mesh m;
 for(int q=0;q<3;q++){
  auto start=clock::now();size_t count=0;
  for(int i=0;i<600;i++){
   float t=i/30.f;m.clear();
   for(int j=0;j<12;j++)mobility::road(m,vec3(0),forward(t*.02f),j%4,189+j,j*8+9,t,q);
   mobility::marine(m,c,t,q);count+=triangles(m);
  }
  double ms=std::chrono::duration<double,std::milli>(clock::now()-start).count()/600;
  std::cout<<"quality "<<q<<" 12 vehicles + harbour, "<<count/600<<" avg triangles, "<<ms<<" ms/build (CPU only)\n";
 }
}
}
int main(int argc,char**argv){
 using namespace mobility::detail;
 for(u32 id=0;id<32768;++id){
  int empty=upperWindowSeat(id);
  require((empty<0)==(hash32(id+44)%5>=2),"moved an empty window seat");
  require(empty!=11&&empty<=12,"front passenger still clips side view");
  if(empty>=0&&empty<11)require(hash32(id+33+empty)%5>=2,"passenger placed on another rider");
 }
 try{
  db.init();roads();water();
  if(argc>1&&string(argv[1])=="--benchmark")benchmark();
 }catch(const std::exception&e){std::cerr<<"mobility: "<<e.what()<<"\n";return 1;}
}
