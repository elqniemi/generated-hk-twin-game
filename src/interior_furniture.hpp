#pragma once
#include "interior_stock.hpp"
#include "interior_office.hpp"
#if __has_include("facade_cloth.hpp")
#include "facade_cloth.hpp"
#endif

namespace indoor {
struct Furniture : FixtureFrame {
 using FixtureFrame::FixtureFrame;
 void burger(vec3 q){
  m.tube(q,q+Y*.031f,.072f,.083f,0xe5a553,9);
  m.tube(q+Y*.031f,q+Y*.062f,.086f,.085f,0x704126,9);
  m.box(q+Y*.066f,r,.142f,.009f,.143f,0xffcb37);
  m.tube(q+Y*.071f,q+Y*.083f,.102f,.086f,0x78a144,9);
  m.tube(q+Y*.084f,q+Y*.127f,.087f,.053f,0xe6a24b,9);
 }
 void dining(bool booth){
  float top=.754f,tw=min(w*.482f,.941f),td=d*.773f;
  bool cafe=f.kind==Cafe||f.kind==Takeaway;
  Paint vinyl(pick(f.owner?f.owner:id,450)%2?0x156057:0x933d2e,PLASTER);
  if(!cafe)vinyl=cloth;
  box(0,.052f,0,tw*.59f,.087f,td*.61f,trim);
  box(0,.399f,0,.118f,.71f,.114f,chrome);
  box(0,top-.036f,0,tw,.072f,td,trim);
  box(0,top-.008f,0,tw+.016f,.026f,td+.012f,{0xe8e5ce,STONE});
  if(booth)box(0,.452f,-d*.458f,w,.904f,.081f,wood);
  if(!booth)chairs(f,[&](ChairPlace seat){chair(seat.p,seat.forward);});
  for(float s:{-1.f,1.f}){
   if(booth){
    float size=w*.237f,x=s*(w-size)*.5f;
    box(x,.204f,0,size-.059f,.394f,d-.123f,trim);
    soft(pos(x,.425f,0),r,size,.117f,d-.11f,vinyl);
    float bx=s*(w*.5f-.066f);
    soft(pos(bx,.73f,0),r,.136f,.618f,d-.11f,vinyl);
    for(int k=-2;k<=2;k++)
     box(bx-s*.068f,.759f,k*d*.161f,.009f,.447f,.009f,Paint(vinyl.c*.67f));
    box(bx,1.043f,0,.148f,.032f,d-.096f,wood);
   }
   if(pick(id,762)%5==0)continue;
   vec3 q=pos(s*tw*.255f,top+.011f,.027f);
   bool noodles=f.service==Noodles||f.service==Roast||f.service==General;
   m.tube(q,q+Y*.018f,.119f,.144f,0xeee7d9,14);
   if(f.service==FastFood)burger(q+Y*.019f);
   else if(noodles){
    m.tube(q+Y*.019f,q+Y*.105f,.068f,.128f,0xf5ebd6,12);
    m.tube(q+Y*.092f,q+Y*.104f,.126f,.13f,0x416578,12,false);
    m.circle(q+Y*.108f,r*.118f,n*.118f,0xae6335,12);
    for(int k=0;k<6;k++){
     vec3 a=q+forward(k*2.39f)*.066f+Y*.114f;
     m.circle(a,r*.031f,n*.021f,k%2?0x58903d:0xf0cd88,6);
    }
    for(float a:{-.008f,.008f})m.rod(q-r*.113f+Y*.121f+n*(.073f+a),q+r*.147f+Y*.121f+n*(.021f+a),.004f,0x4c3021,5);
   }else{
    m.tube(q+Y*.019f,q+Y*.083f,.076f,.09f,0xda9b4e,12);
    m.tube(q+Y*.084f,q+Y*.116f,.091f,.035f,0xf2bb66,12);
   }
   cup(q-n*.241f);
  }
  // Condiment caddy, napkin box and a spotted red cap.
  box(0,.83f,-.292f,.164f,.139f,.121f,0x832f25);
  box(0,.903f,-.292f,.119f,.015f,.047f,0xe5e1d4);
  m.tube(pos(.023f,.766f,-.144f),pos(.023f,.898f,-.144f),.037f,.024f,0x44291b,8);
  m.tube(pos(.023f,.898f,-.144f),pos(.023f,.924f,-.144f),.029f,.029f,0xbd402b,8);
 }
 void display(){
  if(f.service==Bookshop){
   box(0,.438f,0,w,.876f,d,trim);
   box(0,.894f,0,w+.011f,.041f,d+.01f,wood);
   for(int i=-2;i<=2;i++){
    float x=i*w*.179f;
    for(float side:{-1.f,1.f}){
     int books=2+pick(id,i+2+(side>0?5:0))%4;
     for(int j=0;j<books;j++){
      float y=.932f+.036f*j;
      box(x,y,side*.203f,.207f,.032f,.272f,i%2?cloth:trim);
      rect(x,y,side*.341f,.191f,.023f,0xefe9d7);
     }
     m.image(pos(x,.917f+.036f*books,side*.203f),r*(.204f*side),-n*(.272f*side),POSTER,(i+2+(side>0?4:0))%9);
    }
    box(x,1.083f,0,.203f,.316f,.043f,trim);
    image(x,1.083f,.024f,.197f,.307f,i+2);
   }
   return;
  }
  if(f.kind==Jeweller){Stock(*this).jewel(true);return;}
  if(f.kind==Produce){Stock(*this).produce();return;}
  bool phone=f.kind==Electronics,apparel=f.kind==Fashion;
  box(0,.431f,0,w,.862f,d,trim);
  box(0,.881f,0,w+.022f,.062f,d+.025f,phone?Paint(0xf6f4eb):wood);
  if(apparel){
   for(int j=0;j<3;j++)for(float s:{-1.f,1.f})
    soft(pos(s*w*.241f,.954f+j*.076f,0),r,w*.418f,.076f,d*.62f,j==2?cloth:Paint(0xdfd5c9,PLASTER));
   return;
  }
  if(phone){
   int count=clamp(int(w/.231f),2,7);
   for(int i=0;i<count;i++){
    float x=(i+.5f-count*.5f)*w/count;
    box(x,.933f,0,.115f,.037f,.109f,chrome);
    box(x,1.015f,0,.093f,.172f,.021f,dark);
    image(x,1.016f,.014f,.081f,.154f,(i+2)%9);
    m.rect(pos(x,.918f,.139f),r*.122f,n*.075f,0xf9f4e3);
   }
   return;
  }
  float dz=d*.5f;
  for(float side:{-1.f,1.f}){
   auto patch=f.kind==Pharmacy?Stock::Sample{0,34,101,176,328}:Stock::Sample{1,153,155,264,279};
   Stock(*this).stock(pos(0,.465f,side*(dz+.008f)),r*w*side,Y*.731f,patch,.89f);
   for(int j=0;j<3;j++)box(0,.124f+j*.248f,side*dz,w,.032f,.037f,chrome);
  }
  int count=clamp(int(w/.143f),2,12);
  for(int i=0;i<count;i++){
   float x=(i+.5f-count*.5f)*w/count;
   Paint c=f.kind==Pharmacy?Paint(0xf2f5ee):i%2?Paint(0xa32e2a):Paint(0x1d6153);
   m.tube(pos(x,.913f,0),pos(x,1.095f,0),.049f,.047f,c,8);
   m.tube(pos(x,1.095f,0),pos(x,1.141f,0),.048f,.025f,c,8);
   m.tube(pos(x,1.141f,0),pos(x,1.164f,0),.028f,.028f,chrome,8);
   rect(x,1.03f,.051f,.059f,.067f,0xf4deae);
  }
 }
 void desk(){
  bool meeting=f.type==Conference;
  float tw=w-.09f,td=meeting?min(1.02f,d*.46f):.69f;
  float z=meeting?0.f:-.32f;
  box(0,.745f,z,tw,.062f,td,meeting?wood:Paint(0xdbcdb2,PLASTER));
  box(0,.698f,z,tw-.08f,.041f,td-.075f,trim);
  for(float sx:{-1.f,1.f})for(float sz:{-1.f,1.f})
   box((tw*.5f-.09f)*sx,.34f,z+(td*.5f-.07f)*sz,.059f,.68f,.059f,dark);
  chairs(f,[&](ChairPlace seat){chair(seat.p,seat.forward,f.type!=SchoolDesk);});
  if(meeting){
   int seats=max(1,int(tw/.88f));
   for(int i=0;i<seats;i++)for(float s:{-1.f,1.f}){
    float x=tw*((i+.5f)/seats-.5f);
    Workplace(*this).pad(x,s*td*.29f,s,pick(id,i*2+(s>0)));
   }
   Workplace(*this).speaker();
  }else{
   if(f.type==Desk)Workplace(*this).office();
   else{
    box(0,.793f,z,.38f,.031f,.25f,0xc6cab9);
    Workplace(*this).paper(pos(0,.812f,z),r,.338f,.229f,id);
   }
  }
 }
 void lounge(){
  if(f.type==Sofa){
   box(0,.19f,0,w-.15f,.19f,d-.14f,trim);
   for(float s:{-1.f,1.f}){
    for(float a:{-1.f,1.f})box(s*(w*.5f-.19f),.09f,a*(d*.5f-.16f),.08f,.18f,.08f,trim);
    soft(pos(s*(w*.5f-.097f),.436f,0),r,.194f,.478f,d,cloth);
   }
   int count=w>2.1f?3:2;
   float sw=(w-.386f)/count;
   for(int i=0;i<count;i++){
    float x=(i+.5f-count*.5f)*sw;
    soft(pos(x,.36f,.09f),r,sw-.013f,.218f,d-.21f,cloth);
    soft(pos(x,.627f,-.317f),r,sw-.012f,.67f,.23f,cloth);
   }
   if(detail&&w>1.4f)for(float s:{1.f,-1.f})
    soft(pos(s*(w*.5f-.461f),.665f,-.097f),unit(r+n*.23f*s),.42f,.419f,.18f,s>0?Paint(0xdac6a0,PLASTER):Paint(0xad6445,PLASTER));
  }else if(f.type==Bedstead){
   bool guest=f.service==Guest;
   if(guest)cloth=Paint(pick(f.owner,297)%2?0x2d6368:0x97623c,PLASTER);
   box(0,.22f,0,w,.34f,d,trim);box(0,.559f,-d*.48f,w+.12f,1.08f,.088f,wood);
   if(guest){
    int panels=max(2,int(round(w/.423f)));
    for(int i=0;i<panels;i++)
     soft(pos(w*((i+.5f)/panels-.5f),.919f,-d*.469f),r,w/panels-.006f,.619f,.094f,cloth);
    box(0,1.261f,-d*.459f,w+.084f,.061f,.099f,wood);
    box(0,1.286f,-d*.449f,w-.011f,.023f,.033f,{0xffe6ad,PLAIN,.79f});
   }
   soft(pos(0,.423f,0),r,w,.22f,d,0xf6f1e4);
   soft(pos(0,.577f,.257f),r,w+.04f,.154f,d-.49f,{0xe1dccc,PLASTER});
   soft(pos(0,.661f,.61f),r,w+.061f,.063f,.408f,cloth);
   for(float s:{-1.f,1.f}){
    soft(pos(w*.23f*s,.608f,-.718f),unit(r+n*.093f*s),w*.431f,.193f,.41f,0xfffcf4);
    soft(pos(w*.243f*s,.762f,-.804f),r,w*.453f,.439f,.189f,{0xdcd5c7,PLASTER});
    // A sewn valance, turned-down sheet and a woven bed runner.
    box(s*(w*.5f+.026f),.462f,.231f,.036f,.286f,d-.563f,{0xd4cbbc,PLASTER});
    box(s*(w*.5f+.051f),.486f,.611f,.026f,.312f,.397f,cloth);
    m.rect(pos(0,.696f,.61f+s*.146f),r*(w+.021f),n*.012f,0xead7b4);
   }
   soft(pos(0,.676f,-.382f),r,w+.033f,.081f,.192f,0xf3eddf);
   if(guest){
    soft(pos(0,.779f,-.599f),r,w*.452f,.236f,.147f,cloth);
    box(0,.785f,-.522f,w*.137f,.207f,.013f,{0xe9c579,PLASTER});
   }
  }else if(f.type==Island){
   box(0,.409f,0,w,.056f,d,wood);
   for(float s:{-1.f,1.f})box(w*.389f*s,.201f,0,.061f,.402f,d*.81f,trim);
   box(-w*.23f,.459f,-.035f,.24f,.046f,.285f,0x3c5960);
   box(-w*.23f,.488f,-.035f,.229f,.02f,.277f,0xe7d9be);
   cup(pos(w*.229f,.44f,.079f));
   if(w>1.063f){
    // A small porcelain fruit dish and TV remote between the book and tea.
    vec3 a=pos(.044f,.442f,-.112f);
    m.tube(a,a+Y*.074f,.064f,.132f,0xf2eee3,11);
    m.tube(a+Y*.069f,a+Y*.077f,.133f,.132f,0x245d88,11);
    for(int k=0;k<4;k++){
     vec3 c=a+Y*.099f+(r*cos(k*PI*.5f)+n*sin(k*PI*.5f))*.069f;
     Paint fruit(k==2?0xa9b54b:k%2?0xee932e:0xd66126);
     m.tube(c-Y*.034f,c,.021f,.043f,fruit,7,false);
     m.tube(c,c+Y*.033f,.043f,.022f,fruit,7);
     m.rect(c+Y*.036f,r*.013f,n*.019f,0x3c642e);
    }
    vec3 x=unit(r+n*.173f);
    vec3 remote=pos(-.044f,.451f,.169f);
    m.box(remote,x,.191f,.024f,.049f,dark);
    for(int j=-3;j<=3;j++)m.box(remote+x*(.023f*j)+Y*.013f,x,.016f,.005f,.031f,j==3?0x9b4537:0x858f97);
   }
  }else{
   bool tv=f.type==Television;
   float top=tv?.43f:.676f;
   box(0,top*.53f,0,w,top*.94f,d,trim);
   box(0,top,0,w+.03f,.056f,d+.03f,wood);
   for(int i=0;i<3;i++){
    float x=(i-1)*w/3;
    box(x,top*.538f,d*.5f,w/3-.016f,top*.76f,.032f,wood);
    box(x,top*.741f,d*.5f+.025f,min(.13f,w*.16f),.021f,.035f,chrome);
   }
   if(tv){
    float size=min(1.53f,w*.8f);
    box(0,.61f,0,.31f,.29f,.077f,dark);
    box(0,.67f+size*.29f,0,size,size*.58f,.064f,rubber);
    if(pick(id,611)%4!=1){
     vec3 screen=pos(0,.67f+size*.29f,.036f);
     harbour(m,screen,r,size-.032f,size*.58f-.031f);
     rect(0,.673f+size*.079f,.041f,size-.032f,.097f,{0x103246,PLAIN,.29f});
     label(-size*.309f,.672f+size*.079f,.045f,size*.231f,.08f,"香港   HK",0xffdf96,.61f);
     rect(size*.128f,.673f+size*.079f,.044f,size*.497f,.009f,0xfffcdd);
    }else rect(0,.67f+size*.29f,.035f,size-.032f,size*.58f-.031f,{0x081119,GLASS});
    if(w>1.82f)for(float s:{-1.f,1.f}){
     float x=s*w*.441f;
     box(x,.642f,0,.139f,.342f,.176f,dark);
     for(float y:{.579f,.716f})m.circle(pos(x,y,.093f),r*.054f,Y*.054f,0x43403e,10);
    }
    box(0,.48f,.12f,w*.48f,.073f,.09f,dark);
   }else if(w<.75f){
    m.tube(pos(0,top+.03f,0),pos(0,top+.32f,0),.067f,.037f,trim,10);
    m.tube(pos(0,top+.26f,0),pos(0,top+.47f,0),.149f,.104f,{0xffe6b2,PLAIN,.62f},12);
    m.light(pos(0,top+.35f,.2f),vec3(.98f,.54f,.25f),2.52f);
   }else{
    pot(pos(-.25f*w,top+.03f,0),.51f,id);
    if(w>1.23f){
     float x=w*.29f;
     box(x,.915f,-.029f,.308f,.414f,.047f,trim);
     harbour(m,pos(x,.915f,.001f),r,.271f,.372f,true);
     for(int i=0;i<3;i++)box(.029f,.732f+i*.049f,.089f,.264f,.044f,.201f,i==0?cloth:i==1?wood:Paint(0xe4ddca));
    }
   }
  }
 }
 void shelves(){
  if(f.type==Books&&(f.kind==Work||f.kind==Clinic)){Workplace(*this).files();return;}
  if(f.type!=Books){
   if(f.kind==Fashion)rack();else Stock(*this).draw();
   return;
  }
  float dz=d*.5f;
  box(0,.088f,0,w,.176f,d,trim);
  box(0,1.108f,-dz+.029f,w,2.035f,.055f,trim);
  for(float s:{-1.f,1.f})box(s*(w*.5f-.026f),1.097f,0,.052f,2.12f,d,wood);
  box(0,2.14f,0,w,.084f,d,wood);
  constexpr u32 colours[]={0xe7dbae,0xd78f32,0xc04b36,0x317568,0xabc8cd,0x3764a0,0x83484a,0xd6d2c0,0xeccd57,0x638d43,0xf5ebde,0x332c38};
  for(int j=0;j<5;j++){
   float y=.18f+j*.386f;
   box(0,y,0,w-.058f,.044f,d,wood);
   int count=clamp(int((w-.13f)/.094f),1,24);
   float step=(w-.13f)/count;
   for(int i=0;i<count;i++){
    u32 t=pick(id,j*64+i);float size=step*.952f;
    float h=(.68f+fraction(t,1)*.25f)*.313f,x=step*(i+.5f-count*.5f);
    float front=dz-.05f-fraction(t,4)*.06f;
    box(x,y+.025f+h*.5f,front-.101f,size,h,.202f,colours[t%12]);
    rect(x,y+.08f,front+.004f,size*.89f,.019f,0xe7d5a8);
   }
  }
 }
 void rack(){
  for(float s:{-1.f,1.f}){
   box(s*(w*.5f-.038f),.93f,0,.043f,1.86f,.043f,chrome);
   box(s*(w*.5f-.038f),.038f,0,.091f,.074f,d,trim);
  }
  box(0,1.84f,0,w,.05f,.05f,chrome);
  constexpr u32 colors[]={0x456377,0x181d26,0xf2e5d7,0xa54e3f,0xc0ad8e,0x7d968e,0x46454e};
  int count=max(1,int(w/.137f));
  for(int i=0;i<count;i++){
   float x=(i+.5f-count*.5f)*(w-.2f)/count;
   float length=.74f+.313f*fraction(id,30+i);
   Paint c(colors[pick(id,i/3)%7],PLASTER);
   vec3 axis=unit(n+r*.22f);
   m.bar(pos(x,1.84f,0),pos(x,1.675f,0),.013f,.013f,chrome);
#if __has_include("facade_cloth.hpp")
   vec3 top=pos(x,1.611f,0);
   for(float s:{-1.f,1.f})m.bar(pos(x,1.678f,0),top+axis*(s*.151f),.011f,.011f,wood);
   auto cut=length>.995f?frontage::Cut::Dress:length>.899f?frontage::Cut::Trousers:frontage::Cut::Shirt;
   frontage::garment(m,top,top-Y*length,axis,.458f,c.c,cut,pick(id,i/3)%3? -1:i%4);
   if(i%3==0)m.box(top+axis*.137f-Y*.086f,r,.052f,.085f,.008f,0xece1cb);
#else
   m.box(pos(x,1.618f-length*.5f,0),axis,.433f,length,.094f,c);
   if(detail)for(float s:{1.f,-1.f})
    m.box3(pos(x,1.498f,0)+axis*.238f*s,axis*.14f,Y*.306f-axis*.117f*s,r*.089f,c);
#endif
  }
 }
 void menu(){
  bool bakery=f.kind==Bakery,coffee=f.service==Coffee||f.service==Tea;
  float width=min(w+.104f,2.38f);
  u32 brand=f.service==Tea?0x63384b:coffee?0x193b38:bakery?0x67452d:0x772821;
  float y=2.131f,depth=-d*.483f;
  box(0,y,depth,width,.59f,.071f,trim);
  rect(0,y,depth+.041f,width-.034f,.539f,{brand,PLAIN,.32f});
  int count=width>1.79f?3:2;
  float step=(width-.051f)/count;
  constexpr const char*names[]={"叉燒飯|BBQ PORK","雲吞麵|WONTON","牛肉粉|BEEF","魚蛋|FISH BALLS","奶茶|MILK TEA","咖啡|COFFEE","三文治|SANDWICH","菠蘿包|PINEAPPLE BUN","蛋撻|EGG TART","麵包|BREAD","奶茶|MILK TEA","檸檬茶|LEMON TEA","綠茶|GREEN TEA","漢堡包|BURGER","薯條|FRIES","汽水|SOFT DRINK"};
  for(int j=0;j<count;j++){
   int i=f.service==FastFood?13+j:f.service==Tea?10+j:coffee?4+j:bakery?7+j:(j+int(id%4))%4;
   float x=(j-(count-1)*.5f)*step;
   if(j)box(x-step*.5f,y,depth+.048f,.012f,.486f,.012f,0xae9174);
   label(x,y+.075f,depth+.054f,step*.856f,.243f,names[i],0xffedc4,.85f);
   label(x,y-.153f,depth+.054f,step*.66f,.112f,"$"+to_string(int(pick(id,40+j)%19)+(i<4?32:11)),0xffb664,.76f);
  }
  box(0,y-.296f,depth,width,.026f,.085f,{0xffedbf,PLAIN,.923f});
  for(float s:{-1.f,1.f})box(width*s*.389f,y+.291f,depth,.026f,.047f,.024f,chrome);
 }
 void food(){
  if(!detail||w<1.38f)return;
  float length=w*.44f,x=-w*.236f;
  for(float s:{-1.f,1.f}){
   box(x+length*s*.491f,1.26f,0,.027f,.44f,.414f,dark);
   box(x+length*s*.491f,1.236f,.191f,.036f,.394f,.031f,chrome);
  }
  box(x,1.471f,0,length,.046f,.422f,chrome);
  box(x,1.434f,.127f,length-.054f,.022f,.071f,{0xffdf9a,PLAIN,1.22f});
  int count=max(2,int(length/.218f));
  for(int j=0;j<2;j++){
   float y=1.054f+.184f*j;
   box(x,y,.031f,length,.024f,.35f,chrome);
   for(int i=0;i<count;i++){
    vec3 q=pos(x+length*((i+.5f)/count-.5f),y+.015f,.046f);
    if(f.service==FastFood)burger(q);
    else if(f.kind==Bakery||f.kind==Cafe){
     m.tube(q,q+Y*.058f,.082f,.094f,{j?0xe59a42U:0xd9aa71U,PLASTER},8);
     m.tube(q+Y*.059f,q+Y*.081f,.094f,.061f,j?0xffca65:0xf7de97,8);
     m.tube(q+Y*.082f,q+Y*.088f,.061f,.037f,0xd18d35,8);
    }else{
     m.tube(q,q+Y*.074f,.053f,.095f,0xf5eee1,9);
     m.tube(q+Y*.074f,q+Y*.082f,.087f,.079f,j?0xc57132:0x9a482f,9);
    }
    rect(x+length*((i+.5f)/count-.5f),y+.023f,.214f,.128f,.067f,0xf5ddb1);
   }
  }
 }
 void bench(){
  box(0,.224f,0,w-.32f,.423f,d-.174f,{0x615246,STONE});
  box(0,.439f,0,w,.066f,d,trim);
  for(int j=0;j<7;j++)box(0,.481f,d*(j-3)*.14f,w,.043f,d*.125f,wood);
  for(float s:{-1.f,1.f})pot(pos(s*(w*.5f-.251f),.51f,0),.691f,id+(s>0));
 }
 void counter(){
  bool lobby=f.type==ReceptionDesk;
  bool meals=indoor::meals(f.kind)&&!specialist(f.service);
  if(meals){menu();food();}
  float z=d*.5f;u32 brand=palettes[pick(id,5)%std::size(palettes)].bg;
  box(0,.094f,0,w-.12f,.18f,d-.1f,trim);
  box(0,.54f,0,w,.874f,d,lobby?wood:Paint(0xefe9d9,STONE));
  box(0,.996f,0,w+.09f,.069f,d+.08f,lobby?Paint(0xe4ddcd,STONE):trim);
  box(0,.926f,z+.011f,w-.06f,.024f,.024f,{0xffdda9,PLAIN,.92f});
  if(lobby){
   for(int i=0;i<int(w/.093f);i++)box(-w*.5f+.056f+i*.093f,.49f,z,.038f,.739f,.056f,trim);
   label(0,.639f,z+.045f,w*.69f,.197f,f.service==Branch?"服務|SERVICE":"RECEPTION");
  }else{
   if(meals){
    for(int j=0;j<int(w/.074f);j++)box(-w*.5f+.041f+j*.074f,.529f,z+.008f,.061f,.736f,.024f,wood);
    box(0,.529f,z+.029f,min(w-.081f,1.23f),.392f,.035f,0x24352f);
    label(0,.537f,z+.054f,min(w-.15f,1.12f),.266f,f.service==Tea?"奶茶|TEA":f.service==Noodles?"雲吞麵|NOODLES":f.service==Coffee?"咖啡|COFFEE":f.kind==Bakery?"餅家|BAKERY":"美食|ORDER",0xffedc8,.68f);
   }else{
    if(f.kind==Market)brand=0x1d6152;
    if(f.kind==Pharmacy)brand=0x14776e;
    if(f.kind==Jeweller)brand=0x591e26;
    if(f.kind==Electronics)brand=0x14426d;
    rect(0,.53f,z+.005f,w-.1f,.676f,{brand,PLAIN,.08f});
    label(0,.58f,z+.012f,w*.73f,.265f,specialist(f.service)?"收銀處|CASHIER":f.kind==Jeweller?"珠寶|JEWELLERY":f.kind==Produce?"新鮮水果|FRESH FRUIT":"收銀處|CASHIER",rgb(brand).g>.67f?0x25231d:0xfef5e1);
   }
  }
  monitor(pos(w*.21f,1.032f,0),-r,min(.47f,w*.35f));
  box(w*.22f,1.078f,.16f,.164f,.087f,.137f,rubber);
  if(w>1.3f){
   if(lobby){
    pot(pos(-w*.34f,1.033f,0),.41f,id);
    Workplace(*this).paper(pos(-w*.11f,1.035f,.14f),r,.284f,.235f,id);
    vec3 q=pos(w*.038f,1.033f,.143f);
    m.tube(q,q+Y*.026f,.084f,.09f,trim,12);
    m.tube(q+Y*.026f,q+Y*.089f,.083f,.043f,{0xdda858,METAL},12);
    m.tube(q+Y*.089f,q+Y*.126f,.015f,.024f,chrome,8);
   }
   else if(specialist(f.service))pot(pos(-w*.34f,1.033f,0),.558f,id);
   else if(!meals){
    box(-w*.33f,1.26f,0,.323f,.463f,.033f,dark);
    int cell=f.kind==Electronics?5:f.kind==Jeweller?1:f.kind==Pharmacy?4:f.kind==Fashion?8:f.kind==Market?0:7;
    image(-w*.33f,1.265f,.023f,.303f,.426f,cell);
    for(int i=0;i<3;i++)m.tube(pos(-w*.14f+i*.083f,1.033f,.06f),pos(-w*.14f+i*.083f,1.163f,.06f),.031f,.039f,0xe7d4be,7);
   }
  }
 }
 // Keep the depth, silhouette and principal material of distant displays
 // without thousands of book spines, crockery, slats or chair legs.
 void proxy(){
  switch(f.type){
   case BellCart:
    box(0,.533f,0,w,.979f,d,trim);
    for(float s:{-1.f,1.f})box(s*(w*.5f-.076f),1.177f,0,.041f,.83f,.044f,chrome);
    box(0,1.588f,0,w-.135f,.04f,.04f,chrome);
    break;
   case CashMachine:case WasherDryer:
    box(0,1.039f,0,w,2.078f,d,chrome);
    rect(0,1.267f,d*.5f+.009f,w*.731f,.618f,0x1c4d5e);
    break;
   case SalonChair:
    box(0,1.072f,-d*.5f+.069f,w,2.11f,.141f,trim);
    box(0,.455f,-d*.5f+.185f,w,.911f,.383f,wood);
    box(0,.371f,.261f,.538f,.746f,.463f,dark);
    break;
   case Shelf:case Rack:case Books:case PastryCase:
    box(0,1.044f,0,w,2.088f,d,trim);
    if(f.type==Books){
     for(int j=0;j<4;j++)rect(0,.343f+j*.459f,d*.5f+.01f,w-.12f,.369f,cloth);
    }else{
     constexpr Stock::Sample patch[]={{0,24,66,167,316},{1,151,154,266,281},{2,226,66,403,216},
                                     {3,16,92,214,287},{4,14,55,142,366},{5,117,96,257,220},
                                     {6,32,144,177,349},{7,36,89,174,369},{8,14,191,139,337}};
     Stock(*this).stock(pos(0,1.082f,d*.5f+.01f),r*(w-.08f),Y*1.927f,patch[clamp(f.kind,0,8)],.79f);
     for(int j=0;j<4;j++)box(0,.348f+j*.462f,d*.5f+.017f,w-.052f,.047f,.052f,chrome);
    }
    break;
   case Counter:case ReceptionDesk:
    box(0,.476f,0,w,.952f,d,wood);
    box(0,.983f,0,w+.03f,.061f,d+.03f,trim);
    box(.22f*w,1.211f,0,.395f,.269f,.067f,dark);
    if(meals(f.kind)&&!specialist(f.service))
     box(0,2.124f,-.21f,w,.564f,.05f,0x24352f);
    break;
   case Table:case Booth:case Desk:case SchoolDesk:case Conference:case GuestChair:{
    bool dining=f.type==Table||f.type==Booth;
    float z=dining||f.type==Conference?0.f:-.32f;
    if(f.type!=GuestChair){
     box(0,.339f,z,dining?.168f:w*.621f,.69f,.183f,trim);
     box(0,.724f,z,dining?w*.482f:w,.078f,dining?d*.773f:f.type==Conference?min(1.02f,d*.46f):.69f,wood);
    }
    if(f.type==Desk)box(0,1.014f,-.412f,.546f,.371f,.057f,dark);
    chairs(f,[&](ChairPlace seat){
     vec3 axis=rightOf(seat.forward);
     float width=f.type==Booth?d-.096f:.447f;
     Paint c=dining?cloth:Paint(0x424e56);
     m.box(seat.p+Y*.242f,axis,width,.477f,.429f,c);
     m.box(seat.p+Y*.742f-seat.forward*.225f,axis,width,.54f,.081f,c);
    });
    break;
   }
   case Plant:
    box(0,.254f,0,w*.69f,.508f,d*.69f,wood);
    for(int i=0;i<4;i++)m.rect(pos(0,.793f,0),forward(i*.756f)*.521f,Y*.891f,{0x4c7043,LEAF});
    break;
   case Sofa:case Seat:case Bedstead:case Island:
    box(0,.24f,0,w,.48f,d,cloth);
    if(f.type==Sofa||f.type==Bedstead)box(0,.668f,-d*.414f,w,.466f,.136f,cloth);
    break;
   case Screen:box(0,1.52f,0,w,1.06f,.055f,dark);break;
   case Wardrobe:case Fridge:case Shower:box(0,1.049f,0,w,2.098f,d,f.type==Wardrobe?wood:chrome);break;
   case Television:
    box(0,.222f,0,w,.444f,d,wood);
    box(0,1.019f,0,min(w*.8f,1.53f),.837f,.062f,dark);break;
   default:box(0,.458f,0,w,.916f,d,wood);break;
  }
 }
 void draw(){
  if(!detail){proxy();return;}
  switch(f.type){
   case CashMachine:Stock(*this).terminal();break;
   case WasherDryer:Stock(*this).washers();break;
   case SalonChair:Stock(*this).salon();break;
   case Shelf:case Books:shelves();break;
   case PastryCase:Stock(*this).cakes();break;
   case Counter:case ReceptionDesk:counter();break;
   case Desk:case SchoolDesk:case Conference:desk();break;
   case Table:case Booth:dining(f.type==Booth);break;
   case Sofa:case Bedstead:case Island:case Television:case Cabinet:lounge();break;
   case Kitchenette:case Vanity:Domestic(*this).stove();break;
   case Fridge:Domestic(*this).fridge();break;
   case Pantry:Domestic(*this).pantry();break;
   case Shower:case WC:Domestic(*this).wash();break;
   case Wardrobe:case Dresser:case Sideboard:Domestic(*this).cupboard();break;
   case Plant:pot(p,min(1.34f,w*2.35f),id);break;
   case Rack:rack();break;
   case Screen:Workplace(*this).board();break;
   case Copier:Workplace(*this).copier();break;
   case Display:display();break;
   case Seat:bench();break;
   case Luggage:Domestic(*this).luggage();break;
   case BellCart:Domestic(*this).bellCart();break;
   case GuestChair:chair(p,n,true);break;
   case ExamCouch:Workplace(*this).examination();break;
   case Machine:
    box(0,.462f,0,w,.924f,d,0xf5f2e9);
    m.circle(pos(0,.425f,d*.5f+.008f),r*.275f,Y*.275f,chrome,18);
    m.circle(pos(0,.425f,d*.5f+.016f),r*.234f,Y*.234f,{0x173048,GLASS},18);
    rect(.19f,.817f,d*.5f+.01f,.23f,.077f,dark);break;
   case Crates:{
    int count=max(1,int(w/.66f));
    for(int j=0;j<3;j++)for(int i=0;i<count;i++){
     float x=(i+.5f-count*.5f)*w/count;
     box(x,.269f+j*.542f,0,w/count-.035f,.532f,d-.046f,{0xbc9868,PLASTER});
     box(x,.269f+j*.542f,0,.061f,.535f,d-.038f,0xc6b187);
     rect(x+.115f,.292f+j*.542f,d*.5f-.016f,.119f,.087f,0xe7ded1);
    }
    break;
   }
   default:chair(p,n);break;
  }
 }
};
} // namespace indoor
