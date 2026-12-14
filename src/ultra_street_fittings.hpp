#pragma once
#include "metro.hpp"
#include "ultra_street_shapes.hpp"

namespace ultra_street {
struct Fittings:Bench {
 using Bench::Bench;
 // Silk lanterns with shaded gores, ribs, brass caps, cords and tassels.
 void lantern(float ceiling,float drop,u32 fabric)const{
  vec3 c=at(0,ceiling-drop,0);
  Paint brass(0xe5ac4e,METAL,.32f);
  vec3 cloth=rgb(fabric);
  m.bar(c+Y*.172f,at(0,ceiling-.058f,0),.011f,.011f,rubber);
  constexpr int ribs=12;
  constexpr float radius=.168f,height=.189f;
  for(int j=0;j<ribs;j++){
   auto radial=[](float s){return vec2(cos(s),sin(s));};
   auto ray=[&](float arc){auto a=radial(arc*(2*PI/ribs));return r*a.x+n*a.y;};
   u32 base=m.v.size();
   for(int k=-3;k<=3;k++){
    float angle=k*.404f;
    vec3 pole=c+Y*(height*sin(angle));
    for(int t=0;t<=2;t++){
     auto dir=ray(j+t*.5f);
     float wide=radius*cos(angle)*(t==1?1.012f:.971f);
     float shade=(t==1?1.f:.74f)*(1.f-.028f*k*k);
     m.vertex(pole+dir*wide,dir*cos(angle)+Y*sin(angle),{},Paint(cloth*shade,PLAIN,.49f+.25f*shade));
     if(k>-3&&t){
      u32 a=base+(k+2)*3+t-1;
      m.idx.insert(m.idx.end(),{a,a+3,a+1,a+1,a+3,a+4});
     }
    }
   }
  }
  for(float s:{-1.f,1.f}){
   auto a=c+Y*s*.167f;
   m.tube(a,a+Y*s*.027f,.073f,.067f,brass,12);
   m.rod(a+Y*s*.011f,a+Y*s*.021f,.074f,0x6a2a1a,12);
  }
  m.rod(c-Y*.24f,c-Y*.193f,.009f,brass,6);
  oval(c-Y*.24f,Y,.025f,.028f,rgb(0xb32212));
  m.tube(c-Y*.349f,c-Y*.257f,.031f,.013f,0x9b2516,8);
  m.rod(c-Y*.267f,c-Y*.256f,.017f,brass,7);
 }
 // A digital queue dispenser on the outside of a recessed dining-room
 // window. The slot, receipt and perforations are distinct depth layers.
 void queue(RNG& rng)const{
  Paint frame(0x282e2e,METAL),brass(0xb79866,METAL);
  box(0,.081f,0,.434f,.054f,.32f,frame);
  box(0,.6f,0,.094f,1.023f,.081f,brass);
  box(0,1.298f,0,.431f,.738f,.166f,frame);
  face(0,1.309f,.087f,.406f,.684f,0x1b2024);
  label(0,1.574f,.099f,.361f,.084f,"等位",0xf4ca80,.81f);
  face(0,1.397f,.093f,.357f,.221f,{0x35211e,PLAIN,.21f});
  label(0,1.393f,.101f,.322f,.156f,"A"+to_string(10+rng.i(90)),0xff712e,1.37f);
  label(0,1.219f,.099f,.272f,.061f,"取票",0xdac08c,.53f);
  box(0,1.125f,.099f,.243f,.066f,.036f,brass);
  face(0,1.125f,.121f,.184f,.026f,0x241d1c);
  m.rect(at(0,1.083f,.137f),r*.112f,Y*.087f-n*.037f,0xefe9dc);
  for(int j=-4;j<=4;j++)face(j*.034f,1.005f,.091f,.016f,.007f,0x666762);
 }
 // A folding hand truck in the loading recess. The webbing binds the
 // cartons to the frame. Rubber tyres have a separate rim, boss and axle.
 void trolley(RNG& rng)const{
  Paint rail(rng.pick(std::array<u32,3>{0x287988,0xac3621,0x426341}),METAL);
  float load=.183f;
  box(0,.162f,0,.489f,.041f,.361f,rail);
  m.rod(at(-.283f,.166f,-.163f),at(.283f,.166f,-.163f),.021f,chrome,7);
  for(float s:{-1.f,1.f}){
   vec3 q=at(s*.238f,.166f,-.163f);
   m.tube(q-r*s*.029f,q+r*s*.031f,.11f,.11f,rubber,12);
   m.tube(q+r*s*.032f,q+r*s*.039f,.072f,.064f,rail,10);
   m.tube(q+r*s*.04f,q+r*s*.05f,.023f,.023f,chrome,7);
   auto a=at(s*.172f,.137f,-.19f);
   m.rod(a,a+Y*1.126f,.021f,rail,8);
   m.rod(a+Y*.991f,a+Y*1.138f,.028f,rubber,8);
   box(s*.174f,.399f,-.191f,.052f,.213f,.049f,chrome);
  }
  for(float y:{.531f,.805f,1.064f,1.251f})box(0,y,-.19f,.346f,.032f,.037f,rail);
  int count=2+rng.i(2);
  for(int j=0;j<count;j++){
   float w=rng.range(.413f,.49f),h=rng.range(.198f,.278f);
   float y=load+h*.5f;
   auto kraft=rgb(rng.pick(std::array<u32,3>{0xb38456,0xccac74,0xc79962}));
   box(0,y,.031f,w,h,.356f,{kraft,PLASTER});
   face(0,y,.214f,.069f,h,kraft*.79f);
   m.rect(at(0,load+h+.002f,.031f),r*.068f,n*.35f,kraft*.81f);
   face(-.065f,y,.218f,.131f,.081f,0xede7d2);
   for(int k=0;k<8;k++)face(-.106f+.011f*k,y,.222f,.003f+.003f*(k%3),.044f,0x362a21);
   label(.086f,y,.218f,.102f,.06f,"HK",0x593921);
   load+=h+.001f;
  }
  for(float s:{-.148f,.148f}){
   auto strap=at(s,load+.006f,.22f);
   m.bar(strap,at(s,.141f,.219f),.018f,.012f,0x32382d);
   m.bar(at(s,.141f,.219f),at(s,.141f,.117f),.018f,.012f,0x32382d);
   m.bar(strap,at(s,load+.006f,-.19f),.018f,.011f,0x34392e);
   box(s,.392f,.228f,.029f,.054f,.014f,chrome);
  }
 }
 // The sign and drawer are part of the cooler. Cans have rolled metal tops,
 // individual label bands and a tilted fascia strip along each price rail.
 void cooler(RNG& rng)const{
  u32 tint=rng.pick(std::array<u32,3>{0xb2261c,0x1e6872,0x235088});
  box(0,.946f,0,.724f,1.78f,.431f,{tint,METAL});
  face(0,1.659f,.22f,.66f,.268f,{0xfff6df,PLAIN,.76f});
  label(0,1.692f,.227f,.566f,.166f,"凍飲",tint);
  label(0,1.568f,.227f,.56f,.051f,"COLD DRINKS",tint);
  face(0,1.112f,.221f,.663f,.773f,0x1b2c33);
  constexpr u32 tins[]={0xd8381f,0x23784c,0xe38222,0x3569ab,0xeed697,0x99402e};
  for(int j=0;j<3;j++){
   float y=.788f+.241f*j;
   int offset=rng.i(6);
   for(int i=0;i<6;i++){
    auto a=at((i-2.5f)*.1f,y,.266f);
    u32 hue=tins[(offset+i/2)%6];
    turn(a,Y,7,{{0,.031f,chrome},{.009f,.038f,{hue,PLAIN,.19f}},
                {.137f,.038f,{hue,PLAIN,.29f}},{.153f,.031f,chrome},{.155f,0,chrome}});
    m.rect(a+Y*.081f+n*.04f,r*.046f,Y*.037f+r*.012f,0xffedcd);
    m.rect(a+Y*.048f+n*.04f,r*.036f,Y*.008f,0xe8c263);
   }
   box(0,y-.024f,.27f,.639f,.044f,.093f,0xe6e1d3);
   for(float x:{-.2f,0.f,.2f}){
    label(x,y-.025f,.321f,.074f,.043f,"$"+to_string(6+rng.i(6)),0x34281f);
    face(x+.062f,y-.025f,.321f,.02f,.011f,{0x65ef9c,PLAIN,1.1f});
   }
  }
  for(float x:{-.336f,.336f})box(x,1.114f,.27f,.029f,.807f,.125f,chrome);
  box(0,1.501f,.275f,.684f,.023f,.122f,{0xe4f6ff,PLAIN,1.21f});
  m.pane(at(0,1.113f,.333f),r*.649f,Y*.773f,{0x435b6a,47});
  box(.177f,.578f,.232f,.271f,.162f,.061f,0x1c242c);
  face(.124f,.58f,.266f,.114f,.089f,{0x52888a,PLAIN,.61f});
  face(.239f,.581f,.267f,.048f,.098f,0xa7a695);
  face(.239f,.581f,.27f,.008f,.061f,0x222326);
  label(.124f,.58f,.27f,.105f,.041f,"$0.0",0xeff4bb,.74f);
  for(int j=0;j<3;j++)face(-.248f,.523f+.036f*j,.222f,.119f,.012f,0xd6e0d1);
  box(0,.319f,.228f,.535f,.176f,.056f,rubber);
  face(0,.34f,.26f,.493f,.113f,0x515453);
  for(int i=0;i<3;i++)face(0,.113f+.027f*i,.219f,.57f,.014f,0x242729);
 }
 // Stacked capsule dispensers. The clear drums have a back reflector, a
 // layer of randomly sorted toys, a coin lock and a rotary chrome handle.
 void capsules(RNG& rng)const{
  box(0,.122f,0,.706f,.137f,.431f,rubber);
  constexpr u32 shell[]={0xef7d27,0xd53531,0xec557f,0x1b91a1,0x315eaa};
  int hue=rng.i(5);
  for(int row=0;row<2;row++)for(float x:{-.174f,.174f}){
   float y=row*.677f+.189f;
   u32 color=shell[(hue+row+(x<0?2:0))%5];
   box(x,y+.168f,0,.339f,.336f,.411f,0xe3dfd1);
   box(x,y+.149f,.209f,.307f,.25f,.022f,color);
   box(x,y+.49f,-.046f,.329f,.336f,.305f,0x222836);
   box(x,y+.65f,0,.339f,.054f,.414f,color);
   for(float z:{-.16f,.16f})box(x+z,y+.475f,.15f,.014f,.315f,.109f,chrome);
   for(int j=0;j<3;j++)for(int i=0;i<4;i++){
    auto q=at(x+(i-1.5f)*.072f+rng.range(-.005f,.005f),y+.366f+j*.066f,.161f);
    auto axis=unit(Y+r*rng.range(-1.f,1.f));
    turn(q,axis,6,{{-.037f,0,0x6a7782},{-.015f,.033f,0xe1e5d4},{0,.037f,0xd3c6b4},
                   {.015f,.034f,rng.pick(shell)},{.037f,0,0xffc143}});
   }
   m.pane(at(x,y+.474f,.211f),r*.307f,Y*.292f,{0x365466,47});
   face(x,y+.571f,.215f,.269f,.091f,0xffedb5);
   label(x,y+.571f,.221f,.248f,.078f,"扭蛋 $10",0x6a201a);
   auto a=at(x-.044f,y+.17f,.225f);
   m.tube(a,a+n*.025f,.075f,.071f,0x212535,12);
   m.tube(a+n*.027f,a+n*.04f,.057f,.058f,chrome,10);
   m.bar(a+n*.053f-r*.033f-Y*.029f,a+n*.053f+r*.033f+Y*.029f,.029f,.031f,0xf1dfb7);
   face(x+.088f,y+.183f,.224f,.043f,.078f,chrome);
   face(x+.088f,y+.183f,.23f,.008f,.051f,0x19191c);
   box(x,y+.051f,.223f,.149f,.059f,.03f,rubber);
   face(x,y+.062f,.241f,.13f,.032f,0x515355);
   for(int k=0;k<5;k++)face(x+.059f+.015f*k,y+.10f,.225f,.007f,.011f,0xffcd6a);
   for(float s:{-.139f,.139f})face(x+s,y+.252f,.224f,.009f,.009f,chrome);
  }
  box(0,1.633f,0,.685f,.18f,.186f,{0xffedb5,PLAIN,.64f});
  label(0,1.635f,.099f,.604f,.128f,"扭蛋",0xa82829);
 }
 // Apothecary display with small brass-pull drawers and labelled jars.
 void herbs(RNG& rng)const{
  box(0,.839f,0,.69f,1.572f,.335f,0x39251f);
  for(int j=0;j<4;j++)for(int i=0;i<4;i++){
   float x=(i-1.5f)*.161f,y=.187f+j*.135f;
   box(x,y,.173f,.152f,.123f,.027f,rgb(0x865036)*rng.range(.69f,1.11f));
   face(x,y+.021f,.19f,.069f,.029f,0xe1c38f);
   box(x,y-.019f,.205f,.048f,.017f,.039f,{0xdbb676,METAL});
  }
  for(int j=0;j<2;j++){
   float y=.687f+.397f*j;
   box(0,y,.144f,.678f,.048f,.412f,0x77412b);
   for(int i=0;i<3;i++){
    constexpr const char* names[]={"人參","燕窩","花茶","花旗參"};
    auto q=at((i-1)*.208f,y+.024f,.256f);
    u32 herb=rng.pick(std::array<u32,4>{0xb6955d,0x895025,0xd3c099,0x6f592e});
    turn(q,Y,10,{{0,.071f,0x617073},{.021f,.09f,herb},{.229f,.09f,herb},
                 {.258f,.078f,0xb6b8a3},{.272f,.063f,0x807d65},{.284f,.079f,chrome},
                 {.308f,.079f,0x973528},{.313f,0,0xc05831}});
    for(float s:{-.066f,.057f})m.rect(q+r*s+n*.074f+Y*.131f,r*.009f,Y*.169f,{0xe4dab6,PLAIN,.23f});
    face((i-1)*.208f,y+.164f,.352f,.113f,.179f,0x91251c);
    face((i-1)*.208f,y+.164f,.357f,.098f,.157f,0xf3da9f);
    label((i-1)*.208f,y+.164f,.362f,.093f,.069f,names[(j*3+i)%4],0x592417);
   }
  }
  box(0,1.544f,.195f,.687f,.167f,.091f,0x7d241b);
  label(0,1.54f,.249f,.592f,.122f,"中藥",0xffde80,.49f);
 }
 // Hard-shell luggage with a striped nylon carryall. The bag has separately
 // folded end gussets, a dipping zip seam and tensioned webbing handles.
 void luggage(RNG& rng)const{
  Paint shell(rng.pick(std::array<u32,5>{0x335264,0x752f30,0x9b775e,0x255c58,0xb9ae95}),METAL);
  for(float x:{-.176f,.176f})for(float z:{-.088f,.088f}){
   auto hub=at(x,.094f,z);
   m.tube(hub-r*.021f,hub+r*.021f,.043f,.043f,rubber,8);
   box(x,.133f,z,.034f,.055f,.038f,chrome);
  }
  box(0,.468f,0,.487f,.645f,.243f,shell);
  box(0,.468f,0,.447f,.615f,.295f,shell);
  box(0,.468f,0,.497f,.649f,.03f,rubber);
  for(int j=-3;j<=3;j++)box(j*.057f,.458f,.147f,.017f,.511f,.013f,shell);
  box(0,.687f,.16f,.143f,.053f,.016f,chrome);
  face(0,.687f,.169f,.118f,.031f,0x363330);
  for(float x:{-.102f,.102f})box(x,1.016f,-.115f,.028f,.494f,.021f,chrome);
  box(0,1.263f,-.115f,.27f,.043f,.039f,rubber);
  float h=rng.range(.263f,.339f);
  Paint web(rng.yes(.62f)?0x183f6d:0x9a261c);
  constexpr u32 ink[]={0xf4ebda,0xb52923,0xf5ebd8,0x215291};
  auto side=[&](int i,int level,float s){
   float t=i/8.f-1.f;
   float x=t*(level==1?.261f:.238f);
   float z=level==0?.104f:level==1?.135f+.005f*sin(2.4f*i):.044f+.026f*t*t;
   float y=level==0?0:level==1?h*.49f:h-.021f*(1.f-t*t);
   return at(x,.794f+y,.021f+s*z);
  };
  for(int i=0;i<16;i++){
   vec3 tint=rgb(ink[i%4])*rng.range(.88f,1.08f);
   for(float s:{-1.f,1.f})for(int j=0;j<2;j++)
    m.quad(side(i,j,s),side(i+1,j,s),side(i+1,j+1,s),side(i,j+1,s),{tint,PLASTER},{0,0},{.016f,.092f});
   m.quad(side(i,2,-1),side(i+1,2,-1),side(i+1,2,1),side(i,2,1),tint);
   if(i%2==0){
    auto zip=[&](int k){return (side(k,2,-1)+side(k,2,1))*.5f+Y*.003f;};
    m.bar(zip(i),zip(i+2),.009f,.006f,rubber);
   }
  }
  for(int i:{0,16})for(int j=0;j<2;j++)
   m.quad(side(i,j,-1),side(i,j,1),side(i,j+1,1),side(i,j+1,-1),web);
  for(float s:{-1.f,1.f}){
   for(int i:{5,11})for(int j=0;j<2;j++){
    auto a=side(i,j,s)+n*s*.007f,b=side(i,j+1,s)+n*s*.007f;
    m.box3((a+b)*.5f,r*.026f,b-a,n*.013f,web);
   }
   auto handle=[&](int j){
    float angle=PI*(j/8.f);
    return at(.09f*cos(angle),.778f+h+.113f*sin(angle),.021f+s*.055f);
   };
   for(int j=0;j<8;j++)m.bar(handle(j),handle(j+1),.012f,.02f,web);
  }
 }
 // Pegboard with individual folded cable packs and sample headphones.
 void audio(RNG& rng)const{
  box(0,.911f,0,.647f,1.708f,.246f,0x202328);
  face(0,1.027f,.127f,.61f,1.161f,{0xb7bbb8,SHUTTER,.18f});
  box(0,1.681f,.073f,.651f,.17f,.184f,0x252731);
  label(0,1.68f,.171f,.527f,.106f,"耳機",0xf4eee2,.81f);
  box(0,1.588f,.135f,.606f,.017f,.082f,{0xd7e9ff,PLAIN,1.04f});
  for(int j=0;j<2;j++)for(int i=0;i<4;i++){
   auto hue=rng.pick(std::array<u32,4>{0x32323e,0x277079,0x863321,0x26456f});
   float x=(i-1.5f)*.142f,y=.619f+j*.266f;
   box(x,y+.104f,.191f,.014f,.013f,.129f,chrome);
   box(x,y,.204f,.119f,.185f,.042f,hue);
   face(x,y+.101f,.204f,.083f,.043f,hue);
   face(x,y+.057f,.23f,.091f,.016f,0xf5ebda);
   m.circle(at(x,y-.009f,.231f),r*.039f,Y*.039f,0xe0ded8,10);
   m.circle(at(x,y-.009f,.235f),r*.03f,Y*.03f,hue,10);
   box(x+.033f,y-.054f,.237f,.016f,.038f,.009f,chrome);
  }
  for(float x:{-.15f,.15f}){
   Paint hue(rng.pick(std::array<u32,3>{0xe9e3cd,0x292a30,0x97331d}));
   box(x,1.429f,.223f,.033f,.033f,.191f,chrome);
   vec3 c=at(x,1.34f,.248f);
   for(int j=0;j<8;j++){
    auto arc=[&](int i){return c+r*(.093f*cos(i*PI/8))+Y*(.109f*sin(i*PI/8));};
    m.bar(arc(j),arc(j+1),.027f,.021f,hue);
   }
   for(float side:{-1.f,1.f}){
    auto a=c+r*side*.094f;
    m.bar(a,a-Y*.106f,.021f,.02f,chrome);
    auto b=a-Y*.116f;
    m.tube(b-r*side*.046f,b,.057f,.063f,rubber,9);
    m.tube(b,b+r*side*.032f,.063f,.043f,hue,9);
   }
  }
  box(0,.409f,.175f,.662f,.036f,.31f,chrome);
  face(0,.234f,.13f,.417f,.052f,0x4c5051);
 }
};
} // namespace ultra_street
