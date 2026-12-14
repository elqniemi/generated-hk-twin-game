#pragma once

inline Action CityMap::directionsPanel(Canvas&c,const Railway&rail,bool driving,Action act){
 auto&sheet=itinerary;
 float h=c.h,w=c.w,area=left-42,x=31;
 auto panel=[&](float a,float b,float size,float height){
  c.round(a-2,b+2,size+4,height+4,15,0x04111b,.43f);
  c.round(a-1,b-1,size+2,height+2,14,0x375261,.86f);
  c.round(a,b,size,height,13,navy,.986f);
 };
 if(sheet.selected>=0){
  auto&stop=sheet.steps.at(sheet.selected);
  auto q=projection(w,h)(stop.at);
  if(q.x>left+16&&q.x<w-77&&q.y>80&&q.y<h-119){
   c.dot(q,22,stop.tint,.28f);c.dot(q,13,navy);c.dot(q,9,stop.tint);c.dot(q,4,navy);
   float span=clamp(width(stop.title)*15.2f+32,97.f,263.f);
   float a=clamp(q.x-span*.5f,left+18,w-span-72);
   c.round(a,q.y-56,span,31,7,navy);
   c.center(a+span*.5f,q.y-40,15.2f,stop.title,paper,span-20);
  }
 }
 panel(16,16,left-12,h-32);
 c.dot({x+18,51},18,mint);glyph(c,{x+18,51},14,"route",navy);
 c.text(x+48,44,23,"Directions",paper,area-85);
 c.text(x+49,66,12,"ROUTE PREVIEW",silver);
 if(c.hover(x+area-34,34,35,35))c.round(x+area-34,34,35,35,6,slate);
 glyph(c,{x+area-16,51},10,"close",silver);
 if(c.hit(x+area-34,34,35,35)){sheet.clear();return NONE;}
 if(sheet.choice){
  for(int j:{0,1}){
   float off=x+j*(area*.5f+3);
   bool active=sheet.train==bool(j),hot=c.hover(off,89,area*.5f-3,36);
   c.round(off,89,area*.5f-3,36,6,active?0x204b51:hot?0x294352:slate);
   if(j)c.icon(off+33,107,10);
   else glyph(c,{off+32,107},10,"route",active?mint:paper);
   c.center(off+77,107,15.5f,j?"MTR":"Walk",active?mint:paper);
   if(hot&&c.click&&!active){directions(rail,j,driving,w,h);return NONE;}
  }
 }else{
  c.round(x,89,area,36,6,0x20414b);
  c.center(x+area*.5f,107,16,sheet.motor?"Drive    /    McLaren":sheet.train?"MTR and walking":"On foot",mint,area-20);
 }
 c.text(x+1,151,15.5f,sheet.summary,paper,area);
 c.rect(x,172,area,1,0x305064);
 sheet.visible=max(1,int((h-(sheet.connection?337:270))/54));sheet.scroll(0);
 int n=int(sheet.steps.size());
 float y=183;
 for(int j=sheet.first;j<n&&j<sheet.first+sheet.visible;++j,y+=54){
  auto&step=sheet.steps[j];
  bool hot=c.hover(x-5,y,area+10,53),chosen=j==sheet.selected;
  if(hot||chosen)c.round(x-6,y,area+12,53,7,hot?0x2a4357:0x1b3544);
  vec2 p{x+20,y+26.5f};
  if(j)c.line(p-vec2(0,27),p,3,sheet.steps[j-1].tint,.72f);
  if(j+1<n)c.line(p,p+vec2(0,27),3,step.tint,.72f);
  if(step.symbol.size()==3&&step.symbol.front()>='A'&&step.symbol.front()<='Z'){
   c.round(p.x-20,p.y-12,40,24,5,0xeaf0f3);
   c.round(p.x-19,p.y-11,38,22,4,step.tint);
   c.center(p.x,p.y,13.7f,step.symbol,paper,31);
  }else{
   c.dot(p,14,navy);c.dot(p,11.3f,step.tint);
   c.center(p.x,p.y,15,step.symbol,navy,19);
  }
  c.text(x+49,y+17,16.3f,step.title,chosen?mint:paper,area-49);
  c.text(x+49,y+37,13.5f,step.detail,silver,area-47);
  if(c.click&&hot)sheet.choose(j,focus,zoom);
 }
 if(n>sheet.visible){
  float bar=sheet.visible*54.f;
  c.rect(left-3,183+sheet.first*bar/n,2,bar*sheet.visible/n,0x608896,.92f);
 }
 if(sheet.connection){
  auto&offer=sheet.connection;
  auto&line=surface::routes[offer.route];
  float y=h-142;
  bool hot=c.hover(x-5,y,area+10,56);
  c.round(x-5,y,area+10,56,7,hot?0x285161:0x1e3949);
  c.text(x+7,y+17,15.5f,string(surface::mode(line.kind))+"   "+line.code,mint,area-91);
  c.text(x+area-6,y+17,14,c.touch?"View  →":"View   Y",amber,72,1);
  c.text(x+7,y+39,13.4f,wayfinding::distanceText(offer.approach.metres+offer.onward.metres)+
   " walk    ·    "+to_string(offer.to-offer.from)+(offer.to-offer.from==1?" stop":" stops")+
   "    ·    "+wayfinding::timeText(line.stops[offer.to].arrival-line.stops[offer.from].departure)+" ride",silver,area-14);
  if(hot&&c.click)return ROUTESURFACE;
 }
 c.rect(x,h-77,area,1,0x2e414e);
 c.text(x,h-48,13.2f,"Select a step to locate it",silver,area-75);
 c.text(x+area,h-48,13.2f,to_string(sheet.first+1)+" – "+to_string(min(sheet.first+sheet.visible,n))+" / "+to_string(n),silver,77,1);
 float a=left+22,b=h-111,span=w-a-18;
 panel(a,b,span,87);
 icon(c,{a+34,b+43},20,selected);
 c.text(a+67,b+31,21,selected.title,paper,span-390);
 c.text(a+67,b+57,14.4f,sheet.summary,mint,span-390);
 if(c.button(w-326,b+22,117,43,"Fit route")){sheet.selected=-1;frameRoute(w,h);}
 if(c.button(w-200,b+22,165,43,"Start guidance",true))act=sheet.train?SETTRANSIT:SETNAV;
 return act;
}
