#pragma once
#include "macchina_seating_shapes.hpp"

namespace macchina::seating {

// A folded leather sling wraps the two rails. The unsupported centre hangs
// lower and bows away from the sitter. The two hems pull it taut again.
inline void sling(Mesh&m,const Frame&f,bool back){
 constexpr float run[]={0,.012f,.026f,.22f,.51f,.79f,.974f,.988f,1};
 u32 first=m.v.size();
 surface(m,24,9,{back?0x292424u:0x252324u,hide,.54f},[&](int i,int j){
  float t=run[j],x,n;
  if(i<=8|| (i>=12&&i<=20)){
   x=(i<=8?i-4:16-i)*.056f;
   n=i<=8?1.f:-1.f;
  }else{
   float a=PI*.25f*(i%12-8);
   x=(.224f+.015f*sin(a))*(i<12?1.f:-1.f);
   n=cos(a)*(i<12?1.f:-1.f);
  }
  float stretch=max(0.f,1-sq(x/.224f));
  float hem=(j==1||j==7)?1.f:0.f;
  float load=sin(t*PI)*stretch;
  float lift=n*(.014f+hem*.0016f);
  float crease=.0023f*stretch*sin(x*26+2*t)*sin(t*PI);
  float y,z;
  if(back){
   y=.553f+.209f*t-.004f*stretch;
   z=-.244f-.053f*t-.031f*stretch-.009f*load+lift+crease;
  }else{
   z=.196f-.38f*t-.005f*stretch;
   y=.447f-.009f*t-.012f*stretch-.011f*load+lift+crease;
  }
  return Sample{f(x,y,z),(.91f+.08f*n-.10f*load)*(1-.24f*hem)};
 },true);
 for(u32 edge:{first,first+24*8}){
  auto point=[&](int i){return m.v[edge+(i+24)%24].pos;};
  Paint seam(0x171415,hide,.5f);
  m.tri(point(22),point(23),point(21),seam);
  m.tri(point(10),point(11),point(9),seam);
  for(int i=-1;i<9;++i)m.quad(point(i),point(i+1),point(19-i),point(20-i),seam);
 }
}
inline void diningChair(Mesh&m,vec3 p,vec3 facing){
 Frame f(p,facing);
 vector<Bend> profile;
 for(float s:{-1.f,1.f}){
  float x=s*.224f;
  vector<Bend> half={
   {f(s*.108f,.802f,-.33f)},
   {f(x,.802f,-.308f),.044f},
   {f(x,.436f,-.218f),.051f},
   {f(x,.448f,.233f),.061f},
   {f(x,.016f,.251f),.062f},
   {f(x,.016f,-.277f),.066f}};
  if(s>0)std::reverse(half.begin(),half.end());
  profile.insert(profile.end(),half.begin(),half.end());
  for(float z:{-.18f,.15f}){
   m.box(f(x,.006f,z),f.r,.026f,.012f,.061f,0x211c19);
   contact(m,f(x,0,z),f.r*.123f,f.f*.183f);
  }
 }
 std::rotate(profile.begin(),profile.begin()+profile.size()/2,profile.end());
 profile.insert(profile.begin(),{f(0,.016f,-.277f)});
 profile.push_back({f(0,.016f,-.277f)});
 bent(m,profile,.0115f,chrome,4,8);
 sling(m,f,false);
 sling(m,f,true);
 contact(m,f(0,0,0),f.r*.77f,f.f*.711f,0x504139);
}

// Cross foot with stamped steel bevel, round post and concealed fixing collar.
inline void pedestal(Mesh&m){
 for(vec3 axis:{X,Z}){
  vec3 v=out(axis);
  float span=axis==X?.628f:.564f;
  for(float s:{-1.f,1.f}){
   vec3 end=axis*(s*span*.5f);
   auto corner=[&](float a,float b){return end+axis*(s*a)+v*b;};
   vec3 a=corner(-.015f,-.055f),b=corner(.0f,-.040f),c=corner(0,.04f),d=corner(-.015f,.055f);
   vec3 lip=Y*.008f,top=Y*.016f;
   vec3 e=corner(-.018f,-.05f),g=corner(-.018f,.05f),h=corner(-.006f,-.038f),k=corner(-.006f,.038f);
   vec3 lo=-v*.055f,hi=-lo;
   vec3 q=-v*.05f+top,w=v*.05f+top;
   if(axis==Z){lo+=axis*(s*.055f);hi+=axis*(s*.055f);q+=axis*(s*.05f);w+=axis*(s*.05f);}
   vec3 bottom[]={lo,a,b,c,d,hi},upper[]={q,e+top,h+top,k+top,g+top,w};
   for(int i=0;i<5;i++){
    m.quad(bottom[i],bottom[i+1],bottom[i+1]+lip,bottom[i]+lip,black);
    m.quad(bottom[i]+lip,bottom[i+1]+lip,upper[i+1],upper[i],chrome);
   }
   m.quad(q,e+top,g+top,w,chrome);
   m.quad(e+top,h+top,k+top,g+top,chrome);
   contact(m,end*.56f,axis*(span*.75f),v*.258f,0x342820);
  }
 }
 lathe(m,Y*.016f,{{0,.052f},{.005f,.052f},{.013f,.038f},{.019f,.031f},{.657f,.031f},{.674f,.047f},{.681f,.049f}},chrome,20,false);
 m.block(Y*.706f,.302f,.023f,.279f,{0x484441,steel,.47f});
}

inline void tableTop(Mesh&m){
 // Thin radiused walnut slab with a small top roundover and undercut.
 const Paint wood(0x713925,walnut,.38f);
 vec2 profile[]={{.717f,.006f},{.722f,.001f},{.741f,0},{.744f,.002f}};
 vec3 p[16][4];
 for(int i=0;i<16;++i){
  float angle=(i/4+(i%4)/3.f)*PI*.5f;
  vec3 n=cos(angle)*X-sin(angle)*Z;
  vec3 corner=(i/4==0||i/4==3?.397f:-.397f)*X+(i/4<2?-.327f:.327f)*Z;
  for(int j=0;j<4;++j)p[i][j]=corner+Y*profile[j].x+n*(.023f-profile[j].y);
 }
 for(int i=0;i<16;++i){
  int next=(i+1)%16;
  for(int j=0;j<3;++j)
   m.quad(p[i][j],p[next][j],p[next][j+1],p[i][j+1],shade(wood,j==0?.69f:j==1?.91f:1.04f));
  m.tri(Y*.744f,p[i][3],p[next][3],wood);
  m.tri(Y*.717f,p[next][0],p[i][0],shade(wood,.63f));
 }
}

inline void tumbler(Mesh&m,vec3 p,float level){
 // A gently flared wall, with a thicker foot than the rolled drinking lip.
 // An odd number of chords per semicircle keeps their endpoints on the rim.
 constexpr int n=18;
 float water=.0295f+(level-.009f)*.05f;
 for(int i=0;i<n;++i){
  float a=2*PI*i/n,b=2*PI*(i+1)/n;
  vec3 r=cos(a)*X-sin(a)*Z,s=cos(b)*X-sin(b)*Z;
  auto band=[&](float y0,float y1,float r0,float r1,Paint c){
   vec3 o=p+Y*y0+r*r0,w=(s-r)*r0,h=Y*(y1-y0)+r*(r1-r0);
   m.pane(o+(w+h)*.5f,w,h,c);
   // Extend the top corner opposite o to form a trapezoid.
   m.v[m.v.size()-2].pos=p+Y*y1+s*r1;
  };
  band(.006f,.086f,.032f,.036f,{0xe9f4f3,glass,.063f});
  band(.009f,level,.0295f,water,{0xabc4bd,glass,.044f});
 }
 // Fill the foot and water surface with chord strips in the transparent pass.
 auto disk=[&](float height,float radius,Paint c){
  for(int i=0;i<n/2-1;++i){
   float a=PI*(2*i+1)/n,b=PI*(2*i+3)/n;
   float x=radius*sin(a),u=radius*sin(b),z=radius*cos(a),v=radius*cos(b);
   vec3 q=p+Y*height;
   m.pane(q+Z*((z+v)*.5f),X*(2*x),Z*(v-z),c);
   m.v[m.v.size()-2].pos=q+X*u+Z*v;
   m.v.back().pos=q-X*u+Z*v;
  }
 };
 disk(.006f,.032f,{0xb6c1bd,glass,.116f});
 disk(level,water,{0xf6ebd9,glass,.11f});
 lathe(m,p,{{0,.029f},{.002f,.0315f},{.006f,.032f}},Paint(0xb6b1aa,GLASS),n,false);
 lathe(m,p,{{.086f,.036f},{.0875f,.035f},{.086f,.034f}},Paint(0xe4e3de,GLASS),n,false);
 lathe(m,p,{{level-.0007f,water},{level+.0004f,water+.0007f}},Paint(0xe6ded0,GLASS),n,false);
 contact(m,p,X*.114f,Z*.11f);
}
inline void placeSetting(Mesh&m){
 vec3 tray(.255f,.744f,-.19f);
 Paint wood(0x64371e,walnut,.47f);
 m.block(tray+Y*.006f,.24f,.012f,.152f,wood);
 for(float s:{-1.f,1.f}){
  m.block(tray+Y*.02f+Z*(s*.072f),.24f,.024f,.008f,wood);
  m.block(tray+Y*.02f+X*(s*.116f),.008f,.024f,.136f,wood);
  tumbler(m,tray+X*(s*.054f-.05f)+Z*(.184f+s*.017f),s>0?.057f:.045f);
 }
 contact(m,tray,X*.31f,Z*.269f);
 // A small foil-stamped coaster beside the two tumblers.
 Frame coaster({-.208f,.744f,-.113f},unit(Z+.11f*X));
 m.box(coaster(0,.0018f,0),coaster.r,.095f,.0036f,.095f,{0x3f3029,hide,.58f});
 for(float x:{-.031f,.031f}){
  m.rect(coaster(x,.0042f,0),coaster.r*.0016f,-coaster.f*.069f,0xa37e57);
 }
 m.text(coaster(0,.0044f,0),coaster.r,-coaster.f,.025f,"04",{0xc7a779,LABEL},.046f);
 contact(m,coaster.p,coaster.r*.148f,coaster.f*.141f);
 Frame stand({-.289f,.744f,.152f},unit(Z-.24f*X));
 m.box(stand(0,.006f,0),stand.r,.072f,.012f,.044f,chrome);
 m.box(stand(0,.016f,0),stand.r,.041f,.017f,.012f,black);
 vec3 up=unit(Y-stand.f*.37f),face=cross(stand.r,up);
 vec3 p=stand(0,.019f,0)+up*.044f;
 m.box3(p,stand.r*.148f,up*.088f,face*.003f,0xf3ebd7);
 for(float s:{-1.f,1.f}){
  vec3 r=stand.r*s,front=p+face*(s*.0025f);
  m.text(front+up*.017f,r,up,.017f,"MACCHINA",{0x39271f,LABEL},.12f);
  m.rect(front,r*.112f,up*.0018f,0xa1462c);
  m.text(front-up*.017f,r,up,.012f,"COFFEE",{0x513b33,LABEL});
 }
 contact(m,stand.p,stand.r*.19f,stand.f*.129f);
}
} // namespace macchina::seating
