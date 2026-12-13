#include "macchina_bar.hpp"

// CPU-only. Exercise the same glyphs and packed vertices as the game.
namespace {
void require(bool ok,const char*reason){
 if(!ok)throw std::runtime_error(reason);
}

void same(const Mesh&a,const Mesh&b){
 require(a.idx==b.idx&&a.transparent==b.transparent,"unstable indices");
 require(a.v.size()==b.v.size()&&a.boxes.size()==b.boxes.size(),"unstable mesh size");
 for(size_t i=0;i<a.v.size();i++){
  const auto&u=a.v[i];const auto&v=b.v[i];
  require(u.pos==v.pos&&u.uv==v.uv&&u.normal==v.normal&&u.color==v.color&&u.emit==v.emit,"unstable vertex");
 }
 for(size_t i=0;i<a.boxes.size();i++){
  const auto&u=a.boxes[i];const auto&v=b.boxes[i];
  require(u.center==v.center&&u.r==v.r&&u.u==v.u&&u.n==v.n&&u.color==v.color&&u.emit==v.emit,"unstable box");
 }
}
void bounds(vec3 lo,vec3 hi){
 // Allow a fraction of a millimetre for float operations at the limits.
 require(all(greaterThanEqual(lo,vec3(-4.3001f,-.0001f,-.0001f)))&&
         all(lessThanEqual(hi,vec3(3.3961f,3.4501f,3.1401f))),"room bounds or 840 mm passage");
 require(hi.z<=.6811f||lo.z>=1.5999f,"barista aisle obstructed");
}
void indices(const Mesh&m,const vector<u32>&list,bool transparent){
 require(list.size()%3==0&&!list.empty(),"invalid triangle count");
 for(size_t i=0;i<list.size();i+=3){
  for(int j=0;j<3;j++){
   require(list[i+j]<m.v.size(),"index beyond vertex buffer");
   auto material=m.v[list[i+j]].color>>24;
   require(transparent==(material==73||material==SHADOW),"incorrect alpha pass");
  }
  vec3 a=m.v[list[i]].pos,b=m.v[list[i+1]].pos,c=m.v[list[i+2]].pos;
  bounds(min(a,min(b,c)),max(a,max(b,c)));
  require(len2(cross(b-a,c-a))>1.e-17f,"zero-area triangle");
  if((m.v[list[i]].color>>24)==LABEL){
   auto corner=min(m.v[list[i]].uv,min(m.v[list[i+1]].uv,m.v[list[i+2]].uv));
   require(corner!=db.glyphs.at('?').uv,"missing glyph in bar label");
  }
 }
}
void check(const Mesh&m){
 indices(m,m.idx,false);indices(m,m.transparent,true);
 require(m.lights.empty(),"bar added room lights");
 array<int,5> seats{},bases{};
 int glass=0,labels=0,monitors=0;
 bool counter=false,bench=false;
 for(const auto&v:m.v){
  bounds(v.pos,v.pos);
  require(std::isfinite(v.uv.x)&&std::isfinite(v.uv.y)&&std::isfinite(v.emit),"invalid surface");
  require(abs(length(vec3(unpackSnorm4x8(v.normal)))-1.f)<.01f,"invalid normal");
  auto mat=v.color>>24;
  if(mat>=71&&mat<=77)require(v.emit>0&&v.emit<=1.f,"invalid material parameter");
  if(mat==73)glass++;
  if(mat==LABEL)labels++;
  if(mat==74){
   require(v.pos.z>2.6f&&v.pos.y<=.7901f,"leather above seat");
   for(size_t i=0;i<seats.size();i++)if(distance(v.pos,macchina::barSeats[i])<.001f)seats[i]++;
  }
  if(v.pos.y==0&&v.pos.z>2.5f)
   for(size_t i=0;i<bases.size();i++)if(dist(v.pos,macchina::barSeats[i])<.19f)bases[i]++;
 }
 require(glass&&labels,"missing vessels or lettering");
 for(size_t i=0;i<seats.size();i++){
  require(seats[i]&&bases[i],"seat or base missing at patron anchor");
  if(i)require(macchina::barSeats[i].x-macchina::barSeats[i-1].x>.45f,"stools overlap");
 }
 for(const auto&b:m.boxes){
  auto extent=(abs(b.r)+abs(b.u)+abs(b.n))*.5f;
  bounds(b.center-extent,b.center+extent);
  if(extent.x>3.8f&&(b.color>>24)==71){
   float top=b.center.y+extent.y;
   counter|=abs(top-1.07f)<.0001f&&abs(b.center.z-1.98f)<.0001f;
   bench|=abs(top-.94f)<.0001f&&b.center.z<.4f;
  }
  if((b.color>>24)==76&&extent.y>.55f&&extent.x>.35f&&b.center.y>2.f){
   require(abs(abs(b.center.x)-2.445f)<.001f&&abs(b.center.z-.447f)<.001f,"monitor outside cabinet");
   monitors|=b.center.x<0?1:2;
  }
  require(dot(cross(b.r,b.u),b.n)>0&&std::isfinite(b.emit),"degenerate or mirrored box");
 }
 require(counter&&bench,"work surface missing or misplaced");
 require(monitors==3,"missing blue monitor");
 require((m.idx.size()+m.transparent.size())/3+m.boxes.size()*12<47000,"triangle budget");
}
}
int main(){
 Mesh outline;
 macchina::bar(outline);
 db.init();
 Mesh first,second;
 auto originalSeed=seed;
 macchina::bar(first);
 require(seed==originalSeed,"bar changed the world seed");
 require(first.v.size()>outline.v.size()&&first.boxes.size()==outline.boxes.size()&&
         first.transparent.size()==outline.transparent.size(),"atlas loading changed physical geometry");
 check(first);
 // The photographed layout is fixed and consumes no random stream.
 seed=1234567;
 macchina::bar(second);
 same(first,second);
 // The room builder can also append the bar after other fixtures.
 Mesh appended;
 appended.rect(vec3(0),X,Y,0xffffff);
 appended.pane(Z,X,Y,{0xcccccc,73,.2f});
 appended.block(X,.1f,.1f,.1f,0x444444);
 macchina::bar(appended);
 require(appended.v.size()==first.v.size()+8&&appended.boxes.size()==first.boxes.size()+1,
         "appending replaced existing geometry");
 auto shifted=[](const vector<u32>&a,const vector<u32>&b){
  if(b.size()!=a.size()+6)return false;
  for(size_t i=0;i<a.size();i++)if(b[i+6]!=a[i]+8)return false;
  return true;
 };
 require(shifted(first.idx,appended.idx)&&shifted(first.transparent,appended.transparent),
         "appended indices reference another fixture");
 std::cout<<"Macchina bar "<<(first.idx.size()+first.transparent.size())/3+first.boxes.size()*12
          <<" triangles including "<<first.transparent.size()/3<<" transparent and "
          <<first.boxes.size()<<" boxes, five seat anchors, clear staff aisle and right passage\n";
}
