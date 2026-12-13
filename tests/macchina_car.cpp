#include "../src/macchina_car.hpp"
#include <iostream>
#include <stdexcept>

namespace {
void require(bool ok,const char*message){
 if(!ok)throw std::runtime_error(message);
}

// This test only needs the same glyph metrics that Atlas::init reads. No
// world chunks, graphics context or machine-specific reference images.
void loadLetters(){
 auto bytes=slurp("data/letters.hk");
 Reader file(bytes);
 db.glyphSize={1.f/80,1.f/float((bytes.size()/8+79)/80)};
 int i=0;
 while(file.more()){
  auto code=file.get<u32>();float width=file.get<float>();
  db.glyphs[code]={vec2(i%80,i/80)*db.glyphSize,width};
  i++;
 }
}
bool finite3(vec3 p){
 return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);
}
using Build=void(*)(Mesh&);
void checkAppend(Build build,const Mesh&ref){
 Mesh scene;
 scene.tri(X,Y,Z,0x8094ac);
 scene.pane({0,0,0},X,Y,{0x1e1e1e,SHADOW,1});
 scene.block({4,5,6},1,2,3,0x1e303e);
 scene.light({4,5,6},{1,1,1},2);
 const auto base=scene.v.size(),first=scene.idx.size(),panes=scene.transparent.size();
 seed=587193;
 build(scene);
 require(scene.v.size()==base+ref.v.size()&&scene.idx.size()==first+ref.idx.size()&&
         scene.boxes.size()==1+ref.boxes.size()&&scene.transparent.size()==panes+ref.transparent.size(),
         "append size or determinism");
 require(scene.v.front().pos==X&&scene.idx[1]==1&&scene.boxes[0].center==vec3(4,5,6)&&
         scene.lights.size()==1&&scene.transparent[0]==3,"overwrote prior geometry");
 for(size_t j=0;j<ref.v.size();j++){
  auto a=ref.v[j],b=scene.v[base+j];
  require(a.pos==b.pos&&a.normal==b.normal&&a.uv==b.uv&&a.color==b.color&&a.emit==b.emit,
          "vertices vary with seed or prefix");
 }
 for(size_t j=0;j<ref.idx.size();j++)
  require(scene.idx[first+j]==ref.idx[j]+base,"incorrect opaque index offset");
 for(size_t j=0;j<ref.transparent.size();j++)
  require(scene.transparent[panes+j]==ref.transparent[j]+base,"incorrect shadow index offset");
 for(size_t j=0;j<ref.boxes.size();j++){
  auto a=ref.boxes[j],b=scene.boxes[j+1];
  require(a.center==b.center&&a.r==b.r&&a.u==b.u&&a.n==b.n&&a.color==b.color&&a.emit==b.emit,
          "box instances vary with seed or prefix");
 }
}
void inspect(Build build,bool car){
 Mesh m;
 seed=852;
 build(m);
 checkAppend(build,m);
 vec3 lo(1.e6f),hi(-1.e6f);
 auto point=[&](vec3 p){
  require(finite3(p),"non-finite coordinates");lo=min(lo,p);hi=max(hi,p);
 };
 int labels=0,paint=0,rubber=0,fibre=0,visor=0;
 int pads[2][2]{},wheels[2][2]{};
 for(const Vertex&v:m.v){
  point(v.pos);
  require(std::isfinite(v.uv.x)&&std::isfinite(v.uv.y)&&std::isfinite(v.emit),"invalid UV or E");
  vec3 n=vec3(unpackSnorm4x8(v.normal));
  require(abs(length(n)-1.f)<.012f,"bad packed normal");
  int mat=v.color>>24;
  if(mat==LABEL){
   require(all(greaterThanEqual(v.uv,vec2(0)))&&all(lessThanEqual(v.uv,vec2(1.00001f))),"atlas overflow");
   labels++;
  }
  if(mat==77){
   require(v.emit>=.087f&&v.emit<=.58f,"invalid enamel roughness");
   if(!car&&v.pos.x<-.13f&&v.emit<.14f&&v.pos.y>.1f&&v.pos.y<.2f)visor++;
   paint++;
  }
  if(mat==78){
   rubber++;
   if(abs(v.pos.z)>.7f&&v.pos.y<.021f)wheels[v.pos.x>0][v.pos.z>0]++;
  }
  if(mat==79)fibre++;
 }
 for(const Instance&b:m.boxes){
  require(dot(cross(b.r,b.u),b.n)>0.f,"degenerate or reflected box");
  vec3 extent=.5f*(abs(b.r)+abs(b.u)+abs(b.n));
  point(b.center-extent);point(b.center+extent);
  if(abs(b.center.y-extent.y)<.00001f)pads[b.center.x>0][b.center.z>0]++;
 }
 auto inspectIndices=[&](const vector<u32>&indices,bool shadow){
  require(indices.size()%3==0,"incomplete triangle");
  for(size_t j=0;j<indices.size();j+=3){
   auto&a=m.v.at(indices[j]);auto&b=m.v.at(indices[j+1]);auto&c=m.v.at(indices[j+2]);
   require(length(cross(b.pos-a.pos,c.pos-a.pos))>1.e-8f,"collapsed triangle");
   require((a.color>>24)==(b.color>>24)&&(a.color>>24)==(c.color>>24),"material changes across a triangle");
   require(((a.color>>24)==SHADOW)==shadow,"shadow in wrong index stream");
  }
 };
 inspectIndices(m.idx,false);inspectIndices(m.transparent,true);
 size_t triangles=(m.idx.size()+m.transparent.size())/3+m.boxes.size()*12;
 require(triangles<=(car?65000u:9000u),"triangle budget exceeded");
 require(abs(lo.y)<.000001f,"floating or below floor");
 require(abs(lo.x+hi.x)<.001f&&abs(lo.z+hi.z)<.001f,"plan centre displaced");
 require(paint>500&&rubber>100&&labels>100,"incomplete finish");
 if(car){
  require(hi.x<=2.325f&&hi.x>=2.25f&&hi.z<=1.015f&&hi.z>.975f&&hi.y<1.24f&&hi.y>.989f,
          "car envelope");
  require(fibre>500,"missing carbon components");
  for(int x:{0,1})for(int z:{0,1})require(pads[x][z]==1&&wheels[x][z]>8,"missing pad or tire");
  for(auto&v:m.v)if(v.pos.x<-2.24f)require(v.pos.y<.37f,"nose must face -X");
 }else{
  require(abs(hi.y-.3f)<.00001f&&hi.x<.194f&&hi.z<.184f,"helmet envelope");
  require(visor>50,"visor must face -X");
 }
 std::cout<<(car?"Car":"Helmet")<<"  "<<triangles<<" triangles including "<<m.boxes.size()
          <<" boxes, "<<m.v.size()<<" vertices, "<<hi.x-lo.x<<" x "<<hi.z-lo.z<<" x "<<hi.y-lo.y<<" m\n";
}
void checkWithoutAtlas(Build build){
 Mesh m;
 build(m);
 require(!m.idx.empty()&&!m.transparent.empty(),"missing geometry before atlas initialisation");
 for(const auto&v:m.v)require((v.color>>24)!=LABEL,"glyph emitted without an atlas");
}
} // namespace
int main(){
 try{
  checkWithoutAtlas(macchina::racecar);
  checkWithoutAtlas(macchina::helmet);
  loadLetters();
  inspect(macchina::racecar,true);
  inspect(macchina::helmet,false);
 }catch(const std::exception&e){
  std::cerr<<"Macchina geometry failure: "<<e.what()<<"\n";
  return 1;
 }
}
