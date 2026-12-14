#pragma once
#include "ambient.hpp"
#include "ultra_street_shapes.hpp"

// D'Aguilar Street at Lan Kwai Fong and Wing Wah Lane. +U goes up the
// street, +V turns down Lan Kwai Fong. See docs/lkf.md for the references.
namespace lkf {
constexpr vec3 origin(-936.3f,0,4199.4f);
constexpr vec3 U(-.803f,0,.596f),V(.596f,0,.803f);
inline vec3 site(float u,float v,float y=0){return origin+U*u+V*v+Y*y;}
// The building survey stops at the walls. Keep walkers in front of the
// bar ledges, café tables and street furniture set out on the pavement.
inline bool blocked(vec3 p){
 if(abs(p.x-origin.x)>41.f||abs(p.z-origin.z)>33.f)return false;
 float u=dot(p-origin,U),v=dot(p-origin,V);
 if(abs(v)<3.15f||abs(v)>16.3f)return false;
 auto ledge=[&](float lo,float hi,float a,float b){return u>lo&&u<hi&&v>a&&v<b;};
 auto post=[&](float x,float z,float r){return sq(u-x)+sq(v-z)<sq(r);};
 if(v<0){
  return ledge(3.21f,4.14f,-15.99f,-5.45f)||ledge(3.36f,6.65f,-6.69f,-5.45f)||
         ledge(6.39f,13.58f,-6.68f,-4.94f)||ledge(13.71f,20.22f,-6.69f,-4.56f)||
         ledge(20.1f,39.86f,-6.69f,-5.21f);
 }
 if(ledge(-12.65f,-6.86f,3.91f,4.79f)||ledge(3.93f,9.45f,7.36f,8.87f)||
    ledge(4.44f,8.59f,6.34f,7.52f)||ledge(14.86f,25.39f,4.82f,5.67f)||
    ledge(25.28f,31.72f,3.50f,4.94f)||ledge(31.62f,44.61f,4.09f,4.94f))return true;
 if(post(3.314f,5.528f,.217f)||post(3.826f,3.738f,.217f)||
    post(3.246f,7.608f,.218f)||post(2.541f,5.813f,.313f))return true;
 for(float x:{10.474f,14.14f})for(float z:{8.154f,7.014f,5.631f})
  if(post(x,z,.231f))return true;
 return false;
}
using Front=ultra_street::Bench;
inline const Paint trim{0x2a292c,METAL},brass{0xc99c5b,METAL,.08f},bulb{0xffce81,PLAIN,1.8f};
inline const Paint granite{0x959394,STONE},porcelain{0xe2d6c6,PLATE,.09f},iron{0x171623,METAL};
inline void panel(const Front& f,float x,float y,float z,float w,float h,u32 tint,float bright,int style=0){
 f.m.rect(f.at(x,y,z),f.r*w,Y*h,{tint,LED,bright},{float(style),0},{float(style+1),1});
}

// A shallow bar interior with glass, bottle shelves, low counter and
// individual pendant lamps. Leave the pavement beyond the counter clear.
inline void bar(const Front& f,float x,float y,float w,const string& name,u32 neon,int quality){
 const Paint wood{0x753924,BRICK,.15f},oak{0x9d6136,PLAIN,.18f};
 f.box(x,y+1.23f,-.21f,w,3.98f,.54f,wood);
 f.box(x,y+1.62f,.078f,w-.18f,2.38f,.06f,0x1e1218);
 for(int j=0;j<3;j++){
  float u=x+w*(j-1)*.291f;
  f.face(u,y+1.78f,.116f,w*.279f,1.82f,{0x974229,ROOM,.61f});
  for(float s:{-.5f,.5f})f.box(u+s*w*.289f,y+1.62f,.181f,.062f,2.33f,.133f,trim);
 }
 for(int j=0;j<3;j++){
  float h=y+1.068f+j*.495f;
  f.box(x,h,.211f,w-.306f,.073f,.24f,oak);
  f.face(x,h-.046f,.252f,w-.34f,.023f,bulb);
  if(quality<2)continue;
  const u32 drinks[]={0x8e462a,0xeff4cf,0xb87c27,0x387762,0xd78f32,0xc45c31};
  RNG rng(20261u+j+u32(w*648));
  for(float i=x-w*.431f;i<x+w*.43f;i+=rng.range(.115f,.192f)){
   float b=rng.range(.143f,.288f);
   Paint glass{rng.pick(drinks),PLAIN,rng.range(.36f,.56f)};
   f.box(i,h+.042f+b*.5f,.207f,.082f,b,.089f,glass);
   f.box(i,h+.077f+b,.207f,.043f,.078f,.043f,glass);
   f.face(i,h+.041f+b*.49f,.254f,.072f,b*.47f,{0xf7cb91,PLAIN,.44f});
  }
 }
 f.box(x,y+.272f,.4f,w-.17f,1.406f,.65f,wood);
 f.box(x,y+1.01f,.402f,w-.1f,.098f,.721f,oak);
 f.face(x,y+.913f,.738f,w-.4f,.046f,{neon,PLAIN,1.14f});
 for(int j=-1;j<2;j++){
  float u=x+j*w*.287f;
  f.box(u,y+2.588f,.554f,.018f,.663f,.022f,trim);
  f.m.tube(f.at(u,y+2.28f,.554f),f.at(u,y+2.4f,.554f),.137f,.028f,brass);
  f.m.tube(f.at(u,y+2.222f,.554f),f.at(u,y+2.28f,.554f),.07f,.104f,bulb);
 }
 for(float s:{-.5f,.5f})f.box(x+s*(w-.2f),y+1.21f,.242f,.2f,3.75f,.61f,trim);
 f.box(x,y+3.127f,.315f,w,.775f,1.06f,iron);
 f.face(x,y+3.418f,.855f,w-.205f,.023f,{neon,PLAIN,.82f});
 f.label(x,y+3.087f,.862f,w-.36f,.508f,name,neon,1.41f);
 f.m.light(f.at(x,y+2.223f,1.125f),vec3(1.34f,.49f,.21f)+rgb(neon)*.66f,7.f);
}

// Shop tables are set back inside the café apron. The small glazed
// candle and turned pedestal catch the same lights as the back bar.
inline void bistro(const Front& f,int quality){
 for(float x:{1.42f,3.54f}){
  auto p=f.at(x,.56f,1.343f);
  Paint wood{0xaf6635,PLAIN,.091f};
  f.m.tube(p-Y*.72f,p+Y*.031f,.226f,.214f,trim);
  f.m.rod(p,p+Y*.967f,.06f,brass);
  f.m.tube(p+Y*.935f,p+Y*1.013f,.431f,.426f,wood,14);
  f.m.tube(p+Y*1.012f,p+Y*1.031f,.436f,.436f,brass,14);
  f.m.tube(p+Y*1.031f,p+Y*1.183f,.053f,.045f,bulb);
  if(quality<2)continue;
  for(float side:{-1.f,1.f}){
   auto stool=p+f.r*side*.62f;
   f.m.tube(stool+Y*.62f,stool+Y*.692f,.173f,.18f,wood,9);
   for(float i:{-1.f,1.f})for(float j:{-1.f,1.f}){
    auto d=f.r*i+f.n*j;
    f.m.bar(db.floorPoint(stool+d*.14f),stool+d*.11f+Y*.63f,.03f,.03f,trim);
   }
   f.m.tube(p+Y*1.044f+f.r*side*.236f,p+Y*1.19f+f.r*side*.236f,.039f,.044f,{0xe1b469,PLAIN,.63f});
  }
 }
}

// Layered glazing and a loose row of tables seen through the two
// storeys of Corner Café. Keep the fixtures behind the front pane.
inline void cafe(const Front& f,float x,float y,int bay,bool upper,int quality){
 float glow=upper?.306f:.423f;
 f.face(x,y,.168f,2.035f,2.474f,{upper?0x9a4936u:0xbb6742u,ROOM,glow});
 f.face(x,y+1.078f,.179f,1.899f,.034f,{0xffc15a,PLAIN,.774f});
 for(int j=-1;j<=1;j++){
  float u=x+j*.609f;
  float drop=.66f+.147f*cos(u*3.2f+y);
  f.box(u,y+1.13f-drop*.5f,.193f,.015f,drop,.02f,brass);
  f.m.tube(f.at(u,y+1.055f-drop,.198f),f.at(u,y+1.186f-drop,.198f),.128f,.045f,brass,7);
  f.m.tube(f.at(u,y+.996f-drop,.198f),f.at(u,y+1.063f-drop,.198f),.053f,.09f,bulb,7);
 }
 f.box(x,y-.753f,.208f,1.214f,.061f,.147f,{0xb67649,PLAIN,.213f});
 f.box(x,y-.968f,.222f,.073f,.422f,.081f,iron);
 for(float s:{-1.f,1.f}){
  f.box(x+s*.737f,y-.736f,.221f,.182f,.704f,.081f,{0x622c28,PLAIN,.165f});
  f.box(x+s*.546f,y-.924f,.221f,.312f,.092f,.081f,trim);
  if(quality>=2)f.box(x+s*.373f,y-.655f,.229f,.073f,.138f,.061f,{0xf9d680,PLAIN,.56f});
 }
 if(!bay){
  f.m.circle(f.at(x,y+.002f,.317f),f.r*.511f,Y*.511f,{0x142932,PLAIN,.71f},26);
  f.m.circle(f.at(x,y+.002f,.323f),f.r*.468f,Y*.468f,{0xfff0cc,PLAIN,.851f},26);
  f.m.circle(f.at(x,y+.002f,.328f),f.r*.434f,Y*.434f,{0x175041,PLAIN,.55f},26);
  f.label(x,y+.102f,.333f,.793f,.215f,"CORNER",0xfffaeb,1.21f);
  f.label(x,y-.089f,.333f,.661f,.194f,upper?"CAFE":"HOT POT",0xfffaeb,1.09f);
 }
 f.m.pane(f.at(x,y,.29f),f.r*2.065f,Y*2.497f,{0x4d4644,47});
}

inline void butterfly(Groups& fixtures,int quality){
 // 23 D'Aguilar. A projecting L-shaped video wall wraps the corner
 // below a second landscape screen, framed by the square light boxes.
 auto p=site(3.627f,-5.875f,32.45f);
 auto& m=fixtures.get(p,16);
 for(int side=0;side<2;side++){
  float s=side?1.f:-1.f;
  Front f{m,p,side?-V:-U};
  float x=s*5.038f;
  f.box(x,9.739f,-.44f,10.08f,12.76f,.82f,trim);
  panel(f,x,9.74f,-.022f,10.065f,12.587f,0xff1339,1.349f,4);
  // Reflective return on the side of each small square cabinet.
  if(quality>=2){
   for(int i=1;i<17;i++)f.box(s*10.065f*i/17.f,9.74f,.002f,.044f,12.585f,.098f,trim);
   for(int i=0;i<22;i++)f.box(x,3.447f+12.587f*i/21.f,.003f,10.07f,.042f,.108f,trim);
  }
  float mid=s*6.267f;
  f.box(mid,8.805f,.065f,6.51f,5.75f,.186f,iron);
  for(int j=0;j<2;j++)for(int i=-1;i<=1;i++){
   float b=mid+i*2.087f,h=7.49f+j*2.645f;
   cafe(f,b,h,i,j==1,quality);
  }
  f.box(mid,6.34f,.319f,6.24f,.038f,.04f,brass);
  f.box(mid,11.632f,.282f,6.47f,.119f,.112f,trim);
  f.face(mid,11.563f,.347f,6.35f,.078f,{0x4994ff,PLAIN,1.43f});
  f.face(mid,11.681f,.347f,6.35f,.034f,{0xff2981,PLAIN,1.22f});
  // The wide, higher display goes around the same fold.
  f.box(s*4.8f,18.79f,-1.815f,9.679f,3.984f,3.76f,iron);
  panel(f,s*4.744f,18.792f,.077f,9.628f,3.712f,0x1985ed,1.13f);
  f.label(s*4.6f,19.11f,.098f,7.53f,1.508f,"H A R B O U R",0xfffaf0,1.31f);
  f.label(s*4.6f,17.963f,.098f,6.19f,.675f,"香   港",0xfffeef,1.22f);
  f.box(s*4.85f,16.381f,-.691f,9.721f,.801f,1.366f,trim);
  for(int j=1;j<=5;j++)f.box(s*(j*1.711f),16.353f,.023f,.081f,.797f,.119f,brass);
  f.box(s*1.3f,7.941f,-.097f,2.904f,15.892f,.594f,iron);
  float a=s*1.23f;
  panel(f,a,11.212f,.207f,2.821f,9.005f,0xe01853,1.185f);
  for(int j=0;j<3;j++){
   const char* zh[]={"蘭","桂","坊"};
   string letter=side?zh[j]:string(1,"LKF"[j]);
   f.label(a+.043f,13.679f-j*2.49f,.217f,2.307f,side?2.492f:2.979f,letter,0x561329,.189f);
   f.label(a,13.726f-j*2.49f,.226f,2.307f,side?2.492f:2.979f,letter,0xfff8e6,1.17f);
  }
  f.face(a,4.78f,.21f,2.813f,3.855f,{0x141020,PLAIN,.33f});
  // Four folded facets form the hotel butterfly mark.
  for(float t:{-1.f,1.f}){
   auto apex=f.at(a,5.477f,.23f);
   m.tri(apex,f.at(a+t*.422f,5.969f,.23f),f.at(a+t*.314f,5.507f,.23f),{t>0?0xf9ed79u:0xf954f7u,PLAIN,1.19f});
   m.tri(apex,f.at(a+t*.247f,5.461f,.23f),f.at(a+t*.316f,5.18f,.23f),{t>0?0xff67e8u:0x9af6f3u,PLAIN,1.13f});
  }
  f.label(a,4.83f,.236f,2.178f,.387f,"BUTTERFLY",0xfff5e8,1.184f);
  f.label(a,4.361f,.236f,1.09f,.255f,"O N   L K F",0xfff2fb,.908f);
  f.face(a,1.498f,.219f,2.739f,2.631f,{0x16383e,PLAIN,.44f});
  f.label(a,1.879f,.236f,1.453f,.37f,"23",0x9ad4f1,.85f);
  f.label(a,1.416f,.236f,2.26f,.189f,"D'AGUILAR  STREET",0xcdeadf,.86f);
  if(!side)bar(f,-6.354f,1.042f,6.92f,"CORNER BAR",0xbbe8ff,quality);
  else{
   f.box(6.32f,-2.681f,-.29f,7.13f,12.24f,.821f,iron);
   for(int j=0;j<3;j++){
    float b=3.992f+j*2.174f;
    f.face(b,1.61f,.132f,2.016f,3.416f,{0x76604a,ROOM,.61f});
    for(float a:{-1.f,1.f})f.box(b+a*1.005f,1.644f,.179f,.048f,3.428f,.049f,bulb);
    f.face(b,3.325f,.187f,2.019f,.041f,bulb);
   }
  }
 }
 m.light(p+Y*3.579f+V*1.924f-U*.68f,{4.91f,.23f,.761f},11.4f);
 m.light(p+Y*2.072f-U*1.63f-V*1.975f,{.169f,1.15f,1.861f},8.7f);
}

// Tented arrival canopy on the broad granite steps at California Tower.
// Model the half ellipse as a sequence of connected panels with metal ribs.
inline void canopy(const Front& f){
 float x=8.273f;
 auto roof=[&](float a,float z){
  return f.at(x+cos(a)*1.873f,4.921f+sin(a)*.577f,z);
 };
 Paint canvas{0x634745,PLAIN,.19f};
 for(int j=0;j<18;j++){
  float a=j*PI/18.f,b=(j+1)*PI/18.f;
  f.m.quad(roof(a,0),roof(a,2.83f),roof(b,2.83f),roof(b,0),canvas);
  auto q=roof(a,2.83f),v=roof(b,2.83f);
  f.m.tri(f.at(x,4.717f,2.83f),v,q,canvas);
  f.m.bar(q,v,.027f,.032f,brass);
  for(float z:{.05f,1.366f,2.77f})
   f.m.bar(roof(a,z)-Y*.04f,roof(b,z)-Y*.04f,.041f,.058f,trim);
 }
 f.box(x,4.666f,2.789f,3.747f,.519f,.085f,canvas);
 for(float side:{-1.f,1.f}){
  float u=x+side*1.833f;
  f.box(u,4.666f,1.397f,.076f,.519f,2.85f,canvas);
  f.box(u,4.418f,1.397f,.073f,.028f,2.84f,brass);
  f.m.sign(f.at(u+side*.042f,4.67f,1.408f),-side*f.n,2.526f,.292f,"CALIFORNIA  TOWER",0xf5dfb7,.64f);
  for(float z:{.15f,1.29f,2.673f}){
   f.m.rod(f.at(u,1.32f,z),f.at(u,4.51f,z),.053f,brass);
   f.box(u,4.449f,z,.101f,.154f,.131f,trim);
  }
 }
 f.label(x,5.005f,2.854f,2.592f,.323f,"CALIFORNIA",0xffebcc,.96f);
 f.label(x,4.762f,2.854f,2.012f,.254f,"T O W E R",0xffebcc,.96f);
 f.label(x,4.535f,2.854f,1.399f,.209f,"加 州 大 廈",0xffebcc,.87f);
 for(int j=0;j<3;j++){
  float z=.414f+j*.892f;
  f.box(x,5.067f,z,.043f,.444f,.043f,brass);
  f.m.tube(f.at(x,4.759f,z),f.at(x,4.887f,z),.154f,.097f,bulb);
 }
 f.m.light(f.at(x,4.19f,2.144f),{2.716f,1.549f,.829f},8.733f);
}

inline void california(Groups& fixtures,int quality){
 auto p=site(4.034f,8.304f,33.113f);
 auto& m=fixtures.get(p,16);
 Front f{m,p,U};
 bistro(f,quality);
 // The café at the corner and the return along Lan Kwai Fong.
 bar(f,2.708f,.507f,5.295f,"CIAO  CHOW",0xffdcb3,quality);
 for(int side=0;side<2;side++){
  Front d{m,p,side?-V:U};
  float s=side?-1:1;
  d.box(s*5.471f,8.819f,-.262f,10.969f,9.701f,.608f,porcelain);
  for(int i=0;i<4;i++){
   d.box(s*(1.275f+i*2.72f),11.635f,.053f,2.62f,3.33f,.051f,trim);
   d.face(s*(1.275f+i*2.72f),11.687f,.085f,2.48f,3.127f,{0x36536c,GLASS,.098f});
   d.face(s*(1.275f+i*2.72f),12.854f,.097f,2.248f,.038f,{0xffe6aa,PLAIN,.568f});
  }
  d.box(s*5.471f,9.118f,.075f,10.95f,.483f,.216f,porcelain);
  d.box(s*5.471f,10.756f,.473f,10.951f,.083f,.093f,trim);
  d.m.pane(d.at(s*5.471f,10.334f,.48f),d.r*10.95f,Y*.851f,{0x718984,47});
  d.box(s*5.471f,9.83f,.253f,10.957f,.18f,.521f,porcelain);
  d.box(s*5.471f,8.561f,.085f,10.95f,.195f,.267f,brass);
  d.box(s*5.471f,4.333f,.157f,10.96f,.441f,.419f,trim);
  panel(d,s*5.468f,6.506f,.207f,10.937f,3.857f,0xffbd63,1.713f,6);
  d.box(s*5.471f,4.586f,.215f,10.973f,.062f,.068f,bulb);
  if(side){
   d.box(-5.472f,-3.104f,-.614f,10.941f,14.427f,.965f,trim);
   for(int j=0;j<6;j++){
    d.face(-.903f-j*1.822f,1.747f,-.113f,1.722f,3.629f,{0xbd723a,ROOM,.9f});
    d.face(-.903f-j*1.822f,2.998f,-.1f,1.469f,.033f,bulb);
   }
   d.label(-5.4f,6.53f,.232f,8.831f,1.074f,"C A L I F O R N I A",0xffebca,1.14f);
   d.label(-5.4f,5.748f,.232f,4.77f,.612f,"加 州 大 廈",0xffdfaa,1.12f);
  }
 }
 f.label(2.766f,6.657f,.269f,4.771f,1.764f,"LKF",0xffdc90,1.59f);
 f.label(2.766f,5.432f,.269f,4.583f,.477f,"L A N   K W A I   F O N G",0xfff0d7,1.25f);
 f.box(8.093f,2.499f,-.22f,5.524f,4.78f,.561f,{0x4f312c,PLAIN,.167f});
 for(int j=0;j<3;j++){
  float x=6.465f+j*1.616f;
  f.face(x,2.958f,.099f,1.521f,3.258f,{0x673c32,ROOM,.58f});
  panel(f,x,3.159f,.104f,.965f,1.49f,j==0?0x00afff:j==1?0xf944a1:0xfe7832,1.69f);
  f.label(x,3.202f,.111f,.876f,.31f,j==0?"LIVE":j==1?"JAZZ":"DANCE",0xfff6df,1.12f);
 }
 // Steps are confined to the deep setback, off the through pavement.
 for(int i=0;i<7;i++){
  float y=1.936f-i*.145f,z=1.18f+i*.316f;
  f.box(8.126f,y-.423f,z,5.501f,.846f,.348f,granite);
  f.face(8.126f,y-.064f,z+.177f,5.403f,.038f,{0xe4c999,PLAIN,.57f});
 }
 f.box(8.126f,1.242f,.502f,5.481f,1.389f,1.042f,granite);
 canopy(f);
 // Tall glazed lobby adjoining the original stone podium.
 Front l{m,site(14.947f,5.065f,34.853f),U};
 l.box(5.155f,9.001f,-.522f,10.257f,19.727f,.986f,trim);
 for(int j=0;j<4;j++)for(int i=0;i<5;i++){
  float x=1.054f+i*2.044f,h=2.231f+j*4.62f;
  l.face(x,h,.015f,1.961f,4.529f,{j?0x37536fu:0xe49953u,ROOM,j?.197f:.782f});
  l.face(x,h+1.758f,.041f,1.664f,.065f,{0xe3edff,PLAIN,j?.335f:1.034f});
  l.box(x+.964f,h,.035f,.055f,4.58f,.185f,trim);
 }
 l.box(5.167f,8.013f,.214f,8.976f,5.237f,.341f,iron);
 panel(l,5.167f,8.014f,.399f,8.719f,4.998f,0x1183ff,1.28f);
 l.label(5.167f,8.388f,.421f,7.761f,1.277f,"AFTER  DARK",0xffffff,1.29f);
 l.label(5.167f,7.041f,.421f,6.04f,.558f,"C E N T R A L",0xffffef,1.14f);
 l.m.light(l.at(4.f,2.13f,1.f),{1.922f,.868f,.295f},9.f);
}

// Street fixtures and the corner plate that appears in so many photographs.
inline void junction(Groups& fixtures,int quality){
 vec3 p=db.floorPoint(site(3.57f,4.633f));
 auto&m=fixtures.get(p,16);
 Front f{m,p,unit(-V+.286f*U)};
 for(float side:{-1.f,1.f}){
  auto q=f.at(side*.931f,0,0);
  m.rod(q,q+2.874f*Y,.041f,chrome,8);
  m.tube(q,q+.238f*Y,.08f,.072f,trim);
 }
 f.box(0,2.589f,0,2.06f,.632f,.081f,trim);
 for(float s:{-1.f,1.f}){
  auto a=f.at(0,2.589f,.048f*s);
  m.rect(a,f.r*1.988f,Y*.556f,{0xf2f5ee,PLAIN,.476f});
  m.text(a+Y*.114f+f.n*(.007f*s),s*f.r,Y,.257f,"Lan Kwai Fong",{0x0b121e,LABEL},1.691f);
  m.text(a-Y*.129f+f.n*(.007f*s),s*f.r,Y,.324f,"蘭 桂 坊",{0x0b121e,LABEL},1.334f);
  for(float t:{-1.f,1.f})m.circle(a+f.r*t*.926f+f.n*(s*.008f),f.r*.013f,Y*.013f,chrome,7);
 }
 auto q=db.floorPoint(site(3.246f,7.608f));
 m.rod(q,q+2.79f*Y,.043f,chrome,8);
 m.circle(q+2.69f*Y,V*.478f,Y*.478f,{0x858897,METAL},28);
 m.circle(q+2.69f*Y-U*.061f,V*.478f,Y*.478f,{0xffefe3,PLAIN,.324f},28);
 m.circle(q+2.69f*Y-U*.069f,V*.446f,Y*.446f,{0xd91520,PLAIN,.561f},28);
 m.rect(q+2.69f*Y-U*.076f,V*.647f,Y*.173f,{0xfff6eb,PLAIN,.56f});
 // Warm, shielded pendant on the promenade by the coffee bar.
 auto post=db.floorPoint(site(2.541f,5.813f));
 Paint bronze{0x534138,METAL};
 m.rod(post,post+5.372f*Y,.069f,bronze);
 m.tube(post,post+.664f*Y,.152f,.111f,trim);
 auto top=post+5.292f*Y;
 m.tube(top-.092f*Y,top+.176f*Y,.123f,.024f,bronze);
 auto lamp=top-U*.832f-Y*.306f;
 m.rod(top-Y*.057f,lamp+Y*.189f,.044f,bronze);
 m.rod(top-Y*.421f,lamp+Y*.189f,.029f,bronze);
 m.tube(lamp,lamp+Y*.211f,.366f,.092f,trim,12);
 m.tube(lamp-Y*.051f,lamp,.368f,.371f,brass,12);
 m.tube(lamp-Y*.219f,lamp-Y*.052f,.13f,.286f,bulb,12);
 m.light(lamp-Y*.437f,{4.133f,1.994f,.612f},11.7f);
 // The decorative lights belong to the café post. The surveyed street
 // lamps along the kerb can fall over independently of the buildings.
 for(float y=3.02f;y<4.77f;y+=quality>=2?.131f:.281f)
  m.box(post+Y*y,U,.173f,.034f,.173f,{0xffca5b,PLAIN,1.36f});
}

// Projecting blades are readable downhill as well as along the bar row.
inline void blade(const Front& f,float x,float y,float depth,float w,float h,
                  const string& title,u32 ink,bool vertical=false){
 f.box(x,y,depth,.201f,h,w,trim);
 for(float dy:{-.35f,.35f})f.box(x,y+dy*h,depth*.5f,.122f,.092f,depth,iron);
 for(float s:{-1.f,1.f}){
  Front d{f.m,f.at(x+.107f*s,y,depth),f.n*(-s)};
  d.face(0,0,0,w-.048f,h-.047f,{ink,PLAIN,.88f});
  d.face(0,0,.01f,w-.132f,h-.133f,{0x24172a,PLAIN,.288f});
  if(vertical){
   float step=(h-.228f)/title.size();
   for(int i=0;i<int(title.size());i++)
    d.label(0,h*.5f-.114f-step*(i+.5f),.021f,w-.201f,step*1.14f,title.substr(i,1),ink,1.86f);
  }else d.label(0,0,.021f,w-.224f,h-.163f,title,ink,1.46f);
 }
}

// D'Aguilar 26 and The Plaza bookend the approach from Queen's Road.
inline void approach(Groups& fixtures,int quality){
 auto p=db.floorPoint(site(-9.75f,4.213f),.117f);
 Front f{fixtures.get(p,16),p,U};
 f.box(0,3.931f,-.176f,5.464f,9.362f,.431f,trim);
 for(int j=-1;j<2;j++){
  float x=j*1.765f;
  f.face(x,1.434f,.051f,1.693f,3.257f,{0x623736,ROOM,.605f});
  f.face(x,5.631f,.051f,1.65f,3.538f,{0x75392e,ROOM,.314f});
  for(float s:{-1.f,1.f}){
   f.box(x+s*.849f,1.466f,.091f,.059f,3.339f,.126f,brass);
   f.box(x+s*.839f,5.716f,.089f,.061f,3.615f,.129f,brass);
   f.face(x+s*.751f,1.452f,.112f,.043f,3.061f,{0xff8a59,PLAIN,.937f});
  }
  f.box(x,1.169f,.083f,1.636f,.071f,.077f,trim);
  f.face(x,2.686f,.109f,1.426f,.054f,bulb);
  if(quality>=2)for(int i=0;i<8;i++){
   float b=x+(i-3.5f)*.196f;
   f.box(b,5.697f,.177f,.047f,3.423f,.097f,{0x945844,PLAIN,.146f});
  }
 }
 f.box(0,3.369f,.17f,5.456f,.844f,.679f,iron);
 f.face(0,3.041f,.518f,5.097f,.037f,{0xff603a,PLAIN,1.285f});
 f.label(0,3.402f,.526f,4.66f,.543f,"D ' A G U I L A R    2 6",0xffe6c6,1.16f);
 f.m.light(f.at(.982f,2.711f,1.042f),{2.6f,.68f,.27f},7.462f);
 // A projecting double-sided blade on the small end wall.
 blade(f,1.897f,6.352f,.997f,1.635f,3.312f,"D26",0xff473f,true);
 Front end{f.m,f.at(2.694f,0,0),V};
 end.box(2.629f,2.923f,-.105f,5.374f,6.724f,.27f,trim);
 for(int j=0;j<3;j++){
  float x=.849f+j*1.744f;
  end.face(x,1.684f,.069f,1.586f,3.17f,{j?0xe08638u:0xce4341u,ROOM,.605f});
  end.face(x,2.87f,.089f,1.509f,.038f,bulb);
  end.face(x,1.977f,.089f,.836f,1.171f,{0x49332b,PLAIN,.33f});
  end.label(x,2.143f,.111f,.712f,.313f,j==0?"BAR":j==1?"26":"HK",0xffdec5,.98f);
 }
 end.label(2.677f,3.67f,.086f,4.097f,.64f,"D'AGUILAR",0xffdec5,.88f);
 // Purple spill from the upper lounge across the street. Preserve the
 // procedural storefront and its independently placed entry downstairs.
 auto q=db.floorPoint(site(-5.624f,-4.566f));
 Front r{fixtures.get(q,16),q,-U};
 r.box(0,6.69f,-.168f,8.695f,3.923f,.438f,trim);
 for(int j=-2;j<3;j++){
  float x=j*1.689f;
  r.face(x,6.69f,.071f,1.573f,3.541f,{0x513666,ROOM,.491f});
  r.face(x,5.115f,.102f,1.56f,.063f,{0xff3779,PLAIN,.821f});
  r.face(x,8.23f,.102f,1.56f,.074f,{0x4bbdff,PLAIN,1.441f});
 }
 r.box(0,5.934f,.117f,7.626f,.847f,.073f,trim);
 r.label(0,5.921f,.187f,6.431f,.494f,"T H E   P L A Z A   L K F",0xf4ccff,1.118f);
 r.m.light(r.at(1.15f,3.132f,.814f),{.492f,.355f,2.287f},8.9f);
}

inline void upperStreet(Groups& fixtures,int quality){
 // Opposite California Tower, the projecting verandah along Winner House.
 struct Shop {float u,w;const char* title;u32 light;};
 const Shop shops[]={
  {16.98f,6.19f,"CARAT",0xffc460},{23.42f,6.34f,"MINE",0xff3592},
  {29.99f,6.65f,"TAO",0xff7134},{36.551f,6.31f,"NO.  19",0x48ecdc},
  {28.51f,6.214f,"INSOMNIA",0x3999ff},{34.98f,6.479f,"THE  CHINA  BAR",0xff3237},
  {41.36f,6.19f,"GRAFFITI",0xffd953}};
 for(int j=0;j<7;j++){
  const auto&t=shops[j];
  bool left=j>=4;
  auto p=db.floorPoint(site(t.u,left?4.351f:-5.482f),.243f);
  Front f{fixtures.get(p,18),p,left?U:-U};
  auto& m=f.m;
  f.box(0,2.862f,-.622f,t.w,8.448f,1.161f,iron);
  if(j==0||j==4)bar(f,0,.182f,t.w,t.title,t.light,min(quality,2));
  else{
   for(int i=-1;i<=1;i++){
    float x=i*t.w*.312f;
    f.face(x,1.295f,.028f,t.w*.302f,3.519f,{i?0xc57946u:t.light,ROOM,.589f});
    for(int k=0;k<4;k++)f.face(x,2.669f-.217f*k,.037f,t.w*.254f,.041f,{i?0xffbe7eu:t.light,PLAIN,.77f});
    f.box(x+t.w*.149f,1.31f,.059f,.049f,3.367f,.095f,brass);
   }
   f.box(0,3.23f,.147f,t.w,.952f,.48f,trim);
   f.label(0,3.174f,.396f,t.w-.607f,.891f,t.title,t.light,1.64f);
   f.face(0,2.791f,.396f,t.w-.095f,.044f,{t.light,PLAIN,1.227f});
   m.light(f.at(0,2.167f,1.15f),rgb(t.light)*1.779f,7.27f);
  }
  for(int i=-2;i<=2;i++){
   float x=i*(t.w-.18f)*.2f;
   f.face(x,5.172f,.017f,(t.w-.469f)*.2f,2.679f,{j%2?0xa57462u:0xbc976eu,ROOM,.403f});
   f.face(x,6.24f,.027f,(t.w-1.11f)*.2f,.055f,{t.light,PLAIN,1.044f});
   f.box(x,4.191f,.26f,.038f,.739f,.032f,trim);
  }
  f.box(0,4.562f,.26f,t.w,.063f,.055f,brass);
  f.box(0,3.699f,.498f,t.w,.156f,1.62f,trim);
  f.face(0,3.676f,1.317f,t.w-.084f,.062f,{t.light,PLAIN,1.311f});
  if(!left){
   for(int i=0;i<32;i++)f.face(t.w*((i+.5f)/32.f-.5f),3.493f,1.291f,.052f,.129f,bulb);
  }
  if(j==0){
   blade(f,-2.61f,5.73f,1.825f,1.71f,3.619f,"CARAT",0xffbc41,true);
  }else if(j==1){
   blade(f,.08f,5.517f,2.229f,2.59f,1.33f,"MINE",0xff2585);
  }else if(j==2){
   blade(f,1.26f,5.177f,1.862f,1.928f,1.49f,"TAO",0xff5d2f);
  }else if(j==4){
   blade(f,-2.432f,5.549f,1.214f,.847f,5.228f,"LIVEMUSIC",0x38afff,true);
  }else if(j==5){
   blade(f,-.738f,5.593f,1.593f,1.641f,2.621f,"BAR",0xff5348,true);
  }
 }
 // The billboard facing approaching visitors, inspired by the double
 // drinks poster near the bend. An original illustration and lettering.
 vec3 p=site(40.37f,-4.846f,52.46f);
 Front f{fixtures.get(p,16),p,unit(-V-.455f*U)};
 f.box(0,0,-.191f,6.521f,10.433f,.372f,iron);
 for(float side:{-1.f,1.f})f.box(0,side*4.426f,-.913f,.185f,.141f,1.661f,trim);
 panel(f,0,0,.017f,6.161f,10.149f,0x087864,1.04f,2);
 for(int j=-1;j<2;j++){
  float x=j*1.366f;
  float y=j==0?.287f:-.362f;
  f.m.quad(f.at(x-.423f,y-2.214f,.031f),f.at(x+.423f,y-2.214f,.031f),
           f.at(x+.586f,y+1.381f,.031f),f.at(x-.586f,y+1.381f,.031f),
           {j?0xe29223u:0xffb042u,PLAIN,.952f});
  f.face(x,y+1.374f,.051f,1.193f,.511f,{0xffe6c1,PLAIN,.91f});
  f.face(x-.368f,y-.272f,.049f,.059f,2.77f,{0xffefb9,PLAIN,1.143f});
  f.face(x,y-2.219f,.059f,.904f,.091f,bulb);
 }
 f.label(0,3.602f,.05f,5.459f,1.359f,"中 環",0xffeca7,1.28f);
 f.label(0,-3.557f,.05f,5.52f,1.416f,"D R A F T",0xfffbde,1.17f);

 // A fabric promotion banner below the upper block, carried by cables.
 auto a=site(19.18f,5.27f,43.616f);
 auto b=site(19.18f,-6.481f,43.616f);
 for(float y:{0.f,-1.257f})f.m.bar(a+Y*y,b+Y*y,.029f,.029f,iron);
 Front d{f.m,(a+b)*.5f-Y*.63f,-V};
 d.box(0,0,0,8.904f,1.352f,.037f,{0x331127,PLAIN,.57f});
 d.label(0,.121f,.031f,7.829f,1.085f,"L A N   K W A I   F O N G",0xffd9a2,1.022f);
 d.face(0,-.447f,.036f,8.611f,.04f,{0xff514a,PLAIN,1.283f});
}

inline void build(Groups& fixtures,Key k,int quality){
 if(k!=Key{-6,26})return;
 butterfly(fixtures,quality);
 california(fixtures,quality);
 junction(fixtures,quality);
 upperStreet(fixtures,quality);
 approach(fixtures,quality);
}
// The imported pedestrian network is below the roadway here. Populate
// the shop thresholds and follow the raised pavement on either side.
// Submit to the ordinary city crowd so culling, contact, collision
// avoidance, animation and the maximum number of people stay shared.
template<class Ped,class Scene>
inline void nightlife(vector<Ped>& people,const Camera& c,float time,int quality,const Scene& city){
 if(distance(c.eye,site(14.f,0,34.f))>83.f)return;
 auto person=[&](float u,float v,vec3 facing,float phase,u32 id,bool idle){
  vec3 p=city.surfacePoint(site(u,v))+Y*.013f;
  float d=distance(c.eye,p);
  if(d<(idle?1.06f:.88f)||d>(quality==0?25.f:51.f)||
     !c.intersects(p-vec3(.59f,.14f,.59f),p+vec3(.59f,2.1f,.59f)))return;
  people.push_back({p,unit(facing),phase,d,id,false,false,idle});
 };
 // Small conversational groups outside the bars. Preserve unobstructed
 // routes along the street and down the middle of both side lanes.
 struct Pair {float u,v,angle;};
 constexpr Pair groups[]={{5.18f,6.11f,.15f},{9.02f,5.3f,-.5f},{4.25f,4.55f,1.35f},
  {5.56f,-4.844f,-.45f},{9.04f,-4.6f,.37f},{12.3f,-4.68f,-.11f},
  {17.75f,-4.6f,.08f},{21.6f,-4.78f,-.33f},{24.8f,-4.61f,.41f},
  {31.7f,-4.38f,.06f},{33.92f,3.54f,.05f},{29.1f,3.29f,-.03f},
  {-3.63f,-4.04f,.05f},{-6.64f,3.65f,-.41f},{-.58f,5.58f,.8f}};
 u32 id=6201999u;
 for(auto q:groups){
  float a=cos(q.angle),b=sin(q.angle);
  for(float s:{-1.f,1.f})
   person(q.u-.551f*s*a,q.v-.551f*s*b,(a*U+b*V)*s+.123f*V,0,id++,true);
 }
 for(float side:{-1.f,1.f})for(int j=0;j<7;j++){
  RNG rng(id);
  float speed=rng.range(.94f,1.33f);
  float t=mod(time*speed+j*15.3f+rng.range(0.f,3.5f),120.f);
  float u=-19.f+min(t,120.f-t);
  float v=side*(side>0?3.387f:3.88f)+.106f*sin(t*.71f);
  person(u,v,t<60.f?U:-U,time*speed/2.6f+rng.f(),id++,false);
 }
}
}
