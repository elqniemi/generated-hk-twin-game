#pragma once
#include "shop_access.hpp"
#include "shop_fixtures.hpp"
#include "shop_cashier.hpp"
#ifdef HARBOUR_FILM_MASTER
#include "night_walker.hpp"
#endif

namespace retail {
// One retained mesh per visible shop. The motor, glass leaves and clerk
// are the only parts that need to be rebuilt during a walk.
struct RoomMesh {
 Mesh&m;
 const Plan&v;
 int lod;vec3 opposite;
 Paint metal={0x989d99,METAL},edge={0x373f41,METAL},belt,letter;
 RoomMesh(Mesh&m,const Plan&v,int lod,vec3 across={}):m(m),v(v),lod(lod),opposite(across),
   belt(v.seven?0x00744e:v.tech()?0x113957:v.colors.bg,PLAIN,.14f),
   letter(v.seven?0xfff7dc:v.tech()?0xbce9ff:v.colors.ink,LABEL,.56f){
   if(v.tech())edge={0x162834,METAL};
   if(v.boutique())metal={0xbf9358,METAL};
   if(v.food()||v.trade==Bakery)edge={0x57321c,PLASTER};
  }
 vec3 p(float x,float y,float z)const{return v.at(x,y,z);}
 void box(float x,float y,float z,float w,float h,float d,Paint c)const{
  m.box(p(x,y,z),v.r,w,h,d,c);
 }
 void wall()const{
  float w=v.width,d=v.depth,h=v.ceiling;
  Paint plaster(v.food()?0xe2c9a1:v.tech()?0x9caab9:v.bright()?0xe6e4db:0xdbcdbb,PLASTER,.036f);
  Paint base(v.food()?0x634738:v.tech()?0x213040:0x575958,METAL);
  // A continuous structural reveal bridges the old opening to the
  // ceiling. The exterior light box still uses the measured signwriter.
  if(h>v.front+.001f)box(0,(h+v.front)*.5f,.037f,w,h-v.front,.147f,edge);
  box(0,h*.5f,d-.04f,w,h+.16f,.08f,base);
  m.rect(p(0,h*.5f,d-.084f),v.r*w,Y*h,plaster,{0,0},{w*.413f,h*.413f});
  box(0,.089f,d-.089f,w,.173f,.017f,base);
  for(float s:{-1.f,1.f}){
   box(s*(w*.5f-.039f),h*.5f,d*.5f,.082f,h+.17f,d,base);
   m.rect(p(s*(w*.5f-.084f),h*.5f,d*.5f),v.n*(s*d),Y*h,plaster,{0,0},{d*.413f,h*.413f});
   box(s*(w*.5f-.091f),.084f,d*.5f,.019f,.167f,d,base);
   box(s*(w*.5f-.103f),h-.384f,d*.5f,.041f,.363f,d-.14f,belt);
   box(s*(w*.5f-.107f),h-.563f,d*.5f,.041f,.019f,d-.162f,metal);
   if(v.seven){
    box(s*(w*.5f-.104f),h-.181f,d*.5f,.043f,.042f,d-.154f,{0xe84725,PLAIN,.24f});
    box(s*(w*.5f-.104f),h-.123f,d*.5f,.043f,.046f,d-.154f,{0xf68b1a,PLAIN,.31f});
   }
   if(v.tech())box(s*(w*.5f-.124f),h-.581f,d*.5f,.052f,.052f,d-.194f,{0x7dc7ff,PLAIN,1.173f});
  }
  box(0,h-.388f,d-.107f,w-.18f,.389f,.046f,belt);
  signText(m,p(0,h-.388f,d-.163f),v.r,w-.521f,.287f,v.name,letter);
  if(v.seven){
   box(0,h-.181f,d-.111f,w-.192f,.042f,.047f,{0xe84725,PLAIN,.24f});
   box(0,h-.123f,d-.111f,w-.192f,.046f,.047f,{0xf68b1a,PLAIN,.31f});
  }
  float x=v.door,z=d-.149f;
  box(x,1.105f,z,1.097f,2.218f,.112f,edge);
  box(x,1.068f,z-.065f,.976f,2.101f,.041f,v.food()?0x754f3c:0x888d89);
  box(x,1.572f,z-.099f,.44f,.517f,.028f,metal);
  box(x,1.572f,z-.118f,.39f,.469f,.019f,{0x283839,GLASS});
  m.text(p(x,1.233f,z-.103f),v.r,Y,.092f,"大堂  LOBBY",{0xf7eedb,LABEL,.26f},.783f);
  box(x-.361f,1.011f,z-.119f,.043f,.237f,.023f,metal);
  box(x-.318f,1.021f,z-.154f,.137f,.023f,.061f,metal);
  box(x,.133f,z-.097f,.974f,.213f,.021f,metal);
  if(lod){
   for(float y:{.377f,1.259f,1.937f})box(x+.49f,y,z-.087f,.024f,.108f,.041f,metal);
   for(float s:{-.365f,.365f})box(x+s,.457f,z-.093f,.031f,.372f,.019f,edge);
   for(int i=0;i<6;i++)box(x,.315f+i*.054f,z-.094f,.722f,.025f,.019f,edge);
  }
 }
 void floor()const{
  float w=v.width,d=v.depth;
  auto color=v.food()?0xb9987bu:v.tech()?0x636e7bu:v.boutique()?0x948677u:v.bright()?0xd9d3c7u:0xc2b59eu;
  m.rect(p(0,0,d*.5f),v.r*w,-v.n*d,{color,v.tech()||v.boutique()?STONE:TERRAZZO,.051f},
         {0,0},{w*.334f,d*.334f});
  if(lod){
   Paint joint(v.food()?0x86674c:v.tech()?0x283947:0x9d978c);
   // Grout is laid out from the door, not from the surveyed tiles.
   float size=v.food()?.478f:v.tech()?.863f:v.boutique()?.972f:.594f;
   for(float z=.303f;z<d;z+=size)m.rect(p(0,.002f,z),v.r*w,-v.n*.005f,joint);
   for(float s:{-1.f,1.f})for(float x=v.door+s*.5f*size;abs(x)<w*.5f;x+=s*size)
    m.rect(p(x,.002f,d*.5f),v.r*.004f,-v.n*d,joint);
   for(float s:{-1.f,1.f}){
    m.pane(p(s*(w*.5f-.147f),.005f,d*.5f),v.r*.467f,-v.n*d,{0x231e14,SHADOW,2});
   }
   m.pane(p(0,.005f,d-.136f),v.r*w,-v.n*.514f,{0x211c17,SHADOW,2});
  }
  float a=v.gap+.158f,x=v.door;
  auto l=::at(p(x-a*.5f,0,-Lot::ramp),v.left),r=::at(p(x+a*.5f,0,-Lot::ramp),v.right);
  auto b=p(x-a*.5f,0,0),c=p(x+a*.5f,0,0);
  m.quad(l,r,c,b,{0x968e82,STONE},{0,0},{a*.59f,.38f});
  // Follow the measured crossfall all the way to the end of the ramp.
  m.quad(l-Y*.231f,b-Y*.231f,b,l,{0x716b64,STONE});
  m.quad(c-Y*.231f,r-Y*.231f,r,c,{0x716b64,STONE});
  for(float t:{.067f,.21f,.31f}){
   float k=.015f;
   auto low=mix(l,c,t)+Y*.003f,high=mix(l,c,t+k)+Y*.003f;
   m.quad(mix(l,b,t)+Y*.003f,low,high,mix(l,b,t+k)+Y*.003f,edge);
   m.quad(low,mix(r,c,t)+Y*.003f,mix(r,c,t+k)+Y*.003f,high,edge);
  }
  box(x,.005f,.067f,a,.018f,.183f,metal);
  for(float z:{.02f,.071f,.121f})box(x,.014f,z,a-.051f,.009f,.014f,edge);
  float mat=min(1.09f,v.gap-.075f);
  auto cloth=v.seven?0x005143:v.tech()?0x162c42:v.food()?0x682524:v.arcade?0x3e234d:
             v.trade==Beauty?0x375b48:v.footwear?0x4e3b2b:0x243133;
  box(x,.008f,.574f,mat,.012f,.703f,cloth);
  if(lod){
   for(int j=0;j<22;j++)box(x,.016f,.257f+.029f*j,mat-.024f,.004f,.011f,rgb(cloth)*1.25f);
   string text=v.seven?"7-Eleven":v.tech()?"5G":v.food()?"歡迎光臨":v.arcade?"CATCH!":
               v.footwear?"SHOES":v.supermarket?"超級市場":"WELCOME";
   m.text(p(x,.021f,.568f),v.r,-v.n,v.tech()?.258f:.143f,text,{v.tech()?0x88cfffu:0xede4ccu,LABEL,.061f},mat-.147f);
   if(v.seven)for(float t:{.322f,.733f}){
    box(x,.021f,t,mat-.076f,.005f,.026f,0xe64624);
    box(x,.021f,t+.041f,mat-.076f,.005f,.023f,0xf79121);
   }
   if(v.tech()||v.boutique())for(float s:{-.46f,.46f})
    box(x+s*mat,.021f,.574f,.013f,.004f,.634f,v.tech()?0x76ceff:0xc69b61);
  }
 }
 void ceiling()const{
  float w=v.width,d=v.depth,h=v.ceiling;
  m.rect(p(0,h,d*.5f),v.r*w,v.n*d,{v.tech()?0x566774u:v.boutique()?0x786355u:0xd7d4cbu,PLASTER,.168f},
         {0,0},{w*.36f,d*.36f});
  if(lod){
   for(float z=.515f;z<d;z+=.61f)box(0,h-.009f,z,w-.122f,.012f,.016f,0xb3b4ac);
   for(float x=.61f;x<w*.5f;x+=.61f)
    for(float s:{-1.f,1.f})box(s*x,h-.007f,d*.5f,.018f,.014f,d-.147f,0xb3b4ac);
  }
  int rows=max(1,int(round(d/2.265f))),cols=clamp(int(round(w/2.53f)),1,4);
  bool lantern=v.food()||v.trade==Bakery||v.trade==Jewellery;
  for(int j=0;j<rows;j++)for(int k=0;k<cols;k++){
   float z=d*(j+.5f)/rows,x=w*(k+.5f)/cols-.5f*w;
   Paint lamp(lantern?0xffdca1:v.tech()?0xbadfff:v.arcade?0xffc7ea:v.bright()?0xfff7e9:0xffe6c1,PLAIN,1.48f);
   auto q=p(x,h-.087f,z);
   if(lantern){
    auto b=q-Y*.347f;
    m.rod(q+Y*.088f,b,.013f,edge,5);
    m.tube(b,b-Y*.175f,.058f,.201f,{0x9a5c2a,METAL},lod?12:6,false);
    m.circle(b-Y*.18f,v.r*.191f,v.n*.191f,lamp,lod?12:6);
   }else if(v.tech()||v.boutique()){
    box(x,h-.039f,z,.053f,.069f,d/rows-.148f,edge);
    for(float a:{-.288f,.288f}){
     auto b=q+v.n*a;
     m.rod(b+Y*.037f,b-Y*.097f,.067f,edge,lod?10:6);
     m.circle(b-Y*.101f,v.r*.057f,v.n*.057f,lamp,lod?10:6);
    }
   }else{
    float span=v.bright()?1.411f:1.101f;
    box(x,h-.043f,z,.271f,.085f,span+.039f,metal);
    box(x,h-.091f,z,.242f,.02f,span,0xf2eee6);
    for(float s:{-.057f,.057f})box(x+s,h-.112f,z,.098f,.033f,span-.056f,lamp);
    if(lod)for(float t:{-.48f,.48f})box(x,h-.106f,z+span*t,.247f,.044f,.017f,0xb8b4ac);
   }
   m.light(q-Y*(lantern?.641f:.294f),
           lantern?vec3(1.219f,.713f,.334f):v.tech()?vec3(.49f,.753f,1.136f):
           v.arcade?vec3(.703f,.369f,.742f):v.trade==Beauty?vec3(.811f,.969f,.827f):
           v.bright()?vec3(.937f,.875f,.783f):vec3(.967f,.765f,.523f),4.247f);
  }
  if(lod&&w>3.64f){
   // Air conditioning cassette and separate return grille.
   for(float z=d*.57f;z<d-.59f;z+=4.71f){
    float x=cols==1?.281f*w:cols%2?w/(2*cols):0.f;
    box(x,h-.049f,z,.737f,.089f,.737f,0xeeeae0);
    box(x,h-.097f,z,.658f,.023f,.658f,0x465152);
    box(x,h-.114f,z,.546f,.025f,.546f,0xd1d2c9);
    for(int k=-5;k<=5;k++)box(x,h-.129f,z+.041f*k,.417f,.008f,.019f,0x9e9c92);
   }
  }
  // The door wash is separate from the lamp nearest the entrance.
  if(v.seven){
   m.light(p(v.door,v.head()-.074f,.284f),vec3(.584f,.59f,.515f),3.57f);
  }else m.light(p(v.door,v.head()-.192f,.471f),v.tech()?vec3(.173f,.353f,.576f):vec3(.547f,.379f,.213f),3.57f);
 }
 // Suspend the department signs over the first metre of each island.
 // They face shoppers entering the shop and people returning to the till.
 void aisles()const{
  if(!v.supermarket||v.ceiling<2.77f)return;
  int i=0;
  for(auto&piece:v.furniture){
   if(piece.kind!=Fixture::Island)continue;
   float x=piece.x,z=piece.z-.5f*piece.w+.389f;
   float y=min(v.ceiling-.368f,2.452f),w=1.042f;
   auto center=p(x,y,z);
   for(float s:{-.342f,.342f})
    box(x+s,(v.ceiling+y+.137f)*.5f,z,.008f,v.ceiling-y-.137f,.008f,metal);
   box(x,y,z,w,.314f,.047f,edge);
   for(float s:{1.f,-1.f}){
    vec3 n=v.n*s,r=v.r*s;
    auto front=center+n*.029f;
    m.rect(front,r*(w-.019f),Y*.298f,{0xf4eedf,PLAIN,.293f});
    m.rect(front-r*.361f+n*.004f,r*.281f,Y*.297f,belt);
    m.text(front-r*.361f+n*.009f,r,Y,.176f,"0"+to_string(i+1),letter,.252f);
    m.text(front+r*.137f+Y*.061f+n*.005f,r,Y,.112f,i%2?"乾貨":"零食",{0x192f3b,LABEL,.108f},.692f);
    m.text(front+r*.137f-Y*.063f+n*.005f,r,Y,.071f,i%2?"NOODLES":"SNACKS",{0x264456,LABEL,.136f},.692f);
   }
   ++i;
  }
 }
 // A small display card is attached to one pane. Technical and medical
 // shops keep the lower window clear for the equipment behind it.
 void offer(float x,float width)const{
  float a=min(.518f,width-.211f);
  if(a<.244f)return;
  float y=1.469f;
  if(v.tech()){
   box(x,y,-.021f,a,a*1.41f,.011f,{0x102e52,PLAIN,.318f});
   box(x,y+a*.28f,-.031f,a*.938f,a*.778f,.014f,{0x125993,PLAIN,.597f});
   m.text(p(x,y+a*.328f,-.041f),v.r,Y,a*.578f,"5G",{0xc4f6ff,LABEL,.973f},a*.823f);
   m.text(p(x,y-a*.188f,-.033f),v.r,Y,a*.133f,"PREPAID SIM",{0xfffdf5,LABEL,.713f},a*.832f);
   m.text(p(x,y-a*.466f,-.034f),v.r,Y,a*.293f,"$98",{0xffcd48,LABEL,.703f},a*.905f);
  }else if(v.arcade||v.footwear||v.trade==Beauty){
   u32 base=v.arcade?0x442162:v.footwear?0x862d13:0xe9f3dc;
   u32 light=v.arcade?0xff9ddf:v.footwear?0xffecd4:0x264f32;
   u32 accent=v.arcade?0x6bebff:v.footwear?0xffca65:0x74955c;
   auto title=v.arcade?"夾公仔":v.footwear?"新貨上市":"護膚";
   auto line=v.arcade?"PLAY":v.footwear?"NEW":"SKIN";
   box(x,y,-.021f,a,a*1.173f,.017f,{base,PLAIN,.252f});
   for(float s:{-.509f,.509f})box(x,y+a*s,-.033f,a*.843f,a*.033f,.016f,{accent,PLAIN,.559f});
   m.text(p(x,y+a*.146f,-.039f),v.r,Y,.297f*a,line,{light,LABEL,.776f},a*.83f);
   m.text(p(x,y-a*.226f,-.039f),v.r,Y,.175f*a,title,{light,LABEL,.574f},a*.758f);
  }else if(v.trade==Pharmacy){
   box(x,y,-.021f,a,a*1.33f,.011f,{0xf4efe7,PLAIN,.337f});
   box(x,y+.135f*a,-.029f,a*.73f,a*.243f,.011f,{0x008263,PLAIN,.57f});
   box(x,y+.135f*a,-.029f,a*.243f,a*.73f,.011f,{0x008263,PLAIN,.57f});
   m.text(p(x,y-a*.429f,-.031f),v.r,Y,a*.211f,"PHARMACY",{0x07503f,LABEL,.26f},a*.855f);
  }
 }
 void safety(float x,float width,float z)const{
  if(v.tech()){
   box(x,.934f,z,width,.096f,.008f,{0x2466a5,PLAIN,.23f});
   box(x,1.008f,z,width,.021f,.008f,{0xafddff,PLAIN,.421f});
   int n=clamp(int(width/.376f),1,10);
   for(int j=0;j<n;j++)
    m.text(p(x+width*((j+.5f)/n-.5f),.934f,z-.006f),v.r,Y,.057f,"5G",{0xe8faff,LABEL,.539f},.126f);
  }else if(v.boutique()){
   box(x,1.105f,z,width,.016f,.007f,metal);
   box(x,1.14f,z,width,.006f,.007f,metal);
  }else if(v.seven){
   box(x,1.096f,z,width,.054f,.008f,belt);
   box(x,1.135f,z,width,.017f,.008f,convenience::orange);
   box(x,1.057f,z,width,.017f,.008f,convenience::red);
   if(lod&&width>.345f){
    int n=clamp(int(width/.506f),1,7);
    for(int k=0;k<n;k++){
     float u=x+width*((k+.5f)/n-.5f);
     m.text(p(u,1.096f,z-.006f),v.r,Y,.039f,"7-ELEVEN",{0xfffce9,LABEL,.239f},.254f);
    }
   }
  }else box(x,1.089f,z,width,.046f,.008f,belt);
 }
 void pane(float x,float y,float z,float w,float h)const{
  // UVs in metres keep the raindrops attached to the sliding glass.
  m.pane(p(x,y,z),v.r*w,Y*h,{opposite,47,-1},{w,h});
 }
 void glazing()const{
  float w=v.width,h=v.front,head=v.head(),x=v.door;
  Paint orange(convenience::surround,PLAIN,.196f);
  for(float side:{-1.f,1.f}){
   float a=side<0?v.leftPier:v.rightPier;
   if(a<=.001f)continue;
   float axis=side*(w+a)*.5f;
   box(axis,h*.5f-.177f,.027f,a+.014f,h+.364f,.167f,{0x676863,STONE});
   box(axis,h*.5f,-.062f,a,.997f*h,.019f,v.seven?orange:edge);
   box(axis,.106f,-.076f,a,.151f,.023f,metal);
   if(a>.348f&&v.trade==Grocery){
    float width=min(a-.081f,.565f);
    print(m,p(axis,1.473f,-.079f),v.r*width,Y*(width*1.638f),v.offer(side>0?9:10),.207f);
   }
  }
  // Sidelights are fixed. The two leaves run behind them on a separate
  // channel, with enough clearance for the brush seals at the jambs.
  box(0,h-.027f,0,w,.054f,.122f,edge);
  float track=x+v.slide()*v.gap*.5f;
  box(track,head+.031f,.051f,2*v.gap+.095f,.119f,.188f,v.tech()?edge:metal);
  box(x,head-.022f,.036f,v.gap+.045f,.021f,.131f,edge);
  if(v.seven){
   // Coloured wrap on the fixed transom. Leave the header sensor and
   // the sliding leaves on the separate planes of the door assembly.
   float height=min(.161f,h-head+.011f),y=head-.025f+height*.5f;
   box(0,y,-.041f,w-.043f,height,.019f,orange);
   box(0,head-.024f,-.053f,w-.051f,.012f,.018f,metal);
   if(lod&&height>.108f)for(float t:{-1.f,1.f}){
    float side=w*.5f-t*x-v.gap*.5f;
    if(side>.754f)m.text(p(x+t*(v.gap+side)*.5f,y,-.054f),v.r,Y,.095f,
                         "7-ELEVEN  便利店",{0xfff7df,LABEL,.364f},side-.278f);
   }
  }
  box(x,head+.046f,-.062f,.243f,.063f,.051f,edge);
  box(x+.084f,head+.042f,-.09f,.016f,.011f,.006f,{0x65ce77,PLAIN,1.127f});
  if(h>head+.11f){
   pane(x,(h+head+.09f)*.5f,.016f,v.gap,h-head-.09f);
   box(x,h-.082f,.186f,v.gap*.63f,.143f,.084f,{0x006a48,PLAIN,.317f});
   m.text(p(x,h-.082f,.233f),-v.r,Y,.105f,"出口  EXIT",{0xebf9e3,LABEL,.95f},v.gap*.54f);
   m.text(p(x,h-.082f,.139f),v.r,Y,.103f,v.seven?"24 HOURS":"WELCOME",{0xdbf8de,LABEL,.838f},v.gap*.523f);
  }
  // Colour through the glass shows from the pavement and the store.
  for(float s:{-1.f,1.f}){
   float side=w*.5f-s*x-v.gap*.5f;
   float x0=x+s*(v.gap+side)*.5f;
   box(s*(w*.5f-.047f),h*.5f-.14f,.014f,.113f,h+.312f,.138f,edge);
   if(v.seven){
    // Powder-coated aluminium cheeks finish in steel kick plates. The
    // bright reveal stops outside the entire swept width of the leaves.
    float a=min(.192f,.231f*side),axis=s*(w-a)*.5f;
    box(axis,h*.5f+.059f,-.064f,a,h-.121f,.033f,orange);
    box(axis,.064f,-.063f,a,.126f,.036f,metal);
    box(s*(w*.5f-a),h*.5f,-.053f,.014f,h,.051f,metal);
    box(x+s*(v.gap*.5f+.039f),h*.5f,.006f,.074f,h,.063f,orange);
    box(x+s*(v.gap*.5f+.009f),h*.5f,-.031f,.013f,h,.018f,metal);
   }else{
    box(s*(w*.5f-.061f),h*.5f,-.063f,.024f,h,.015f,metal);
    box(x+s*(v.gap*.5f+.026f),h*.5f,.006f,.049f,h,.063f,metal);
   }
   box(x0,-.116f,.003f,side,.446f,.098f,{0x766e61,STONE});
   box(x0,.124f,.004f,side,.079f,.081f,metal);
   pane(x0,(h+.15f)*.5f,.011f,side-.041f,h-.15f);
   safety(x0,side-.114f,-.008f);
   if(v.trade==Grocery||v.food())box(x0,.378f,-.008f,side-.112f,.046f,.008f,belt);
   if(v.seven){
    box(x0,.417f,-.009f,side-.111f,.019f,.008f,convenience::orange);
    box(x0,.339f,-.009f,side-.111f,.019f,.008f,convenience::red);
    if(s>0&&side>.928f){
     float u=x+v.gap*.5f+.572f;
     box(u,1.57f,-.022f,.296f,.317f,.009f,belt);
     m.rect(p(u,1.57f,-.029f),v.r*.251f,Y*.267f,0xfffcf6);
     convenience::Mark{m,p(u,1.57f,-.033f),v.r,.215f}.paint(false);
    }
   }
   int count=int(side/1.49f);
   for(int k=1;k<=count;k++)
    box(x0+side*(float(k)/(count+1)-.5f),h*.5f,.003f,.023f,h,.047f,metal);
   if(v.trade==Grocery||v.trade==Bakery||v.trade==Fruit){
    RNG rng(v.id()+(s>0?517:3811));
    float size=min(.394f,side-(v.seven?.287f:.197f));
    int ads=clamp(int((side-(v.seven?.165f:0.f))/.546f),1,v.seven||v.supermarket?3:2);
    // Distinct offers on either side of the door. A small roll and
    // translucent mounting strips break up the computer-perfect grid.
    for(int k=0;k<ads;k++){
     float x1=x0+s*((k+.5f-.5f*ads)*(size+.052f)-(v.seven?.043f:0.f)),y=rng.range(.704f,.74f);
     float tilt=rng.range(-.023f,.023f);
     vec3 axis=unit(v.r+Y*tilt),up=unit(Y-v.r*tilt),q=p(x1,y,-.021f);
     m.box3(q,axis*(size+.017f),up*(size*1.41f+.014f),v.n*.006f,0xf4efe6);
     int slot=(s>0?3:0)+k;
     print(m,q+v.n*.006f,axis*size,up*(size*1.41f),v.offer(slot),.167f);
     print(m,q-v.n*.006f,-axis*size,up*(size*1.41f),v.offer(slot+5),.091f,.852f);
     if(lod>=1)for(float t:{-.389f,.389f})
      m.rect(q+axis*(size*t)+up*(size*.719f)+v.n*.01f,axis*.052f,up*.031f,0xddd4b5);
    }
   }
   if(s<0)offer(x0,side);
   if(s==1.f){
    float pos=x+s*(v.gap*.5f+.247f);
    box(pos,1.592f,-.017f,.278f,.163f,.008f,{0x113c39,PLAIN,.284f});
    m.text(p(pos,1.59f,-.024f),v.r,Y,.081f,v.seven?"24 HRS":"OPEN",{0xffe7a9,LABEL,.911f},.225f);
    m.text(p(pos,1.59f,-.009f),-v.r,Y,.073f,"出口",{0xfff5df,LABEL,.762f},.225f);
    if(lod&&v.trade==Grocery){
     // Small payment stickers are on the fixed pane, clear of the leaf.
     box(pos,1.406f,-.018f,.269f,.135f,.009f,0xecede2);
     box(pos-.062f,1.407f,-.025f,.117f,.105f,.006f,0x14648b);
     box(pos+.062f,1.407f,-.025f,.117f,.105f,.006f,0x196947);
     m.text(p(pos-.062f,1.408f,-.031f),v.r,Y,.046f,"PAY",{0xfff6e2,LABEL,.284f},.097f);
     m.text(p(pos+.062f,1.408f,-.031f),v.r,Y,.047f,"現金",{0xfff6e2,LABEL,.284f},.101f);
    }
   }
  }
 }
 void leaves(float opening,bool automatic=true)const{
  int single=v.slide();
  float w=(single?1.f:.5f)*v.gap,h=v.head()-.056f,z=.083f,y=h*.5f+.023f;
  for(float s:{-1.f,1.f}){
   if(single&&s!=single)continue;
   float x=v.door+s*w*((single?0.f:.5f)+opening);
   pane(x,y,z,w-.027f,h-.084f);
   for(float side:{-1.f,1.f}){
    box(x+side*(w-.027f)*.5f,y,z,.026f,h,.045f,metal);
    box(x+side*(w-.005f)*.5f,y,z,.007f,h,.037f,edge);
   }
   box(x,.071f,z,w,.099f,.049f,v.tech()?edge:metal);
   box(x,h-.008f,z,w,.059f,.049f,metal);
   safety(x,w-.039f,z);
   if(v.boutique()||v.tech()||!automatic){
    float handle=x-s*(w*.5f-.092f);
    for(float a:{-.029f,.049f}){
     m.rod(p(handle,.904f,z+a),p(handle,1.298f,z+a),.013f,metal,7);
     for(float y:{.94f,1.259f})box(handle,y,z+a*.5f,.024f,.023f,abs(a),metal);
    }
   }
   auto sticker=v.seven?0x016243u:v.tech()?0x123660u:v.food()?0x992319u:
                v.arcade?0x90295bu:v.trade==Beauty?0x245732u:v.boutique()?0x432d24u:0x123344u;
   box(x,1.444f,z,.259f,.117f,.011f,{sticker,PLAIN,.17f});
   for(float side:{1.f,-1.f}){
    vec3 dir=v.r*side;
    auto q=p(x,1.444f,z-side*.008f);
    m.text(q,dir,Y,.069f,automatic?"自動":"OPEN",{0xfffbda,LABEL,.39f},.133f);
    vec3 a=q+v.r*(s*.081f),b=a+v.r*(s*.032f);
    m.tri(a-Y*.023f,b,a+Y*.023f,0xfffcdd);
   }
  }
 }
 void clerk(const Crowd&crowd,vec3 eye,float seconds,int quality)const{
  if(!lod)return;
  for(auto&piece:v.furniture){
   if(piece.kind!=Fixture::Checkout)continue;
   FixtureMesh counter(m,v,piece,lod);
   if(!counter.staffed())return;
   auto q=counter.attendant();
   float d=distance(eye,q);
   if(d<.48f||d>12.41f)return;
   RNG rng(piece.id+1299);
   bool female=rng.yes(.57f);
   float phase=seconds*rng.range(.143f,.219f)+rng.f();
   int detail=Crowd::level(d*(quality>=2?1.f:1.47f));
   if(v.trade==Cafe){
    vec3 dir=unit(counter.n+v.n*rng.range(.09f,.31f));
    crowd.people[female].draw(m,q,{out(dir),Y,dir},phase,piece.id,female,detail,Cycle::Idle,0,true);
   }else{
#ifdef HARBOUR_FILM_MASTER
    if(night_walker::checkout(crowd,counter))continue;
#endif
    Cashier sale(crowd.people[female],female,phase,counter.tillX());
    sale.draw(crowd,counter,piece.id,female,detail,phase);
   }
  }
 }
 void build()const{
  wall();floor();ceiling();aisles();glazing();
  for(auto&piece:v.furniture)FixtureMesh(m,v,piece,lod).build();
 }
};
} // namespace retail
