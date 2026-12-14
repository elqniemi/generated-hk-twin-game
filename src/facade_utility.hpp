#pragma once
#include "facade_projection.hpp"
#include "facade_clearance.hpp"
#include "facade_lane.hpp"

namespace frontage {
// The datum of the curtain is its outer rib. The folded steel sits
// behind that plane and the catches stand less than 10 cm proud of it.
struct Roller : ultra_street::Bench {
 using Bench::Bench;
 void build(float w,float h,u32 id,u32 color,bool detail,bool loading)const{
  RNG rng(id+5909);
  vec3 metal=rgb(color);
  Paint track(metal*.59f,METAL),edge(mix(metal,vec3(.79f),.31f),METAL);
  Paint gap(0x242829),rust(rng.yes(.62f)?0x675346:0x5d5851,METAL);
  RNG sign(id+15043);
  bool posted=loading&&w>2.33f&&sign.yes(.52f);
  if(!detail) m.rect(at(0,h*.5f,0),r*w,Y*h,{color,SHUTTER},{0,0},{w*.34f,h*.427f});
  else{
   // Slats and seams share their endpoints. Each lip has its own normal,
   // so highlights follow the lights along the street as the viewer moves.
   int rows=clamp(int(round((h-.124f)/rng.range(.076f,.097f))),19,44);
   float pitch=(h-.124f)/rows;
   vec3 tangent=r*(w*.5f);
   float shift=rng.f();
   for(int i=0;i<rows;i++){
    float y=.124f+i*pitch;
    vec3 a=at(0,y,-.012f),b=at(0,y+pitch*.153f,0),c=at(0,y+pitch*.88f,-.004f);
    vec3 d=at(0,i+1==rows?h:.124f+(i+1)*pitch,-.012f);
    float value=rng.range(.962f,1.016f)*mix(.59f,1.f,smoothstep(.04f,.59f,y));
    vec3 enamel=metal*value;
    m.quad(a-tangent,a+tangent,b+tangent,b-tangent,{enamel*.53f,METAL});
    m.quad(b-tangent,b+tangent,c+tangent,c-tangent,{enamel,PLASTER},
           {shift,-(y+pitch)*.411f},{shift+w*.421f,-y*.411f});
    m.quad(c-tangent,c+tangent,d+tangent,d-tangent,{enamel*1.07f,METAL});
   }
   for(float side:{-1.f,1.f}){
    float x=side*(w*.5f-.031f);
    box(x,h*.5f,.007f,.074f,h,.081f,track);
    face(x-side*.026f,h*.5f,.049f,.016f,h,edge);
    for(float y=.299f;y<h-.04f;y+=.69f)m.circle(at(x,y,.051f),r*.013f,Y*.013f,gap,6);
    float handle=side*w*.313f;
    box(handle,.213f,.012f,.211f,.051f,.042f,track);
    for(float s:{-.091f,.091f})box(handle+s,.207f,.048f,.018f,.024f,.042f,edge);
    m.rod(at(handle-.102f,.209f,.066f),at(handle+.102f,.209f,.066f),.011f,edge,7);
   }
   lane::Curtain(m,p,r).finish(w,h,rows,pitch,id,loading,posted);
   // The centre hasp folds down over the bottom rail. Leave the key
   // slot, the curved shackle and the shadow under the latch visible.
   box(0,.171f,.018f,.081f,.214f,.054f,rust);
   box(0,.158f,.051f,.059f,.024f,.052f,edge);
   for(float x:{-.022f,.022f})m.rod(at(x,.112f,.07f),at(x,.175f,.07f),.007f,edge,6);
   m.rod(at(-.022f,.175f,.07f),at(.022f,.175f,.07f),.007f,edge,6);
   box(0,.111f,.072f,.071f,.054f,.034f,{rng.yes(.6f)?0xb6914du:0x8c9491u,METAL});
   face(0,.11f,.091f,.008f,.019f,gap);
  }
  box(0,.067f,.002f,w,.122f,.064f,track);
  face(0,.026f,.036f,w,.023f,gap);
  // Only service entrances get a vehicle warning. Never cover the
  // frontage of a mapped retail business with another business name.
  if(posted){
   float x=sign.range(-.123f,.123f)*w,y=min(h-.42f,1.478f);
   box(x,y,.014f,.701f,.288f,.026f,{0xcac7b7,METAL});
   face(x,y,.029f,.677f,.265f,0x862b1e);
   face(x,y,.031f,.653f,.243f,0xeae3d2);
   bool goods=sign.yes(.41f);
   label(x,y+.046f,.033f,.562f,.112f,goods?"貨物出入":"嚴禁泊車",0x9b2518,0);
   label(x,y-.064f,.033f,.547f,.071f,goods?"GOODS ACCESS":"NO PARKING",0x632923,0);
  }
 }
};

// Shallow fittings on rear walls. The walking envelope remains unchanged.
// Only a hood above head height may project beyond the wall collision skin.
struct Service : ultra_street::Bench {
 using Bench::Bench;
 const Paint frame{0x535953,METAL},joint{0x232925},edge{0x9da098,METAL};
 void vent(float x,float y,float z,float w,float h,vec3 finish,bool detail)const{
  box(x,y,z,w,h,.043f,frame);
  if(!detail){
   m.rect(at(x,y,z+.024f),r*(w-.051f),Y*(h-.056f),{finish,SHUTTER},{0,0},{w*.37f,h*.6f});
   return;
  }
  face(x,y,z+.024f,w-.052f,h-.047f,joint);
  int count=clamp(int(round((h-.064f)/.067f)),4,22);
  float step=(h-.057f)/count;
  for(int j=0;j<count;j++){
   auto c=at(x,y+(j+.5f-.5f*count)*step,z+.041f);
   m.rect(c,r*(w-.061f),Y*(step*.789f)-n*.031f,{finish,METAL});
   m.rect(c-Y*(step*.398f)+n*.016f,r*(w-.059f),Y*.008f,{finish*.69f,METAL});
  }
  if(w>1.3f)box(x,y,z+.048f,.038f,h-.021f,.045f,frame);
 }
 void riser(float x,float h,bool detail,u32 id)const{
  float s=x<0?-1.f:1.f;
  Paint pipe(id%3?0x79796e:0x6a726a,METAL);
  auto a=at(x,-.203f,.067f),b=at(x,h,.067f);
  if(!detail){box(x,h*.5f,.067f,.096f,h,.094f,pipe);return;}
  m.rod(a,b,.051f,pipe,8);
  m.rod(a-r*(.113f*s)-n*.021f,b-r*(.113f*s)-n*.021f,.022f,frame,6);
  for(float y=.429f;y<h-.172f;y+=1.358f){
   box(x-.053f*s,y,.059f,.227f,.039f,.122f,frame);
   m.rod(at(x,y-.03f,.067f),at(x,y+.044f,.067f),.061f,edge,8);
  }
  m.rod(at(x,-.196f,.067f),at(x,.232f,.067f),.065f,frame,8);
 }
 void cabinet(float x,float h,bool detail,u32 id)const{
  // Flush distribution box with a recessed pair of glass meter windows,
  // louvers, conduit clips and isolator, all under the same casing.
  vec3 paint=rgb(id%3?0xb7b5a7:0x8b9b93);
  float y=1.478f;
  box(x,y,.053f,.765f,.972f,.123f,frame);
  face(x,y,.116f,.727f,.927f,{paint,PLASTER});
  face(x,y+.197f,.119f,.586f,.243f,0x1d2b2e);
  for(float s:{-1.f,1.f}){
   float px=x+s*.194f;
   m.rod(at(px,y+.476f,.056f),at(px,h,.056f),.024f,frame,6);
   if(!detail)continue;
   box(px,y+.704f,.049f,.081f,.029f,.086f,edge);
   auto q=at(x+s*.141f,y+.201f,.123f);
   m.circle(q,r*.091f,Y*.091f,{0xc5c3b4,PLATE},12);
   face(x+s*.141f,y+.219f,.125f,.112f,.036f,0x403f3b);
   label(x+s*.141f,y+.219f,.127f,.104f,.021f,to_string(15510+(id+(s<0?137:0))%49963),0xdfd7bd,0);
   face(x+s*.141f,y+.17f,.127f,.081f,.012f,0x8f4e3d);
   for(float dy:{-.35f,.348f})box(x+s*.338f,y+dy,.123f,.024f,.058f,.024f,edge);
  }
  if(!detail)return;
  for(int k=0;k<6;k++)face(x,y-.021f-.028f*k,.12f,.437f,.011f,0x595951);
  face(x,y-.292f,.122f,.344f,.114f,0xf1b43d);
  label(x,y-.292f,.125f,.32f,.057f,"小心電力",0x342c21,0);
  box(x+.285f,y-.069f,.13f,.043f,.148f,.041f,frame);
  for(float s:{-1.f,1.f}){
   auto top=at(x+.11f*s,y-.464f,.059f);
   auto foot=top-Y*.281f;
   m.rod(top,foot,.021f,frame,6);m.rod(foot,foot-Y*.057f-n*.067f,.021f,frame,6);
  }
 }
 void door(float x,float w,float h,u32 id,bool detail,bool hood)const{
  RNG rng(id+4791);
  constexpr u32 paints[]={0x45675f,0x596e76,0x886553,0x525b60,0x877b68,0x395e5d,0x8e968f};
  vec3 enamel=rgb(rng.pick(paints));
  int count=w>1.57f?2:1;
  float width=min(w,count==2?1.86f:1.123f),leaf=(width-.134f)/count;
  float height=min(h-.274f,2.24f);
  box(x,height*.5f-.081f,.027f,width,height+.162f,.069f,frame);
  face(x,height*.5f,.064f,width-.11f,height-.078f,joint);
  bool high=rng.yes(.432f);
  for(int i=0;i<count;i++){
   float center=x+(i+.5f-.5f*count)*leaf;
   float s=i>0?-1.f:1.f;
   float latch=center+s*(leaf*.5f-.098f);
   m.rect(at(center,height*.5f,.068f),r*(leaf-.011f),Y*(height-.131f),{enamel*1.14f,PLASTER},{.07f,.06f},{.79f,1.18f});
   vent(center,high?height-.428f:.526f,.083f,leaf-.199f,.442f,enamel*.87f,detail);
   face(center,.141f,.071f,leaf-.026f,.146f,{enamel*.742f,METAL});
   if(!detail)continue;
   for(float y:{.413f,1.079f,1.807f})box(center-s*leaf*.5f,y,.079f,.034f,.096f,.032f,edge);
   if(!i){
    box(latch,1.081f,.083f,.071f,.242f,.03f,frame);
    box(latch,1.118f,.116f,.038f,.032f,.051f,edge);
    box(latch-.056f,1.117f,.144f,.137f,.022f,.025f,edge);
    m.circle(at(latch,1.019f,.103f),r*.019f,Y*.019f,edge,8);
    face(latch,1.019f,.106f,.006f,.014f,joint);
   }
   if(!i){
    float y=high?1.403f:1.503f;
    face(center,y,.074f,.437f,.211f,0xe2ddd1);
    face(center,y+.042f,.077f,.411f,.101f,0x973b2e);
    label(center,y+.042f,.08f,.357f,.072f,count==2?"配電房":"私人地方",0xf4f1de,0);
    label(center,y-.059f,.078f,.379f,.046f,count==2?"SWITCH ROOM":"PRIVATE",0x3f4440,0);
   }
  }
  box(x,.002f,.065f,width+.047f,.102f,.149f,{0x797d74,CONCRETE});
  if(hood){
   float y=height+.12f;
   m.box3(at(x,y,.216f),r*(width+.196f),Y*.041f+n*.004f,n*.452f-Y*.044f,edge);
   box(x,y-.041f,.437f,width+.224f,.069f,.036f,frame);
   for(float s:{-.43f,.43f}){
    auto a=at(x+width*s,y+.162f,.014f);
    m.rod(a,a+n*.389f-Y*.177f,.012f,frame,6);
   }
  }
 }
};
// Do not invent a tenant on an unclassified edge. A short loading bay
// or a cabinet can occupy the blank part, provided there is a real alley
// outside. Party walls, platforms and surveyed access strips stay bare.
inline void serviceWall(Mesh&m,vec3 center,vec3 r,float w,float top,vec3 paint,
                        u32 owner,u32 edge,bool aged,bool detail){
 if(w<1.9f||(!detail&&w<3.19f)||transit().hit(center,r,w,0,9.f,4.2f,true))return;
 int spans=clamp(int(round(w/8.17f)),1,4);
 float pitch=w/spans,width=min(7.316f,pitch-.473f);
 vec3 n=out(r);
 // Seat the bottom channels on the low side of the actual wall. Where
 // the grade would bury the slots or controls, keep the masonry bare.
 auto seat=[&](vec3& origin,float span){
  vec3 half=r*(min(span,2.784f)*.47f);
  float a=db.ground(origin+n*.077f-half),b=db.ground(origin+n*.077f+half);
  float low=min(origin.y-.157f,min(a,b)),high=max(origin.y-.157f,max(a,b));
  if(high-low>.41f)return false;
  origin.y=min(origin.y,low+.204f);
  return true;
 };
 for(int j=0;j<spans;j++){
  u32 id=hash32(edge+2053u*j);
  RNG rng(id+3323);
  bool skipped=spans>1&&rng.yes(aged?.194f:.36f);
  if(skipped&&!detail)continue;
  vec3 p=db.floorPoint(center+r*((j+.5f)*pitch-w*.5f),.157f);
  bool compact=w<3.19f||skipped;
  if(compact&&!seat(p,width))continue;
  float h=top-p.y;
  if(h<2.63f||h>5.46f)continue;
  if(transit().hit(p,r,width,-.04f,.59f,h))continue;
  // Test a shared wall as well as a wall facing the proposed fittings.
  // Some survey solids have coincident outlines at different heights.
  auto&field=scenery::local(p);
  if(field.built(p+n*.046f,.079f,h,owner))continue;
  // Check small returns separately. When traffic or an angled corner
  // clips the full run, try the exposed part once on either side. Use
  // the same solid and transit tests without changing a shop's layout.
  float pad=compact?.36f:.214f;
  float space=Projection(p-Y*pad,r,width,h+pad,compact?.56f:1.96f).fit(owner);
  if(space<.212f){
   if(!detail||width<3.64f)continue;
   float span=min(width*.436f,2.748f);
   float side=id&1u?-1.f:1.f;
   for(float sign:{-side,side}){
    auto q=db.floorPoint(p+r*(sign*width*.248f),.157f);
    if(!seat(q,span)||top-q.y<2.63f||top-q.y>5.46f)continue;
    if(transit().hit(q,r,span,-.04f,.59f,top-q.y))continue;
    if(field.built(q+n*.046f,.079f,top-q.y,owner))continue;
    if(Projection(q-Y*.36f,r,span,top-q.y+.36f,.56f).fit(owner)<.212f)continue;
    lane::Fittings(m,q,r).compact(span,top-q.y,id,aged);
    break;
   }
   continue;
  }
  if(compact){
   lane::Fittings(m,p,r).compact(width,h,id,aged);
   continue;
  }
  auto slope=[&](float x){return abs(db.ground(p+r*x)-p.y+.157f);};
  bool level=max(slope(-width*.461f),slope(width*.461f))<.171f;
  bool garage=level&&space>1.27f&&h>2.96f&&width>4.42f&&rng.yes(.318f);
  bool door=level&&space>.663f&&rng.yes(aged?.73f:.582f);
  bool cabinet=garage||width>3.64f||(!door&&rng.yes(.53f));
  float s=rng.yes(.5f)?-1.f:1.f;
  Service bay(m,p,r);
  // A damp plinth, clipped downpipe and an expansion joint below the
  // soffit give even an otherwise empty elevation a sense of scale.
  float plinth=rng.range(.287f,.536f);
  m.rect(bay.at(0,plinth*.5f-.215f,.009f),r*width,Y*(plinth+.43f),
         {mix(paint,vec3(.245f),.63f),CONCRETE},{0,0},{width*.451f,.422f});
  bay.box(0,plinth,.02f,width,.026f,.036f,bay.frame);
  bay.box(0,h-.232f,.039f,width,.071f,.086f,bay.frame);
  if(aged||rng.yes(.62f))bay.riser(s*(width*.5f-.113f),h-.132f,detail,id);
  // Work in mirrored wall coordinates so the unoccupied strip always
  // lies between the right jamb (or louvre) and the meter or downpipe.
  float left=.159f-width*.5f,right=width*.5f-(cabinet?1.267f:.338f);
  if(garage){
   float span=min(width-1.621f,3.717f),rise=min(h-.493f,2.77f);
   left=.5f*span-.491f;
   auto foot=db.floorPoint(bay.at(-s*.591f,0,.048f),.094f);
   Roller(m,foot,r).build(span,rise,id,aged?0x86867e:0x728785,detail,true);
   m.box(foot+Y*(rise+.072f),r,span+.11f,.191f,.18f,{0x4f5656,METAL});
   m.box(foot-Y*.128f,r,span,.253f,.186f,{0x666762,CONCRETE});
  }else if(door){
   float x=-s*(width>3.64f?width*.5f-1.221f:.221f);
   float span=width>3.64f&&rng.yes(.553f)?1.846f:1.101f;
   left=s*x+.5f*span+.149f;
   bool hood=space>.895f&&h>2.93f&&rng.yes(.512f);
   vec3 base=db.floorPoint(p+r*x,.153f);
   Service(m,base,r).door(0,span,top-base.y,id,detail,hood);
  }else if(width>3.64f||!cabinet){
   float span=cabinet?min(2.465f,width-1.924f):width-.761f;
   left=cabinet?.389f+span-width*.5f:span*.5f-.039f;
   bay.vent(cabinet?-s*(width*.5f-.331f-span*.5f):-s*.092f,
            min(h-.991f,1.877f),.054f,span,1.328f,vec3(.417f,.448f,.441f),detail);
  }
  if(cabinet)bay.cabinet(s*(width*.5f-.817f),h-.192f,detail,id);
  float clear=right-left;
  if(detail&&clear>.386f){
   lane::Fittings wall(m,p,r);
   float x=s*(left+right)*.5f;
   RNG marks(id+11519);
   if(clear>1.18f&&marks.yes(.346f))wall.board(x,1.493f,min(1.191f,clear-.098f),id);
   else if(marks.yes(aged?.748f:.389f))wall.bills(x,marks.range(1.321f,1.639f),min(clear,.578f),id);
  }
 }
}
} // namespace frontage
