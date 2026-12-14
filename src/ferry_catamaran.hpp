#pragma once
#include "ferry_shell.hpp"

namespace ferry::vessel {
// Finishes for the two island services. All dimensions below are in the
// local deck frame. Neither the stair well nor the four seat banks move.
struct IslandSaloon:Model {
 explicit IslandSaloon(const Model&model):Model(model){}
 static constexpr u32 teal=0x187d7c,slate=0x293d53,wine=0x7d2731,cobalt=0x224b85;
 static constexpr u32 headCover=0xba2831;
 static constexpr u32 warmStrip=0xffd489,squareLens=0xfafff7;
 Paint facing()const{return {hkk?0x177073u:0x233d61u,PLAIN,.091f};}
 Paint pale()const{return {hkk?0xd4dedcu:0xe4c99du,PLAIN,.057f};}
 Paint bright()const{return {hkk?0x7eb8b6u:0xd9b17au,METAL,.083f};}
 Paint seatFabric(bool outer)const{
  return {hkk?(outer?teal:slate):(outer?cobalt:wine),upholstery,.064f};
 }
 // Clip every finish to its deck piece. This preserves the open
 // stairwell and leaves the uncovered observation terrace in treadplate.
 void floor(float y,float left,float right,float a,float b,bool lower){
  auto tile=[&](float x,float u,float z,float w,Paint c,float lift=0.f){
   x=max(x,left);u=min(u,right);z=max(z,a);w=min(w,b);
   if(u-x<.003f||w-z<.003f)return;
   m.rect({.5f*(x+u),y-.012f+lift,.5f*(z+w)},X*(u-x),Z*(w-z),c,{x,w},{u,z});
  };
  auto lino=Paint(hkk?0xa9adaau:0x907860u,upholstery,.063f);
  float limit=lower?a:deck::afterCabin(v);
  if(!lower)tile(left,right,a,limit,{0x6a7981,plate,.051f});
  float end=lower?9.624f:b;
  if(hkk){
   // Continuous pale vinyl, welded at the flush seat-track profiles.
   tile(left,right,limit,b,lino);
   for(float s:sides){
    float x=1.735f*s;
    tile(x-.028f,x+.028f,limit,end,steel,.003f);
    if(full)for(float k:{-1.f,1.f}){
     float q=k*.037f+x;
     tile(q-.005f,q+.005f,limit,end,iron,.003f);
    }
   }
  }else{
   // Stagger the short lengths of walnut without stretching the grain
   // over the cut-out beside the stair. Fast uses a continuous strip.
   float pitch=full?.16f:1.6f;
   for(int j=full?-10:-1;j<(full?10:1);j++){
    float x=pitch*j;
    if(x>=right||x+pitch<=left)continue;
    int k=0;
    for(float z=limit;z<end;){
     u32 code=hash32(3031u+(j+31)*739u+k*17173u);
     float next=full?z+(k?2.54f:.81f)+float(code&255)*.0043f:end;
     float shade=.86f+float((code>>8)&255)*.00083f;
     tile(x+.0013f,x+pitch-.0013f,z+.002f,min(end,next)-.002f,
          {rgb(0x935e3b)*shade,timber,.054f});
     z=next;++k;
    }
   }
   for(float s:sides){
    auto runner=[&](float x,float u,Paint c){tile(s<0?-u:x,s<0?-x:u,limit,end,c);};
    runner(1.6f,1.67f,steel);runner(1.67f,6.f,{0x43484b,upholstery,.043f});
   }
   if(lower)tile(left,right,end,b,lino);
  }
  if(!lower)return;
  // A low pile landing mat continues between the two sliding gates.
  // Its edge is inset below the steel threshold and the existing step.
  float z=v.access,w=deck::sideWall(v,false)-.163f;
  tile(-w,w,z-.891f,z+.891f,{hkk?0x607672u:0x494848u,upholstery,.043f},.004f);
  for(float s:sides){
   float edge=z+s*.884f;
   tile(-w,w,edge-.029f,edge+.029f,steel,.007f);
   if(full)for(int j=0;j<7;j++){
    float x=s*(w-.036f-j*.118f);
    tile(x-.018f,x+.018f,z-.847f,z+.847f,{0x303636,upholstery,.037f},.008f);
   }
  }
 }
 // The wall skins remain behind the sill and flush with the original
 // inside rail. Fixed wayfinding never rides on the sliding glass.
 void side(float s,float a,float b,bool upper){
  if(!full)return;
  float w=deck::sideWall(v,upper),x=s*(w-.071f);
  float y=upper?top:deckY,head=(upper?top+2.406f:top-.194f)-.271f;
  float mid=.5f*(a+b),span=b-a;
  m.rect({x,y+.373f,mid},Z*span,Y*.709f,pale());
  m.rect({x-s*.004f,y+.088f,mid},Z*span,Y*.143f,{0x435059,METAL,.051f});
  m.rect({x-s*.005f,y+.614f,mid},Z*span,Y*.056f,facing());
  // Keep the louvres broad enough to read across a ten-metre cabin.
  float p=s*(w-.089f);
  Paint housing(hkk?0xd4dedb:0x4d4640,PLAIN,.076f);
  Paint slot(hkk?0x929d9e:0x97805f,PLAIN,.063f);
  m.rect({p,head+.139f,mid},Z*span,Y*.176f,housing);
  for(float t:{.101f,.169f})
   m.rect({p-s*.006f,head+t,mid},Z*span,Y*.024f,slot);
  int bays=int(span/1.716f)+1;
  for(int j=1;j<bays;j++){
   float z=mix(a,b,float(j)/bays);
   m.rect({x-s*.003f,y+.391f,z},Z*.011f,Y*.424f,iron);
   m.rect({p-s*.013f,head+.143f,z},Z*.039f,Y*.183f,steel);
  }
 }
 void endWall(float d,float w,float y,float z){
  if(!full)return;
  z-=d*.104f;
  m.rect({0,y+.397f,z},X*(w*2),Y*.792f,pale());
  m.rect({0,y+.081f,z-d*.004f},X*(w*2),Y*.151f,iron);
  m.rect({0,y+.779f,z-d*.006f},X*(w*2),Y*.117f,facing());
  m.rect({0,y+.863f,z-d*.009f},X*(w*2),Y*.045f,bright());
  for(int j=-3;j<=3;j++){
   float x=w*j/3.f;
   m.rect({x,y+.443f,z-d*.007f},X*.014f,Y*.55f,steel);
   if(abs(j)==3)continue;
   for(float s:sides){
    auto p=vec3(x+s*.246f,y+.575f,z-d*.012f);
    m.rect(p,X*.134f,Y*.075f,iron);
    m.rect(p-Z*(d*.003f),X*.057f,Y*.024f,steel);
   }
  }
 }
 void entrance(float s){
  float x=s*(deck::sideWall(v,false)-.124f),y=deckY,mid=v.access;
  for(float d:sides){
   float z=mid+d*(deck::gateHalf+.16f);
   vec3 p={x,y+1.168f,z};
   m.rect(p,Z*.294f,Y*2.293f,pale());
   if(!full)continue;
   m.rect(p-X*(s*.008f)-Z*(d*.119f),Z*.04f,Y*2.275f,iron);
   m.rect(p-X*(s*.011f)+Y*.233f,Z*.166f,Y*.347f,facing());
   m.rect(p-X*(s*.018f)+Y*.216f,Z*.078f,Y*.088f,safe);
   m.bar(p+Y*.001f-X*(s*.031f),p-Y*.466f-X*(s*.031f),.036f,.04f,steel);
   for(float h:{-.465f,0.f})m.block(p+Y*h-X*(s*.019f),.053f,.047f,.092f,iron);
   m.rect(p+Y*.715f-X*(s*.011f),Z*.172f,Y*.147f,facing());
   m.text(p+Y*.717f-X*(s*.017f),-s*Z,Y,.106f,hkk?"6":"5",{0xfffbe4,LABEL,.331f},.157f);
  }
  m.rect({x,top-.458f,mid},Z*2.035f,Y*.034f,iron);
  if(full)m.rect({x,top-.257f,mid},Z*2.23f,Y*.184f,facing());
 }
 void stairFace(){
  float y=deckY;
  if(!full)return;
  for(float s:sides){
   m.rect({s*.696f,y+1.276f,.006f},X*.113f,Y*2.551f,facing());
   m.rect({s*.624f,y+1.276f,.007f},X*.019f,Y*2.551f,steel);
  }
  m.rect({0,y+.733f,.007f},X*1.194f,Y*.923f,pale());
  m.rect({0,y+.081f,.01f},X*1.49f,Y*.158f,iron);
  m.rect({0,y+1.921f,.005f},X*1.3f,Y*.056f,bright());
  m.rect({0,y+.741f,.013f},X*.896f,Y*.553f,facing());
  m.rect({0,y+.74f,.015f},X*.847f,Y*.504f,{0xe2e4d7,PLAIN,.138f});
  m.rect({0,y+.706f,.018f},X*.702f,Y*.022f,facing());
  for(float s:sides){
   m.circle({s*.347f,y+.706f,.021f},X*.045f,Y*.045f,facing(),8);
   m.text({s*.214f,y+.587f,.021f},-X,Y,.108f,s<0?(hkk?"坪洲":"長洲"):"中環",
          {0x274255,LABEL,.103f},.316f);
  }
  m.text({0,y+.862f,.02f},-X,Y,.113f,hkk?"HKKF":"SUN FERRY",{0x203949,LABEL,.112f},.67f);
 }
 // The original light positions are preserved. The hybrid has square
 // downlights, while the express has continuous champagne-coloured coves
 // and small recessed lenses in its metal ceiling.
 void soffit(float ceiling,float a,float b,bool upper){
  int count=int(round((b-a)/3.03f));
  float w=deck::sideWall(v,upper),mid=(a+b)*.5f,length=b-a;
  auto skin=[&](float left,float right,float z0,float z1,float drop,Paint coat){
   m.rect({(left+right)*.5f,ceiling-drop,(z0+z1)*.5f},X*(right-left),Z*(z1-z0),coat);
  };
  auto spine=[&](float z,float end){
   skin(-1.183f,1.183f,z,end,.014f,{hkk?0x999e9fu:0x988976u,PLAIN,.053f});
   if(full)for(float s:sides)skin(1.15f*s-.014f,1.15f*s+.014f,z,end,.019f,iron);
  };
  if(upper)spine(a,b);
  else{spine(a,deck::stairFoot);spine(deck::stairHead,b);}
  for(float s:sides){
   float x=s*2.33f;
   auto liner=[&](float x,float width,float depth,Paint c){
    skin(x-width*.5f,x+width*.5f,a,b,depth,c);
   };
   if(hkk&&full){
    liner(x,.922f,.021f,{0xd9dad5,PLAIN,.063f});
    liner(x-s*.459f,.012f,.026f,steel);
   }else if(!hkk){
    liner(x,.389f,.046f,{0xbda270,METAL,.182f});
    liner(x,.158f,.055f,{warmStrip,PLAIN,1.163f});
    liner(s*(w-.316f),.119f,.059f,{warmStrip,PLAIN,1.055f});
    liner(s*(w-.316f),.212f,.051f,bright());
   }
   for(int j=0;j<count;j++){
    float z=mix(a,b,(j+.5f)/count);
    m.light({x,ceiling-.206f,z},hkk?vec3(.86f,.946f,1.f)*1.391f:
                                  vec3(1.f,.808f,.62f)*1.516f,4.518f);
    if(hkk){
     Paint lens(squareLens,PLAIN,1.411f);
     if(full){
      skin(x-.27f,x+.27f,z-.27f,z+.27f,.034f,steel);
      skin(x-.213f,x+.213f,z-.213f,z+.213f,.041f,lens);
     }else box(x,ceiling-.022f,z,.426f,.038f,.426f,lens);
    }else if(full){
     float axis=s*1.523f;
     auto p=vec3(axis,ceiling-.034f,z);
     auto lens=[&](vec3 centre,float radius,Paint c){
      u32 start=m.v.size();
      m.vertex(centre,-Y,{},c);
      for(int i=0;i<10;i++){
       vec3 q=centre+radius*(X*cos(PI*.2f*i)+Z*sin(PI*.2f*i));
       m.vertex(q,-Y,{},c);
       m.idx.insert(m.idx.end(),{start,start+1+i,start+1+(i+1)%10});
      }
     };
     lens(p+Y*.009f,.123f,iron);
     lens(p,.089f,{0xfff8ea,PLAIN,1.147f});
    }
    if(!full)continue;
    auto q=vec3(s*(w-.811f),ceiling-.029f,z);
    m.rect(q,X*.41f,Z*1.317f,iron);
    for(int k=-3;k<=3;k++)
     m.rect(q+X*(.055f*k)-Y*.007f,X*.028f,Z*1.273f,steel);
    if(!j)continue;
    float seam=mix(a,b,float(j)/count);
    float clear=!upper&&seam>=deck::stairFoot&&seam<=deck::stairHead?deck::stairHalf:0;
    float span=w-clear;
    m.rect({s*(w+clear)*.5f,ceiling-.023f,seam},X*span,Z*.014f,steel);
   }
   if(full){
    float track=s*(w-1.231f);
    m.block({track,ceiling-.035f,mid},.039f,.069f,length,steel);
    liner(track-s*.061f,.063f,.043f,hkk?pearl:bright());
   }
  }
 }
 // Re-use the rounded shell vertices for the warm piping on the express
 // and the contrasting teal edge on the hybrid. The index ranges are
 // local to one loft, independent of how the four banks were partitioned.
 void edgeBinding(size_t start,bool outer,int row){
  for(size_t j=start;j<m.v.size();j++){
   auto&point=m.v[j];
   auto c=vec3(unpackUnorm4x8(point.color));
   auto index=(j-start)%8;
   if(index==2||index==3||index==6||index==7)
    c=hkk?rgb(outer?0x125559:0x146665):c*.562f;
   else if(index==4||index==5)c*=.797f;
   point.color=Paint(c,upholstery).pack();
   point.uv+=vec2(row*.529f,1.767f*row);
  }
 }
 static bool priority(float z){
  return z>8.6f||abs(z+8.42f)<.2f||z< -13.1f;
 }
 // Real fold over the head roll. Keep the cloth clear of the hot spot
 // at the shoulder and carry it over the back for reverse aisle views.
 void cover(vec3 q){
  constexpr vec2 profile[]={{.969f,-.116f},{1.09f,-.089f},{1.189f,-.121f},
   {1.243f,-.161f},{1.243f,-.274f},{1.175f,-.303f}};
  for(int j=1;j<int(std::size(profile));j++){
   auto point=[&](int i){return q+Y*profile[i].x+Z*profile[i].y;};
   auto p=point(j-1),r=point(j),width=X*.136f;
   m.quad(p-width,p+width,r+width,r-width,{headCover,upholstery,.082f},
          {-.136f,.09f*j},{.136f,.09f*(j-1)});
  }
 }
 void arm(vec3 a){
  // Three mitred pieces use the existing rail instance stream.
  auto elbow=a+Y*.657f-Z*.161f;
  auto nose=a+Y*.625f+Z*.192f;
  m.bar(a+Y*.338f-Z*.091f,elbow,.039f,.044f,steel);
  m.bar(elbow,nose,.047f,.039f,hkk?steel:charcoal);
  m.bar(nose+Y*.014f,nose-Y*.078f+Z*.018f,.046f,.036f,steel);
 }
 template<class Loft>
 void seats(Loft&form,vec3 p,int row,float width){
  float pitch=deck::seatPitch(v);
  bool covered=hkk&&priority(p.z);
  if(!full){
   m.block(p+Y*.436f,width,.151f,.448f,seatFabric(false));
   for(float s:sides)
    m.block(p+X*(s*width*.25f)+Y*.807f-Z*.199f,width*.5f,.724f,.156f,
            seatFabric(s*p.x>0));
   // Adjacent rows share their grounded support on Fast.
   const auto&rows=deck::rows(v);
   if(!row||rows[row].upper!=rows[row-1].upper){
    int last=row;
    while(last+1<int(rows.size())&&rows[last+1].upper==rows[row].upper)++last;
    float run=rows[last].z-p.z;
    m.block(p+Y*.183f+Z*(run*.5f),.269f,.366f,run+.294f,iron);
   }
   if(covered)for(int j=0;j<deck::count(v);j++)
    m.block(p+Y*1.065f-Z*.119f+X*((j+.5f)*pitch-width*.5f),
            .289f,.192f,.016f,{headCover,upholstery,.079f});
   return;
  }
  m.block(p+Y*.327f,width-.124f,.09f,.179f,iron);
  for(float s:sides){
   m.block(p+X*(width*s*.31f)+Y*.168f,.102f,.333f,.131f,steel);
   m.block(p+X*(width*s*.31f)+Y*.039f,.16f,.072f,.456f,iron);
  }
  for(int i=0;i<deck::count(v);i++){
   auto q=p+X*((i+.5f)*pitch-width*.5f);
   bool outer=abs(q.x)>abs(p.x);
   auto cloth=seatFabric(outer);
   cloth.c*=.959f+.019f*i;
   size_t start=m.v.size();
   form.padding(q,{{.356f,.011f,.207f,.201f,-.78f},{.429f,.019f,.237f,.237f,.078f},
                   {.501f,.008f,.213f,.209f,2.38f}},cloth);
   // The lower cap of the backrest is embedded in the cushion.
   if(hkk){
    form.padding(q,{{.467f,-.116f,.212f,.071f,-.192f},
                    {1.006f,-.196f,.223f,.067f,.282f},{1.086f,-.193f,.232f,.096f,-.237f},
                    {1.178f,-.212f,.209f,.084f,.546f},{1.237f,-.217f,.127f,.049f,2.38f}},cloth,false);
   }else{
    form.padding(q,{{.467f,-.118f,.196f,.064f,-.44f},{.717f,-.149f,.228f,.079f,-.026f},
                    {1.071f,-.217f,.222f,.066f,.168f},{1.19f,-.224f,.213f,.068f,.274f},
                    {1.221f,-.226f,.187f,.046f,1.86f}},cloth,false);
   }
   edgeBinding(start,outer,row*4+i);
   auto a=q+Y*.552f-Z*.219f,b=q+Y*.759f-Z*.261f;
   auto w=X*(pitch*.32f);
   m.quad(a-w,a+w,b+w,b-w,{cloth.c*.574f,upholstery,.064f},{0,0},{pitch,.205f});
   m.rect(b-Y*.006f-Z*.005f,2.f*w,Y*.018f,steel);
   if(covered)cover(q);
  }
  for(int j=0;j<=deck::count(v);j++)arm(p+X*(j*pitch-width*.5f));
 }
 // Use the existing instance stream for the handle, edging and seal.
 // Each moving leaf still needs just the boxes and one clear pane.
 void door(float w,float h){
  float aperture=w-.147f;
  m.pane({0,h*.5f+.179f,0},Z*aperture,Y*(h-.531f),window);
  box(0,1.267f,0,.059f,.092f,w,facing());
  box(.033f,1.199f,0,.014f,.022f,w,bright());
  box(.039f,1.157f,0,.024f,.264f,.053f,steel);
  for(float side:sides)
   box(0,h*.5f+.173f,side*aperture*.5f,.063f,h-.519f,.028f,rubber);
 }
};
} // ferry::vessel
