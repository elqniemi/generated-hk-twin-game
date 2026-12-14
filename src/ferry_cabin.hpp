#pragma once
#include "ferry_shell.hpp"

namespace ferry::vessel {
struct Cabin:Model {
 using Model::Model;
 static constexpr float roofHeight=2.406f;
 void floorPiece(float y,float left,float right,float a,float b,bool lower){
  float w=right-left,z=.5f*(a+b);
  // A continuous steel pan below individual boards keeps the reveals
  // dark and closes the ceiling seen from the lower deck.
  box(.5f*(left+right),y-.107f,z,w,.179f,b-a,lower?iron:pearl);
  if(!nearby)return;
  m.rect({.5f*(left+right),y-.012f,z},X*w,Z*(b-a),rubber);
  int n=full?int(ceil(w/(star?.162f:.209f))):1;
  for(int j=0;j<n;j++){
   float dx=w/n,x=left+(j+.5f)*dx;
   vec3 tint=rgb(star?(lower?0x816353:0x9a5634):hkk?0x9b866e:0xb19575);
   float t=(hash32(153u+unsigned(j))&255)*.00069f;
   // Longitudinal planks stop at the coaming. Break the ends in
   // staggered courses instead of drawing a repeating square grid.
   float start=a;
   for(int k=0;start<b;k++){
    float end=full?min(b,start+(k?4.13f:1.55f+t*14.f)):b;
    if(end-start<.012f)break;
    float variation=((hash32(unsigned(j+283*k))>>8)&255)*.0004f;
    m.rect({x,y,(start+end)*.5f},X*(dx-.005f),Z*(end-start-.006f),
           {tint*(.873f+t+variation),timber,.046f},
           {x-dx*.5f+6.f*t,start},{x+dx*.5f+6.f*t,end});
    start=end;
   }
  }
 }
 void platform(bool upper){
  float y=upper?top:deckY,a=deck::start(v,upper),b=deck::end(v,upper);
  float w=deck::sideWall(v,upper)+.078f;
  if(!upper||!nearby)floorPiece(y,-w,w,a,b,!upper);
  else{
   using namespace deck;
   floorPiece(y,-w,-stairHalf,a,b,false);
   floorPiece(y,stairHalf,w,a,b,false);
   floorPiece(y,-stairHalf,stairHalf,a,stairFoot,false);
   floorPiece(y,-stairHalf,stairHalf,stairHead,b,false);
  }
  if(!upper||star||!lod)return;
  // The main saloon extends beyond the narrower upper passenger area.
  // Close the soffits, including above the forward boarding vestibule.
  float edge=half-.024f,start=deck::start(v,false),end=deck::end(v,false);
  for(float s:sides)
   box(s*(edge+w)*.5f,y-.107f,.5f*(a+b),edge-w,.179f,b-a,pearl);
  box(0,y-.107f,.5f*(start+a),2*edge,.179f,a-start,pearl);
  box(0,y-.107f,.5f*(end+b),2*edge,.179f,end-b,pearl);
  // Upper catamaran ends in a sheltered aft observation deck, open
  // under the sky behind the saloon. No decorative slab across its door.
  float rear=deck::afterCabin(v);
  for(float s:sides){
   rail({s*(w-.094f),top,a},{s*(w-.094f),top,rear},pearl);
   if(nearby)ring({s*(w-.029f),top+.564f,a+1.663f},.307f);
  }
  rail({-w+.094f,top,a},{w-.094f,top,a},pearl);
  if(nearby){
   float d=rear-a;
   m.rect({0,top+.018f,.5f*(a+rear)},X*(2*w-.141f),Z*(d-.025f),{0x69787b,plate,.088f},{0,0},{w*2,d});
   for(float s:sides)
    m.rect({s*(w-.33f),top+.031f,.5f*(a+rear)},X*.046f,Z*(d-.317f),{0xf6d580,PLAIN,.25f});
  }
 }
 void windowRun(float s,float a,float b,bool upper){
  if(b-a<.08f)return;
  float floor=upper?top:deckY,x=s*deck::sideWall(v,upper);
  float cap=upper?top+roofHeight:top-.194f;
  float sill=floor+(star?.84f:.736f),head=cap-(star?.19f:.271f);
  float size=b-a,mid=(a+b)*.5f;
  // Twin rails and white turned stanchions leave the galleries open to
  // the harbour. The island boats use dark continuous ribbons of glazing.
  Paint skirt=star&&!upper?pine:pearl;
  box(x,(floor+sill)*.5f,mid,.135f,sill-floor,size,skirt);
  box(x,(cap+head)*.5f,mid,.156f,cap-head,size,pearl);
  if(!nearby){
   Paint cabin(star?0xac9877:0x356073,PLAIN,star?.193f:.104f);
   m.rect({x,(sill+head)*.5f,mid},Z*size,Y*(head-sill),cabin);
   if(!lod)return;
  }
  int bays=max(1,int(round(size/(star?1.918f:1.697f))));
  for(int j=0;j<=bays;j++){
   float z=a+size*j/bays;
   box(x,(sill+head)*.5f,z,.141f,head-sill,star?.116f:.087f,star?pearl:charcoal);
   if(j==bays)break;
   float dz=size/bays,centre=z+.5f*dz;
   if(nearby){
    if(!star||(upper&&abs(centre)<6.65f))
     m.pane({x,(sill+head)*.5f,centre},-s*Z*(dz-.089f),Y*(head-sill),window,{dz,head-sill});
    if(star){
     float d=.29f;
     for(float t:sides){
      auto p=vec3(x,head-.301f,z+(.5f+t*.5f)*dz);
      m.bar(p,p+Y*.321f-Z*(d*t),.091f,.074f,pearl);
     }
    }
    if(full){
     box(x-s*.092f,sill-.344f,centre,.042f,.047f,dz-.137f,star?pearl:steel);
     box(x-s*.083f,floor+.109f,centre,.066f,.138f,dz-.035f,star?mahogany:charcoal);
     if(!star)box(x-s*.101f,head-.036f,centre,.052f,.076f,dz-.034f,steel);
    }
   }
   if(star||j%2==0)
    box(x+s*.092f,head+.046f,centre,.046f,.054f,dz*.82f,{star?0xffdc9au:0xe9f9ffu,PLAIN,.816f});
  }
  box(x,sill,mid,.211f,.104f,size,star?mahogany:charcoal);
  if(nearby){
   box(x,head,mid,.203f,.072f,size,star?pearl:charcoal);
   if(star)beam({x-s*.119f,sill+.317f,a},{x-s*.119f,sill+.317f,b},.045f,steel);
   if(!star)box(x+s*.082f,floor+.115f,mid,.059f,.173f,size,hull);
  }
 }
 void ends(bool upper,float a,float b){
  float w=deck::sideWall(v,upper);
  float floor=upper?top:deckY,cap=upper?top+roofHeight:top-.189f;
  for(float s:sides){
   float z=s>0?b:a;
   if(star){
    rail({-w,floor,z},{w,floor,z},pearl);
    if(!lod)continue;
    box(0,cap-.089f,z,w*2,.178f,.154f,pearl);
    for(float t:sides)box(t*2.761f,(floor+cap)*.5f,z,.151f,cap-floor,.17f,pearl);
    continue;
   }
   if(upper&&s<0){
    // Full-width, unobstructed transition onto the terrace. The exterior
    // opening has a luminous lintel to read clearly from the stair.
    box(0,cap-.134f,z,2*w,.268f,.156f,pearl);
    if(lod)box(0,cap-.237f,z+.113f,2.38f,.072f,.083f,cool);
    continue;
   }
   float sill=floor+.903f,head=cap-.255f;
   box(0,(floor+sill)*.5f,z,w*2,sill-floor,.199f,pearl);
   box(0,(cap+head)*.5f,z,w*2,cap-head,.176f,pearl);
   if(nearby){
    for(int j=-3;j<=3;j++)box(w*j/3.f,(sill+head)*.5f,z,.113f,head-sill,.166f,charcoal);
    m.pane({0,(head+sill)*.5f,z},s*X*(w*2),Y*(head-sill),window,{w*2,head-sill});
   }else m.rect({0,(head+sill)*.5f,z},X*(w*2),Y*(head-sill),smoke);
  }
 }
 void walls(bool upper){
  float a=upper?deck::afterCabin(v):deck::start(v,false),b=deck::end(v,upper);
  if(star)a=deck::start(v,upper);
  float y=upper?top:deckY;
  for(float s:sides){
   float x=s*deck::sideWall(v,upper);
   if(upper||!nearby)windowRun(s,a,b,upper);
   else{
    float l=v.access-deck::gateHalf,h=v.access+deck::gateHalf;
    windowRun(s,a,l,false);windowRun(s,h,b,false);
    for(float z:{l,h}){
     box(x,.5f*(deckY+top)-.101f,z,.187f,top-deckY-.202f,.139f,pearl);
     box(x-s*.094f,deckY+1.31f,z,.057f,.396f,.087f,trim);
    }
    box(x,top-.33f,v.access,.199f,.288f,deck::gateHalf*2.f,pearl);
    box(x-s*.093f,top-.311f,v.access,.065f,.204f,1.187f,safe);
    m.text({x-s*.139f,top-.304f,v.access},-s*Z,Y,.153f,"出口  EXIT",{0xfafdf4,LABEL,1.01f},1.031f);
    box(x+s*.089f,top-.35f,v.access,.081f,.077f,1.641f,lamp);
    box(x-s*.109f,y+.014f,v.access,.248f,.026f,2*deck::gateHalf,{0xe9c456,PLAIN,.211f});
    if(full)for(int j=0;j<20;j++)
     m.rect({x-s*.146f,y+.029f,l+(j+.5f)*2*deck::gateHalf/20},X*.124f,Z*.047f,rubber);
   }
   if(!lod)continue;
   if(upper&&star){
    box(x+s*.083f,y+.373f,0,.094f,.656f,6.42f,pine);
    if(nearby)m.text({x+s*.149f,y+.386f,0},s*Z,Y,.446f,"天星小輪   STAR FERRY",{0xf8f8ed,LABEL,.414f},6.12f);
   }
   if(!upper&&!star){
    // Lime chevron on the hybrid and the narrow blue boot stripe of
    // the fast cat run beneath the forward windows, clear of the gate.
    float end=v.access-deck::gateHalf-.074f;
    box(x+s*.086f,y+.412f,(a+end)*.5f,.046f,hkk?.211f:.092f,end-a,trim);
    if(nearby){
     float z=-11.54f;
     box(x+s*.113f,y+.405f,z,.036f,.457f,4.201f,pearl);
     m.text({x+s*.143f,y+.418f,z},s*Z,Y,.334f,hkk?"港九小輪    HKKF":"新渡輪   SUN FERRY",
            {0x143457,LABEL,.232f},3.988f);
    }
   }
   if(nearby&&star)for(float z:{-7.936f,7.936f})ring({x+s*.174f,y+.403f,z},.289f);
  }
  ends(upper,a,b);
 }
 void stair(){
  using namespace deck;
  float t=stairHalf,low=stairFoot,high=stairHead;
  float mid=.5f*(low+high),height=top-deckY;
  // Closed spandrels keep the lower saloon from seeing through the
  // risers. The opening above spans the full flight and both handrails.
  for(float s:sides){
   float x=s*t;
   m.tri({x,deckY,low},{x,top,high},{x,deckY,high},star?pine:pearl);
   auto a=vec3(x,deckY,low),b=vec3(x,top,high);
   m.bar(a,b,.113f,.154f,star?mahogany:iron);
   beam(a+Y*1.061f,b+Y*1.061f,.063f,star?mahogany:steel);
   beam(a+Y*.564f,b+Y*.564f,.038f,steel);
   for(int j=0;j<=4;j++){
    auto p=mix(a,b,j*.25f);
    beam(p,p+Y*1.057f,.054f,steel);
   }
   rail({x,top,low},{x,top,high});
   if(full)guardLine(x+s*.043f,top-.124f,low,high,.104f,mahogany);
  }
  rail({-t,top,low},{t,top,low});
  box(0,deckY+height*.5f,high-.041f,t*2,height,.082f,star?pine:pearl);
  box(0,deckY+1.626f,high+.011f,1.328f,.414f,.033f,star?pine:navy);
  m.text({0,deckY+1.631f,high+.039f},-X,Y,.139f,"上層  UPPER DECK",{0xfbfcf4,LABEL,.652f},1.184f);
  for(int i=1;i<=rises;i++){
   float y=rise(v,i),z=low+(i-.5f)*going;
   box(0,y-.089f,z,t*2,.18f,going+.001f,star?mahogany:charcoal);
   box(0,y+.004f,z-going*.5f+.026f,t*2,.016f,.051f,{0xe2be63,PLAIN,.245f});
   if(full)for(int j=0;j<3;j++)
    m.rect({0,y+.006f,z-.043f+j*.059f},X*(t*2-.092f),Z*.023f,rubber);
  }
  if(full){
   box(0,top-.298f,low,t*2,.206f,.088f,charcoal);
   m.text({0,top-.298f,low-.056f},X,Y,.149f,"上層  UPPER DECK",{0xfff9ec,LABEL,.861f},1.387f);
   for(float s:sides)box(s*(t+.042f),top-.113f,mid,.076f,.045f,high-low,lamp);
  }
 }
 void bench(vec3 p,int facing,float width){
  auto f=Z*float(facing);
  m.block(p+Y*.446f,width,.071f,.461f,mahogany);
  m.block(p+Y*.856f-f*.215f,width,.174f,.066f,{0x913f1e,timber,.122f});
  if(!full)return;
  m.block(p+Y*.949f-f*.213f,width+.018f,.034f,.09f,{0xc37a47,PLAIN,.143f});
  m.block(p+Y*.761f-f*.211f,width,.037f,.062f,mahogany);
  for(int i=-1;i<=1;i++)m.block(p+Y*.492f+X*(deck::seatPitch(v)*i),.447f,.038f,.406f,{0xdccbaa,PLAIN,.087f});
  for(float s:sides){
   auto base=p+X*(s*(width*.5f-.105f));
   m.block(base+Y*.061f,.064f,.059f,.496f,iron);
   m.bar(base+f*.174f,base+f*.144f+Y*.449f,.04f,.042f,pearl);
   m.bar(base-f*.152f,base-f*.249f+Y*.896f,.044f,.041f,pearl);
   auto pivot=base+Y*.643f-f*.209f;
   m.bar(base+Y*.403f+f*.038f,pivot,.032f,.037f,pearl);
   m.block(pivot,.066f,.083f,.073f,steel);
  }
 }
 // A small loft with shared normals rounds each upholstered shoulder and
 // cushion lip. All rows reuse this topology and stay in the ship cache.
 struct Section {float y,z,width,depth,tilt;};
 void padding(vec3 p,std::initializer_list<Section> sections,Paint cloth){
  constexpr vec2 ring[]={{-.807f,1},{.807f,1},{1,.595f},{1,-.595f},
                         {.807f,-1},{-.807f,-1},{-1,-.595f},{-1,.595f}};
  constexpr vec2 normal[]={{-.188f,.98f},{.188f,.98f},{.973f,.236f},{.973f,-.236f},
                           {.188f,-.98f},{-.188f,-.98f},{-.973f,-.236f},{-.973f,.236f}};
  constexpr u32 n=std::size(ring);
  u32 start=m.v.size();
  for(auto q:sections){
   u32 at=m.v.size();
   for(u32 j=0;j<n;j++){
    float u=ring[j].x*q.width,z=ring[j].y*q.depth;
    vec3 surface=unit({normal[j].x,q.tilt,normal[j].y});
    m.vertex(p+vec3(u,q.y,q.z+z),surface,{u+z*.2f,q.y},cloth);
    if(at!=start){
     u32 a=at+j,b=at+(j+1)%n;
     m.idx.insert(m.idx.end(),{a-n,b-n,b,a-n,b,a});
    }
   }
  }
  u32 finish=u32(m.v.size())-n;
  for(u32 j=1;j+1<n;j++)
   m.idx.insert(m.idx.end(),{start,start+j+1,start+j,finish,finish+j,finish+j+1});
 }
 void cushion(vec3 q,float pitch,Paint fabric){
  padding(q,{{.356f,.011f,.207f,.201f,-.78f},{.429f,.019f,.237f,.237f,.078f},
             {.501f,.008f,.213f,.209f,2.38f}},fabric);
  padding(q,{{.467f,-.118f,.196f,.064f,-.44f},{.717f,-.149f,.228f,.079f,-.026f},
             {1.118f,-.214f,.226f,.083f,.137f},{1.19f,-.22f,.204f,.071f,.678f},
             {1.238f,-.216f,.141f,.049f,2.08f}},fabric);
  // A gusseted document pocket and stainless top piping sit on the back.
  auto a=q+Y*.552f-Z*.219f,b=q+Y*.759f-Z*.261f;
  auto w=X*(pitch*.32f);
  m.quad(a-w,a+w,b+w,b-w,{fabric.c*.53f,upholstery,.064f},{0,0},{pitch,.205f});
  m.rect(b-Y*.006f-Z*.005f,2.f*w,Y*.018f,steel);
 }
 void buckets(vec3 p,int row,float width){
  float pitch=deck::seatPitch(v);
  vec3 colour=rgb(hkk?(row%5==1?0x733249:0x254d86):(row%4?0x225676:0x2d4566));
  Paint cloth(colour,upholstery,.085f);
  if(!full){
   m.block(p+Y*.436f,width,.151f,.448f,cloth);
   m.block(p+Y*.807f-Z*.199f,width,.724f,.156f,cloth);
   m.block(p+Y*.196f,width-.431f,.377f,.112f,iron);
   return;
  }
  m.block(p+Y*.327f,width-.124f,.09f,.179f,iron);
  for(float s:sides){
   m.block(p+X*(width*s*.31f)+Y*.168f,.102f,.333f,.131f,steel);
   m.block(p+X*(width*s*.31f)+Y*.039f,.16f,.072f,.456f,iron);
  }
  for(int i=0;i<deck::count(v);i++){
   auto q=p+X*((i+.5f)*pitch-width*.5f);
   // Reclined back, separate padded head roll and a narrow contrast
   // welt along each arm. Vary upholstery at the bank and seat scale.
   cushion(q,pitch,{colour*(.95f+i*.023f),upholstery,.088f});
  }
  for(int j=0;j<=deck::count(v);j++){
   auto a=p+X*(j*pitch-width*.5f);
   m.block(a+Y*.522f-Z*.073f,.041f,.249f,.076f,iron);
   m.block(a+Y*.647f+Z*.033f,.052f,.062f,.407f,charcoal);
  }
 }
 void seating(int bank=-1){
  float a=deck::inboard(v),b=deck::outboard(v);
  int index=0;
  for(auto row:deck::rows(v)){
   for(float s:sides){
    if(bank>=0&&bank!=((row.upper?2:0)+(s>0?1:0)))continue;
    auto p=vec3(s*(a+b)*.5f,row.upper?top:deckY,row.z);
    if(star)bench(p,row.facing,b-a-.021f);
    else buckets(p,index,b-a-.013f);
    if(full){
     // Contact penumbra under the feet and the dark centre of each row.
     m.pane(p+Y*.017f,X*(b-a+.416f),Z*.966f,{0x241d1c,SHADOW,2});
    }
   }
   index++;
  }
 }
 void overhead(bool upper){
  float ceiling=upper?top+roofHeight-.126f:top-.201f;
  float a=upper?deck::afterCabin(v):deck::start(v,false),b=deck::end(v,upper);
  float w=deck::sideWall(v,upper);
  int n= int(round((b-a)/3.03f));
  for(float s:sides){
   float x=s*(star?1.813f:2.33f);
   if(full)guardLine(x,ceiling-.032f,a,b,.059f,iron);
   for(int j=0;j<n;j++){
    float z=mix(a,b,(j+.5f)/n);
    box(x,ceiling-.063f,z,.232f,.113f,1.777f,star?iron:pearl);
    box(x,ceiling-.118f,z,.163f,.048f,1.623f,lamp);
    if(full&&star)
     box(x,ceiling-.148f,z,.029f,.017f,1.659f,iron);
    m.light({x,ceiling-.206f,z},(star?vec3(1,.802f,.563f):vec3(.817f,.929f,1.f))*1.467f,4.518f);
    if(!full)continue;
    auto q=vec3(s*(w-.811f),ceiling-.056f,z);
    if(star){
     m.block(q,.747f,.104f,1.316f,pearl);
     for(float d:sides)m.block(q+Z*(.479f*d)-Y*.051f,.777f,.029f,.054f,iron);
    }else{
     m.block(q,.446f,.053f,1.312f,charcoal);
     for(int k=-3;k<=3;k++)m.block(q+X*(.06f*k)-Y*.031f,.031f,.019f,1.312f,steel);
    }
   }
  }
  if(!full)return;
  for(int j=1;j<n;j++){
   float z=mix(a,b,float(j)/n);
   for(float s:sides){
    float clear=!upper&&z>=deck::stairFoot&&z<=deck::stairHead?deck::stairHalf:0;
    box(s*(w+clear)*.5f,ceiling-.022f,z,w-clear,.082f,.094f,star?mahogany:steel);
   }
  }
  // Passenger information screens face the main aisle. Let the outdoor
  // views remain uninterrupted from a seated position at the windows.
  for(float d:sides){
   float z=d>0?a+.125f:b-.13f;
   if(upper&&!star&&d>0)continue;
   paintSign({0,ceiling-.254f,z},d);
  }
 }
 void paintSign(vec3 p,float d){
  m.block(p,2.003f,.442f,.106f,star?pine:charcoal);
  m.text(p+Z*(d*.061f)+Y*.067f,-X*d,Y,.155f,star?"CENTRAL   /   TST":hkk?"CENTRAL   /   PENG CHAU":"CENTRAL   /   CHEUNG CHAU",
         {0xfff8dc,LABEL,.88f},1.811f);
  m.text(p+Z*(d*.061f)-Y*.089f,-X*d,Y,.093f,star?"中環     尖沙咀":hkk?"中環     坪洲":"中環     長洲",
         {0xc8eeee,LABEL,.63f},1.691f);
 }
 void gateLeaf(){
  float w=deck::gateHalf-.016f,h=star?1.066f:top-deckY-.478f;
  for(float t:sides)box(0,h*.5f,t*(w*.5f-.036f),.055f,h,.072f,pearl);
  box(0,h-.045f,0,.089f,.09f,w,star?mahogany:pearl);
  box(0,.229f,0,.063f,.448f,w,star?pine:pearl);
  if(star)box(0,.683f,0,.042f,.054f,w,steel);
  else{
   m.pane({0,h*.5f+.179f,0},Z*(w-.131f),Y*(h-.531f),window);
   box(0,1.267f,0,.059f,.102f,w,trim);
  }
  box(0,.125f,0,.078f,.061f,w,rubber);
 }
 void build(bool includeSeats=true){
  if(star){starHull();starRoof();}
  else{catHull();catRoof();}
  for(bool upper:{false,true}){
   platform(upper);
   walls(upper);
   if(nearby)overhead(upper);
  }
  if(nearby){stair();if(includeSeats)seating();}
 }
};
} // ferry::vessel
