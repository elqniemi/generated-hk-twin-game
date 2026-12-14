#pragma once
#include "hillside.hpp"

namespace hillside {
constexpr float walkHalf=.431f;
inline const Machine* underfoot(vec3 p,float limit=.203f){
 if(!nearby(p))return nullptr;
 for(auto&m:line().machines){
  float s=m.along(p);
  if(s<0||s>m.run||abs(m.side(p))>walkHalf+.001f)continue;
  if(abs(p.y-m.level(s))<limit)return &m;
 }
 return nullptr;
}
inline bool inMachinery(vec3 p){
 if(!nearby(p))return false;
 for(auto&m:line().machines){
  float s=m.along(p);
  if(s<-.43f||s>m.run+.43f||abs(m.side(p))>.994f)continue;
  float y=m.level(s);
  if(p.y<y+1.23f&&p.y>y-2.37f)return true;
 }
 return false;
}
struct Ride {
 double time=0,station=0;
 int number=0;
 float lateral=0;
 vec3 previous{};
 // A standing rider is attached to the step in local coordinates.
 // Incrementing the world position each frame would shed millimetres
 // on every tick at these grid coordinates, eventually losing a step.
 void carry(vec3&p,int mode,float dt,bool grounded){
  time+=dt;
  auto*m=mode==-3&&grounded?underfoot(p):nullptr;
  if(!m||m->sign()==0){number=0;return;}
  if(number!=m->number||p!=previous){
   station=m->along(p);lateral=m->side(p);number=m->number;
  }
  station+=double(m->speed)*m->sign()*dt;
  // Deposit the standing rider just past the exit comb. The next
  // machine must be boarded on foot, including after a reversal.
  if(station<=0||station>=m->run){
   float s=station<=0?min(-.002f,float(station)):max(m->run+.002f,float(station));
   p=m->point(s,lateral);number=0;return;
  }
  p=previous=m->tread(float(station),time,lateral);
 }
 // Test the actual moving surface before the generic bridge matcher.
 // Never pick it up through the glass guard or from a street below.
 int support(vec3 p,vec3 q,int mode,float&y)const{
  if((mode!=-1&&mode!=-3)||!nearby(q))return 0;
  for(auto&m:line().machines){
   float s=m.along(q),x=m.side(q);
   if(s<0||s>m.run||abs(x)>.86f)continue;
   float surface=m.height(s,time);
   if(p.y>surface+.39f||p.y<surface-.39f)continue;
   if(abs(x)>walkHalf||abs(m.side(p))>walkHalf+.013f)return -1;
   if(mode==-1&&s>.22f&&s<m.run-.22f)return -1;
   y=surface;return 1;
  }
  return 0;
 }
 // Shoulder room for passing on the left. The gentle lead-in begins
 // before contact and works in either direction of travel.
 void pass(vec3 p,vec3&q)const{
  if(!nearby(q))return;
  auto*m=underfoot(p);if(!m||!m->sign())return;
  float s=m->along(q),x=m->side(q)*m->sign();
  if(s<0||s>m->run||abs(x)>walkHalf+.018f)return;
  m->riders(time,[&](float at,float,u32){
   float gap=abs(s-at);
   if(gap>1.63f)return;
   float limit=mix(-.29f,walkHalf,smoothstep(.48f,1.63f,gap));
   if(x>limit)q-=m->r*float(m->sign())*min(x-limit,dist(p,q)*1.12f);
  });
 }
};
}
