#pragma once
#include "macchina_room.hpp"

namespace macchina::room {
inline void neighbours(Mesh&m){
 // Retain the registered tenant at the opposite end of the same façade.
 // Coordinates of the edge in room space run from 2.95 to 27.86.
 m.box({6.11f,1.98f,1.11f},X,6.37f,5.04f,.18f,black);
 m.box({6.11f,3.813f,.003f},X,6.37f,.97f,.38f,silver);
 m.text({6.11f,3.82f,-.2f},-X,Y,.437f,"P A G A N I",{0x151617,LABEL},3.64f);
 m.box({6.11f,1.69f,.476f},X,6.37f,3.44f,.953f,{0x384556,GLASS});
 for(int j=0;j<=5;j++){
  float x=2.97f+j*1.262f;
  m.box({x,1.646f,-.045f},X,.075f,3.393f,.11f,trim);
 }
 m.box({26.212f,1.93f,.32f},X,3.309f,4.87f,.62f,{0x493830,walnut});
 m.text({26.21f,3.851f,-.041f},-X,Y,.406f,"中怡大廈",{0xffefd6,LABEL,.521f});
 m.text({26.21f,3.48f,-.041f},-X,Y,.197f,"CENTRE POINT",{0xffefd6,LABEL,.49f});
 m.box({26.212f,1.434f,.006f},X,2.68f,3.296f,.105f,{0x454947,GLASS});
 for(float u:{-1.f,1.f}){
  frame(m,{26.212f+u*.653f,1.416f,-.065f},X,1.316f,3.142f,.063f,.058f,satin);
  m.box({26.212f+u*.122f,1.156f,-.132f},X,.024f,.722f,.052f,silver);
 }
 for(int j=0;j<20;j++){
  float x=2.95f+(j+.50f)*1.245f;
  m.box({x,4.392f,-.009f},X,1.24f,.332f,.239f,trim);
 }
}
inline void plant(Mesh&m,vec3 p,float h,float w,u32 id){
 RNG rng(id);
 float radius=min(w*.67f,.236f);
 auto pot=p+Y*h*.29f;
 m.tube(p,pot,radius*.79f,radius,{0x484238,steel,.47f},16);
 m.circle(pot+Y*.002f,X*radius*.91f,Z*radius*.91f,0x211c11,14);
 vec3 tip=p+Y*h;
 m.rod(pot,tip,.012f,0x493627,7);
 for(int j=0;j<9;j++){
  auto from=mix(pot,tip,rng.range(.017f,.73f));
  auto direction=forward(j*2.3999f);
  vec3 stop=from+direction*rng.range(.4f,.78f)*w+Y*h*rng.range(.138f,.332f);
  m.bar(from,stop,.008f,.009f,0x514333);
  for(int k=0;k<8;k++){
   vec3 base=mix(from,stop,.11f*k+.207f);
   auto horizontal=forward(rng.f()*6.28f);
   vec3 axis=out(horizontal);
   vec3 along=horizontal*w*rng.range(.31f,.68f)+Y*h*rng.range(-.041f,.062f);
   vec3 highpoint=base+along*.53f+Y*.041f;
   vec3 side=axis*w*rng.range(.061f,.147f);
   auto t=mix(rgb(0x26301c),rgb(0x678034),rng.f());
   for(float k:{-1.f,1.f}){
    vec3 vein=highpoint+side*k-Y*.016f;
    m.tri(base,vein,highpoint,{t,PLAIN});
    m.tri(highpoint,vein,base+along,{t*1.12f,PLAIN});
   }
  }
 }
}
inline void print(Mesh&m,vec3 p,vec3 r,int k){
 vec3 n=out(r);
 frame(m,p,r,.733f,.782f,.033f,.051f,black);
 p+=n*.009f;
 m.rect(p,r*.68f,Y*.732f,{0xe2ddd1,PLAIN});
 p+=n*.004f;
 vec3 bg=k%2?vec3(.39f,.528f,.58f):vec3(.347f,.379f,.326f);
 m.rect(p,r*.483f,Y*.491f,{bg,PLAIN});
 m.rect(p+n*.001f-Y*.094f,r*.483f,Y*.274f,{0x74706a,PLAIN});
 RNG g(97313+k);
 for(int i=0;i<18;i++){
  float u=g.range(-.213f,.213f),h=g.range(.042f,.186f);
  m.rect(p+n*.002f+r*u+Y*(.017f+.5f*h),r*.041f,Y*h,{bg*g.range(.32f,.92f),PLAIN});
 }
 for(int j=0;j<5;j++)m.rect(p+n*.004f+r*(.094f*(j-2))-Y*.163f,r*.077f,Y*.02f,
     {j%2?0xa02621u:0xf5ebd7u,PLAIN});
 // Miniature original race poster in relief.
 vec3 c=p-Y*.06f+n*.006f;
 m.rect(c,r*.365f,Y*.045f,{k==1?0x1d343au:0xa1281eu,PLAIN});
 m.tri(c-r*.15f,c+r*.065f+Y*.074f,c+r*.123f,0xe0d5bd);
 m.rect(c+r*.139f+Y*.046f,r*.107f,Y*.012f,0xe6dabe);
 for(float j:{-.115f,.115f}){
  m.circle(c+n*.002f+r*j-Y*.012f,r*.041f,Y*.041f,0x171418,16);
  m.circle(c+n*.004f+r*j-Y*.012f,r*.021f,Y*.021f,0x797979,10);
 }
 m.text(p+n*.009f-Y*.294f,r,Y,.023f,k%2?"HONG KONG":"MONZA",{0x313236,LABEL},.43f);
}
inline void exhibition(Mesh&m){
 for(int i=0;i<4;i++)print(m,{high-.152f,1.741f,2.90f+1.36f*i},Z,i);
 frame(m,{high-.107f,1.141f,8.52f},Z,1.27f,2.277f,.062f,.125f,silver);
 m.box({high-.09f,1.152f,8.52f},Z,1.188f,2.222f,.08f,{0x929d9e,glassBlock});
 m.box({high-.198f,1.02f,8.127f},Z,.167f,.414f,.04f,black);
 // Oak exhibition shelves and large format motorsport books.
 m.box({low+.21f,.33f,4.46f},Z,3.29f,.645f,.394f,{0x764331,walnut});
 for(int l=0;l<2;l++){
  float h=.697f+l*.69f;
  m.box({low+.225f,h,4.46f},Z,3.31f,.052f,.381f,{0x7f4732,walnut});
  m.box({low+.364f,h-.035f,4.46f},Z,3.162f,.017f,.034f,{0xffe6be,opal,1.45f});
  for(int j=0;j<9;j++){
   float z=3.275f+j*.059f+l*1.49f;
   u32 ink[]={0x233d55,0xd7b64f,0xf5e7db,0x222020,0xa63324};
   vec3 p(low+.271f,h+.195f,z);
   m.box(p,Z,.055f,.337f,.261f,{ink[(j+l*2)%5],PLAIN});
   if(j%2)m.text(p+X*.134f,Y,Z,.037f,j>4?"GRAND PRIX":"RACING",{0xeeeadb,LABEL},.303f);
  }
  print(m,{low+.103f,h+.423f,4.20f},-Z,l);
 }
 // Physical menu strips and availability tags at the end of the bar.
 const char* labels[]={"ESPRESSO","LONG BLACK","FLAT WHITE","LATTE","CAPPUCCINO","MOCHA","HAND DRIP","COLD BREW","MATCHA LATTE","CHOCOLATE"};
 for(int j=0;j<10;j++){
  vec3 p(19.981f,2.56f-.137f*j,back-.089f);
  m.box(p,X,1.638f,.119f,.038f,{0xb6b0a7,steel,.31f});
  m.text(p-Z*.023f-X*.203f,-X,Y,.067f,labels[j],{0x2c2922,LABEL},1.04f);
 }
 plant(m,{9.74f,.002f,2.39f},1.427f,.368f,1063);
 plant(m,{20.04f,.004f,7.41f},1.36f,.333f,6827);
 plant(m,{23.61f,.004f,8.48f},2.12f,.473f,882);
 plant(m,{23.39f,.005f,9.34f},.933f,.34f,7815);
 // Acrylic case, separate plinth, edge trims and curatorial label.
 vec3 c(15.48f,.0f,2.41f);
 m.box(c+Y*.442f,X,.495f,.886f,.495f,satin);
 m.box(c+Y*.894f,X,.505f,.022f,.505f,black);
 m.box(c+Y*.926f,X,.391f,.048f,.384f,{0x434847,leather,.5f});
 for(float sign:{-1.f,1.f}){
  m.pane(c+Z*(sign*.24f)+Y*1.148f,X*.48f,Y*.484f,{0x718387,glazing,.033f});
  m.pane(c+X*(sign*.24f)+Y*1.148f,Z*.48f,Y*.484f,{0x718387,glazing,.033f});
  for(float side:{-1.f,1.f})m.box(c+Z*(sign*.24f)+X*(side*.24f)+Y*1.153f,X,.0032f,.482f,.0032f,silver);
 }
 m.pane(c+Y*1.39f,X*.481f,Z*.481f,{0xa5bcbe,glazing,.039f});
 m.text(c+Y*.727f+Z*.249f,X,Y,.035f,"MACCHINA    08",{0xffeee0,LABEL,.19f},.32f);
 for(float x:{9.984f,14.905f}){
  vec3 p(x,.007f,2.846f);
  m.tube(p,p+Y*.022f,.097f,.083f,satin,18);
  m.rod(p,p+Y*.443f,.011f,silver,10);
  m.tube(p+Y*.438f,p+Y*.46f,.024f,.024f,black,8);
 }
 m.bar({9.984f,.452f,2.846f},{14.905f,.452f,2.846f},.007f,.007f,0x56545a);
}
inline Mesh build(int lod){
 Mesh m;
 neighbours(m);
 frontage(m,lod==2);
 if(!lod){
  m.box({16.97f,1.72f,.60f},X,high-low,3.47f,.094f,{0x4c5a62,GLASS});return m;
 }
 shell(m,lod==2);
 auto backToFront=mat3(-X,Y,-Z);
 Mesh item;
 bar(item);placeMesh(m,item,{low+4.3f,.006f,back},backToFront);
 item.clear();lounge(item);placeMesh(m,item,{13.64f,.006f,4.97f},backToFront);
 item.clear();dining(item);
 for(auto t:diningSeats)placeMesh(m,item,{t.x,.006f,t.z});
 exhibition(m);
 item.clear();racecar(item);placeMesh(m,item,{12.52f,.005f,1.535f});
 item.clear();helmet(item);placeMesh(m,item,{15.48f,.951f,2.41f});
 return m;
}
} // namespace macchina::room
