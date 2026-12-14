#pragma once
#include "ferry_shell.hpp"

namespace ferry::vessel {
// Metric UVs stay on the boards as the hull turns. For varnished trim
// the integer part of the finish selects the section and the fractional
// part picks the timber blank. Negative codes identify the two floors.
constexpr int varnish=137,starSeat=138,shipPaint=139;
inline const Paint lacquer(0x592f19,varnish,3.349f),cream(0xe4ddca,shipPaint,.036f);
inline const Paint green(0x11513d,shipPaint,.051f),enamel(0x34362f,shipPaint,.022f);
inline const Paint brass(0xb59054,METAL,.073f),chrome(0xb2b2a1,METAL,.048f);

// Cached wooden ferries share the support envelope of every passenger
// row. The open lower gallery has slats, the upper saloon enamel inserts.
struct StarFittings:Model {
 explicit StarFittings(const Model&model):Model(model){}
 static float seed(int index){
  return .001f+float(hash32(u32(index)*0xd6e8feb9u)>>12)*(.998f/1048576.f);
 }
 // Extrude an eased plank with its grain running down the long axis.
 // Use independent end-grain caps so the polished edges pick up the
 // fluorescent strips without rounding the whole face of the board.
 void board(vec3 p,vec3 axis,vec3 up,float length,float height,float depth,float bevel,Paint wood){
  auto side=unit(cross(axis,up));
  auto ext=axis*(length*.5f);
  float h=height*.5f,d=depth*.5f,b=min(min(h,d)*.78f,bevel);
  vec2 section[8]={{h-b,-d},{h,-d+b},{h,d-b},{h-b,d},{-h+b,d},{-h,d-b},{-h,-d+b},{-h+b,-d}};
  vec3 edge[8],normal[8];
  for(int j=0;j<8;j++){
   auto q=section[j],t=section[(j+1)%8]-q;
   edge[j]=up*q.x+side*q.y;
   normal[j]=unit(up*t.y-side*t.x);
  }
  for(int j=0;j<8;j++){
   int k=(j+1)%8;
   auto delta=abs(section[j]-section[k]);
   auto across=[&](int i){return delta.x>=delta.y?section[i].x:section[i].y;};
   float a=across(j),c=across(k);
   // Each arris gets a rounded transition between its neighbouring
   // faces. The broad sawn surfaces stay flat all the way to the lip.
   auto n0=normal[j],n1=n0;
   if(!(j&1)){n0=unit(n0+normal[(j+7)%8]*.88f);n1=unit(n1+normal[k]*.88f);}
   u32 at=m.v.size();
   m.vertex(p+edge[j]-ext,n0,{-length*.5f,a},wood);
   m.vertex(p+edge[k]-ext,n1,{-length*.5f,c},wood);
   m.vertex(p+edge[k]+ext,n1,{ length*.5f,c},wood);
   m.vertex(p+edge[j]+ext,n0,{ length*.5f,a},wood);
   m.idx.insert(m.idx.end(),{at,at+1,at+2,at,at+2,at+3});
  }
  for(float s:sides){
   u32 at=m.v.size();
   for(int j=0;j<8;j++)m.vertex(p+edge[j]+ext*s,axis*s,section[j],{wood.c*.821f,varnish,3.73f});
   for(u32 j=1;j<7;j++){
    if(s>0)m.idx.insert(m.idx.end(),{at,at+j,at+j+1});
    else m.idx.insert(m.idx.end(),{at,at+j+1,at+j});
   }
  }
 }
 void floor(float y,float left,float right,float a,float b,bool lower){
  float w=right-left;
  // Continuous top faces eliminate far-field cracks between planks and
  // preserve a single joint grid on both sides of the stair cutout.
  m.rect({(left+right)*.5f,y,(a+b)*.5f},X*w,-Z*(b-a),
         {lower?0x80543bu:0x9a5c35u,varnish,lower?-1.f:-2.f},{left,a},{right,b});
 }
 void bench(vec3 p,int facing,float width,int index,bool upper){
  auto f=Z*float(facing);
  float cut=seed(91*index+(p.x>0?33:61));
  vec3 tone=rgb(upper?0x82421f:0x512d1b)*(.889f+.217f*cut);
  Paint leg=upper?cream:enamel;
  Paint back(tone,varnish,2.f+cut);
  if(!full){
   // Fast keeps the reversible supports but flattens slat bevels and
   // the seat inserts to single faces. Keep the low-detail seat datum.
   m.block(p+Y*.441f,width,.067f,.461f,{tone*.641f,varnish,3.f+cut});
   m.block(p+Y*.856f-f*.215f,width,.196f,.056f,back);
   for(float s:sides){
    auto foot=p+X*(s*.649f);
    m.block(foot+Y*.219f,.043f,.437f,.271f,leg);
    m.bar(foot+Y*.428f,foot-f*.196f+Y*.857f,.034f,.037f,leg);
   }
   if(upper){
    for(int i=-1;i<=1;i++)
     m.rect(p+Y*.4815f+X*(deck::seatPitch(v)*i),X*.435f,-Z*.408f,
            {0xe4ddca,starSeat,cut},{-.2175f,-.204f},{.2175f,.204f});
   }else{
    for(int i=-3;i<=3;i++)
     m.rect(p+Y*.4815f+Z*(i*.064f),X*(width-.082f),-Z*.059f,
            {tone,varnish,seed(73*index+19*i)},{-.688f,-.0295f},{.688f,.0295f});
   }
   return;
  }
  const float pivotX=width*.5f-.023f;
  board(p+Y*.856f-f*.215f,X,unit(Y-f*.106f),width+.014f,.214f,.061f,.0095f,back);
  if(upper){
   board(p+Y*.47f,X,Y,width-.038f,.058f,.442f,.005f,{tone,varnish,3.f+cut});
   for(int i=-1;i<=1;i++){
    auto q=p+X*(deck::seatPitch(v)*i);
    auto pad=seed(373*index+19*i+(p.x<0?61:31));
    m.block(q+Y*.503f,.438f,.014f,.411f,{0xb7b09c,shipPaint,.029f});
    m.rect(q+Y*.511f,X*.435f,-Z*.408f,
           {rgb(0xede8d6)*(.923f+.071f*pad),starSeat,pad},
           {-.2175f,-.204f},{.2175f,.204f});
   }
  }else{
   // Seven narrow slats at deck + 511 mm. The middle one supports the
   // print at window seat 89. Every slat stops short of the pivot arms.
   for(int i=-3;i<=3;i++){
    float piece=seed(index*73+i*19+(p.x<0?485:119));
    auto timber=tone*(.844f+piece*.273f);
    board(p+Y*.493f+Z*(.064f*i),X,Y,width-.082f,.036f,.059f,.0038f,{timber,varnish,piece});
   }
  }
  // Slim strap hinges for the reversible back and a cast shoe at the
  // floor. The shoe and the pivot plate stay inside the row footprint.
  for(float s:sides){
   auto base=p+X*(s*.623f);
   auto hinge=p+X*(s*pivotX);
   auto pivot=hinge+Y*.427f;
   m.block(base+Y*(upper?.426f:.454f),.048f,.041f,.443f,leg);
   for(float d:sides){
    auto toe=base+Z*(d*.193f);
    m.block(toe+Y*.016f,.103f,.027f,.082f,leg);
    m.rod(toe+Y*.021f,base+Z*(d*.161f)+Y*.454f,.019f,leg,6);
    auto bolt=toe+Y*.029f+X*(s*.032f);
    m.circle(bolt,X*.011f,-Z*.011f,chrome,6);
   }
   m.bar(base+Z*.184f+Y*.179f,base-Z*.184f+Y*.179f,.022f,.016f,leg);
   m.rod(base+Y*.427f,pivot+X*(s*.019f),.021f,leg,7);
   m.bar(pivot,hinge-f*.193f+Y*.817f,.027f,.04f,leg);
   m.block(hinge-f*.175f+Y*.835f,.047f,.118f,.033f,leg);
   auto pin=[&](vec3 q,float size){
    m.rod(q+s*X*.012f,q+s*X*.023f,size,leg,8);
    m.circle(q+s*X*.0235f,Y*size,s*Z*size,brass,8);
    m.circle(q+s*X*.0251f,Y*(size*.556f),s*Z*(size*.556f),chrome,6);
   };
   pin(pivot,.031f);
   pin(hinge-f*.175f+Y*.839f,.019f);
  }
  for(float d:sides)
   m.block(p+Y*(upper?.413f:.436f)+Z*(d*.161f),1.277f,.041f,.029f,leg);
 }
 // The deck below is a flat steel ceiling. Above, the headlining and
 // frames follow the curved roof section, including the central crown.
 float canopy(float x)const{
  return top+2.406f+.443f*(1.f-sq(x/(half-.076f)))-.064f;
 }
 void fitting(float s,float z,bool upper,int id){
  float x=s*(upper?1.813f:2.431f),y=upper?canopy(x):top-.196f;
  bool replacement=(id*7+(s>0?5:1))%5==1;
  vec3 tube=upper?rgb(replacement?0xe8f5fb:0xfff9e7):rgb(replacement?0xffefcf:0xffe6b6);
  vec3 output=upper?vec3(.896f,.929f,1.f):vec3(1,.793f,.522f);
  if(replacement)output=mix(output,vec3(.947f,.983f,1.f),.24f);
  float strength=.95f+.117f*seed(113*id+(s>0?361:77));
  m.light({x,y-.229f,z},output*strength,4.421f);
  auto p=vec3(x,y-.141f,z);
  if(!full){
   m.block(p+Y*.037f,.227f,.093f,1.67f,upper?enamel:cream);
   m.block(p,.157f,.048f,1.494f,{tube,PLAIN,1.826f});
   return;
  }
  // Ceramic end caps interrupt the glass and leave dark seams beneath
  // a shallow metal reflector, instead of a single glowing box.
  m.block(p+Y*.101f,.272f,.096f,1.661f,upper?lacquer:cream);
  m.block(p+Y*.043f,.228f,.026f,1.574f,{0xdcd6c7,PLAIN,.291f});
  for(float d:sides){
   auto edge=p+X*(d*.121f);
   m.block(edge+Y*.018f,.016f,.075f,1.596f,upper?enamel:chrome);
   m.block(p+Z*(d*.778f)+Y*.016f,.222f,.106f,.079f,cream);
   auto cursor=p+X*(d*.054f);
   m.rod(cursor-Z*.724f,cursor+Z*.724f,.0235f,{tube,PLAIN,(d>0?2.176f:2.08f)*strength},8);
   for(float end:sides){
    auto q=cursor+Z*(end*.724f);
    m.rod(q,q+Z*(end*.024f),.0265f,chrome,6);
    m.rod(q+Z*(end*.024f),q+Z*(end*.036f),.027f,enamel,6);
   }
  }
 }
 void canopyRib(float a,float b,float z,Paint color){
  // A bent steel or timber flange is closed underneath. The top is
  // embedded in the opaque liner and can be omitted from this mesh.
  auto p=vec3(a,canopy(a),z),q=vec3(b,canopy(b),z);
  constexpr float dz=.023f;
  float drop=.047f;
  for(float d:sides){
   auto x=p+Z*(d*dz),y=q+Z*(d*dz);
   m.quad(x-Y*drop,y-Y*drop,y,x,color,{a,0},{b,drop});
  }
  m.quad(p-Y*drop-Z*dz,q-Y*drop-Z*dz,q-Y*drop+Z*dz,p-Y*drop+Z*dz,
         color,{a,0},{b,2*dz});
 }
 void saloonRoof(float a,float b){
  auto w=half-.076f;
  for(int j=0;j<14;j++){
   float x=w*(j-7)/7.f,z=w*(j-6)/7.f;
   auto r=vec3(x,canopy(x),0),q=vec3(z,canopy(z),0);
   m.quad(r+Z*a,q+Z*a,q+Z*b,r+Z*b,{0xe2dfd5,shipPaint,.091f},{a,x},{b,z});
   for(int t=1;t<16;t++){
    float s=mix(a,b,t/16.f);
    canopyRib(x,z,s,abs(s)<7.1f?lacquer:cream);
   }
  }
  // A boxed centre cable tray with dark rails and transverse joints.
  float y=canopy(0);
  box(0,y-.067f,0,.329f,.172f,b-a,cream);
  for(float d:sides)guardLine(.17f*d,y-.125f,a,b,.059f,lacquer);
  for(int j=-7;j<=7;j++)
   box(0,y-.149f,j*(b-a)/16.f,.309f,.033f,.038f,enamel);
 }
 void lowerRoof(float a,float b){
  float y=top-.196f,w=deck::sideWall(v,false);
  for(int j=1;j<16;j++){
   float z=mix(a,b,j/16.f);
   float clear=z>deck::stairFoot&&z<deck::stairHead?deck::stairHalf:0;
   for(float s:sides){
    float x=s*(w+clear)*.5f;
    if(j%2){box(x,y-.018f,z,w-clear,.042f,.05f,cream);continue;}
    box(x,y-.054f,z,w-clear,.136f,.065f,cream);
    box(x,y-.128f,z,w-clear,.018f,.119f,cream);
   }
  }
  // The posts land within the permanent seat exclusion band. Moving
  // them out into either the aisle or the navigable gallery would
  // introduce an invisible snag at the ends of the passenger rows.
  for(float s:sides){
   float x=s*1.861f;
   guardLine(x,y-.092f,a,b,.157f,cream);
   box(x,y-.177f,0,.214f,.023f,b-a,cream);
   for(float t:sides){
    auto base=vec3(x+s*(.108f+t*.017f),y-.143f,0);
    m.rod(base+Z*a,base+Z*b,.014f,chrome,6);
   }
   for(int j:{1,5,9,13}){
    float z=deck::rows(v)[j].z+deck::rowPitch(v)*.5f;
    auto p=vec3(x,deckY,z),q=at(p,y-.176f);
    m.rod(p,q,.043f,cream,10);
    m.rod(p,p+Y*.214f,.047f,enamel,9);
    m.rod(p+Y*.201f,p+Y*.24f,.049f,brass,9);
    m.tube(q-Y*.115f,q-Y*.039f,.045f,.084f,cream,9,false);
    m.rod(q-Y*.039f,q,.093f,cream,10);
    m.block(p+Y*.013f,.134f,.026f,.152f,enamel);
   }
  }
 }
 void lights(bool upper){
  float a=deck::start(v,upper),b=deck::end(v,upper);
  if(full){
   if(upper)saloonRoof(a,b);else lowerRoof(a,b);
  }else if(upper){
   // Fast retains the curved rib silhouette on the roof itself.
   for(int j=0;j<14;j++){
    float x=(half-.076f)*(j-7)/7.f,z=(half-.076f)*(j-6)/7.f;
    auto p=vec3(x,canopy(x)+.043f,0),q=vec3(z,canopy(z)+.043f,0);
    for(int k=-2;k<=2;k++){
     vec3 offset=Z*(k*2.8275f),edge=Z*.031f;
     m.quad(p+offset-edge,q+offset-edge,q+offset+edge,p+offset+edge,lacquer);
    }
   }
  }else{
   float w=deck::sideWall(v,false);
   for(int j=-3;j<=3;j++){
    float z=j*2.8275f;
    if(z>deck::stairFoot&&z<=deck::stairHead){
     for(float s:sides)box(s*(w+deck::stairHalf)*.5f,top-.246f,z,w-deck::stairHalf,.117f,.09f,cream);
    }else box(0,top-.246f,z,2*w,.117f,.09f,cream);
   }
  }
  for(float s:sides)for(int j=0;j<8;j++)
   fitting(s,mix(a,b,(j+.5f)*.125f),upper,j);
 }
 // Permanently open bays below. The middle upper saloon has paired
 // sliding sash windows, with an open observation gallery at either end.
 void gallery(float s,float a,float b,bool upper){
  float y=upper?top:deckY,x=s*deck::sideWall(v,upper);
  float cap=upper?top+2.406f:top-.194f;
  float sill=y+.84f,head=cap-.19f;
  float middle=.5f*(a+b),span=b-a;
  int bays=max(1,int(round(span/1.918f)));
  float dz=span/bays;
  Paint nickel(0xb5b7b2,shipPaint,-1.f);
  auto lining=[&](float x,float y,float z,float depth,float height,float width,Paint paint){
   m.box({x,y,z},Z,width,height,depth,paint);
  };
  box(x,(y+sill)*.5f,middle,.135f,sill-y,span,upper?cream:green);
  box(x,(cap+head)*.5f,middle,.156f,cap-head,span,cream);
  box(x,head,middle,.203f,.072f,span,cream);
  if(full){
   board({x,sill,middle},Z,Y,span,.104f,.211f,.0095f,{0x61301b,varnish,1.281f});
   guardLine(x-.083f*s,sill-.067f,a,b,.023f,brass);
   guardLine(x-.079f*s,sill-.093f,a,b,.03f,enamel);
   lining(x-s*.089f,y+.088f,middle,.052f,.166f,span,lacquer);
   box(x-s*.091f,y+.171f,middle,.048f,.025f,span,nickel);
  }else box(x,sill,middle,.211f,.104f,span,mahogany);
  // Match the exact hand and wrist sockets used by the portrait pose.
  auto rail=vec3(x-s*.119f,sill+.317f,0);
  if(full)m.rod(rail+Z*a,rail+Z*b,.0225f,nickel,12);
  else beam(rail+Z*a,rail+Z*b,.045f,steel);
  for(int j=0;j<=bays;j++){
   float z=a+j*dz;
   bool timberPost=upper&&abs(z)<7.661f;
   box(x,(sill+head)*.5f,z,.141f,head-sill,.116f,timberPost?Paint(0x492618,varnish,4.637f):cream);
   if(full){
    auto hub=rail+Z*z;
    auto shoulder=timberPost?lacquer:cream;
    box(x,sill+.095f,z,.155f,.091f,.138f,shoulder);
    box(x-.071f*s,sill+.317f,z,.034f,.133f,.064f,shoulder);
    m.rod(hub-Z*.031f,hub+Z*.031f,.033f,nickel,8);
    m.rod(hub+X*(s*.021f),hub+X*(s*.053f),.024f,nickel,6);
    for(float t:sides){
     auto screw=hub+Y*(t*.045f)+X*(s*.028f);
     m.circle(screw,Z*.009f,Y*.009f,brass,6);
    }
    if(!timberPost){
     box(x-.072f*s,(sill+head)*.5f,z,.009f,head-sill-.253f,.051f,cream);
     box(x-.073f*s,head-.117f,z,.031f,.093f,.163f,cream);
    }
   }
   if(j==bays)break;
   float mid=z+.5f*dz;
   bool pane=upper&&abs(mid)<6.65f;
   if(pane)m.pane({x,(sill+head)*.5f,mid},-s*Z*(dz-.089f),Y*(head-sill),window,{dz,head-sill});
   if(!pane){
    for(float t:sides){
     auto p=vec3(x,head-.301f,z+(.5f+t*.5f)*dz);
     m.bar(p,p+Y*.321f-Z*(.29f*t),.091f,.074f,cream);
    }
   }
   box(x+s*.092f,head+.046f,mid,.046f,.054f,dz*.82f,{0xffe6be,PLAIN,.638f});
   if(!full)continue;
   if(pane){
    auto mullion=vec3(x-s*.026f,.5f*(head+sill),mid);
    Paint frame(0x492618,varnish,3.f+seed(j+83));
    m.block(mullion,.089f,head-sill,.059f,{frame.c,varnish,frame.e+1.f});
    lining(x-s*.071f,sill+.074f,mid,.05f,.072f,dz-.062f,frame);
    lining(x-s*.078f,head+.068f,mid,.053f,.237f,dz+.004f,frame);
    lining(x-s*.074f,y+.481f,mid,.027f,.613f,dz-.004f,frame);
    for(float d:sides){
     float centre=mid+d*(dz*.5f-.081f);
     box(x-s*.031f,.5f*(sill+head),centre,.086f,head-sill,.032f,frame);
     box(x-s*.091f,y+.45f,centre,.021f,.539f,.043f,frame);
    }
    m.block(mullion-X*(s*.053f)-Y*.228f,.028f,.076f,.097f,brass);
    m.block(mullion-X*(s*.072f)-Y*.228f,.025f,.022f,.11f,nickel);
   }else{
    // Raised seams and painted rivet rows on the steel bulwark.
    float yy=y+.461f;
    box(x-s*.075f,yy,z+.055f,.019f,.542f,.064f,upper?cream:green);
    for(int k=-1;k<=1;k++)
     m.circle({x-s*.086f,yy+k*.218f,z+.055f},Z*.011f,Y*.011f,upper?cream:green,7);
    box(x-s*.076f,yy,mid,.021f,.018f,dz-.165f,upper?cream:green);
   }
  }
 }
 void companionway(){
  using namespace deck;
  constexpr float z=stairHead+.007f;
  float y=deckY,half=stairHalf;
  // Embossed frame around the direction board, inspection hatch and
  // stainless kick plate. The front stays inside the stair guard.
  for(float s:sides){
   box(s*(half-.04f),(y+top)*.5f,z,.073f,top-y,.029f,green);
   box(s*.671f,y+1.626f,z+.018f,.022f,.439f,.046f,brass);
  }
  for(float d:sides)
   box(0,y+1.626f+d*.211f,z+.018f,1.349f,.019f,.044f,brass);
  box(0,y+.756f,z,.976f,.793f,.026f,enamel);
  box(0,y+.756f,z+.009f,.958f,.774f,.032f,green);
  for(float s:sides){
   box(-.46f,y+.756f+s*.224f,z+.034f,.046f,.089f,.034f,chrome);
   box(.419f,y+.756f+s*.198f,z+.033f,.038f,.067f,.018f,brass);
  }
  box(.419f,y+.756f,z+.049f,.026f,.425f,.034f,chrome);
  box(0,y+.093f,z,1.442f,.157f,.031f,{0x8c9088,shipPaint,-1.f});
  for(int i=0;i<6;i++)box(0,y+1.932f+.038f*i,z,.817f,.016f,.026f,enamel);
 }
 // The emblem follows the tapered stack. Subdivide each spoke finely
 // enough that a chord never disappears behind the cylindrical wall.
 void emblem(float base,float sign){
  auto project=[&](vec2 q){
   float y=1.661f+q.y;
   float r=mix(1.102f,.996f,(y-.448f)/2.596f)+.014f;
   return vec3(sign*r*cos(q.x),base+y,r*sin(q.x));
  };
  auto point=[&](int i){
   return vec2(sin(i*PI*.2f),cos(i*PI*.2f))*(i%2?.279f:.656f);
  };
  for(int j=0;j<10;j++){
   auto a=point(j)/3.f,b=point(j+1)/3.f;
   for(int u=0;u<3;u++)for(int w=0;w<3-u;w++){
    vec2 p=a*float(u)+b*float(w);
    m.tri(project(p),project(p+a),project(p+b),white);
    if(u+w<2)m.tri(project(p+a),project(p+a+b),project(p+b),white);
   }
  }
 }
 void lifebuoy(float s){
  // White rope and ochre straps on the inside of the after bulwark.
  auto p=vec3(s*(deck::sideWall(v,false)-.097f),deckY+.595f,-9.749f);
  for(int i=0;i<24;i++){
   auto radial=[](int n){return Y*cos(float(n)*PI/12.f)+Z*sin(float(n)*PI/12.f);};
   auto a=radial(i),b=radial(i+1);
   bool strap=i%6==0;
   m.rod(p+.276f*a,p+.276f*b,strap?.053f:.05f,strap?brass:cream,6);
   m.bar(p+.339f*a,p+.339f*b,.014f,.014f,cream);
  }
  for(float d:sides){
   auto base=p+d*Z*.271f;
   m.block(base-X*(s*.048f),.029f,.056f,.169f,cream);
  }
 }
 void exterior(){
  float base=top+2.406f;
  for(float s:sides){
   emblem(base,s);lifebuoy(s);
   // Paired louvres and their dark ventilation slots. The faint
   // standing seams curve down to a weathered metal drip edge.
   for(int j=-4;j<=4;j++){
    float z=1.519f*j;
    box(s*2.942f,base+.412f,z,.845f,.068f,1.48f,{0x404f50,shipPaint,.04f});
    for(int k=-3;k<=3;k++)
     m.rect({s*2.942f,base+.609f,z+k*.151f},X*.561f,-Z*.052f,{0x616664,shipPaint,.051f});
   }
   guardLine(s*(half-.039f),base-.149f,-11.381f,11.381f,.053f,{0xb7b9ac,shipPaint,.044f});
   for(float d:sides){
    // End-on views pick out the wheelhouse mullion, lamp hoods and
    // drum of line on each crew foredeck. The last passenger rail is
    // at 11.31 metres, well behind the drums.
    m.block({.968f*s,top+2.164f,d*12.764f},.081f,.072f,2.707f,cream);
    m.rod({2.236f*s,top+1.967f,d*11.356f},{2.236f*s,top+2.014f,d*14.387f},.034f,steel,6);
    auto centre=vec3(.764f*s,1.999f,14.622f*d);
    m.block(centre-Y*.171f,.634f,.177f,.628f,{0x4e5e56,shipPaint,.034f});
    for(float side:sides){
     vec3 q=centre+X*(side*.246f);
     m.block(q,.064f,.376f,.204f,green);
     m.tube(q-X*.025f,q+X*.025f,.24f,.24f,green,10);
    }
    for(int j=-3;j<=3;j++){
     auto p=centre+X*(j*.06f);
     m.rod(p-X*.031f,p+X*.031f,.196f,{0x998e75,shipPaint,.032f},9);
    }
   }
  }
  m.tube({0,base+.394f,0},{0,base+.531f,0},1.176f,1.171f,iron,32,false);
  m.tube({0,base+2.631f,0},{0,base+2.697f,0},1.059f,1.056f,rubber,32,false);
  // Inspection ladder and clipped rungs on the inboard stack face.
  for(float s:sides)
   m.rod({s*.224f,base+.415f,1.199f},{s*.224f,base+3.036f,1.099f},.025f,iron,6);
  for(int j=0;j<9;j++){
   auto p=vec3(0,base+.642f+j*.278f,1.19f-.0106f*j);
   m.rod(p-X*.245f,p+X*.245f,.024f,steel,6);
  }
 }
};
} // ferry::vessel
