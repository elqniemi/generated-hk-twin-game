#pragma once
#include "shop_signs.hpp"
#include "facade_districts.hpp"

// Projecting signs on the older trading streets. A truss grows out from
// the tenant's pier. Its two panels read the same way when approached
// from opposite ends of the street. Dimensions are in metres.
namespace retail::marquee {
constexpr float maximum=6.74f;
inline float request(townscape::Street street,u32 id){
 // Preserve a portion of the older upright enamel blades among the
 // cantilevered lightboxes. This stream never changes a shop's identity.
 return street==townscape::Neon&&hash32(id^0xb28711u)%11u>1?maximum:bladeReach;
}

struct Colour {u32 tray,letters,rail,second;};
constexpr Colour glass[]={
 {0x8e142d,0xfff1cc,0xff3345,0x71ebff},{0x102752,0xff7160,0x4bddff,0xffffbf},
 {0x30202c,0xffae41,0xff5030,0x56fdd2},{0x152636,0x7afff3,0x3eeacc,0xff555a},
 {0x45102f,0xffdca9,0xff3962,0xffb145},{0x242338,0xff4578,0xff93ad,0x73c6ff},
 {0x871327,0xffdb94,0xffbd45,0xff684e},{0x103631,0xffe7a1,0x4bd4a8,0xff4541},
 {0x612128,0xff774a,0xff3635,0xffdda2},{0x202c42,0xffd461,0x6d9cff,0xe393ff}
};
// Decode once per sign. The reverse, shadow and raised faces reuse the
// identical centres and UVs, even for narrow Latin letters in mixed copy.
struct Copy {
 struct Letter {vec2 uv;float x;};
 vector<Letter> glyphs;
 float extent=0;
 bool han=true;
 bool empty()const{return glyphs.empty();}
 void set(const string&name){
  auto chars=utf8(name);
  glyphs.reserve(chars.size());
  float advance=0;
  for(u32 c:chars){
   auto it=db.glyphs.find(c);
   if(it==db.glyphs.end())it=db.glyphs.find('?');
   if(it==db.glyphs.end())continue;
   auto g=it->second;
   han&=c>=0x3400&&c<=0x9fff&&it->first==c;
   if(c!=32)glyphs.push_back({g.uv,advance+g.width*.5f});
   advance+=g.width;
  }
  for(auto&glyph:glyphs){
   glyph.x-=advance*.5f;
   extent=max(extent,1.f+2.f*abs(glyph.x));
  }
 }
};
struct Design {
 Colour color;
 float w,h,gap,depth;
 bool upright,border,studs,split,icon,drum;
 Copy title,subtitle;
 u32 key;
 Design(int trade,const string&name,SignColors ink,u32 id,bool surveyed,
        float height,float setback,float reach):key(id){
  RNG rng(id^0x985ea1u);
  auto lines=::split(name,'|');
  if(!lines.empty())title.set(lines.front());
  size_t count=title.glyphs.size();
  upright=title.han&&count>=2&&count<=7&&height>4.24f&&rng.yes(.336f);
  if(!upright&&lines.size()>1)subtitle.set(lines[1]);
  border=rng.yes(.77f);studs=border&&rng.yes(.253f);
  split=!upright&&!subtitle.empty()&&rng.yes(.472f);
  color=rng.pick(glass);
  if(surveyed){
   // A registered shop keeps the colour pair from its own fascia.
   color.tray=ink.bg;color.letters=ink.ink;
   if(pale(ink.bg)){color.rail=ink.ink;split=false;}
  }
  depth=rng.range(.183f,.237f);
  float usable=reach-.114f;
  if(upright){
   w=min(rng.range(1.32f,1.81f),usable-1.64f);
   gap=rng.range(1.62f,min(usable-w,3.54f));
   h=min(height-.33f,min(7.51f,w*(count+.491f)));
  }else{
   gap=max(setback+.228f,rng.range(1.52f,1.99f));
   w=min(usable-gap,rng.range(3.35f,5.62f));
   h=min(height-.437f,clamp(w*rng.range(.373f,.52f),1.277f,2.214f));
  }
  bool emblem=trade<=Bakery||trade==Watches||trade==Mobile||trade==General||trade==Cafe;
  icon=!upright&&w>3.18f&&emblem&&(trade==Pharmacy||rng.yes(surveyed?.29f:.56f));
  drum=icon&&(pale(color.tray)||rng.yes(.45f));
 }
};

struct Panel {
 Mesh&m;const Design&d;
 vec3 p,r,n;
 bool near;
 vec3 at(vec2 q,float z)const{return p+r*q.x+Y*q.y+n*z;}
 void rect(vec2 q,float w,float h,float z,Paint color){
  m.rect(at(q,z),r*w,Y*h,color);
 }
 // Measure along the glass for repeated bulbs. Across it the fragment
 // stage resolves the tube's warm core and coloured outer envelope.
 void line(vec2 a,vec2 b,float width,u32 tint,float power,float z=.029f,bool bulbs=false){
  vec2 v=b-a;float span=length(v);
  vec3 axis=r*v.x+Y*v.y;
  vec3 across=(Y*v.x-r*v.y)*(width/span);
  m.rect(at(.5f*(a+b),z),axis,across,{tint,NEON_GLASS,-power-(bulbs?4.f:0.f)},
         {0,0},{span/width,1});
 }
 void loop(vec2 centre,float w,float h,float z,u32 tint,float power){
  rect(centre,w,h,z,{tint,NEON_GLASS,-8.f-power});
 }
 void trim(float w,float h,float inset,float width,u32 tint,float power,bool bulbs){
  vec2 half=.5f*vec2(w,h)-inset;
  for(float s:{-1.f,1.f}){
   line({-half.x,s*half.y},{half.x,s*half.y},width,tint,power,.022f,bulbs);
   line({s*half.x,-half.y},{s*half.x,half.y},width,tint,power,.023f,bulbs);
  }
 }
 void lettering(vec2 q,float w,float h,const Copy&words,u32 tint,float gain){
  if(words.empty())return;
  float size=min(h,w/words.extent);
  auto press=[&](vec2 offset,float z,Paint color){
   vec3 centre=at(q+offset,z);
   for(auto&g:words.glyphs)
    m.rect(centre+r*(size*g.x),r*size,Y*size,color,g.uv,g.uv+db.glyphSize);
  };
  if(gain<.1f){
   // Printed ink on a white footer shares the glyph filter. There is no
   // relief on the printed row and no second, floating cast shadow.
   press({},.016f,{tint,NEON_GLASS,4.f+gain});
   return;
  }
  if(near){
   press({-.011f,-.024f},.016f,{0x151b21,LABEL,.016f});
   press({.006f,-.011f},.024f,{rgb(tint)*.42f,LABEL,.164f});
  }
  bool dark=retail::pale(d.color.tray)&&tint==d.color.letters;
  press({},.04f,{tint,dark?LABEL:NEON_GLASS,dark?.093f:gain});
 }
 void badge(int trade,vec2 q,float size){
  Colour c=d.color;
  if(retail::pale(c.tray)){
   c.letters=0xff9a34;c.second=0x40f1cf;c.rail=0xff3851;
  }
  auto path=[&](u32 tint,std::initializer_list<vec2> points,float thickness=.055f){
   auto a=*points.begin();
   for(auto it=points.begin()+1;it!=points.end();++it){
    vec2 b=*it,e=normalize(b-a)*thickness*.163f;
    line(q+(a-e)*size,q+(b+e)*size,thickness*size,tint,2.127f,.043f);
    a=b;
   }
  };
  if(trade==Pharmacy){
   // The dispensary uses a narrow frosted cross on a cool glass ring.
   loop(q,size,size,.021f,0x35f8c3,2.34f);
   path(0xff5448,{{-.268f,0},{.268f,0}},.146f);
   path(0xff5448,{{0,-.268f},{0,.268f}},.146f);
  }else if(trade==Fashion){
   path(c.letters,{{-.134f,.225f},{-.088f,.342f},{.026f,.373f},{.121f,.309f},{.123f,.225f},{0,.127f},{0,.065f}});
   path(c.second,{{0,.077f},{-.445f,-.21f},{-.422f,-.281f},{.422f,-.281f},{.445f,-.21f},{0,.077f}});
  }else if(trade==Jewellery||trade==Watches){
   if(trade==Watches){
    loop(q,size,size,.019f,c.rail,1.921f);
    path(c.second,{{-.17f,.119f},{0,0},{.213f,.19f}});
   }else{
    path(c.second,{{-.459f,.116f},{-.244f,.353f},{.248f,.353f},{.461f,.116f},{0,-.349f},{-.459f,.116f}});
    path(c.letters,{{-.451f,.115f},{.456f,.115f}},.041f);
    path(c.letters,{{-.244f,.351f},{0,-.349f},{.248f,.351f}},.035f);
   }
  }else if(trade==Electronics||trade==Mobile||trade==General){
   loop(q,size,size,.019f,c.second,2.078f);
   path(c.letters,{{.087f,.322f},{-.21f,-.042f},{.19f,.069f},{-.137f,-.318f}},.076f);
  }else if(trade==Fruit||trade==Grocery){
   loop(q-vec2(0,size*.074f),size*.707f,size*.674f,.021f,0xff7832,2.053f);
   path(0x55ff7a,{{0,.231f},{.107f,.385f},{.271f,.42f},{.183f,.266f},{0,.231f},{-.081f,.416f}});
  }else if(trade==Bakery){
   path(c.second,{{-.369f,-.31f},{-.369f,.09f},{.369f,.09f},{.369f,-.31f},{-.369f,-.31f}});
   path(c.letters,{{-.367f,-.094f},{.368f,-.094f}});
   for(float x:{-.202f,0.f,.202f})path(c.letters,{{x,.11f},{x,.32f}});
  }else{
   // A flared rice bowl and two separate curls of steam.
   path(c.second,{{-.464f,.023f},{-.331f,-.188f},{-.104f,-.302f},{.142f,-.302f},{.327f,-.191f},{.461f,.023f},{-.464f,.023f}});
   path(c.second,{{-.205f,-.384f},{.196f,-.384f}});
   for(float x:{-.136f,.136f})
    path(c.letters,{{x+.018f,.111f},{x-.062f,.209f},{x+.042f,.32f},{x-.031f,.427f}},.046f);
  }
 }
 void face(int trade,float w,float h){
  auto&c=d.color;
  bool pale=retail::pale(c.tray);
  float driver=pale?.386f:.421f;
  bool joined=!d.upright&&w>3.32f&&d.key%4!=3;
  rect({},w-.051f,h-.047f,.003f,{c.tray,NEON_GLASS,-12.f-driver-(joined?2.f:0.f)});
  if(d.border){
   trim(w,h,.089f,d.studs?.068f:.042f,c.rail,2.352f,d.studs);
   if(near&&!d.studs&&d.key%3==0)trim(w,h,.153f,.022f,c.second,1.52f,false);
  }
  if(d.upright){
   auto&chars=d.title.glyphs;
   bool loops=d.key%3==1;
   float step=min(w-.138f,(h-.347f)/chars.size());
   float size=min(w-.226f,step*(loops?.749f:.979f));
   for(size_t j=0;j<chars.size();j++){
    auto g=chars[j];vec2 q(0,step*((chars.size()-1)*.5f-j));
    if(loops)loop(q,step*.963f,step*.963f,.021f,c.second,1.922f);
    if(near)m.rect(at(q+vec2(.014f,-.023f),.015f),r*size,Y*size,{0x201c1a,LABEL},g.uv,g.uv+db.glyphSize);
    m.rect(at(q,.041f),r*size,Y*size,{c.letters,pale?LABEL:NEON_GLASS,pale?.051f:2.069f},g.uv,g.uv+db.glyphSize);
   }
   return;
  }
  float usable=w-.389f,work=h-.332f;
  float icon=d.icon&&!d.drum?min(work,usable*.293f):0.f;
  float col=icon>0?icon+.114f:0.f;
  // Each panel fully reverses its layout. The icon is always on the
  // reader's left, including when a bus passes the rear of the sign.
  if(icon>0)badge(trade,{-.5f*(usable-icon),0},icon*.913f);
  bool dual=!d.subtitle.empty();
  float secondary=dual?work*.31f:0.f;
  if(dual){
   float bottom=(secondary-work)*.5f;
   if(d.split)
    rect({col*.5f,bottom},usable-col,secondary,.009f,{0xe7ede6,NEON_GLASS,-12.487f});
   else line({-.5f*usable+col,bottom+.5f*secondary},{.5f*usable,bottom+.5f*secondary},
             .021f,c.rail,1.631f,.019f);
   lettering({col*.5f,bottom},usable-col-.076f,secondary*.782f,d.subtitle,
             d.split?0x321f26:c.second,d.split?.043f:1.757f);
  }
  lettering({col*.5f,secondary*.5f},usable-col,work-secondary-.015f,d.title,c.letters,2.18f);
 }
};

// The 390 mm corridor includes stays, terminal covers, and the relief on
// both faces. Keep the over-road end and every rod inside the fitted box.
inline void mount(Mesh&m,vec3 p,vec3 r,const Design&d,int trade,float height,bool near,bool aged){
 vec3 n=out(r);
 auto at=[&](float x,float y,float z){return p+r*x+Y*y+n*z;};
 Paint steel(aged?0x493b34:0x39464b,METAL),cap(aged?0x706055:0x828a89,METAL);
 float h=d.h,g=d.gap,t=d.depth;
 float drum=d.drum?min(h,d.w*.404f):0.f;
 float w=d.w-.948f*drum,panelHeight=d.drum?h*.819f:h;
 auto c=at(0,.5f*h+.076f,g+.5f*w);
 // Two Warren trusses with cross straps and a diagonal suspension stay.
 for(float side:{-1.f,1.f}){
  float y=.076f+h*(side<0?.138f:.862f);
  float dy=-side*min(.239f,h*.203f);
  m.box(at(0,y+.5f*dy,.057f),r,.237f,abs(dy)+.226f,.116f,steel);
  for(float j:{0.f,1.f})m.box(at(0,y+j*dy,g*.5f),r,.103f,.068f,g+.041f,steel);
  int segments=near?max(3,int(g/.429f)):3;
  for(int j=0;j<segments;j++){
   auto point=[&](int i){return at(0,y+(i%2?dy:0.f),.13f+(g-.182f)*i/segments);};
   m.bar(point(j),point(j+1),.039f,.039f,cap);
  }
  if(near){
   m.box(at(0,y,g-.027f),r,t+.021f,.139f,.136f,cap);
   for(float a:{-.078f,.078f})m.box(at(a,y,.127f),r,.042f,.041f,.029f,cap);
  }
 }
 float anchor=h+min(height-h-.119f,d.upright?.768f:1.422f);
 m.box(at(0,anchor,.051f),r,.197f,.169f,.106f,steel);
 for(float s:{-1.f,1.f}){
  auto first=at(.069f*s,anchor,.125f),last=at(s*.074f,(h+panelHeight)*.5f+.116f,g+w*.813f);
  m.bar(first,last,.025f,.025f,steel);
  if(near){
   auto a=mix(first,last,.717f),b=mix(first,last,.768f);
   m.bar(a,b,.055f,.044f,cap);
   m.box(last,r,.056f,.077f,.114f,steel);
  }
 }
 m.box(c,n,w+.07f,panelHeight+.071f,t,steel);
 m.box(c,n,w-.018f,panelHeight-.012f,t+.023f,dark);
 for(float side:{1.f,-1.f}){
  Panel{m,d,c+r*(.5f*t+.016f)*side,-n*side,r*side,near}.face(trade,w,panelHeight);
  m.box(c+Y*((panelHeight+.062f)*side*.5f),n,w+.064f,.028f,t+.046f,cap);
 }
 auto tip=c+n*(w*.5f+.043f);
 if(d.drum){
  // The round end box overlaps both faces at the outer edge. Two copies
  // of the symbol share a single shell, visible end-on from the road.
  vec3 q=at(0,.5f*h+.076f,g+d.w-.5f*drum);
  float thick=.5f*t+.027f;
  m.tube(q-r*thick,q+r*thick,drum*.5f,drum*.5f,cap,near?24:12,false);
  for(float side:{1.f,-1.f}){
   Panel disk{m,d,q+r*thick*side,-n*side,r*side,near};
   disk.rect({},drum,drum,.004f,{0x192132,NEON_GLASS,-16.251f});
   disk.loop({},drum*.972f,drum*.972f,.011f,retail::pale(d.color.tray)?0xff514a:d.color.rail,1.836f);
   disk.badge(trade,{},drum*.774f);
  }
 }else{
  m.box(tip,r,t*.919f,h-.033f,.023f,cap);
  m.rect(tip+n*.016f,Y*(h-.096f),-r*.064f,{d.color.rail,NEON_GLASS,-5.976f},
         {0,0},{(h-.096f)/.064f,1});
  if(near)for(float k:{-.39f,.39f})m.box(tip+Y*(h*k)+n*.013f,r,t*.938f,.059f,.035f,steel);
 }
 if(near){
  // Conduit and a slight sag in the feed, with an isolator on the frame.
  auto a=at(.071f,.17f*h,.141f),b=at(.071f,.16f*h,g);
  auto low=mix(a,b,.48f)-Y*min(.106f,h*.076f);
  m.bar(a,low,.019f,.021f,rubber);m.bar(low,b,.019f,.021f,rubber);
  m.box(b,r,.117f,.146f,.134f,steel);
 }
 vec3 ink=rgb(d.color.letters),face=rgb(d.color.tray),tube=rgb(d.color.rail);
 // One source under the two faces feeds both local lighting and the
 // irradiance volume. A wide case throws light farther across the lane.
 float size=sqrt(d.w*h);
 float gain=clamp(size*.48f,.78f,1.62f);
 auto spill=ink*ink*.617f+tube*tube*.628f+face*face*.426f;
 m.light(c+n*((d.w-w)*.5f)-Y*(h*.392f),spill*gain,7.3f+size*1.163f);
}
} // namespace retail::marquee
