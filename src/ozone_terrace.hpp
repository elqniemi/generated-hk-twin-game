#pragma once
#include "ozone_drinks.hpp"

namespace ozone::design {
// At the two chamfers the angled face of each counter folds back to a
// smaller plinth. The narrow counter shelf is cantilevered off the inside
// of the windbreak. The central 12 m view remains a full-height window.
inline void skyCounter(Mesh&m,int i,int quality){
 auto q=railCounter(i);
 Bench b(m,xyz(q.p),xyz(q.tangent()));
 b.box(0,.073f,.21f,2.978f,.14f,.243f,bronze);
 b.box(0,.109f,.331f,2.922f,.021f,.02f,{0xfec78f,PLAIN,1.58f});
 for(int j=0;j<7;j++){
  float t=float(j)/7.f,u=float(j+1)/7.f;
  auto edge=[&](float v,int level){
   return level==0?b.at((v-.5f)*2.946f,.132f,.286f):
         level==1?b.at((v-.5f)*3.131f,.51f+.173f*sin(14.381f*v),.397f+.026f*cos(17.314f*v)):
                  b.at((v-.5f)*3.279f,1.073f,.446f);
  };
  for(int h:{0,1}){
   auto l=edge(t,h),r=edge(u,h),a=edge(t,h+1),d=edge(u,h+1);
   float lift=h?.471f:.626f;
   m.tri(l,r,d,{0xa2b4ee,Onyx,lift-.167f});
   m.tri(l,d,a,{0xc7d4ff,Onyx,lift});
  }
 }
 for(float side:{-1.f,1.f}){
  b.box(side*1.606f,.629f,.209f,.051f,.849f,.351f,bronze);
  b.box(side*1.639f,.666f,.231f,.018f,.827f,.401f,{0x91aefb,Onyx,.588f});
  b.box(side*1.543f,.123f,.277f,.101f,.167f,.149f,gold);
 }
 b.box(0,1.068f,.237f,3.349f,.078f,.463f,{0xd9e8ff,Crystal,.28f});
 b.box(0,1.047f,.478f,3.363f,.036f,.026f,gold);
 b.box(0,1.105f,.125f,3.33f,.027f,.037f,{0xffdfa7,PLAIN,1.042f});
 for(float x:{-.478f,.478f}){
  auto p=b.at(x,1.11f,.292f);
  m.circle(p,X*.082f,Z*.082f,bronze,14);
  tumbler(m,p+Y*.002f,(i+(x>0))%3,quality,false);
 }
 votive(m,b.at(0,1.108f,.215f),quality);
 if(i%2==0)bottle(m,b.at(-1.269f,1.11f,.196f),5884u+i,quality,true);
 m.light(b.at(0,.513f,.748f),{.314f,.383f,.854f},3.131f);
 m.light(b.at(0,1.298f,.589f),{.471f,.302f,.168f},1.881f);
}
// Metalwork returns over the gallery at the height of the surveyed ICC
// crown, framing a strip of sky. Open bays stay clear of all three exits.
inline void crown(Mesh&m){
 Bench b(m,{0,0,front},X);
 Paint shell{0x625967,METAL},edge{0x382e35,METAL},opal{0xa4a8cc,Onyx,.195f};
 b.box(0,5.549f,-.328f,2*width,2.933f,.784f,shell);
 b.box(0,5.467f,.102f,2*width,2.664f,.077f,{0x252033,Crystal});
 for(int i=0;i<42;i++){
  float x=2*width*((i+.5f)/42.f-.5f);
  b.box(x,5.601f,.158f,.031f,2.929f,.067f,steel);
 }
 for(int i:{-1,0,1}){
  float x=i*10.912f;
  b.box(x,4.608f,.366f,10.529f,.346f,.734f,shell);
  b.box(x,4.459f,.671f,10.541f,.043f,.214f,{0x747bfe,PLAIN,1.671f});
 }
 // Suspended fins and the blue soffit channel over the dry part of
 // the terrace leave an opening between the frame and the windscreen.
 b.box(0,7.011f,.766f,2*width,.357f,1.848f,edge);
 b.box(0,6.767f,1.633f,2*width,.27f,.198f,opal);
 for(float s:{-1.f,1.f}){
  float x=8.513f*s;
  b.box(x,5.562f,1.229f,6.849f,.389f,2.556f,shell);
  b.box(x,5.391f,1.239f,6.736f,.067f,2.509f,opal);
  b.box(x,5.391f,2.446f,6.761f,.039f,.186f,{0x6e8eff,PLAIN,1.866f});
  for(float u:{5.61f,8.48f,11.38f}){
   b.box(u*s,6.364f,2.102f,.38f,1.417f,4.134f,shell);
   b.box(u*s,5.724f,2.112f,.31f,.204f,4.176f,opal);
   b.box(u*s,5.628f,2.111f,.132f,.031f,4.103f,{0x7d8afc,PLAIN,1.39f});
   m.light(b.at(u*s,3.216f,2.291f),{.128f,.201f,.696f},4.113f);
  }
  b.box(8.484f*s,6.071f,4.277f,6.741f,.889f,.35f,shell);
  b.box(8.484f*s,5.611f,4.211f,6.704f,.074f,.31f,opal);
  b.box(8.484f*s,5.593f,4.372f,6.698f,.032f,.037f,{0x567afe,PLAIN,1.731f});
  b.box(14.932f*s,4.661f,1.049f,3.683f,.427f,2.286f,shell);
  b.box(14.937f*s,4.469f,2.071f,3.672f,.073f,.168f,{0xeecf9e,PLAIN,1.381f});
 }
 b.box(0,5.719f,.182f,8.68f,1.768f,.139f,{0x211d2b,Mirror});
 b.label(0,5.837f,.273f,6.334f,.792f,"O Z O N E",0xf4eee9,1.313f);
 b.label(0,5.208f,.272f,4.963f,.183f,"H O N G   K O N G    /    1 1 8",0xe4c49a,.857f);
}
// Plaque ranges are rounded horizontal distances to landmark mesh centres.
// Reading from the corner, east is on the left when facing the harbour.
inline void plaque(Mesh&m,float x,const string&title,const string&place){
 vec3 p{x,.827f,rim-.124f},r=-X,u=unit(Y+Z*.498f),n=cross(r,u);
 m.box3(p,r*1.549f,u*.273f,n*.037f,bronze);
 m.rect(p+n*.02f,r*1.514f,u*.238f,{0x272327,METAL});
 m.text(p+n*.024f+u*.046f,r,u,.084f,title,{0xf7deaf,LABEL,.7f},1.376f);
 m.text(p+n*.024f-u*.058f,r,u,.066f,place,{0xd6c6b7,LABEL,.6f},1.385f);
 for(float side:{-1.f,1.f})m.rod(p+r*(side*.563f),p+r*(side*.563f)+Z*.134f,.014f,steel,6);
}
inline void terraceDetails(Mesh&m){
 crown(m);
 plaque(m,-4.431f,"TWO IFC   /   1.97 km","中環   國際金融中心二期");
 plaque(m,4.431f,"HKCEC   /   2.57 km","灣仔   香港會議展覽中心");
}
} // namespace ozone::design
