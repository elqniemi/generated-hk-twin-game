#pragma once
#include "macchina_seating_shapes.hpp"

namespace macchina::seating {
inline void plinth(Mesh&m,vec3 p,float w,float d,float top){
 // Lacquered blocks have a narrow polished arris, a recessed kick and
 // a slightly lighter lid to catch the luminous ceiling.
 Paint finish(0x16161a,lacquer,.225f);
 m.block(p+Y*.031f,w-.043f,.038f,d-.043f,0x100e10);
 m.block(p+Y*((top+.045f)*.5f),w,top-.051f,d,finish);
 vec3 rim=p+Y*(top-.006f);
 for(float s:{-1.f,1.f})for(vec3 n:{s*X,s*Z}){
  vec3 r=rightOf(n);
  float span=n.x==0?w:d,depth=n.x==0?d:w;
  auto edge=rim+n*(depth*.5f);
  vec3 a=edge-r*(span*.5f),b=a+r*span;
  m.quad(a,b,b+(Y-r-n)*.006f,a+(Y+r-n)*.006f,{0x353439,lacquer,.21f});
 }
 m.rect(p+Y*top,X*(w-.012f),-Z*(d-.012f),{0x232327,lacquer,.18f});
 contact(m,p+Y*.012f,X*(w+.34f),Z*(d+.31f));
}

inline void lamp(Mesh&m,vec3 p){
 Paint satin(0xbdb9af,steel,.64f);
 lathe(m,p,{{0,.042f},{.005f,.045f},{.012f,.045f},{.256f,.011f},{.27f,.009f}},satin,20);
 lathe(m,p,{{.266f,.009f},{.269f,.024f},{.273f,.026f}},Paint(0xffedc4,PLAIN,2.25f),18);
 lathe(m,p,{{.272f,.027f},{.278f,.027f},{.284f,.018f},{.286f,.007f}},Paint(0xe4ded4,steel,.23f),18);
 contact(m,p,X*.192f,Z*.17f);
}
inline void tapers(Mesh&m,vec3 p){
 Paint brushed(0x95928f,steel,.48f);
 // A folded U of stainless sheet carries two slender beeswax tapers.
 m.block(p+Y*.073f,.115f,.146f,.006f,brushed);
 for(float s:{-1.f,1.f}){
  vec3 a=p+X*(.055f*s);
  float z=.042f+s*.033f;
  m.block(a+Y*.073f-Z*z*.5f,.006f,.146f,z,brushed);
  a+=Y*.14f-Z*z;
  lathe(m,a,{{-.009f,.013f},{0,.015f},{.011f,.015f}},chrome,10);
  float h=.25f+.008f*s;
  lathe(m,a,{{.011f,.014f},{h*.64f,.011f},{h-.013f,.0075f},{h,.004f}},{0xc7892c,PLAIN},12);
  rail(m,{a+Y*h,a+Y*(h+.009f)+X*(s*.002f)},.0014f,0x3e2d22,5);
 }
 contact(m,p,X*.202f,Z*.151f);
}

inline void frond(Mesh&m,vec3 p,float angle,float span,float rise,int count){
 vec3 along=forward(angle),across=rightOf(along);
 auto stem=[&](float t){
  return p+along*(t*span)+Y*(rise*t+.151f*t*(1-t))+.011f*across*sin(t*PI);
 };
 for(int i=0;i<5;++i){
  float t=i*.2f;
  rail(m,{stem(t),stem(t+.2f)},.00155f-.00082f*t,0x42421c,5);
 }
 // Paired tapering pinnae, with a folded midrib and offset tips.
 for(int i=0;i<count;++i)for(float s:{-1.f,1.f}){
  float t=.1f+.855f*(i+.22f*s)/count;
  float width=(.013f+.022f*sin(t*PI))*(1.2f-.49f*t);
  vec3 a=stem(t),tip=a+(s*across+along*(.42f+.66f*t))*width-Y*(.009f+.012f*t);
  vec3 u=unit(cross(tip-a,Y))*(.0043f+.002f*sin(i*.7f+angle));
  vec3 middle=mix(a,tip,.45f)+Y*.0048f;
  vec3 l=middle-u-Y*.0023f,r=middle+u-Y*.0023f;
  Paint leaf(mix(rgb(0x364716),rgb(0x93a044),.28f+.47f*t+.19f*sin(angle+i*2.7f+s)));
  m.tri(a,l,middle,leaf);m.tri(middle,l,tip,shade(leaf,1.08f));
  m.tri(a,middle,r,shade(leaf,.76f));m.tri(middle,tip,r,shade(leaf,.9f));
 }
}
inline void fern(Mesh&m,vec3 p){
 // Thrown stoneware, pedestal foot and a rolled rim with a visible return.
 constexpr vec3 profile[]={
  {0,.034f,.71f},{.009f,.036f,.78f},{.029f,.037f,.83f},{.046f,.044f,.82f},
  {.06f,.063f,.89f},{.08f,.074f,.94f},{.10f,.078f,.99f},{.117f,.078f,.93f},
  {.135f,.075f,.97f},{.151f,.071f,1.03f},{.174f,.065f,1.01f},{.179f,.065f,1.08f},
  {.18f,.06f,1.1f},{.161f,.058f,.68f}
 };
 surface(m,24,int(std::size(profile)),{0xc6b9a2,PLAIN},[&](int i,int j){
  float a=PI*i/12;
  auto v=profile[j];
  float variance=sin(i*13.7f+j*27.f);
  return Sample{p+Y*v.x+(cos(a)*X-sin(a)*Z)*(v.y+.00073f*variance),v.z+variance*.066f};
 },true);
 m.circle(p+Y*.169f,.059f*X,-.059f*Z,0x382417,24);
 for(int i=0;i<18;++i){
  vec3 a=p+Y*.17f+forward(i*2.4f)*(.015f+i*.0022f);
  m.tri(a-X*.006f,a+Y*.004f+Z*.005f,a+X*.003f-Z*.003f,i%2?0x5d452e:0x261815);
 }
 contact(m,p,X*.177f,Z*.153f);
 auto trunk=[&](float t){return p+Y*(.166f+.242f*t)-X*(.064f*t*t)+Z*.013f*sin(t*PI);};
 for(int i=0;i<8;++i){
  float t=i*.125f;
  rail(m,{trunk(t),trunk(t+.125f)},.003f-.0016f*t,0x534226,6);
  frond(m,trunk(t+.118f),i*2.39f+.72f,.125f+.075f*t+.017f*sin(i*7.f),-.047f+.099f*t,8+i);
 }
}

// A cover graphic built from a handful of printed ink shapes.
inline void cover(Mesh&m,const Frame&f){
 Paint paper(0xe7e2d1,LABEL);
 auto title=[&](float x,float z,float h,const string&text,float width,Paint c){
  m.text(f(x,.0016f,z),f.r,-f.f,h,text,c,width);
 };
 title(-.043f,-.128f,.078f,"evo",.128f,paper);
 title(.066f,-.137f,.012f,"DESIGN",.069f,paper);
 title(.066f,-.119f,.012f,"PROFILE",.069f,paper);
 title(0,-.077f,.044f,"PAGANI",.213f,paper);
 title(0,.122f,.013f,"THE ART OF SPEED",.21f,{0xc4b88e,LABEL});
 m.rect(f(0,.001f,-.051f),f.r*.217f,-f.f*.002f,0xa12717);
 // Separate ink layers just enough to avoid coplanar depth noise.
 for(float s:{-1.f,1.f}){
  auto q=[&](float x,float z,float y=.001f){return f(s*x,y,z);};
  m.quad(q(0,-.038f),q(.049f,-.034f),q(.073f,-.004f),q(0,-.011f),0x897d68);
  m.quad(q(0,-.032f,.0016f),q(.042f,-.029f,.0016f),q(.059f,-.011f,.0016f),q(0,-.015f,.0016f),0x333333);
  m.quad(q(0,-.011f),q(.099f,-.003f),q(.091f,.059f),q(0,.068f),0xccc6af);
  m.quad(q(.023f,.019f,.0016f),q(.087f,.011f,.0016f),q(.081f,.041f,.0016f),q(.012f,.036f,.0016f),0x393631);
  for(float x:{.055f,.074f}){
   m.circle(q(x,.027f,.0022f),f.r*.007f,-f.f*.009f,0xb63520,10);
   m.circle(q(x,.027f,.0028f),f.r*.004f,-f.f*.005f,0x621910,8);
  }
  m.quad(q(0,.041f,.0016f),q(.085f,.049f,.0016f),q(.073f,.069f,.0016f),q(0,.078f,.0016f),0x454239);
  m.rect(q(.078f,.077f,.001f),f.r*.022f,-f.f*.024f,0x0b0b0b);
  for(int k=1;k<=5;++k)m.rect(q(.012f*k,.061f,.0022f),f.r*.003f,-f.f*.016f,0x201e1c);
  for(float z:{.02f,.03f})m.circle(q(.005f,z,.0022f),f.r*.004f,-f.f*.004f,0x181818,7);
 }
}
inline void periodicals(Mesh&m,vec3 p){
 constexpr u32 inks[]={0x6a2317,0xede7d3,0x171719};
 constexpr float heights[]={.039f,.021f,.014f};
 float y=0;
 for(int i=0;i<3;++i){
  float h=heights[i];
  Frame f(p+Y*y+X*(.008f*i),unit(Z+X*(i==0?.09f:i==1?-.115f:.018f)));
  float w=.26f-i*.009f,d=.354f-i*.012f;
  Paint ink(inks[i]);
  m.box(f(0,h*.5f,0),f.r,w-.007f,h-.004f,d-.008f,0xd4cab4);
  m.box(f(-w*.5f+.003f,h*.5f,0),f.r,.006f,h,d,ink);
  for(float z:{.001f,h-.001f})m.box(f(0,z,0),f.r,w,.002f,d,ink);
  if(!i)m.text(f(-w*.5f-.0008f,h*.5f,0),f.f,Y,.022f,"GRAND PRIX",{0xf1dfb3,LABEL},d*.79f);
  if(i==2)cover(m,Frame(f(0,h,0),f.f));
  y+=h;
 }
 contact(m,p,X*.421f,Z*.484f);
}

inline void miniature(Mesh&m,vec3 p){
 // A small die-cast coupe under a removable acrylic cover. All coordinates,
 // including the plaque, are local to the turned presentation base.
 Frame f(p,unit(vec3(-.84f,0,.54f)));
 float w=.168f,d=.354f,h=.126f;
 m.box(f(0,.007f,0),f.r,w+.007f,.014f,d+.007f,black);
 m.box(f(0,.015f,0),f.r,w,.003f,d,{0x3c3936,lacquer,.39f});
 Paint acrylic(0xe4f0ef,glass,.066f);
 for(float s:{-1.f,1.f}){
  m.pane(f(s*w*.5f,.016f+h*.5f,0),f.f*d,Y*h,acrylic);
  m.pane(f(0,.016f+h*.5f,s*d*.5f),f.r*w,Y*h,acrylic);
  for(float t:{-1.f,1.f}){
   vec3 a=f(s*w*.5f,.016f,t*d*.5f);
   rail(m,{a,a+Y*h},.0013f,{0xcdd1ca,GLASS},5);
  }
  rail(m,{f(s*w*.5f,.142f,-d*.5f),f(s*w*.5f,.142f,d*.5f)},.0014f,{0xcdd1ca,GLASS},5);
  rail(m,{f(-w*.5f,.142f,s*d*.5f),f(w*.5f,.142f,s*d*.5f)},.0014f,{0xcdd1ca,GLASS},5);
 }
 m.pane(f(0,.142f,0),f.r*w,-f.f*d,acrylic);
 // (length station, half breadth at the belt, shoulder height, roof height)
 constexpr vec4 body[]={
  {-.148f,.054f,.056f,.062f},{-.138f,.061f,.063f,.066f},
  {-.108f,.064f,.067f,.068f},{-.086f,.064f,.068f,.070f},
  {-.059f,.061f,.065f,.08f},{-.041f,.059f,.064f,.093f},
  {-.028f,.058f,.063f,.096f},{.003f,.058f,.062f,.096f},
  {.018f,.058f,.062f,.092f},{.059f,.061f,.064f,.069f},
  {.077f,.062f,.066f,.065f},{.096f,.062f,.066f,.061f},
  {.119f,.059f,.059f,.056f},{.141f,.054f,.048f,.047f},
  {.149f,.047f,.043f,.044f}
 };
 Paint ivory(0xede9dc,lacquer,.21f),window(0x192129,lacquer,.145f),red(0xb72d18,lacquer,.24f);
 int count=int(std::size(body));
 m.box(f(0,.026f,0),f.r,.098f,.009f,.284f,black);
 for(float s:{-1.f,1.f}){
  auto point=[&](int i,int level){
   auto b=body[i];
   float width[]={.89f,.979f,1,.938f,.703f,.12f,0};
   float height[]={.024f,.034f,b.z-.006f,b.z,b.w-.001f,b.w,b.w};
   return f(b.y*width[level]*s,height[level],b.x);
  };
  for(int j=0;j<count-1;++j)for(int k=0;k<6;++k){
   bool screen=k>=4&&((j>=3&&j<5)||(j>=8&&j<9));
   bool sideWindow=k==3&&j>=4&&j<9;
   Paint enamel=k==0?black:screen||sideWindow?window:k==5?red:ivory;
   m.quad(point(j,k),point(j,k+1),point(j+1,k+1),point(j+1,k),enamel);
  }
  for(int i:{0,count-1}){
   vec3 mid=f(0,.034f,body[i].x);
   m.quad(point(i,0),point(i,1),mid,f(0,.024f,body[i].x),black);
   for(int k=1;k<6;++k)m.tri(mid,point(i,k),point(i,k+1),k==1?black:k==5?red:ivory);
  }
  // Body-coloured A-pillar and mirror catch the overhead panels.
  rail(m,{point(8,4),point(9,3)},.0016f,ivory,5);
  rail(m,{point(6,4),point(6,3)},.0015f,black,5);
  m.box(f(s*.061f,.068f,.038f),f.r,.012f,.004f,.007f,black);
  m.box(f(s*.066f,.071f,.038f),f.r,.011f,.006f,.009f,ivory);
  for(float z:{-.091f,.091f}){
   vec3 a=f(s*.046f,.038f,z),axle=f.r*s;
   m.tube(a,a+axle*.02f,.0215f,.0215f,0x151314,16);
   vec3 hub=a+axle*.0207f;
   m.circle(hub,f.f*.0155f,Y*.0155f,chrome,16);
   m.circle(hub+axle*.0005f,f.f*.013f,Y*.013f,black,16);
   for(int i=0;i<5;++i){
    float angle=2*PI*i/5;
    vec3 spoke=f.f*cos(angle)+Y*sin(angle);
    m.rect(hub+axle*.001f+spoke*.007f,spoke*.014f,cross(spoke,axle)*.0024f,chrome);
   }
   m.circle(hub+axle*.0015f,f.f*.004f,Y*.004f,red,8);
  }
  m.box(f(.037f*s,.049f,-.148f),f.r,.027f,.007f,.003f,0x9c261a);
  m.box(f(.032f*s,.072f,-.134f),f.r,.004f,.013f,.009f,black);
  m.box(f(.036f*s,.039f,.149f),f.r,.018f,.005f,.002f,0xe8e5c4);
  m.box(f(.039f*s,.044f,.148f),f.r,.016f,.003f,.008f,{0x64717c,GLASS});
 }
 m.box(f(0,.079f,-.134f),f.r,.134f,.003f,.017f,black);
 m.box(f(0,.026f,.147f),f.r,.113f,.004f,.014f,black);
 m.rect(f(.072f,.0178f,.054f),f.f*.083f,f.r*.017f,{0xc2a36a,steel,.48f});
 m.text(f(.072f,.019f,.054f),-f.f,-f.r,.013f,"GT  01",{0x201818,LABEL},.07f);
 contact(m,p,f.r*.271f,f.f*.438f);
}

inline void mossBowl(Mesh&m,vec3 p){
 // Oblique rim on the small smoked-glass planter.
 constexpr int sides=14;
 surface(m,sides,5,{0x292925,lacquer,.17f},[&](int i,int j){
  float t=2*PI*i/sides;
  constexpr float radius[]={.024f,.043f,.074f,.067f,.059f};
  constexpr float y[]={0,.012f,.069f,.068f,.04f};
  vec3 q=(X*cos(t)-Z*sin(t))*radius[j];
  float slope=j==0?0.f:j==1?.18f:.46f;
  return Sample{p+q+Y*(y[j]+q.x*slope)};
 },true);
 m.circle(p+Y*.05f,(X+Y*.46f)*.064f,-Z*.064f,0x273112,14);
 for(int i=0;i<20;++i){
  vec3 r=forward(i*2.4f);
  vec3 a=p+r*(.003f*i)+Y*(.054f+.00138f*r.x*i);
  vec3 b=a+Y*(.029f-i*.001f)+r*.021f;
  m.tri(a-rightOf(r)*.011f,a+rightOf(r)*.011f,b,i%2?0x718033:0x455b1e);
 }
 contact(m,p,X*.234f,Z*.188f);
}
inline void placard(Mesh&m,vec3 p){
 Frame f(p,unit(X+.045f*Z));
 vec3 up=unit(Y-f.f*.38f),face=cross(f.r,up);
 vec3 panel=f(0,.022f,0)+up*.059f;
 m.box(f(0,.006f,0),f.r,.102f,.012f,.04f,black);
 rail(m,{f(-.053f,.015f,0),f(.053f,.015f,0)},.01f,black,8);
 m.box3(panel,f.r*.164f,up*.121f,face*.003f,black);
 vec3 ink=panel+face*.0026f;
 m.text(ink+up*.02f,f.r,up,.019f,"MACCHINA",{0xe4ddca,LABEL},.13f);
 m.rect(ink,f.r*.125f,up*.0018f,0xac4931);
 m.text(ink-up*.022f,f.r,up,.012f,"WAN CHAI",{0xddceb0,LABEL});
 contact(m,p,f.r*.208f,f.f*.125f);
}
inline void tables(Mesh&m){
 constexpr float low=.235f,mid=.354f,high=.429f;
 plinth(m,{-.472f,0,-.674f},.466f,.476f,high);
 plinth(m,{.472f,0,-.674f},.466f,.476f,high);
 plinth(m,{0,0,-.433f},.466f,.958f,mid);
 plinth(m,{-.472f,0,.049f},.466f,.958f,low);
 plinth(m,{.472f,0,.049f},.466f,.958f,.303f);
 plinth(m,{0,0,.29f},.466f,.476f,low);
 mossBowl(m,{-.341f,high,-.553f});
 lamp(m,{.322f,high,-.537f});
 miniature(m,{-.031f,mid,-.325f});
 tapers(m,{.146f,mid,-.005f});
 fern(m,{-.166f,low,.244f});
 placard(m,{.337f,.303f,-.076f});
 periodicals(m,{.069f,low,.308f});
}
} // namespace macchina::seating
