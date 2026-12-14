#pragma once
#include "ferry_arcade.hpp"
#include "shop_goods.hpp"

namespace ferry::arcade {
// Small first-floor concessions face both measured galleries. Back walls,
// soffits and serving counters stop short of the through walk and its rails.
// The large illuminated surfaces survive beyond reading distance. Individual
// price boards, signs and merchandise use the existing atlas only on foot.
struct Counter : ultra_street::Bench {
 using Bench::Bench;
 struct Finish {u32 fascia,back,top;const char*zh;const char*en;};
 static constexpr Finish finishes[]={
  {0x20463b,0xb0835f,0xe7d7b6,"咖啡","COFFEE"},
  {0x982e1c,0xe0b476,0xf6ebdc,"涼茶","HERBAL TEA"},
  {0x805129,0xe3c7a6,0xffddb4,"餅店","BAKERY"},
  {0x295771,0xc0d8da,0xeaf0e7,"小食","SNACKS"},
  {0x783129,0xeecca5,0xfde5bb,"冰室","MILK TEA"},
  {0x245d4e,0xb4c3a3,0xf2eed9,"鮮果汁","FRESH JUICE"}
 };
 // Alternate service bays with glazed exhibition cases. The simple
 // double-ended profile is an in-world graphic, visible from both walks.
 void exhibit(int style,bool close)const{
  Paint ivory(0xe4ddca,ARCADE_PLASTER,.852f),ink(0x263e42,PLAIN,.217f);
  Paint trim(0x666d63,METAL),paper(0xfaf1d5,PLAIN,.524f);
  box(0,1.58f,-.5f,7.39f,3.349f,.87f,ivory);
  if(!close)return;
  for(float x:{-3.49f,3.49f})box(x,1.58f,-.03f,.167f,3.349f,.174f,ivory);
  box(0,.122f,-.037f,7.39f,.293f,.135f,trim);
  box(0,2.668f,.064f,5.896f,.148f,.447f,trim);
  m.rect(at(0,2.579f,.157f),r*5.49f,n*.157f,{0xffedcc,LUMINAIRE,.864f});
  box(0,1.728f,.01f,5.811f,1.715f,.123f,ink);
  if(style==6){
   face(-1.741f,1.734f,.093f,2.184f,1.564f,paper);
   if(!db.glyphs.empty()){
    label(-1.741f,1.921f,.109f,1.571f,.346f,"天星小輪",0x284a43);
    label(-1.741f,1.519f,.109f,1.676f,.228f,"STAR FERRY",0x284a43);
   }
   for(float h:{1.557f,1.873f}){
    face(1.034f,h,.101f,2.511f,.296f,paper);
    for(int j=-5;j<=5;j++)face(1.034f+j*.212f,h,.113f,.159f,.186f,ink);
   }
   face(1.034f,2.135f,.098f,.468f,.298f,paper);
   face(1.034f,2.279f,.108f,.603f,.111f,trim);
   m.quad(at(-.096f,1.213f,.103f),at(2.164f,1.213f,.103f),
          at(2.572f,1.431f,.103f),at(-.504f,1.431f,.103f),paper);
  }else if(!db.glyphs.empty()){
   label(0,1.973f,.098f,4.331f,.397f,"香港海事博物館",0xffedca,.759f);
   label(0,1.531f,.098f,4.778f,.301f,"HONG KONG MARITIME MUSEUM",0xffedca,.681f);
   face(0,1.243f,.094f,4.916f,.023f,paper);
  }
  m.pane(at(0,1.728f,.131f),r*5.758f,Y*1.698f,{0x90bdbc,73,.058f});
 }
 void draw(int style,bool close)const{
  if(style>=6){exhibit(style,close);return;}
  const auto&f=finishes[style];
  Paint sign(f.fascia,PLAIN,.406f),wall(f.back,PLAIN,.314f),top(f.top,PLAIN,.283f);
  Paint dark(0x302a25,PLAIN,.113f),brass(0xa7885d,METAL,.098f);
  Paint glow(0xffedc4,LUMINAIRE,1.08f);
  constexpr float width=7.39f,edge=width*.5f;
  face(0,1.612f,-1.36f,width,3.349f,wall);
  box(0,.382f,-.21f,width,1.106f,.374f,sign);
  box(0,2.911f,-.669f,width,.623f,1.614f,sign);
  box(-edge,1.765f,-.73f,.189f,1.686f,1.52f,top);
  box(0,.934f,-.209f,width,.089f,.54f,top);
  if(!close){
   face(0,2.386f,-1.32f,5.74f,.167f,glow);
   face(0,2.865f,.148f,2.819f,.226f,top);
   return;
  }
  face(0,2.628f,.149f,width-.12f,.042f,brass);
  face(0,3.133f,.149f,width-.12f,.048f,brass);
  m.rect(at(0,2.581f,-.735f),r*6.92f,n*.139f,glow);
  m.rect(at(0,2.576f,-.064f),r*6.961f,n*.081f,glow);
  for(float x:{-3.46f,3.46f})box(x,1.746f,-.095f,.073f,1.672f,.099f,brass);
  if(!db.glyphs.empty()){
   label(-.881f,2.891f,.164f,1.48f,.473f,f.zh,0xffedd1,.936f);
   label(.995f,2.885f,.164f,2.029f,.309f,f.en,0xfff3e5,.863f);
  }
  // Lit menu above the back bench. Individual products use the same print
  // as the street shops, including its non-bleeding atlas margins.
  for(int j=0;j<3;j++){
   float x=(j-1)*.86f;
   box(x,2.087f,-1.276f,.791f,.763f,.148f,dark);
   retail::print(m,at(x-.164f,2.088f,-1.192f),r*.315f,Y*.638f,55+(style*3+j)%11,.451f);
   for(int l=0;l<5;l++)
    face(x+.156f,2.316f-.115f*l,-1.191f,.297f-.029f*((j+l)%4),.031f,top);
  }
  for(int i=0;i<2;i++){
   float x=i?2.36f:-2.36f;
   box(x,1.748f,-1.268f,1.708f,1.434f,.163f,dark);
   for(int j=0;j<3;j++){
    float y=1.106f+j*.421f;
    box(x,y,-1.072f,1.74f,.042f,.325f,brass);
    face(x,y+.378f,-1.154f,1.655f,.036f,glow);
    int cell=(style*7+j*3+9*i)%33;
    for(int col=0;col<8;col++){
     float h=.271f+.023f*((style+col/3+j)%3);
     retail::print(m,at(x+(col-3.5f)*.194f,y+h*.5f+.026f,-.986f),r*.161f,Y*h,(cell+col/3)%33,.302f);
    }
   }
  }
  // Service opening and a short glazed merchandising case with changeable
  // cold drinks on two levels. Keep the centre of each counter open.
  float x=style%2?2.163f:-2.163f;
  box(x,1.572f,-.193f,1.842f,.089f,.506f,top);
  for(float dx:{-.886f,.886f})box(x+dx,1.241f,-.19f,.036f,.584f,.469f,brass);
  box(x,1.245f,-.173f,1.779f,.033f,.466f,top);
  m.pane(at(x,1.249f,.072f),r*1.76f,Y*.533f,{0x7ab5b5,73,.086f});
  for(int j=0;j<2;j++)for(int l=0;l<12;l++){
   float height=.199f+.014f*((style+l/4+j)%3);
   int cell=(style*3+j+l/4)%22;
   retail::print(m,at(x+(l-5.5f)*.134f,.991f+j*.275f+height*.5f,.031f),r*.113f,Y*height,cell,.287f);
  }
  // Payment terminal and a pair of tall thermos dispensers.
  box(-x*.52f,1.131f,-.193f,.315f,.296f,.204f,dark);
  face(-x*.52f,1.171f,-.083f,.261f,.122f,{0x7297a5,PLAIN,.412f});
  for(int i=0;i<2;i++){
   auto p=at(-x+(i-.5f)*.418f,.981f,-.163f);
   m.tube(p,p+Y*.453f,.136f,.15f,i?brass:dark,8);
   m.tube(p+Y*.453f,p+Y*.501f,.156f,.149f,top,8);
   m.box(p+n*.141f+Y*.198f,r,.047f,.042f,.105f,dark);
  }
 }
};
inline void gallery(Mesh&m,bool close){
 // The internal counter line is estimated from the outline of the two
 // paths. Leave both stairwells clear past the last counter at each end.
 constexpr float half=6.f*7.39f;
 m.box(point(0,14.934f,0),axis,half*2,3.617f,6.122f,{0x80684f,PLAIN,.216f});
 m.box(point(0,13.269f,0),axis,half*2,.312f,11.284f,{0xe0d4c3,PLAIN,.157f});
 // A mix of retail and display bays, with the museum at the east end
 // and coffee on the west. Individual tenants and fittings are illustrative.
 constexpr int bays[2][12]={{6,1,0,4,6,2,5,7,3,7,1,7},{6,3,6,0,2,5,4,7,1,3,5,7}};
 for(float side:{-1.f,1.f}){
  for(int i=0;i<12;i++){
   float x=(i-5.5f)*7.39f;
   int style=bays[side>0][i];
   Counter{m,point(x,13.448f,side*4.434f),axis*side}.draw(style,close);
  }
  m.box(point(side*half,15.061f,0),axis,.188f,3.311f,9.118f,{0xe1d6c6,ARCADE_PLASTER,.829f});
 }
}
}
