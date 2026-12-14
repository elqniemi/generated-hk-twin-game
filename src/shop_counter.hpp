#pragma once
#include "shop_convenience.hpp"
#include "shop_goods.hpp"

namespace retail::convenience {
// Accessories sit within the existing checkout footprint. The moving
// wrist, package and laser are still solved against the same scan bed.
struct Counter:Goods {
 using Goods::Goods;
 void scanner(float x,float z,int lod)const{
  Paint steel(0xb7c2bd,METAL),gasket(0x1b2624),black(0x0d1319);
  // Raised bezel and rubber seal stop either side of the glass.
  for(float s:{-1.f,1.f}){
   box(x+s*.102f,.983f,z,.021f,.005f,.202f,steel);
   box(x+s*.090f,.984f,z,.004f,.005f,.161f,black);
   box(x,.983f,z+s*.09f,.183f,.005f,.022f,steel);
   box(x,.984f,z+s*.077f,.182f,.005f,.004f,black);
   if(lod>=2)for(float t:{-1.f,1.f}){
    auto q=at(x+s*.103f,.9859f,z+t*.073f);
    m.circle(q,r*.004f,-n*.004f,gasket,7);
    m.rect(q+Y*.0004f,unit(r+n*t)*.005f,unit(r*t-n)*.0011f,steel);
   }
  }
  m.rect(at(x,.986f,z+.09f),r*.038f,-n*.007f,black);
  for(float s:{-1.f,1.f})
   m.rect(at(x+s*.009f,.9865f,z+.09f),r*.013f,-n*.003f,
          s>0?Paint(0x48fb88,PLAIN,.84f):Paint(0x943332));
  if(lod<2)return;
  // A short cable runs behind the till into the scanner chassis.
  auto a=at(x-.2f,.968f,z-.056f);
  for(int j=0;j<=7;j++){
   float t=(j+.5f)/7.5f;
   auto b=at(x-.2f+.091f*t,.968f-.012f*sin(PI*t),z-.056f-.031f*sin(PI*t));
   m.rod(a,b,.0047f,black,5);a=b;
  }
 }
 void terminal(float x,float front,float mid,const string&total,int lod)const{
  Paint steel(0xb8c3c0,METAL),black(0x111a21),pad(0x19262b);
  for(float s:{-1.f,1.f}){
   box(x+s*.174f,1.213f,mid+.011f,.013f,.234f,.012f,black);
   box(x,1.213f+s*.114f,mid+.012f,.352f,.013f,.013f,black);
  }
  face(x+.139f,1.101f,mid+.02f,.017f,.004f,{0x72ffa3,PLAIN,.823f});
  label(x-.109f,1.1f,mid+.02f,.067f,.009f,"POS  01",0xd6d2c8);
  // A roll feeds across the narrow print slot while the price changes.
  float printer=x-.276f;
  box(printer,1.081f,mid,.142f,.018f,.113f,black);
  box(printer,1.091f,mid-.017f,.103f,.006f,.009f,pad);
  box(printer,1.084f,mid+.062f,.136f,.007f,.009f,steel);
  face(printer-.042f,1.058f,mid+.078f,.027f,.009f,{0x7adf87,PLAIN,.428f});
  if(lod<2)return;
  auto down=unit(n*.71f-Y),normal=unit(Y+n*1.41f);
  auto reader=at(x,1.038f,front-.085f);
  auto card=reader+normal*.018f-down*.039f;
  m.text(card-down*.013f,r,-down,.011f,"HKD",{0x122431,LABEL},.068f);
  m.text(card+down*.008f,r,-down,.019f,total,{0x0b282b,LABEL},.079f);
  for(float s:{-1.f,1.f}){
   m.box3(reader+normal*.017f+r*(s*.052f),r*.009f,down*.167f,normal*.012f,black);
   auto key=reader+normal*.024f+r*(s*.031f)+down*.058f;
   m.rect(key,r*.009f,-down*.002f,0xe9f0e2);
  }
  for(int j=0;j<7;j++){
   int col=j==6?0:j%3-1;
   auto key=reader+normal*.024f+r*(.031f*col)+down*(.014f+.022f*(j/3));
   m.text(key,r,-down,.012f,to_string(j+1),{0x2a3431,LABEL},.016f);
  }
 }
 void keys(float x,float z,int lod)const{
  for(int k=0;k<3;k++)for(int j=-4;j<=4;j++){
   auto q=at(x-.024f*j,.99464f,z+.031f*(k-1));
   Paint colour=j==4?Paint(0x5ba881):j==-4?Paint(0xd5a36d):
                (j>1||j<-1)?Paint(0xb9c5c6):Paint(0xe4ddcd);
   m.box(q,r,.019f,.0047f,.023f,colour);
   if(lod>=2){
    string glyph;
    if(j>=-1&&j<=1)glyph=to_string(k*3+j+2);
    else if(j==4)glyph=k?"OK":"00";
    else if(j==-4)glyph=k?"C":"X";
    else glyph="F"+to_string(k+1+int(abs(j)!=2)*3+int(j>0)*6);
    m.text(q+Y*.00281f,-r,n,.0105f,glyph,{0x152023,LABEL},.0154f);
   }
  }
 }
 void screen(float x,float mid,int lod)const{
  auto q=at(x,1.211f,mid-.077f);
  m.rect(q,-r*.332f,Y*.211f,{0x183339,PLAIN,.68f});
  m.rect(q+Y*.081f-n*.001f,-r*.33f,Y*.037f,{0x03624b,PLAIN,.76f});
  m.rect(q+Y*.059f-n*.001f,-r*.33f,Y*.004f,{0xe96628,PLAIN,.71f});
  m.text(q+Y*.082f-n*.002f,-r,Y,.023f,"7-ELEVEN",{0xfffce6,LABEL,.816f},.146f);
  m.text(q+Y*.082f-r*.119f-n*.002f,-r,Y,.016f,"POS  01",{0xfffce6,LABEL,.587f},.071f);
  m.rect(q-Y*.065f-n*.001f,-r*.308f,Y*.002f,{0x94bdb7,PLAIN,.631f});
  if(lod>=2)for(int j=0;j<4;j++){
   auto p=q-Y*.084f+r*(.081f*j-.1215f)-n*.002f;
   m.rect(p,-r*.073f,Y*.027f,{j?0x406367u:0x007953u,PLAIN,.578f});
   m.text(p-n*.001f,-r,Y,.014f,std::array<const char*,4>{"CASH","CARD","QTY","VOID"}[j],
          {0xe4ebd0,LABEL,.599f},.062f);
  }
 }
 void sale(float x,float mid,u32 id,const string&total,bool active)const{
  auto p=at(x,1.211f,mid-.081f);
  if(!active){
   m.text(p,-r,Y,.028f,"WELCOME",{0xc3eecc,LABEL,.617f},.293f);
   return;
  }
  constexpr const char* goods[]={"CRISPS","BBQ","SEAWEED","PEANUTS","COOKIE","CRUNCH",
                                 "PRAWN","CACAO","SWEET","CHEESE","SEA SALT"};
  m.text(p+Y*.029f+r*.069f,-r,Y,.023f,string("1  ")+goods[id%11],{0xe4e9d7,LABEL,.834f},.165f);
  m.text(p+Y*.029f-r*.094f,-r,Y,.023f,total,{0xe4e9d7,LABEL,.834f},.106f);
  m.text(p-Y*.027f,-r,Y,.039f,"HKD   "+total,{0xaef8cc,LABEL,.983f},.294f);
 }
 void buns(float x,float z,int lod)const{
  Paint steel(0x889a98,METAL),warm(0xffde9d,PLAIN,.876f);
  box(x,1.37f,z+.041f,.401f,.61f,.032f,0x44484a);
  for(float s:{-1.f,1.f}){
   box(x+s*.197f,1.36f,z+.139f,.016f,.605f,.216f,steel);
   box(x+s*.177f,1.37f,z+.23f,.016f,.561f,.018f,0x272e2e);
   box(x+s*.184f,1.369f,z+.249f,.029f,.593f,.015f,steel);
  }
  box(x,1.089f,z+.158f,.406f,.069f,.209f,steel);
  box(x,1.646f,z+.149f,.419f,.076f,.229f,steel);
  box(x,1.604f,z+.172f,.341f,.011f,.082f,warm);
  face(x,1.647f,z+.265f,.394f,.054f,{0xe96628,PLAIN,.201f});
  label(x,1.647f,z+.267f,.329f,.045f,"蒸包   $9",0xfffaeb,.61f);
  for(int j=0;j<3;j++){
   float y=1.124f+.148f*j;
   box(x,y,z+.142f,.359f,.017f,.188f,steel);
   face(x,y,z+.251f,.333f,.01f,0xa3a595);
   for(int k=-1;k<=1;k++){
    auto p=at(x+k*.109f,y+.009f,z+.167f);
    // Warm rice dough, pinched seam and a tiny identifying paper dot.
    float h=.061f+.004f*((j+k+3)%3);
    turn(p,Y,lod==2?10:6,{{0,.038f,{0x926233,PLAIN,.08f}},
         {.026f,.047f,{0xe6c184,PLAIN,.129f}},{h*.79f,.038f,{0xf7dfb0,PLAIN,.168f}},
         {h,.013f,{0xe6c289,PLAIN,.157f}},{h-.004f,0,0xae6d35}});
    if(lod==2){
     m.circle(p+Y*h,r*.008f,-n*.008f,j==1?0x806441:0xc83624,6);
     auto sticker=at(x+k*.109f,y+.023f,z+.25f);
     m.circle(sticker,r*.021f,Y*.016f,{j==1?0x804d1eu:0xa2321au,PLAIN,.143f},8);
     m.text(sticker+n*.002f,r,Y,.014f,"$9",{0xffeee0,LABEL,.461f},.034f);
    }
   }
  }
  m.pane(at(x,1.365f,z+.246f),r*.336f,Y*.478f,{0xf3cb95,47});
  box(x+.172f,1.365f,z+.27f,.013f,.163f,.015f,0x384343);
 }
 void microwave(float x,float z,int lod)const{
  Paint shell(0xdce1dc),rim(0x596668,METAL);
  box(x,1.232f,z+.149f,.445f,.293f,.206f,shell);
  face(x-.039f,1.237f,z+.254f,.338f,.246f,0x242829);
  face(x-.039f,1.233f,z+.256f,.271f,.168f,{0x262b2d,GLASS});
  box(x+.122f,1.233f,z+.267f,.019f,.191f,.024f,rim);
  face(x+.174f,1.319f,z+.254f,.058f,.042f,0x182b27);
  label(x+.174f,1.32f,z+.256f,.047f,.018f,"0:00",0x79ffa7,.611f);
  if(lod==2)for(int j=0;j<4;j++)for(int k=0;k<3;k++)
   face(x+.153f+k*.021f,1.272f-j*.027f,z+.257f,.017f,.021f,
        j==3&&k==2?Paint(0xbe4936):rim);
  for(int i=0;i<4;i++){
   float u=x+(i-1.5f)*.099f;
   auto bottom=at(u,1.379f,z+.158f);
   float h=.139f+.019f*(i%3);
   turn(bottom,Y,lod==2?9:6,{{0,.029f,0xadbab8},{h-.043f,.036f,0xf5ebd6},
        {h-.042f,.037f,0x793d25},{h,.041f,0xa86442},{h,0,0x3c2b21}});
   if(lod==2)for(int j=0;j<4;j++){
    float y=h-.031f+j*.01f;
    m.rod(bottom+Y*y,bottom+Y*(y+.0035f),.041f,0xffeee0,8);
   }
  }
 }
 // The preparation surface is behind the clerk. It only fits on the
 // deeper staffed counters, clear of the standing and reaching pose.
 void service(float width,float back,int lod)const{
  float a=width-.048f;
  m.rect(at(0,1.379f,back+.023f),r*a,Y*.743f,{0x8eaaa9,MOSAIC},
         {0,0},{a*.415f,.308f});
  box(0,1.043f,back+.147f,a,.044f,.274f,{0xb7bcba,METAL});
  if(!lod)return;
  float x=.5f*width-.284f;
  buns(-x,back,lod);
  microwave(x,back,lod);
  for(float side:{-1.f,1.f}){
   float px=side*width*.244f;
   float w=width*.459f;
   box(px,1.91f,back+.193f,w,.219f,.021f,{0x52291f,METAL});
   face(px,1.911f,back+.206f,w-.018f,.198f,{side<0?0xc85626u:0x9d3021u,PLAIN,.353f});
   for(float h:{-.081f,.081f})face(px,1.911f+h,back+.209f,w-.04f,.006f,{0xe8a04a,PLAIN,.51f});
   auto logo=at(px-w*.349f,1.91f,back+.21f);
   m.circle(logo,r*.068f,Y*.068f,{0xfff4e4,PLAIN,.312f},12);
   Mark{m,logo+n*.003f,r,.1f}.paint(false);
   label(px+w*.102f,1.943f,back+.21f,w*.631f,.064f,side<0?"早餐  BREAKFAST":"咖啡  COFFEE",0xfff4da,.676f);
   label(px+w*.102f,1.879f,back+.21f,w*.633f,.046f,side<0?"STEAMED BUN  $9":"HOT LATTE  $15",0xffd69a,.598f);
  }
 }
};
}
