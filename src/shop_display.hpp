#pragma once
#include "shop_stock.hpp"
#include "shop_convenience.hpp"
#include "facade_cloth.hpp"
#include "facade_districts.hpp"
#include "facade_projection.hpp"
#include "shop_neon.hpp"
#include "facade_utility.hpp"

namespace retail {
// The source's broad restaurant categories cover everything from noodle
// stalls to steakhouses. Only put a cha chaan teng menu over a compatible
// frontage. This choice never changes the observed trade, slot or name.
enum class Dining { Local, Coffee, Tables, Counter, Noodles };
Dining diningStyle(int kind,const string& name,bool observed){
 if(kind!=Diner&&kind!=Cafe)return Dining::Local;
 string label=upperAscii(name);
 auto has=[&](const char* text){return label.find(text)!=string::npos;};
 if(has("茶餐廳")||has("冰室")||has("冰廳")||has("茶餐室"))return Dining::Local;
 if(has("米線")||has("麵")||has("河粉")||has("MIXIAN")||has("NOODLE")||has("RAMEN"))return Dining::Noodles;
 if(has("咖啡")||has("COFFEE")||has("STARBUCKS"))return Dining::Coffee;
 if(has("快餐")||has("BURGER")||has("MCDONALD")||has("KFC")||has("大快活")||has("大家樂")||
    has("HOT DOG")||has("麥當勞")||has("肯德基")||has("SUBWAY"))return Dining::Counter;
 return observed?Dining::Tables:kind==Cafe?Dining::Coffee:Dining::Local;
}
struct Shopfront {
 Mesh& m;vec3 p,r,n;float w,h;int type;string name;u32 id;bool near;
 float depth,cap,opening,side;SignColors color;bool closed,gallery=false;
 Paint trim,frame;
 bool aged=false,restricted=false,entrance=false,observed=false,laundry=false,seven=false;
 Dining meal=Dining::Local;
 townscape::Street street=townscape::Local;
 int variant;
 float mountX=0,above=8.f,setback=.78f;
 u32 owner=0;
 Shopfront(Mesh& mesh,vec3 base,vec3 axis,float width,float height,int kind,
            const string& label,u32 key,int lod):
   m(mesh),p(base),r(axis),n(out(axis)),w(width),h(height),type(clamp(kind,0,Kinds-1)),name(label),id(key),near(lod>=2){
  RNG rng(id+2743);variant=RNG(id+8911).i(3);
  if(name.empty()&&type<=Bakery)name=inventedShop(rng,type);
  color=scheme(type,name,rng);
  seven=name.find('7')!=string::npos&&sevenEleven(upperAscii(name));
  depth=clamp(w*.39f,1.08f,1.66f);
  cap=clamp(h*rng.range(.205f,.313f),.61f,min(1.37f,h-2.23f));
  opening=h-cap;
  side=rng.yes(.5f)?-1.f:1.f;
  mountX=side*w*.365f;
  closed=type==Workshop||(type<=Bakery&&rng.yes(.068f));
  if(type==Grocery&&(name.find("7-")!=string::npos||name.find("Circle K")!=string::npos))closed=false;
  trim=Paint(type==Jewellery||type==Watches?0xc2a16a:type==Diner||type==Roast?0xb8b8ac:0x9ca5a3,METAL);
  frame=Paint(type==Jewellery||type==Bakery||type==Cafe?0x4e3124:type==Fashion||type==Lobby?0x242528:0x454947,METAL);
  identify(false);
 }
 void identify(bool known,townscape::Street district=townscape::Local){
  observed=known;
  // These businesses can be live walk-ins up close. Keep a distant
  // shutter from rolling away in a single frame on approach.
  if((known&&type<=Bakery)||type==Grocery)closed=false;
  street=district;
  meal=diningStyle(type,name,known);
  laundry=known&&type==General&&(name.find("洗衣")!=string::npos||name.find("洗熨")!=string::npos||
          upperAscii(name).find("LAUNDR")!=string::npos);
  if(meal==Dining::Tables)frame=Paint(variant==1?0x4e3124:0x302c2a,METAL);
  // Keep the signwriting of observed shops and chain liveries. Only vary
  // the imagined tenants between them, independent of the layout stream.
  if(known||street==townscape::Local||type==Lobby||type==Bank)return;
  RNG paint(id^0xad1d274u);
  if(!paint.yes(.62f))return;
  constexpr SignColors neon[]={{0x98122f,0xffe6a4},{0x0d5258,0xffde95},{0x2a2340,0xff987a},{0x194087,0xfff2d4},{0xf0af32,0x781628}};
  constexpr SignColors market[]={{0x98702d,0xfff6dc},{0xa63724,0xffdec1},{0x1e6958,0xffebc8},{0xf2d597,0x7d231c}};
  constexpr SignColors boutique[]={{0x223337,0xf5ddb7},{0x531d32,0xf9e6d9},{0x1c2a44,0xfff4dd},{0xe8ddd0,0x302621}};
  constexpr SignColors coastal[]={{0x19547d,0xffecd4},{0x1a686d,0xffefbf},{0xc15035,0xfff0d7},{0xe3e6dc,0x235579}};
  constexpr SignColors works[]={{0xf2d277,0x222c39},{0xe2e1cd,0x852d18},{0x144f57,0xffe6ad},{0x1d4372,0xf3efe7}};
  switch(street){
   case townscape::Neon:color=paint.pick(neon);break;
   case townscape::Market:color=paint.pick(market);break;
   case townscape::Boutique:color=paint.pick(boutique);trim={0xb69768,METAL};break;
   case townscape::Dockside:color=paint.pick(coastal);break;
   case townscape::Workshop:color=paint.pick(works);trim={0x889b9b,METAL};break;
   case townscape::Local:break;
  }
 }
 vec3 pos(float x,float y,float z)const{return p+r*x+Y*y+n*z;}
 void keepInside(bool portal){
  // Leave the entire forecourt clear, including the gallery's pilasters.
  // The shortened recess still fits in the shell's 1.73 metre pocket.
  restricted=true;entrance=portal;
  p-=n*.193f;
  depth=min(depth,1.464f);
 }
 void box(float x,float y,float z,float a,float b,float d,Paint mat){
  m.box(pos(x,y,z),r,a,b,d,mat);
 }
 void panel(float x,float y,float z,float a,float b,Paint mat){
  m.rect(pos(x,y,z),r*a,Y*b,mat);
 }
 // Keep the contact falloff on the stone threshold. The pavement
 // outside can be at another height, especially along sloping roads.
 void contact(float x,float z,float width,float length){
  if(!near)return;
  float a=max(-w*.5f+.09f,x-width*.5f),b=min(w*.5f-.09f,x+width*.5f);
  float back=max(-depth+.022f,z-length*.5f),front=min(.116f,z+length*.5f);
  if(b>a&&front>back)
   m.pane(pos((a+b)*.5f,.057f,(front+back)*.5f),r*(b-a),n*(front-back),{0x211c16,SHADOW});
 }
 void copy(float x,float y,float z,float a,float b,Crop c,float gain=1.f){
  photo(m,pos(x,y,z),r*a,Y*b,c,gain);
 }
 void lettering(float x,float y,float z,float a,float b,const string& s,Paint mat){
  m.text(pos(x,y,z),r,Y,min(b,a/max(.01f,width(s))),s,mat,a);
 }
 void roundel(){
  // Small two-sided projecting lightbox below the larger blade-sign zone.
  auto glyphs=utf8(name);
  if(glyphs.empty()||glyphs.front()<0x3400||!db.glyphs.count(glyphs.front()))return;
  float radius=min(.406f,cap*.378f);
  vec3 c=pos(side*(w*.5f-.316f),h-cap*.39f,.845f+radius);
  float reach=.845f+2.f*radius;
  if(frontage::Projection(c-n*(.845f+radius)-Y*radius,r,.241f,2*radius,reach).fit(owner)<reach)return;
  m.bar(c-n*radius,c-n*(radius+.872f),.055f,.054f,trim);
  m.bar(c-n*(radius+.73f)+Y*min(.233f,cap*.345f),c-n*radius,.023f,.025f,frame);
  m.tube(c-r*.087f,c+r*.087f,radius,radius,frame,16,false);
  auto uv=db.glyphs.at(glyphs.front()).uv;
  for(float s:{-1.f,1.f}){
   vec3 b=c+r*s*.09f,across=-n*s;
   m.circle(b,across*radius,Y*radius,{color.ink,PLAIN,.46f},16);
   m.circle(b+r*s*.008f,across*radius*.911f,Y*radius*.911f,{color.bg,PLAIN,.31f},16);
   m.rect(b+r*s*.02f,across*radius*1.37f,Y*radius*1.37f,{color.ink,LABEL,.73f},uv,uv+db.glyphSize);
  }
 }
 void fascia(bool project){
  RNG rng(id+7823);
  float z=restricted?.112f:rng.range(.224f,.383f),y=h-cap*.5f;
  bool light=pale(color.bg),plain=gallery||type==Lobby||type==Fashion||type==Jewellery||type==Watches||type==Cafe||meal==Dining::Tables;
  float lit=closed?.024f:plain?.059f:light?.189f:rng.range(.15f,.377f);
  float glow=closed?.081f:light?.075f:rng.range(.48f,.859f);
  float a=w-.14f,b=cap-.1f;
  box(0,y,z*.45f,w-.024f,cap,z*1.1f,frame);
  if(seven)convenience::lightbox(m,pos(0,y,0),r,w,cap,z,near);
  else if(near)enamel(m,pos(0,y,z+.012f),r,a,b,color.bg,lit,id,aged&&!plain);
  else panel(0,y,z+.012f,a,b,{color.bg,PLAIN,lit});
  bool inlay=!plain&&rng.yes(.42f)&&!seven;
  if(inlay)outline(m,pos(0,y,z+.021f),r,a-.061f,b-.053f,.017f,{color.ink,PLAIN,glow*.62f});
  bool badge=!seven&&!gallery&&(type==Pharmacy||(!observed&&!plain&&rng.yes(.36f)))&&w>3.32f;
  float size=min(b*.69f,w*.152f),offset=badge?(size+.17f)*.5f:0;
  if(badge){
   vec3 c=pos(-a*.5f+size*.5f+.18f,y,z+.038f);
   Paint ink(color.ink,PLAIN,glow);
   if(type==Pharmacy){
    m.box(c,r,size,.31f*size,.036f,ink);
    m.box(c,r,.31f*size,size,.036f,ink);
   }else{
    auto glyphs=utf8(name);
    m.circle(c,r*size*.5f,Y*size*.5f,ink,near?16:9);
    if(!glyphs.empty()&&db.glyphs.count(glyphs[0])){
     auto uv=db.glyphs.at(glyphs[0]).uv;
     m.rect(c+n*.012f,r*size*.81f,Y*size*.81f,{color.bg,LABEL,lit},uv,uv+db.glyphSize);
    }
   }
  }
  if(!seven){
   float textW=a-2*offset-.25f,textH=b*(inlay?.85f:.94f);
   vec3 center=pos(offset,y,z+.051f);
   SignLabel label(name);
   if(near)label.draw(m,center-r*.013f-Y*.021f-n*.021f,r,textW,textH,{0x211c18,LABEL});
   label.draw(m,center,r,textW,textH,{color.ink,LABEL,glow});
  }
  // Keep the bracket height fixed as the close-only luminaires stream in.
  bool lamps=!seven&&!restricted&&!plain&&!closed&&rng.yes(.36f);
  if(near){
   box(0,h-.024f,z*.5f,w-.03f,.043f,z+.09f,trim);
   box(0,opening+.021f,z*.5f,w-.04f,.035f,z+.035f,trim);
   if(aged&&!plain&&!seven){
    // Weather lip, fixings and side rails at the end of the aluminium tray.
    for(float edge:{-1.f,1.f}){
     float x=(a*.5f-.028f)*edge;
     box(x,y,z+.017f,.023f,b+.042f,.041f,trim);
     for(float j:{-.407f,.407f})panel(x,y+j*b,z+.045f,.021f,.021f,dark);
    }
   }
   if(lamps){
    // Projected sign lamps on stems, including the reflector and lit diffuser.
    for(float s:{-.32f,.32f}){
     vec3 q=pos(s*w,h-.05f,z+.25f);
     m.bar(q,q-n*.29f,.026f,.027f,frame);
     m.box(q,r,.31f,.078f,.14f,frame);
     m.box(q-Y*.045f,r,.254f,.02f,.106f,{0xffedcb,PLAIN,1.26f});
    }
   }
  }
  if(restricted||entrance)return;
  if(gallery){
   for(float s:{-.5f,.5f}){
    float x=(w-.243f)*s;
    box(x,h*.5f,.154f,.239f,h,.431f,{0xb7ae9d,STONE});
    box(x,.214f,.188f,.239f,.416f,.428f,frame);
    if(near)for(float k:{-.077f,.077f})box(x+k,h*.5f,.381f,.017f,h,.026f,trim);
   }
   box(0,h-.065f,.376f,w,.126f,.261f,trim);
   box(0,opening-.066f,.161f,w-.448f,.091f,.538f,frame);
   if(near)box(0,opening-.115f,.339f,w-.61f,.026f,.066f,{0xffedcd,PLAIN,1.31f});
   return;
  }
  if(seven){
   // A compact flag sits lower than a generic blade. Keep it entirely
   // over the pavement and clear of neighbouring façades and shop signs.
   float span=min(.724f,cap-.098f),reach=span+z+.159f;
   vec3 base=pos(side*(w*.5f-.214f),y,0);
   if(y-span*.5f>2.368f&&frontage::Projection(base-Y*(span*.5f),r,.204f,span,reach).fit(owner)>=reach)
    convenience::flag(m,base,r,span,z,near);
   return;
  }
  if(!project&&!closed&&w>3.43f&&id%5==1&&!plain)roundel();
  if(project&&w>2.7f&&!name.empty()){
   // Long brackets may reach past the kerb. Leave room for double-deckers
   // and trams on a climbing road. Low roofs get short pavement signs.
   constexpr float pavement=2.42f;
   float height=min(above,townscape::signZone(street));
   float need=0;
   for(float depth:{pavement,(pavement+bladeReach)*.5f,bladeReach})for(float dx:{-.195f,.195f})
    need=max(need,db.ground(pos(mountX+dx,0,depth))+4.96f-(p.y+h));
   bool compact=need>min(2.52f,height-1.17f);
   bool large=!compact&&street==townscape::Neon&&above>4.7f;
   float rise=large?rng.range(.57f,min(above*.28f,2.52f)):rng.range(.38f,1.17f);
   if(!compact)rise=max(rise,need);
   float span=compact?pavement:bladeReach;
   if(large&&!closed&&marquee::request(street,id)>bladeReach){
    // Probe both edges at sub-metre intervals under the extension.
    // On a steep climb retain the short frame if the roof gets in the way.
    float required=rise;
    for(int j=1;j<=6;j++)for(float dx:{-.195f,.195f}){
     float d=mix(bladeReach,marquee::maximum,j/6.f);
     required=max(required,db.ground(pos(mountX+dx,0,d))+5.06f-(p.y+h));
    }
    if(required<=min(2.94f,height-2.17f)){
     // Stagger the signs over neighbouring storefronts. Reserve the
     // frame, stays and fasteners before using any spare headroom.
     float level=RNG(id+7131).f();
     float extra=level<.103f?level*1.13f:level<.261f?1.84f+2.69f*(level-.103f):
                 level>.73f?1.88f+3.74f*(level-.73f):0.f;
     span=marquee::maximum;rise=min(required+extra,height-2.17f);
    }
   }
   auto mount=pos(mountX,h+rise,0);
   float reach=frontage::Projection(mount,r,.39f,height-rise,span).fit(owner);
   if(span>bladeReach&&reach>=4.21f){
    marquee::Design board(type,name,color,id,observed,height-rise,setback,reach);
    marquee::mount(m,mount,r,board,type,height-rise,near,aged);
   }else if(reach>=setback+.97f)
    mountedBlade(m,mount,r,name,color,id+8321,height-rise,setback,aged,near,closed,
                 large&&reach>=bladeReach-.001f,reach);
  }
 }
 void canopy(){
  RNG rng(id+4427);
  bool food=type==Diner||type==Fruit||type==Roast||type==Bakery;
  bool market=street==townscape::Market||street==townscape::Dockside;
  float odds=meal==Dining::Tables?.19f:food?.762f:type==Grocery?.47f:aged?.28f:.16f;
  if(seven||gallery||restricted||closed||opening<2.53f||!rng.yes(odds+(market?.19f:0.f)))return;
  float reach=rng.range(.93f,1.62f);
  reach=frontage::Projection(pos(0,opening-.26f,0),r,w-.078f,.36f,reach+.11f).fit(owner)-.11f;
  if(reach<.51f)return;
  float fall=type==Diner||type==Roast?.36f:.478f;
  vec3 o=pos(0,opening+.067f,.08f),d=n*reach-Y*min(fall,opening-2.374f);
  bool stripe=(food||market)&&meal!=Dining::Tables&&rng.yes(market?.83f:.64f);
  int count=int(w/rng.range(.216f,.321f))|1;
  u32 tint=rng.yes(.59f)&&!pale(color.bg)?color.bg:rng.pick(std::array<u32,5>{0x28514a,0x96402d,0x35485c,0x705942,0x842d2f});
  bool scallop=near&&food&&aged;
  float width=(w-.046f)/count;
  for(int j=0;j<count;j++){
   vec3 c=o+r*width*(j+.5f-count*.5f);
   vec3 cloth=rgb(stripe&&j%2?0xe5d6b3:tint)*rng.range(.951f,1.062f);
   Paint paint(cloth,PLASTER,.036f);
   m.rect(c+d*.5f,r*(width+.001f),d,paint,{0,0},{.098f,.65f});
   m.rect(c+d-Y*.077f,r*(width+.001f),Y*.154f,paint,{0,0},{.098f,.12f});
   if(scallop){
    vec3 hem=c+d-Y*.152f;
    vec3 a=hem-r*width*.5f,b=hem+r*width*.5f;
    m.quad(a+r*width*.19f-Y*.053f,b-r*width*.19f-Y*.053f,b,a,paint);
   }
  }
  m.box(o+d+Y*.006f,r,w,.036f,.039f,trim);
  m.rect(o+d-Y*.137f+n*.006f,r*(w-.036f),Y*.014f,0xdbc69e);
  if(!near)return;
  for(float j:{-.462f,.462f}){
   vec3 q=o+r*w*j;
   m.bar(q-Y*.61f,q+d,.029f,.034f,trim);
   m.bar(q,q+d,.034f,.038f,frame);
   m.tri(q,q+d,q-Y*.33f,tint);
   m.box(q-Y*.411f,r,.065f,.457f,.091f,frame);
  }
  if(food){
   auto bar=o+d*.68f-Y*.067f;
   m.box(bar,r,w*.91f,.057f,.117f,trim);
   m.rect(bar-Y*.031f,r*(w*.88f),n*.074f,{0xffe6be,PLAIN,1.26f});
  }
 }
 void gate(){
  RNG rng(id+946);
  constexpr u32 gates[]={0xabb9b8,0x656e70,0xb4aea0,0x88918e,0x647f7b,0x8e8f91};
  frontage::Roller(m,pos(0,0,-.021f),r).build(w-.251f,opening,id,rng.pick(gates),near,false);
 }
 void shell(){
  float y=opening*.5f;
  // Carry the stone threshold down through the variable street grade.
  box(0,-.139f,-depth*.47f,w,.38f,depth+.2f,{0xb9b4a7,STONE});
  box(0,opening-.038f,-depth*.5f,w,.076f,depth+.05f,{0xcac6b9,PLASTER});
  // Sleeve both reveals. The shop is cut into the building, not a decal.
  for(float s:{-1.f,1.f}){
   float x=s*(w*.5f-.082f);
   box(x,y,-depth*.5f,.162f,opening,depth+.09f,{0xc4c5ba,FACADE});
   box(x,y,.056f,.147f,opening,.142f,seven?Paint(convenience::surround,PLAIN,.19f):trim);
   if(near){
    if(!seven)panel(x,y,.133f,.067f,opening,frame);
    box(x,.21f,.064f,.162f,.36f,.17f,frame);
    box(x,opening-.11f,.058f,.162f,.17f,.17f,frame);
   }
  }
 }
 void backWall(Crop image,float height,float gain){
  // Wide bays use separate stock returns instead of stretching a square
  // image across a double frontage.
  float a=min(w-.21f,height*1.41f);
  float wing=(w-.21f-a)*.5f;
  RNG palette(id+797);
  vec3 tint=vec3(gain)*mix(vec3(1.f,.9f,.79f),vec3(.88f,.969f,1.f),palette.f());
  if(wing<.23f)a=w-.21f;
  if(near)recess(m,p,r,a,height,depth,image,tint);
  else copy(0,height*.5f,-depth,a,height,image,gain);
  if(wing<.23f)return;
  for(float s:{-.5f,.5f}){
   float x=(a+wing)*s;
   Crop section=image;
   float strip=(image.u-image.x)*clamp(wing/a,.21f,.54f);
   if(s<0)section.u=image.x+strip;else section.x=image.u-strip;
   copy(x,height*.5f,-depth*.62f,wing+.014f,height,section,gain*.77f);
   box(a*s,height*.5f,-depth*.618f,.074f,height,.176f,frame);
   if(near){
    for(int k=1;k<5;k++)box(x,height*k*.186f,-depth*.59f,wing,.027f,.148f,trim);
    box(x,.15f,-depth*.58f,wing,.261f,.296f,frame);
   }
  }
 }
 void returns(float height){
  if(!near)return;
  // Shelving follows the side walls. Seen obliquely, the stocked return and
  // the free-standing case occlude each other as the camera moves.
  constexpr Crop stock[]={{0,34,81,184,334},{1,24,85,130,332},{2,242,62,407,238},
   {3,19,90,232,290},{4,17,42,128,395},{5,40,67,118,205},
   {6,306,105,407,290},{7,321,58,404,280},{8,21,159,137,316}};
  if((type<=Bakery||type==Mobile)&&(meal==Dining::Local||meal==Dining::Noodles)){
   int cell=type==Mobile?int(Electronics):type;
   float extent=depth*.474f;
   float sideHeight=min(height*.69f,1.76f);
   float center=.38f+sideHeight*.5f;
   if(type==Roast||type==Diner){
    cell=Diner;
    sideHeight=min(.77f,height*.34f);
    center=1.547f;
   }
   vec3 q=pos(side*(w*.5f-.209f),center,-depth*.342f);
   m.box(q,r,.091f,sideHeight+.082f,extent+.033f,frame);
   photo(m,q-r*side*.052f,n*(extent*side),Y*sideHeight,stock[cell],.76f);
   m.box(q-r*side*.042f-Y*(sideHeight*.5f+.026f),r,.185f,.048f,extent+.06f,trim);
  }
  if(type==Beauty||type==Office||type==Lobby||type==Bank){
   for(float s:{-.326f,.326f}){
    vec3 light=pos(s*w,height-.062f,-depth*.53f);
    m.box(light,r,.258f,.043f,.258f,frame);
    m.circle(light-Y*.027f,X*.093f,Z*.093f,{0xffe6bf,PLAIN,1.48f},8);
   }
  }
  box(0,.058f,.031f,w-.276f,.018f,.096f,trim);
  if(w>3.1f&&(type==Cafe||type==Fashion||type==Bank||type==Lobby)){
   float x=type==Lobby||type==Bank?0.f:.58f*side;
   box(x,.063f,-.322f,1.184f,.021f,.649f,{0x3e3a34,PLATE});
  }
 }
 // One extended emitter follows the actual glazed opening. Keep this
 // same source as a flat shop turns into an occupied, walkable room.
 void spill()const{
  bool tech=type==Mobile||type==Electronics;
  bool food=type==Diner||type==Bakery||type==Roast||type==Cafe;
  vec3 lamp=tech?vec3(.237f,.582f,1.37f):food?vec3(1.33f,.585f,.196f):
    type==Pharmacy?vec3(.38f,1.03f,.914f):type==Grocery?vec3(1.11f,.933f,.71f):
    (type==Bank||type==Office||laundry)?vec3(.593f,.817f,1.084f):vec3(1.1f,.758f,.447f);
  if(seven)lamp=vec3(1.134f,1.083f,.964f);
  vec3 face=seven?vec3(.978f,.958f,.919f):rgb(color.bg),ink=rgb(color.ink);
  float peak=max(.25f,max(face.x,max(face.y,face.z)));
  vec3 glow=mix(lamp,face*face/(peak*peak),.293f)+ink*ink*.083f;
  float aperture=clamp(w*.397f,.53f,3.54f);
  float gain=1.16f+.28f*float(id%43)/42.f;
  m.lights.push_back({pos(0,min(2.31f,opening-.26f),.454f),glow*gain,
                      5.84f+aperture*.69f,flat(r)*aperture});
 }
 void interior(){
  RNG rng(id+912);
  float height=opening-.085f;
  bool cool=type==Mobile||type==Grocery||type==Pharmacy||type==Electronics||type==Bank||type==Office||laundry;
  if(meal==Dining::Tables||meal==Dining::Coffee||meal==Dining::Counter){
   // The left side of the dining cell has a deep seating area without
   // the hanging roasts and menu on the other half of the source image.
   float left=variant==1?39.f:13.f;
   backWall({Roast,left,variant==0?6.f:39.f,variant==2?181.f:212.f,397},height,meal==Dining::Tables?.68f:.81f);
   if(near&&meal==Dining::Tables){
    auto post=side*(w*.5f-.31f);
    box(post,height*.5f,-.532f,.172f,height,.63f,{0x553827,PLASTER});
    for(float dx:{-.063f,0.f,.063f})box(post+dx,height*.5f,-.209f,.024f,height,.029f,frame);
   }
  }else if(type<=Bakery){
   // Crop the rear plate behind the physical stock rather than duplicating
   // the entire illustrated shopfront (including another counter/sign).
   float x=rng.range(8.f,64.f),u=rng.range(343.f,411.f);
   if(type==Jewellery){
    x=gallery&&variant==1?179.f:rng.range(86.f,127.f);
    if(gallery&&variant==2){x=13.f;u=349.f;}
   }
   if(type==Roast)u=308;
   if(type==Electronics)x=68;
   if(type==Diner&&(id&1)){
    backWall({Roast,12,16,215,397},height,.839f);
   }else{
    float t=rng.range(8.f,41.f);
    backWall({type,x,t,u,407},height,rng.range(.78f,1.f));
   }
  }else if(type==Mobile){
   float x=variant==1?139.f:41.f;
   backWall({4,x,14,variant==0?394.f:x+224.f,398},height,.85f);
   if(variant==2&&near){
    // Slatwall panels, suspended packets and a lit accessory header.
    float span=min(2.87f,w*.73f);
    vec3 c=pos(0,1.181f,-depth*.598f);
    m.box(c,r,span,1.895f,.073f,{0xb7bbb8,METAL});
    m.rect(c+n*.044f,r*(span-.071f),Y*1.784f,{0xd7d8d0,SHUTTER},{0,0},{.7f,.76f});
    for(int k=0;k<3;k++){
     float u=rng.range(20.f,83.f);
     auto q=c+Y*((k-1)*.471f);
     photo(m,q+n*.069f,r*(span-.19f),Y*.416f,{4,u,112,u+219,173},.91f);
     m.box(q+n*.104f-Y*.22f,r,span-.082f,.026f,.136f,trim);
    }
    m.rect(c+Y*.837f+n*.062f,r*(span-.061f),Y*.192f,{color.bg,PLAIN,.293f});
    m.text(c+Y*.837f+n*.077f,r,Y,.144f,"手機配件  ACCESSORIES",{color.ink,LABEL,.69f},span-.147f);
   }
  }else if(laundry){
   washerBank(m,p,r,w,height,depth,near,id);
  }else if(type==Bank||type==Office){
   reception(m,p,r,w,height,depth,color,type==Bank,near,side);
  }else if(type==General){
   // A narrow, brand-neutral stock room behind independent display cabinets.
   backWall({4,118,10,337,403},height,.735f);
  }else if(type==Watches){
   backWall({Jewellery,247,6,412,410},height,.84f);
  }else{
   panel(0,height*.5f,-depth,w-.2f,height,{0xb4aba1,STONE,.12f});
   for(float s:{-.305f,.305f}){
    box(w*s,height*.45f,-depth+.05f,w*.34f,height*.9f,.09f,frame);
    panel(w*s,height*.45f,-depth+.107f,w*.33f,height*.87f,{0x384849,GLASS});
   }
  }
  returns(height);
  Paint lamp(cool?0xeaf9ff:0xffe6bc,PLAIN,1.08f);
  box(0,opening-.112f,-.31f,w*.76f,.059f,.115f,lamp);
  if(near)box(0,opening-.103f,-depth*.78f,w*.65f,.052f,.13f,lamp);
  spill();
 }
 void menuLight(float door,float extra){
  // Separate frames for the illuminated specials above open food counters.
  // Leave the entire doorway open and keep all prices inside the display.
  float span=w-.34f,y=door+extra*.5f;
  bool roast=type==Roast;
  Paint board(roast?0x812d22:0xefdeb9,PLAIN,.49f);
  Paint ink(roast?0xffe6a9:0x81251c,LABEL,roast?.73f:.09f);
  box(0,y,-.089f,span+.089f,extra,.154f,frame);
  panel(0,y,.001f,span,extra-.058f,board);
  if(!near)return;
  constexpr const char* tea[]={"奶茶","咖啡","雲吞麵","牛腩麵","魚蛋粉","燒味飯","凍檸茶","牛肉麵"};
  constexpr const char* bbq[]={"燒味飯","叉燒飯","燒鴨飯","燒雞飯"};
  constexpr int prices[]={20,22,38,48,36,45,23,42};
  int count=clamp(int(span/.843f),2,roast?4:7);
  float unit=span/count;
  for(int j=0;j<count;j++){
   int dish=(j+id)%8;
   float x=(j+.5f-.5f*count)*unit;
   bool illustrated=roast?dish%4==0:dish>=2;
   float image=illustrated?min(unit*.387f,extra*.756f):0.f;
   float copyW=unit-image-.089f,c=x+image*.5f;
   string label=roast?bbq[dish%4]:tea[dish];
   float px=x-(unit-image)*.5f+.027f;
   if(!illustrated){
    panel(x,y,.012f,unit-.053f,extra-.117f,{roast?0x952b1bu:0xf8eacbu,PLAIN,.43f});
   }else if(roast||dish==5){
    vec2 origin=vec2(0,1)/3.f;
    m.rect(pos(px,y,.016f),r*image,Y*image,{0xffffff,POSTER,.43f},
           origin+vec2(.337f,.348f)/3.f,origin+vec2(.946f,.946f)/3.f);
   }else if(dish==6){
    m.rect(pos(px,y,.016f),r*image,Y*image,{0xffffff,POSTER,.44f},vec2(.513f,.102f)/3.f,vec2(.952f,.827f)/3.f);
   }else copy(px,y,.016f,image,image,dish==2||dish==4?Crop{Diner,341,157,358,213}:Crop{Diner,361,148,392,218});
   lettering(c,y+extra*.123f,.024f,copyW,extra*.348f,label,ink);
   lettering(c,y-extra*.165f,.024f,copyW,extra*.309f,"$"+to_string(roast?42+(dish%4)*2:prices[dish]),ink);
   if(j)box(x-unit*.5f,y,.019f,.028f,extra-.046f,.042f,trim);
  }
  box(0,door+.026f,.022f,span,.049f,.103f,trim);
 }
 void transom(float door,float extra,RNG& rng){
  bool openMenu=((type==Diner&&meal==Dining::Local)||type==Roast)&&extra>.325f;
  if(openMenu){menuLight(door,extra);return;}
  bool louvers=!gallery&&extra>.57f&&rng.yes(.33f);
  if(louvers){
   m.rect(pos(0,door+extra*.5f,-.037f),r*(w-.23f),Y*extra,{0x635e55,SHUTTER},{0,0},{w*.33f,extra*.5f});
   if(near)for(float y=door+.09f;y<opening;y+=.122f)box(0,y,-.014f,w-.23f,.017f,.065f,trim);
  }else if(gallery||type==Jewellery||type==Watches){
   panel(0,door+extra*.5f,-.037f,w-.23f,extra,{gallery?0x342f2bu:0x552c21u,PLASTER});
   if(near){
    int ribs=clamp(int(w/.244f),8,42);
    for(int j=1;j<ribs;j++){
     float x=(w-.32f)*(float(j)/ribs-.5f);
     panel(x,door+extra*.5f,-.023f,.013f,extra-.106f,trim);
    }
    for(float height:{door+.063f,opening-.066f})box(0,height,.024f,w-.32f,.022f,.041f,trim);
    int lights=clamp(int(w/1.26f),2,8);
    for(int j=0;j<lights;j++){
     float x=w*((j+.5f)/lights-.5f);
     box(x,door-.052f,-.081f,.137f,.061f,.147f,frame);
     m.circle(pos(x,door-.088f,-.081f),X*.057f,Z*.057f,{0xffdfac,PLAIN,1.45f},8);
    }
   }
  }else{
   int panes=max(2,int(round(w/1.26f)));
   vec2 offset=vec2(id%43,(id>>6)%29);
   m.rect(pos(0,door+extra*.5f,-.037f),r*(w-.23f),Y*extra,{0x344c50,TOWER},
          offset,offset+vec2(panes,.63f));
   if(near)for(int i=1;i<panes;i++)box(w*(float(i)/panes-.5f),door+extra*.5f,.012f,.04f,extra,.075f,trim);
  }
  box(0,door,.012f,w-.23f,.067f,.107f,frame);
 }
 void joinery(){
  RNG rng(id+1816);
  bool open=type==Fruit||type==Roast||type==Grocery||type==Pharmacy||meal==Dining::Noodles||
            (type==Diner&&meal==Dining::Local);
  float door=min(opening-.09f,gallery?3.04f:rng.range(2.19f,2.4f)),extra=opening-door;
  if(extra>.16f)transom(door,extra,rng);
  if(!open){
   // Align lift lobbies with the rear doors. In a retail bay the display
   // is on the -side half, leaving the opposite half clear for a door leaf.
   bool centred=type==Lobby||type==Bank||type==Office;
   float span=min(1.18f,w*.5f-.325f);
   float mid=centred?0.f:side*(span*.5f+.052f);
   float z=centred?-.179f:.003f;
   // The existing thin-glass pass batches these in one draw per near wall.
   // Keep the frame, door pulls and displays opaque and at distinct depths.
   if(near)m.pane(pos(0,door*.5f,z),r*(w-.326f),Y*(door-.116f),{0x465b62,47});
   for(float s:{-1.f,1.f}){
    float f=mid+s*span*.5f;
    box(f,door*.5f,z,.063f,door,.091f,frame);
    if(near){
     float j=f-s*.125f;
     box(j,1.08f,z+.1f,.036f,.62f,.04f,trim);
     for(float y:{.796f,1.368f})box(j,y,z+.047f,.039f,.034f,.103f,trim);
    }
   }
   box(mid,.131f,z,span,.135f,.065f,trim);
   box(mid,door-.065f,z,span,.079f,.078f,frame);
   panel(mid,1.355f,z+.015f,span,.042f,{0xd7e2df,GLASS});
   if(near&&type!=Lobby){
    panel(mid,1.548f,z+.012f,.21f,.11f,color.bg);
    lettering(mid,1.548f,z+.024f,.176f,.085f,"推 PUSH",{color.ink,LABEL,.38f});
   }
  }else if(near){
   box(side*(w*.5f-.223f),door*.5f,-.078f,.073f,door,.128f,frame);
   box(0,door-.013f,-.078f,w-.3f,.048f,.094f,trim);
  }
 }
 void tag(float x,float y,float z,const string& s,float a=.21f){
  panel(x,y,z,a,.103f,0xffebad);
  lettering(x,y,z+.009f,a-.023f,.098f,s,{0x6a140e,LABEL,.1f});
 }
 // Stocked racks and coolers. Front, return, shelf trims and protruding cartons
 // have independent depths, a useful cue at the normal glancing street angle.
 void rack(float x,float a){
  RNG rng(id+834);
  bool rx=type==Pharmacy,phone=type==Electronics;
  float full=a;
  a=min(a,phone?1.26f:1.55f);
  x-=side*(full-a)*.5f;
  float z=phone?-.15f:restricted?-.109f:rng.range(-.035f,.17f),ht=min(opening-.32f,rng.range(1.67f,2.08f));
  contact(x,z-.169f,a+.637f,.872f);
  float d=.53f;
  Crop front=rx?Crop{0,29,76,188,336}:phone?Crop{4,17,42,128,395}:Crop{1,153,155,264,279};
  box(x,ht*.5f,z-d*.5f,a,ht,d,frame);
  copy(x,ht*.5f+.04f,z+.009f,a-.093f,ht-.24f,front,.95f);
  box(x,ht-.044f,z-.21f,a+.016f,.103f,.56f,{color.bg,PLAIN,.29f});
  if(phone&&full>1.92f){
   float width=full-a-.035f,q=x+side*(a+width)*.5f;
   box(q,.511f,z-.255f,width,.96f,.398f,frame);
   box(q,1.f,z-.251f,width,.043f,.441f,trim);
   panel(q,.563f,z-.049f,width*.86f,.69f,{color.bg,PLAIN,.31f});
   if(near)for(float s:{-.276f,0.f,.276f}){
    float px=q+s*width;
    box(px,1.103f,z-.201f,.096f,.165f,.04f,trim);
    panel(px,1.108f,z-.17f,.081f,.138f,{0x344e74,GLASS,.25f});
    box(px,1.04f,z-.191f,.088f,.024f,.119f,chrome);
   }
  }
  if(!near)return;
  photo(m,pos(x+side*(a*.5f+.009f),ht*.5f+.04f,z-d*.5f),n*d*side,Y*(ht-.23f),front,.68f);
  int rows=rx?5:phone?4:6;
  for(int k=0;k<rows;k++){
   float y=.15f+k*(ht-.24f)/rows;
   box(x,y,z+.038f,a,.028f,.105f,trim);
   if(k%2==0){
    float px=x+rng.range(-.29f,.29f)*a;
    tag(px,y+.015f,z+.1f,"$"+to_string((phone?110:8)+rng.i(phone?450:34)),.174f);
   }
  }
  if(!rx&&!phone){
   m.pane(pos(x,ht*.5f+.04f,z+.038f),r*(a-.061f),Y*(ht-.207f),{0x365466,47});
   for(float s:{-.27f,0.f,.27f})box(x+a*s,ht*.5f+.036f,z+.065f,.039f,ht-.19f,.065f,trim);
   box(x+a*.04f,ht*.5f,z+.127f,.031f,.46f,.047f,chrome);
  }else{
   // A few offset product facings supply silhouettes instead of an opaque
   // stack of equally sized cubes in front of every business.
   int row=rng.i(3)+1;
   float base=.168f+row*(ht-.24f)/rows;
   for(int j=0;j<4;j++){
    float width=min(.185f,a*.145f),x0=x+(j-1.6f)*width*1.09f;
    float height=rng.range(.144f,.218f),off=rng.range(.094f,.157f);
    box(x0,base+height*.5f,z+off*.5f,width,height,off,rng.yes(.55f)?0xe6e1d1:0x444b4c);
    float u=front.x+rng.range(1.f,front.u-front.x-25.f);
    copy(x0,base+height*.5f,z+off+.006f,width,height,{type,u,99,u+23,128});
   }
  }
 }
 void showcase(float x,float a){
  RNG rng(id+93);
  bool gold=type==Jewellery||type==Watches,meat=type==Roast;
  float z=meat?.057f:rng.range(-.17f,-.05f);
  contact(x,z-.21f,a+.643f,1.036f);
  float top=meat?min(2.05f,opening-.27f):gold?(gallery?1.694f:1.472f):1.55f;
  float sill=meat?.89f:gold?.61f:.42f;
  Paint base=gold?Paint(gallery?0x39312b:0x562b1f,PLASTER):trim;
  box(x,sill*.5f,z-.28f,a,sill,.58f,base);
  box(x,sill+.019f,z-.24f,a+.042f,.047f,.68f,trim);
  box(x,top,z-.271f,a+.033f,.085f,.587f,frame);
  Crop tray=meat?Crop{2,241,60,407,238}:gold?Crop{3,19,90,232,290}:Crop{8,21,159,137,316};
  copy(x,(sill+top)*.5f,z-.273f,a-.05f,top-sill,tray);
  for(float s:{-.48f,.48f})box(x+a*s,(sill+top)*.5f,z,.037f,top-sill,.051f,trim);
  if(!near)return;
  m.pane(pos(x,(sill+top)*.5f,z-.011f),r*(a-.047f),Y*(top-sill),{0x665d46,47});
  box(x,top-.054f,z-.101f,a*.93f,.025f,.061f,{0xffd692,PLAIN,1.32f});
  if(gold){
   box(x,.119f,z+.023f,a,.057f,.036f,trim);
   outline(m,pos(x,sill*.515f,z+.022f),r,a-.133f,sill-.191f,.013f,trim);
   if(w>5.7f&&type==Watches){
    float size=min(.849f,w*.5f-1.715f);
    float q=side*(w*.5f-size*.5f-.217f);
    box(q,1.486f,-.308f,size+.071f,1.28f,.083f,trim);
    m.rect(pos(q,1.486f,-.254f),r*size,Y*1.193f,{0xffffff,POSTER,.43f},
           vec2(1.575f,.026f)/3.f,vec2(1.99f,.729f)/3.f);
    box(q,.456f,-.323f,.072f,.849f,.068f,trim);
   }
  }
  int rows=meat?2:gold?2:3;
  for(int j=0;j<rows;j++){
   float y=sill+.045f+j*(top-sill)/rows;
   box(x,y,z-.131f,a-.024f,.025f,.336f,trim);
   if(meat){
    if(j==0)copy(x,y+.088f,z-.021f,a-.085f,.139f,{2,251,205,407,239});
   }else if(gold&&j==1&&type==Jewellery){
    float height=(top-sill)*.362f;
    int stands=clamp(int(a/.367f),2,6);
    for(int k=0;k<stands;k++){
     float q=x+a*((k+.5f)/stands-.5f)*.909f;
     necklace(m,pos(q,y+.017f,z-.093f),r,min(a*.68f/stands,.256f),height*rng.range(.78f,1.03f),k%3!=1);
    }
   }else{
    // Raised, inclined merchandise trays and a rim on the glass case.
    auto patch=gold?Crop{3,30,247,229,290}:Crop{8,26,253,141,311};
    photo(m,pos(x,y+.075f,z-.133f),r*(a-.087f),Y*.145f-n*.258f,patch);
   }
   if(!gold)tag(x+a*rng.range(-.31f,.31f),y+.038f,z+.048f,"$"+to_string((meat?33:6)+rng.i(12)));
  }
  if(meat){
   box(x,top-.12f,z-.122f,a,.018f,.018f,chrome);
   for(int j=0;j<5;j++)box(x+(j-2)*a*.18f,top-.205f,z-.121f,.012f,.179f,.013f,chrome);
  }
 }
 void produce(float x,float a){
  RNG rng(id+511);
  constexpr Crop fruit[]={{6,27,246,95,297},{6,328,244,406,289},{6,106,223,174,268},
                           {6,47,194,111,225},{6,319,173,375,208},{6,125,262,178,291}};
  constexpr u32 crates[]={0x36594a,0x93492e,0x3d4744,0x857049};
  int count=clamp(int(round(a/.58f)),2,5);
  float unit=(a-.035f)/count;
  box(x,.274f,-.08f,a,.5f,.77f,{0x655245,PLATE});
  for(int k=0;k<3;k++){
   float z=.38f-k*.29f,y=.55f+k*.263f;
   if(!near){
    box(x,y,z-.14f,a,.23f,.32f,0x364638);
    copy(x,y+.094f,z+.026f,a,.23f,rng.pick(fruit));continue;
   }
   for(int j=0;j<count;j++){
    float q=x+(j+.5f-.5f*count)*unit;
    box(q,y-.053f,z-.134f,unit-.012f,.211f,.337f,rng.pick(crates));
    photo(m,pos(q,y+.139f,z-.109f),r*(unit-.032f),Y*.211f-n*.323f,rng.pick(fruit));
    box(q,y+.034f,z+.05f,unit,.034f,.037f,trim);
    if((k+j)%2==1)tag(q,y+.044f,z+.078f,"$"+to_string(10+rng.i(24)));
   }
  }
  if(near){
   // A spun metal pendant over the produce.
   vec3 lamp=pos(x,opening-.45f,-.19f);
   m.bar(lamp,lamp+Y*.42f,.018f,.018f,rubber);
   m.tube(lamp-Y*.095f,lamp+.057f*Y,.153f,.052f,0xb7381e,8,false);
   m.circle(lamp-Y*.096f,X*.149f,Z*.149f,{0xffedb5,PLAIN,1.42f},8);
  }
 }
 void foodCounter(float x,float a){
  bool noodles=meal==Dining::Noodles;
  float z=noodles?-.323f:-.458f;
  contact(x,z,a+.64f,1.061f);
  auto finish=noodles?Paint(0x825640,PLASTER):Paint(color.bg,PLASTER,.12f);
  box(x,.518f,z,a,.966f,.477f,finish);
  box(x,1.027f,z,a+.04f,.074f,.596f,noodles?trim:Paint(0xc3bcae,STONE));
  box(x,.142f,z+.244f,a,.149f,.051f,frame);
  if(!near)return;
  float board=min(opening-.31f,2.14f);
  box(x,board,z,a,.391f,.088f,frame);
  panel(x,board,z+.051f,a-.045f,.344f,{color.bg,PLAIN,.29f});
  for(float s:{-.414f,.414f}){
   auto q=pos(x+s*a,board+.146f,z);
   m.bar(q,at(q,p.y+opening-.044f),.022f,.021f,trim);
  }
  int labels=a<1.23f?1:2;
  for(int j=0;j<labels;j++){
   float q=x+a*((j+.5f)/labels-.5f);
   string s=noodles?(j?"外賣|TAKEAWAY":"堂食|DINE IN"):(j?"取餐|PICK UP":"點餐|ORDER");
   signText(m,pos(q,board,z+.069f),r,a/labels-.11f,.304f,s,{color.ink,LABEL,.619f});
  }
  auto registerBase=pos(x+side*a*.237f,1.13f,z);
  m.box(registerBase,r,.084f,.138f,.091f,frame);
  m.box(registerBase+Y*.114f,r,.279f,.188f,.05f,frame);
  m.rect(registerBase+Y*.114f+n*.029f,r*.253f,Y*.157f,{0x283938,GLASS,.2f});
  float q=x-side*a*.251f;
  if(noodles){
   for(int j=0;j<4;j++){
    auto b=pos(q,1.066f+j*.047f,z+.093f);
    m.tube(b,b+Y*.093f,.066f,.118f,0xe6ddce,10,false);
    m.tube(b+Y*.081f,b+Y*.087f,.112f,.118f,0x293d53,10,false);
   }
   if(a>1.17f)for(int j=0;j<3;j++)
    box(x-side*.057f,1.132f,z+.07f*(j-1),.061f,.134f,.062f,j?0x742316:0xecdcb9);
  }else{
   auto cup=pos(q,1.064f,z+.049f);
   m.tube(cup,cup+Y*.256f,.058f,.079f,0xe7e6db,9,false);
   for(int j=0;j<5;j++){
    auto b=cup+Y*(.164f+j*.019f);
    m.tube(b,b+Y*.009f,.082f,.081f,0xa5947b,9,false);
   }
   if(a>1.16f)for(int j=0;j<3;j++)box(x,1.077f+.019f*j,z,.265f,.015f,.304f,0x372d25);
  }
 }
 void dining(float x,float a){
  if(meal==Dining::Counter||meal==Dining::Noodles){foodCounter(x,a);return;}
  bool tea=meal==Dining::Local&&(id&1)==0;
  bool formal=meal==Dining::Tables;
  float z=meal==Dining::Local?-.576f:-.78f;
  a=min(a,1.32f);
  box(x,.77f,z,a,.063f,.64f,tea?0xd4c9ad:0x855634);
  box(x,.4f,z,.084f,.724f,.096f,frame);
  box(x,.075f,z,.59f,.048f,.434f,trim);
  if(!near)return;
  contact(x,z,a+.397f,1.083f);
  box(x,.742f,z+.318f,a+.012f,.042f,.027f,trim);
  // A low hanging shade over the front table, clear of the upright menu.
  vec3 bulb=pos(x,1.967f,-.446f);
  m.bar(bulb,at(bulb,p.y+opening-.049f),.015f,.015f,rubber);
  m.tube(bulb-Y*.077f,bulb+Y*.099f,.166f,.054f,tea?0xb73521:formal?0x9b7647:0x35544c,12,false);
  m.circle(bulb-Y*.078f,X*.158f,Z*.158f,{0xffebbd,PLAIN,1.37f},12);
  for(float s:{-.29f,.29f}){
   float cx=x+s*a;
   auto seat=pos(cx,.463f,z+.515f);
   contact(cx,z+.515f,.549f,.601f);
   if(tea)m.tube(seat-Y*.04f,seat+Y*.028f,.161f,.152f,0xbb2c1f,10);
   else box(cx,.463f,z+.515f,.31f,.066f,.306f,0x68432b);
   if(!tea){
    box(cx,.687f,z+.645f,.298f,.058f,.043f,frame);
    for(float offset:{-.123f,.123f})box(cx+offset,.58f,z+.645f,.028f,.287f,.036f,frame);
   }
   for(float leg:{-.085f,.085f})for(float off:{-.085f,.085f}){
    auto d=r*leg+n*off;
    m.bar(seat+d-Y*.029f,seat+d*1.35f-Y*.439f,.032f,.033f,tea?Paint(0x9b271c):frame);
   }
   m.box(seat-Y*.251f,r,.223f,.021f,.177f,tea?Paint(0x962424):frame);
   if(formal){
    auto plate=pos(cx,.805f,z+.086f);
    m.tube(plate,plate+Y*.023f,.081f,.114f,0xdedacc,12);
    m.circle(plate+Y*.024f,r*.093f,n*.093f,0xc3bfb0,12);
    box(cx-.024f,.836f,z+.097f,.073f,.012f,.156f,{0xe7dcc4,PLASTER});
    auto water=pos(cx+.098f,.803f,z-.119f);
    m.tube(water,water+Y*.109f,.032f,.037f,{0x879391,GLASS},7,false);
    box(cx+.139f,.809f,z+.079f,.014f,.009f,.208f,trim);
    continue;
   }
   auto cup=pos(cx,.803f,z+.074f);
   m.tube(cup,cup+Y*.098f,.033f,.046f,0xeee9da,8,false);
   m.circle(cup+Y*.099f,X*.037f,Z*.037f,0x643a22,8);
   box(cx-.087f,.808f,z,.014f,.012f,.217f,0x713620);
   box(cx-.11f,.808f,z,.014f,.012f,.217f,0x713620);
  }
  if(tea){
   box(x,.895f,z-.16f,.068f,.19f,.069f,0xaa2f17);
   box(x,.993f,z-.16f,.035f,.023f,.038f,0xe9c384);
   box(x-.104f,.878f,z-.16f,.061f,.15f,.063f,0x41231d);
   box(x+.131f,.862f,z-.16f,.169f,.118f,.119f,0xccc6a9);
   panel(x+.131f,.941f,z-.161f,.103f,.07f,0xf0f0e2);
  }
  if(formal){
   // A narrow wall-mounted lamp on the timber reveal. No invented menu
   // or food price is attributed to an unknown restaurant cuisine.
   float q=side*(w*.5f-.31f);
   box(q,1.486f,-.163f,.147f,.532f,.112f,frame);
   panel(q,1.486f,-.101f,.116f,.471f,{0xffdca3,PLAIN,1.09f});
   return;
  }
  // Standing menu on the opposite reveal, clear of the entrance.
  float q=side*(w*.5f-.533f),y=1.372f;
  box(q,y,.074f,.574f,.87f,.091f,frame);
  panel(q,y,.125f,.523f,.815f,tea?0xf0dfbb:0x1d2828);
  Paint ink(tea?0x592015:0xf9eac5,LABEL,.18f);
  lettering(q,y+.318f,.134f,.435f,.116f,type==Diner?"餐牌":"MENU",ink);
  constexpr const char* menu[]={"奶茶  $20","咖啡  $22","雲吞麵  $38","牛腩麵  $48",
                              "魚蛋粉  $36","燒味飯  $45","凍檸茶  $23","牛肉麵  $42"};
  constexpr const char* coffee[]={"Espresso   28","Latte   36","Mocha   38","Tea   26"};
  for(int j=0;j<4;j++)lettering(q,y+.137f-j*.122f,.134f,.432f,.09f,type==Diner?menu[(j+id+4)%8]:coffee[j],ink);
  for(float s:{-.227f,.227f})box(q+s,.521f,.077f,.036f,.967f,.044f,frame);
 }
 void garments(float x,float a){
  RNG rng(id+5329);
  constexpr u32 cloth[]={0xe2ddd1,0x815b55,0x374051,0x272124,0xb4a399,0x6a7260,0x9ca5a5};
  float z=-.384f;
  a=min(a,1.75f);
  contact(x,z,a+.58f,1.083f);
  for(float s:{-.48f,.48f})box(x+a*s,.932f,z,.03f,1.74f,.03f,trim);
  box(x,1.8f,z,a,.038f,.04f,trim);
  box(x,.115f,z,a+.02f,.145f,.5f,{0xd9d3c4,STONE});
  int count=clamp(int(a/.22f),3,8);
  for(int j=0;j<count;j++){
   float cx=x+(j+.5f-count*.5f)*a/count,z0=z+rng.range(-.037f,.043f);
   float len=rng.range(.594f,1.139f);
   vec3 top=pos(cx,1.665f,z0),u=unit(r*rng.range(.28f,.61f)+n*.896f);
   vec3 hem=top-Y*len+n*.04f;
   auto tint=rgb(rng.pick(cloth));
   if(near){
    m.bar(top,top+Y*.131f-n*(z0-z),.014f,.014f,trim);
    auto cut=len>.841f?frontage::Cut::Dress:frontage::Cut::Shirt;
    frontage::garment(m,top,hem,u,.446f,tint,cut,cut==frontage::Cut::Dress?rng.i(4):-1);
   }else m.quad(hem-u*.176f,hem+u*.181f,top+u*.128f,top-u*.128f,tint);
  }
 }
 void merchandise(float x,float a){
  RNG rng(id+811);
  if(laundry){
   a=min(a,1.31f);
   float z=-.247f;
   contact(x,z,a+.54f,.846f);
   box(x,.518f,z,a,.915f,.387f,{0xe2dfd1,STONE});
   box(x,.986f,z,a+.041f,.058f,.442f,trim);
   panel(x,.536f,z+.206f,a-.081f,.264f,{color.bg,PLAIN,.18f});
   lettering(x,.536f,z+.216f,a-.13f,.176f,"洗衣",{color.ink,LABEL,.53f});
   if(near){
    for(int j=0;j<3;j++)
     box(x-side*a*.187f,1.051f+j*.059f,z,.341f,.062f,.297f,j==1?0x99a2ae:0xd9d8cb);
    box(x+side*a*.292f,1.084f,z,.137f,.144f,.186f,frame);
    panel(x+side*a*.292f,1.094f,z+.098f,.104f,.072f,{0x63aa9c,PLAIN,.926f});
   }
   return;
  }
  a=min(a,1.55f);
  float z=-.21f,top=min(2.07f,opening-.18f);
  box(x,.246f,z,a,.412f,.517f,frame);
  box(x,top,z,a,.117f,.519f,{color.bg,PLAIN,.36f});
  for(float s:{-.48f,.48f})box(x+a*s,top*.5f,z+.244f,.038f,top,.046f,trim);
  constexpr u32 pack[]={0x445667,0xd7ae76,0xd5cfb6,0xb05d43,0x537671,0x935e6e};
  for(int j=0;j<4;j++){
   float y=.435f+j*(top-.415f)/4;
   box(x,y,z,a,.033f,.512f,trim);
   auto tint=rng.pick(pack);
   if(!near){
    panel(x,y+.144f,z+.144f,a*.947f,.224f,tint);
    continue;
   }
   copy(x,y+.195f,z-.07f,a*.947f,.347f,{4,35,83,147,156},.72f);
   int count=5;
   for(int k=0;k<count;k++){
    float q=x+a*((k+.5f)/count-.5f),width=a/count*.82f,height=rng.range(.167f,.288f);
    box(q,y+height*.5f+.017f,z+.03f,width,height,.256f,k%3?tint:rng.pick(pack));
    float left=rng.range(19.f,119.f);
    copy(q,y+height*.5f+.017f,z+.168f,width*.961f,height*.89f,{4,left,73+j*42.f,left+27.f,107+j*42.f},.94f);
    if(k==1||k==4)tag(q,y,z+.277f,"$"+to_string(29+rng.i(68)),.132f);
   }
  }
 }
 void mobile(float x,float a){
  RNG rng(id+314);
  float z=-.353f;
  bool island=variant==0;
  a=min(a,1.976f);
  contact(x,z,a+.583f,.998f);
  // Phone display with security stems, a backlit campaign panel and plinth.
  box(x,.548f,z,a,.995f,.518f,0xb5b7b2);
  box(x,.134f,z,a+.015f,.186f,.526f,frame);
  box(x,1.06f,z,a+.069f,.069f,.633f,{0xe1e0d9,STONE,.26f});
  panel(x,.602f,z+.27f,a-.107f,.63f,{color.bg,PLAIN,.36f});
  float px=x-side*(a*.5f-.332f);
  bool poster=variant==1&&a>1.17f;
  if(poster)m.image(pos(px,.601f,z+.284f),r*.512f,Y*.562f,POSTER,5,3,.43f);
  float tx=x+(poster?side*.268f:0.f),space=a-(poster?.742f:.16f);
  lettering(tx,.695f,z+.289f,space,.239f,variant==0?"5G":variant==1?"5G  |  LTE":"客戶服務",{color.ink,LABEL,.63f});
  lettering(tx,.478f,z+.289f,space,.119f,variant==2?"SERVICE":"流動通訊",{color.ink,LABEL,.51f});
  if(!near)return;
  int phones=clamp(int(a/.31f),3,6);
  for(int j=0;j<phones;j++){
   float q=x+a*((j+.5f)/phones-.5f);
   float height=rng.range(.134f,.176f);
   box(q,1.138f,z,.041f,.097f,.061f,trim);
   auto up=Y*height-n*.034f,across=r*.086f;
   vec3 c=pos(q,1.209f,z+.042f);
   m.box3(c,across,up,n*.013f,frame);
   m.rect(c+n*.009f,across*.9f,up*.86f,{0xffffff,POSTER,.51f},
          (vec2(2,1)+vec2(.781f,.092f))/3.f,(vec2(2,1)+vec2(.94f,.712f))/3.f);
   m.rect(pos(q,1.123f,z+.179f),r*.118f,Y*.078f-n*.054f,0xeee9df);
  }
  if(variant==1){
   box(x,1.583f,z-.214f,a,.957f,.091f,frame);
   copy(x,1.578f,z-.153f,a-.042f,.86f,{4,39,99,125,232});
  }else if(island){
   float q=-x;
   box(q,1.412f,-.811f,.74f,1.07f,.115f,frame);
   box(q,.482f,-.812f,.057f,.878f,.053f,trim);
   m.image(pos(q,1.413f,-.743f),r*.684f,Y*1.01f,POSTER,5,3,.49f);
  }
  box(x,.98f,z+.273f,a,.029f,.054f,{0xe1efff,PLAIN,.956f});
 }
 void finishSamples(float x,float a){
  RNG rng(id+1154);
  constexpr u32 stone[]={0xc6c0b7,0x75908b,0x695b54,0xc0ad93,0xe6e1d9,0x6b7678};
  int count=near?5:3;
  float width=min(a*.57f,1.f);
  box(x,.187f,-.46f,a+.018f,.258f,1.05f,frame);
  for(int j=0;j<count;j++){
   float f=float(j)/(count-1),q=x+side*(a-width)*(.5f-f),z=-.866f+f*.789f;
   float height=rng.range(1.09f,1.72f);
   box(q,.31f+height*.5f,z,width,height,.075f,trim);
   m.rect(pos(q,.31f+height*.5f,z+.047f),r*(width-.043f),Y*(height-.059f),
          {rng.pick(stone),j%3==0?STONE:j%3==1?TERRAZZO:FACADE,.15f},{0,0},{width*.61f,height*.61f});
   if(near)panel(q+side*(width*.5f-.121f),.2f+height,z+.055f,.151f,.08f,0xe9e5d4);
  }
 }
 void exchange(float x,float a){
  a=min(a,1.934f);
  box(x,.547f,-.36f,a,1.012f,.51f,frame);
  box(x,1.077f,-.329f,a+.047f,.074f,.683f,chrome);
  box(x,1.624f,-.34f,a,.983f,.078f,{0x2d443d,GLASS});
  for(float s:{-.47f,.47f})box(x+a*s,1.608f,-.271f,.047f,1.027f,.067f,trim);
  box(x,1.196f,-.242f,a*.35f,.159f,.15f,rubber);
  if(!near)return;
  float q=-x;
  box(q,1.462f,-.011f,.696f,1.217f,.133f,trim);
  panel(q,1.462f,.068f,.647f,1.154f,0x12171a);
  lettering(q,1.935f,.079f,.593f,.112f,"找換 EXCHANGE",{0xffe6a4,LABEL,1.f});
  constexpr const char* symbols[]={"USD","CNY","JPY","EUR","GBP"};
  for(int j=0;j<5;j++){
   float y=1.727f-j*.169f;
   lettering(q-.157f,y,.081f,.195f,.105f,symbols[j],{0xffb257,LABEL,1.f});
   panel(q+.119f,y,.079f,.236f,.019f,{j%2?0xe3ae59u:0x68b879u,PLAIN,.72f});
  }
  box(q,.446f,-.016f,.079f,.844f,.089f,trim);
 }
 void lobby(){
  bool atm=type==Bank;
  float x=-side*w*.285f;
  if(type==Lobby){
   // Stainless lift doors with recessed centre seam and call station.
   float a=min(1.47f,w*.46f),z=-depth+.139f;
   box(0,1.115f,z,a+.16f,2.18f,.18f,frame);
   for(float s:{-.25f,.25f})box(a*s,1.062f,z+.089f,a*.5f-.023f,2.015f,.075f,trim);
   panel(0,2.136f,z+.114f,.253f,.095f,rubber);
   lettering(0,2.136f,z+.122f,.197f,.084f,"G",{0xff995d,LABEL,1.f});
   box(a*.5f+.149f,1.125f,z,.118f,.316f,.089f,trim);
   if(near){
    m.circle(pos(a*.5f+.149f,1.125f,z+.054f),r*.025f,Y*.025f,{0xf9d29b,PLAIN,.85f},8);
    box(x,1.383f,-.381f,min(w*.24f,1.086f),1.266f,.174f,frame);
    for(int k=0;k<7;k++){
     panel(x,1.83f-k*.153f,-.28f,min(w*.22f,.98f),.135f,trim);
     panel(x,1.86f-k*.153f,-.268f,.287f,.025f,rubber);
    }
   }
  }else if(atm){
   float a=min(.925f,w*.299f);
   contact(x,-.455f,a+.561f,1.179f);
   box(x,1.f,-.531f,a,1.937f,.713f,frame);
   box(x,1.236f,-.152f,a-.055f,.796f,.106f,trim);
   panel(x,1.34f,-.085f,a*.597f,.383f,0x141b24);
   panel(x,1.34f,-.074f,a*.54f,.339f,{0x286195,PLAIN,.76f});
   box(x,.959f,-.089f,a*.71f,.082f,.275f,trim);
   box(x,.826f,-.141f,.373f,.05f,.093f,rubber);
   panel(x,1.829f,-.155f,a-.047f,.247f,{color.bg,PLAIN,.37f});
   lettering(x,1.829f,-.139f,a*.8f,.207f,"ATM",{color.ink,LABEL,.99f});
   if(near){
    lettering(x,1.406f,-.06f,a*.472f,.096f,"歡迎光臨",{0xd5e7ee,LABEL,.83f});
    for(float s:{-.113f,.113f}){
     panel(x+s*a,1.286f,-.059f,a*.196f,.077f,{0x193e59,PLAIN,.48f});
     lettering(x+s*a,1.286f,-.053f,a*.183f,.061f,s>0?"提款":"存款",{0xc4e4f2,LABEL,.78f});
    }
    box(x+a*.211f,1.09f,-.071f,.151f,.065f,.068f,rubber);
    panel(x+a*.211f,1.094f,-.029f,.105f,.017f,{0x62cc84,PLAIN,1.08f});
    panel(x,.827f,-.091f,.319f,.014f,{0x506769,METAL});
    for(float s:{-.414f,.414f})box(x+a*s,1.282f,-.021f,.043f,.643f,.214f,trim);
    if(w>3.8f&&(name.find("HSBC")!=string::npos||name.find("滙豐")!=string::npos)){
     float q=side*(w*.5f-.686f);
     box(q,1.368f,-.251f,.872f,1.059f,.114f,frame);
     box(q,.466f,-.251f,.093f,.803f,.104f,trim);
     m.image(pos(q,1.368f,-.187f),r*.817f,Y*.988f,POSTER,6,3,.461f);
    }
   }
  }else if(type==Office){
   if(near&&w>3.7f){
    // Two waiting chairs against the return, leaving the door clear.
    for(float dx:{-.218f,.218f}){
     auto q=x+dx;
     box(q,.498f,-.433f,.393f,.082f,.397f,frame);
     box(q,.729f,-.613f,.393f,.4f,.063f,frame);
     for(float offset:{-.152f,.152f})box(q+offset,.249f,-.433f,.041f,.418f,.271f,trim);
    }
   }
  }else{
   // Neutral service desk for trades with no matching atlas cell.
   box(x,.581f,-.578f,w*.338f,1.07f,.604f,{0x918574,STONE});
   box(x,1.136f,-.578f,w*.352f,.062f,.69f,trim);
   box(x,1.319f,-.571f,.418f,.296f,.065f,frame);
   box(x,1.208f,-.566f,.058f,.185f,.175f,frame);
  }
 }
 void display(){
  RNG rng(id+86);
  float a=clamp(w*rng.range(.346f,.462f),.8f,min(w*.5f-.279f,2.58f));
  float x=-side*(w*.5f-a*.5f-.217f);
  switch(type){
   case Pharmacy:case Grocery:case Electronics:rack(x,a);break;
   case Roast:case Jewellery:case Watches:case Bakery:showcase(x,a);break;
   case Fruit:
    if(restricted)p-=n*.331f;
    produce(x,a);
    if(restricted)p+=n*.331f;
    break;
   case Diner:case Cafe:dining(x,a);break;
   case Fashion:garments(x,a);break;
   case Mobile:mobile(x,a);break;
   case Finishes:finishSamples(x,a);break;
   case Exchange:exchange(x,a);break;
   case General:merchandise(x,a);break;
   default:lobby();break;
  }
  if(!near)return;
  int poster=type==Pharmacy||type==Beauty?4:type==Electronics?5:type==Watches?1:
             type==Roast?3:type==Grocery?rng.pick(std::array<int,2>{0,7}):-1;
  if(poster>=0&&rng.yes(.62f)){
   float px=side*(w*.5f-.396f),q=min(w*.159f,.52f);
   box(px,1.568f,.023f,q+.049f,q+.049f,.059f,frame);
   m.image(pos(px,1.568f,.062f),r*q,Y*q,POSTER,poster,3,.32f);
   box(px,1.34f,-.066f,.034f,2.52f,.055f,trim);
  }
 }
 void build(bool project){
  fascia(project);
  if(entrance){
   // Keep the label, but leave the surveyed cut and its landing free of
   // shop furniture. The exterior mask trims the flush infill at the portal.
   m.rect(pos(0,opening*.5f,-.044f),r*w,Y*opening,{0x777e78,SHUTTER},{0,0},{w*.34f,opening*.41f});
   return;
  }
  shell();
  if(closed){gate();return;}
  interior();canopy();joinery();
  display();
 }
};
} // namespace retail

void store(Mesh& m,vec3 base,vec3 r,float w,float h,int type,string name,u32 id,int lod,bool project){
 if(w<2.4f||h<2.86f)return;
 retail::Shopfront front(m,base,r,w,h,type,name,id,lod);
 if(!name.empty())front.identify(true);
 if(lod==0)front.fascia(project);else front.build(project);
}
