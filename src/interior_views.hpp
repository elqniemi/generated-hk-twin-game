#pragma once
#include "highways.hpp"
#include "lamp_fixture.hpp"
#include "interior_plan.hpp"

namespace indoor {
// Exterior seen from a room. Sample the packaged city around the building,
// independent of which side the player approached or the street tile cache.
// The floor cache never retains pointers into the asynchronously replaced tiles.
struct Outlook {
 const Feature&site;
 vec3 c,lo,hi;
 float radius;
 bool lite;
 explicit Outlook(const Feature&building,bool low=false):site(building),lite(low){
  lo=hi=site.p.front();
  for(vec3 q:site.p){lo=min(q,lo);hi=max(q,hi);}
  c=horiz((lo+hi)*.5f);radius=dist(lo,hi)*.5f;
 }
 float distanceToSite(vec3 q)const{return dist(q,clamp(q,lo,hi));}
 float grade(vec3 q,float height)const{
  float a=smoothstep(8.f,21.f,distanceToSite(q));
  return mix(min(height,site.a-.37f),height,a);
 }
 vec3 streetPoint(vec3 q,float lift=.024f)const{return at(q,grade(q,db.ground(q))+lift);}
 void landscape(Mesh&m)const{
  // 5 m DTM in the street, then progressively longer spans on the 20 m
  // contour lattice. Sharing every grid vertex avoids gaps at LOD changes.
  vec3 center=round((c+vec3(35000,0,28000))/20.f)*20.f-vec3(35000,0,28000);
  vector<int> positive;
  int n=0;
  for(auto [step,count]:{Key{5,16},Key{10,8},Key{20,7},Key{60,8},Key{160,7},Key{320,10}})
   for(int i=0;i<count;i++){
    n+=step;
    if(!lite||i%2||i+1==count)positive.push_back(n);
   }
  vector<int> marks;
  for(auto it=positive.rbegin();it!=positive.rend();it++)marks.push_back(-*it);
  marks.push_back(0);marks.insert(marks.end(),positive.begin(),positive.end());
  auto height=[&](vec3 q){
   if(dist(q,center)<235.f)return db.ground(q);
   int x=int(round((35000+q.x)/20)),z=int(round((28000+q.z)/20));
   if(x<0||x>=3188||z<0||z>=2401||db.horizon.empty())return 0.f;
   return .1f*db.horizon[z*3188+x];
  };
  u32 row=marks.size();
  vector<vec3> points;points.reserve(row*row);
  for(int x:marks)for(int z:marks){
   vec3 q=center+vec3(x,0,z);float y=height(q);
   // The footprint may straddle a slope. Keep the terrain below the
   // lowest interior slab, blending back to the DTM beyond it.
   points.push_back(at(q,grade(q,y)-.069f));
  }
  for(u32 i=0;i<row;i++)for(u32 j=0;j<row;j++){
   u32 k=i*row+j;vec3 q=points[k];
   vec3 x=points[k+(i+1<row?row:0)]-points[k-(i?row:0)];
   vec3 z=points[k+(j+1<row)]-points[k-(j>0)];
   bool near=dist(q,c)<205.f;
   m.vertex(q,unit(cross(z,x),Y),flat(q)*(near?.219f:.004f),near?Paint(0x9e9c95,GROUND):Paint(0xffffff,46));
   if(i&&j){u32 t=m.v.size()-1;m.idx.insert(m.idx.end(),{t-row-1,t-row,t-1,t-1,t-row,t});}
  }
  m.rect(at(c,min(.69f,site.a-.32f)),X*11200.f,Z*11200.f,{0x527588,SEA});
 }
 bool intersects(const Feature&f)const{
  if(f.b<site.a-.3f)return false;
  vec3 a=f.p[0],b=a;
  for(vec3 q:f.p){a=min(a,q);b=max(b,q);}
  if(a.x>=hi.x||a.z>=hi.z||b.x<=lo.x||b.z<=lo.z)return false;
  for(vec3 q:f.p)if(insidePoly(site.p,q))return true;
  for(vec3 q:site.p)if(insidePoly(f.p,q))return true;
  // A long thin podium can cross the footprint without a vertex inside.
  auto side=[](vec3 a,vec3 b,vec3 q){return cross(b-a,q-a).y;};
  for(size_t i=0;i<f.p.size();i++)for(size_t j=0;j<site.p.size();j++){
   vec3 s=f.p[i],t=f.p[(i+1)%f.p.size()],u=site.p[j],v=site.p[(j+1)%site.p.size()];
   if(side(s,t,u)*side(s,t,v)<0&&side(u,v,s)*side(u,v,t)<0)return true;
  }
  return false;
 }
 void rooftop(Mesh&m,const Feature&f,const Architecture&type)const{
  if(f.b<site.a-.3f||f.b-f.a<8||area(f.p)<49)return;
  vec3 center=at(mean(f.p),f.b);
  if(!insidePoly(f.p,center))return;
  float space=8,w=0;vec3 r=X;
  for(size_t j=0;j<f.p.size();j++){
   vec3 a=f.p[j],b=f.p[(j+1)%f.p.size()];
   space=min(space,dist(foot(center,a,b),center));
   if(w<dist(a,b)){w=dist(a,b);r=unit(horiz(b-a));}
  }
  if(space<2.1f)return;
  float span=min(5.f,space*1.03f);
  Paint concrete(mix(type.paint,vec3(.44f),.61f),CONCRETE);
  m.box(center+Y*1.14f,r,span,2.28f,span*.827f,concrete);
  m.box(center+Y*2.35f,r,span+.27f,.14f,span*.827f+.27f,0x69716e);
  if(pick(f.id,64)%3){
   float radius=span*.259f;
   m.tube(center+Y*2.42f,center+Y*4.116f,radius,radius,chrome,10);
   for(float h:{2.55f,3.98f})m.tube(center+Y*h,center+Y*(h+.103f),radius+.045f,radius+.045f,dark,10,false);
  }else{
   m.box(center+Y*2.93f,r,span*.674f,1.034f,span*.681f,chrome);
   m.bar(center,center+Y*6.57f,.096f,.096f,dark);
  }
 }
 // The opposite side of a courtyard should continue above and below
 // this floor. Only the occupied storey needs transparent openings.
 void envelope(Mesh&m,const Plan&p)const{
  Architecture type(site);
  for(size_t i=0;i<p.shell.size();i++){
   vec3 a=p.shell[i],b=p.shell[(i+1)%p.shell.size()];
   float w=dist(a,b);if(w<.067f)continue;
   vec3 r=unit(a-b),center=(a+b)*.5f;
   auto face=[&](float lo,float hi){
    float h=hi-lo;if(h<.024f)return;
    vec2 grid(max(1.f,round(w/type.bayWidth)),max(1.f,round(h/(type.curtain?3.77f:3.13f))));
    bool tower=type.curtain||type.arcade;
    vec2 start=tower?vec2(0):frontage::flatOrigin(type);
    Paint mat=tower?Paint(type.paint,TOWER):frontage::shellWindows(type);
    m.rect(at(center,(lo+hi)*.5f),r*w,Y*h,mat,start,start+grid*(tower?1.f:.25f));
   };
   face(min(site.a,db.ground(center))-.552f,p.y);
   face(p.y+p.h,site.b);
   m.box(center+Y*.037f,r,w,.164f,.213f,{type.accent,METAL});
  }
 }
 void streets(Groups&cells,Key k)const{
  // Simplified versions of the same Highways Department land patches
  // used by the street renderer. No close kerb geometry is needed upstairs.
  streets::Map survey;
  if(!std::getenv("HARBOUR_NO_SURVEY"))survey.load(k);
  auto&m=cells.get(center(k),152.f);
  for(const auto&f:survey.paths){
   if(f.p.empty()||distanceToSite(f.p[0])>(lite?73.f:139.f))continue;
   if(f.layer==streets::Land||f.layer==streets::Crossing){
    bool stripe=f.layer==streets::Crossing;
    auto points=f.p;
    float offset=stripe?.094f:streets::top(f.type);
    for(auto&q:points)q=streetPoint(q,offset);
    m.polygon(points,f.ends,stripe?streets::yellow:streets::material(f.type),0,.237f);
   }else if(f.layer==streets::PaintLine||f.layer==streets::YellowBox){
    bool yellow=f.layer==streets::YellowBox||f.type==40||f.type==41||f.type==43;
    for(size_t i=1;i<f.p.size();i++){
     vec3 a=streetPoint(f.p[i-1],.097f),b=streetPoint(f.p[i],.097f);
     if(dist(a,b)<.06f)continue;
     vec3 side=out(unit(horiz(b-a)))*.082f;
     m.quad(a-side,b-side,b+side,a+side,yellow?streets::yellow:streets::white);
    }
   }
  }
  for(const auto&f:survey.marks){
   if(distanceToSite(f.p)>(lite?71.f:105.f)||insidePoly(site.p,f.p))continue;
   if(f.layer==streets::Tree){
    nature::Tree t(streetPoint(f.p),f.id,clamp(f.type*.25f,1.72f,28.f));
    t.width=clamp(f.spread*1.05f,.97f,t.h*1.47f);t.radius=clamp(f.radius,.041f,.66f);
    if(t.fit(true))t.crown(m,2);
   }
  }
  if(survey.counts[streets::Lamp]){
   auto&book=streets::lamps();auto row=book.row(k);
   for(u32 i=row.start;i<row.end;i++){
    auto p=book.anchor(i,k);
    if(!book.live(i)||distanceToSite(p)>(lite?71.f:105.f)||insidePoly(site.p,p))continue;
    float mast=highways::lampHeight(p);
    if(mast)streets::Luminaire{streetPoint(p,book.rise(i)),book.face(i),mast,book.model(i)}.proxy(m);
   }
  }
  for(const auto&f:highways::load(k)){
   if(f.p.empty()||distanceToSite(f.p[0])>169.f)continue;
   auto mid=horiz((f.p[0]+f.p.back())*.5f);
   if(f.k==4&&f.sub==10&&!insidePoly(site.p,mid)){
    nature::Tree tree(streetPoint(mid),f.id,5.4f);
    if(tree.fit(true))tree.crown(m,2);
    continue;
   }
   if(f.k==5){
    auto points=f.p;
    for(auto&q:points)q=streetPoint(q,.012f);
    Paint land=f.sub==2?Paint(0x448895,SEA):f.sub==3?Paint(0xe4c597,SLAB):Paint(0x82a458,GRASS);
    m.polygon(points,{},land,0,.197f);
    if(f.sub==1)for(size_t i=0;i<points.size();i++){
     vec3 a=points[i],b=points[(i+1)%points.size()];
     int count=min(12,int(dist(a,b)/7.f));
     if(!count&&pick(f.id,i)%6==0)count=1;
     for(int j=0;j<count;j++){
      vec3 q=mix(a,b,(j+.36f)/count);
      if(insidePoly(site.p,q))continue;
      u32 id=f.id+u32(i)*317+j;
      nature::Tree tree(streetPoint(q),id,4.7f+fraction(id,14)*3.2f);
      if(tree.fit())tree.crown(m,2);
     }
    }
    continue;
   }
   if(f.k!=2||(f.flags&64))continue;
   if(f.flags&32){
    if(distanceToSite(mid)>f.a*.5f+2.f)Surface::road(m,f,0);
    continue;
   }
   for(size_t i=1;i<f.p.size();i++){
    vec3 a=f.p[i-1],b=f.p[i];
    if(dist(a,b)<.1f||survey.atPoint((a+b)*.5f))continue;
    bool road=f.sub<=6;
    float width=road?f.a:clamp(f.a,1.f,3.8f);
    vec3 side=out(unit(horiz(b-a)))*width*.5f;
    float lift=road?.061f:.035f;
    m.quad(streetPoint(a-side,lift),streetPoint(b-side,lift),streetPoint(b+side,lift),streetPoint(a+side,lift),
           road?Paint(0x939ba6,ASPHALT):Paint(0xb7b2aa,PAVING),{0,0},{dist(a,b)*.219f,width*.219f});
   }
  }
 }
 void cityscape(Groups&cells)const{
  const auto tile=key(c);
  float detail=lite?258.f:462.f;
  int reach=clamp(int(ceil((detail+radius)/T)),2,5);
  for(int i=-reach;i<=reach;i++)for(int j=-reach;j<=reach;j++){
   Key k{tile.first+i,tile.second+j};
   if(distanceToSite(center(k))>detail+51.f)continue;
   if(distanceToSite(center(k))<(lite?181.f:243.f))streets(cells,k);
   for(const auto&f:highways::streetBlocks(k)){
    if(f.id==site.id||f.p.size()<3||intersects(f))continue;
    float d=distanceToSite(f.p[0]);
    if(d>detail||(d>(lite?89.f:191.f)&&f.b-f.a<11.f))continue;
    auto&m=cells.get(at(f.p[0],3.f),lite?53.f:112.f);
    if(lite&&d>104.f){Skyline::block(m,f,2);continue;}
    if(f.sub>=10){
     // The city landmark pass is separate. Use the surveyed mass here,
     // with the same curtain-wall treatment as an adjacent office tower.
     auto part=f;part.sub=1;
     ::shell(m,part,Architecture(part),true,true);
    }else{
     Architecture type(f);
     ::shell(m,f,type,true,true);
     if(d<(lite?62.f:120.f))rooftop(m,f,type);
    }
   }
  }
  // Fill the view across the harbour with the existing low-detail skyline.
  // Leave the inner neighbourhood to the real, full footprint shells above.
  skyline.init();
  auto base=key(c/3.f);
  for(int i=-6;i<=6;i++)for(int j=-6;j<=6;j++){
   Key k{base.first+i,base.second+j};
   float d=dist(center(k)*3.f,c);if(d>(lite?1730.f:2840.f))continue;
   for(const auto&f:skyline.sky.load(k)){
    if(f.p.empty()||f.id==site.id||distanceToSite(f.p[0])<=detail)continue;
    bool near=d<(lite?776.f:1390.f);
    if(f.b-f.a<(near?37.f:83.f))continue;
    Skyline::block(cells.get(at(f.p[0],-60),lite?521.f:820.f),f,near?1:0);
   }
  }
 }
};
} // namespace indoor
