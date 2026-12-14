#pragma once
#include "mesh.hpp"

namespace frontage {
// The sill can be viewed almost edge-on from the street. Fold a narrow
// flashing over its nose, with a second, recessed strip for the drip groove.
inline void drip(Mesh&m,vec3 p,vec3 r,float width,vec3 tint){
 auto n=out(r);
 m.rect(p+Y*.018f,r*width,Y*.036f,{tint,METAL});
 m.rect(p-n*.029f,r*width,n*.058f,{tint*.51f,METAL});
 m.rect(p-n*.071f+Y*.002f,r*width,n*.023f,0x353934);
}

// Flat grilles, angled drying cages and welded return panels. The two
// short folds are modelled separately and catch highlights at grazing angles.
inline void grille(Mesh&m,vec3 sill,vec3 r,float width,float height,
                   float free,u32 id,Paint frame){
 RNG rng(id^0x219e7127u);
 int type=rng.i(4);
 float reach=min(free-.04f,type==0?.247f:rng.range(.346f,.553f));
 if(reach<.226f||width<.76f||height<.57f)return;
 auto n=out(r);
 auto centre=sill+Y*.041f;
 float h=height-.068f;
 float foot=type<=1?reach:max(.213f,reach-.168f);
 float knee=type==2?h*.214f:h*.348f;
 bool bright=rng.yes(.32f);
 Paint iron=bright?Paint(0x94a29d,METAL):rng.yes(.58f)?frame:Paint(0x33403f,METAL);
 // Rails stay inside the fitted depth. Their end returns meet the sill
 // and the upper cross-member, beside the sliding sash.
 for(float y:{0.f,h}){
  float extent=y>0?reach:foot;
  auto rail=centre+n*extent+Y*y;
  m.box(rail,r,width,.037f,.034f,iron);
  for(float sign:{-1.f,1.f})
   m.box(rail+r*((width-.033f)*.5f*sign)-n*((extent-.101f)*.5f),
         r,.033f,.037f,extent-.101f,iron);
 }
 int bars=clamp(int(width/rng.range(.142f,.21f)),5,21);
 bool pair=type==1&&width>1.84f;
 for(int k=0;k<=bars;k++){
  auto p=centre+r*((width-.029f)*(float(k)/bars-.5f));
  auto a=p+n*foot,b=p+n*reach+Y*knee,c=p+n*reach+Y*h;
  auto thick=r*(k==0||k==bars?.029f:.017f);
  if(type>=2){
   m.rect((a+b)*.5f,thick,b-a,iron);
   a=b;
  }
  m.rect((a+c)*.5f,thick,c-a,iron);
  if(pair&&k%2==0&&k<bars-1)m.rect((a+c)*.5f+r*.053f,r*.013f,c-a,iron);
 }
 if(type){
  float y=type==1?.558f*h:knee;
  m.rect(centre+n*(reach+.012f)+Y*y,r*width,Y*.022f,iron);
  if(type==3)m.rect(centre+n*(reach+.012f)+Y*(h-.127f),r*width,Y*.016f,iron);
 }
 if(reach>.341f){
  for(float sign:{-1.f,1.f}){
   auto p=centre+r*(width*.498f*sign)+n*((.114f+foot)*.5f);
   m.rect(p+Y*h*.5f,n*.019f,Y*h,iron);
   m.rect(p+Y*(h*.583f),n*(foot-.116f),Y*.022f,iron);
  }
 }
}

// Condensate drops from the compressor to a pitched return on the wall.
// Keep the lowest elbow above the shop's illuminated fascia.
inline void condensate(Mesh&m,vec3 unit,vec3 r,float width,float above,bool high){
 if(above<.493f)return;
 auto n=out(r);
 float bottom=min(above-.092f,width*.407f+.12f);
 auto outlet=unit+r*(width*.43f)+n*.218f-Y*(width*.28f);
 auto bend=unit+r*(width*.488f)+n*.154f-Y*bottom;
 auto wall=bend-n*(high?.31f:.197f);
 Paint pvc(0x99978c,METAL);
 m.bar(outlet,bend,.024f,.024f,pvc);
 m.bar(bend,wall,.026f,.027f,pvc);
 m.box(wall+n*.017f,r,.062f,.069f,.031f,{0x626963,METAL});
}
}
