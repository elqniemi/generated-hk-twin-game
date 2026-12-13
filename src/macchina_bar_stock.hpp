#pragma once
#include "macchina_bar_cabinets.hpp"

namespace macchina::bar_detail {
// Make the supplied glyphs follow the curvature of an adhesive label.
inline void wrapText(Mesh&m,vec3 p,float radius,float height,const string&s,u32 color,float width){
 size_t start=m.v.size();
 print(m,p,height,s,color,width);
 for(size_t j=start;j<m.v.size();j++){
  auto&v=m.v[j];
  float t=(v.pos.x-p.x)/radius;
  vec3 n=sin(t)*X+cos(t)*Z;
  v.pos=at(p,v.pos.y)+n*radius;
  v.normal=packSnorm4x8(vec4(n,0));
 }
}
inline void label(Mesh&m,vec3 p,float r,float w,float h,Paint color){
 vec3 prev(0);
 for(int k=-3;k<=3;k++){
  float t=w*k/(6*r);
  vec3 q=p+(cos(t)*Z+sin(t)*X)*r;
  if(k>-3)m.quad(prev-Y*(h*.5f),q-Y*(h*.5f),q+Y*(h*.5f),prev+Y*(h*.5f),color);
  prev=q;
 }
}
inline void coffeeTin(Mesh&m,vec3 p,int i){
 contact(m,p,.222f,.217f);
 turn(m,p,Y,14,lacquer(i==1?0x343936:0x222326,.47f),{{0,.054f},{.006f,.061f},{.146f,.061f},{.15f,.058f}});
 drum(m,p+Y*.151f,p+Y*.167f,.062f,enamel,14);
 turn(m,p,Y,14,gunmetal,{{.148f,.061f},{.152f,.061f}});
 vec3 q=p+Y*.074f;
 label(m,q,.0625f,.113f,.102f,ivory);
 wrapText(m,q+Y*.029f,.064f,.015f,"MACCHINA",0x181717,.09f);
 wrapText(m,q,.064f,.026f,"0"+to_string(i+1),0x212020,.061f);
 for(int j=0;j<3;j++)
  m.rect(q+Y*(-.025f-j*.007f)+Z*.064f,X*(j==2?.025f:.043f),Y*.002f,0x948e87);
}
inline const Paint lip(0xdce9e7,GLASS,.11f);
inline void server(Mesh&m,vec3 p,int i){
 contact(m,p,.194f,.184f);
 turn(m,p,Y,12,clearGlass(.21f),{{.006f,.055f},{.015f,.074f},{.061f,.063f},{.086f,.032f}});
 turn(m,p,Y,12,lip,{{0,.055f},{.007f,.063f}});
 turn(m,p,Y,12,lip,{{.084f,.032f},{.091f,.036f}});
 pipe(m,.004f,lip,{p+vec3(.034f,.079f,0),p+vec3(.073f,.082f,0),p+vec3(.091f,.064f,0),
                     p+vec3(.088f,.032f,0),p+vec3(.071f,.023f,0)},5);
 m.tri(p+vec3(-.031f,.086f,-.015f),p+vec3(-.054f,.096f,0),p+vec3(-.031f,.086f,.015f),lip);
 if(i>0&&i<4){
  Paint rim=i==2?enamel:lip;
  drum(m,p+Y*.091f,p+Y*.097f,.058f,rim,10);
  turn(m,p,Y,12,i==2?enamel:clearGlass(.19f),{{.097f,.018f},{.157f,.065f}});
  turn(m,p,Y,12,rim,{{.156f,.066f},{.161f,.066f}});
  // Fluted cone. Each rib turns slightly as it meets the lip.
  for(int j=0;j<12;j++){
   float t=j*PI/6;
   vec3 a=p+Y*.097f+forward(t)*.018f,b=p+Y*.157f+forward(t+.24f)*.066f;
   m.tri(a,b,b+rightOf(forward(t))*.004f,i==2?gunmetal:lip);
  }
 }
}
inline void cup(Mesh&m,vec3 p,float size,Paint color,bool filled=false){
 float r=size*.5f;
 contact(m,p,size*1.35f,size*1.35f);
 turn(m,p,Y,12,color,{{0,r*.64f},{r*.17f,r*.78f},{r*1.56f,r},{r*1.61f,r*.92f}});
 turn(m,p,Y,12,Paint(color.c*.59f),{{r*1.61f,r*.92f},{r*.55f,r*.76f}});
 disc(m,p+Y*(r*(filled?1.32f:.56f)),Y,r*(filled?.90f:.78f),filled?0x653a22:0x221f1e,12);
 if(filled){
  disc(m,p+Y*(r*1.34f),Y,r*.77f,0xba7b49,12);
  for(int j=0;j<4;j++){
   vec3 q=p+vec3(.003f*j,r*(1.36f+.009f*j),.001f*j);
   m.circle(q,X*(r*(.43f-j*.08f)),Z*(r*(.17f+j*.08f)),j%2?0xd39b69:0xffe6ba,10);
  }
 }
}
inline void tumbler(Mesh&m,vec3 p,float scale=1){
 vec3 q=p+Y*(.091f*scale);
 turn(m,q,-Y,14,clearGlass(.12f),{{.004f*scale,.033f*scale},{.089f*scale,.04f*scale}});
 turn(m,q,-Y,14,lip,{{0,.033f*scale},{.007f*scale,.034f*scale}});
 turn(m,q,-Y,14,lip,{{.088f*scale,.04f*scale},{.091f*scale,.04f*scale},{.091f*scale,.037f*scale}});
 turn(m,q,-Y,14,clearGlass(.27f),{{0,0},{0,.033f*scale}});
}
inline void shelves(Mesh&m){
 constexpr float tins[]={-1.206f,-.686f,-.24f,.122f,.47f,.831f};
 constexpr float servers[]={-1.492f,-1.286f,-1.042f,-.796f,-.567f};
 constexpr float cups[]={-.316f,.103f,.41f,.763f,1.129f,1.479f};
 for(int i=0;i<6;i++)coffeeTin(m,{tins[i],upperShelf,.314f},i);
 for(int i=0;i<5;i++)server(m,{servers[i],lowerShelf,.313f},i);
 for(int i=0;i<6;i++)cup(m,{cups[i],lowerShelf,.329f},.093f,lacquer(i%2?0x51514e:0x444648,.61f));
 for(int i=0;i<3;i++)for(int j=0;j<2;j++)
  tumbler(m,{3.188f+.105f*j,1.505f+i*.355f,.383f},1.06f);
}
}
