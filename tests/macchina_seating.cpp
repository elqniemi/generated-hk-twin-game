// Standalone CPU checks. Build from the project root as in docs/macchina-seating.md.
#include "macchina_seating.hpp"

namespace {
void require(bool ok,const char*what){if(!ok)throw std::runtime_error(what);}
bool contains(macchina::SeatingBounds b,vec3 p){
 const vec2 tolerance(.00001f);
 return all(greaterThanEqual(flat(p),b.minXZ-tolerance))&&all(lessThanEqual(flat(p),b.maxXZ+tolerance));
}

// Drop a vertical ray onto the real leather or fabric. This catches changes
// to the shaped surfaces that would leave a patron sitting in mid-air.
float height(const Mesh&m,vec3 p){
 float y=-1;
 for(size_t i=0;i<m.idx.size();i+=3){
  auto&v=m.v[m.idx[i]];
  int material=v.color>>24;
  if(material!=74&&material!=76)continue;
  vec3 b=m.v[m.idx[i+1]].pos-v.pos,c=m.v[m.idx[i+2]].pos-v.pos;
  mat2 basis(flat(b),flat(c));
  if(abs(determinant(basis))<1e-9f)continue;
  vec2 q=inverse(basis)*flat(p-v.pos);
  if(min(q.x,q.y)>=-.00001f&&q.x+q.y<=1.00001f)y=max(y,v.pos.y+q.x*b.y+q.y*c.y);
 }
 return y;
}

template<size_t N>
void check(const char*name,void(*build)(Mesh&),const array<macchina::SeatAnchor,N>&seats,
           vec3 limit,size_t budget){
 Mesh m;
 u32 initial=seed;
 build(m);
 require(seed==initial,"builder modified world seed");
 require(m.lights.empty(),"unexpected room lights");
 size_t triangles=(m.idx.size()+m.transparent.size())/3+m.boxes.size()*12;
 require(triangles<=budget,"triangle budget exceeded");
 std::set<int> materials;
 auto bounds=[&](vec3 p,u32 color){
  require(all(lessThanEqual(abs(p),limit+vec3(.00001f)))&&p.y>=-.00001f,"out of bounds");
  int material=color>>24;
  if(material==SHADOW)return;
  if constexpr(N==2){
   require(contains(macchina::diningBounds,p),"outside dining bounds");
  }else{
   if(material==76&&p.y<=macchina::seating::rugHeight)return;
   const auto&rects=macchina::loungeBounds;
   bool inside=std::any_of(rects.begin(),rects.end(),[&](auto b){return contains(b,p);});
   require(inside,"outside lounge collision bounds");
  }
 };
 auto finish=[&](u32 color,float e){
  int mat=color>>24;
  materials.insert(mat);
  require(std::isfinite(e)&&e>=0,"invalid material");
  if(mat>=71)require(mat<=77&&e<=1,"invalid finish or opacity");
 };
 for(auto&v:m.v){
  bounds(v.pos,v.color);finish(v.color,v.emit);
  require(std::isfinite(v.uv.x)&&std::isfinite(v.uv.y),"invalid UV");
  require(abs(length(vec3(unpackSnorm4x8(v.normal)))-1.f)<.012f,"invalid normal");
 }
 for(auto&box:m.boxes){
  finish(box.color,box.emit);
  for(float x:{-.5f,.5f})for(float y:{-.5f,.5f})for(float z:{-.5f,.5f})
   bounds(box.center+x*box.r+y*box.u+z*box.n,box.color);
  require(dot(cross(box.r,box.u),box.n)>0,"invalid box");
 }
 for(int mat:{71,73,74,int(LABEL)})require(materials.count(mat),"missing finish or text");
 require(materials.count(N==2?75:76),"missing walnut or textile");
 for(auto list:{&m.idx,&m.transparent}){
  require(!list->empty()&&list->size()%3==0,"invalid triangle list");
  for(size_t j=0;j<list->size();j+=3){
   auto&a=m.v.at(list->at(j));auto&b=m.v.at(list->at(j+1));auto&c=m.v.at(list->at(j+2));
   vec3 face=cross(b.pos-a.pos,c.pos-a.pos);
   require(length(face)>1e-9f,"zero-area triangle");
   vec3 normal=vec3(unpackSnorm4x8(a.normal)+unpackSnorm4x8(b.normal)+unpackSnorm4x8(c.normal));
   require(dot(face,normal)>0,"inconsistent face and vertex normals");
   int mat=a.color>>24;
   require((mat==73||mat==SHADOW)==(list==&m.transparent),"incorrect transparency pass");
  }
 }
 for(size_t i=0;i<N;++i){
  const auto&seat=seats[i];
  if constexpr(N==7)
   require(contains(macchina::loungeBounds[i<3?0:i-2],seat.p),"seat outside its own footprint");
  require(abs(height(m,seat.p)-seat.p.y)<.005f,"seat contact height drift");
  require(abs(length(seat.facing)-1)<.001f&&seat.facing.y==0&&dot(seat.facing,seat.p)<0,
          "seat direction");
 }

 // Append to a nonempty mesh under a different world seed. Geometry, including
 // the offset of every transparent index, must be independent of both.
 Mesh copy;
 copy.tri(X,Y,Z,0xffffff);copy.pane(Y,X,Z,{0,SHADOW});copy.block(Y,1,1,1,0);
 size_t start=copy.v.size();
 seed=initial^0x7f4a7c15u;
 build(copy);
 seed=initial;
 require(copy.v.size()==m.v.size()+start&&copy.boxes.size()==m.boxes.size()+1,"repeat count");
 for(size_t j=0;j<m.v.size();++j){
  auto&a=m.v[j];auto&b=copy.v[start+j];
  require(a.pos==b.pos&&a.uv==b.uv&&a.normal==b.normal&&a.color==b.color&&a.emit==b.emit,"repeat vertex");
 }
 for(size_t j=0;j<m.boxes.size();++j){
  auto&a=m.boxes[j];auto&b=copy.boxes[j+1];
  require(a.center==b.center&&a.r==b.r&&a.u==b.u&&a.n==b.n&&a.color==b.color&&a.emit==b.emit,"repeat box");
 }
 auto match=[&](const vector<u32>&a,const vector<u32>&b,size_t skip){
  require(a.size()+skip==b.size(),"repeat indices");
  for(size_t j=0;j<a.size();++j)require(a[j]+start==b[j+skip],"incorrect index offset");
 };
 match(m.idx,copy.idx,3);match(m.transparent,copy.transparent,6);
 std::cout<<name<<"  "<<triangles<<" triangles, "<<m.v.size()<<" vertices, "<<N<<" anchors\n";
}
}
int main(){
 db.init();
 check("Lounge",macchina::lounge,macchina::loungePlaces,{2.08f,1.f,1.38f},32000);
 check("Dining",macchina::dining,macchina::diningPlaces,{.42f,1.f,.99f},4800);
}
