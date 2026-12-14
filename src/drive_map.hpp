#pragma once
// Draw the selected itinerary as a ribbon with direction chevrons. This is
// independent of active guidance until the player starts the drive.
namespace motortrip{
inline void overlay(Canvas&c,const chart::Projection&v,int id,float now){
 auto&b=bore(id);
 for(int pass:{0,1}){
  vec2 a=v(b.sections.front().p);
  for(auto&sec:b.sections){
   vec2 p=v(sec.p);if(distance(p,a)<1.f)continue;
   if(v.hits(p,a,8)){
    c.line(a,p,pass?5.25f:9.f,pass?0xffab5au:0x091722u);
    c.dot(p,pass?2.65f:4.5f,pass?0xffab5au:0x091722u);
   }
   a=p;
  }
 }
 float interval=max(11.f,68.f/v.zoom);
 for(float s=fmod(now*18.f,68.f)/v.zoom;s<b.length;s+=interval){
  auto q=b.sample(s).p;
  if(v.inside(v(q),8))c.mark(v(q),6.2f,paper,yawOf(b.direction(s)));
 }
 auto at=v(b.sample(finish(id)).p);
 if(v.inside(at,12)){
  c.dot(at,11,ink);c.dot(at,8,mint);c.dot(at,4,ink);
  float span=min(206.f,width(choices.at(id).to)*16.f+28.f);
  c.round(at.x-span*.5f,at.y+16,span,29,6,0x0b1821,.96f);
  c.center(at.x,at.y+30,15.8f,choices.at(id).to,mint,span-14);
 }
}
}
