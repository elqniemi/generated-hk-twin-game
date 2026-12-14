#pragma once
#include "walkway.hpp"
#include "mesh.hpp"

// Public pedestrian subways use their own survey lines. A station
// entrance already has an entrance house, nameplate and threshold.
namespace walkway::subway {
constexpr float thickness=.083f;
const Paint cap(0x9ca9a5,METAL),joint(0x3c5053,METAL),plinth(0x485657,STONE);
const Paint casing(0x819694,CONCRETE),blue(0x135e81,METAL,.12f);
inline bool exposed(vec3 a,vec3 b){
 return min(db.ground(a)-a.y,db.ground(b)-b.y)<subwayRoof-.09f;
}

// Recess the tiles into the existing physical barrier. The outer skin
// and its folded eave stay inside the clearance of the surveyed wall.
inline void shell(Mesh&m,vec3 a,vec3 b,vec3 n){
 if(dot(out(b-a),n)<0)std::swap(a,b);
 auto head=Y*subwayRoof,mid=(a+b)*.5f;
 float l=dist(a,b);
 m.quad(a-Y*.28f,b-Y*.28f,b+head,a+head,casing,{0,0},{l*.48f,1.3f});
 for(auto p:{a,b})m.quad(p-Y*.28f,p-n*.053f-Y*.28f,p-n*.053f+head,p+head,cap);
 m.box3(mid+head-n*.03f+Y*.006f,b-a,Y*.137f,n*.073f,joint);
 m.box3(mid+head-n*.03f+Y*.064f,b-a,Y*.038f,n*.087f,cap);
 auto d=unit(horiz(b-a));
 int bays=max(1,int(ceil(l/1.26f)));
 for(int i=0;i<bays;i++){
  auto x=mix(a,b,float(i)/bays),y=mix(a,b,float(i+1)/bays);
  float lo=db.ground(x),hi=db.ground(y);
  // The street skirting follows the pavement. The expansion joints
  // stop under the sloping coping as the roof disappears underground.
  float u=min(lo+.26f,x.y+subwayRoof-.069f),v=min(hi+.26f,y.y+subwayRoof-.069f);
  if(u>lo-.06f||v>hi-.06f){
   auto edge=n*.008f;
   m.quad(at(x,min(lo-.12f,u-.02f))+edge,at(y,min(hi-.12f,v-.02f))+edge,
          at(y,v)+edge,at(x,u)+edge,plinth,{0,0},{dist(x,y)*.62f,.22f});
   // The terrain aperture has a small margin around the wall. Return
   // the skirting underneath the pavement to cover the exposed seam.
   m.quad(db.floorPoint(x+n*.047f,-.024f),db.floorPoint(y+n*.047f,-.024f),
          db.floorPoint(y-n*.016f,-.024f),db.floorPoint(x-n*.016f,-.024f),plinth);
  }
  float h=x.y+subwayRoof-.064f-u;
  if(i&&h>.021f)m.box(at(x,u+.5f*h)+n*.003f,d,.016f,h,.009f,joint);
 }
}

// A pair of independently surveyed escalators can leave a narrow slit
// between their closed walls. Cover only a gap already occupied by the
// two shoulder clearances, and only from one side of the pair.
inline void spine(Mesh&m,const Strip&s,vec3 p,vec3 inward,const vector<u32>&near){
 for(auto j:near){
  auto&t=network().strips[j];
  if(t.id<=s.id||!t.tube()||t.portal()||!t.flight())continue;
  for(int e:{0,1})if(t.flags&(16<<e)){
   auto q=(e?t.b:t.a)+t.offset(),d=e?-t.axis():t.axis();
   if(dot(inward,d)<.996f||abs(p.y-q.y)>.11f||abs(dot(p-q,inward))>.19f)continue;
   float sign=dot(q-p,out(inward))>0?1.f:-1.f;
   auto a=p+out(inward)*(sign*s.half),b=q-out(d)*(sign*t.half);
   auto x=a+inward*s.run(),y=b+d*t.run();
   x.y=(dot(s.axis(),inward)>0?s.b:s.a).y;
   y.y=(e?t.a:t.b).y;
   if(dist(a,b)>.38f||dist(x,y)>.38f||abs(x.y-y.y)>.16f||
      dot(b-a,out(inward))*sign<.025f||dot(y-x,out(inward))*sign<.025f)continue;
   auto top=Y*(subwayRoof+thickness);
   m.quad(db.floorPoint(a,-.11f),db.floorPoint(b,-.11f),b+top,a+top,casing);
   m.quad(a+top,b+top,y+top,x+top,cap);
   m.quad(db.floorPoint(a,-.11f)-inward*.009f,db.floorPoint(b,-.11f)-inward*.009f,
          b+Y*.16f-inward*.009f,a+Y*.16f-inward*.009f,plinth);
   m.box3((a+b)*.5f+top-Y*.079f-inward*.016f,b-a,Y*.158f,inward*.062f,joint);
   return;
  }
 }
}

inline void entrance(Mesh&m,const Strip&s,int end,int walls,const vector<u32>&near){
 if(!walls||s.run()<1.25f||s.flags&openLanding)return;
 auto p=end?s.b:s.a,n=end?s.axis():-s.axis(),r=rightOf(n);
 if(abs(p.y-db.ground(p))>.69f)return;
 // A higher crossing or station doorway owns its aperture. Never put
 // an entrance fascia back into an opening made by the ceiling clip.
 float left=-s.half,right=s.half;
 for(auto j:near){
  const auto&t=network().strips[j];float a,b;
  if(t.interval(p-r*s.half,p+r*s.half,.03f,.11f,-3.55f,t.portal()?.12f:-.09f,a,b))return;
  // Several adjacent lanes can share a bank. The nominal widths then
  // overlap. Split each shared edge in half before laying out lettering.
  if(!t.tube()||t.portal()||t.id==s.id)continue;
  for(int e:{0,1})if(t.flags&(16<<e)){
   auto q=(e?t.b:t.a)+t.offset(),outward=e?t.axis():-t.axis();
   if(dot(outward,n)<.974f||abs(dot(p-q,n))>.36f||abs(p.y-q.y)>.23f)continue;
   float offset=dot(q-p,r),over=s.half+t.half-abs(offset);
   if(over<-.035f)continue;
   float border=s.half-over*.5f-.029f;
   if(offset>0)right=min(right,border);else left=max(left,-border);
  }
 }
 float w=right-left;
 if(w<.78f)return;
 auto u=r*(s.half+.041f);
 auto outer=p+n*.215f,inner=p-n*.024f;
 m.quad(db.floorPoint(outer-u,-.021f),db.floorPoint(outer+u,-.021f),
        db.floorPoint(inner+u,-.021f),db.floorPoint(inner-u,-.021f),plinth);
 for(int side:{0,1})if(walls&(1<<side)){
  auto edge=out(s.axis())*(side?1.f:-1.f);
  auto c=p+edge*(s.half-.046f)-n*.021f;
  m.box(c+Y*1.10f,r,.101f,2.52f,.129f,cap);
  m.box(c+Y*1.16f+n*.068f,r,.058f,2.17f,.017f,joint);
  m.box(c+Y*.09f,r,.11f,.36f,.15f,plinth);
  m.box(c+Y*1.93f+n*.064f,r,.104f,.19f,.032f,blue);
 }
 // Keep the entire light box above the head clearance. The bilingual
 // panel names the public subway without inventing a station or exit.
 auto c=p+r*((right+left)*.5f)+Y*2.424f+n*.043f;
 m.box(c,r,w,.318f,.201f,joint);
 m.box(c+Y*.14f,r,w+.014f,.039f,.223f,cap);
 m.box(c+n*.105f,r,w-.095f,.245f,.018f,blue);
 m.box(c-Y*.156f,r,w-.16f,.028f,.139f,cap);
 m.box(c-Y*.172f,r,min(1.38f,w-.25f),.014f,.103f,{0xe4f6ed,PLAIN,1.18f});
 auto face=c+n*.119f;
 m.sign(face+r*.104f,r,min(2.16f,w-.47f),.221f,"行人隧道|Pedestrian Subway",0xf4fcff,.86f);
 auto icon=face-r*(w*.5f-.20f)-Y*.046f;
 Paint white(0xe4faff,PLAIN,.75f);
 for(int i=0;i<4;i++){
  auto pill=icon+r*(.036f*i-.055f)+Y*(.03f*i);
  m.rect(pill,r*.041f,Y*.016f,white);
  if(i<3)m.rect(pill+r*.0175f+Y*.015f,r*.013f,Y*.031f,white);
 }
 m.light(c-Y*.33f+n*.05f,vec3(.17f,.205f,.194f),2.27f);
 if(s.escalator()&&s.flight()&&p.y>=(end?s.a:s.b).y){
  auto lip=p-n*.047f+Y*.009f;
  m.rect(lip,r*(w-.22f),-n*.093f,{0x626e70,PLATE},{0,0},{w*4.f,.13f});
  m.rect(lip-n*.038f+Y*.004f,r*(w-.23f),-n*.017f,{0xf1ba34,PLAIN,.15f});
 }
 if(s.flight()&&walls==3)spine(m,s,p,-n,near);
}
}
