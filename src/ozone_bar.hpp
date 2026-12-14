#pragma once
#include "ozone_drinks.hpp"

namespace ozone::design {
constexpr float counter=1.124f,serveZ=barFront-.19f;
inline void cabinet(Mesh&m,int quality){
 constexpr float mid=(barLeft+barRight)*.5f,w=barRight-barLeft;
 Bench b(m,{mid,0,back},X);
 b.box(0,.52f,.382f,w,1.04f,.661f,{0x48302f,Wood});
 b.box(0,1.039f,.402f,w,.081f,.724f,black);
 for(int j=0;j<20;j++){
  float x=w*((j+.5f)*.05f-.5f);
  b.box(x,.562f,.729f,w*.05f-.013f,.822f,.031f,j%2?bronze:Paint{0x432d2b,Wood});
  b.box(x,.824f,.761f,.194f,.029f,.047f,gold);
 }
 b.box(0,2.547f,.089f,w,3.073f,.113f,{0x152039,Mirror});
 cells({barLeft,1.12f},{barRight,3.956f},15,3,20095u,[&](const Cell&c){
  RNG r(c.id);
  float inset=r.range(.279f,.398f);
  Paint panel{r.yes(.684f)?0x355dbeu:0x967454u,Mirror,.321f};
  vec3 o=Z*back;
  profile(m,c,o,X,Y,Z,{{.433f,1,black},{.499f,.941f,gold},{.507f,.899f,{0x2a2331,Brass}},
                         {inset,.799f,{0xa59081,Mirror}},{.258f,.757f,{0x6490fc,PLAIN,.819f}},
                         {.191f,0,panel}});
  // A shelf must span the whole bottle, including shoulder clearance.
  // Intersect two horizontal chords before populating irregular cubbies.
  float top=-1e3f,bottom=1e3f;
  for(vec2 q:c.edge){float y=c.shrink(q,.891f).y;bottom=min(bottom,y);top=max(top,y);}
  if(top-bottom<.483f)return;
  float y=bottom+.18f*(top-bottom),left=-1e3f,right=1e3f;
  for(float h:{y,y+.348f}){
   float lo=1e3f,hi=-1e3f;
   c.pairs([&](vec2 a,vec2 b){
    a=c.shrink(a,.89f);b=c.shrink(b,.89f);
    if((a.y>h)==(b.y>h))return;
    float x=mix(a.x,b.x,(h-a.y)/(b.y-a.y));
    lo=min(x,lo);hi=max(x,hi);
   });
   left=max(left,lo);right=min(right,hi);
  }
  float span=right-left;
  if(span<.165f)return;
  float x=.5f*(left+right);
  b.box(x-mid,y,.476f,span,.024f,.207f,bronze);
  b.box(x-mid,y+.01f,.548f,span,.017f,.065f,{0xf6d9a8,PLAIN,1.246f});
  int count=clamp(int(span/.125f),1,quality>=2?5:3);
  for(int j=0;j<count;j++){
   vec3 p={x+(j+.5f-.5f*count)*.121f,y+.017f,back+.512f};
   bottle(m,p,r.next(),quality);
  }
 });
 RNG r(86177);
 b.box(0,1.141f,.583f,w,.119f,.176f,{0xf8d8a4,PLAIN,.841f});
 b.box(0,1.113f,.665f,w,.086f,.056f,gold);
 for(int j=0;j<22;j++){
  float offset=w*((j+.5f)/22.f-.5f);
  u32 id=r.next();
  for(int bottleIndex=-2;bottleIndex<=2;bottleIndex++){
   if(r.yes(.117f))continue;
   vec3 p=b.at(offset+.111f*bottleIndex,1.202f,.583f);
   bottle(m,p,r.yes(.396f)?id:r.next(),quality,true);
  }
  if(j%2)m.light(b.at(offset,1.63f,.861f),{.571f,.327f,.159f},2.69f);
  else m.light(b.at(offset,2.646f,.783f),{.119f,.227f,.496f},2.361f);
 }
 b.box(0,3.447f,.66f,w,.107f,.216f,bronze);
 b.box(0,3.389f,.634f,w,.021f,.112f,{0xffe6c1,PLAIN,1.922f});
 for(float x:{-6.321f,-3.741f,-1.469f,1.412f,3.714f,6.426f}){
  b.box(x,3.871f,.666f,.042f,.723f,.047f,gold);
  if(!quality)continue;
  for(int j:{-2,-1,0,1,2}){
   vec3 p=b.at(x+j*.121f,3.471f,.823f);
   b.turn(p,-Y,quality>1?8:6,{{0,.037f,steel},{.011f,.006f,steel},
                   {.108f,.004f,steel},{.147f,.039f,{0xadc2d4,Crystal}},
                   {.201f,.036f,{0x9199af,Crystal}},{.201f,.029f,steel}});
  }
  b.box(x,3.47f,.859f,.655f,.015f,.023f,steel);
  b.box(x,3.47f,.788f,.655f,.015f,.023f,steel);
 }
}
inline void tap(Mesh&m,vec3 p){
 Bench b(m,p,X);
 b.turn(p,Y,10,{{0,.069f,bronze},{.009f,.067f,gold},{.026f,.035f,gold},
                 {.334f,.027f,steel},{.381f,.031f,gold},{.397f,0,gold}});
 m.rod(b.at(-.127f,.338f,0),b.at(.127f,.338f,0),.026f,gold);
 for(int sign:{-1,1}){
  float x=sign*.092f;
  vec3 h=b.at(x,.341f,-.062f);
  m.rod(h,b.at(x,.338f,0),.019f,steel);
  m.rod(h,h-Y*.067f-Z*.031f,.007f,steel);
  m.rod(h,h+Y*.037f-Z*.017f,.006f,steel);
  m.tube(h+Y*.033f-Z*.017f,h+Y*.112f-Z*.046f,.013f,.022f,black,8);
  m.circle(b.at(x,.342f,.032f),X*.039f,Y*.039f,gold);
  m.circle(b.at(x,.342f,.035f),X*.033f,Y*.033f,sign>0?0xc28549:0x152031);
 }
}
inline void island(Mesh&m,int quality){
 constexpr float w=barRight-barLeft;
 Bench b(m,{(barLeft+barRight)*.5f,0,barFront},X);
 b.box(0,.509f,-.517f,w-.094f,1.004f,.618f,bronze);
 b.box(0,.625f,-.214f,w-.041f,.807f,.172f,pearl);
 b.box(0,.209f,-.172f,w-.061f,.037f,.086f,{0xffc78f,PLAIN,1.69f});
 b.box(0,.129f,-.213f,w-.024f,.116f,.031f,{0x483125,Mirror});
 b.box(0,1.041f,-.414f,w-.047f,.079f,.698f,{0xfcebd6,Onyx,.231f});
 b.box(0,counter-.037f,-.419f,w,.074f,.838f,{0xfcf1e7,Onyx,.121f});
 b.box(0,1.063f,-.047f,w,.016f,.107f,gold);
 b.box(0,1.026f,-.082f,w,.021f,.056f,{0xffebcc,PLAIN,1.68f});
 b.box(0,.954f,-.109f,w-.081f,.027f,.08f,gold);
 for(int j=0;j<9;j++){
  float x=(j-4)*w/9.f;
  if(j)b.box(x-w/18.f,.606f,-.122f,.006f,.741f,.017f,bronze);
  m.rod(b.at(x,.233f,-.169f),b.at(x,.265f,.152f),.014f,gold,7);
  m.light(b.at(x,.951f,.151f),{.548f,.382f,.232f},1.953f);
 }
 m.rod(b.at(-w*.5f+.119f,.261f,.151f),b.at(w*.5f-.119f,.261f,.151f),.022f,gold,10);
 for(float s:{-1.f,1.f}){
  b.box(s*(w*.5f-.053f),.538f,-.463f,.105f,1.071f,.731f,pearl);
  b.box(s*(w*.5f-.148f),.982f,-2.433f,.297f,.228f,3.207f,pearl);
  b.box(s*(w*.5f-.119f),.436f,-2.433f,.238f,.867f,3.207f,{0x403037,Wood});
  b.box(s*(w*.5f-.151f),1.102f,-2.433f,.309f,.039f,3.241f,gold);
 }
 // The customer edge stays clear so the bartender can put a glass at
 // any serving position. Tools and mise en place occupy the rear lane.
 for(int i:{-2,-1,0,1,2}){
  float x=equipmentPitch*i;
  vec3 p=b.at(x,counter,-.593f);
  b.box(x,counter+.006f,-.583f,1.535f,.012f,.377f,{0x211c22,Hide});
  if(quality)for(int j=-7;j<=7;j++)
   b.box(x,counter+.014f,-.583f+j*.021f,1.476f,.004f,.007f,{0x373131,Hide});
  if(i==0)tap(m,p+Y*.014f);
  else{
   shaker(m,p+Y*.139f-X*.216f,Y,quality>=2?12:7);
   shaker(m,p+Y*.139f-X*.349f,Y,quality>=2?12:7);
   b.turn(p+Y*.017f-X*.09f,Y,8,{{0,.029f,gold},{.065f,.011f,gold},{.098f,.022f,steel},
            {.098f,.018f,steel},{.077f,0,bronze}});
  }
  if(quality){
   for(int j=0;j<3;j++)martini(m,p+X*(.301f+j*.132f)+Y*.017f,10);
   if(i%2==0){
    b.box(x-.584f,counter+.069f,-.611f,.287f,.103f,.176f,steel);
    b.box(x-.584f,counter+.118f,-.611f,.262f,.021f,.153f,black);
    RNG r(197534u+i);
    for(int k=0;k<8;k++){
     vec3 q=p+vec3(r.range(-.68f,-.478f),.147f,r.range(-.057f,.044f));
     b.oval(q,Y,.028f,.03f,rgb(r.yes(.54f)?0xd89026:0x739c42),6);
    }
   }
  }
  votive(m,b.at(x+1.092f,counter,-.453f),quality);
 }
 for(int j:{2,7,12})tumbler(m,xyz(stool(j),counter)-Z*.721f+X*(j==12?-.228f:.185f),j%3,quality,false);
 shade(m,b.p-Z*.322f,X*w,Z*1.613f,true);
}
inline void deck(Mesh&m,int quality){
 Bench b(m,{6.049f,0,13.001f},X);
 b.box(0,.49f,-.444f,2.88f,.971f,.837f,{0x1e1b21,Mirror});
 b.box(0,.157f,-.016f,2.85f,.029f,.038f,{0x7d52ed,Wash,1.34f});
 b.box(0,.98f,-.448f,2.876f,.067f,.866f,black);
 b.box(0,1.02f,-.045f,2.873f,.019f,.103f,gold);
 b.box(0,1.021f,-.106f,2.851f,.042f,.035f,{0x6465fa,Wash,1.39f});
 for(int j=-28;j<=28;j++){
  float size=.132f+.196f*sq(cos(j*1.9f))+.249f*sq(sin(j*.73f));
  b.box(.049f*j,.546f,-.004f,.012f,size,.028f,{0x5675ff,Wash,1.11f});
 }
 for(float d:{-1.f,1.f}){
  float x=.626f*d;
  b.box(x,1.062f,-.416f,.615f,.088f,.545f,{0x353239,METAL});
  vec3 spindle=b.at(x,1.103f,-.427f);
  b.turn(spindle,Y,quality?16:10,{{0,.206f,steel},{.037f,.206f,steel},{.04f,.182f,black},
            {.041f,.081f,black},{.041f,.075f,{0x3157c2,Wash,.97f}},{.043f,0,black}});
  for(int j=0;j<5;j++)b.box(x-.272f,1.109f,-.323f-j*.056f,.032f,.008f,.039f,{0xe7674b,PLAIN,.671f});
  b.box(1.191f*d,1.36f,-.323f,.397f,.671f,.411f,{0x17121b,Hide});
  for(auto q:{vec2(1.267f,.148f),vec2(1.548f,.082f)}){
   vec3 p=b.at(1.191f*d,q.x,-.114f);
   float r=q.y;
   m.circle(p,X*r,Y*r,bronze);
   m.circle(p+Z*.003f,X*r*.93f,Y*r*.93f,{0x24222a,Hide});
   m.circle(p+Z*.006f,X*r*.462f,Y*r*.462f,black);
  }
  m.light(b.at(.746f*d,1.69f,-.397f),{.129f,.094f,.617f},2.711f);
 }
 b.box(0,1.062f,-.421f,.581f,.082f,.551f,{0x373443,METAL});
 if(quality)for(int j=-3;j<=3;j++){
  float x=j*.073f;
  b.box(x,1.105f,-.525f,.019f,.014f,.176f,black);
  b.box(x,1.128f,-.518f+.068f*sin(3.41f*j),.052f,.033f,.037f,steel);
  for(int k=0;k<4;k++)b.box(x,1.124f,-.189f-.067f*k,.024f,.043f,.022f,
   j%3?Paint(0x19191d):Paint(0xfaa652,PLAIN,.587f));
 }
 b.box(0,2.191f,back-12.946f,3.32f,2.117f,.072f,{0x271f2c,Mirror});
 b.label(0,2.44f,back-12.891f,2.846f,.482f,"O Z O N E",0xdde8ff,1.337f);
 b.label(0,1.977f,back-12.891f,1.541f,.129f,"1   1   8",0xeda66d,1.141f);
}
} // namespace ozone::design
