#pragma once
#include "ferry_star.hpp"
#include "ferry_catamaran.hpp"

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
  if(star){StarFittings(*this).floor(y,left,right,a,b,lower);return;}
  IslandSaloon(*this).floor(y,left,right,a,b,lower);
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
  if(star&&nearby){StarFittings(*this).gallery(s,a,b,upper);return;}
  if(nearby)IslandSaloon(*this).side(s,a,b,upper);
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
    m.pane({x,(sill+head)*.5f,centre},-s*Z*(dz-.089f),Y*(head-sill),window,{dz,head-sill});
    if(full){
     box(x-s*.092f,sill-.344f,centre,.042f,.047f,dz-.137f,steel);
     box(x-s*.083f,floor+.109f,centre,.066f,.138f,dz-.035f,charcoal);
     box(x-s*.101f,head-.036f,centre,.052f,.076f,dz-.034f,steel);
    }
   }
   if(star||j%2==0)
    box(x+s*.092f,head+.046f,centre,.046f,.054f,dz*.82f,{star?0xffdc9au:0xe9f9ffu,PLAIN,.816f});
  }
  box(x,sill,mid,.211f,.104f,size,star?mahogany:charcoal);
  if(nearby){
   box(x,head,mid,.203f,.072f,size,charcoal);
   box(x+s*.082f,floor+.115f,mid,.059f,.173f,size,hull);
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
    IslandSaloon(*this).endWall(s,w,floor,z);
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
    if(!star)IslandSaloon(*this).entrance(s);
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
   if(nearby&&star){
    if(upper){
     // Continue the dark green rubbing band under both wheelhouses.
     m.rect({x+s*.093f,y-.079f,0},Z*22.622f,Y*.236f,pine);
     Topside gear{m,v,lod};
     for(float d:sides)for(int j=0;j<6;j++){
      float z=d*(4.011f+1.268f*j);
      m.rect({x+s*.073f,y+.41f,z},Z*1.268f,Y*.742f,{cream.c,housePaint,cream.e},
             {-.634f,.781f-Topside::ringY},{.634f,.039f-Topside::ringY});
      gear.buoy({x+s*.088f,y+Topside::ringY,z},Z*s,X*s);
     }
    }else for(float z:{-7.936f,7.936f})ring({x+s*.174f,y+.403f,z},.289f);
   }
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
   m.bar(a,b,.113f,.154f,star?lacquer:iron);
   beam(a+Y*1.061f,b+Y*1.061f,.063f,star?lacquer:steel);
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
  if(star&&full)StarFittings(*this).companionway();
  if(!star)IslandSaloon(*this).stairFace();
  for(int i=1;i<=rises;i++){
   float y=rise(v,i),z=low+(i-.5f)*going;
   box(0,y-.089f,z,t*2,.18f,going+.001f,star?lacquer:charcoal);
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
 // A small loft with shared normals rounds each upholstered shoulder and
 // cushion lip. All rows reuse this topology and stay in the ship cache.
 struct Section {float y,z,width,depth,tilt;};
 void padding(vec3 p,std::initializer_list<Section> sections,Paint cloth,bool closeBase=true){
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
  for(u32 j=1;j+1<n;j++){
   if(closeBase)m.idx.insert(m.idx.end(),{start,start+j+1,start+j});
   m.idx.insert(m.idx.end(),{finish,finish+j,finish+j+1});
  }
 }
 void seating(int bank=-1){
  float a=deck::inboard(v),b=deck::outboard(v);
  int index=0;
  for(auto row:deck::rows(v)){
   for(float s:sides){
    if(bank>=0&&bank!=((row.upper?2:0)+(s>0?1:0)))continue;
    auto p=vec3(s*(a+b)*.5f,row.upper?top:deckY,row.z);
    if(star)StarFittings(*this).bench(p,row.facing,b-a-.021f,index,row.upper);
    else IslandSaloon(*this).seats(*this,p,index,b-a-.013f);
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
  if(star){StarFittings(*this).lights(upper);if(!full)return;}
  else{
   IslandSaloon(*this).soffit(ceiling,a,b,upper);
   if(!full)return;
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
  else IslandSaloon(*this).door(w,h);
  box(0,.125f,0,.078f,.061f,w,rubber);
 }
 void build(bool includeSeats=true){
  if(star){starHull();starRoof();if(full)StarFittings(*this).exterior();}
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
