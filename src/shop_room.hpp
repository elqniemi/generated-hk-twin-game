#pragma once
#include "shop_access.hpp"
#include "shop_fixtures.hpp"
#include "citizens.hpp"

namespace retail {
// One retained mesh per visible shop. The motor, glass leaves and clerk
// are the only parts that need to be rebuilt during a walk.
struct RoomMesh {
 Mesh&m;
 const Plan&v;
 int lod;
 Paint metal={0x989d99,METAL},edge={0x373f41,METAL},belt,letter;
 RoomMesh(Mesh&m,const Plan&v,int lod):m(m),v(v),lod(lod),
   belt(v.seven?0x00835a:v.colors.bg,PLAIN,.14f),
   letter(v.seven?0xfff7dc:v.colors.ink,LABEL,.56f){}
 vec3 p(float x,float y,float z)const{return v.at(x,y,z);}
 void box(float x,float y,float z,float w,float h,float d,Paint c)const{
  m.box(p(x,y,z),v.r,w,h,d,c);
 }
 void wall()const{
  float w=v.width,d=v.depth,h=v.ceiling;
  Paint plaster(v.food()?0xe2c9a1:v.bright()?0xebebe3:0xdbcdbb,PLASTER,.036f);
  Paint base(v.food()?0x634738:0x575958,METAL);
  // A continuous structural reveal bridges the old opening to the
  // ceiling. The exterior light box still uses the measured signwriter.
  if(h>v.front+.001f)box(0,(h+v.front)*.5f,.037f,w,h-v.front,.147f,edge);
  box(0,h*.5f,d-.04f,w,h+.16f,.08f,plaster);
  box(0,.089f,d-.089f,w,.173f,.017f,base);
  for(float s:{-1.f,1.f}){
   box(s*(w*.5f-.039f),h*.5f,d*.5f,.082f,h+.17f,d,plaster);
   box(s*(w*.5f-.091f),.084f,d*.5f,.019f,.167f,d,base);
   box(s*(w*.5f-.103f),h-.384f,d*.5f,.041f,.363f,d-.14f,belt);
   box(s*(w*.5f-.107f),h-.563f,d*.5f,.041f,.019f,d-.162f,metal);
  }
  box(0,h-.388f,d-.107f,w-.18f,.389f,.046f,belt);
  signText(m,p(0,h-.388f,d-.163f),v.r,w-.521f,.287f,v.name,letter);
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
  m.rect(p(0,0,d*.5f),v.r*w,-v.n*d,{v.food()?0xcfac87u:v.bright()?0xdfdaceu:0xc2b59eu,TERRAZZO,.051f},
         {0,0},{w*.334f,d*.334f});
  if(lod){
   Paint joint(v.food()?0x86674c:0x9d978c);
   // Grout is laid out from the door, not from the surveyed tiles.
   float size=v.food()?.478f:.594f;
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
  auto b=p(x-a*.5f,.008f,0),c=p(x+a*.5f,.008f,0);
  m.quad(l,r,c,b,{0x968e82,STONE},{0,0},{a*.59f,.38f});
  // Follow the measured crossfall all the way to the end of the ramp.
  m.quad(l-Y*.231f,b-Y*.231f,b,l,{0x716b64,STONE});
  m.quad(c-Y*.231f,r-Y*.231f,r,c,{0x716b64,STONE});
  for(float t:{.067f,.21f,.31f}){
   float k=.015f;
   m.quad(mix(l,b,t)+Y*.003f,mix(r,c,t)+Y*.003f,mix(r,c,t+k)+Y*.003f,mix(l,b,t+k)+Y*.003f,edge);
  }
  box(x,.005f,.067f,a,.018f,.183f,metal);
  for(float z:{.02f,.071f,.121f})box(x,.014f,z,a-.051f,.009f,.014f,edge);
  float mat=min(1.09f,v.gap-.075f);
  box(x,.008f,.574f,mat,.012f,.703f,0x243133);
  if(lod){
   for(int j=0;j<22;j++)box(x,.016f,.257f+.029f*j,mat-.024f,.004f,.011f,0x39464a);
   m.text(p(x,.021f,.486f),v.r,-v.n,.113f,"WELCOME",{0xddd4bb,LABEL,.031f},mat-.173f);
  }
 }
 void ceiling()const{
  float w=v.width,d=v.depth,h=v.ceiling;
  m.rect(p(0,h,d*.5f),v.r*w,v.n*d,{0xd7d4cb,PLASTER,.216f},{0,0},{w*.36f,d*.36f});
  if(lod){
   for(float z=.515f;z<d;z+=.61f)box(0,h-.009f,z,w-.122f,.012f,.016f,0xb3b4ac);
   for(float x=.61f;x<w*.5f;x+=.61f)
    for(float s:{-1.f,1.f})box(s*x,h-.007f,d*.5f,.018f,.014f,d-.147f,0xb3b4ac);
  }
  int rows=max(1,int(round(d/2.265f))),cols=clamp(int(round(w/2.53f)),1,4);
  bool lantern=v.food()||v.trade==Bakery||v.trade==Jewellery;
  for(int j=0;j<rows;j++)for(int k=0;k<cols;k++){
   float z=d*(j+.5f)/rows,x=w*(k+.5f)/cols-.5f*w;
   Paint lamp(lantern?0xffdca1:v.bright()?0xfff6e2:0xffe6c1,PLAIN,1.48f);
   auto q=p(x,h-.087f,z);
   if(lantern){
    auto b=q-Y*.347f;
    m.rod(q+Y*.088f,b,.013f,edge,5);
    m.tube(b,b-Y*.175f,.058f,.201f,{0x9a5c2a,METAL},lod?12:6,false);
    m.circle(b-Y*.18f,v.r*.191f,v.n*.191f,lamp,lod?12:6);
   }else{
    float span=v.bright()?1.411f:1.101f;
    box(x,h-.043f,z,.271f,.085f,span+.039f,metal);
    box(x,h-.091f,z,.242f,.02f,span,0xf2eee6);
    for(float s:{-.057f,.057f})box(x+s,h-.112f,z,.098f,.033f,span-.056f,lamp);
    if(lod)for(float t:{-.48f,.48f})box(x,h-.106f,z+span*t,.247f,.044f,.017f,0xb8b4ac);
   }
   m.light(q-Y*(lantern?.641f:.294f),
           lantern?vec3(1.219f,.713f,.334f):v.bright()?vec3(.973f,.897f,.753f):vec3(.967f,.765f,.523f),4.247f);
  }
  if(lod&&w>3.64f){
   // Air conditioning cassette and separate return grille.
   for(float z=d*.57f;z<d-.59f;z+=4.71f){
    float x=(cols%2?.28f*w:0.f);
    box(x,h-.049f,z,.737f,.089f,.737f,0xeeeae0);
    box(x,h-.097f,z,.658f,.023f,.658f,0x465152);
    box(x,h-.114f,z,.546f,.025f,.546f,0xd1d2c9);
    for(int k=-5;k<=5;k++)box(x,h-.129f,z+.041f*k,.417f,.008f,.019f,0x9e9c92);
   }
  }
  // The door wash is separate from the lamp nearest the entrance.
  m.light(p(v.door,v.head()-.192f,.471f),vec3(.547f,.379f,.213f),3.57f);
 }
 void glazing()const{
  float w=v.width,h=v.front,head=v.head(),x=v.door;
  // Sidelights are fixed. The two leaves run behind them on a separate
  // channel, with enough clearance for the brush seals at the jambs.
  box(0,h-.027f,0,w,.054f,.122f,edge);
  box(x,head+.031f,.051f,2*v.gap+.095f,.119f,.188f,metal);
  box(x,head-.022f,.036f,v.gap+.045f,.021f,.131f,edge);
  box(x,head+.046f,-.062f,.243f,.063f,.051f,edge);
  box(x+.084f,head+.042f,-.09f,.016f,.011f,.006f,{0x65ce77,PLAIN,1.127f});
  if(h>head+.11f){
   m.pane(p(x,(h+head+.09f)*.5f,.016f),v.r*v.gap,Y*(h-head-.09f),{0x8caaad,47});
   box(x,h-.082f,.186f,v.gap*.63f,.143f,.084f,{0x00835c,PLAIN,.544f});
   m.text(p(x,h-.082f,.233f),-v.r,Y,.105f,"出口  EXIT",{0xebf9e3,LABEL,.95f},v.gap*.54f);
  }
  // Colour through the glass shows from the pavement and the store.
  for(float s:{-1.f,1.f}){
   float side=w*.5f-s*x-v.gap*.5f;
   float x0=x+s*(v.gap+side)*.5f;
   box(s*(w*.5f-.047f),h*.5f-.14f,.014f,.113f,h+.312f,.138f,edge);
   box(s*(w*.5f-.061f),h*.5f,-.063f,.024f,h,.015f,metal);
   box(x+s*(v.gap*.5f+.026f),h*.5f,.006f,.049f,h,.063f,metal);
   box(x0,-.116f,.003f,side,.446f,.098f,{0x766e61,STONE});
   box(x0,.124f,.004f,side,.079f,.081f,metal);
   m.pane(p(x0,(h+.15f)*.5f,.011f),v.r*(side-.041f),Y*(h-.15f),{0x91aaac,47});
   for(float y:{.379f,1.091f})box(x0,y,-.008f,side-.116f,.046f,.008f,belt);
   if(v.seven)for(float y:{.417f,1.129f}){
    box(x0,y,-.009f,side-.111f,.019f,.008f,0xf3931c);
    box(x0,y+.024f,-.009f,side-.111f,.019f,.008f,0xe7402c);
   }
   int count=int(side/1.49f);
   for(int k=1;k<=count;k++)
    box(x0+side*(float(k)/(count+1)-.5f),h*.5f,.003f,.023f,h,.047f,metal);
   if(v.bright()||v.trade==Bakery||v.trade==Fruit){
    RNG rng(v.id()+(s>0?517:3811));
    float size=min(.394f,side-.197f);
    int ads=clamp(int(side/.546f),1,3);
    for(int k=0;k<ads;k++){
     float x1=x0+s*(k+.5f-.5f*ads)*(size+.052f),y=rng.range(.704f,.74f);
     box(x1,y,-.021f,size+.017f,size*1.41f+.014f,.006f,0xf4efe6);
     print(m,p(x1,y,-.026f),v.r*size,Y*(size*1.41f),55+rng.i(11),.167f);
    }
   }
   if(s==1.f){
    float pos=x+s*(v.gap*.5f+.247f);
    box(pos,1.592f,-.017f,.278f,.163f,.008f,{0x113c39,PLAIN,.284f});
    m.text(p(pos,1.59f,-.024f),v.r,Y,.081f,v.seven?"24 HRS":"OPEN",{0xffe7a9,LABEL,.911f},.225f);
   }
  }
 }
 void leaves(float opening,bool automatic=true)const{
  float w=.5f*v.gap,h=v.head()-.056f,z=.083f,y=h*.5f+.023f;
  for(float s:{-1.f,1.f}){
   float x=v.door+s*w*(.5f+opening);
   m.pane(p(x,y,z),v.r*(w-.027f),Y*(h-.084f),{0x90b2ad,47});
   for(float side:{-1.f,1.f}){
    box(x+side*(w-.027f)*.5f,y,z,.026f,h,.045f,metal);
    box(x+side*(w-.005f)*.5f,y,z,.007f,h,.037f,edge);
   }
   box(x,.071f,z,w,.099f,.049f,metal);
   box(x,h-.008f,z,w,.059f,.049f,metal);
   box(x,1.089f,z,w-.039f,.046f,.008f,belt);
   if(v.seven){
    box(x,1.127f,z,w-.039f,.019f,.008f,0xf3931c);
    box(x,1.151f,z,w-.039f,.019f,.008f,0xe7402c);
   }
   box(x,1.444f,z,.253f,.117f,.011f,{0x123344,PLAIN,.17f});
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
   vec3 dir=unit(counter.n+v.n*rng.range(.09f,.31f));
   crowd.people[female].draw(m,q,{out(dir),Y,dir},phase,piece.id,female,Crowd::level(d*(quality>=2?1.f:1.47f)),
                             Cycle::Idle,0,true);
  }
 }
 void build()const{
  wall();floor();ceiling();glazing();
  for(auto&piece:v.furniture)FixtureMesh(m,v,piece,lod).build();
 }
};
} // namespace retail
