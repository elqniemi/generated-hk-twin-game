#pragma once
#include "macchina_bar_stock.hpp"

namespace macchina::bar_detail {
inline void gauge(Mesh&m,vec3 p,vec3 r,vec3 u,float radius,float reading,const string&units){
 vec3 n=cross(r,u),q=p+n*.009f;
 drum(m,p,q,radius,bright,16);
 disc(m,q+n*.001f,n,radius*.839f,ivory,16);
 for(int k=-4;k<=4;k++){
  vec3 d=u*cos(.553f*k)+r*sin(.553f*k);
  m.rect(q+d*(radius*.65f)+n*.002f,cross(d,n)*(radius*.056f),d*(radius*.18f),k>2?0xa53727:0x24201f);
 }
 for(int k=-8;k<8;k++){
  vec3 d=u*cos(.2765f*(k+.5f))+r*sin(.2765f*(k+.5f));
  m.rect(q+d*(radius*.704f)+n*.002f,cross(d,n)*(radius*.022f),d*(radius*.081f),0x554d49);
 }
 print(m,q-u*(radius*.49f)+n*.002f,radius*.183f,units,0x443b38,radius*.51f,r,u);
 vec3 d=u*cos(reading)+r*sin(reading);
 m.rect(q+d*(radius*.215f)+n*.003f,cross(d,n)*(radius*.092f),d*(radius*.83f),0x241d19);
 disc(m,q+n*.004f,n,radius*.113f,gunmetal,8);
}
// The outer layer of beans shares recessed edges between neighbours. Fill
// the clear feed neck first, then follow the hopper flare up to the pile.
// Vary angles, size and roast locally without consuming the world's RNG.
inline void beans(Mesh&m,vec3 p,bool dark){
 const int count=dark?29:40,flare=dark?5:9;
 const vec3 tint=rgb(dark?0x362017:0x57321d);
 auto noise=[](int i){return (hash32(u32(i))&65535u)*(1.f/65536);};
 vector<vec2> rings{{.076f,.035f},{.089f,.036f}};
 for(int j=1;j<=flare;j++){
  float t=float(j)/flare;
  rings.emplace_back(.089f+t*(dark?.024f:.046f),.036f+t*(dark?.034f:.065f));
 }
 if(!dark)rings.emplace_back(.145f,.102f);
 float level=rings.back().x;
 rings.emplace_back(level+.004f,rings.back().y-.014f);
 u32 start=m.v.size();
 for(int j=0;j<int(rings.size());j++){
  vec2 slope=normalize(rings[min(j+1,int(rings.size())-1)]-rings[max(0,j-1)]);
  for(int i=0;i<count;i++){
   int id=2*(j*count+i)+(dark?3109:0);
   vec2 q=rings[j]+slope*(.0063f*(noise(id)-.5f));
   float angle=-2*PI*(i+.311f*j+.81f*(noise(id+1)-.5f))/count;
   vec3 d=forward(angle),n=d*slope.x-Y*slope.y;
   m.vertex(p+Y*q.x+d*q.y,n,{0,0},tint*(.22f+.75f*noise(id+6423)));
  }
 }
 for(int j=0;j+1<int(rings.size());j++){
  vec2 slope=normalize(rings[j+1]-rings[j]);
  for(int i=0;i<count;i++){
   u32 a=start+j*count+i,b=start+j*count+(i+1)%count;
   vec3 s=m.v[a].pos,t=m.v[b].pos,u=m.v[b+count].pos,v=m.v[a+count].pos;
   float bias=.18f+.65f*noise(a-start+6532);
   vec3 q=mix(mix(s,t,bias),mix(v,u,bias),.24f+.52f*noise(a-start+841));
   vec3 n=unit(horiz(q-p))*slope.x-Y*slope.y;
   float scatter=noise(a-start+1707);
   u32 peak=m.v.size();
   m.vertex(q+n*(.0011f+.0031f*scatter),unit(n+out(n)*(.72f*scatter-.36f)),{0,0},
            tint*(.43f+1.64f*noise(a-start+3826)));
   m.idx.insert(m.idx.end(),{a,b,peak,b,b+count,peak,b+count,a+count,peak,a+count,a,peak});
  }
 }
 disc(m,p+Y*(level+.003f),Y,rings.back().y+.004f,tint*.72f,count);
}
inline void hopper(Mesh&m,vec3 p,bool dark){
 turn(m,p,Y,16,enamel,{{0,.059f},{.012f,.065f},{.034f,.062f},{.038f,.04f}});
 turn(m,p,Y,16,steel(),{{.03f,.064f},{.037f,.064f}});
 turn(m,p,Y,16,gunmetal,{{.036f,.043f},{.043f,.044f},{.076f,.044f},{.081f,.041f}});
 turn(m,p,Y,16,clearGlass(.135f),{{.079f,.041f},{.089f,.042f},{.135f,.108f},{.174f,.109f}});
 beans(m,p,dark);
 // Grind adjustment scale, handle and rolled lid gasket.
 for(int i=0;i<24;i++){
  vec3 d=forward(2*PI*i/24);
  m.rect(p+Y*.022f+d*.065f,out(d)*.002f,Y*(i%3?.006f:.011f),i==0?0xc8432f:0xd9d3be);
 }
 m.block(p+vec3(0,.026f,-.076f),.027f,.009f,.048f,steel());
 turn(m,p,Y,18,gunmetal,{{.166f,.109f},{.172f,.111f}});
 drum(m,p+Y*.173f,p+Y*.181f,.113f,enamel,18);
 disc(m,p+Y*.182f,Y,.099f,gunmetal,18);
}
inline void grinder(Mesh&m,vec3 p,bool dark){
 contact(m,p,.28f,.47f);
 for(float x:{-.067f,.067f})for(float z:{-.139f,.139f})
  m.block(p+vec3(x,.011f,z),.029f,.022f,.032f,rubber);
 roundCase(m,p+Y*.039f,X,-Z,.179f,.328f,.034f,.019f,enamel,2);
 m.block(p+vec3(0,.17f,.064f),.166f,.23f,.186f,dark?steel(0x85807a):steel(0xa6a5a3));
 roundCase(m,p+vec3(0,.306f,.015f),Z,Y,.306f,.105f,.183f,.033f,gunmetal,3);
 m.block(p+vec3(0,.287f,.16f),.176f,.013f,.009f,enamel);
 m.rect(p+vec3(0,.309f,.169f),X*.11f,Y*.017f,lacquer(0x61201d));
 print(m,p+vec3(0,.309f,.170f),.011f,dark?"01   ESPRESSO":"02   ESPRESSO",0xc18572,.099f);
 for(int i=0;i<6;i++)m.rect(p+vec3(0,.104f+i*.009f,.158f),X*.092f,Y*.004f,0x36302a);
 for(float s:{-1.f,1.f}){
  vec3 a=p+vec3(s*.084f,.171f,.064f);
  m.rect(a,Z*.144f,Y*.197f,steel(dark?0x999591:0xbdb9b2));
  for(float v:{-1.f,1.f})for(float y:{-.09f,.068f})
   disc(m,a+vec3(s*.002f,y,v*.058f),X*s,.003f,enamel,6);
  // Side inset and cooling grille on the motor casing.
  vec3 b=p+vec3(s*.092f,.306f,.015f);
  roundCase(m,b,-Z*s,Y,.267f,.079f,.005f,.023f,lacquer(0x363536,.47f),3);
  for(int j=0;j<10;j++)
   m.rect(b+vec3(.0035f*s,0,.104f-j*.009f),Z*.004f,Y*.04f,0x151619);
  drum(m,b+X*(s*.003f)-Z*.084f,b+X*(s*.012f)-Z*.084f,.018f,satin,12);
  disc(m,b+X*(s*.013f)-Z*.084f,X*s,.012f,0x212327,12);
 }
 vec3 q=p+vec3(0,.353f,.009f);
 drum(m,q,q+Y*.027f,.08f,enamel,14);
 hopper(m,q+Y*.025f,dark);
 // Staff-facing dose display, chute and fork.
 vec3 screen=p+vec3(0,.308f,-.139f);
 m.rect(screen,-X*.129f,Y*.063f,enamel);
 print(m,screen-Z*.0015f,.031f,dark?"18.0":"17.5",0xd3e7e5,.095f,-X);
 turn(m,p-Z*.096f,Y,10,bright,{{.191f,.017f},{.219f,.021f},{.254f,.041f}});
 m.block(p+vec3(0,.141f,-.046f),.104f,.017f,.045f,enamel);
 for(float s:{-1.f,1.f})
  m.block(p+vec3(s*.044f,.141f,-.099f),.013f,.009f,.079f,bright);
 m.rect(p+vec3(0,.057f,-.093f),X*.132f,-Z*.115f,{0x252327,72,.51f});
 for(float s:{-1.f,1.f}){
  vec3 button=screen+X*(s*.048f)-Z*.002f;
  disc(m,button,-Z,.01f,gunmetal,10);
  print(m,button-Z*.001f,.014f,s>0?"-":"+",0xfff0cf,.014f,-X);
 }
 turn(m,p-Z*.096f,Y,12,gunmetal,{{.19f,.018f},{.196f,.018f}});
 disc(m,p+vec3(0,.19f,-.096f),-Y,.017f,0x1e1b18,12);
}
inline void brewGroup(Mesh&m,float x,int number){
 // Low, under-counter twin group machine. The brew groups face -Z.
 vec3 p(x,serviceY,2.016f);
 contact(m,p-Z*.107f,.362f,.58f);
 m.block(p+vec3(0,.006f,-.143f),.293f,.012f,.397f,gunmetal);
 m.rect(p+vec3(0,.013f,-.201f),X*.251f,-Z*.239f,0x43403e);
 for(int j=0;j<20;j++)
  m.rect(p+vec3(.0124f*(j-9.5f),.014f,-.201f),X*.006f,-Z*.233f,steel(0x918e8b,.33f));
 roundCase(m,p+Y*.091f,X,-Z,.108f,.082f,.16f,.018f,satin,2);
 vec3 up=unit(Y-Z*.59f),normal=cross(X,up);
 vec3 h=p+vec3(0,.197f,-.063f);
 roundCase(m,h,X,up,.148f,.106f,.182f,.022f,steel(0xd0cdc4,.19f),3);
 roundCase(m,h-normal*.094f,X,up,.137f,.093f,.01f,.018f,enamel,2);
 m.rect(h+normal*.092f,X*.112f,up*.005f,gunmetal);
 for(float s:{-1.f,1.f}){
  vec3 a=h+X*(s*.0745f);
  m.rect(a,normal*.16f,up*.003f,gunmetal);
  for(float t:{-1.f,1.f})disc(m,a+normal*(t*.067f)-up*.016f,X*s,.003f,gunmetal,6);
 }
 // Folded trim at the foot of the head and the valve's paddle lever.
 m.block(p+Y*.029f,.11f,.014f,.084f,gunmetal);
 m.rect(p+vec3(0,.078f,.042f),X*.071f,Y*.036f,steel(0x807d79,.35f));
 print(m,p+vec3(0,.078f,.043f),.01f,"MACCHINA",0x21201f,.061f);
 print(m,h+normal*.093f+up*.021f,.014f,"0"+to_string(number),0x484441,.041f,X,up);
 vec3 screen=h+up*.055f-normal*.028f;
 roundCase(m,screen,-X,normal,.117f,.084f,.007f,.009f,enamel,2);
 print(m,screen+normal*.015f+up*.005f,.022f,number==1?"93.0°":"92.5°",0xf6f0dc,.103f,-X,normal);
 for(int j=-1;j<=1;j++)
  disc(m,screen+X*(j*.031f)-normal*.019f+up*.005f,up,.009f,j?bright:Paint(0xf69546,PLAIN,.6f),8);
 // Group collar, locking lugs, filter basket and angled portafilter grip.
 vec3 b=p-Z*.136f;
 turn(m,b,Y,14,bright,{{.101f,.026f},{.109f,.039f},{.132f,.041f},{.137f,.055f},{.161f,.056f}});
 disc(m,b+Y*.101f,-Y,.026f,gunmetal);
 turn(m,b,Y,14,enamel,{{.128f,.045f},{.136f,.045f}});
 vec3 a=b+Y*.118f;
 vec3 grip=unit(vec3(number==1?-.22f:.21f,-.084f,-1));
 m.rod(a,a+grip*.076f,.01f,bright,8);
 turn(m,a,grip,10,enamel,{{.059f,.012f},{.066f,.017f},{.179f,.016f},{.189f,.012f},{.191f,0}});
 pipe(m,.006f,steel(),{a+vec3(-.021f,-.038f,0),a-Y*.018f,a+vec3(.021f,-.038f,0)});
 if(number==2)cup(m,b+Y*.014f,.081f,lacquer(0xfffcf4,.22f),true);
 // Chrome steam swan neck and dark insulated pinch grip.
 vec3 valve=p+X*.111f;
 drum(m,valve+Y*.012f,valve+Y*.056f,.019f,steel());
 m.rod(valve+Y*.033f,valve+vec3(0,.061f,.037f),.005f,bright,8);
 m.block(valve+vec3(0,.064f,.037f),.032f,.009f,.015f,enamel);
 pipe(m,.0075f,bright,{valve+Y*.056f,valve+vec3(0,.182f,-.016f),valve+vec3(0,.206f,-.027f),
   valve+vec3(0,.219f,-.055f),valve+vec3(0,.217f,-.083f),valve+vec3(0,.202f,-.108f),
   valve+vec3(0,.061f,-.189f)},9);
 m.rod(valve+vec3(0,.163f,-.130f),valve+vec3(0,.124f,-.153f),.011f,enamel,9);
 drum(m,valve+vec3(0,.073f,-.182f),valve+vec3(0,.055f,-.192f),.009f,steel(),8);
}
inline void tamping(Mesh&m){
 // Tamping station in the gap between the grinder and the first group.
 vec3 p(-2.246f,serviceY,1.803f);
 contact(m,p,.18f,.249f);
 roundCase(m,p+Y*.006f,X,-Z,.128f,.208f,.012f,.012f,rubber,2);
 vec3 a=p-Z*.035f;
 drum(m,a+Y*.012f,a+Y*.023f,.046f,gunmetal,14);
 turn(m,a,Y,16,bright,{{.023f,.029f},{.034f,.029f},{.041f,.021f},{.043f,.014f}});
 turn(m,a,Y,14,{0x7d4329,75,.39f},{{.042f,.014f},{.055f,.012f},{.083f,.024f},{.096f,.025f},{.102f,.017f},{.103f,0}});
 vec3 tray=p+Z*.063f;
 turn(m,tray,Y,12,satin,{{.012f,.032f},{.05f,.036f},{.057f,.038f},{.057f,.032f},{.03f,.027f}});
 disc(m,tray+Y*.031f,Y,.028f,0x3a2822,12);
}
inline void espresso(Mesh&m){
 tamping(m);
 grinder(m,{-2.635f,serviceY,1.835f},true);
 grinder(m,{-2.425f,serviceY,2.041f},false);
 brewGroup(m,-2.015f,1);
 brewGroup(m,-1.689f,2);
 m.block({-1.855f,serviceY+.018f,2.079f},.614f,.036f,.067f,steel());
 vec3 dial(-1.854f,serviceY+.054f,2.079f);
 drum(m,dial-Z*.028f,dial+Z*.031f,.048f,gunmetal,18,true);
 gauge(m,dial+Z*.031f,X,Y,.044f,.31f,"bar");
}
}
