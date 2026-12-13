#pragma once
#include "shop_signs.hpp"

namespace retail {
// Coordinates in the 3x3 shop atlas, relative to a single 418 px square.
// A crop is mounted on the front, side or inclined top of a physical fixture.
struct Crop {int cell; float x,y,u,v;};
void photo(Mesh& m,vec3 p,vec3 across,vec3 up,Crop c,float gain=1.f){
 vec2 cell(c.cell%3,c.cell/3);
 m.rect(p,across,up,{vec3(gain),SHOP,.48f},(cell+vec2(c.x,c.y)/418.f)/3.f,(cell+vec2(c.u,c.v)/418.f)/3.f);
}

struct Shopfront {
 Mesh& m;vec3 p,r,n;float w,h;int type;string name;u32 id;bool near;
 float depth,cap,opening,side;SignColors color;bool closed,gallery=false;
 Paint trim,frame;
 Shopfront(Mesh& mesh,vec3 base,vec3 axis,float width,float height,int kind,
            const string& label,u32 key,int lod):
   m(mesh),p(base),r(axis),n(out(axis)),w(width),h(height),type(clamp(kind,0,Kinds-1)),name(label),id(key),near(lod>=2){
  RNG rng(id+2743);
  if(name.empty()&&type<=Bakery)name=inventedShop(rng,type);
  color=scheme(type,name,rng);
  depth=clamp(w*.39f,1.08f,1.66f);
  cap=clamp(h*rng.range(.205f,.313f),.61f,min(1.37f,h-2.23f));
  opening=h-cap;
  side=rng.yes(.5f)?-1.f:1.f;
  closed=type==Workshop||(type<=Bakery&&rng.yes(.068f));
  if(type==Grocery&&(name.find("7-")!=string::npos||name.find("Circle K")!=string::npos))closed=false;
  trim=Paint(type==Jewellery||type==Watches?0xc2a16a:type==Diner||type==Roast?0xb8b8ac:0x9ca5a3,METAL);
  frame=Paint(type==Jewellery||type==Bakery||type==Cafe?0x4e3124:type==Fashion||type==Lobby?0x242528:0x454947,METAL);
 }
 vec3 pos(float x,float y,float z)const{return p+r*x+Y*y+n*z;}
 void box(float x,float y,float z,float a,float b,float d,Paint mat){
  m.box(pos(x,y,z),r,a,b,d,mat);
 }
 void panel(float x,float y,float z,float a,float b,Paint mat){
  m.rect(pos(x,y,z),r*a,Y*b,mat);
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
  float radius=min(.406f,cap*.419f);
  vec3 c=pos(side*(w*.5f-.316f),h-cap*.39f,.845f+radius);
  m.bar(c-n*radius,c-n*(radius+.872f),.055f,.054f,trim);
  m.bar(c-n*(radius+.73f)+Y*.233f,c-n*radius,.023f,.025f,frame);
  m.tube(c-r*.087f,c+r*.087f,radius,radius,frame,16,false);
  auto uv=db.glyphs.at(glyphs.front()).uv;
  for(float s:{-1.f,1.f}){
   vec3 b=c+r*s*.09f,across=-n*s;
   m.circle(b,across*radius,Y*radius,{color.ink,PLAIN,.84f},16);
   m.circle(b+r*s*.008f,across*radius*.911f,Y*radius*.911f,{color.bg,PLAIN,.53f},16);
   m.rect(b+r*s*.02f,across*radius*1.37f,Y*radius*1.37f,{color.ink,LABEL,1.f},uv,uv+db.glyphSize);
  }
 }
 void fascia(bool project){
  RNG rng(id+7823);
  float z=rng.range(.23f,.405f),y=h-cap*.5f;
  bool light=pale(color.bg),plain=gallery||type==Lobby||type==Fashion||type==Jewellery||type==Watches||type==Cafe;
  float lit=closed?.04f:plain?.09f:light?.26f:rng.range(.24f,.56f);
  float glow=closed?.14f:light?.13f:rng.range(.76f,1.17f);
  float a=w-.14f,b=cap-.1f;
  box(0,y,z*.45f,w-.024f,cap,z*1.1f,frame);
  panel(0,y,z+.012f,a,b,{color.bg,PLAIN,lit});
  bool inlay=!plain&&rng.yes(.42f);
  if(inlay)outline(m,pos(0,y,z+.021f),r,a-.061f,b-.053f,.017f,{color.ink,PLAIN,glow*.62f});
  bool badge=!gallery&&(type==Pharmacy||(!plain&&rng.yes(.36f)))&&w>3.32f;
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
  float textW=a-2*offset-.25f,textH=b*(inlay?.85f:.94f);
  vec3 center=pos(offset,y,z+.051f);
  if(near&&(plain||light))signText(m,center-r*.013f-Y*.021f-n*.021f,r,textW,textH,name,{0x211c18,LABEL});
  signText(m,center,r,textW,textH,name,{color.ink,LABEL,glow});
  if(near){
   box(0,h-.024f,z*.5f,w-.03f,.043f,z+.09f,trim);
   box(0,opening+.021f,z*.5f,w-.04f,.035f,z+.035f,trim);
   if(!plain&&!closed&&rng.yes(.36f)){
    // Projected sign lamps on stems, including the reflector and lit diffuser.
    for(float s:{-.32f,.32f}){
     vec3 q=pos(s*w,h-.05f,z+.25f);
     m.bar(q,q-n*.29f,.026f,.027f,frame);
     m.box(q,r,.31f,.078f,.14f,frame);
     m.box(q-Y*.045f,r,.254f,.02f,.106f,{0xffedcb,PLAIN,1.26f});
    }
   }
  }
  if(gallery){
   for(float s:{-.5f,.5f}){
    float x=(w-.243f)*s;
    box(x,h*.5f,.154f,.239f,h,.431f,{0xb7ae9d,STONE});
    box(x,.214f,.188f,.249f,.416f,.428f,frame);
    if(near)for(float k:{-.077f,.077f})box(x+k,h*.5f,.381f,.017f,h,.026f,trim);
   }
   box(0,h-.065f,.376f,w,.126f,.261f,trim);
   box(0,opening-.066f,.161f,w-.448f,.091f,.538f,frame);
   if(near)box(0,opening-.115f,.339f,w-.61f,.026f,.066f,{0xffedcd,PLAIN,1.31f});
   return;
  }
  if(!project&&!closed&&w>3.43f&&id%5==1&&!plain)roundel();
  if(project&&w>2.7f&&!name.empty()){
   blade(m,pos(side*w*.365f,h+rng.range(.29f,1.39f),0),r,name,color,id+8321);
  }
 }
 void canopy(){
  RNG rng(id+4427);
  bool food=type==Diner||type==Fruit||type==Roast||type==Bakery;
  if(gallery||closed||opening<2.6f||!rng.yes(food?.63f:type==Grocery?.39f:.14f))return;
  float reach=rng.range(.74f,1.49f);
  vec3 o=pos(0,opening+.043f,.07f),d=n*reach-Y*min(.43f,opening-2.43f);
  bool stripe=food&&rng.yes(.5f);
  int count=stripe?int(w/.27f)|1:1;
  u32 tint=rng.yes(.59f)&&!pale(color.bg)?color.bg:rng.pick(std::array<u32,5>{0x28514a,0x96402d,0x35485c,0x705942,0x842d2f});
  for(int j=0;j<count;j++){
   vec3 c=o+r*w*((j+.5f)/count-.5f);
   Paint paint(j%2?0xddd0b6:tint);
   m.rect(c+d*.5f,r*(w/count+.002f),d,paint);
   m.rect(c+d-Y*.09f,r*(w/count+.002f),Y*.18f,paint);
  }
  m.box(o+d+Y*.006f,r,w,.036f,.039f,trim);
  m.rect(o+d-Y*.16f+n*.006f,r*w,Y*.022f,0xdbc69e);
  if(!near)return;
  for(float j:{-.462f,.462f}){
   vec3 q=o+r*w*j;
   m.bar(q-Y*.63f,q+d,.029f,.034f,trim);
   m.bar(q,q+d,.034f,.038f,frame);
   m.tri(q,q+d,q-Y*.33f,tint);
  }
 }
 void gate(){
  RNG rng(id+946);
  constexpr u32 gates[]={0xabb9b8,0x656e70,0xb4aea0,0x88918e,0x647f7b,0x8e8f91};
  m.rect(pos(0,opening*.5f,-.032f),r*(w-.2f),Y*opening,{rng.pick(gates),SHUTTER},{0,0},{w*.34f,opening*.41f});
  box(0,.097f,0,w-.22f,.13f,.106f,frame);
  if(near){
   for(float s:{-.46f,.46f})box(w*s,opening*.5f,.024f,.062f,opening,.122f,trim);
   for(float y=.31f;y<opening;y+=.33f)box(0,y,-.021f,w-.27f,.019f,.027f,trim);
   for(float s:{-.28f,.28f}){
    box(s*w,.25f,.003f,.18f,.077f,.065f,frame);
    box(s*w,.25f,.047f,.144f,.032f,.037f,trim);
   }
   box(.0f,.17f,.044f,.105f,.205f,.042f,trim);
   box(.0f,.14f,.095f,.074f,.082f,.067f,frame);
  }
 }
 void shell(){
  float y=opening*.5f;
  box(0,.005f,-depth*.47f,w,.092f,depth+.2f,{0xb9b4a7,STONE});
  box(0,opening-.038f,-depth*.5f,w,.076f,depth+.05f,{0xcac6b9,PLASTER});
  // Sleeve both reveals. The shop is cut into the building, not a decal.
  for(float s:{-1.f,1.f}){
   float x=s*(w*.5f-.082f);
   box(x,y,-depth*.5f,.162f,opening,depth+.09f,{0xc4c5ba,FACADE});
   box(x,y,.056f,.147f,opening,.142f,trim);
   if(near){
    panel(x,y,.133f,.067f,opening,frame);
    box(x,.21f,.064f,.17f,.36f,.17f,frame);
    box(x,opening-.11f,.058f,.173f,.17f,.17f,frame);
   }
  }
 }
 void backWall(Crop image,float height,float gain){
  // Wide bays use separate stock returns instead of stretching a square
  // photograph across a double frontage.
  float a=min(w-.21f,height*1.41f);
  float wing=(w-.21f-a)*.5f;
  if(wing<.23f){
   copy(0,height*.5f,-depth,w-.21f,height,image,gain);
   return;
  }
  copy(0,height*.5f,-depth,a,height,image,gain);
  for(float s:{-.5f,.5f}){
   float x=(a+wing)*s;
   Crop section=image;
   float strip=(image.u-image.x)*clamp(wing/a,.21f,.54f);
   if(s<0)section.u=image.x+strip;else section.x=image.u-strip;
   copy(x,height*.5f,-depth+.042f,wing+.014f,height,section,gain*.82f);
   box(a*s,height*.5f,-depth+.043f,.074f,height,.176f,frame);
  }
 }
 void returns(float height){
  if(!near)return;
  // Shelving follows the side walls. Seen obliquely, the stocked return and
  // the free-standing case occlude each other as the camera moves.
  constexpr Crop stock[]={{0,34,81,184,334},{1,24,85,130,332},{2,242,62,407,238},
   {3,19,90,232,290},{4,17,42,128,395},{5,40,67,118,205},
   {6,306,105,407,290},{7,321,58,404,280},{8,21,159,137,316}};
  if(type<=Bakery||type==Mobile){
   int cell=type==Mobile?int(Electronics):type;
   float extent=depth*.772f;
   float sideHeight=min(height*.69f,1.76f);
   float center=.38f+sideHeight*.5f;
   if(type==Roast||type==Diner){
    cell=Diner;
    sideHeight=min(.77f,height*.34f);
    center=1.547f;
   }
   vec3 q=pos(side*(w*.5f-.209f),center,-depth*.54f);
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
 void interior(){
  RNG rng(id+912);
  float height=opening-.085f;
  bool cool=type==Mobile||type==Grocery||type==Pharmacy||type==Electronics||type==Bank||type==Office;
  if(type<=Bakery){
   // Crop the rear plate behind the physical stock rather than duplicating
   // the entire photographed shopfront (including another counter/sign).
   float x=rng.range(7.f,57.f),u=rng.range(365.f,411.f);
   if(type==Jewellery)x=119;
   if(type==Roast)u=308;
   if(type==Electronics)x=68;
   if(type==Diner&&(id&1)){
    backWall({Roast,12,16,215,397},height,.84f);
   }else{
    float t=rng.range(8.f,41.f);
    backWall({type,x,t,u,407},height,rng.range(.78f,1.f));
   }
  }else if(type==Cafe){
   backWall({Roast,20,16,211,397},height,.76f);
  }else if(type==Mobile){
   backWall({4,76,15,374,396},height,.76f);
  }else if(type==General){
   // A narrow, brand-neutral stock room behind independent display cabinets.
   backWall({4,142,10,295,403},height,.64f);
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
  vec3 warmth=cool?vec3(.69f,.84f,1.f):vec3(1,.71,.43);
  m.light(pos(0,min(2.42f,opening-.25f),.36f),warmth*1.06f+rgb(color.bg)*.27f,5.75f);
 }
 void joinery(){
  RNG rng(id+1816);
  bool open=type==Fruit||type==Roast||type==Grocery||type==Diner||type==Pharmacy;
  float door=min(opening-.09f,rng.range(2.19f,2.4f)),extra=opening-door;
  if(extra>.16f){
   // Upper lights are reflective. Below the transom the opening is real.
   bool louvers=!gallery&&extra>.57f&&rng.yes(.33f);
   if(louvers){
    m.rect(pos(0,door+extra*.5f,-.037f),r*(w-.23f),Y*extra,{0x635e55,SHUTTER},{0,0},{w*.33f,extra*.5f});
    if(near)for(float y=door+.09f;y<opening;y+=.122f)box(0,y,-.014f,w-.23f,.017f,.065f,trim);
   }else panel(0,door+extra*.5f,-.037f,w-.23f,extra,{0x384646,GLASS});
   box(0,door,.012f,w-.23f,.067f,.107f,frame);
   if(near){
    int panes=max(2,int(round(w/1.26f)));
    for(int i=1;i<panes;i++)box(w*(float(i)/panes-.5f),door+extra*.5f,.012f,.04f,extra,.075f,trim);
   }
  }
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
  float z=phone?-.15f:rng.range(-.035f,.17f),ht=min(opening-.32f,rng.range(1.67f,2.08f));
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
  float top=meat?min(2.05f,opening-.27f):gold?1.37f:1.55f;
  float sill=meat?.89f:gold?.61f:.42f;
  Paint base=gold?Paint(0x562b1f):trim;
  box(x,sill*.5f,z-.28f,a,sill,.58f,base);
  box(x,sill+.019f,z-.24f,a+.042f,.047f,.68f,trim);
  box(x,top,z-.271f,a+.033f,.085f,.587f,frame);
  Crop tray=meat?Crop{2,241,60,407,238}:gold?Crop{3,19,90,232,290}:Crop{8,21,159,137,316};
  copy(x,(sill+top)*.5f,z-.273f,a-.05f,top-sill,tray);
  for(float s:{-.48f,.48f})box(x+a*s,(sill+top)*.5f,z,.037f,top-sill,.051f,trim);
  if(!near)return;
  m.pane(pos(x,(sill+top)*.5f,z-.011f),r*(a-.047f),Y*(top-sill),{0x665d46,47});
  box(x,top-.054f,z-.101f,a*.93f,.025f,.061f,{0xffd692,PLAIN,1.32f});
  int rows=meat?2:gold?2:3;
  for(int j=0;j<rows;j++){
   float y=sill+.045f+j*(top-sill)/rows;
   box(x,y,z-.131f,a-.024f,.025f,.336f,trim);
   if(meat){
    if(j==0)copy(x,y+.088f,z-.021f,a-.085f,.139f,{2,251,205,407,239});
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
 void dining(float x,float a){
  bool tea=type==Diner&&(id&1)==0;
  float z=type==Cafe?-.824f:-.6f;
  a=min(a,1.32f);
  box(x,.77f,z,a,.063f,.64f,tea?0xd4c9ad:0x855634);
  box(x,.4f,z,.084f,.724f,.096f,frame);
  box(x,.093f,z,.59f,.04f,.434f,trim);
  if(!near)return;
  for(float s:{-.29f,.29f}){
   float cx=x+s*a;
   box(cx,.463f,z+.515f,.31f,.066f,.306f,tea?0xad2720:0x68432b);
   if(!tea){
    box(cx,.687f,z+.645f,.298f,.058f,.043f,frame);
    for(float s:{-.123f,.123f})box(cx+s,.58f,z+.645f,.028f,.287f,.036f,frame);
   }
   for(float leg:{-.117f,.117f})box(cx+leg,.246f,z+.515f,.036f,.394f,.21f,frame);
   box(cx,.85f,z,.063f,.115f,.069f,0xf2eee3);
  }
  if(tea){
   box(x,.895f,z-.16f,.068f,.19f,.069f,0xaa2f17);
   box(x,.993f,z-.16f,.035f,.023f,.038f,0xe9c384);
   box(x-.104f,.878f,z-.16f,.061f,.15f,.063f,0x41231d);
  }
  // Standing menu on the opposite reveal, clear of the entrance.
  float q=side*(w*.5f-.533f),y=1.372f;
  box(q,y,.074f,.574f,.87f,.091f,frame);
  panel(q,y,.125f,.523f,.815f,tea?0xf0dfbb:0x1d2828);
  Paint ink(tea?0x592015:0xf9eac5,LABEL,.18f);
  lettering(q,y+.318f,.134f,.435f,.116f,type==Diner?"餐牌":"MENU",ink);
  constexpr const char* menu[]={"奶茶  $20","咖啡  $22","雲吞麵  $38","牛腩麵  $48",
                              "魚蛋粉  $36","燒味飯  $45","凍奶茶  $23","牛肉麵  $42"};
  constexpr const char* coffee[]={"Espresso   28","Latte   36","Mocha   38","Tea   26"};
  for(int j=0;j<4;j++)lettering(q,y+.137f-j*.122f,.134f,.432f,.09f,type==Diner?menu[(j+id)%8]:coffee[j],ink);
  for(float s:{-.227f,.227f})box(q+s,.521f,.077f,.036f,.967f,.044f,frame);
 }
 void garments(float x,float a){
  RNG rng(id+5329);
  constexpr u32 cloth[]={0xe2ddd1,0x815b55,0x374051,0x272124,0xb4a399,0x6a7260,0x9ca5a5};
  float z=-.384f;
  a=min(a,1.75f);
  for(float s:{-.48f,.48f})box(x+a*s,.932f,z,.03f,1.74f,.03f,trim);
  box(x,1.8f,z,a,.038f,.04f,trim);
  box(x,.115f,z,a+.02f,.145f,.5f,{0xd9d3c4,STONE});
  int count=clamp(int(a/.22f),3,8);
  for(int j=0;j<count;j++){
   float cx=x+(j+.5f-count*.5f)*a/count,z0=z+j*.023f;
   float len=rng.range(.63f,1.1f);
   vec3 top=pos(cx,1.665f,z0),u=r*.17f+n*.26f;
   vec3 hem=top-Y*len+n*.04f;
   auto tint=rgb(rng.pick(cloth));
   m.quad(hem-u*.66f,hem+u*.63f,top+u*.49f,top-u*.49f,tint);
   if(near){
    m.bar(top,top+Y*.131f-n*(z0-z),.014f,.014f,trim);
    m.quad(hem+u*.63f,hem+u*.63f+r*.041f,top+u*.49f+r*.045f,top+u*.49f,tint*.73f);
    m.tri(top-u*.49f,top+u*.49f,top+Y*.076f,tint);
   }
  }
 }
 void merchandise(float x,float a){
  RNG rng(id+811);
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
   int count=5;
   for(int k=0;k<count;k++){
    float q=x+a*((k+.5f)/count-.5f),w=a/count*.82f,h=rng.range(.167f,.288f);
    box(q,y+h*.5f+.017f,z+.03f,w,h,.256f,k%3?tint:rng.pick(pack));
    panel(q,y+h*.42f,z+.168f,w*.72f,.046f,0xe6dec6);
   }
  }
 }
 void mobile(float x,float a){
  RNG rng(id+314);
  float z=-.353f;
  bool island=rng.yes(.62f);
  a=min(a,1.976f);
  // Phone display with security stems, a backlit campaign panel and plinth.
  box(x,.548f,z,a,.995f,.518f,0xb5b7b2);
  box(x,.134f,z,a+.015f,.186f,.526f,frame);
  box(x,1.06f,z,a+.069f,.069f,.633f,{0xe1e0d9,STONE,.26f});
  panel(x,.602f,z+.27f,a-.107f,.63f,{color.bg,PLAIN,.39f});
  if(!near)return;
  int phones=clamp(int(a/.31f),3,6);
  for(int j=0;j<phones;j++){
   float q=x+a*((j+.5f)/phones-.5f);
   float height=rng.range(.134f,.176f);
   box(q,1.138f,z,.041f,.097f,.061f,trim);
   auto up=Y*height-n*.034f,across=r*.086f;
   vec3 c=pos(q,1.209f,z+.042f);
   m.box3(c,across,up,n*.013f,frame);
   m.rect(c+n*.009f,across*.9f,up*.86f,{j%2?0x4f7ea9u:0xac6ea3u,GLASS,.37f});
  }
  if(!island){
   box(x,1.583f,z-.214f,a,.957f,.091f,frame);
   copy(x,1.578f,z-.153f,a-.042f,.86f,{4,39,99,125,232});
  }else{
   float q=-x;
   box(q,1.412f,-.811f,.74f,1.07f,.115f,frame);
   box(q,.482f,-.812f,.057f,.878f,.053f,trim);
   m.image(pos(q,1.413f,-.743f),r*.684f,Y*1.01f,POSTER,5,3,.49f);
  }
  lettering(x,.602f,z+.283f,a*.88f,.27f,"5G",{color.ink,LABEL,.65f});
 }
 void finishSamples(float x,float a){
  RNG rng(id+1154);
  constexpr u32 stone[]={0xc6c0b7,0x75908b,0x695b54,0xc0ad93,0xe6e1d9,0x6b7678};
  int count=near?5:3;
  float width=min(a*.57f,1.f);
  box(x,.187f,-.46f,a+.018f,.258f,1.05f,frame);
  for(int j=0;j<count;j++){
   float f=float(j)/(count-1),q=x+side*(a-width)*(.5f-f),z=-.866f+f*.789f;
   float h=rng.range(1.09f,1.72f);
   box(q,.31f+h*.5f,z,width,h,.075f,trim);
   m.rect(pos(q,.31f+h*.5f,z+.047f),r*(width-.043f),Y*(h-.059f),
          {rng.pick(stone),j%3==0?STONE:j%3==1?TERRAZZO:FACADE,.15f},{0,0},{width*.61f,h*.61f});
   if(near)panel(q+side*(width*.5f-.121f),.2f+h,z+.055f,.151f,.08f,0xe9e5d4);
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
  if(type==Lobby||type==Office){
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
   box(x,1.f,-.531f,a,1.937f,.713f,frame);
   box(x,1.236f,-.152f,a-.055f,.796f,.106f,trim);
   panel(x,1.34f,-.085f,a*.597f,.383f,0x141b24);
   panel(x,1.34f,-.074f,a*.54f,.339f,{0x286195,PLAIN,.76f});
   box(x,.959f,-.089f,a*.71f,.082f,.275f,trim);
   box(x,.826f,-.141f,.373f,.05f,.093f,rubber);
   panel(x,1.829f,-.155f,a-.047f,.247f,{color.bg,PLAIN,.37f});
   lettering(x,1.829f,-.139f,a*.8f,.207f,"ATM",{color.ink,LABEL,.99f});
   if(near){
    for(int j=0;j<3;j++)panel(x,1.446f-j*.069f,-.06f,a*.41f,.021f,{0xbbdeee,PLAIN,.79f});
    for(float s:{-.414f,.414f})box(x+a*s,1.282f,-.021f,.043f,.643f,.214f,trim);
   }
  }else{
   // Neutral service desk for trades with no matching photograph.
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
   case Fruit:produce(x,a);break;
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
  fascia(project);shell();
  if(closed){gate();return;}
  interior();canopy();joinery();display();
 }
};
} // namespace retail

void store(Mesh& m,vec3 base,vec3 r,float w,float h,int type,string name,u32 id,int lod,bool project){
 if(w<2.4f||h<2.86f)return;
 retail::Shopfront front(m,base,r,w,h,type,name,id,lod);
 if(lod==0)front.fascia(project);else front.build(project);
}
