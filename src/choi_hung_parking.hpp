#pragma once
#include "choi_hung_plan.hpp"
#include "facade_utility.hpp"
#include "mobility.hpp"

namespace choi_hung {
// Two parking decks behind the existing ventilation slots. The public
// paths cross the roof and the outside pavement, never the parking bays.
inline void parking(Groups&groups,int quality){
 const Paint spandrel(0x9caeb2,CONCRETE),frame(0xb7c2c1,CONCRETE),seam(0x505e61,METAL);
 const Paint conduit(0x873e31,METAL),cap(0x899796,METAL),soffit(0x657277,PLASTER,.052f);
 constexpr float ceiling=-.285f,step=2.58f,pitch=4.74f;
 auto toe=[&](vec3 p,float w,vec3 r){
  float y=level-7.98f;
  for(float t=-w*.5f;t<w*.5f+2.f;t+=2.f)y=min(y,db.ground(p+r*min(t,w*.5f))-.39f);
  return y-level;
 };
 for(float s:{-1.f,1.f}){
  auto&frameMesh=groups.get(point(0,-3,s*22.93f),24);
  auto band=[&](float x,float a,float b,float z,float w,float d,Paint mat){
   frameMesh.box(point(x,.5f*(a+b),s*z),right,w,b-a,d,mat);
  };
  float bottom=toe(point(0,0,s*23.42f),68.12f,right);
  band(0,bottom,-4.34f,23.52f,68.12f,.416f,spandrel);
  band(0,-3.02f,-1.76f,23.52f,68.12f,.416f,spandrel);
  band(0,ceiling-2*step,ceiling,16.98f,67.48f,.205f,soffit);
  for(float sill:{-1.76f,-4.34f}){
   band(0,sill-.067f,sill+.017f,23.524f,68.16f,.459f,cap);
   band(0,sill-.263f,sill-.192f,23.74f,68.1f,.027f,{0xe2dbbe,PLASTER});
  }
  band(0,-5.623f,-5.526f,23.74f,68.1f,.028f,seam);
  for(int j=-7;j<=7;j++){
   float x=pitch*j;
   band(x,-5.507f,ceiling,23.557f,.457f,.447f,frame);
   if(j%3==0){
    auto a=point(x,bottom,23.747f*s),b=point(x,ceiling,23.747f*s);
    frameMesh.rod(a,b,.055f,cap,7);
    for(float y=-.74f;y>bottom+.4f;y-=1.79f)band(x,y,y+.059f,23.749f,.159f,.135f,seam);
   }
   for(float h:{-2.44f,-5.02f}){
    auto c=point(x,h,23.789f*s);
    frameMesh.rect(c,right*.28f,Y*.18f,{0x40525e,PLATE});
    frameMesh.text(c+back*(.007f*s),right*s,Y,.112f,(h< -3?"1":"2")+to_string(18+j),
                   {0xeae3bc,LABEL,.076f},.273f);
   }
  }
  // The old end panels were coplanar over a metre of height. Use one
  // continuous return, then fit expansion joints, lettering and grilles.
  vec3 wall=point(42.54f*s,0,0);
  auto&end=groups.get(wall,24);
  float low=toe(wall,40.34f,back);
  end.box(point(42.32f*s,(low+ceiling)*.5f,0),back,40.32f,ceiling-low,.44f,spandrel);
  vec3 axis=-s*back;
  frontage::Service panels(end,wall,axis);
  for(int j=-4;j<=4;j++){
   float x=j*4.43f;
   panels.box(x,(low+ceiling)*.5f,.014f,.037f,ceiling-low,.037f,seam);
   if(quality)panels.vent(x,-1.63f,.056f,3.719f,.971f,vec3(.497f,.573f,.596f),quality>1);
  }
  panels.box(0,-2.588f,.042f,40.306f,.136f,.106f,frame);
  panels.box(0,-2.749f,.02f,40.306f,.099f,.058f,{0x537a84,PLASTER});
  panels.box(1.946f,-3.86f,.038f,4.876f,1.08f,.106f,{0x283e51,METAL});
  end.sign(panels.at(1.946f,-3.86f,.095f),axis,4.619f,.842f,
           "彩虹邨停車場|CHOI HUNG CAR PARK",0xebe4cd,.193f);
  vec3 door=db.floorPoint(panels.at(-6.19f,0,0),.148f);
  if(wall.y-door.y>5.38f&&frontage::Projection(door,axis,2.1f,2.539f,.214f).fit(garage)>.186f)
   frontage::Service(end,door,axis).door(0,1.729f,2.953f,garage,quality>1,false);
  for(int row=0;row<2;row++){
   float top=ceiling-step*row,deck=top-2.388f;
   band(0,top-step,deck,20.22f,67.542f,6.392f,soffit);
   band(0,deck+.592f,deck+1.031f,17.093f,67.43f,.035f,
        {row?0x618e94u:0xbb8950u,PLASTER,.141f});
   for(float e:{-1.f,1.f})band(e*33.547f,deck,top,20.163f,.277f,6.347f,soffit);
   if(quality)for(float t:{21.15f,21.384f}){
    auto a=point(-33.68f,top-.119f,s*t),b=point(33.68f,top-.119f,s*t);
    frameMesh.rod(a,b,.049f,conduit,6);
   }
   for(int j=-7;j<7;j++){
    float x=(j+.5f)*pitch;
    auto&bay=groups.get(point(x,deck,20*s),17.f);
    u32 id=hash32(garage+19301*row+(j+7)*12653+(s<0?3153:0));
    RNG rng(id);
    if((j+row)%2==0){
     auto p=point(x,top-.167f,22.129f*s);
     bool cool=id%5>0;
     bay.box(p,right,1.534f,.079f,.208f,cap);
     bay.box(p-Y*.058f,right,1.417f,.053f,.167f,
             {cool?0xe7f7ffu:0xffe6c6u,PLAIN,1.611f});
     if(quality&&j%3!=0)bay.light(p-Y*.171f,cool?vec3(.62f,.72f,.81f):vec3(.792f,.67f,.533f),4.975f);
    }
    if(!quality)continue;
    for(float side:{-1.f,1.f}){
     if(!rng.yes(.614f))continue;
     auto p=point(x+side*1.168f,deck,rng.range(19.986f,20.485f)*s);
     vec3 along=back*(rng.yes(.69f)?-s:s);
     // The low road LOD supplies the same roof lines as street traffic.
     // Parked vehicles have their lamps off and no simulation entries.
     auto first=bay.v.size();
     mobility::roadAtTravel(bay,p,along,0,rng.next(),56,0,0);
     for(auto i=first;i<bay.v.size();i++)bay.v[i].emit=0;
    }
   }
  }
 }
}
} // namespace choi_hung
