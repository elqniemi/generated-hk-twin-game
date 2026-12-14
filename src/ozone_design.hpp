#pragma once
#include "ozone_plan.hpp"
#include "ultra_street_shapes.hpp"

namespace ozone::design {
using ultra_street::Bench;
using ultra_street::Ring;
// These material indices are private to the lounge shader. Steel, labels,
// laminated glass and transparent contact marks use the shared indices.
enum Surface {Black=120,Onyx,Brass,Chrome,Mirror,Hide,Velvet,Crystal,Flame,Basalt,Wood,Wash,Deck,Inlay};
inline const Paint gold{0xc19051,Brass},bronze{0x6c4830,Brass},steel{0xd7d3c3,Chrome},
                   black{0x211c28,Black},pearl{0xe7dfe1,Onyx},ebony{0x211c22,Hide};
inline void shade(Mesh&m,vec3 p,vec3 across,vec3 deep,bool square=false){
 m.pane(p+Y*.006f,across,deep,{0x0d0a11,SHADOW,square?2.f:1.f});
}
struct Cell {
 vector<vec2> edge;
 vec2 center{};
 u32 id;
 // Clip against the perpendicular bisector of two neighbouring seeds.
 void clip(vec2 midpoint,vec2 normal){
  vector<vec2> cut;
  if(edge.empty())return;
  vec2 a=edge.back();
  float da=dot(a-midpoint,normal);
  for(auto b:edge){
   float db=dot(b-midpoint,normal);
   if((da<0)!=(db<0))cut.push_back(mix(a,b,da/(da-db)));
   if(db<0)cut.push_back(b);
   a=b;da=db;
  }
  edge.swap(cut);
 }
 bool finish(){
  // Four-cell junctions can make very short, invisible bevels. Merge
  // these before emitting triangles or picking a light fitting.
  for(int j=int(edge.size())-1;j>=0&&edge.size()>2;j--){
   if(length(edge[j]-edge[(j+1)%edge.size()])<.006f)edge.erase(edge.begin()+j);
  }
  if(edge.size()<3)return false;
  for(vec2 q:edge)center+=q;
  center/=float(edge.size());
  return true;
 }
 template<class Draw>void pairs(Draw draw)const{
  vec2 a=edge.back();for(auto b:edge){draw(a,b);a=b;}
 }
 vec2 shrink(vec2 p,float fraction)const{return mix(center,p,fraction);}
};
template<class Draw>void cells(vec2 lo,vec2 hi,int nx,int ny,u32 salt,Draw draw){
 // Jitter a bounded lattice, clip each convex cell to its exact boundary
 // and share those edges between the reveals, bevels and recessed faces.
 vector<vec2> seeds;
 RNG r(salt);
 vec2 extent=(hi-lo)/vec2(nx,ny);
 for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
  // List initialization fixes the random draw order across native and Wasm compilers.
  vec2 q=vec2(i,j)+vec2{r.range(.173f,.827f),r.range(.173f,.827f)};
  seeds.push_back(lo+extent*q);
 }
 for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
  u32 k=j*nx+i;vec2 p=seeds[k];
  Cell c{{lo,{hi.x,lo.y},hi,{lo.x,hi.y}},{},hash32(k^salt)};
  for(int z=max(0,j-3);z<=min(ny-1,j+3);z++)for(int x=max(0,i-3);x<=min(nx-1,i+3);x++){
   if(x==i&&z==j)continue;
   vec2 q=seeds[z*nx+x];
   c.clip((p+q)*.5f,q-p);
  }
  if(c.finish())draw(c);
 }
}
inline void profile(Mesh&m,const Cell&c,vec3 origin,vec3 r,vec3 u,vec3 n,
                    std::initializer_list<Ring> rings){
 auto at=[&](vec2 p,const Ring&v){
  auto q=c.shrink(p,v.r);
  return origin+r*q.x+u*q.y+n*v.y;
 };
 c.pairs([&](vec2 a,vec2 b){
  auto prev=rings.begin();
  for(auto j=prev+1;j!=rings.end();prev=j++){
   if(!j->r)m.tri(at(a,*prev),at(b,*prev),at(c.center,*j),j->finish);
   else m.quad(at(a,*prev),at(b,*prev),at(b,*j),at(a,*j),j->finish);
  }
 });
}
inline void horizontal(Mesh&m,vec2 p,float y,float a,float b,Paint c){
 m.rect(xyz(p,y),X*a,-Z*b,c);
}
inline void ceiling(Mesh&m,int quality){
 horizontal(m,{0,.5f*(back+front)},4.241f,2*width,front-back,{0x342c3e,METAL});
 cells({-width,back},{width,front},21,9,297713u,[&](const Cell&c){
  RNG r(c.id);
  float x=c.center.x,z=c.center.y;
  bool mirror=x>barLeft-.51f&&x<barRight+.5f&&z>12.178f&&z<16.677f;
  bool pool=abs(x-6.12f)<2.13f&&z<14.22f;
  float y=3.72f+.108f*cos(x*.64f)+.051f*sin(x*2.f-z*.83f);
  Paint finish{mirror?0x524044u:0xf1edeeu,mirror?Mirror:Onyx,mirror?0.f:.058f};
  vec3 o{0,y,0};
  if(mirror){
   float delta=r.range(-.16f,.16f);
   profile(m,c,o,X,Z,Y,{{0,1,bronze},{.12f,.962f,gold},{.188f,.761f,{0x99827e,Mirror}},
                           {.241f+delta,0,{0xb3a99b,Mirror}}});
  }else{
   // A narrow pearl rim, deep blue reveal and a sloped mirror in each
   // coffer. Recessed pin spots keep their actual depth above the lip.
   float inner=r.range(.734f,.799f);
   Paint reveal{pool?0x8337ebu:0x326ae6u,pool?int(Wash):int(PLAIN),pool?.91f:.256f};
   profile(m,c,o,X,Z,Y,{{.132f,1,finish},{.022f,.919f,finish},{0,inner,finish},
                         {.174f,inner-.032f,{0x978c94,Onyx}},{.223f,inner-.056f,reveal},
                         {.282f,0,{0x38456f,Mirror}}});
   if(quality&&r.yes(.32f)){
    vec3 hub=xyz(c.center,y+.093f);
    m.tube(hub,hub+Y*.177f,.058f,.082f,bronze,8);
    m.circle(hub-Y*.004f,X*.041f,Z*.041f,{0xf6e6c6,PLAIN,2.4f},8);
   }
  }
 });
 for(float z:{11.41f,17.41f,20.724f,23.91f}){
  if(z<12||z>23)m.block({0,3.398f,z},2*width,.089f,.071f,bronze);
  if(z<12||z>23)m.block({0,3.351f,z},2*width,.023f,.039f,{z<12?0xffde9cu:0x4583ffu,PLAIN,z<12?1.12f:1.886f});
  for(float x=-14.9f;x<=15.1f;x+=2.99f){
   if(z<12||z>23)m.rod({x,3.411f,z},{x,4.213f,z},.014f,gold,6);
   else{
    vec3 hub=vec3{x,3.636f,z};
    m.rod(hub,hub+Y*.569f,.008f,bronze,5);
    m.tube(hub,hub+Y*.071f,.054f,.069f,black,7);
    m.circle(hub-Y*.004f,X*.046f,Z*.046f,{0x799aff,PLAIN,2.1f},9);
   }
   bool warm=z<12;
   m.light({x,3.142f,z},warm?vec3(.69f,.391f,.209f):vec3(.098f,.244f,.793f),warm?3.21f:3.64f);
  }
 }
}
inline void pillar(Mesh&m,vec2 anchor,int quality){
 // A continuous cast-glass spindle with a flared foot. The bands twist
 // between successive lobes, exposing a thinner brass core at each waist.
 int sides=quality==0?16:quality==1?24:40;
 auto ring=[&](float h,float radius,float phase,Paint p){
  u32 base=m.v.size();
  for(int i=0;i<sides;i++){
   float a=2.f*PI*i/sides;
   vec3 d(cos(a),0,sin(a));
   float r=radius*(1.f+.061f*sin(3*a+phase)+.013f*sin(9*a-phase));
   m.vertex(xyz(anchor,h)+d*r,d,{float(i)/sides,h},p);
  }
  return base;
 };
 u32 last=0;
 bool start=true;
 auto step=[&](float h,float r,Paint c){
  u32 base=ring(h,r,h*2.7f,c);
  if(!start)for(int i=0;i<sides;i++){
   int j=(i+1)%sides;
   m.idx.insert(m.idx.end(),{last+i,last+j,base+j,last+i,base+j,base+i});
   vec3 a=m.v[base+i].pos,b=m.v[last+i].pos,d=unit(m.v[base+j].pos-m.v[base+(i+sides-1)%sides].pos);
   vec3 n=unit(cross(a-b,d));
   m.v[base+i].normal=packSnorm4x8(vec4(n,0));
   auto&prev=m.v[last+i];
   prev.normal=packSnorm4x8(vec4(unit(vec3(unpackSnorm4x8(prev.normal))+n),0));
  }
  last=base;start=false;
 };
 step(.004f,.617f,bronze);step(.101f,.586f,gold);
 for(int i=0;i<5;i++){
  float y=.103f+.681f*i,scale=i==4?1.173f:i==2?.859f:1.f;
  step(y,.377f*scale,{0xcc9a72,Onyx,.24f});
  step(y+.091f,.493f*scale,{0xffe6d3,Onyx,.61f});
  step(y+.327f,.659f*scale,{0xfffff5,Onyx,.76f});
  step(y+.436f,.673f*scale,{0xffead9,Onyx,.528f});
  step(y+.524f,.602f*scale,{0xf8e2d9,Onyx,.41f});
  step(y+.651f,.366f*scale,{0xe8c5b7,Onyx,.24f});
  step(y+.673f,.352f*scale,gold);
 }
 step(3.592f,1.031f,pearl);step(3.856f,1.184f,bronze);
 step(4.219f,.981f,bronze);
 for(float a:{0.f,PI*.5f,PI,PI*1.5f}){
  vec3 d(cos(a),0,sin(a));m.light(xyz(anchor,1.61f)+d*.815f,{.52f,.327f,.194f},2.75f);
 }
 shade(m,xyz(anchor),X*1.941f,Z*1.941f);
}
} // namespace ozone::design
