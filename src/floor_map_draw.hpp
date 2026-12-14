#pragma once
inline Action FloorMap::draw(Canvas&c,const Railway&rail,float yaw,float now){
 if(floor.levels.empty()||points.empty())return CLOSEPLAN;
 float w=c.w,h=c.h;
 auto v=projection(w,h);
 Action result=NONE;
 auto box=[&](float x,float y,float a,float b,float radius=10){
  c.round(x-1,y-1,a+2,b+2,radius+1,0x345060);
  c.round(x,y,a,b,radius,navy);
 };
 auto button=[&](float x,float y,float a,float b,string title,bool active=false,u32 tint=0){
  bool hot=c.hover(x,y,a,b);
  c.round(x,y,a,b,6,tint?(hot?0xffe399:tint):active?0x204b50:hot?0x25445a:slate);
  c.center(x+a*.5f,y+b*.5f,15.2f,title,tint?navy:active?mint:paper,a-9);
  return hot&&c.click;
 };
 float height=floor.levels[level];
 auto onFloor=[&](vec3 q){return building()||floor.nearest(q.y)==level;};
 c.rect(0,0,w,h,0x0c1c29);
 float unit=.5f;
 for(float d:{1,2,5,10,20,50,100,200,500})if(d*zoom<96)unit=d;
 float step=unit*zoom;

 // Start at the nearest grid crossing to avoid metre/float jitter far west.
 auto zero=v(glm::floor(focus/unit)*unit);
 if(step>5.f){
  for(float x=zero.x-ceil(zero.x/step)*step;x<w;x+=step)c.line({x,0},{x,h},1,0x264252,.52f);
  for(float y=zero.y-ceil(zero.y/step)*step;y<h;y+=step)c.line({left,y},{w,y},1,0x264252,.52f);
 }
 floor.draw(c,v,height);
 // Highlight this deck. The dim connecting path shows the rest of the
 // walk through transfers and lifts on the levels above and below.
 if(!route.points.empty()){
  auto prev=origin;
  if(!building())for(auto q:route.points){
   if(!onFloor(prev)||!onFloor(q)){
    auto a=v(prev),b=v(q);
    if(v.hits(a,b,6)){c.line(a,b,5.5f,0x0e2332);c.line(a,b,2.7f,0x519481);}
   }
   prev=q;
  }
  prev=origin;
  for(auto q:route.points){
   if(onFloor(q)&&onFloor(prev)){
    auto a=v(prev),b=v(q);
    if(v.hits(a,b,8)){
     c.line(a,b,7,0x091f2c);c.line(a,b,3.8f,mint);
     c.dot(b,1.9f,mint);
     float span=distance(a,b);
     if(span>25)c.mark(mix(a,b,.55f),5.2f,paper,atan2(b.x-a.x,a.y-b.y));
    }
   }else if(onFloor(q)!=onFloor(prev)){
    vec3 at=onFloor(q)?q:prev;
    vec2 p=v(at);bool up=q.y>prev.y;
    if(v.inside(p)){
     c.dot(p,10,ink);c.dot(p,8.5f,mint);c.mark(p,5.3f,ink,up?0.f:PI);
    }
   }
   prev=q;
  }
 }
 bool live=c.mouse.x>left+16&&c.mouse.x<w-76&&c.mouse.y>87&&c.mouse.y<h-113;
 vector<vec2> used;
 int hovered=-1;
 vec2 card{};bool showCard=false;
 // Prioritise the chosen destination before thinning coincident services.
 for(int pass:{0,1}){
  for(int index=0;index<int(points.size());index++){
   auto&q=points[index];bool selected=index==item;
   if(selected!=(pass==0)||!onFloor(q.p))continue;
   vec2 xy=v(q.p);
   if(xy.x<left-10||xy.x>w+10||xy.y<0||xy.y>h)continue;
   if(q.kind==Unit&&!selected&&zoom<4){
    if(zoom>1.3f)c.dot(xy,2.2f,q.color,.72f);
    continue;
   }
   float gap=q.kind==Unit?38:26;
   if(!selected&&std::any_of(used.begin(),used.end(),[&](vec2 v){return distance(xy,v)<gap;}))continue;
   used.push_back(xy);
   bool hot=live&&distance(c.mouse,xy)<16;
   if(hot)hovered=index;
   if(selected||hot){
    c.dot(xy,20+sin(now*3.f)*2,selected?amber:paper,.2f);
    card=xy;showCard=true;
   }
   u32 fill=selected?amber:hot?paper:q.color;
   if(q.kind==Platform){
    c.dot(xy,14,ink);c.dot(xy,12,q.color);
    c.center(xy.x,xy.y,14,q.badge,paper,19);
    if(selected)c.dot(xy+vec2(10,-10),4,amber);
   }else{
    float span=clamp(width(q.badge)*12+13,23.f,50.f);
    c.round(xy.x-span*.5f-1,xy.y-11,span+2,22,6,ink);
    c.round(xy.x-span*.5f,xy.y-10,span,20,5,fill);
    c.center(xy.x,xy.y,12.5f,q.badge,ink,span-6);
   }
  }
 }
 if(onFloor(origin)){
  auto me=v(origin);
  if(here)CityMap::user(c,me,yaw,now,9.3f);
  else{c.dot(me,8.6f,ink);c.dot(me,6.6f,mint);c.dot(me,3.2f,navy);}
 }
 if(hovered>=0&&c.click)choose(hovered,rail);
 if(showCard&&(valid()||hovered>=0)){
  auto&point=points[hovered>=0?hovered:item];
  string title=point.kind==Platform?point.title+"   ·   "+point.detail:point.title;
  float span=clamp(width(title)*14.4f+23,87.f,318.f);
  float x=clamp(card.x-span*.5f,left+19,w-span-16);
  float y=card.y<135?card.y+24:card.y-52;
  c.round(x,y,span,29,6,0x040e1b,.966f);
  c.center(x+span*.5f,y+14.5f,14.4f,title,amber,span-12);
 }
 // Left-hand directory remains available when labels coincide in plan.
 box(16,18,left-16,h-36,15);
 float x=32;
 if(building())CityMap::glyph(c,{x+18,54},17,"building",amber);
 else c.icon(x+18,54,17);
 c.text(x+47,45,22,name,paper,202);
 c.text(x+47,69,14,sub,silver,201);
 c.rect(x,89,left-48,1,0x263e50);
 c.text(x,112,12.8f,building()?"FLOOR DIRECTORY":"STATION PLAN",mint,219);
 c.text(left-17,112,12.5f,to_string(visibleList.size()),muted,43,1);
 for(int j=0;j<3;j++){
  string title=j==0?"All":j==1?(building()?"Rooms":"Platforms"):(building()?"Access":"Exits");
  if(button(x+(j==0?0:j==1?57:167),132,(j==0?51:j==1?104:88),32,title,filter==j)){
   list(j);if(!visibleList.empty())choose(visibleList.front(),rail);
  }
 }
 visible=max(1,int((h-270)/51));top=clamp(top,0,max(0,int(visibleList.size())-visible));
 for(int i=top;i<int(visibleList.size())&&i<top+visible;i++){
  int id=visibleList[i];auto&point=points[id];float y=176+(i-top)*51;
  bool active=id==item,hot=c.hover(x-5,y,261,48);
  if(hot||active)c.round(x-5,y,261,48,7,hot?0x254557:0x1b394a);
  if(point.kind==Platform){
   c.dot({x+15,y+24},12,point.color);c.center(x+15,y+24,14,point.badge,paper,21);
  }else if(point.kind==Unit){
   c.rect(x+10,y+13,4,22,active?amber:point.color);
  }else{
   c.round(x,y+13,31,22,5,point.color);
   c.center(x+15,y+24,13,point.badge,ink,27);
  }
  c.text(x+42,y+16,16.3f,point.title,active?amber:paper,207);
  c.text(x+42,y+34,13.2f,point.detail,silver,207);
  if(c.click&&hot){
   choose(id,rail);
   if(!v.inside(v(point.p))||v(point.p).x<left+46||v(point.p).x>w-90||
      v(point.p).y<135||v(point.p).y>h-141)focus=flat(point.p);
  }
 }
 if(visibleList.empty())c.text(x,209,14,"No matching places",silver,238);
 if(visible<int(visibleList.size())){
  float range=visible*51.f;
  c.rect(left-7,176+range*top/visibleList.size(),2,range*visible/visibleList.size(),mint);
 }
 c.rect(x,h-87,left-48,1,0x2d4556);
 if(button(x,h-73,122,39,"City map"))result=OPENATLAS;
 if(button(x+130,h-73,125,39,"Back",true))result=CLOSEPLAN;
 // The survey stores height, not official level names. Report the model's
 // elevation and keep the numbered selector separate from public signage.
 float a=left+17;
 box(a,18,342,58);
 bool multi=floor.levels.size()>1;
 if(multi&&button(a+9,27,42,40,"+"))nextLevel(-1);
 if(multi&&button(a+291,27,42,40,"-"))nextLevel(1);
 c.center(a+171,36,13,multi?"ELEVATION    "+to_string(level+1)+"   /   "+to_string(floor.levels.size()):"CURRENT FLOOR",mint,222);
 c.center(a+171,57,17,floorLabel(level),paper,225);
 if(button(a+355,28,122,39,here?"Your level":"Start level",here&&onFloor(origin))){
  level=floor.nearest(origin.y);focus=flat(origin);zoom=max(zoom,building()?14.f:4.1f);
 }
 if(valid()&&multi&&!onFloor(points[item].p)){
  if(button(a+485,28,133,39,"Destination",true)){level=floor.nearest(points[item].p.y);fit(w,h);}
 }
 if(button(w-61,19,43,43,"X"))result=RESUME;
 if(button(w-61,89,43,40,"+"))scale(1.7f,v.centre,w,h);
 if(button(w-61,133,43,40,"-"))scale(-1.7f,v.centre,w,h);
 if(button(w-61,177,43,40,"Fit"))fit(w,h);
 c.dot({w-40,h-164},19,navy);CityMap::glyph(c,{w-40,h-160},11,"north",paper);
 c.center(w-40,h-176,10,"N",mint);
 c.line({a,h-131},{a+step,h-131},2,paper);
 for(float x:{a,a+step})c.line({x,h-135},{x,h-131},2,paper);
 CityMap::caption(c,{a+step*.5f,h-147},unit<1?"50 cm":wayfinding::distanceText(unit),13,paper);
 box(a,h-109,w-a-18,83);
 if(valid()){
  auto&q=points[item];
  float right=w-35;
  if(!building()){
   string jump=q.kind==Gate?"Travel to exit":"Go to platform";
   if(button(right-140,h-90,140,45,jump,false,here?0u:amber))result=JUMPPLAN;
   right-=150;
  }
  if(canGuide()){
   string start=here?"Walking guide":q.kind==Gate?"Route to exit":"Route by MTR";
   if(button(right-140,h-90,140,45,start,false,here?amber:0u))result=GUIDEPLAN;
   right-=150;
  }
  string note=source;
  if(route.points.empty())note=here?"No continuous walk found":"Select a destination";
  else note+="    ·    "+wayfinding::distanceText(route.length)+" walk";
  if(route.lifts)note+="    ·    Lift";
  c.text(a+19,h-83,19,q.title+"    /    "+q.detail,paper,right-a-28);
  c.text(a+19,h-55,15,note,mint,right-a-28);
 }
 c.text(a,h-12,11.8f,"Scroll to zoom     ·     Drag to pan     ·     PgUp / PgDn   Level     ·     Esc   Back",silver,w-a-31);
 return result;
}
