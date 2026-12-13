#pragma once
#include "macchina_car_geometry.hpp"

namespace macchina::car_detail {

// Section table measured along the backbone. The components after X are
// crown, keel and half-beam. Interpolate between stations with tangents
// shared by neighbouring intervals, including at the short nose radii.
template<size_t N>
inline vec3 station(const vec4 (&table)[N],float x){
 size_t i=0;
 while(i+2<N&&table[i+1].x<x)++i;
 auto a=table[i],b=table[i+1],p=table[i?i-1:i],q=table[i+2<N?i+2:i+1];
 float d=b.x-a.x,t=clamp((x-a.x)/d,0.f,1.f);
 vec4 value=mix(a,b,t*t*(3-2*t))+t*(1-t)*d*((1-t)*(b-p)/(b.x-p.x)-t*(q-a)/(q.x-a.x));
 return {value.y,value.z,value.w};
}
inline vec3 foreSection(float x){
 static constexpr vec4 sections[]={
  {-2.320f,.183f,.162f,.018f},{-2.309f,.195f,.155f,.048f},{-2.278f,.224f,.146f,.078f},
  {-2.216f,.261f,.142f,.098f},{-2.124f,.319f,.145f,.118f},{-1.971f,.408f,.162f,.145f},
  {-1.800f,.497f,.195f,.165f},{-1.639f,.563f,.226f,.178f},{-1.470f,.613f,.236f,.190f},
  {-1.280f,.650f,.210f,.201f},{-1.080f,.682f,.129f,.217f},{-.907f,.696f,.075f,.227f},
  {-.693f,.703f,.064f,.238f},{-.57f,.701f,.064f,.242f},{-.436f,.685f,.064f,.252f}
 };
 return station(sections,x);
}
inline float noseDrop(vec3 section){
 return min(.15f,.46f*(section.x-section.y));
}
inline float crownDrop(float w){
 return 1.f-sqrt(max(0.f,1.f-pow(abs(w),2.6f)));
}
inline float noseHeight(float x,float z){
 vec3 f=foreSection(x);return f.x-noseDrop(f)*crownDrop(z/f.z);
}
inline constexpr int shoulder=15,keel=26;
inline float breadth(int j){
 static constexpr float b[]={0,.09f,.18f,.27f,.36f,.45f,.54f,.63f,.71f,.79f,.856f,.91f,.95f,.978f,.995f,1};
 return b[min(j,shoulder)];
}
inline vec3 forePoint(float x,int j,float s){
 vec3 f=foreSection(x);
 float b=breadth(j),y=f.x-noseDrop(f)*crownDrop(b);
 if(j>shoulder){
  static constexpr vec2 bottom[]={{.999f,.18f},{.997f,.38f},{.993f,.6f},{.988f,.8f},
   {.981f,.91f},{.963f,.958f},{.933f,.984f},{.862f,.997f},{.69f,1},{.4f,1},{0,1}};
  auto q=bottom[j-shoulder-1];b=q.x;y=mix(y,f.y,q.y);
 }
 return {x,y,s*b*f.z};
}
inline float scuttle(int j){return -.594f+.158f*pow(breadth(j),3.25f);}
inline void forebody(Mesh&m,float s){
 // Two raked colour breaks wrap around the shoulders. Both panels evaluate
 // the same station at the join so there is no seam or offset paint layer.
 auto cut=[](int j){
  return -1.020f-.166f*crownDrop(breadth(j))-.274f*clamp((j-15)/4.3f,0.f,1.f);
 };
 auto tail=[](int j){
  return -.622f+.185f*pow(breadth(j),3.f)-.39f*clamp((j-15)/4.3f,0.f,1.f);
 };
 const float x0[]={-2.320f,-2.316f,-2.310f,-2.299f,-2.282f,-2.259f,-2.23f,-2.2f,
   -2.162f,-2.12f,-2.08f,-2.036f,-1.994f,-1.95f,-1.9f,-1.85f,-1.794f,-1.74f,
   -1.69f,-1.64f,-1.59f,-1.54f,-1.49f};
 int count=int(std::size(x0));
 patch(m,count+7,keel,white,[&](int i,int j){
  float x=i<count?x0[i]:mix(x0[count-1],cut(j),float(i-count+1)/8);
  return forePoint(x,j,s);
 });
 patch(m,12,keel,red,[&](int i,int j){
  return forePoint(mix(cut(j),tail(j),i/12.f),j,s);
 });
 patch(m,7,keel,white,[&](int i,int j){
  return forePoint(mix(tail(j),scuttle(j),i/7.f),j,s);
 });
 vector<vec2> cap;
 for(int j=0;j<=keel;j++){
  auto p=forePoint(-2.32f,j,s);
  cap.push_back({p.z,p.y});
 }
 decal(m,plane(-2.32f*X,Z,Y),white,cap);
 // Recessed front bulkhead joint and its quarter-turn fasteners.
 vector<vec3> seam;
 for(int j=0;j<=keel;j++){
  auto q=forePoint(-1.48f,j,s);seam.push_back(q+.0006f*(Y+s*Z));
 }
 hose(m,seam,.0011f,0x646264,5);
 for(float y:{.282f,.499f}){
  vec3 p(-1.456f,y,s*.191f);
  stud(m,p,Z*s,.009f,ink);stud(m,p+s*Z*.001f,Z*s,.0046f,alloy,6);
 }
}

inline vec3 sillPoint(float t,int j,float s){
 vec3 a=forePoint(-.436f,shoulder+j,s);
 float top=.535f+.039f*t+.055f*pow(t,5.f)+.002f*sin(PI*t);
 float h=(a.y-.064f)/(.685f-.15f-.064f);
 float width=.252f+.021f*sin(t*PI*.85f);
 return {mix(-.436f,.159f,t),mix(.064f,top,h),a.z*width/.252f};
}
inline void sill(Mesh&m,float s){
 patch(m,14,keel-shoulder,white,[&](int i,int j){return sillPoint(i/14.f,j,s);});
 vector<vec3> edge;
 for(int j=0;j<=shoulder;j++)edge.push_back(forePoint(scuttle(j),j,s));
 for(int i=1;i<=14;i++)edge.push_back(sillPoint(i/14.f,0,s));
 // Rounded return into the cockpit. The carbon lining is a deep open tub,
 // leaving the bucket, harness and column visible from above.
 int n=int(edge.size())-1;
 auto lip=[&](int i,float t){
  float a=PI*.5f*t;
  vec3 inward=unit(vec3(max(0.f,1.f-i/15.f),0,-s*min(1.f,i/12.f)));
  return edge[i]+inward*.042f*(1.f-cos(a))+Y*(.013f*sin(a));
 };
 patch(m,n,5,white,[&](int i,int j){return lip(i,j/5.f);});
 patch(m,n,3,carbon(0x19191b),[&](int i,int j){
  vec3 p=lip(i,1);
  return mix(p,vec3(p.x+.034f,.114f,p.z*.747f),j/3.f);
 });
 vector<vec3> bead;
 for(int i=0;i<=n;i++)bead.push_back(lip(i,1));
 hose(m,bead,.0053f,rubber(0x171719),6);
}

inline vec3 engineSection(float x){
 static constexpr vec4 sections[]={
  {.05f,1.015f,.074f,.228f},{.164f,1.037f,.087f,.216f},{.198f,1.051f,.096f,.203f},
  {.251f,1.054f,.099f,.197f},{.356f,1.045f,.097f,.188f},{.526f,1.012f,.094f,.175f},
  {.729f,.961f,.088f,.169f},{.932f,.884f,.078f,.16f},{1.115f,.807f,.072f,.154f},
  {1.302f,.718f,.062f,.146f},{1.494f,.623f,.056f,.137f},{1.624f,.553f,.049f,.13f},
  {1.734f,.495f,.045f,.123f},{1.874f,.447f,.042f,.119f}
 };
 return station(sections,x);
}
inline float engineWidth(float x,float y){
 vec3 f=engineSection(x);
 float crown=clamp(1.f-(f.x-y)/.107f,0.f,1.f);
 float flare=clamp((.699f-y)/.259f,0.f,1.f);
 return f.y*sqrt(max(0.f,1.f-crown*crown))+(f.z-f.y)*flare*flare+
        .013f*smoothstep(.04f,.32f,f.x-y);
}
inline float intakeX(float y){return .069f+.095f*smoothstep(.51f,.886f,y);}
inline vec3 coverPoint(float x,int j,float s){
 float h=engineSection(x).x;
 float y=j<=9?h-.107f*(1.f-cos(j*PI/18.f)):mix(h-.107f,.299f,(j-9)/20.f);
 x-=(.164f-intakeX(y))*(1.f-smoothstep(.164f,.364f,x));
 return {x,y,j==0?0.f:s*engineWidth(x,y)};
}
inline void engineCover(Mesh&m,float s){
 const float xs[]={.164f,.174f,.187f,.204f,.228f,.259f,.297f,.34f,.394f,.452f,.52f,
  .59f,.659f,.729f,.798f,.866f,.933f,1.f,1.063f,1.125f,1.19f,1.25f,1.31f,
  1.37f,1.43f,1.49f,1.55f,1.61f,1.666f,1.726f,1.792f,1.874f};
 patch(m,27,29,white,[&](int i,int j){return coverPoint(xs[i],j,s);});
 patch(m,4,29,red,[&](int i,int j){return coverPoint(xs[i+27],j,s);});
 // A rolled, hollow intake leading to a recessed black duct.
 vector<vec3> rim;
 for(int j=0;j<=9;j++)rim.push_back(coverPoint(.164f,j,s));
 rim.push_back({.164f,.883f,s*engineWidth(.164f,.883f)});
 rim.push_back({.164f,.875f,s*.073f});
 rim.push_back({.164f,.875f,0});
 int end=int(rim.size())-1;
 auto inlet=[&](int i,float t){
  vec3 p=rim[i];return vec3(p.x-.006f*sin(t*PI),.948f+(p.y-.948f)*(1.f-.129f*t),p.z*(1.f-.118f*t));
 };
 patch(m,end,4,white,[&](int i,int j){return inlet(i,j*.25f);});
 patch(m,end,2,carbon(0x16161b),[&](int i,int j){
  return inlet(i,1)+X*(.061f*j);
 });
 vector<vec2> outline;
 for(int i=0;i<=end;i++){
  auto p=inlet(i,1);outline.push_back({p.z,p.y});
 }
 decal(m,plane(.286f*X,Z,Y),0x09090b,outline);
 patch(m,6,16,white,[&](int i,int j){
  float y=mix(.322f,.882f,j/16.f),x=intakeX(y);
  return vec3(x-.004f*(1.f-sq(i/6.f)),y,s*engineWidth(x,y)*i/6.f);
 });
 vector<vec3> joint;
 for(int k=0;k<16;k++){
  float t=k/15.f,x=.356f+.476f*t,y=mix(engineSection(.356f).x-.005f,.494f,t);
  vec3 p{x,y,s*(engineWidth(x,y)+.00085f)};
  joint.push_back(p);
  if(k%3==2)stud(m,p+Z*s*.0012f,Z*s,.0048f,steel,7);
 }
 hose(m,joint,.0009f,0x777677,5);
}

// The broad shoulder over each radiator curves back into the much narrower
// tail. At the livery break the top line sweeps rearwards along the deck,
// while the lower line meets the floor ahead of the rear tire.
struct PodStation {float x,w,inside,bottom,height;};
inline constexpr PodStation pods[]={
 {-.073f,.441f,-.084f,-.066f,.488f},{-.059f,.465f,-.066f,-.051f,.496f},
 {-.036f,.498f,-.04f,-.029f,.502f},{.002f,.541f,.006f,.01f,.508f},
 {.046f,.586f,.064f,.053f,.511f},{.109f,.633f,.134f,.112f,.512f},
 {.188f,.665f,.202f,.186f,.511f},{.244f,.677f,.282f,.237f,.509f},
 {.32f,.682f,.39f,.312f,.507f},{.42f,.685f,.535f,.389f,.505f},
 {.535f,.687f,.755f,.457f,.502f},{.644f,.687f,1.014f,.52f,.499f},
 {.757f,.684f,1.296f,.588f,.495f},{.865f,.675f,1.55f,.644f,.49f},
 {.909f,.656f,1.566f,.725f,.488f},{.974f,.607f,1.586f,.811f,.486f},
 {1.066f,.537f,1.608f,.915f,.482f},{1.162f,.47f,1.633f,1.026f,.476f},
 {1.258f,.398f,1.66f,1.15f,.467f},{1.356f,.331f,1.689f,1.277f,.454f},
 {1.46f,.272f,1.724f,1.396f,.437f},{1.568f,.229f,1.759f,1.518f,.416f},
 {1.67f,.196f,1.791f,1.642f,.393f},{1.802f,.17f,1.825f,1.797f,.364f}
};
inline vec3 podPoint(int i,int j,float s){
 auto a=pods[i];
 float w=a.w,h=a.height;
 if(j<=10){
  float t=j/10.f;
  return {mix(a.inside,a.x,pow(t,.83f)),h+.033f*sq(1-t),s*mix(.235f-.142f*smoothstep(.15f,.288f,a.inside),w-.043f,t)};
 }
 if(j<=16){
  float angle=(j-10)*PI/12;
  return {a.x,h-.043f*(1-cos(angle)),s*(w-.043f*(1-sin(angle)))};
 }
 if(j<=23){
  float t=(j-16)/7.f;
  return {mix(a.x,a.bottom,t),mix(h-.043f,.113f,t),s*(w-.011f*t*t)};
 }
 float a0=(j-23)*PI/8;
 return {a.bottom,.113f-.031f*sin(a0),s*(w-.011f-.031f*(1-cos(a0)))};
}
inline void radiator(Mesh&m,float s){
 patch(m,13,27,white,[&](int i,int j){return podPoint(i,j,s);});
 patch(m,10,27,red,[&](int i,int j){return podPoint(i+13,j,s);});
 // Return the white lip into the radiator throat, including the sill
 // and floor edges. The outer contour alone would leave a triangular gap.
 auto inlet=[=](int j,float w){
  vec3 p=podPoint(0,min(j%29,27),s);
  if(j==28)p.z=.235f*s;
  return mix(p,vec3(-.052f,.288f,s*.298f),w);
 };
 patch(m,29,3,white,[&](int j,int i){return inlet(j,.053f*i);},true);
 patch(m,29,1,carbon(0x19191a),[&](int j,int i){return inlet(j,.159f)+X*(.087f*i);},true);
 vector<vec2> boundary;
 for(int j=0;j<29;j++){
  vec3 p=inlet(j,.159f);boundary.push_back({p.z,p.y});
 }
 decal(m,plane(.035f*X,Z,Y),0x0d0e10,boundary);
 for(int j=0;j<12;j++)
  m.block({.028f,.142f+j*.026f,s*.321f},.011f,.005f,.14f,carbon(0x302e2e));
 for(float z:{.265f,.363f})m.block({-.012f,.29f,s*z},.096f,.32f,.009f,carbon());
}
} // namespace macchina::car_detail
