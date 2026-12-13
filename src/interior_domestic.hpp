#pragma once
#include "interior_objects.hpp"

namespace indoor {
// The familiar harbour detail is a crop of the existing poster texture.
// The same image acts as a print, a television picture or an AV still.
inline void harbour(Mesh&m,vec3 c,vec3 r,float w,float h,bool portrait=false){
 vec2 a=portrait?vec2(294,32):vec2(149,193),b=portrait?vec2(413,337):vec2(414,338);
 vec2 base(0,836.f);
 m.rect(c,r*w,Y*h,{0xffffff,POSTER,.43f},(base+a)/1254.f,(base+b)/1254.f);
}
struct Domestic : FixtureFrame {
 explicit Domestic(const FixtureFrame&frame):FixtureFrame(frame){}
 Paint enamel{0xf0f0e5},ink{0x283639},brass{0xc3a573,METAL};
 void bottle(vec3 q,float size,u32 tint){
  Paint color(tint);
  m.tube(q,q+Y*(.71f*size),.184f*size,.184f*size,color,8);
  m.tube(q+Y*(.71f*size),q+Y*(.839f*size),.184f*size,.093f*size,color,8);
  m.tube(q+Y*(.839f*size),q+Y*size,.106f*size,.107f*size,ink,8);
  m.rect(q+n*(size*.191f)+Y*(size*.45f),r*(size*.223f),Y*(size*.283f),0xe8dbc4);
 }
 void fridge(){
  float z=d*.5f;
  box(0,.964f,-.024f,w,1.928f,d-.048f,ink);
  for(int j=0;j<2;j++){
   float h=j?.613f:1.209f,y=j?1.593f:.669f;
   box(0,y,z-.024f,w-.026f,h,.072f,chrome);
   box(-w*.372f,y+(.5f*h-.291f)*(j?-1.f:1.f),z+.061f,.037f,.397f,.053f,ink);
  }
  rect(.121f,1.731f,z+.015f,.16f,.091f,0x354447);
  for(int j=0;j<3;j++){
   float x=(j-1)*.142f+.062f,y=.924f+fraction(id,j)*.154f;
   rect(x,y,z+.016f,.123f,.173f,j==1?0xf9d894:0xf0eed8);
   for(int k=0;k<4;k++)rect(x,y+.031f-k*.019f,z+.019f,.084f,.004f,0x38494c);
   m.circle(pos(x,y+.074f,z+.021f),r*.019f,Y*.019f,j?0x1e6e72:0xce4528,9);
  }
  for(int j=0;j<3;j++)box(0,1.957f+j*.059f,0,.473f,.054f,.412f,j==1?wood:enamel);
 }
 void pantry(){
  float z=d*.5f;
  box(0,.445f,0,w,.89f,d,trim);
  box(0,.912f,0,w+.022f,.071f,d+.024f,{0xe2dacc,STONE});
  for(int j=0;j<3;j++){
   float x=(j-1)*w/3;
   box(x,.465f,z,w/3-.016f,.79f,.033f,wood);
   box(x,.78f,z+.034f,.171f,.017f,.039f,chrome);
  }
  // Microwave, rice cooker, sauces and a wire shelf of bowls.
  float a=-w*.235f;
  box(a,1.127f,0,.527f,.353f,.422f,ink);
  rect(a-.049f,1.129f,.217f,.373f,.238f,{0x233440,GLASS});
  rect(a+.197f,1.13f,.215f,.078f,.292f,chrome);
  rect(a+.197f,1.21f,.219f,.064f,.044f,0x162424);
  for(int j=0;j<2;j++)m.circle(pos(a+.197f,1.065f+j*.076f,.226f),r*.029f,Y*.029f,ink,9);
  vec3 c=pos(w*.16f,.95f,.028f);
  m.tube(c,c+Y*.212f,.135f,.16f,enamel,14);
  m.tube(c+Y*.213f,c+Y*.24f,.164f,.163f,ink,14);
  m.tube(c+Y*.24f,c+Y*.286f,.16f,.109f,enamel,14);
  m.box(c+Y*.293f,r,.129f,.043f,.044f,ink);
  m.rect(c+Y*.133f+n*.159f,r*.088f,Y*.048f,dark);
  bottle(pos(.563f,.949f,-.14f),.267f,0x72371c);
  bottle(pos(.644f,.949f,-.079f),.198f,0xcc572b);
  for(int j=0;j<2;j++){
   float y=1.589f+.367f*j;
   box(0,y,-.132f,w,.037f,.284f,wood);
   for(float s:{-1.f,1.f})box(s*(w*.43f),y-.113f,-.242f,.023f,.231f,.031f,chrome);
   for(int k=0;k<4;k++){
    vec3 a=pos((k-1.5f)*.274f,y+.023f,-.126f);
    if(k==0||(j==1&&k==2))bottle(a,.261f,0xb75429);
    else for(int i=0;i<3;i++)m.tube(a+Y*(i*.043f),a+Y*(.074f+i*.043f),.056f,.101f,enamel,9);
   }
  }
 }
 void stove(){
  float z=d*.5f;
  bool sink=f.type==Vanity;
  int panels=max(2,int(w/.58f));float step=w/panels;
  box(0,.46f,0,w,.84f,d,trim);box(0,.916f,0,w+.035f,.084f,d+.052f,{0xe9e0ca,STONE});
  if(!sink){
   box(0,1.948f,-.164f,w,.739f,d*.55f,trim);
   m.rect(pos(0,1.272f,-z+.014f),r*w,Y*.641f,{0xb7d1c9,MOSAIC,.138f},{0,0},{w*.496f,.289f});
  }
  for(int i=0;i<panels;i++){
   float x=(i+.5f-panels*.5f)*step;
   box(x,.465f,z,step-.015f,.786f,.027f,wood);box(x,.739f,z+.036f,.142f,.027f,.051f,chrome);
   if(!sink){
    box(x,1.948f,.037f,step-.018f,.731f,.027f,0xe2dfd4);
    box(x,1.638f,.064f,.162f,.022f,.036f,chrome);
   }
  }
  if(sink){
   box(0,1.637f,-z+.019f,w,1.101f,.041f,ink);
   rect(0,1.637f,-z+.042f,w-.081f,1.011f,{0x96a6a4,GLASS});
   box(0,2.185f,-z+.046f,w,.056f,.146f,chrome);
   box(0,2.148f,-z+.091f,w-.141f,.021f,.046f,{0xeaffe8,PLAIN,1.22f});
   for(float s:{-1.f,1.f})if(w>1.17f)bottle(pos(s*w*.358f,.96f,.051f),s>0?.199f:.267f,s>0?0x276975:0xe1e7d2);
  }else{
   box(0,1.55f,-.076f,w,.035f,.092f,{0xffebbd,PLAIN,1.19f});
   m.light(pos(0,1.41f,.016f),vec3(.75f,.49f,.31f),2.16f);
  }
  float x=sink?0:-w*.227f;
  float sw=min(.559f,w*.495f);
  float basin=min(.415f,d-.031f),tap=min(.242f,z-.035f);
  box(x,.967f,0,sw,.023f,basin,chrome);box(x,.982f,0,sw-.051f,.012f,basin-.063f,sink?enamel:ink);
  m.circle(pos(x,.99f,0),r*.036f,n*.036f,chrome,10);
  m.rod(pos(x,.963f,-tap),pos(x,1.202f,-tap),.022f,chrome,9);
  m.rod(pos(x,1.202f,-tap),pos(x,1.202f,-.061f),.021f,chrome,9);
  m.rod(pos(x,1.202f,-.061f),pos(x,1.157f,-.061f),.021f,chrome,9);
  if(sink||w<1.65f)return;
  float cx=w*.211f;
  box(cx,.976f,0,.705f,.035f,.428f,rubber);
  for(float s:{-1.f,1.f})m.tube(pos(cx+s*.162f,.996f,0),pos(cx+s*.162f,1.02f,0),.133f,.133f,chrome,12);
  box(cx,1.559f,-.057f,.786f,.097f,.542f,chrome);
  box(cx,1.579f,.219f,.734f,.053f,.016f,ink);
  for(int j=0;j<5;j++)box(cx+.128f+j*.042f,1.577f,.232f,.022f,.021f,.016f,chrome);
  // Lidded wok and a secondary ring with a tea kettle.
  vec3 a=pos(cx-.162f,1.021f,0);
  m.tube(a,a+Y*.093f,.069f,.168f,dark,14);
  m.tube(a+Y*.093f,a+Y*.157f,.166f,.083f,chrome,14);
  m.tube(a+Y*.157f,a+Y*.192f,.027f,.036f,ink,9);
  m.bar(a+Y*.086f+n*.143f,a+Y*.144f+n*.327f,.037f,.031f,ink);
  a=pos(cx+.163f,1.021f,0);
  m.tube(a,a+Y*.159f,.104f,.084f,0xb24b2c,12);
  m.tube(a+Y*.159f,a+Y*.188f,.089f,.036f,chrome,12);
  for(float s:{-1.f,1.f})m.rod(a+r*s*.072f+Y*.137f,a+r*s*.062f+Y*.257f,.012f,ink,7);
  m.rod(a-r*.063f+Y*.257f,a+r*.063f+Y*.257f,.012f,ink,7);
  if(w>2.161f){
   bottle(pos(-.021f,.964f,-.216f),.21f,0x427768);
   bottle(pos(.064f,.964f,-.127f),.176f,0x9e451e);
  }
 }
 void wash(){
  float z=d*.5f;
  if(f.type==Shower){
   box(0,.059f,0,w,.118f,d,{0xd9d3be,STONE});
   box(0,1.116f,-z+.027f,w,2.164f,.056f,{0x6a9794,MOSAIC,.136f});
   for(float side:{-1.f,1.f}){
    float x=(w*.5f-.023f)*side;
    for(float a:{-1.f,1.f})box(x,1.131f,(z-.021f)*a,.037f,2.086f,.042f,chrome);
    box(x,2.155f,0,.039f,.046f,d,chrome);
    if(glass)m.pane(pos(x,1.137f,0),n*(d-.057f),Y*2.016f,{0x94b9b8,47});
   }
   if(glass)m.pane(pos(0,1.138f,z-.035f),r*(w-.036f),Y*2.02f,{0x9bb7b5,47});
   box(0,2.154f,z-.022f,w,.047f,.045f,chrome);
   box(.313f,1.116f,z,.034f,.412f,.041f,chrome);
   m.rod(pos(-.169f,.854f,-z+.132f),pos(-.169f,2.1f,-z+.132f),.018f,chrome,9);
   m.rod(pos(-.169f,2.1f,-z+.132f),pos(-.169f,2.1f,-.042f),.018f,chrome,9);
   m.tube(pos(-.169f,2.061f,-.042f),pos(-.169f,2.106f,-.042f),.147f,.105f,chrome,14);
   box(-.169f,1.03f,-z+.131f,.31f,.079f,.111f,chrome);
   float shelf=w*.5f-.169f;
   box(shelf,1.213f,-z+.147f,.309f,.031f,.186f,chrome);
   bottle(pos(shelf-.063f,1.229f,-z+.131f),.22f,0xf5ebca);
   bottle(pos(shelf+.065f,1.229f,-z+.123f),.167f,0x276a68);
  }else{
   soft(pos(0,.468f,-.282f),r,.414f,.773f,.202f,enamel);
   box(0,.861f,-.282f,.175f,.017f,.083f,chrome);
   m.tube(pos(0,.036f,.064f),pos(0,.364f,.064f),.134f,.196f,enamel,14);
   soft(pos(0,.371f,.086f),r,.412f,.116f,.567f,enamel);
   soft(pos(0,.457f,.084f),r,.406f,.061f,.546f,0xe4ddca);
   m.rod(pos(.281f,.624f,-.231f),pos(.281f,.624f,-.065f),.055f,enamel,12);
  }
 }
 void bellCart(){
  // Four swivels under a carpeted bumper and a brass bellman's arch.
  box(0,.176f,0,w,.079f,d,rubber);
  box(0,.211f,0,w-.027f,.051f,d-.029f,brass);
  box(0,.247f,0,w-.069f,.031f,d-.073f,0x762a32);
  for(float side:{-1.f,1.f})for(float end:{-1.f,1.f}){
   vec3 base=pos(side*(w*.5f-.094f),.078f,end*(d*.5f-.079f));
   m.tube(base-n*.026f,base+n*.026f,.069f,.069f,rubber,10);
   m.circle(base+n*(end*.029f),r*.039f,Y*.039f,chrome,9);
   m.bar(base+Y*.018f,base+Y*.109f,.052f,.036f,chrome);
   vec3 a=base+Y*.166f,b=a+Y*1.168f;
   m.rod(a,b,.023f,brass,8);
   for(int j=1;j<=7;j++){
    float angle=j*(PI/14);
    vec3 q=pos(cos(angle)*side*(w*.5f-.094f),1.412f+.358f*sin(angle),cos(angle)*end*(d*.5f-.079f));
    m.rod(b,q,.023f,brass,7);b=q;
   }
  }
  for(float s:{-1.f,1.f}){
   float x=s*(w*.5f-.094f),z=d*.5f-.079f;
   m.rod(pos(x,1.049f,z),pos(x,1.049f,-z),.023f,brass,8);
   float height=s>0?.619f:.717f;
   vec3 q=pos(s*.224f,.266f+height*.5f,.014f);
   Paint colour=s>0?Paint(0x244651,METAL):Paint(0x966546,PLASTER);
   soft(q,r,.412f,height,.395f,colour);
   for(int j=-2;j<=2;j++)
    m.box(q+r*(j*.064f)+n*.199f,r,.029f,height-.084f,.018f,colour);
   m.box(q+Y*(height*.5f+.027f),r,.176f,.052f,.038f,dark);
   m.rect(q+n*.217f+Y*.132f+r*.094f,r*.092f,Y*.138f,0xffdd9b);
   m.rect(q+n*.22f+Y*.154f+r*.094f,r*.068f,Y*.023f,0x53676b);
  }
  m.rod(pos(-.438f,1.546f,0),pos(.438f,1.546f,0),.021f,brass,8);
  m.tube(pos(0,1.762f,0),pos(0,1.843f,0),.056f,.039f,brass,9);
 }
 void luggage(){
  // Slatted rack at the foot of the bed, a wheeled shell case and towels.
  for(float s:{-1.f,1.f}){
   box(w*.391f*s,.182f,0,.063f,.364f,d-.029f,trim);
   box(0,.307f,d*.413f*s,w,.096f,.043f,wood);
  }
  for(int j=0;j<12;j++)box((j-5.5f)*w/12,.371f,0,w/12-.014f,.043f,d,wood);
  float x=w*.174f;
  bool packed=pick(id,42)%4;
  if(packed){
   Paint shell=pick(id,538)%2?Paint(0x254556,METAL):Paint(0x773b31,PLASTER);
   soft(pos(x,.526f,0),r,.674f,.243f,.454f,shell);
   box(x,.518f,0,.679f,.023f,.458f,dark);
   for(int i=-4;i<=4;i++)box(x+i*.064f,.652f,0,.021f,.017f,.365f,shell);
   for(float s:{-1.f,1.f}){
    m.tube(pos(x-.332f,.528f,s*.148f),pos(x-.373f,.528f,s*.148f),.048f,.048f,dark,7);
    box(x+s*.092f,.552f,.25f,.024f,.024f,.079f,chrome);
   }
   box(x,.553f,.284f,.211f,.037f,.041f,dark);
   rect(x+.166f,.568f,.231f,.107f,.065f,0xefe2a6);
  }
  for(int i=0;i<3;i++){
   vec3 q=pos(packed?-w*.319f:0,.444f+.094f*i,-.023f);
   float span=packed?.311f:.531f;
   soft(q,r,span,.097f,.372f,enamel);
   for(float t:{.117f,.146f})m.rect(q+Y*.05f+n*t,r*(span-.021f),n*.012f,0xbca77e);
  }
 }
 void hospitality(){
  // Water, tea service and a small electric kettle on the hotel dresser.
  float x=w*.183f;
  box(x,.773f,.023f,w*.519f,.027f,.375f,trim);
  for(float t:{-.053f,.085f})cup(pos(x+t,.794f,.091f));
  for(float s:{-1.f,1.f})bottle(pos(x+s*.072f,.793f,-.076f),.242f,0x82a8b4);
  vec3 q=pos(x+.249f,.795f,-.023f);
  m.tube(q,q+Y*.211f,.089f,.072f,chrome,12);
  m.tube(q+Y*.21f,q+Y*.246f,.074f,.052f,dark,12);
  m.bar(q+r*.116f+Y*.041f,q+r*.116f+Y*.187f,.032f,.037f,dark);
  for(float y:{.043f,.185f})m.bar(q+r*.065f+Y*y,q+r*.124f+Y*y,.023f,.036f,dark);
  box(-w*.283f,.798f,0,.317f,.074f,.228f,ink);
  for(int i=-1;i<=1;i++)for(int j=0;j<3;j++)
   m.rect(pos(-w*.245f+i*.039f,.837f,-.064f+j*.059f),r*.029f,n*.038f,0x9ca9a2);
  soft(pos(-w*.338f,.854f,.011f),r,.067f,.059f,.254f,dark);
 }
 void cupboard(){
  float dz=d*.5f;
  if(f.type==Wardrobe){
   box(0,1.154f,-.036f,w,2.308f,d-.072f,trim);
   int count=max(2,int(round(w/.54f)));
   float step=(w-.047f)/count;
   for(int j=0;j<count;j++){
    float x=step*(j+.5f-count*.5f);
    box(x,2.059f,dz-.023f,step-.019f,.446f,.047f,wood);
    box(x,1.93f,dz+.015f,.121f,.016f,.031f,brass);
    box(x,.934f,dz-.023f,step-.018f,1.746f,.044f,wood);
    if(j==0)rect(x,.937f,dz+.003f,step-.069f,1.662f,{0x929f9d,GLASS});
    else for(int i=0;i<12;i++)
     rect(x,.27f+i*.027f,dz+.003f,step-.098f,.011f,trim);
    box(x+(step*.5f-.069f)*(j%2?1.f:-1.f),1.086f,dz+.037f,.022f,.361f,.051f,brass);
   }
   return;
  }
  box(0,.365f,0,w,.711f,d,trim);box(0,.739f,0,w+.032f,.037f,d+.013f,wood);
  if(f.type==Dresser){
   box(0,1.511f,-dz,w-.035f,1.248f,.051f,trim);
   rect(0,1.509f,-dz+.029f,w-.109f,1.171f,{0xa5afa9,GLASS});
   for(int j=0;j<3;j++){
    box(0,.148f+.217f*j,dz,w-.047f,.201f,.026f,wood);
    for(float s:{-1.f,1.f})box(s*w*.27f,.164f+j*.217f,dz+.026f,.133f,.021f,.031f,brass);
   }
   if(f.service==Guest){hospitality();return;}
   bottle(pos(-w*.338f,.762f,-.053f),.228f,0x30625d);
   bottle(pos(-w*.247f,.762f,.038f),.17f,0x9f753d);
   pot(pos(w*.298f,.76f,.012f),.453f,id);
  }else{
   for(int j=0;j<3;j++){
    float y=.137f+j*.213f;
    rect(0,y,dz+.005f,w-.064f,.173f,dark);
    for(int k=-1;k<=1;k++){
     vec3 q=pos(k*w*.286f,y-.043f,dz-.048f);
     for(float s:{-1.f,1.f}){
      vec3 a=q+r*(s*.052f);
      soft(a,r,.089f,.073f,.268f,k==0?cloth:trim);
      m.box(a-Y*.035f,r,.093f,.019f,.274f,enamel);
     }
    }
   }
   pot(pos(-.221f*w,.76f,-.029f),.381f,id);
   box(.178f*w,.793f,.023f,.208f,.069f,.205f,wood);
  }
 }
};
} // namespace indoor
