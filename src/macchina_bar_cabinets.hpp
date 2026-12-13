#pragma once
#include "macchina_bar_geometry.hpp"

namespace macchina::bar_detail {
// Allow for the finished wall lining inside the 8.6 m bay.
inline constexpr float rightEnd=4.30f-.064f-.84f;
inline constexpr float serviceY=1.07f,workY=.94f,lowerShelf=1.834f,upperShelf=2.21f;

// Full-width folded steel work surfaces. The rolled edge catches the light
// along the length of the bar, even at grazing angles from the entrance.
inline void worktop(Mesh&m,float x0,float x1,float back,float front,float y){
 float x=.5f*(x0+x1),w=x1-x0,d=front-back,z=.5f*(back+front);
 m.block({x,y-.017f,z},w,.034f,d-.009f,steel(0x817e7b,.2f));
 for(float s:{-1.f,1.f}){
  vec3 p(x,y,z+s*d*.5f);
  vec3 a=p-Z*(s*.0045f),b=p-Y*.0045f;
  m.rect((a+b)*.5f,X*(w*s),a-b,bright);
  m.rect(p-Y*.018f,X*(w*s),Y*.027f,steel(0x918e8c,.56f));
  m.rect(p-Y*.0325f-Z*(s*.00225f),X*(w*s),Y*.002f+Z*(s*.0045f),gunmetal);
 }
}
// Fridge and drawer bays on the staff side only.
inline void underbench(Mesh&m,float x0,float x1,float z,float y,float side){
 int bays=int(round((x1-x0)/.72f));
 float pitch=(x1-x0)/bays;
 for(int i=0;i<bays;i++){
  float x=x0+(i+.5f)*pitch;
  int sections=i%3==1?3:1;
  float h=(y-.12f)/sections;
  for(int j=0;j<sections;j++){
   vec3 p(x,.085f+(j+.5f)*h,z);
   m.block(p,pitch-.009f,h-.009f,.034f,steel(i%2?0xa9a59f:0xaba8a3,.38f));
   vec3 q=p+Y*(h*.5f-.048f)+Z*(side*.018f);
   m.rect(q,X*(pitch*.71f*side),Y*.042f,0x353435);
   m.block(q+Z*(side*.012f)+Y*.014f,pitch*.712f,.014f,.026f,steel());
  }
 }
}
inline void servingCounter(Mesh&m){
 constexpr float left=-4.29f,right=rightEnd,mid=(left+right)*.5f,width=right-left;
 m.block({mid,.044f,1.952f},width-.12f,.088f,.50f,gunmetal);
 m.block({mid,.526f,1.931f},width-.062f,.89f,.54f,0x353230);
 underbench(m,left+.032f,right-.044f,1.646f,.996f,-1);
 worktop(m,left,right,1.6f,2.36f,serviceY);
 m.block({mid,1.001f,1.979f},width-.009f,.07f,.748f,steel(0x726e6c,.842f));
 m.block({mid,1.033f,2.354f},width-.014f,.005f,.006f,gunmetal);
 m.block({mid,.964f,2.254f},width-.042f,.008f,.075f,{0xfff9ea,PLAIN,.84f});
 m.rect({mid,.965f,2.354f},X*(width-.049f),Y*.005f,{0xf6f7f8,PLAIN,.43f});
 // Recessed plinth, broad plain steel panels and vertical folded joints.
 m.block({mid,.031f,2.177f},width-.074f,.062f,.042f,0x36302d);
 constexpr float joints[]={left+.012f,-2.837f,-.496f,1.821f,right-.012f};
 for(int i=0;i<4;i++){
  float w=joints[i+1]-joints[i],x=(joints[i+1]+joints[i])*.5f;
  m.block({x,.496f,2.201f},w-.005f,.939f,.02f,steel(0x958f88,.67f));
  // The concealed strip washes down the satin front. Interpolate the
  // cool return into the warm toe reflection, leaving the room probe
  // visible through the entire sheet as the camera moves.
  constexpr float levels[]={.0265f,.14f,.57f,.76f,.89f,.9655f};
  constexpr u32 tints[]={0xb9ae9d,0xc9bdab,0xa39d97,0x908f8f,0xe4e9f1,0xf6faff};
  for(int j=0;j<5;j++){
   float y=levels[j],top=levels[j+1];
   m.rect({x,(y+top)*.5f,2.213f},X*(w-.005f),Y*(top-y),steel(tints[j],.768f));
   m.v[m.v.size()-1].color=m.v[m.v.size()-2].color=steel(tints[j+1]).pack();
  }
  m.rect({joints[i]+.004f,.496f,2.214f},X*.003f,Y*.938f,bright);
 }
 // Twin-ended bag hooks are tucked just below the apron.
 for(float x:{-2.57f,-.737f,1.095f,2.93f}){
  vec3 a(x,.927f,2.334f);
  m.rod(a,a+Y*.042f,.004f,gunmetal,6);
  pipe(m,.004f,gunmetal,{a+vec3(-.037f,.014f,0),a-X*.026f,a+X*.026f,a+vec3(.037f,.014f,0)},5);
 }
 // The right return opens towards the staff passage. Keep even the hinge
 // barrels inboard of the counter end so the full 840 mm remains clear.
 m.block({left+.012f,.496f,1.914f},.024f,.94f,.592f,satin);
 m.block({right-.035f,.508f,1.915f},.028f,.916f,.59f,gunmetal);
 m.block({right-.019f,.504f,1.914f},.014f,.896f,.562f,satin);
 for(float y:{.215f,.79f}){
  vec3 a(right-.009f,y,2.172f);
  m.block(a-X*.003f,.006f,.128f,.055f,satin);
  drum(m,a-Y*.06f,a+Y*.06f,.0085f,bright,8,true);
  for(float t:{-1.f,1.f})for(float v:{-1.f,1.f})
   disc(m,a+vec3(.002f,t*.041f,v*.018f),X,.004f,gunmetal,6);
 }
}
inline void rearCounter(Mesh&m){
 constexpr float left=-4.29f,right=rightEnd,mid=(left+right)*.5f,w=right-left;
 m.block({mid,.049f,.328f},w-.074f,.098f,.54f,gunmetal);
 m.block({mid,.495f,.317f},w-.012f,.822f,.614f,0x393633);
 underbench(m,left+.016f,right-.016f,.637f,workY,1);
 worktop(m,left,right,.007f,.681f,workY);
 m.block({right-.01f,.496f,.333f},.02f,.816f,.642f,satin);
 const Paint lined=steel(0xaba7a1,.696f);
 // Recessed stainless back panel and speaker towers. The cut-outs around
 // the blue baffles leave a shadow reveal rather than a painted outline.
 m.block({0,1.919f,.052f},3.54f,1.958f,.084f,steel(0xc8c7c1,.723f));
 for(float side:{-1.f,1.f}){
  float x=side*2.445f;
  for(float s:{-1.f,1.f}){
   m.block({x+s*.543f,1.923f,.242f},.269f,1.966f,.459f,lined);
   m.rect({x+s*.414f,2.194f,.4725f},X*.008f,Y*1.319f,bright);
  }
  m.block({x,1.238f,.242f},.818f,.596f,.459f,lined);
  m.block({x,2.879f,.242f},.818f,.054f,.459f,lined);
  m.block({side*1.775f,1.767f,.235f},.017f,1.654f,.451f,steel());
  m.block({side*1.756f,2.043f,.132f},.024f,1.072f,.091f,steel(0xa6a09a,.31f));
  for(float y:{lowerShelf,upperShelf}){
   m.block({side*1.724f,y-.047f,.243f},.02f,.034f,.32f,satin);
  }
 }
 // The timber valance and three inset diffusers above the tins belong
 // to the shelving unit. The room provides the actual lights.
 m.block({0,2.733f,.236f},3.533f,.343f,.447f,{0x714832,75,.39f});
 // Recessed overhead closure. Keep the exposed timber face shallow,
 // roughly twice the height of a tin in the front reference.
 m.block({mid,3.094f,.197f},w-.026f,.372f,.361f,steel(0x484441,.79f));
 m.block({mid,2.906f,.239f},w-.02f,.017f,.461f,gunmetal);
 m.block({0,2.557f,.274f},3.518f,.021f,.41f,gunmetal);
 for(float x:{-1.355f,0.f,1.355f})
  m.block({x,2.542f,.268f},x==0?1.909f:.763f,.01f,.382f,{0xfffcf4,PLAIN,1.04f});
 for(float y:{lowerShelf,upperShelf}){
  m.block({0,y-.021f,.261f},3.539f,.042f,.352f,steel(0xceccc4,.32f));
  m.block({0,y-.044f,.257f},3.5f,.007f,.321f,gunmetal);
  m.block({0,y-.05f,.174f},3.431f,.006f,.024f,{0xf5faff,PLAIN,1.06f});
  m.rect({0,y-.004f,.438f},X*3.539f,Y*.007f,bright);
  m.rect({0,y-.039f,.438f},X*3.501f,Y*.005f,{0xe9f3ff,PLAIN,.74f});
 }
 // Tall, flush storage at the closed end. A slim open bay remains on
 // the right for the glasses beside the drum roaster.
 m.block({-3.70f,1.923f,.235f},1.148f,1.966f,.447f,lined);
 for(float x:{-3.936f,-3.36f}){
  m.rect({x,1.923f,.4605f},X*.007f,Y*1.954f,gunmetal);
 }
 m.block({3.253f,1.923f,.043f},.262f,1.966f,.067f,gunmetal);
 m.block({3.38f,1.923f,.249f},.024f,1.966f,.475f,satin);
 for(float y:{1.494f,1.849f,2.204f,2.559f})
  m.block({3.245f,y,.269f},.246f,.022f,.404f,steel());
}
}
