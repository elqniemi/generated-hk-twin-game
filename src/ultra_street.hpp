#pragma once
#include "facade.hpp"
#include "ultra_street_food.hpp"
#include "ultra_street_fittings.hpp"

namespace ultra_street {
// Use the original display width and poster stream. The illuminated stock
// goes on the display side. Floor units stand beyond the other door jamb,
// inside the recessed shop, with the entire central aisle left open.
inline void dress(const retail::Shopfront& bay){
 using namespace retail;
 if(bay.closed||bay.restricted||bay.gallery||bay.entrance)return;
 Mesh& m=bay.m;
 float half=bay.w*.5f;
 RNG layout(bay.id+86),rng(bay.id^0xd02c17b9u);
 float width=clamp(bay.w*layout.range(.346f,.462f),.8f,min(half-.279f,2.58f));
 float x=-bay.side*(half-width*.5f-.217f);
 bool poster=(bay.type==Pharmacy||bay.type==Grocery||bay.type==Electronics||bay.type==Roast||bay.type==Watches)&&layout.yes(.62f);
 float spare=half-(poster?.72f:.31f);
 auto room=[&](float w){return spare-w>=1.31f;};
 auto base=[&](float w,float depth){
  float axis=bay.side*(spare-w*.5f);
  // Stay on the stone threshold as the pavement grade changes.
  m.pane(bay.pos(axis,.058f,-.322f),bay.r*w,bay.n*.841f,{0x211c16,SHADOW});
  return bay.pos(axis,0,depth);
 };
 auto fitting=[&](float w,float depth){return Fittings(m,base(w,depth),bay.r);};
 auto counter=[&](float w,float depth){return Food(m,base(w,depth),bay.r);};
 Food stock(m,bay.pos(x,0,0),bay.r);
 switch(bay.type){
 case Fruit:
  stock.fruit(width,rng);
  if(room(.6f)){
   if(rng.yes(.25f))fitting(.6f,-.265f).trolley(rng);
   else counter(.6f,-.246f).scale(rng);
  }
  stock.bananas(width,bay.opening,rng);
  break;
 case Roast:
  stock.roast(width,min(2.05f,bay.opening-.27f),rng);
  break;
 case Bakery:
  stock.p=bay.pos(x,0,RNG(bay.id+93).range(-.17f,-.05f));
  stock.pastry(width,rng);
  break;
 case Diner:{
  auto glyphs=utf8(bay.name);
  bool local=bay.meal==Dining::Local;
  bool formal=bay.meal==Dining::Tables;
  if((local||formal)&&!glyphs.empty()&&glyphs.front()>=0x3400&&width>1.17f){
   // Flank the existing pendant. Keep the pair within the display side.
   float span=min(width*.33f,.697f);
   float drop=bay.opening-rng.range(1.81f,1.92f);
   u32 silk=rng.yes(.66f)?0xf34521:0xf89539;
   for(float s:{-1.f,1.f})
    Fittings(m,bay.pos(x+s*span,0,-.224f),bay.r).lantern(bay.opening,drop,silk);
  }
  if(formal){
   spare=half-.46f;
   if(room(.46f))fitting(.46f,-.24f).queue(rng);
  }else if(bay.meal==Dining::Noodles&&room(.69f)&&
           (!bay.observed||bay.name.find("雲吞")!=string::npos||bay.name.find("粥麵")!=string::npos)){
   counter(.69f,-.233f).steamer(rng);
  }else if(local){
   spare=half-.86f;
   if(room(.65f))counter(.65f,-.247f).tea(rng);
  }
  break;
 }
 case Grocery:
  if(room(.74f)&&rng.yes(.65f))fitting(.74f,-.284f).cooler(rng);
  else if(room(.6f))fitting(.6f,-.26f).trolley(rng);
  break;
 case Pharmacy:
  if(room(.72f)&&(!bay.observed||bay.name.find("中藥")!=string::npos||bay.name.find("中西")!=string::npos))
   fitting(.72f,-.34f).herbs(rng);
  else if(room(.6f)&&rng.yes(.5f))fitting(.6f,-.274f).trolley(rng);
  break;
 case Electronics:
  if(room(.69f))fitting(.69f,-.36f).audio(rng);
  break;
 case Fashion:
  if(room(.57f)&&rng.yes(.59f))fitting(.57f,-.261f).luggage(rng);
  break;
 case General:
  if(bay.laundry)break;
  spare=half-.22f;
  if(room(.724f)&&(upperAscii(bay.name).find("CATCH")!=string::npos||bay.name.find("玩具")!=string::npos||
                    bay.name.find("扭蛋")!=string::npos||bay.name.find("公仔")!=string::npos))
   fitting(.724f,-.304f).capsules(rng);
  break;
 default:break;
 }
}
} // namespace ultra_street

// Called only for Ultra near faces. This appends to the existing mesh before
// bake, so it shares the face's lifetime, draw calls, culling and shadows.
inline void ultraStreet(Mesh& m,const Feature& f,int i,const Edge& e,const Architecture& t,
                        const vector<u32>&walkIns={}){
 if(!e.shop||e.clipped||t.gallery||t.house||(f.id==macchina::block&&i==0))return;
 auto run=retail::run(f,i,e,t);
 std::set<string> observed;
 for(const auto& s:f.shops)if(s.edge==i)observed.insert(retail::readableLabel(s.name));
 if(e.transferred)for(const auto& s:*e.transferred)observed.insert(retail::readableLabel(s.name));
 // The face cache treats an entire podium as one unit. Sample at most
 // sixteen evenly spaced bays on very long rows, independent of approach.
 auto slots=retail::layout(f,i,run,t);
 size_t stride=max(size_t(1),(slots.size()+15)/16);
 for(size_t j=hash32(e.id)%stride;j<slots.size();j+=stride){
  const auto& slot=slots[j];
  if(std::find(walkIns.begin(),walkIns.end(),slot.id)!=walkIns.end())continue;
  if(slot.kind>retail::Bakery&&slot.kind!=retail::General)continue;
  if(slot.kind==retail::Jewellery)continue;
  auto p=db.floorPoint(run.b+run.r*slot.x,.132f);
  float h=e.podium-p.y;
  if(h<2.88f||h>7.f)continue;
  h=min(h,5.08f);
  const auto& zones=frontage::transit();
  if(zones.hit(p,e.r,slot.w,0,1.78f,h)||zones.hit(p,e.r,slot.w,-1.73f,.23f,h,true))continue;
  retail::Shopfront bay(m,p,e.r,slot.w,h,slot.kind,slot.name,slot.id,2);
  bay.identify(observed.count(slot.name)>0,t.street);
  ultra_street::dress(bay);
 }
}
