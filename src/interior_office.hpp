#pragma once
#include "interior_domestic.hpp"

namespace indoor {
struct Workplace : FixtureFrame {
 explicit Workplace(const FixtureFrame&frame):FixtureFrame(frame){}
 Paint white{0xe0e2dc},metal{0x5c6e73,METAL};
 void paper(vec3 c,vec3 axis,float width,float height,u32 key){
  vec3 dir=out(axis);
  m.rect(c,axis*width,dir*height,0xf2eee3);
  for(int j=0;j<7;j++){
   float w=width*(.41f+fraction(key,j)*.397f);
   vec3 q=c+axis*(w*.5f-width*.417f)+dir*(height*(.103f*j-.369f));
   m.rect(q+Y*.002f,axis*w,dir*(j==0?.009f:.003f),j==0?0x184754:0x67696a);
  }
 }
 void pad(float x,float z,float s,u32 key){
  vec3 q=pos(x,.782f,z);
  if(pick(key,2)%3==0){
   // Compact open notebook computer tilted toward a conference chair.
   m.box(q,r,.308f,.017f,.201f,chrome);
   m.rect(q+Y*.01f,r*.269f,n*.101f,0x243035);
   vec3 v=Y*.187f-n*(s*.045f);
   vec3 a=q+v*.5f-n*(s*.097f);
   m.box3(a,r*.309f,v,n*.012f,metal);
   m.rect(a+n*(.011f*s),r*.287f,v*.913f,{0x185875,PLAIN,.31f});
   for(int j=0;j<4;j++)m.rect(a+n*(.014f*s)+v*(.267f-j*.12f),r*(.211f-.023f*j),v*.039f,0xb6d5d9);
  }else{
   m.box(q,r,.242f,.012f,.254f,pick(key,9)%2?Paint(0x285056):trim);
   paper(q+Y*.007f,r*s,.22f,.231f,key);
   m.rod(q+r*.085f+Y*.014f-n*.061f,q+r*.085f+Y*.014f+n*.094f,.005f,dark,5);
  }
  if(pick(key,3)%3)cup(q+r*.218f);
  else Domestic(*this).bottle(q+r*.202f,.207f,0x76a1b3);
 }
 void speaker(){
  // Table cable raceway and gooseneck microphones at alternate places.
  box(0,.788f,0,w*.731f,.024f,.091f,dark);
  int count=max(1,int(w/1.26f));
  for(int i=0;i<count;i++){
   vec3 c=pos(w*.69f*((i+.5f)/count-.5f),.803f,0);
   vec3 b=c+Y*.132f+n*(i%2?.114f:-.114f);
   m.box(c,r,.113f,.032f,.083f,metal);
   m.rod(c,b,.007f,dark,5);
   m.tube(b,b+Y*.043f,.013f,.018f,dark,7);
   m.circle(b+Y*.047f,r*.009f,n*.009f,{0x9fe0a2,PLAIN,.43f},7);
  }
 }
 void office(){
  float z=-.32f;
  bool work=f.kind==Work||f.kind==Clinic;
  Paint felt=(pick(f.owner,920)%2)?Paint(0x45646c,PLASTER):Paint(0x63716e,PLASTER);
  if(work&&w>1.18f){
   // A screen, rail and wiring trough on the far edge of the desk.
   float span=w-.083f;
   box(0,.964f,-.656f,span,.441f,.043f,felt);
   box(0,1.187f,-.656f,span+.016f,.021f,.046f,metal);
   box(0,.671f,-.562f,span-.118f,.103f,.116f,metal);
   for(float s:{-1.f,1.f})box(s*(span*.5f-.073f),.912f,-.646f,.034f,.467f,.063f,chrome);
   if(pick(id,321)%3!=0){
    float x=(pick(id,91)%2?1.f:-1.f)*w*.36f;
    rect(x,1.042f,-.685f,.201f,.147f,0xe7dcb7);
    for(int k=0;k<4;k++)rect(x,1.073f-k*.024f,-.69f,.146f,.008f,0x37484c);
   }
  }
  bool dual=work&&w>1.49f&&pick(id,47)%2;
  if(dual)for(float s:{-1.f,1.f})monitor(pos(s*.274f,.777f,z-.099f),unit(r+n*(s*.14f)),.526f);
  else monitor(pos(0,.777f,z-.125f),r,.593f);
  box(0,.787f,z+.144f,.423f,.021f,.139f,dark);
  for(int i=-2;i<=2;i++)box(0,.799f,z+.144f+.024f*i,.392f,.005f,.016f,0x333b40);
  box(.319f,.783f,z+.137f,.173f,.011f,.207f,0x354347);
  box(.317f,.801f,z+.15f,.063f,.026f,.092f,chrome);
  if(w>1.3f){
   box(-w*.36f,.345f,z,.34f,.68f,.58f,0x666d6e);
   for(int i=0;i<3;i++){
    box(-w*.36f,.15f+i*.21f,z+.295f,.32f,.187f,.025f,0xd4d3c9);
    box(-w*.36f,.194f+i*.21f,z+.316f,.12f,.021f,.02f,chrome);
   }
   paper(pos(-w*.314f,.781f,z+.144f),unit(r+n*.074f),.21f,.242f,id);
   cup(pos(w*.327f,.781f,z+.159f));
   if(!dual){
    if(pick(id,178)%2)pot(pos(w*.333f,.778f,z-.15f),.242f,id);
    else{
     // In-tray, colour-coded folders and a ceramic pen pot.
     for(int j=0;j<4;j++)box(w*.302f,.794f+j*.031f,z-.131f,.239f,.029f,.237f,j%2?white:felt);
     vec3 q=pos(-w*.293f,.779f,z-.123f);
     m.tube(q,q+Y*.113f,.042f,.047f,white,8);
     for(int j=-2;j<=2;j++)m.bar(q+Y*.104f+r*(j*.013f),q+r*(j*.021f)+Y*(.17f+fraction(id,j+712)*.034f),.007f,.007f,j?dark:Paint(0xc86442));
    }
   }
  }
 }
 void files(){
  float dz=d*.5f;
  Paint frame(0x45535b,METAL);
  box(0,1.102f,-.023f,w,2.184f,d-.043f,frame);
  int count=clamp(int(round(w/.86f)),1,6);
  float unit=(w-.047f)/count;
  constexpr u32 colours[]={0x395b69,0x39464d,0xc0ad8e,0x717e7a,0x436d63,0x313947,0x596c86,0x7d4d46};
  for(int j=0;j<count;j++){
   float x=(j+.5f-count*.5f)*unit;
   box(x,.49f,dz-.023f,unit-.025f,.84f,.069f,white);
   box(x+unit*.34f,.669f,dz+.023f,.019f,.178f,.031f,metal);
   for(int i=0;i<3;i++){
    float y=.933f+i*.405f;
    box(x,y,0,unit-.015f,.034f,d+.019f,chrome);
    int binders=clamp(int(unit/.081f),3,13);
    float step=(unit-.052f)/binders;
    u32 key=pick(id,j*3+i);
    bool packets=pick(key,1)%4==0;
    for(int k=0;k<binders;k++){
     if(packets&&k>=binders-4){
      if(k==binders-4)for(int t=0;t<5;t++)
       box(x+unit*.5f-.034f-step*2.f,y+.042f+t*.046f,.011f,step*3.86f,.041f,d*.741f,t%2?white:cloth);
      continue;
     }
     float u=x+(k+.5f-binders*.5f)*step;
     float height=.341f+.024f*fraction(key,k/3);
     box(u,y+.023f+height*.5f,dz-.143f,step-.005f,height,.296f,colours[pick(key,k/4)%8]);
     rect(u,y+.257f,dz+.009f,step*.747f,.129f,0xf0eee2);
     rect(u,y+.283f,dz+.012f,step*.573f,.015f,0x46525c);
     rect(u,y+.248f,dz+.012f,step*.469f,.006f,0x929794);
     rect(u,y+.212f,dz+.012f,step*.596f,.019f,key%3?0x536e88:0x9b4838);
     if(k%3==0)label(u,y+.157f,dz+.012f,step*.76f,.038f,to_string(1+j*50+i*15+k),0xe2dfd1,.04f);
     m.circle(pos(u,y+.096f,dz+.009f),r*.015f,Y*.015f,chrome,7);
     m.circle(pos(u,y+.096f,dz+.012f),r*.011f,Y*.011f,dark,7);
    }
   }
  }
  box(0,2.172f,0,w+.013f,.045f,d+.048f,chrome);
 }
 void copier(){
  float z=d*.5f;
  box(0,.464f,0,w,.894f,d,white);
  box(0,.921f,0,w,.071f,d+.011f,dark);
  box(0,1.013f,-.061f,w-.048f,.126f,d-.11f,white);
  box(0,1.104f,-.084f,w-.121f,.063f,d-.123f,metal);
  for(int i=0;i<3;i++){
   float y=.161f+i*.164f;
   rect(0,y,z+.004f,w-.079f,.154f,0xb2bcbf);
   box(0,y+.034f,z+.01f,.284f,.043f,.026f,dark);
  }
  rect(0,.721f,z+.004f,w-.137f,.199f,dark);
  box(0,.664f,z+.047f,.244f,.043f,.133f,0xf4f3eb);
  box(w*.227f,.971f,z,.233f,.143f,.053f,dark);
  rect(w*.227f,.971f,z+.029f,.186f,.099f,{0x468893,PLAIN,.42f});
 }
 void examination(){
  for(float side:{-1.f,1.f}){
   box(side*w*.362f,.317f,0,.069f,.634f,d*.748f,chrome);
   box(side*w*.362f,.056f,0,.106f,.09f,d*.822f,metal);
  }
  box(0,.594f,0,w,.074f,d,metal);
  soft(pos(0,.707f,0),r,w,.166f,d,{0x3e8884,PLASTER});
  soft(pos(-w*.336f,.847f,0),r,.453f,.124f,d*.841f,white);
  box(.192f,.79f,0,w*.577f,.009f,d*.89f,white);
  for(int i=-2;i<=2;i++)box(.123f*i,.798f,0,.004f,.003f,d*.876f,0xb6cbca);
 }
 void board(){
  float h=min(1.33f,w*.588f),y=1.56f;
  // Stand the AV panel on twin columns, including in glazed corner bays.
  if(f.kind==Meeting||f.kind==Reception){
   box(0,.043f,0,w*.681f,.066f,d,metal);
   for(float s:{-1.f,1.f})box(s*w*.218f,y*.481f,-.063f,.041f,y*.962f,.064f,metal);
  }
  box(0,y,0,w,h,.066f,dark);
  if(f.kind==Takeaway){image(0,y,.041f,w-.076f,h-.069f,3);return;}
  if(f.kind==Class){
   rect(0,y,.041f,w-.065f,h-.044f,{0x254942,PLASTER});
   label(0,y+.266f,.049f,w*.681f,.213f,"香港   HONG KONG");
   for(int k=-1;k<=1;k++)label(0,y+.049f-k*.144f,.048f,w*.684f,.115f,k==0?"A B C D E F":"1  2  3  4  5  6");
   box(0,y-h*.5f,.081f,w,.027f,.122f,wood);return;
  }
  bool welcome=f.kind==Reception;
  rect(0,y,.04f,w-.059f,h-.058f,{0x102e3a,PLAIN,.37f});
  harbour(m,pos(w*.18f,y+.028f,.045f),r,w*.572f,h-.17f);
  label(-w*.292f,y+.081f,.049f,w*.293f,h*.287f,welcome?"歡迎光臨|WELCOME":"維多利亞港|VICTORIA HARBOUR",0xf1e3c4,.87f);
  rect(-w*.292f,y-h*.163f,.048f,w*.259f,.008f,0xeac079);
  rect(0,y-h*.5f+.077f,.048f,w-.084f,.032f,{0x2d6872,PLAIN,.31f});
  if(!welcome){
   box(0,y+h*.5f+.034f,0,.289f,.069f,.071f,dark);
   m.circle(pos(0,y+h*.5f+.034f,.042f),r*.023f,Y*.023f,0x6daaa7,10);
   box(0,y-h*.5f-.088f,0,w*.581f,.099f,.097f,metal);
  }
 }
};
} // namespace indoor
