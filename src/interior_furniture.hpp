#pragma once
#include "interior_plan.hpp"

namespace indoor {
// Reuse the city material and type atlases. Every object is built in a local
// frame and instanced through Mesh, including its stock, handles and feet.
struct Furniture {
 Mesh&m;
 const Fixture&f;
 bool detail;
 vec3 p,r,n;
 float w,d;
 u32 id;
 Paint wood,trim,cloth;
 Furniture(Mesh&mesh,const Fixture&obj,bool close):m(mesh),f(obj),detail(close),
   p(obj.p),r(obj.r),n(out(r)),w(obj.w),d(obj.d),id(obj.id){
  constexpr u32 upholstery[]={0x56686c,0x437471,0x9d694f,0x838579,0xae987a,0x566882};
  constexpr u32 timber[]={0x996543,0x916244,0xc1996c,0x976f55,0xba8d68};
  wood=Paint(timber[pick(id,0)%5],PLASTER);trim=Paint(wood.c*.51f);
  cloth=Paint(upholstery[pick(id,2)%6],PLASTER);
 }
 vec3 pos(float x,float y,float z)const{return p+r*x+Y*y+n*z;}
 void box(float x,float y,float z,float width,float height,float depth,Paint c){
  if(width>.001f&&height>.001f&&depth>.001f)m.box(pos(x,y,z),r,width,height,depth,c);
 }
 void rect(float x,float y,float z,float width,float height,Paint c){
  m.rect(pos(x,y,z),r*width,Y*height,c);
 }
 void image(float x,float y,float z,float width,float height,int cell){
  m.image(pos(x,y,z),r*width,Y*height,POSTER,cell);
 }
 void label(float x,float y,float z,float width,float height,const string&s,u32 color=0xfffaf0,float emit=.24f){
  m.sign(pos(x,y,z),r,width,height,s,color,emit);
 }
 void soft(vec3 c,vec3 axis,float width,float height,float depth,Paint color){
  // A bevel catches the interior lights along cushion and mattress seams.
  if(!detail){m.box(c,axis,width,height,depth,color);return;}
  vec3 dir=out(axis);
  float e=min(.046f,min(min(width,depth),height)*.26f);
  vec3 ring[4][8];
  for(int j=0;j<4;j++){
   float inset=j==0||j==3?e:0;
   float x=width*.5f-inset,z=depth*.5f-inset,a=e*.78f;
   vec2 corners[]={{-x+a,-z},{x-a,-z},{x,-z+a},{x,z-a},{x-a,z},{-x+a,z},{-x,z-a},{-x,-z+a}};
   vec3 q=c+Y*((height*.5f-e+inset)*(j<2?-1.f:1.f));
   for(int k=0;k<8;k++)ring[j][k]=q+axis*corners[k].x+dir*corners[k].y;
  }
  for(int k=0;k<8;k++){
   int next=(k+1)%8;
   for(int j=0;j<3;j++)m.quad(ring[j][k],ring[j][next],ring[j+1][next],ring[j+1][k],color);
   m.tri(c+Y*(height*.5f),ring[3][k],ring[3][next],color);
   m.tri(c-Y*(height*.5f),ring[0][k],ring[0][next],color);
  }
 }
 void pot(vec3 q,float size,u32 key){
  float h=.49f*size;
  m.tube(q,q+Y*h,size*.15f,size*.225f,{0xd9cdb6,PLASTER},12);
  m.tube(q+Y*(h-.036f*size),q+Y*h,size*.228f,size*.232f,trim,12);
  m.circle(q+Y*(h+.003f),r*.202f*size,n*.202f*size,0x42342b,12);
  for(int i=0;i<(detail?22:9);i++){
   vec3 a=forward(i*2.39f+fraction(key,i)*.28f);
   float t=i/22.f;
   vec3 b=q+Y*h+a*(.09f*size),c=b+(Y*(.3f+t*.68f)+a*(.36f-t*.2f))*size;
   vec3 e=c+(a*.13f-Y*.09f)*size;
   Paint green(mix(rgb(0x24432a),rgb(0x84a046),fraction(key,41+i)));
   vec3 side=out(a)*(.065f*size),mid=mix(b,c,.62f)+Y*(.08f*size);
   if(detail)m.bar(b,mid,.009f*size,.009f*size,0x486736);
   m.tri(b,mid+side,c,green);m.tri(b,c,mid-side,green);
   m.tri(mid+side,e,c,green);m.tri(c,e,mid-side,green);
  }
 }
 void chair(vec3 q,vec3 facing,bool office=false){
  vec3 axis=rightOf(facing);
  Paint frame=office?dark:trim;
  for(float a:{-1.f,1.f})for(float b:{-1.f,1.f}){
   vec3 foot=axis*a+facing*b;
   m.bar(q+foot*.221f,q+Y*.42f+foot*.162f,.035f,.035f,frame);
  }
  m.box(q+Y*.441f,axis,.48f,.093f,.47f,office?dark:cloth);
  m.box3(q+Y*.685f-facing*.217f,axis*.45f,Y*.443f-facing*.057f,facing*.068f,office?Paint(0x36454b):wood);
  if(detail&&office){
   m.box(q+Y*.86f-facing*.266f,axis,.41f,.039f,.058f,dark);
   for(float s:{-1.f,1.f}){
    m.box(q+axis*s*.23f+Y*.576f,axis,.035f,.24f,.04f,dark);
    m.box(q+axis*s*.23f+Y*.69f,axis,.052f,.04f,.31f,dark);
   }
  }
 }
 void monitor(vec3 q,vec3 axis,float size){
  vec3 fwd=out(axis);
  m.box(q+Y*.017f,axis,.26f,.034f,.19f,rubber);
  m.box(q+Y*.166f,axis,.059f,.31f,.059f,chrome);
  vec3 mid=q+Y*(.146f+size*.3f);
  m.box(mid,axis,size,size*.6f,.054f,rubber);
  if(!detail)return;
  mid+=fwd*.03f;
  m.rect(mid,axis*(size-.035f),Y*(size*.6f-.035f),{0x153753,PLAIN,.45f});
  for(int i=0;i<6;i++){
   float length=size*(.18f+.53f*fraction(id,30+i));
   m.rect(mid+axis*(-size*.415f+length*.5f)+fwd*.004f+Y*((.18f-i*.069f)*size),axis*length,Y*.011f,
          {i==0?0x5bc8daU:0xd9e6daU,PLAIN,.29f});
  }
 }
 void cup(vec3 q){
  if(!detail)return;
  m.tube(q,q+Y*.108f,.036f,.048f,0xf4eee2,9);
  m.circle(q+Y*.111f,r*.041f,n*.041f,0x553826,9);
  m.bar(q+n*.04f+Y*.02f,q+n*.074f+Y*.031f,.009f,.01f,0xe3dbce);
  m.bar(q+n*.074f+Y*.031f,q+n*.074f+Y*.078f,.01f,.009f,0xe3dbce);
  m.bar(q+n*.074f+Y*.078f,q+n*.04f+Y*.084f,.009f,.01f,0xe3dbce);
 }
 void desk(){
  bool meeting=f.type==Conference,table=f.type==Table;
  float tw=table?w*.54f:w-.09f,td=meeting?min(1.02f,d*.46f):table?min(d-.1f,.79f):.69f;
  float z=meeting||table?0.f:-.32f;
  box(0,.745f,z,tw,.062f,td,meeting?wood:Paint(0xdbcdb2,PLASTER));
  box(0,.698f,z,tw-.08f,.041f,td-.075f,trim);
  for(float sx:{-1.f,1.f})for(float sz:{-1.f,1.f})
   box((tw*.5f-.09f)*sx,.34f,z+(td*.5f-.07f)*sz,.059f,.68f,.059f,table?wood:dark);
  if(meeting){
   int seats=max(1,int(tw/.88f));
   for(int i=0;i<seats;i++)for(float s:{-1.f,1.f}){
    float x=tw*((i+.5f)/seats-.5f);
    chair(pos(x,0,s*(td*.5f+.31f)),-n*s,true);
    if(detail){
     box(x,.782f,s*td*.29f,.22f,.01f,.24f,0xf6f1e6);
     box(x+.045f,.792f,s*td*.29f,.012f,.01f,.14f,dark);
    }
   }
   box(0,.79f,0,tw*.59f,.026f,.097f,dark);
  }else if(table){
   for(float s:{-1.f,1.f}){
    chair(pos(s*(tw*.5f+.205f),0,0),-r*s);
    if(detail){
     vec3 q=pos(s*.235f,.78f,.04f);
     m.tube(q,q+Y*.029f,.105f,.133f,0xf9f4e9,12);
     m.tube(q+Y*.03f,q+Y*.039f,.093f,.09f,0xc67836,12);
     cup(q-n*.25f);
    }
   }
   box(0,.844f,-.21f,.128f,.135f,.11f,0x80362c);
  }else{
   chair(pos(0,0,.309f),-n,f.type==Desk);
   if(f.type==Desk){
    monitor(pos(0,.777f,z-.125f),r,.55f);
    box(0,.787f,z+.144f,.423f,.021f,.139f,dark);
    box(.317f,.789f,z+.15f,.063f,.026f,.092f,chrome);
    if(w>1.3f){
     box(-w*.36f,.345f,z,.34f,.68f,.58f,0x666d6e);
     for(int i=0;i<3;i++){
      box(-w*.36f,.15f+i*.21f,z+.295f,.32f,.187f,.025f,0xd4d3c9);
      box(-w*.36f,.194f+i*.21f,z+.316f,.12f,.021f,.02f,chrome);
     }
    }
   }else box(0,.793f,z,.38f,.031f,.25f,0xc6cab9);
   cup(pos(-w*.28f,.78f,z+.14f));
   if(detail&&w>1.2f)pot(pos(w*.333f,.778f,z-.15f),.27f,id);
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
   box(0,.22f,0,w,.34f,d,trim);box(0,.559f,-d*.48f,w+.12f,1.08f,.088f,wood);
   soft(pos(0,.423f,0),r,w,.22f,d,0xf6f1e4);
   soft(pos(0,.577f,.257f),r,w+.04f,.154f,d-.49f,{0xe1dccc,PLASTER});
   soft(pos(0,.661f,.61f),r,w+.061f,.063f,.408f,cloth);
   for(float s:{-1.f,1.f})soft(pos(w*.23f*s,.608f,-.718f),unit(r+n*.093f*s),w*.431f,.193f,.41f,0xfffcf4);
  }else if(f.type==Island){
   box(0,.409f,0,w,.056f,d,wood);
   for(float s:{-1.f,1.f})box(w*.389f*s,.201f,0,.061f,.402f,d*.81f,trim);
   box(-w*.23f,.459f,-.035f,.24f,.046f,.285f,0x3c5960);
   box(-w*.23f,.488f,-.035f,.229f,.02f,.277f,0xe7d9be);
   cup(pos(w*.229f,.44f,.079f));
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
    rect(0,.67f+size*.29f,.035f,size-.032f,size*.58f-.031f,{0x081119,GLASS});
    box(0,.48f,.12f,w*.48f,.073f,.09f,dark);
   }else if(w<.75f){
    m.tube(pos(0,top+.03f,0),pos(0,top+.32f,0),.067f,.037f,trim,10);
    m.tube(pos(0,top+.26f,0),pos(0,top+.47f,0),.149f,.104f,{0xffe6b2,PLAIN,.62f},12);
    m.light(pos(0,top+.35f,.2f),vec3(.98f,.54f,.25f),2.52f);
   }else pot(pos(-.25f*w,top+.03f,0),.51f,id);
  }
 }
 void shelves(){
  bool book=f.type==Books;
  int rows=book?5:4;
  float dz=d*.5f;
  box(0,.088f,0,w,.176f,d,trim);
  box(0,1.108f,-dz+.029f,w,2.035f,.055f,book?trim:Paint(0x595d5a));
  for(float s:{-1.f,1.f})box(s*(w*.5f-.026f),1.097f,0,.052f,2.12f,d,book?wood:chrome);
  box(0,2.14f,0,w,.084f,d,book?wood:dark);
  if(!detail&&!book){
   m.image(pos(0,1.17f,.015f),r*(w-.12f),Y*1.93f,SHOP,clamp(f.kind,0,8),3,.25f);
   return;
  }
  constexpr u32 colours[]={0xe7dbae,0xd78f32,0xc04b36,0x317568,0xabc8cd,0x3764a0,0x83484a,0xd6d2c0,0xeccd57,0x638d43,0xf5ebde,0x332c38};
  for(int j=0;j<rows;j++){
   float y=.18f+j*1.93f/rows;
   box(0,y,0,w-.058f,.044f,d,book?wood:chrome);
   if(!book)box(0,y+.024f,dz,w-.05f,.062f,.023f,{0xe7f0e9,PLAIN,.18f});
   int count=clamp(int((w-.13f)/(book?.094f:.196f)),1,book?24:16);
   float step=(w-.13f)/count;
   for(int i=0;i<count;i++){
    u32 t=pick(id,j*64+(book?i:i/2));
    float size=step*(book?.954f:.874f);
    float h=(.68f+fraction(t,1)*.25f)*(1.93f/rows-.073f),x=step*(i+.5f-count*.5f);
    Paint colour(colours[t%12]);float front=dz-.05f-fraction(t,4)*.06f;
    if(f.kind==Pharmacy)colour.c=mix(colour.c,vec3(1),.59f);
    box(x,y+.025f+h*.5f,front-.101f,size,h,.202f,colour);
    if(!detail)continue;
    if(book){
     box(x,y+.08f,front,size*.89f,.019f,.009f,0xe7d5a8);
    }else{
     if((t>>8)%3==0)box(x,y+h+.044f,front-.101f,size*.53f,.044f,.093f,0xe9e9df);
     rect(x,y+.028f+h*.59f,front+.004f,size*.748f,h*.27f,{0xfff7de});
     rect(x,y+.028f+h*.61f,front+.008f,size*.52f,h*.069f,{0x5e4d3e});
     if(i%3==0)rect(x,y+.025f,dz+.015f,size*.64f,.045f,{0xffbe47});
    }
   }
  }
  if(!book)box(0,2.094f,dz,w-.08f,.041f,.039f,{0xffedcc,PLAIN,.93f});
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
   m.bar(pos(x,1.84f,0),pos(x,1.665f,0),.02f,.02f,chrome);
   m.box(pos(x,1.618f-length*.5f,0),axis,.433f,length,.094f,c);
   if(detail)for(float s:{1.f,-1.f})
    m.box3(pos(x,1.498f,0)+axis*.238f*s,axis*.14f,Y*.306f-axis*.117f*s,r*.089f,c);
  }
 }
 void menu(){
  bool bakery=f.kind==Bakery,coffee=f.kind==Cafe;
  float width=min(w+.251f,2.38f);
  u32 brand=coffee?0x193b38:bakery?0x67452d:0x772821;
  float y=2.131f,depth=-d*.483f;
  box(0,y,depth,width,.59f,.071f,trim);
  rect(0,y,depth+.041f,width-.034f,.539f,{brand,PLAIN,.32f});
  int count=width>1.79f?3:2;
  float step=(width-.051f)/count;
  constexpr const char*names[]={"叉燒飯|BBQ PORK","雲吞麵|WONTON","牛肉粉|BEEF","魚蛋|FISH BALLS","奶茶|MILK TEA","咖啡|COFFEE","三文治|SANDWICH","菠蘿包|PINEAPPLE BUN","蛋餅|EGG CAKE","麵包|BREAD"};
  for(int j=0;j<count;j++){
   int i=coffee?4+j:bakery?7+j:(j+int(id%4))%4;
   float x=(j-(count-1)*.5f)*step;
   if(j)box(x-step*.5f,y,depth+.048f,.012f,.486f,.012f,0xae9174);
   label(x,y+.075f,depth+.054f,step*.856f,.243f,names[i],0xffedc4,.85f);
   label(x,y-.153f,depth+.054f,step*.66f,.112f,"$"+to_string(int(pick(id,40+j)%19)+(i<4?32:11)),0xffb664,.76f);
  }
  box(0,y-.296f,depth,width,.026f,.085f,{0xffedbf,PLAIN,.923f});
  for(float s:{-1.f,1.f})box(width*s*.389f,y+.365f,depth,.021f,.152f,.021f,dark);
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
    if(f.kind==Bakery||f.kind==Cafe){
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
  bool meals=f.kind==Takeaway||f.kind==Cafe||f.kind==Bakery;
  if(meals){menu();food();}
  float z=d*.5f;u32 brand=palettes[pick(id,5)%std::size(palettes)].bg;
  box(0,.094f,0,w-.12f,.18f,d-.1f,trim);
  box(0,.54f,0,w,.874f,d,lobby?wood:Paint(0xefe9d9,STONE));
  box(0,.996f,0,w+.09f,.069f,d+.08f,lobby?Paint(0xe4ddcd,STONE):trim);
  box(0,.926f,z+.011f,w-.06f,.024f,.024f,{0xffdda9,PLAIN,.92f});
  if(lobby){
   for(int i=0;i<int(w/.093f);i++)box(-w*.5f+.056f+i*.093f,.49f,z,.038f,.739f,.056f,trim);
   label(0,.639f,z+.045f,w*.69f,.197f,"RECEPTION");
  }else{
   if(meals){
    for(int j=0;j<int(w/.074f);j++)box(-w*.5f+.041f+j*.074f,.529f,z+.008f,.061f,.736f,.024f,wood);
    box(0,.529f,z+.029f,min(w-.081f,1.23f),.392f,.035f,0x24352f);
    label(0,.537f,z+.054f,min(w-.15f,1.12f),.266f,f.kind==Cafe?"咖啡|COFFEE":f.kind==Bakery?"餅家|BAKERY":"美食|ORDER",0xffedc8,.68f);
   }else{
    rect(0,.53f,z+.005f,w-.1f,.676f,{brand,PLAIN,.08f});
    label(0,.58f,z+.012f,w*.73f,.22f,spaceName(f.kind),rgb(brand).g>.67f?0x25231d:0xfef5e1);
   }
  }
  monitor(pos(w*.21f,1.032f,0),-r,min(.47f,w*.35f));
  box(w*.22f,1.078f,.16f,.164f,.087f,.137f,rubber);
  if(w>1.3f){
   if(lobby)pot(pos(-w*.34f,1.033f,0),.41f,id);
   else if(!meals){
    box(-w*.33f,1.26f,0,.323f,.463f,.033f,dark);
    image(-w*.33f,1.265f,.023f,.303f,.426f,pick(id,45)%9);
    for(int i=0;i<3;i++)m.tube(pos(-w*.14f+i*.083f,1.033f,.06f),pos(-w*.14f+i*.083f,1.163f,.06f),.031f,.039f,0xe7d4be,7);
   }
  }
 }
 void kitchen(){
  float z=d*.5f;
  bool sink=f.type==Vanity;
  int panels=max(2,int(w/.62f));float step=w/panels;
  box(0,.46f,0,w,.84f,d,trim);box(0,.916f,0,w+.035f,.084f,d+.052f,0xe9e0ca);
  if(!sink)box(0,1.92f,-.163f,w,.751f,d*.55f,trim);
  for(int i=0;i<panels;i++){
   float x=(i+.5f-panels*.5f)*step;
   box(x,.465f,z,step-.015f,.786f,.027f,wood);box(x,.739f,z+.036f,.142f,.027f,.051f,chrome);
   if(!sink){
    box(x,1.92f,.037f,step-.018f,.738f,.027f,0xe2dfd4);
    box(x,1.638f,.064f,.162f,.022f,.036f,chrome);
   }
  }
  if(sink)box(0,1.67f,-z+.025f,w,.963f,.042f,{0x9ca8a7,GLASS});
  else{
   box(0,1.49f,-.076f,w,.035f,.092f,{0xffebbd,PLAIN,1.19f});
   m.light(pos(0,1.41f,.016f),vec3(.75f,.49f,.31f),2.16f);
  }
  float x=sink?0:-w*.227f;
  box(x,.967f,0,.559f,.023f,.415f,chrome);box(x,.982f,0,.494f,.012f,.352f,dark);
  m.bar(pos(x,.963f,-.242f),pos(x,1.202f,-.242f),.04f,.04f,chrome);
  m.bar(pos(x,1.202f,-.242f),pos(x,1.202f,-.061f),.037f,.04f,chrome);
  if(!sink&&w>1.65f){
   box(w*.211f,.976f,0,.705f,.035f,.428f,rubber);
   for(float s:{-1.f,1.f})m.tube(pos(w*.211f+s*.162f,.996f,0),pos(w*.211f+s*.162f,1.02f,0),.133f,.133f,chrome,12);
  }
 }
 // Keep the depth, silhouette and principal material of distant displays
 // without thousands of book spines, crockery, slats or chair legs.
 void proxy(){
  switch(f.type){
   case Shelf:case Rack:case Books:
    box(0,1.044f,0,w,2.088f,d,trim);
    if(f.type==Books){
     for(int j=0;j<4;j++)rect(0,.343f+j*.459f,d*.5f+.01f,w-.12f,.369f,cloth);
    }else m.image(pos(0,1.082f,d*.5f+.01f),r*(w-.08f),Y*1.927f,SHOP,clamp(f.kind,0,8),3,.25f);
    break;
   case Counter:case ReceptionDesk:
    box(0,.476f,0,w,.952f,d,wood);
    box(0,.983f,0,w+.03f,.061f,d+.03f,trim);
    box(.22f*w,1.211f,0,.395f,.269f,.067f,dark);
    if(f.kind==Takeaway||f.kind==Cafe||f.kind==Bakery)
     box(0,2.124f,-.21f,w,.564f,.05f,0x24352f);
    break;
   case Table:case Desk:case SchoolDesk:case Conference:
    box(0,.339f,0,w*.637f,.69f,d*.275f,trim);
    box(0,.724f,0,w,.078f,d*.577f,wood);
    if(f.type==Desk)box(0,1.014f,-.174f,.546f,.371f,.057f,dark);
    break;
   case Plant:
    box(0,.254f,0,w*.69f,.508f,d*.69f,wood);
    for(int i=0;i<4;i++)m.rect(pos(0,.793f,0),forward(i*.756f)*.521f,Y*.891f,{0x4c7043,LEAF});
    break;
   case Sofa:case Seat:case Bedstead:case Island:
    box(0,.24f,0,w,.48f,d,cloth);
    if(f.type==Sofa||f.type==Bedstead)box(0,.668f,-d*.414f,w,.466f,.136f,cloth);
    break;
   case Screen:box(0,1.52f,0,w,1.06f,.055f,dark);break;
   default:box(0,.458f,0,w,.916f,d,wood);break;
  }
 }
 void draw(){
  if(!detail){proxy();return;}
  switch(f.type){
   case Shelf:case Books:shelves();break;
   case Counter:case ReceptionDesk:counter();break;
   case Desk:case SchoolDesk:case Table:case Conference:desk();break;
   case Sofa:case Bedstead:case Island:case Television:case Cabinet:lounge();break;
   case Kitchenette:case Vanity:kitchen();break;
   case Plant:pot(p,min(1.34f,w*2.35f),id);break;
   case Rack:rack();break;
   case Screen:
    box(0,1.57f,0,w,1.05f,.066f,dark);
    rect(0,1.57f,.039f,w-.065f,.989f,{f.kind==Class?0x2d5449U:0xd9e1dfU});
    if(f.kind==Takeaway){image(0,1.58f,.05f,w-.078f,.967f,3);}
    else if(f.kind!=Class){
     for(int i=0;i<8;i++){
      float height=.08f+fraction(id,i)*.432f;
      rect((i-3.5f)*w*.101f,1.245f+height*.5f,.046f,w*.069f,height,i==7?0xb47c48:0x28766e);
     }
     label(0,1.903f,.05f,w*.73f,.116f,"HONG KONG",0x293943);
    }else label(0,1.58f,.048f,w*.674f,.21f,"香港   HONG KONG");
    break;
   case Display:
    box(0,.451f,0,w,.9f,d,wood);box(0,.924f,0,w+.046f,.054f,d+.041f,trim);
    for(int i=0;i<4;i++){
     float x=(i-1.5f)*w*.221f;
     box(x,1.097f,0,w*.173f,.288f,.136f,dark);
     image(x,1.109f,.074f,w*.151f,.224f,pick(id,i)%9);
    }
    break;
   case Seat:bench();break;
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
