#pragma once

inline retail::Shop* Explore::streetShop()const{
 if(player.flying||player.mode!=-1||riding()||rooms.active()||drive.active||surfaceActive()||gondola.aboard())return nullptr;
 return city.stores.facing(player.p,forward(player.yaw));
}

// The city may stream a different set of tiles at the far end of a
// podium. Own the small lot by value while the eye and face cache move.
inline bool Explore::visitShop(retail::Lot site,bool outside){
 auto p=site.entry(outside?-1.27f:1.324f);
 city.update(p+Y*1.66f,true);
 if(!city.stores.live.count(site.key))return false;
 player.place(outside?city.surfacePoint(p):p,yawOf(-site.n));
 player.pitch=outside?.017f:-.087f;
 guide={};selectedDoor={};arrival=-1;
 r.temporal.reset();reload=true;
 return true;
}
inline bool Explore::findShop(u32 id,const Directory::Label&match,bool outside){
 city.update(db.floorPoint(match.p),true);
 auto name=Directory::normal(retail::readableLabel(match.name));
 const retail::Lot*found=nullptr;
 float best=1e6f;
 for(auto&v:city.stores.candidates){
  if(std::get<0>(v.key)!=id||!v.measured||Directory::normal(v.name)!=name)continue;
  float d=dist(match.p,v.p);
  if(d<best){best=d;found=&v;}
 }
 return found&&visitShop(*found,outside);
}

inline bool Explore::leaveShop(){
 // A lobby reached from a shop normally returns to that shop. When the
 // seed changes, redirect that return to the still-mapped pavement.
 auto&walker=rooms.active()?rooms.street:player;
 if(walker.mode!=-1||walker.flying)return false;
 auto*shop=city.stores.inside(walker.p);
 if(!shop)return false;
 auto&site=shop->plan;
 walker.place(city.surfacePoint(site.entry(-1.27f)),yawOf(site.n));
 guide={};selectedDoor={};r.temporal.reset();reload=true;
 return true;
}
inline bool Explore::shopUse(){
 auto*shop=streetShop();
 if(!shop)return false;
 auto&v=shop->plan;
 auto q=v.local(player.p);
 if(shop->rear(player.p)&&dot(forward(player.yaw),v.n)<-.21f){
  // Several podium parts can share a BuildingID. Keep the one whose
  // wall actually carries the measured frontage.
  Interiors::Target target;
  float best=1e6f;
  for(auto&[key,t]:city.tiles)for(auto&f:t->buildings){
   auto i=size_t(std::get<1>(v.key));
   if(f.id!=std::get<0>(v.key)||i>=f.p.size())continue;
   float d=dist(foot(v.p,f.p[i],f.p[(i+1)%f.p.size()]),v.p);
   if(d<best){best=d;target={&f,key,v.entry(0),v.n};}
  }
  if(openSelected(target,nullptr))sound.tone=1;
  return true;
 }
 bool inward=q.z>.39f&&dot(forward(player.yaw),v.n)<.13f;
 if(q.z>2.68f||abs(q.x-v.door)>v.gap*.5f+.51f||inward){
  ui.notify(indoor::english(v.name)+"    /    R    Return to street");
  return true;
 }
 if(!shop->door.operate(v,player.p,automaticDoors))ui.notify("Stand clear of the doorway");
 else sound.tone=1;
 return true;
}
inline void Explore::shopPrompt(retail::Shop&shop,string&prompt,string&sub)const{
 auto&v=shop.plan;
 auto q=v.local(player.p);
 sub=indoor::english(v.name);
 bool exit=q.z>=0;
 if(exit&&shop.rear(player.p)&&dot(forward(player.yaw),v.n)<-.21f)prompt="E    Building lobby";
 else if(exit&&(q.z>2.68f||abs(q.x-v.door)>v.gap*.5f+.51f||
                (q.z>.39f&&dot(forward(player.yaw),v.n)<.13f)))
  prompt="R    Return to street";
 else if(automaticDoors)prompt=exit?"Walk out":"Walk in";
 else if(!shop.door.latched)prompt="E    Open shop door";
 else if(retail::Door::occupied(v,player.p))prompt=exit?"Walk out":"Walk in";
 else prompt="E    Close shop door";
}
