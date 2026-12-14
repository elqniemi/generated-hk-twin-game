#include "../src/ferry_vessel.hpp"
#include "../src/harbour_water.hpp"

namespace {
using namespace ferry;
void require(bool ok,const char*what){
 if(!ok)throw std::runtime_error(what);
}
size_t triangles(const Mesh&m){return (m.idx.size()+m.transparent.size())/3+12*m.boxes.size();}
bool finitePoint(vec3 p){
 return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);
}
void validate(const Mesh&m){
 for(auto&v:m.v){
  require(finitePoint(v.pos)&&length(vec3(unpackSnorm4x8(v.normal)))>.94f,"invalid vessel vertex");
  require(std::isfinite(v.emit)&&std::isfinite(v.uv.x)&&std::isfinite(v.uv.y),"bad wake or glass parameter");
 }
 for(auto indices:{&m.idx,&m.transparent}){
  require(indices->size()%3==0,"incomplete triangle");
  for(auto index:*indices)require(index<m.v.size(),"vertex index out of bounds");
  for(size_t j=0;j<indices->size();j+=3){
   auto p=m.v[indices->at(j)].pos,q=m.v[indices->at(j+1)].pos,r=m.v[indices->at(j+2)].pos;
   require(len2(cross(q-p,r-p))>1.e-14f,"degenerate vessel triangle");
  }
 }
 for(const auto&b:m.boxes)
  require(finitePoint(b.center)&&dot(cross(b.r,b.u),b.n)>1.e-10f,"reflected or degenerate vessel instance");
 for(auto&l:m.lights)require(finitePoint(l.p)&&l.radius>0,"invalid cabin light");
}
bool contains(const Instance&b,vec3 p){
 p-=b.center;
 for(auto v:{b.r,b.u,b.n})if(abs(dot(p,v))>len2(v)*.5f)return false;
 return true;
}
void climb(const Spec&v,const Mesh&m,float direction){
 float next=direction>0?deck::stairFoot-.31f:deck::stairHead+.31f;
 vec3 p{0,direction>0?v.deck:v.upper,next};
 float expected=direction>0?v.upper:v.deck;
 int count=0;
 for(int k=0;k<110;k++){
  auto q=p+Z*(.048f*direction);
  require(support(v,p,q,q.y),"stair entry, ascent or exit blocked");
  if(abs(p.y-q.y)>.001f){
   ++count;
   require((q.y-p.y)*direction>0&&abs(p.y-q.y)<.19f,"stair step height or direction");
  }
  for(const auto&box:m.boxes)
   require(!contains(box,q+Y*.94f)&&!contains(box,q+Y*1.72f),"solid ceiling or fitting in passenger stair");
  p=q;
 }
 require(count==deck::rises&&abs(p.y-expected)<.01f,"missing stair rise or wrong landing");
}
void walk(const Spec&v,const Mesh&m){
 for(float s:{-1.f,1.f}){
  auto p=spawn(v,s);
  float h=0;
  require(support(v,p,p,h)&&h==v.deck,"closed-door spawn");
  auto q=boarding(v,s);
  require(!support(v,p,q,h)&&!support(v,p,q,h,-s),"walked out of a closed gate");
  require(support(v,p,q,h,s)&&h==v.deck,"open boarding gate blocked");
  require(!support(v,p,q+Z*.91f,h,s),"passed through door post");
  require(!support(v,p,q+X*(s*.26f),h,s),"left the vessel off a berth");
  for(bool upper:{false,true}){
   float y=upper?v.upper:v.deck;
   vec3 a={s*1.271f,y,deck::start(v,upper)+.4f};
   for(;a.z<deck::end(v,upper)-.4f;a.z+=.063f)
    require(support(v,a,a,h)&&h==y,"stair guard or seat blocks centre passage");
   require(!support(v,a,{0,y,deck::end(v,upper)},h),"walked through bridge");
   require(!support(v,a,{s*deck::stairHalf,y,-2.16f},h),"passed through stair guard");
  }
  climb(v,m,s);
 }
 int passengers=0;
 for(int i=0;i<int(seats(v).size());i++){
  auto p=seats(v)[i].p;
  float y;
  require(!support(v,p,p,y),"walked through a seat");
  if(occupied(v,i)){
   ++passengers;
   require(i%deck::count(v)!=0&&i%deck::count(v)!=deck::count(v)-1,"blocked passenger access");
  }
 }
 require(passengers>=5&&passengers<int(seats(v).size()*.2f),"missing passengers or no free seats");
 require(sheltered(v,spawn(v,1))&&sheltered(v,{0,v.upper,2}),"rain reaches covered saloon");
 if(!deck::star(v))require(!sheltered(v,{0,v.upper,-13}),"outside terrace sheltered");
}
void ship(const Spec&v){
 size_t previous=0;
 std::cout<<v.name<<"  ";
 for(int lod=0;lod<4;lod++){
  Mesh m;
  vessel::Cabin(m,v,lod).build();
  validate(m);
  size_t count=triangles(m);
  require(count>previous&&count<array<size_t,4>{650,3800,17200,76000}[lod],"vessel LOD triangle budget");
  if(lod>=2){
   require(m.lights.size()>=12&&m.transparent.size()>48,"missing fixtures or cabin glazing");
   walk(v,m);
  }else require(m.lights.empty()&&m.transparent.empty(),"distant vessel allocated passenger effects");
  previous=count;std::cout<<count<<"  ";
 }
 Mesh gate;
 vessel::Cabin(gate,v,2).gateLeaf();validate(gate);
 require(!gate.boxes.empty(),"missing gate leaf");
 std::cout<<"triangles, "<<seats(v).size()<<" seats\n";
}
void waterGrid(){
 vec3 centre={-14000.f,0,12160.f};
 for(int quality:{0,3}){
  Mesh m;
  harbourWater::surface(m,centre,quality);
  validate(m);
  require(triangles(m)<size_t(quality?8000:3600),"ocean vertex work above budget");
  require(m.v.front().pos.x<centre.x-sight::farPlane&&m.v.back().pos.z>centre.z+sight::farPlane,
          "sea stops before horizon");
  float spacing=quality?4.f:8.f;
  int local=0;
  for(auto&v:m.v){
   require(v.pos.y==.69f&&(v.color>>24)==SEA,"incorrect water datum or material");
   auto q=abs(v.pos-centre);
   if(max(q.x,q.z)>80.f)continue;
   require(mod(q.x,spacing)==0&&mod(q.z,spacing)==0,"water grid shifts under a moving camera");
   local++;
  }
  int n=int(160/spacing)+1;
  require(local==n*n,"missing near-water vertices");
 }
}
void wakes(){
 Mesh m;
 auto center=vec3(500,.69f,2900);
 for(float speed:{-7.f,0.f,7.f}){
  int calls=0;
  m.clear();
  wake::append(m,center,Z,speed,40.f,10.5f,true,3,7.f,[&](float age){
   ++calls;return center-Z*(speed*age)+X*(age*age*.118f);
  });
  validate(m);
  require(m.transparent.size()%6==0&&m.transparent.size()<=1494,"foam strip budget");
  require(calls==(speed==0?0:24),"stationary or moving route history count");
  float behind=0,turn=0;
  for(auto&v:m.v)if(v.emit<-.01f&&v.emit> -2.f){
   require(v.pos.y>.69f&&v.pos.y<.85f,"wake above or below waterline");
   behind=max(behind,(center.z-v.pos.z)*sign(speed));
   turn=max(turn,v.pos.x-center.x);
  }
  if(speed!=0)require(behind>85&&turn>26,"propeller wash ignores signed speed or curved course");
 }
}
}
int main(){
 try{
  db.init();for(auto&v:ferry::vessels)ship(v);waterGrid();wakes();
 }catch(std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
