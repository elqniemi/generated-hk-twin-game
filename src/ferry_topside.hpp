#pragma once
#include "ferry_deck.hpp"
#include "mesh.hpp"

namespace ferry::vessel {
constexpr array<float,2> sides{-1.f,1.f};
constexpr int timber=132,upholstery=133,plate=134,saloonGlass=135;
inline const Paint pearl(0xe5e7df,PLAIN,.076f),white(0xfafaf2,PLAIN,.117f);
inline const Paint iron(0x454947,METAL),steel(0xa6b2b5,METAL,.03f),rubber(0x192327);
inline const Paint mahogany(0x8e4828,timber,.064f),pine(0x156145,PLAIN,.13f);
inline const Paint orange(0xf16926,PLAIN,.198f),blue(0x164981,PLAIN,.14f);
inline const Paint charcoal(0x1e333d),smoke(0x102536,GLASS,.024f);
inline const Paint window(0x173749,saloonGlass),warm(0xffe6b2,PLAIN,1.42f),cool(0xe5f5ff,PLAIN,1.32f);
inline const Paint navy(0x101f3b,PLAIN,.1f),lime(0xc3d743,PLAIN,.19f);
inline const Paint aid(0xfc6543,PLAIN,.59f),safe(0x32b58d,PLAIN,.58f);

constexpr int hullPaint=148,roofPaint=149,housePaint=150;

// The wheelhouses sit beyond the passenger rails. Their rear and
// outward-facing panes preserve the view across the consoles, through
// the opposite windows and out to the water.
struct Topside {
 Mesh&m;
 const Spec&v;
 int lod;
 bool nearView()const{return lod>=2;}
 bool detailed()const{return lod>=3;}
 static constexpr float edge=4.224f,join=11.39f,mastZ=8.371f;
 static constexpr float exhaust=1.102f;
 static constexpr float mastPad=.443f;
 static float crown(float x){return mastPad*(1.f-sq(x/edge));}
 static constexpr float portHeight=.91f,head=2.112f;
 static constexpr float ringY=.427f;
 // Outer knuckle, tangent and sheer of the rounded deckhouse. The
 // underside is closed all the way to the existing passenger overhang.
 static constexpr vec2 sections[]={{edge,join},{3.972f,12.397f},{3.463f,13.321f},
  {2.804f,14.041f},{1.941f,14.538f},{.983f,14.813f},{0,14.904f}};
 static constexpr int bays=int(std::size(sections))-1;
 static vec3 station(int i,float s,float d){
  return {s*sections[i].x,0,d*sections[i].y};
 }
 Paint jacket()const{return nearView()?Paint(0xeeeae0,housePaint,.083f):pearl;}
 // A finish code above .18 distinguishes the rail from the spray belt.
 static Paint bulwark(){return {0x236347,hullPaint,.229f};}
 // Two concentric bevels share a crown and smooth normals. The board
 // behind the float hides its rear half. Fast needs just the face strip.
 void buoy(vec3 p,vec3 r,vec3 n)const{
  const int count=detailed()?16:10;
  const int rows=detailed()?3:2;
  for(int j=0;j<=count;j++){
   float t=j*(2.f*PI/count);
   vec3 radius=r*sin(t)+Y*cos(t);
   int row=0;
   auto rim=[&](float extent,float depth,float slope,Paint c){
    u32 a=m.v.size();
    m.vertex(p+radius*extent+n*depth,unit(n+slope*radius),{t,extent},c);
    if(row++&&j){
     u32 b=a-rows;
     m.idx.insert(m.idx.end(),{b-1,b,a,a,a-1,b-1});
    }
   };
   rim(.213f,.026f,-1.47f,{0xb4bbb7,PLAIN,.044f});
   if(detailed())rim(.276f,.112f,0.f,white);
   rim(.339f,.033f,1.31f,{0xe4e4d9,PLAIN,.058f});
  }
  if(!detailed())return;
  // Retaining tapes and cradle under the ring, visible from the quay.
  for(float side:sides){
   auto p1=p+(r*(side*.706f)+Y*.708f)*.278f;
   m.rect(p1+n*.113f,(r*(side*.706f)+Y*.708f)*.117f,(Y*(side*.706f)-r*.708f)*.063f,iron);
  }
  m.rect(p+n*.061f-Y*.344f,r*.174f,Y*.044f,steel);
 }
 void console(float d)const{
  const float y=v.upper;
  // The aft partition separates the pilot from the observation rail.
  // Leave the central access panel flanked by clear rear windows.
  vec3 rear=Z*(d*join);
  m.rect(rear+Y*(y+.388f),X*(edge*2),Y*1.168f,{0x35423c,PLAIN,.052f});
  m.rect(rear+Y*(y+2.258f),X*(edge*2),Y*.3f,pearl);
  m.block(rear+Y*(y+1.516f),1.032f,1.194f,.077f,rubber);
  m.rect(rear-Z*(d*.044f)+Y*(y+1.09f),X*.942f,Y*2.091f,pine);
  m.rect(rear-Z*(d*.048f)+Y*(y+1.593f),X*.732f,Y*.73f,smoke);
  m.block({.343f,y+1.049f,d*(join-.069f)},.183f,.045f,.055f,brassFinish());
  for(float s:sides){
   float span=edge-.511f;
   auto p=rear+X*(s*(.511f+span*.5f))+Y*(y+1.537f);
   m.pane(p,X*(-d*span),Y*1.155f,window,{span,1.155f});
   for(float x:{.548f,1.658f,2.833f,4.168f})
    m.block({s*x,y+1.542f,d*join},.101f,1.162f,.088f,pearl);
   vec3 panel={s*.761f,y+.938f,d*13.973f};
   m.block(panel-Y*.393f,1.261f,.92f,.513f,{0x364940,PLAIN,.067f});
   m.block(panel+Y*.051f,1.328f,.138f,.652f,mahogany);
   m.block(panel+Y*.221f,.41f,.254f,.142f,rubber);
   m.rect(panel+Y*.223f-Z*(d*.074f),X*.325f,Y*.173f,{0x6bb4a8,PLAIN,.391f});
   m.rect({s*1.533f,y+2.255f,d*12.642f},X*1.521f,Z*.084f,{0xffe6bd,PLAIN,.876f});
   if(detailed()){
    m.rod(panel+X*(s*.396f),panel+X*(s*.396f)+Y*.334f,.023f,steel,5);
    m.block(panel+X*(s*.396f)+Y*.332f,.094f,.074f,.064f,iron);
    m.block({s*1.029f,y+.578f,d*12.841f},.518f,.152f,.475f,iron);
    m.block({s*1.029f,y+.977f,d*12.632f},.512f,.741f,.094f,charcoal);
    m.rod({s*1.029f,y,d*12.81f},{s*1.029f,y+.55f,d*12.81f},.067f,steel,6);
   }
  }
 }
 static Paint brassFinish(){return {0xb99961,METAL,.056f};}
 void pane(vec3 a,vec3 b,float s,float d,int k)const{
  float width=length(b-a),height=head-portHeight;
  vec3 r=unit(a-b)*(s*d),n=cross(r,Y),p=(a+b)*.5f;
  auto glass=p+Y*((portHeight+head)*.5f);
  if(!nearView()){
   m.rect(glass,r*width,Y*height,smoke);
   if(lod)m.rect(a+Y*((portHeight+head)*.5f)+n*.012f,r*.159f,Y*height,pearl);
   return;
  }
  m.pane(glass,r*width,Y*height,{0x102632,saloonGlass},{width,height});
  // Enamel stiles and the black return around a set-in rubber seal.
  for(float h:sides){
   m.rect(glass+r*(h*(width*.5f-.048f))+n*.009f,r*.098f,Y*height,pearl);
   m.rect(glass+r*(h*(width*.5f-.118f))+n*.014f,r*.044f,Y*height,rubber);
   m.rect(glass+Y*(h*(height*.5f-.037f))+n*.015f,r*(width-.186f),Y*.077f,iron);
  }
  if(detailed()){
   m.bar(a+Y*portHeight+n*.036f,b+Y*portHeight+n*.036f,.077f,.044f,pearl);
   m.rect(glass+Y*(height*.5f-.105f)+n*.022f,r*(width-.237f),Y*.061f,mahogany);
   if(k>=bays-2){
    vec3 hub=glass+n*.058f-Y*.554f-r*.114f;
    m.rod(hub,hub+r*.288f+Y*.573f,.015f,iron,4);
    m.rod(hub+r*.17f+Y*.238f,hub+r*.402f+Y*.871f,.016f,rubber,4);
   }
  }
  buoy(p+Y*ringY+n*.014f,r,n);
 }
 void house(float d)const{
  float y=v.upper;
  if(!lod){
   m.block({0,y+.397f,d*13.024f},6.238f,1.186f,3.452f,pearl);
   m.block({0,y+1.586f,d*13.024f},6.189f,1.197f,3.417f,charcoal);
   m.block({0,y+2.29f,d*13.024f},6.317f,.267f,3.512f,pearl);
   return;
  }
  if(nearView()){
   console(d);
   // A narrow forward light box and its vertical enamel backing.
   vec3 p={0,y+.254f,d*sections[bays].y};
   m.block(p+Y*.897f,.319f,2.369f,.059f,pearl);
   m.block(p+Z*(d*.085f),.363f,.634f,.154f,charcoal);
   m.block(p+Z*(d*.169f),.221f,.412f,.068f,rubber);
   m.circle(p+Z*(d*.207f),X*.088f,Y*.111f,{0xffc777,PLAIN,1.29f},10);
   m.rect({0,y-.197f,d*(join-.041f)},X*8.404f,Z*.082f,pine);
   m.rect({0,y-.073f,d*(join-.041f)},X*8.404f,Z*.082f,iron);
  }
  else m.rect({0,y+1.113f,d*join},X*(edge*2),Y*2.61f,pearl);
  for(float s:sides){
   auto roof=[&](vec3 p){
    return p+Y*(2.406f+crown(p.x)-.078f*(abs(p.z)-join));
   };
   auto back=[&](int i){
    float x=s*edge*(bays-i)/bays;
    // The junction samples the same piecewise curve as the saloon.
    int n=nearView()?7:3;
    float t=abs(x)*n/edge;
    int j=min(n-1,int(t));
    float h=mix(crown(edge*j/n),crown(edge*(j+1)/n),t-j);
    return vec3(x,y+2.406f+h,d*join);
   };
   for(int i=0;i<bays;i++){
    auto a=station(i,s,d)+Y*y,b=station(i+1,s,d)+Y*y;
    vec3 c=roof(a),e=roof(b),u=back(i),w=back(i+1);
    auto lip=[&](vec3 p){return p+Y*(head+.032f)+unit(cross(Y,b-a))*(.013f*s*d);};
    auto low=[](vec3 p){return p-Y*.197f;};
    m.quad(low(a),low(b),b+Y*.039f,a+Y*.039f,pine);
    m.quad(a+Y*.039f,b+Y*.039f,b+Y*portHeight,a+Y*portHeight,jacket(),
           {-.5f*length(b-a),portHeight-ringY},{.5f*length(b-a),.039f-ringY});
    m.quad(a+Y*head,b+Y*head,e,c,pearl);
    if(i)m.quad(low(a),low(b),low(at(w,y)),low(at(u,y)),pine);
    else m.tri(low(a),low(b),low(at(w,y)),pine);
    pane(a,b,s,d,i);
    // Each end uses the actual roof coordinates for drainage and paint.
    auto triangle=[&](vec3 a,vec3 b,vec3 c){
     vec3 n=unit(cross(b-a,c-a));u32 base=m.v.size();
     for(auto q:{a,b,c})m.vertex(q,n,flat(q),{pearl.c,roofPaint,pearl.e});
     m.idx.insert(m.idx.end(),{base,base+1,base+2});
    };
    if(i)triangle(u,c,w);
    triangle(c,e,w);
    if(nearView()){
     m.quad(lip(a),lip(b),b+Y*(head-.003f),a+Y*(head-.003f),iron);
     if(i)m.quad(a,b,at(w,y),at(u,y),iron);
     else m.tri(a,b,at(w,y),iron);
    }
   }
  }
 }
 // The sheer is read from the exact moulded section, including the
 // knuckle above the mooring deck. Keep the strake on the dry side.
 void bulwarks(vec3 a,vec3 b,float side,int panel)const{
  vec3 tangent=unit(horiz(b-a))*side;
  vec3 normal=cross(Y,tangent);
  vec3 capA=at(a,2.417f),capB=at(b,2.417f);
  m.quad(a,b,capB,capA,bulwark(),{a.z,.843f},{b.z,.083f});
  m.bar(capA,capB,.084f,.062f,{0x3e8070,PLAIN,.091f});
  if(!nearView())return;
  if(panel==2){
   m.text((capA+capB)*.5f-Y*.285f+normal*.019f,tangent,Y,.211f,
          "STAR FERRY",{0xf5ddb0,LABEL,.314f},1.814f);
  }
  if(!detailed())return;
  if(panel==1||panel==3){
   // A dark cheek in an oval reinforcement, clear of the line drum.
   vec3 port=(capA+capB)*.5f-Y*.291f+normal*.018f;
   m.circle(port,tangent*.134f,Y*.083f,steel,10);
   m.circle(port+normal*.005f,tangent*.111f,Y*.064f,rubber,10);
  }
  m.bar(a+Y*.062f+normal*.019f,b+Y*.062f+normal*.019f,.04f,.035f,iron);
 }
 void foredeck(float d)const{
  m.rect({0,2.157f,d*16.88f},X*.188f,Y*.519f,pine);
  if(!detailed())return;
  // Paired lines from the mooring drums and a dogged access cover.
  vec3 p={0,1.872f,15.744f*d};
  m.block(p,1.252f,.081f,.641f,{0x303a39,PLAIN,.072f});
  m.block(p+Y*.047f,1.147f,.069f,.553f,{0x55605c,PLAIN,.059f});
  for(float s:sides){
   m.block(p+X*(s*.427f)+Y*.099f,.158f,.044f,.058f,iron);
   vec3 reel={s*.764f,2.186f,d*14.622f};
   vec3 lead={s*.751f,2.125f,d*16.505f};
   m.rod(reel,lead,.038f,{0x9a8f75,timber,.043f},6);
  }
 }
 void mast(float base,float d)const{
  // A single raked support at each end, a transverse yard, halyards and
  // a narrow signal aerial. The feet sit on the crown or a raised collar.
  vec3 p={0,base+mastPad,d*mastZ};
  vec3 a=p+Y*3.906f,b=p+Y*3.212f;
  if(!nearView()){
   m.bar(p,a,.116f,.119f,pearl);
   if(lod)m.bar(b-X*1.082f,b+X*1.082f,.081f,.073f,pearl);
  }else{
   m.tube(p,a,.098f,.048f,white,detailed()?8:6,false);
   m.tube(p-Y*.018f,p+Y*.148f,.249f,.153f,iron,8,false);
   m.rod(b-X*1.115f,b+X*1.115f,.047f,pearl,6);
   m.rod(a,a+Y*.624f,.019f,iron,4);
   m.rod(p-Z*(d*2.187f),b-Y*.092f,.051f,white,6);
   auto anchor=vec3(0,base+crown(0)-.138f,d*13.612f);
   m.rod(anchor,a-Y*.174f,.015f,iron,4);
   m.block(anchor-Y*.027f,.156f,.138f,.168f,steel);
   if(detailed()){
    for(float side:sides){
     vec3 foot=p+X*(side*.786f)-Y*.018f;
     m.rod(foot,b+X*(side*.916f),.014f,steel,4);
     m.block(foot,.145f,.078f,.168f,iron);
     m.rod(b+X*(side*.691f),b-Y*.599f,.021f,pearl,5);
    }
    m.rod(a-Y*.292f,a-Y*.242f,.08f,rubber,7);
    m.rod(b-Y*.141f,b+Y*.081f,.109f,steel,7);
    m.rod(p+Y*.145f,p+Y*.315f,.124f,pearl,8);
    m.block(p-Y*.014f-Z*(d*2.187f),.204f,.104f,.215f,iron);
    m.rod(b+Y*.357f-X*.368f,b+Y*.357f+X*.368f,.058f,pearl,6);
   }
  }
  m.block(a,.117f,.154f,.117f,cool);
 }
 void stack(float base)const{
  // Cream liner with a black cap, rolled hoops and a dark throat. The
  // emblems in the full model wrap around the taper rather than floating.
  vec3 p=Y*base;
  if(!lod){
   m.block(p+Y*1.716f,1.968f,2.827f,1.982f,pearl);
   m.block(p+Y*2.87f,2.069f,.456f,2.094f,rubber);
   return;
  }
  int n=nearView()?24:12;
  m.tube(p+Y*.422f,p+Y*3.044f,exhaust,.996f,{0xddd8c9,PLAIN,.097f},n,false);
  m.tube(p+Y*2.587f,p+Y*3.119f,1.052f,1.068f,rubber,n,false);
  m.circle(p+Y*3.11f,X*1.067f,Z*1.067f,{0x101617},n);
  if(!detailed())for(float s:sides){
   vec3 c={s*1.079f,base+1.661f,0};
   auto tip=[&](int i){return c+(Z*sin(i*PI*.2f)+Y*cos(i*PI*.2f))*(i%2?.228f:.533f);};
   for(int i=0;i<10;i++)m.tri(c,tip(i),tip(i+1),rubber);
  }
  if(!nearView())return;
  m.tube(p+Y*.688f,p+Y*.759f,1.121f,1.119f,rubber,n,false);
  m.tube(p+Y*3.075f,p+Y*3.148f,1.099f,1.091f,iron,n,false);
  if(detailed()){
   for(float s:sides){
    auto q=p+X*(s*.361f);
    m.tube(q+Y*3.106f,q+Y*3.273f,.255f,.229f,iron,10,false);
    m.circle(q+Y*3.247f,X*.234f,Z*.234f,{0x080c10},10);
   }
  }
 }
 void cowls(float base,float s)const{
  // A dark return shades the lip of each pressed vent cover. Fast
  // substitutes the recessed slot field for individual angled blades.
  float x=s*2.942f;
  m.block({x,base+.24f,0},.895f,.22f,13.928f,pearl);
  if(!nearView())return;
  for(int j=-4;j<=4;j++){
   vec3 p={x,base+.379f,j*1.519f};
   m.block(p,.862f,.096f,1.483f,charcoal);
   m.block(p+Y*.081f,.871f,.098f,1.446f,white);
   auto centre=p+Y*.139f;
   m.rect(centre,X*.647f,Z*1.188f,{0x666d6b,PLAIN,.067f});
   if(detailed())for(int k=-3;k<=3;k++)
    m.rect(centre+Y*.018f+Z*(.164f*k),X*.647f,Z*.113f+Y*.029f,{0xb5b7af,PLAIN,.052f});
  }
 }
};
} // ferry::vessel
