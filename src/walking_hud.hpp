#pragma once
#include "walking_cue.hpp"

// A compact counterpart of the street guidance card. Keep the centre free
// for the doorway, platform screen doors and actual scene signage.
inline void walkingCard(Canvas&c,const WalkingCue&cue,const Path&path,bool camcorder){
 using W=WalkingCue;
 float x=c.w-303,y=camcorder?105:24;
 u32 color=cue.lift()?amber:mint;
 c.round(x,y,279,77,10,0x081924,.925f);
 c.round(x+12,y+12,51,53,8,cue.lift()?0x463825:0x163b42);
 vec2 p{x+37.5f,y+38};
 auto arrow=[&](vec2 center,vec2 d,float length){
  auto tip=center+d*length,side=vec2(-d.y,d.x);
  c.line(center-d*length,tip,3.8f,color);
  for(float r:{-1.f,1.f})c.line(tip+d,tip-d*7.7f+side*r*7.7f,3.4f,color);
 };
 if(cue.lift()){
  c.round(p.x-15,p.y-17,30,34,4,color);
  c.round(p.x-12,p.y-14,24,28,2,0x463825);
  arrow(p,vec2(0,cue.kind==W::LiftUp?-1:1),8.8f);
 }else if(cue.kind==W::Rise||cue.kind==W::Descend){
  float sign=cue.kind==W::Rise?1.f:-1.f;
  auto pos=p+vec2(-15,7*sign);
  for(int j=0;j<3;j++){
   c.line(pos,pos+vec2(10.2f,0),3.1f,color);pos.x+=9.5f;
   c.line(pos,pos+vec2(0,-6.5f*sign),3.1f,color);pos.y-=6.5f*sign;
  }
  c.line(pos,pos+vec2(5.5f,0),3.1f,color);
  arrow(p+vec2(-3,-8*sign),normalize(vec2(1,-.69f*sign)),10);
 }else if(cue.kind==W::Left||cue.kind==W::Right){
  float d=cue.kind==W::Left?-1.f:1.f;
  c.line(p+vec2(-10*d,15),p+vec2(-10*d,-7.2f),3.8f,mint);
  arrow(p+vec2(2*d,-6),vec2(d,0),12.8f);
 }else if(cue.kind==W::Finish)CityMap::beacon(c,p+vec2(0,14),10.7f,mint);
 else if(cue.kind==W::Back)arrow(p,{0,1},14);
 else{
  c.dot(p,17,0x0d2931);c.mark(p,13.2f,color,cue.bearing);
 }
 c.text(x+76,y+26,17.2f,cue.title(),paper,189);
 auto metres=wayfinding::distanceText(cue.remaining);
 float size=width(metres)*14.4f;
 c.text(x+76,y+51,14.4f,path.goal,color,180-size);
 c.text(x+265,y+51,14.4f,metres,paper,size+2,1);
}
