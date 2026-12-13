#pragma once
#include "facade_clearance.hpp"
#include "facade_bays.hpp"

namespace frontage {
// Continue a captured flight beyond a row of shallow shop recesses. Keep
// the original single rear quad for the overwhelming majority of walls.
void backing(Mesh& m,vec3 a,vec3 b,vec3 r,float low,float top,Paint finish,bool economy){
 vec3 n=out(r),p=at((a+b)*.5f,low);
 float w=dist(a,b),h=top-low;
 auto entries=transit().landings(p,r,w,h);
 auto wall=[&](float from,float to){
  if(to-from<.002f)return;
  auto c=p+r*((from+to)*.5f)-n*1.73f+Y*h*.5f;
  m.rect(c,r*(to-from),Y*h,{0x4e514c,GLASS});
 };
 float previous=-w*.5f;
 for(auto q:entries){
  wall(previous,q.left);previous=q.right;
  float span=q.right-q.left,run=q.depth-1.73f;
  auto rear=p+r*((q.left+q.right)*.5f)-n*q.depth;
  auto c=rear+n*run*.5f;
  m.rect(at(c,top),r*span,n*run,{0xc7c5b8,SLAB});
  for(float k:{-.5f,.5f})
   m.rect(c+Y*h*.5f+r*(k*span),n*(run*sign(k)),Y*h,finish,{0,0},{run*.33f,h*.34f});
  m.rect(rear+Y*h*.5f,r*span,Y*h,{0x504843,STONE},{0,0},{span*.34f,h*.35f});
  float height=min(2.57f,top-q.landing-.071f);
  if(height<1.34f)continue;
  auto glass=at(rear,q.landing)+n*.023f;
  int panes=clamp(int(round(span/1.26f)),1,10);
  m.rect(glass+Y*height*.5f,r*(span-.083f),Y*height,{0x435865,TOWER},{0,0},{panes,1});
  if(economy||span<.44f)continue;
  auto threshold=glass+n*.315f;
  m.box(threshold-Y*.093f,r,span,.177f,.677f,{0x847d73,STONE});
  m.box(glass+Y*height+n*.105f,r,span,.127f,.27f,{0x454947,METAL});
  m.rect(glass+Y*(height-.069f)+n*.159f,r*span*.834f,n*.106f,{0xfdf6dc,PLAIN,1.29f});
  for(int j=0;j<=panes;j++)
   m.box(glass+r*((float(j)/panes-.5f)*(span-.071f))+Y*height*.5f+n*.04f,r,.062f,height,.096f,chrome);
  m.rect(glass+Y*(height*.477f)+n*.021f,r*(span-.081f),Y*.062f,{0x9ca9a6,GLASS});
 }
 wall(previous,w*.5f);
}
// A bank of small windows next to the entrance of a tenement. The same
// divisions carry the frosted glass, fanlights and occasional vent panel.
void serviceWindows(Mesh& m,vec3 c,vec3 r,float span,float top,vec3 wall,Paint trim,
                    u32 id,bool gate,bool near,bool aged){
 vec3 n=out(r);
 RNG rng(id+171);
 int count=clamp(int(round(span/rng.range(1.09f,1.58f))),1,32);
 int vent=rng.i(count);
 float pitch=(span-.123f)/count;
 Paint iron(rng.yes(.61f)?0x454947:0x50443d,METAL),pvc(rng.yes(.47f)?0xa2947d:0x838981,METAL);
 auto foot=c-Y*1.69f;
 m.rect(foot+Y*.294f-n*.029f,r*span,Y*1.034f,{wall*.82f,aged?FACADE:STONE},{0,0},{span*.32f,.34f});
 m.rect(foot+Y*.107f-n*.017f,r*span,Y*.312f,{wall*.58f,aged?STAINS:TERRAZZO},{0,0},{span*.47f,.163f});
 m.box(c+Y*.851f+n*.094f,r,span+.066f,.094f,.317f,{wall*.93f,CONCRETE});
 bool rail=aged&&!gate&&rng.yes(.68f);
 for(int j=0;j<count;j++){
  RNG pane(id+6337u*(j+1));
  auto b=c+r*((j+.5f-count*.5f)*pitch)+n*.067f;
  bool vented=(count>2&&j==vent)||(gate&&pane.yes(.66f));
  if(vented){
   m.rect(b,r*pitch,Y*1.54f,{pane.yes(.5f)?0x7d8179u:0x959b91u,SHUTTER},{0,0},{pitch*.39f,.68f});
   if(near)for(int k=-4;k<=4;k++)m.rect(b+Y*(.16f*k)+n*.022f,r*pitch,Y*.022f,iron);
  }else{
   bool lit=pane.yes(.245f);
   auto glass=lit?pane.pick(warmGlass):pane.pick(dayGlass);
   inset(m,b,r*pitch,Y*1.54f,glass,vec3(.88f,.92f,.9f),lit?.359f:.071f,pane.yes(.42f));
   if(pane.yes(.48f)){
    float drop=pane.range(.334f,1.07f);
    m.rect(b+Y*(.744f-drop*.5f)+n*.009f,r*pitch,Y*drop,
           {lit?0xb7af95u:0x787c77u,SHUTTER,lit?.29f:.027f},{0,0},{pitch*.21f,drop*.56f});
   }
   if(near){
    m.rect(b+Y*.587f+n*.016f,r*pitch,Y*.356f,{0x56595a,SHUTTER},{0,0},{pitch*.36f,.279f});
    m.rect(b+Y*.407f+n*.023f,r*pitch,Y*.044f,trim);
    if(rail)for(int k=1;k<=5;k++)
     m.rect(b+r*(pitch*(k-3)/6.f)-Y*.171f+n*.088f,r*.022f,Y*1.16f,iron);
   }
  }
  if(j)m.rect(b-r*pitch*.5f+n*.038f,r*.061f,Y*1.571f,trim);
 }
 if(!near)return;
 if(rail)for(float y:{-.739f,-.314f,.39f})m.box(c+Y*y+n*.154f,r,span,.032f,.037f,iron);
 // A shallow hood casts a real contact shadow over the window header.
 float rise=top-c.y;
 if(rise<1.17f)return;
 if(!aged){
  // Jointed stone cladding, a set-back ventilation strip and deep
  // anodised mullions on newer residential podiums.
  float height=rise-.934f;
  auto row=c+Y*(.923f+height*.5f);
  m.rect(row-n*.027f,r*span,Y*height,{wall*.91f,STONE},{0,0},{span*.51f,height*.4f});
  for(int j=0;j<=count;j++){
   auto q=row+r*((j-count*.5f)*pitch);
   m.rect(q-n*.013f,r*.018f,Y*height,iron);
   m.box(q-Y*(.945f+height*.5f)+n*.123f,r,.064f,1.76f,.197f,trim);
  }
  if(height>.76f){
   auto q=row+Y*(height*.19f);
   m.box(q,r,span,.526f,.134f,iron);
   m.rect(q+n*.078f,r*(span-.081f),Y*.478f,{0x343b3c,SHUTTER},{0,0},{span*.34f,.286f});
   for(int k=-2;k<=2;k++)m.rect(q+Y*(k*.081f)+n*.114f,r*span,Y*.023f,trim);
   for(int j=0;j<=count;j+=2)m.box(q+r*(pitch*(j-count*.5f))+n*.084f,r,.052f,.551f,.102f,trim);
  }
  return;
 }
 float pipe=min(rise-.16f,1.682f);
 m.box(c+Y*.902f+n*.231f,r,span+.093f,.021f,.164f,trim);
 m.box(c+Y*pipe+n*.07f,r,span,.061f,.063f,pvc);
 for(int j=0;j<count;j+=4){
  auto q=c+r*(pitch*(j+.5f-count*.5f))+Y*pipe+n*.069f;
  m.box(q-n*.049f,r,.049f,.117f,.184f,iron);
 }
 float x=pitch*(vent+.5f-count*.5f);
 if(count>1&&rise>1.91f){
  auto center=c+r*x+Y*(.857f+rise*.31f)+n*.091f;
  float width=min(pitch*.87f,1.37f);
  m.box(center,r,width,.527f,.252f,iron);
  m.rect(center+n*.132f,r*(width-.043f),Y*.471f,{0x383c3b,SHUTTER},{0,0},{.377f,.32f});
  for(int j=-2;j<=2;j++)m.box(center+n*.166f+Y*(.082f*j),r,width-.061f,.021f,.093f,pvc);
 }
 auto pipeBase=foot+r*(span*.5f-.087f)+n*.198f;
 m.rod(pipeBase-Y*.266f,at(pipeBase,top),.057f,pvc,7);
 for(float y=.447f;y<rise+1.57f;y+=1.36f)
  m.box(pipeBase+Y*y-n*.044f,r,.179f,.073f,.253f,iron);
}
// Glazed security doors in front of lift joinery and stainless post boxes.
void vestibule(Mesh& m,vec3 p,vec3 r,float w,float h,Paint frame,u32 id){
 auto n=out(r);
 vec3 backing=p+Y*1.153f+n*.08f;
 m.rect(backing,r*(w-.144f),Y*2.081f,{0x68675e,STONE,.163f},{0,0},{w*.39f,.86f});
 float span=min(1.45f,w*.494f);
 vec3 door=backing-n*.01f;
 m.box(door,r,span+.14f,2.038f,.077f,dark);
 for(float s:{-.25f,.25f})m.rect(door+r*span*s+n*.051f,r*(span*.5f-.015f),Y*1.972f,{0x94948b,METAL,.11f});
 if(w>3.f){
  auto bank=door-r*(w*.359f)+Y*.111f+n*.049f;
  m.box(bank,r,.721f,1.046f,.064f,frame);
  for(int k=-2;k<=2;k++)for(float s:{-.176f,.176f}){
   auto b=bank+r*s+Y*(k*.204f)+n*.041f;
   m.rect(b,r*.343f,Y*.192f,{0xb7b5a9,METAL,.12f});
   m.rect(b+Y*.039f+n*.008f,r*.242f,Y*.022f,dark);
   m.rect(b-Y*.039f+n*.008f,r*.082f,Y*.03f,0xe5d6b3);
  }
 }
 m.pane(backing+n*.107f,r*(w-.131f),Y*2.031f,{0x465b62,47});
 auto intercom=backing+r*(w*.416f)+Y*.179f+n*.159f;
 m.box(intercom,r,.189f,.39f,.129f,frame);
 m.rect(intercom+n*.071f+Y*.084f,r*.132f,Y*.087f,{0x69a596,PLAIN,.84f});
 for(int j=0;j<4;j++)m.rect(intercom+n*.072f-Y*(.029f+j*.027f),r*.111f,Y*.014f,dark);
 m.box(p+Y*(h-.083f)+n*.372f,r,w*.65f,.033f,.089f,{id%2?0xffe6c6u:0xebf7ffu,PLAIN,1.027f});
}
// The solid return between two intersecting shop recesses is a useful
// service space. Fit surface-mounted conduits and a locked meter cabinet
// only to the non-glazed strip, keeping all hardware close to the wall.
void utilityReturn(Mesh& m,vec3 a,vec3 b,vec3 r,float top,u32 id){
 float w=dist(a,b);if(w<1.17f)return;
 vec3 n=out(r),p=db.floorPoint((a+b)*.5f,.172f);
 float h=top-p.y;
 if(h<2.58f||transit().hit(p,r,w,0,.49f,h))return;
 RNG rng(id+2797);
 float side=rng.yes(.5f)?-1.f:1.f;
 vec3 stack=p+r*side*(w*.342f)+n*.242f;
 Paint pvc(rng.yes(.49f)?0x939287:0xa69b85,METAL),iron(0x454947,METAL);
 m.rod(stack-Y*.216f,stack+Y*h,.055f,pvc,8);
 m.rod(stack-r*side*.124f-Y*.21f,stack-r*side*.124f+Y*h,.027f,iron,6);
 for(float y=.294f;y<h-.17f;y+=1.28f){
  auto q=stack+Y*y;
  m.box(q-r*side*.05f-n*.05f,r,.236f,.066f,.214f,iron);
  m.tube(q+Y*.037f,q+Y*.152f,.069f,.069f,pvc,8,false);
 }
 // Folded steel, shadow gap, vents, inspection glass and meter wheels.
 float width=min(.753f,w*.482f);
 auto box=p-r*side*(w*.106f)+n*.229f+Y*rng.range(1.34f,1.66f);
 m.box(box,r,width,.731f,.246f,iron);
 m.rect(box+n*.127f,r*(width-.037f),Y*.685f,{0xb7b9b1,PLASTER},{0,0},{.41f,.47f});
 m.rect(box+n*.131f+Y*.138f,r*(width*.69f),Y*.182f,0x243133);
 for(int j=0;j<2;j++){
  auto c=box+n*.138f+Y*.14f+r*width*(j?-.162f:.162f);
  m.circle(c,r*.063f,Y*.063f,0xd7d3c1,10);
  m.rect(c+n*.006f,r*.085f,Y*.041f,0x484441);
  m.rect(c+n*.01f,r*.057f,Y*.012f,0xb19c85);
 }
 for(int j=0;j<5;j++)m.rect(box+n*.132f-Y*(.044f+j*.031f),r*width*.71f,Y*.009f,0x484944);
 m.box(box+n*.149f-Y*.251f,r,.083f,.043f,.043f,iron);
 m.rect(box+n*.14f+Y*.281f,r*.219f,Y*.067f,0xddb032);
 for(float s:{-.177f,.177f}){
  auto q=box+r*width*s;
  m.bar(q,q+Y*(top-q.y)-n*.021f,.034f,.035f,pvc);
  m.bar(q,q-Y*.52f,.034f,.034f,iron);
  m.bar(q-Y*.52f,q-Y*.718f-n*.127f,.034f,.034f,iron);
 }
 m.box(p+n*.173f+Y*.126f,r,w*.876f,.437f,.142f,{0x626055,STAINS});
 if(h>3.1f){
  auto c=at(box,top-.592f)-n*.039f;
  m.box(c,r,width+.119f,.521f,.118f,iron);
  m.rect(c+n*.068f,r*(width+.053f),Y*.459f,{0x797970,SHUTTER},{0,0},{.37f,.41f});
  for(int j=-3;j<=3;j++)m.box(c+n*.083f+Y*(.063f*j),r,width+.059f,.018f,.062f,pvc);
 }
}
// A station lane often follows an otherwise blank party wall. Do not
// invent an extra tenant or an exit. Only add shallow service fittings to
// the stretches outside the surveyed landing and the descending flight.
void passage(Mesh& m,vec3 center,vec3 r,float w,float top,vec3 wall,vec3 accent,u32 id){
 auto n=out(r);
 if(!transit().hit(center,r,w,0,9.f,4.2f,true))return;
 int spans=clamp(int(round(w/4.61f)),1,20);
 float pitch=w/spans;
 RNG rng(id+7129);
 Paint enamel(mix(wall,accent,.49f),FACADE);
 Paint trim(0x474543,METAL),pipe(rng.yes(.62f)?0x958876:0xa8a89b,METAL);
 int cabinet=rng.i(spans);
 for(int j=0;j<spans;j++){
  vec3 p=db.floorPoint(center+r*((j+.5f)*pitch-w*.5f),.134f);
  float h=top-p.y;
  if(h<2.61f||h>5.42f||transit().hit(p,r,pitch,-.07f,.229f,h))continue;
  // A glazed tile dado, splash line, expansion joint and clipped conduit.
  m.rect(p+n*.013f+Y*.432f,r*pitch,Y*1.654f,enamel,{0,0},{pitch*.39f,.49f});
  m.rect(p+n*.021f+Y*.049f,r*pitch,Y*.342f,{wall*.58f,STAINS},{0,0},{pitch*.41f,.177f});
  m.box(p+n*.041f+Y*1.273f,r,pitch,.052f,.079f,trim);
  m.rect(p+r*(pitch*.5f-.019f)+n*.023f+Y*h*.5f,r*.034f,Y*h,{wall*.48f,PLASTER});
  m.box(p+n*.077f+Y*(h-.273f),r,pitch,.072f,.095f,pipe);
  for(float x:{-.456f,.456f})m.box(p+n*.073f+Y*(h-.273f)+r*pitch*x,r,.043f,.148f,.137f,trim);
  vec3 riser=p-r*pitch*.397f+n*.094f;
  m.rod(riser-Y*.211f,riser+Y*h,.048f,pipe,7);
  for(float y=.44f;y<h-.08f;y+=1.46f)m.box(riser+Y*y,r,.128f,.063f,.128f,trim);
  if(j==cabinet||j%3==2){
   float width=min(1.71f,pitch*.581f);
   auto v=p+Y*1.394f+n*.046f;
   m.box(v,r,width,1.654f,.093f,trim);
   for(float k:{-.25f,.25f}){
    auto door=v+r*width*k+n*.058f;
    m.rect(door,r*(width*.5f-.033f),Y*1.611f,{0xbdb9aa,PLASTER});
    m.rect(door+Y*.45f+n*.009f,r*width*.397f,Y*.379f,{0x807d72,SHUTTER},{0,0},{.21f,.31f});
    m.box(door-r*width*k*.721f+n*.038f,r,.029f,.254f,.072f,trim);
    m.rect(door-Y*.393f+n*.011f,r*.211f,Y*.1f,0xe3aa38);
   }
  }else{
   float height=min(h-.831f,2.29f);
   auto q=p+n*.053f+Y*height;
   m.box(q,r,pitch*.59f,.722f,.117f,trim);
   m.rect(q+n*.064f,r*pitch*.57f,Y*.65f,{0x5c6363,SHUTTER},{0,0},{pitch*.21f,.5f});
   for(int k=-3;k<=3;k++)m.box(q+n*.084f+Y*(k*.092f),r,pitch*.57f,.024f,.059f,pipe);
   m.box(q+n*.076f,r,.044f,.658f,.108f,pipe);
  }
 }
}
} // namespace frontage
