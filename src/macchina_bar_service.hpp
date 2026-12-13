#pragma once
#include "macchina_bar_roastery.hpp"

namespace macchina::bar_detail {
inline void cloth(Mesh&m,vec3 p,float w,float d,u32 color){
 contact(m,p,1.4f*w,1.4f*d);
 for(int j=0;j<3;j++){
  vec3 r=unit(X+Z*(.077f*sin(2.4f*j)));
  vec3 a=p+Y*(.006f+.011f*j)+r*(.006f*sin(j*3.84f));
  roundCase(m,a,r,Y,w,.012f,d,.005f,{color,76,.81f},2);
  m.rect(a+out(r)*(.5f*d+.0008f),r*(w-.016f),Y*.002f,{rgb(color)*.65f,76,.8f});
 }
}
inline void milk(Mesh&m,vec3 p,float angle){
 vec3 r=unit(X-Z*angle),f=out(r);
 constexpr float w=.075f,h=.192f;
 contact(m,p,.119f,.119f);
 m.box(p+Y*(h*.5f),r,w,h,w,ivory);
 Paint blue(0x24478c),red(0xb72d38);
 for(float s:{-1.f,1.f}){
  vec3 a=p+Y*h+f*(s*w*.5f),b=p+Y*(h+.034f);
  m.quad(a-r*.0375f,a+r*.0375f,b+r*.0375f,b-r*.0375f,blue);
  vec3 side=p+r*(w*s*.5f)+Y*h;
  m.tri(side-f*.0375f,side+f*.0375f,side+Y*.034f,red);
  vec3 q=p+f*(s*.0385f);
  m.rect(q+Y*.176f,r*w,Y*.032f,blue);
  m.rect(q+Y*.021f,r*w,Y*.041f,blue);
  m.tri(q+Y*.041f-r*.0375f,q+Y*.041f+r*.0375f,q+Y*.074f+r*.0375f,blue);
  print(m,q+Y*.141f,.022f,"鮮奶",0xc42f3d,.063f,r*s);
  print(m,q+Y*.116f,.017f,"MILK",0x273b71,.059f,r*s);
  print(m,q+Y*.086f,.011f,"1 L",0x374b7a,.031f,r*s);
  vec3 panel=side+r*(s*.001f)-Y*.095f;
  m.rect(panel,f*.06f,Y*.122f,0xe2daca);
  for(int j=0;j<11;j++)m.rect(panel+r*(s*.001f)+Y*(j*.009f-.046f),f*.051f,Y*.002f,0x928b7c);
 }
 m.box(p+Y*.233f,r,w,.016f,.007f,red);
 vec3 a=p+vec3(0,.208f,0)+f*.02f;
 drum(m,a,a+unit(Y+f)*.017f,.015f,red,12);
}
inline void coffee(Mesh&m,vec3 p){
 Paint porcelain=lacquer(0xf0ebdf,.22f);
 contact(m,p,.239f,.221f);
 turn(m,p,Y,24,porcelain,{{0,.044f},{.012f,.077f},{.017f,.081f},{.018f,.077f},{.009f,.051f},{.009f,0}});
 p+=Y*.009f;
 turn(m,p,Y,22,porcelain,{{0,.027f},{.006f,.03f},{.023f,.043f},{.054f,.05f},
    {.062f,.05f},{.063f,.047f},{.056f,.045f},{.038f,.04f}});
 vec3 side=unit(X-Z*.28f);
 pipe(m,.005f,porcelain,{p+side*.046f+Y*.053f,p+side*.063f+Y*.056f,p+side*.074f+Y*.05f,
    p+side*.074f+Y*.036f,p+side*.061f+Y*.022f,p+side*.04f+Y*.021f},8);
 // Crema ring, fine pour and the two lobes of a milk-foam rosetta.
 vec3 top=p+Y*.055f;
 disc(m,top,Y,.045f,0x924e27,22);
 disc(m,top+Y*.0007f,Y,.041f,0xc58249,22);
 vec3 stem=unit(Z+X*.352f);
 vec3 across=cross(Y,stem);
 for(int j=0;j<7;j++){
  float t=float(j)/6.f;
  vec3 q=top+Y*(.0011f+.0001f*j)+stem*(.026f-.044f*t);
  for(float s:{-1.f,1.f}){
   float spread=.017f*sin(PI*(.202f+.731f*t));
   m.circle(q+across*(s*spread*.86f),across*(s*spread)+stem*.006f,stem*.0031f,0xf5ddb7,10);
  }
 }
 m.tri(top+vec3(0,.002f,0)+stem*.032f,top+Y*.002f-stem*.028f-across*.002f,top+Y*.002f-stem*.028f+across*.002f,0xffe6c6);
 vec3 spoon=p+Y*.009f+Z*.056f;
 m.bar(spoon-X*.071f,spoon+X*.034f,.003f,.006f,bright);
 m.circle(spoon+X*.044f,X*.017f,-Z*.012f,bright,12);
}
inline void caddy(Mesh&m,vec3 p){
 contact(m,p,.222f,.182f);
 roundCase(m,p+Y*.044f,X,-Z,.159f,.099f,.088f,.013f,gunmetal,2);
 m.rect(p+Y*.045f+Z*.05f,X*.132f,Y*.061f,{0x514f50,72,.5f});
 m.rect(p+Y*.089f,X*.142f,-Z*.085f,0x191817);
 for(int i=0;i<6;i++){
  vec3 b=p+vec3(-.013f,.089f,.011f*i-.03f);
  vec3 r=unit(X+Y*(.167f*cos(1.7f*i))),up=unit(cross(Z,r)+Z*(.055f*i-.151f));
  m.rect(b+up*(.018f+.005f*sin(i*3.7f)),r*.082f,up*.071f,i%2?0xe9e0cd:0xfffaeb);
 }
 for(int j=0;j<5;j++){
  vec3 q=p+vec3(.047f,.08f,-.027f+.012f*j);
  vec3 b=q+vec3(.014f+.01f*sin(3.43f*j),.076f+.012f*cos(j*2.35f),.016f*sin(j*2.41f));
  m.bar(q,b,.006f,.003f,0xcaa16d);
 }
}
inline void nested(Mesh&m,vec3 p,int count,bool white){
 Paint glaze=white?ivory:enamel;
 contact(m,p,.139f,.139f);
 turn(m,p,Y,12,glaze,{{0,.028f},{.095f,.042f}});
 for(int j=0;j<count;j++){
  vec3 rim=p+Y*(.095f+j*.013f);
  if(j)turn(m,rim,Y,12,glaze,{{-.013f,.039f},{0,.042f}});
  turn(m,rim,Y,12,white?Paint(0xd0c8b7):gunmetal,{{-.003f,.043f},{0,.043f},{.001f,.04f}});
 }
 vec3 top=p+Y*(.095f+(count-1)*.013f);
 turn(m,top,Y,12,white?Paint(0xd2cbbf):rubber,{{0,.04f},{-.044f,.031f}});
 disc(m,top-Y*.044f,Y,.032f,white?0xae9e87:0x151415);
}
inline void teaTools(Mesh&m,vec3 p){
 // Black serving bowls, fine strainer and a bamboo whisk in a short pot.
 for(int i=0;i<3;i++){
  vec3 a=p+Y*(.017f*i);
  turn(m,a,Y,14,enamel,{{0,.034f},{.012f,.053f},{.036f,.065f},{.043f,.063f},{.04f,.058f}});
  if(i==2){
   turn(m,a,Y,14,0x282625,{{.04f,.058f},{.013f,.039f},{.013f,0}});
   vec3 tool=a+Y*.045f;
   m.rod(tool,tool-X*.128f,.003f,satin,6);
   turn(m,tool,Y,12,{0x868783,72,.42f},{{-.022f,.009f},{0,.043f}});
   turn(m,tool,Y,12,bright,{{-.003f,.044f},{.001f,.044f}});
  }
 }
 vec3 pot=p+X*.145f;
 turn(m,pot,Y,12,gunmetal,{{0,.034f},{.102f,.041f},{.105f,.037f},{.078f,.033f}});
 disc(m,pot+Y*.079f,Y,.034f,0x222020);
 vec3 d=unit(Y-X*.247f);
 vec3 base=pot+Y*.078f;
 turn(m,base,d,12,0xc4aa72,{{0,.011f},{.051f,.011f},{.064f,.015f}});
 turn(m,base,d,12,0x49392a,{{.057f,.014f},{.062f,.015f}});
 turn(m,base,d,16,0x8e984d,{{.064f,.014f},{.081f,.012f},{.107f,.01f},{.114f,0}});
 for(int j=0;j<24;j++){
  float t=2*PI*j/24;
  vec3 radial=cos(t)*Z+sin(t)*cross(d,Z),edge=cross(radial,d)*.00143f;
  vec3 a=base+d*.063f+radial*.014f,b=base+d*.085f+radial*.024f;
  vec3 c=base+d*.114f+radial*.026f,e=base+d*.12f+radial*.018f;
  m.quad(a-edge,a+edge,b+edge,b-edge,0xaab065);
  m.quad(b-edge,b+edge,c+edge,c-edge,0xb6b874);
  m.tri(c-edge,c+edge,e,0xcccb7d);
 }
}
inline void iced(Mesh&m,vec3 p,bool green){
 contact(m,p,.128f,.131f);
 vec3 q=p+Y*(green?.085f:.076f);
 turn(m,p,Y,14,clearGlass(.19f),{{0,.039f},{.125f,.044f}});
 turn(m,p,Y,14,lip,{{0,.039f},{.008f,.04f}});
 turn(m,p,Y,14,lip,{{.122f,.045f},{.126f,.045f}});
 Paint drink=green?0xb7c591:0xdebf98;
 turn(m,p,Y,14,drink,{{.008f,.036f},{q.y-p.y,.04f}});
 disc(m,q,Y,.04f,green?0xd4ddaf:0xeed4b4,14);
 // Partially submerged, rounded ice with its upper facets tipped away
 // from one another. Keep the drink surface level across the glass.
 for(int i=0;i<4;i++){
  float phase=1.57f*i+(green?.62f:.14f);
  vec3 a=forward(phase),r=unit(forward(phase+.54f*i)+Y*(.45f*sin(phase+1.f)));
  vec3 across=unit(out(r)+cross(r,out(r))*(.36f*cos(phase)));
  vec3 center=q+a*.019f+Y*(.003f*sin(1.65f*i+.67f));
  roundCase(m,center,r,-across,.022f,.023f,.019f,.004f,{0xc6d4d2,73,.235f},1);
 }
}
inline void service(Mesh&m){
 // Keep a clear prep area between the spare cups and the grinders.
 nested(m,{-3.992f,serviceY,1.827f},4,true);
 nested(m,{-3.886f,serviceY,1.859f},3,false);
 cloth(m,{-3.672f,serviceY,1.841f},.23f,.154f,0x373635);
 bottle(m,{-2.74f,serviceY,2.094f},.124f,0x141519);
 caddy(m,{-1.346f,serviceY,2.079f});
 coffee(m,{-1.125f,serviceY,2.209f});
 nested(m,{-1.114f,serviceY,1.865f},2,false);
 pitcher(m,{-.994f,serviceY,1.9f},.136f,enamel);
 pitcher(m,{-.843f,serviceY,1.901f},.12f,gunmetal);
 caddy(m,{-.775f,serviceY,2.088f});
 teaTools(m,{-.594f,serviceY,1.985f});
 milk(m,{-.246f,serviceY,2.141f},.106f);
 milk(m,{-.274f,serviceY,2.012f},-.034f);
 cloth(m,{-.145f,serviceY,1.865f},.218f,.144f,0xcf9077);
 iced(m,{-.04f,serviceY,2.001f},false);
 iced(m,{.097f,serviceY,2.025f},true);
 // Six samples with their own roast colours, fill levels and rolled lids.
 constexpr u32 roasts[]={0x41251c,0x70442a,0x301c14,0x825535,0x462719,0x66371f};
 m.block({2.353f,serviceY+.002f,2.234f},.786f,.004f,.18f,{0xe8e5d7,76,.75f});
 for(int j=0;j<6;j++){
  vec3 a(2.056f+.117f*j,serviceY+.004f,2.224f);
  turn(m,a,Y,16,clearGlass(.17f),{{0,.043f},{.051f,.048f}});
  turn(m,a,Y,16,lip,{{0,.044f},{.007f,.044f}});
  float height=.016f+.007f*(j%3);
  auto start=m.v.size();
  turn(m,a,Y,14,roasts[j],{{.005f,.039f},{height,.041f},{height+.002f,0}});
  for(size_t k=start;k<m.v.size();k++){
   int i=int(k-start);
   if(i%3==1)m.v[k].pos.y+=.0023f*sin(i*7.109f+j);
   if(i%3!=2)m.v[k].color=Paint(rgb(roasts[j])*(.98f+.28f*cos(i*3.47f+j))).pack();
  }
  turn(m,a,Y,16,steel(),{{.047f,.05f},{.053f,.05f},{.055f,.048f}});
  disc(m,a+Y*.055f,Y,.048f,satin,16);
  m.rect(a+Z*.068f+Y*.001f,X*.073f,-Z*.027f,ivory);
  print(m,a+Z*.068f+Y*.002f,.017f,"0"+to_string(j+1),0x312c29,.059f,X,-Z);
 }
 m.block({3.210f,serviceY+.006f,1.889f},.345f,.012f,.317f,steel());
 for(int i=0;i<3;i++)for(int j=0;j<3;j++){
  int count=3+int(i!=1&&j!=0);
  for(int k=0;k<count;k++)tumbler(m,{3.109f+.101f*i,serviceY+.012f+k*.046f,1.785f+.101f*j});
 }
 cloth(m,{3.219f,serviceY,2.177f},.246f,.151f,0x212123);
}
}
