#pragma once
#include "ozone_guest.hpp"
#include "ozone_bar.hpp"
#include "citizens.hpp"
#include "pose_chain.hpp"

namespace ozone {
// The shoulders retain the character's idle weight shift. The wrists
// solve to the shaker at rest, the rim during a pour and the control
// surface at the DJ desk. Both rigs and props use the same local axes.
struct Attendant {
 Cycle::Pose pose;
 vec3 prop{},tilt{},glass{};
 float show=0;
 Attendant(const Cycle&rig,bool female,float phase,float service,float walking,bool dj):
   pose(Cycle::sample(rig.motion[Cycle::Idle],phase*.164f)){
  using namespace anatomy;
  float active=smoothstep(1.33f,1.72f,service)-smoothstep(3.45f,3.925f,service);
  float prepare=smoothstep(1.382f,1.74f,service)-smoothstep(2.247f,2.573f,service);
  float pour=smoothstep(2.245f,2.628f,service)-smoothstep(2.83f,3.108f,service);
  float push=smoothstep(2.958f,3.402f,service);
  float idle=sin(phase*1.52f),shake=sin(phase*20.27f)*prepare;
  if(walking>.001f){
   auto step=Cycle::sample(rig.motion[Cycle::Walk],phase*.973f);
   for(int j:{0,9,10,11,16,17,18})pose[j]+=(step[j]-pose[j])*walking;
  }
  float bend=dj?.147f+.033f*idle:.113f+.061f*idle+.112f*active+.171f*push*active;
  vec3 waist=pose[0]*vec4(0,female?.856f:.935f,.01f,1);
  pivot(pose[1],waist,mat3(rotate(mat4(1),.5f*bend,X)));
  for(int j:{2,3,4})pivot(pose[j],waist,mat3(rotate(mat4(1),bend,X)));
  vec3 neck=pose[4]*vec4(0,female?1.463f:1.55f,.015f,1);
  auto look=rotate(rotate(mat4(1),.226f*cos(phase*.74f)*(1.f-active),Y),.132f-.24f*push*active,X);
  pivot(pose[4],neck,mat3(look));
  prop=vec3(.204f+.064f*idle,1.263f+.057f*idle,.344f+.067f*idle);
  prop=mix(prop,vec3(.073f+.116f*shake,1.32f+.081f*shake,.492f-.061f*shake),prepare);
  prop=mix(prop,vec3(.148f,1.462f,.536f),pour);
  tilt=unit(vec3(.218f+.282f*idle-.926f*pour,1.f-1.397f*pour,.207f-.157f*pour));
  glass=vec3(0,design::counter,.541f+push*.354f);
  show=smoothstep(2.05f,2.319f,service);
  for(int side:{0,1}){
   float s=side?-1.f:1.f;
   int j=side?12:5;
   auto arm=anatomy::arm(female,s);
   vec3 target=side?vec3(-.169f,1.164f,.352f):prop+X*.063f-Y*.037f-Z*.061f;
   if(side){
    target=mix(target,prop+tilt*.081f-X*.062f-Z*.036f,prepare);
    target=mix(target,glass+Y*.093f-X*.075f-Z*.082f,show*active);
   }
   if(dj){
    float play=sin(phase*2.206f+s*.717f);
    target={s*(.212f+.178f*play),1.166f+.027f*play,.516f+.116f*idle};
   }
   vec3 shoulder=pose[2]*vec4(arm.root,1);
   vec3 wrist=arm.solve(pose[j],pose[j+1],shoulder,target,{s*.26f,-.46f,-1});
   vec3 finger=female?vec3(s*.48189f,.96283f,.24214f):vec3(s*.54947f,1.02577f,.29429f);
   auto plane=basis(finger-arm.tip,vec3(-s*.02868f,.0328f,.05989f));
   auto reach=basis(unit(Z-X*(s*.532f)-Y*(dj?.326f:.084f)),side?X:-X);
   auto hand=reach*transpose(plane);
   pose[j+2]=place(hand,arm.tip,wrist);
   if(!side)pose[24]=pose[j+2];
   auto curl=mat3(rotate(mat4(1),dj?.317f:.942f,X))*hand;
   pose[j+3]=pose[22+side]=place(curl,finger,wrist+hand*(finger-arm.tip));
   if(!side)prop=wrist-X*.063f+Y*.037f+Z*.061f;
  }
 }
};
inline void visitors(Mesh&m,const Crowd&crowd,const Guest&order,vec3 eye,float seconds,int quality){
 using namespace design;
 auto lod=[&](vec3 p){return Crowd::level(length(p-eye)*(quality>=2?1.f:quality?1.52f:2.16f));};
 for(int i=0;i<3;i++){
  bool dj=i==2,female=i==1;
  float t=!dj&&order.preparing(i)?seconds-order.orderTime:1000.f;
  float x=dj?6.116f:order.station(i,seconds);
  float velocity=dj?0.f:(order.station(i,seconds+.03f)-order.station(i,seconds-.03f))/.06f;
  float yaw=clamp(velocity*.827f,-1.47f,1.47f);
  float phase=seconds+3.19f*i;
  auto axes=mat3(rotate(mat4(1),yaw,Y));
  vec3 p{x,.001f,dj?11.846f:serveZ-.895f};
  auto&rig=crowd.people[female];
  Attendant task(rig,female,phase,t,smoothstep(.13f,.974f,abs(velocity)),dj);
  rig.draw(m,p,axes,phase*.116f,752+103*i,female,lod(p),Cycle::Idle,0,false,&task.pose,
           dj?0x343243:female?0x652c38:0x222729);
  if(dj)continue;
  vec3 vessel=p+axes*task.prop,angle=axes*task.tilt;
  shaker(m,vessel,angle,lod(p)==2?7:12);
  if(order.ordered&&task.show>0.f&&t<Guest::ready){
   vec3 q=p+axes*task.glass;
   tumbler(m,q,order.drink,quality,true);
   if(t>2.58f&&t<2.87f){
    vec3 a=vessel+angle*.111f,b=q+Y*.106f;
    m.rod(a,b,.006f,{0xecc785,Crystal,.594f},6);
   }
  }
  if(lod(p)<2){
   mat4x3 chest=axes*task.pose[2];
   vec3 q=p+chest*vec4(.078f,female?1.237f:1.319f,female?.178f:.145f,1);
   mat3 rotation=mat3(chest);
   vec3 right=unit(rotation*vec3(1,0,female?-.161f:-.041f));
   vec3 up=unit(rotation*vec3(0,1,female?-.267f:-.166f));
   vec3 n=unit(cross(right,up));
   m.box3(q,right*.096f,up*.031f,n*.011f,gold);
   m.rect(q+n*.007f,right*.068f,up*.008f,0x474037);
  }
 }
 if(order.ordered&&seconds-order.orderTime>=Guest::ready)
  tumbler(m,{order.servedX,counter,serveZ},order.drink,quality,true);
 int id=0;
 auto guest=[&](vec2 center,vec2 aim,bool stool){
  int i=id++;
  if(!occupied(i))return;
  bool female=i%2==0;
  // Raise the entire seated figure to the foot ring. Stretching the
  // shin to the hotel floor would put the heels inside the stool.
  vec3 p=xyz(center,stool?.327f:.007f);
  vec3 n=unit(xyz(aim)+out(xyz(aim))*(i%2?.124f:-.073f));
  crowd.people[female].draw(m,p,{out(n),Y,n},seconds*(.18f+.036f*(i%4))+.183f*i,5294u+37*i,
                            female,lod(p),i%4==0?Cycle::Browse:Cycle::Seat);
 };
 for(int i=0;i<stools;i++)guest(stool(i),{0,-1},true);
 for(auto&s:sofas)for(int j=0;j<s.count;j++)guest(s.seat(j),s.facing,false);
}
} // namespace ozone
