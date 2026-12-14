#pragma once
#include "roofscape.hpp"
#include "estates_data.hpp"
#include "facade_bays.hpp"

// Retain two elevations. The roof and the building's survey use the ridge.
// Wall coverings, window stacks, rain pipes and rooms above doors stop at
// the eaves. Do not edit the surveyed footprint used by interiors or access.
namespace roofs {
struct Front {
 Feature wall;
 bool house=false;
 int entrance=-1;
 bool reverse=false;
 u16 shared=0;
 float rise=0,width=0;
 vec3 across{},center{};
 string number;
 Front(const Feature&f,const Profile&profile):wall(f),house(profile.house),number(profile.number){
  wall.b-=profile.rise;
  if(!house)return;
  if(profile.shape==2){
   rise=profile.rise;width=profile.halfWidth;
   across=profile.across;center=profile.center;
  }
  auto mapping=estates::doorway(f);
  int match=mapping.entry;shared=mapping.shared;
  if(match>=0&&size_t(match/2)<f.p.size()){
   entrance=match/2;reverse=bool(match&1);return;
  }
  float best=-1e9f;
  for(size_t i=0;i<f.p.size();++i){
   auto a=f.p[i],b=f.p[(i+1)%f.p.size()];
   float w=dist(a,b);if(w<1.46f)continue;
   float error=abs(db.ground((a+b)*.5f)-f.a);
   float score=(a.y>0?8.f:0.f)+min(w*.39f,3.8f)-error*2.f;
   if(score>best){best=score;entrance=int(i);}
  }
 }
 template<class Architecture>void style(Architecture&t)const{
  if(!house)return;
  t.house=true;
  t.curtain=t.arcade=t.old=false;
  float h=wall.b-wall.a;
  int stories=int(wall.flags);
  if(stories<1||h/stories<2.39f||h/stories>4.22f)stories=max(1,int(round(h/3.09f)));
  t.floors=max(1,stories-1);t.retail=h/stories;
  auto p=key(wall.p[0]);
  RNG estate(hash32(u32(p.first)*151u+u32(p.second)*733u));
  RNG age(wall.id^0x927512);
  constexpr u32 paint[]={0xe2dbcd,0xdfd5c1,0xc3b7a4,0xc7c0b7,0xdedacc,0xbecccd,0xe2d1bd};
  constexpr u32 rim[]={0x85745f,0x535f5b,0x574939,0x677478,0x766764};
  vec3 original=rgb(estate.pick(paint));
  vec3 repaint=rgb(age.pick(paint));
  float wear=age.range(.18f,.67f);
  t.paint=mix(mix(original,repaint,wear)*age.range(.94f,1.13f),t.paint,.47f);
  t.accent=mix(mix(rgb(estate.pick(rim)),rgb(age.pick(rim)),.41f),t.accent,.55f);
  t.mat=age.yes(.64f)?PLASTER:FACADE;
  t.balcony=estate.range(.09f,.29f);
  t.ac=age.range(.22f,.55f);
  t.bayWidth=estate.range(2.4f,3.39f);
  t.opening=estate.range(.622f,.764f);
 }
 // These paired panes preserve the natural proportions of the curtains,
 // blinds and middle mullion in the residential window atlas.
 static constexpr frontage::Pane pairs[]={
  {342,94,596,239},{25,410,292,544},{651,409,893,531},{974,403,1222,532},
  {646,98,898,227},{976,1030,1192,1167},{24,1039,224,1169},{657,1026,901,1155}
 };
 // Follow the surveyed roof pitch around the gable. The thin soffit
 // projects beyond the rendered wall while leaving the ridge unchanged.
 template<class Edge,class Architecture>void trim(Mesh&m,const Edge&e,const Architecture&t,bool detail)const{
  float h=e.podium-e.g;
  auto r=e.r,n=e.n;
  auto mid=at(e.center,e.g);
  Paint band(mix(t.paint,t.accent,.62f),FACADE);
  bool attic=rise>.2f&&abs(e.top-e.podium)<.025f&&h>3.64f;
  bool end=rise>.2f&&abs(dot(r,across))>.91f;
  if(attic&&e.w>2.65f){
   // A low attic does not have the height for another full apartment
   // storey. Place the clerestory above the ground-floor lintels.
   float y=(h+2.55f)*.5f,height=min(.87f,h-3.18f);
   int bays=clamp(int(round(e.w/3.28f)),1,5);
   float step=e.w/bays;
   if(!detail)m.rect(mid+Y*2.636f+n*.04f,r*e.w,Y*.178f,band,{0,0},{e.w*.29f,.08f});
   for(int k=0;k<bays;k++){
    vec3 q=mid+r*((k+.5f)*step-e.w*.5f)+Y*y+n*.069f;
    float w=step*.61f;
    if(!detail){
     m.rect(q,r*(w+.136f),Y*(height+.132f),{t.accent*.57f,PLAIN});
     frontage::inset(m,q+n*.018f,r*w,Y*height,pairs[hash32(e.id+k)%8],vec3(.86f,.91f,.93f),.061f);
    }else{
     Paint frame(mix(t.accent,t.paint,.47f),METAL);
     vec3 sill=q-Y*(height*.5f+.057f);
     m.rect(q+n*.069f,r*.047f,Y*height,frame);
     m.rect(sill+n*.112f,r*(w+.191f),Y*.086f,{t.paint,STONE});
     m.rect(sill+n*.045f+Y*.043f,r*(w+.191f),-n*.142f,{t.paint*.83f,SLAB});
     for(float side:{-.5f,.5f})
      m.rect(q+n*.059f+r*w*side,r*.047f,Y*(height+.091f),frame);
    }
   }
  }
  if(!detail){
   if(end&&rise>.94f&&e.w>3.1f){
    float off=dot(center-e.center,across)/dot(r,across);
    if(abs(off)<e.w*.5f-.84f){
     vec3 vent=at(mid+r*off,e.top+rise*.369f)+n*.06f;
     m.rect(vent,r*.79f,Y*.46f,{t.paint,STONE});
     m.rect(vent+n*.029f,r*.664f,Y*.363f,{0x384043,SHUTTER},{0,0},{.245f,.366f});
    }
   }
   return;
  }
  vec3 a=db.floorPoint(e.b),b=db.floorPoint(e.a);
  m.quad(a+n*.032f-Y*.11f,b+n*.032f-Y*.11f,b+n*.032f+Y*.39f,a+n*.032f+Y*.39f,
         band,{0,0},{e.w*.5f,.28f});
  m.bar(a+n*.066f+Y*.398f,b+n*.066f+Y*.398f,.104f,.069f,{t.paint,STONE});
  if(attic){
   auto base=mid+Y*2.719f+n*.139f;
   m.rect(base+n*.147f,r*e.w,Y*.082f,{t.paint,CONCRETE});
   m.rect(base+Y*.041f,r*e.w,-n*.307f,{t.paint*.89f,CONCRETE});
  }
  if(rise<.11f)return;
  auto edge=[&](vec3 p){
   return at(p,e.top+rise*clamp(1.f-abs(dot(p-center,across))/width,0.f,1.f));
  };
  auto fascia=[&](vec3 p,vec3 q){
   if(dist(p,q)<.1f)return;
   vec3 lip=n*(end?.235f:.324f);
   m.quad(p+lip,q+lip,q,p,{t.paint*.79f,SLAB},{0,0},{dist(p,q)*.62f,.14f});
   m.quad(p+lip-Y*.154f,q+lip-Y*.154f,q+lip,p+lip,{t.accent*.89f,METAL});
   m.bar(p+lip-Y*.154f,q+lip-Y*.154f,.056f,.048f,{0xbfb8ab,METAL});
  };
  float x=dot(a-center,across),z=dot(b-center,across);
  if(x*z<0){
   auto ridge=edge(mix(a,b,x/(x-z)));fascia(edge(a),ridge);fascia(ridge,edge(b));
  }else fascia(edge(a),edge(b));
  if(!end&&e.w>3.f){
   auto base=db.floorPoint(a+r*.154f+n*.131f,.19f);
   auto top=at(base,e.top-.28f);
   Paint drain(mix(t.paint,t.accent,.41f),METAL);
   m.bar(base,top,.098f,.098f,drain);
   m.bar(top,top+n*.165f+Y*.145f,.099f,.1f,drain);
   for(float h:{.19f,.81f})m.box(mix(base,top,h),r,.157f,.048f,.141f,{t.accent,METAL});
  }
 }
 template<class Edge,class Architecture>void lower(Mesh&m,int i,const Edge&e,const Architecture&t,bool detail)const{
  if(!house||e.shop||e.clipped||e.w<1.42f||e.podium-e.g<2.18f||abs(e.g-wall.a)>2.7f)return;
  if(i!=entrance&&i<16&&(shared&(1u<<i)))return;
  trim(m,e,t,detail);
  vec3 r=e.r,n=e.n;
  bool entry=entrance==i;
  RNG rng(e.id^0xcc93e5u);
  float h=e.podium-e.g,w=e.w;
  vec3 mid=at(e.center,e.g)+n*.06f;
  float vacant=w;
  if(entry){
   float width=min(1.48f,w-.25f),rise=min(h-.18f,2.32f);
   float offset=(reverse?1.f:-1.f)*max(0.f,w*.5f-width*.5f-.39f);
   vec3 base=mid+r*offset;
   vacant=max(0.f,w-width-.68f);
   mid+=r*(w-vacant)*(reverse?-.5f:.5f);
   if(!detail){
    m.box(base+Y*(rise*.5f),r,width,rise,.135f,{0x283739,METAL});
    m.rect(base+n*.084f+Y*(rise*.5f),r*(width-.14f),Y*(rise-.15f),
      {mix(vec3(.11f,.06f,.034f),t.accent,.35f),PLAIN});
    m.box(base+Y*(rise+.08f)+n*.29f,r,width+.42f,.156f,.84f,{t.paint,STONE});
   }else{
    auto p=base+n*.116f;
    // Bracketed rain hood, narrow sidelight and a recessed stone step.
    Paint hardware(t.accent*.74f,METAL);
    m.box(base+Y*(rise+.086f)+n*.732f,r,width+.47f,.119f,.079f,hardware);
    for(float side:{-.47f,.47f}){
     vec3 end=base+r*(width*side)+Y*rise+n*.58f;
     m.bar(end,end-n*.49f-Y*.275f,.044f,.058f,hardware);
     m.box(base+r*(width*side)+Y*rise*.5f+n*.12f,r,.11f,rise,.174f,Paint(t.paint,STONE));
    }
    if(width>1.3f){
     auto strip=p+r*(width*.31f)+Y*(rise*.51f);
     frontage::inset(m,strip,r*.258f,Y*(rise-.38f),frontage::dayGlass[5],vec3(.9f,.96f,.99f),.113f);
     for(float side:{-.141f,.141f})m.rect(strip+r*side+n*.029f,r*.027f,Y*(rise-.32f),hardware);
    }
    m.box(p-r*(width*.38f)+Y*1.04f,r,.052f,.46f,.051f,{0xb7af8e,METAL});
    for(int k=0;k<4;k++)m.rect(p-r*width*.086f+Y*(rise*(.16f+.215f*k)),r*width*.498f,Y*.019f,{0x977559,METAL});
    m.box(base+Y*.037f+n*.18f,r,width+.12f,.09f,.59f,{0x918e85,STONE});
    if(!number.empty()){
     p+=Y*(rise-.21f);
     m.box(p,r,.48f,.197f,.041f,{0x1e394b,PLAIN});
     m.text(p+n*.025f,r,Y,.163f,number,{0xf4f3d9,LABEL,.19f},.435f);
    }
    m.box(base+Y*(rise-.021f)+n*.507f,r,.28f,.027f,.087f,{0xffe6cc,PLAIN,1.48f});
   }
  }
  if(vacant<1.4f)return;
  int count=clamp(int(round(vacant/2.98f)),1,9);
  float step=vacant/count;
  for(int j=0;j<count;j++){
   float ww=step*(entry?.715f:.661f),hh=min(1.62f,h-1.11f);
   vec3 c=mid+r*((j-(count-1)*.5f)*step)+Y*(hh*.5f+.76f);
   auto pane=rng.pick(pairs);
   bool lit=rng.yes(.24f);
   int panels=ww>1.96f?3:2;
   float gap=ww/panels;
   if(!detail){
    m.rect(c,r*(ww+.144f),Y*(hh+.16f),{t.accent*.61f,PLAIN});
    auto crop=lit?frontage::Pane{340,1027,588,1161}:pane;
    frontage::inset(m,c+n*.023f,r*ww,Y*hh,crop,vec3(.91f,.961f,.99f),lit?.343f:.078f);
   }else{
    Paint frame(mix(t.accent,t.paint,RNG(wall.id+52).range(.06f,.76f)),METAL);
    for(float side:{-.5f,.5f}){
     m.box(c+n*.098f+r*(side*ww),r,.073f,hh+.14f,.155f,frame);
     m.box(c+n*.098f+Y*(side*hh),r,ww+.1f,.079f,.155f,frame);
    }
    for(int k=1;k<panels;k++)m.rect(c+n*.114f+r*(gap*k-ww*.5f),r*.041f,Y*hh,frame);
    m.rect(c+n*.125f+Y*(hh*.233f),r*ww,Y*.047f,frame);
    if(hash32(e.id+j)%5==2){
     auto top=c+n*.15f+Y*(hh*.5f+.09f);
     auto lip=n*.62f-Y*.21f;
     int folds=2*int(ww/.29f)+1;
     for(int k=0;k<folds;k++){
      auto p=top+r*((ww+.18f)*((k+.5f)/folds-.5f));
      vec3 width=r*((ww+.18f)/folds);
      Paint cloth(k%2?t.paint:t.accent,PLASTER);
      m.rect(p+lip*.5f,width,lip,cloth);
      m.rect(p+lip-Y*.059f,width,Y*.119f,cloth);
     }
     for(float side:{-.48f,.48f})m.bar(top+lip+r*ww*side,top+r*ww*side-Y*.509f,.026f,.027f,frame);
    }
    m.box(c+n*.151f-Y*(hh*.5f+.064f),r,ww+.23f,.11f,.37f,{t.paint,STONE});
    if(e.cls&&step>2.36f&&hash32(e.id+u32(j))%3==1){
     auto p=c-Y*(hh*.5f+.35f)+n*.184f;
     m.box(p,r,ww*.81f,.32f,.38f,{0x7d6754,BRICK});
     for(int k=0;k<8;k++){
      auto stem=p+Y*.13f+r*ww*(k-3.5f)*.09f;
      auto a=forward(float(k)*2.3999f);
      m.bar(stem,stem+Y*(.16f+.04f*(k%3))+a*.18f,.135f,.045f,{k%2?0x455b29u:0x738840u,PLAIN});
     }
    }
   }
  }
 }
};
}
