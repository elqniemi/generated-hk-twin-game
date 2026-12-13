#pragma once
#include "macchina_seating_shapes.hpp"

namespace macchina::seating {
constexpr float rugHeight=.012f;

// The panel is held fast at the welt. Folds fan in from the seams, with a
// shorter crimp on one side of each crease and a slack centre under load.
inline float gathers(float u,float v,float phase){
 float f=0,d=max(0.f,1-abs(v)),taper=bell(d*1.39f);
 for(int k=-2;k<=2;++k){
  float a=k*1.93f+phase;
  float x=.347f*k+.098f*sin(a);
  float line=x*(1-.46f*d)+.14f*sin(a*3+v)*d+.018f*sin(8*v+a);
  float q=(u-line)/(.051f+d*.067f);
  f+=(.63f*bell(q-1.42f)-bell(q))*(.71f+.29f*sin(a+v*5))*taper;
 }
 return f;
}

inline void leatherCushion(Mesh&m,vec3 p,vec3 r,vec3 up,float w,float h,bool back,float phase){
 vec3 n=unit(cross(r,up));
 Paint leather(0x343334,hide,back?.73f:.705f);
 const int nx=back?24:28,ny=back?13:19;
 auto panel=[&](int i,int j){
  float u=i*2.f/nx-1,v=j*2.f/ny-1;
  // Slip the leather diagonally over the foam. The seams stay fixed while
  // the ridges run along curved rows, even at grazing angles.
  float a=u+(1-u*u)*(.161f*v+.088f*sin(phase+2.7f*v));
  float b=v-(1-v*v)*(.241f*u+.133f*sin(phase+2.43f*u));
  float corner=sq(sq(sq(a*b)));
  float edge=(1-a*a)*(1-b*b);
  float folds=.74f*gathers(u,v,phase)+1.16f*gathers(v,u,phase+3.1f);
  float diagonal=u-.18f*v+.33f*sin(phase)+.031f*sin(v*4+phase);
  folds+=.61f*edge*(bell((diagonal-.19f)*6.f)-bell(diagonal*8.f));
  if(!back){
   // A diagonal draw across the middle of the hide where it has stretched.
   float line=v+.21f+.134f*sin(phase);
   float weight=.43f+.57f*bell((u+.32f*cos(phase))*1.56f);
   folds+=1.01f*weight*(bell((line+.17f)*5.5f)-bell(line*8.6f))*sqrt(max(edge,0.f));
  }
  float stretch=.52f+.48f*sin(phase+u*7-v*3);
  float d=.032f+(back?.052f:.043f)*sqrt(max(edge,0.f))
             -(back?.019f:.032f)*bell((a+.13f*sin(phase))*2.4f)*bell((b-.12f)*2.1f)
             +(.003f+.018f*smoothstep(.0f,.26f,edge))*folds
             +.006f*stretch*sin(7*u+v*4+phase)-.006f*corner;
  float x=(.5f*w-.013f-.018f*corner)*a;
  float y=(.5f*h-.013f-.018f*corner)*b;
  return Sample{p+r*x+up*y+n*d,.91f+.08f*stretch+.19f*folds-.09f*corner};
 };
 auto grid=surface(m,nx+1,ny+1,leather,panel);
 // Roll the selvedge over the dark piping and under the foam. Reuse
 // the perimeter samples, including the small offsets from the gathers.
 int rim=2*(nx+ny);
 u32 ring=m.v.size();
 surface(m,rim,7,leather,[&](int i,int j){
  int x=i<nx?i:i<nx+ny?nx:i<2*nx+ny?2*nx+ny-i:0;
  int y=i<nx?0:i<nx+ny?i-nx:i<2*nx+ny?ny:rim-i;
  auto edge=grid[y*(nx+1)+x];
  vec3 radial=edge.p-p;
  float z=dot(radial,n);
  radial-=n*z;
  const float offset[]={0,.005f,.007f,.006f,.013f,.009f,-.012f};
  const float height[]={z,z+.002f,z-.001f,z-.005f,.001f,-.03f,-.045f};
  const float tone[]={.77f,1.08f,.88f,.53f,.82f,.66f,.55f};
  vec3 expand=radial+offset[j]*(r*dot(radial,r)*2.f/w+up*dot(radial,up)*2.f/h);
  return Sample{p+expand+n*height[j],tone[j]*edge.tone};
 },true);
 for(int i=0;i<rim;i++){
  u32 a=ring+6*rim+i,b=ring+6*rim+(i+1)%rim;
  m.tri(p-n*.047f,m.v[b].pos,m.v[a].pos,shade(leather,.56f));
 }
}

inline void bench(Mesh&m){
 Frame f({-1.55f,0,-.08f},X);
 vec3 seat=unit(-f.f-Y*.09f),back=unit(Y-f.f*.247f);
 // A shallow sling sits on each of the three coupled chrome frames.
 for(int i=-1;i<=1;++i){
  float x=.766f*i;
  vec3 a=f(x,.335f,0),b=f(x,.551f,-.365f);
  leatherCushion(m,a,f.r,seat,.762f,.816f,false,i*2.7f+.67f);
  leatherCushion(m,b,f.r,back,.762f,.471f,true,i*2.3f+2.86f);
  m.box3(a-unit(cross(f.r,seat))*.051f,f.r*.739f,seat*.769f,unit(cross(f.r,seat))*.017f,black);
  vec3 rear=unit(cross(back,f.r));
  m.box3(b+rear*.052f,f.r*.715f,back*.398f,rear*.016f,black);
  // Slotted tabs on the two uprights retain the upholstered back.
  for(float s:{-1.f,1.f})for(float y:{-.139f,.139f}){
   vec3 tab=b+rear*.062f+back*y+f.r*(s*.348f);
   m.box3(tab,f.r*.059f,back*.025f,rear*.007f,{0x555250,steel,.48f});
   vec3 screw=tab+rear*.0042f-f.r*(s*.012f);
   m.circle(screw,-f.r*.007f,back*.007f,chrome,8);
   m.rect(screw+rear*.0006f,-f.r*.008f,back*.0017f,black);
  }
  contact(m,f(.661f*i,rugHeight,0),f.r*1.26f,f.f*1.01f,0x42322b);
 }
 for(int i=0;i<4;i++){
  float x=(i-1.5f)*.766f;
  bent(m,{{f(x,rugHeight,.427f)},{f(x,.312f,.391f),.026f},{f(x,.24f,-.329f),.051f},
          {f(x,rugHeight,-.39f)}},.011f,chrome,4,8);
  if(i==1||i==2)
   bent(m,{{f(x,.24f,-.268f)},{f(x,.237f,-.34f),.046f},{f(x,.751f,-.473f)}},.0095f,chrome,3,7);
  for(float z:{.427f,-.39f}){
   auto p=f(x,rugHeight,z);
   m.tube(p,p+Y*.017f,.0135f,.012f,black,7,false);
   contact(m,p,X*.137f,Z*.123f);
  }
 }
 for(int i=-1;i<=1;++i){
  auto p=f(i*.766f,.312f,.391f);
  rail(m,{p-f.r*.375f,p+f.r*.375f},.013f,chrome,9);
  for(float s:{-1.f,1.f}){
   auto join=p+f.r*(s*.375f);
   rail(m,{join,join+f.r*(s*.008f)},.011f,black,8);
  }
 }
 vec3 p=f(0,.241f,-.33f);
 rail(m,{p-f.r*1.15f,p+f.r*1.15f},.0115f,chrome,9);
 // One bent rail runs over the top of all three backs.
 constexpr float end=1.149f;
 bent(m,{{f(-end,.24f,-.268f)},{f(-end,.237f,-.34f),.046f},{f(-end,.751f,-.473f),.032f},
         {f(end,.751f,-.473f),.032f},{f(end,.237f,-.34f),.046f},{f(end,.24f,-.268f)}},.0105f,chrome,3,8);
}

inline void quilt(Mesh&m,const Frame&f,float phase){
 // Section through the rolled front, seat hollow, lumbar tuck, three padded
 // back channels and the outside of the chair, in (forward, height, tone).
 constexpr vec3 section[]={
  {.319f,.192f,.62f},{.408f,.25f,.76f},{.45f,.306f,.94f},{.456f,.346f,1},
  {.436f,.377f,1.1f},{.393f,.39f,1.13f},{.32f,.391f,1.09f},{.198f,.37f,1.02f},
  {.043f,.338f,.89f},{-.086f,.323f,.86f},{-.165f,.325f,.81f},
  {-.204f,.344f,.72f},{-.234f,.35f,.48f},{-.211f,.366f,.76f},
  {-.205f,.394f,.94f},{-.21f,.425f,1.02f},{-.238f,.456f,.88f},
  {-.267f,.467f,.56f},{-.243f,.48f,.89f},{-.246f,.521f,1.04f},
  {-.256f,.557f,1.01f},{-.278f,.58f,.92f},{-.305f,.586f,.53f},
  {-.286f,.60f,.91f},{-.288f,.638f,1.08f},{-.302f,.679f,1.11f},
  {-.328f,.711f,1.04f},{-.382f,.726f,.93f},{-.437f,.714f,.84f},
  {-.458f,.686f,.79f},{-.451f,.61f,.8f},{-.391f,.385f,.7f},
  {-.33f,.222f,.59f},{-.281f,.18f,.54f},{.015f,.158f,.51f}
 };
 constexpr int count=int(std::size(section));
 constexpr int cols=24;
 float profile[]={-.015f,.001f,.009f,.012f,.008f,.002f};
 float spacing[]={0,.068f,.228f,.5f,.77f,.937f};
 u32 start=m.v.size();
 surface(m,cols+1,count,{0x554918,cloth,.81f},[&](int i,int j){
  float u=(i/6+spacing[i%6])*.5f-1;
  auto s=section[j];
  vec3 t=section[(j+1)%count]-section[(j+count-1)%count];
  vec3 normal=unit(f.f*t.y-Y*t.x);
  float exposed=smoothstep(.15f,.34f,s.y);
  float seat=1-smoothstep(10.f,14.f,float(j));
  float d=profile[i%6]*seat*.78f+.004f*sin(phase+u*6+s.x*6)*exposed;
  float fold=gathers(u,(s.y-.534f)*4.7f,phase)+sin(j*3.1f+u*19)*sq(sq(u))*.66f;
  float facing=j<28?1.f:0.f;
  float gather=.0043f*sin(phase+u*21+s.x*9)*sin(j*3.71f+7*u);
  fold*=1-.56f*smoothstep(.86f,1.f,abs(u));
  d+=(.012f*fold+gather+(.023f*seat+.008f)*sq(sq(u)))*exposed*facing;
  d-=.012f*sq(sq(u))*smoothstep(.59f,.71f,s.y);
  float width=.326f+.036f*exposed+.017f*smoothstep(.55f,.71f,s.y);
  float x=u*width+.01f*(1-u*u)*sin(s.x*11+phase+u*7);
  float pinch=(i%6==0?.23f:0.f)*seat;
  return Sample{f(x,s.y-.024f*seat,s.x)+normal*d,
   s.z*(1-pinch-.25f*sq(sq(u))+.151f*fold*facing)};
 },false,true);
 // Close each side from the inside bend so its fan follows the L.
 for(int i:{0,cols}){
  auto atRow=[&](int j){return m.v[start+i+(j%count)*(cols+1)].pos;};
  for(int j=0;j<count;++j){
   if(j==12||j==11)continue;
   m.tri(atRow(12),atRow(j),atRow(j+1),{0x473d16,cloth,.8f});
  }
 }
}

inline void wing(Mesh&m,const Frame&f,float side,float phase){
 // Each wing is a sloping, splayed bolster with a rolled upper edge. Its
 // five stitched panels pinch at the joins and crumple towards the seat.
 // (height fraction, thickness fraction, light/dark edge binding)
 constexpr vec3 shape[]={
  {0,-.17f,.48f},{.025f,.46f,.68f},{.13f,.87f,.82f},{.31f,1,.91f},
  {.59f,1,1},{.8f,.96f,1},{.95f,.81f,1},{.99f,.52f,1.06f},
  {1,0,1.13f},{.985f,-.5f,1},{.93f,-.83f,1.02f},{.79f,-1,1.02f},
  {.69f,-1,1},{.61f,-1,.994f},{.54f,-1,.98f},{.48f,-1,.96f},
  {.427f,-1,.91f},{.35f,-1,.72f},
  {.25f,-.99f,.56f},{.11f,-.85f,.54f},{.037f,-.64f,.48f}
 };
 constexpr int rings=37,sides=int(std::size(shape));
 float spacing[]={0,.075f,.26f,.51f,.79f,.933f};
 float channel[]={-.014f,.001f,.009f,.013f,.009f,.001f};
 u32 start=m.v.size();
 surface(m,rings,sides,{0x534917,cloth,.8f},[&](int i,int j){
  int panel=clamp(i-3,0,30);
  float t=(panel/6+spacing[panel%6])*.2f;
  float cap=float(max(0,abs(18-i)-15));
  float h=shape[j].x,depth=shape[j].y,tone=shape[j].z;
  float low=.147f+.064f*sq(1-t)+.014f*t;
  float high=.52f+.231f*t-.017f*sin(PI*t);
  float height=mix(low,high,h)+(.5f-h)*(.006f*cap*cap);
  float gather=.007f*sin(phase+h*14+t*38)+.005f*sin(phase+t*18-h*21);
  float ripple=gather*bell((h-.4f)*5);
  float nearSeam=abs(spacing[panel%6]-.5f)*2;
  float crimp=depth<0?sin(phase+h*43+nearSeam*5+t*8)*nearSeam*bell((h-.53f)*4.5f):0;
  ripple+=.008f*crimp;
  float z=mix(.397f-.058f*sq(1-h),-.394f,t)+(.5f-t)*2*(.044f*h+.022f*cap-.0023f*cap*cap)+.005f*sq(h)
         +.007f*sin(phase+h*4+t*26);
  float pinch=channel[panel%6]*(.18f+.82f*smoothstep(.26f,.66f,h))*max(0.f,1-.5f*cap);
  float thick=.064f+pinch-.0052f*cap*cap+ripple*(1-cap/3);
  float x=.298f+.125f*h+.026f*sin(t*PI)*h+.025f*(1-t)*h;
  x+=depth*thick+.012f*sin(PI*h)+.008f*sin(phase+t*7)*h;
  x-=.045f*smoothstep(.74f,1.f,t)*h;
  z+=.007f*sin(phase+t*18+h*4.6f)*sin(h*PI);
  height+=pinch*h*.46f+.006f*sin(t*8+phase)*h;
  return Sample{f(side*x,height,z),tone*(.9f+pinch*7.7f+ripple*5-.058f*cap+.048f*h+.127f*crimp)};
 },false,true);
 for(int i:{0,rings-1}){
  vec3 center{};
  for(int j=0;j<sides;++j)center+=m.v[start+i+j*rings].pos;
  center=center/float(sides)+f.f*(i==0?.003f:-.003f);
  for(int j=0;j<sides;++j)
   m.tri(center,m.v[start+i+j*rings].pos,m.v[start+i+((j+1)%sides)*rings].pos,{0x514316,cloth,.83f});
 }
}

inline void armchair(Mesh&m,vec3 p,vec3 facing,float phase){
 Frame f(p,unit(facing));
 quilt(m,f,phase);
 for(float s:{-1.f,1.f}){
  wing(m,f,s,phase+2.7f*s);
  for(float z:{-.26f,.268f}){
   auto base=f(s*.258f,rugHeight,z);
   lathe(m,base,{{0,.063f},{.009f,.07f},{.186f,.071f}},Paint(0x1e1713,lacquer,.55f),12,false);
   contact(m,base,X*.31f,Z*.31f);
  }
 }
 contact(m,f(0,rugHeight,0),X*1.10f,Z*1.22f,0x382a22);
 contact(m,f(0,rugHeight,.13f),X*1.25f,Z*1.05f,0x382a22);
}

// Rounded square sections through the ottoman's outer roll and inset pad.
// Equally spaced vertices on the straights keep the corners circular.
inline vec2 ottomanSection(int i,float half,float radius){
 int corner=i/8,k=i%8;
 float angle=(corner+min(4,k)*.25f)*PI*.5f;
 vec2 extent(half-radius,.927f*(half-radius));
 vec2 p=extent*vec2(corner==0||corner==3?1:-1,corner<2?-1:1);
 if(k>4){
  float t=1-(k-4)*.5f;
  if(corner%2)p.y*=t;else p.x*=t;
 }
 return p+vec2(cos(angle),-.927f*sin(angle))*radius;
}
inline void ottoman(Mesh&m,float side){
 Frame f({side*.342f,0,1.038f+side*.009f},unit(vec3(.045f*side,0,1)));
 // Half-width, height, corner radius, local fabric tint.
 constexpr vec4 profile[]={
  {.23f,.025f,.075f,.57f},{.261f,.035f,.09f,.69f},{.279f,.073f,.108f,.79f},
  {.303f,.187f,.125f,.91f},{.316f,.278f,.136f,.96f},{.316f,.341f,.133f,.98f},
  {.312f,.371f,.13f,1},{.298f,.394f,.118f,1.08f},{.272f,.405f,.108f,1.13f},
  {.246f,.4f,.095f,1.04f},{.225f,.386f,.078f,.89f},{.214f,.36f,.076f,.64f},
  {.211f,.337f,.074f,.47f},{.206f,.344f,.076f,.44f},{.205f,.374f,.074f,.82f},
  {.199f,.395f,.07f,.93f},{.183f,.406f,.069f,1.02f},{.141f,.413f,.054f,1.04f},
  {.096f,.415f,.042f,1.05f},{.049f,.412f,.024f,1}
 };
 int rings=int(std::size(profile));
 Paint fabric(side>0?0xbd5618u:0xc65a19u,cloth,.75f);
 u32 start=m.v.size();
 surface(m,32,rings,fabric,[&](int i,int j){
  vec4 q=profile[j];
  vec2 p=ottomanSection(i,q.x,q.z);
  float crease=.0018f*sin(i*3.1f+j*.7f+side)*bell((j-10)*.24f);
  float gather=.003f*sin(i*.57f+side)*min(1.f,q.x*7)+crease;
  return Sample{f(p.x,q.y+gather,p.y),q.w-.04f*abs(sin(i*1.21f+side))};
 },true);
 // Join the pad at a single smooth crown so its centre has no radial facets.
 u32 top=m.v.size(),base=top+1;
 m.vertex(f(0,.411f,0),Y,{.5f,.5f},fabric);
 m.vertex(f(0,.025f,0),-Y,{.5f,.5f},shade(fabric,.47f));
 for(int i=0;i<32;++i){
  u32 a=start+i,b=start+(i+1)%32,offset=32*(rings-1);
  m.idx.insert(m.idx.end(),{top,a+offset,b+offset,base,b,a});
 }
 m.box(f(0,.024f,0),f.r,.397f,.024f,.361f,black);
 contact(m,f(0,rugHeight,-.041f),f.r*.88f,f.f*.699f);
 contact(m,f(0,rugHeight,-.027f),f.r*.718f,f.f*.666f);
}

inline void rug(Mesh&m){
 constexpr float half=2.08f,depth=1.38f;
 m.block(Y*.005f,2*half,.01f,2*depth,{0x8c7661,cloth,.93f});
 auto patch=[&](float x,float z,float w,float d,u32 color){
  m.rect({x,rugHeight,z},X*w,-Z*d,{color,cloth,.92f});
 };
 // Alternating weft rows with slight variations in dye. Their edges meet
 // on one plane to keep the weave stable from a low camera angle.
 constexpr int rows=360;
 for(int j=0;j<rows;++j){
  float step=2.31f/rows;
  float dye=(j%2?.94f:1.06f)+.018f*sin(7.43f*j);
  m.rect({0,rugHeight,-1.2f+(j+.5f)*step},X*4.12f,-Z*step,{rgb(0xb6a48b)*dye,cloth,.92f});
 }
 for(float s:{-1.f,1.f}){
  patch(s*2.07f,0,.02f,2*depth,0xa18a70);
  patch(0,s*1.37f,4.12f,.02f,0xab947a);
 }
 // Short woven borders visible from the bar and on the approach from dining.
 constexpr u32 checks[]={0x322c2c,0xe2d2b9,0x96643d,0xcbbb9e,0x39312f,0xdac6a0};
 for(int i=0;i<18;++i){
  float w=4.12f/18,x=(i-8.5f)*w;
  patch(x,-1.28f,w,.16f,i%2?0xc8b395:0xd6c2a0);
  if(i%3==0){
   for(int j=0;j<20;++j)patch(x,1.11f+.0125f*(j+.5f),w,.0125f,j%2?0x665243:0xd9c8a9);
  }else patch(x,1.235f,w,.25f,checks[(i+i/3)%6]);
 }
}
} // namespace macchina::seating
