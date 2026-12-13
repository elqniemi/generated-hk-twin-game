#pragma once
#include "macchina_bar_stock.hpp"

namespace macchina::bar_detail {
// The staff tablet and customer display share hardware, but face opposite
// ways. The screens are static graphics made from the game's type atlas.
inline void tablet(Mesh&m,vec3 p,vec3 facing,bool guest){
 vec3 r=rightOf(facing),up=unit(Y-facing*.654f),n=cross(r,up);
 vec3 a=p+Y*.216f-facing*.042f;
 contact(m,p,.315f,.223f);
 roundCase(m,p+Y*.006f,X,-Z,.179f,.167f,.012f,.026f,steel(),2);
 m.box3(p+Y*.083f-facing*.029f,r*.047f,Y*.155f-facing*.058f,(facing+Y*.374f)*.018f,satin);
 drum(m,a-n*.044f,a-n*.007f,.041f,gunmetal,12,true);
 roundCase(m,a,r,up,.286f,.192f,.016f,.016f,guest?enamel:satin,3);
 vec3 q=a+n*.009f;
 m.rect(q,r*.266f,up*.172f,0x151617);
 m.rect(q+n*.001f,r*.252f,up*.161f,{guest?0x648fceu:0x283336u,PLAIN,.44f});
 if(guest){
  vec3 panel=q+n*.002f;
  m.rect(panel+r*.038f,r*.153f,up*.135f,{0xd7e9f8,PLAIN,.32f});
  print(m,panel-r*.079f+up*.042f,.012f,"MACCHINA",0xf5f2e8,.073f,r,up);
  print(m,panel+r*.038f+n*.001f+up*.038f,.019f,"付款方式",0x233145,.124f,r,up);
  constexpr const char* methods[]={"CARD","FPS","CASH"};
  for(int j=0;j<3;j++){
   vec3 left=panel-r*.082f-up*(j*.028f-.007f);
   m.rect(left,r*.06f,up*.006f,{0xd0e5f2,PLAIN,.3f});
   vec3 button=panel+r*(.046f*j-.006f)-up*.018f+n*.001f;
   m.rect(button,r*.038f,up*.047f,j==0?0x36779c:j==1?0x4ca78d:0x5360b0);
   print(m,button+n*.001f,.011f,methods[j],0xffffff,.033f,r,up);
  }
 }else{
  for(int j=0;j<4;j++)for(int k=0;k<3;k++){
   vec3 button=q+n*.002f+r*(.06f*(j-1.5f))+up*(.048f*(k-1));
   m.rect(button,r*.053f,up*.041f,{k==0&&j==3?0x497e75u:0x495255u,PLAIN,.4f});
   print(m,button+n*.001f,.019f,to_string(1+j+4*k),0xf3efd9,.046f,r,up);
  }
 }
}
inline void laptop(Mesh&m,vec3 p){
 vec3 r=unit(X-Z*.084f),f=out(r),u=unit(Y+f*.23f),n=cross(r,u);
 contact(m,p,.46f,.28f);
 roundCase(m,p+Y*.006f,r,-f,.325f,.221f,.012f,.013f,steel(),2);
 m.rect(p+Y*.013f+f*.044f,r*.296f,-f*.107f,enamel);
 for(int j=0;j<5;j++)for(int k=0;k<13;k++)
  m.rect(p+Y*.014f+f*(.005f+.019f*j)+r*((k-6)*.022f),r*.019f,-f*.016f,0x414244);
 m.rect(p+Y*.013f-f*.054f,r*.119f,-f*.066f,satin);
 vec3 a=p+f*.101f+u*.098f+Y*.012f;
 roundCase(m,a,r,u,.325f,.202f,.009f,.009f,steel(0xd0cdc4,.32f),2);
 print(m,a+n*.006f,.009f,"MACCHINA",0x625e57,.07f,r,u);
 vec3 screen=a-n*.006f;
 m.rect(screen,r*.307f,u*.183f,enamel);
 m.rect(screen-n*.001f,r*.296f,u*.171f,{0x364042,PLAIN,.42f});
 for(int j=0;j<5;j++){
  vec3 row=screen-n*.002f+u*(.026f*(j-2));
  m.rect(row+r*.033f,r*.211f,u*.024f,j%2?0x6d8184:0x526263);
  m.rect(row-r*.108f,r*.053f,u*.009f,0xb6cdc8);
 }
}
inline void slips(Mesh&m,vec3 p){
 for(int i=0;i<5;i++){
  vec3 r=unit(X+Z*(.293f*sin(2.56f*i)));
  vec3 a=p+r*(.058f*sin(i*1.7f))+Y*(.001f+i*.0012f);
  m.rect(a,r*.106f,-out(r)*.163f,i%2?0xe6e1d7:0xfffdf3);
  if(i==4){
   print(m,a+Y*.001f-out(r)*.045f,.014f,"MACCHINA",0x252525,.086f,r,-out(r));
   for(int j=0;j<5;j++)
    m.rect(a+Y*.001f+out(r)*(.013f*j-.014f),r*(j==4?.044f:.076f),-out(r)*.003f,0x8e8a82);
  }
 }
}
inline void placard(Mesh&m,vec3 p){
 vec3 r=unit(X+Z*.104f),up=unit(Y-out(r)*.282f),n=cross(r,up);
 vec3 a=p+up*.087f;
 m.box(p-Y*.002f,r,.281f,.013f,.093f,steel());
 m.box3(a,r*.26f,up*.172f,n*.008f,enamel);
 m.rect(a+n*.005f,r*.246f,up*.16f,ivory);
 m.pane(a+n*.008f,r*.267f,up*.179f,clearGlass(.075f));
 vec3 q=a+n*.006f;
 print(m,q+up*.048f,.025f,"CAFE MACCHINA",0x211c1a,.221f,r,up);
 m.rect(q+up*.025f,r*.194f,up*.002f,0xa49a86);
 print(m,q,.016f,"香港  灣仔",0x393435,.193f,r,up);
 print(m,q-up*.023f,.015f,"SHOP 4   CENTRE POINT",0x514b47,.203f,r,up);
 print(m,q-up*.049f,.012f,"WAN CHAI",0x6f6965,.15f,r,up);
 // A pair of pens leaning in the rail.
 for(int i=0;i<2;i++){
  vec3 end=p-r*(.113f+.013f*i)+out(r)*.014f+Y*.005f;
  vec3 tip=end+Y*(.109f+.018f*i)-r*(.035f+.019f*i);
  drum(m,end,tip,.004f,i?gunmetal:bright,6);
 }
}
inline void registerArea(Mesh&m){
 tablet(m,{.899f,serviceY,1.888f},unit(-Z+X*.47f),false);
 laptop(m,{1.371f,serviceY,1.919f});
 tablet(m,{2.872f,serviceY,2.104f},unit(Z-X*.31f),true);
 vec3 reader(1.055f,serviceY,2.113f),u=unit(Y-Z*2.9f),n=cross(X,u);
 roundCase(m,reader+Y*.021f,X,-Z,.134f,.112f,.04f,.016f,enamel,2);
 vec3 face=reader+Y*.049f;
 roundCase(m,face,X,u,.127f,.098f,.018f,.012f,gunmetal,2);
 m.rect(face+n*.01f+u*.016f,X*.097f,u*.04f,{0x9cbbb8,PLAIN,.12f});
 print(m,face+n*.011f+u*.016f,.016f,"READY",0x193339,.072f,X,u);
 for(int j=-1;j<=1;j++)m.rect(face+n*.01f-u*.023f+X*(j*.029f),X*.022f,u*.014f,j>0?0x45966b:0x202021);
 pipe(m,.004f,rubber,{reader-X*.052f+Y*.028f,reader-X*.081f+Y*.014f,reader+vec3(-.104f,.006f,-.04f),
    reader+vec3(-.075f,.006f,-.099f),reader+vec3(-.134f,.008f,-.189f)});
 slips(m,{1.467f,serviceY,2.216f});
 placard(m,{1.752f,serviceY+.0085f,2.204f});
}
}
