#pragma once
#include "citizens.hpp"
#include "pose_chain.hpp"
#include "shop_fixtures.hpp"

namespace retail {
// Staff keep the idle weight shift. The scan hand follows an item across
// the scanner, while the other reaches the physical key block on the till.
struct Cashier {
 Cycle::Pose pose;
 vec3 item{};
 float tap=0;
 Cashier(const Cycle&rig,bool female,float phase,float registerX):
   pose(Cycle::sample(rig.motion[Cycle::Idle],phase)){
  using namespace anatomy;
  float t=fract(phase),a=t*PI*2.f;
  float scan=smoothstep(.094f,.397f,t)-smoothstep(.684f,.979f,t);
  float look=smoothstep(.37f,.487f,t)-smoothstep(.723f,.871f,t);
  tap=look*sq(sin(a*6.f));
  float bend=.123f+.049f*look;
  vec3 waist=pose[0]*vec4(0,female?.856f:.935f,.01f,1);
  auto lean=mat3(rotate(mat4(1),bend,X));
  pivot(pose[1],waist,mat3(rotate(mat4(1),bend*.5f,X)));
  for(int joint:{2,3,4})pivot(pose[joint],waist,lean);
  vec3 neck=pose[4]*vec4(0,female?1.463f:1.55f,.015f,1);
  pivot(pose[4],neck,mat3(rotate(rotate(mat4(1),.101f-.304f*look,Y),.173f+.164f*scan,X)));
  for(int side:{0,1}){
   float s=side?-1.f:1.f;
   auto arm=anatomy::arm(female,s);
   int j=side?12:5;
   vec3 shoulder=pose[2]*vec4(arm.root,1);
   // Both wrist targets are in the counter frame, shared with the
   // register keyboard, display stand and the item held by the fingers.
   vec3 target=side?vec3(registerX+.034f*cos(2*a),1.103f-.046f*tap,.237f+.009f*look):
                    vec3(registerX+.36f+.121f*cos(a),1.182f-.063f*scan,.437f+.033f*scan);
   vec3 wrist=arm.solve(pose[j],pose[j+1],shoulder,target,{s*.26f,-.46f,-1});
   vec3 finger=female?vec3(s*.48189f,.96283f,.24214f):vec3(s*.54947f,1.02577f,.29429f);
   auto plane=basis(finger-arm.tip,vec3(-s*.02868f,.0328f,.05989f));
   auto reach=side?basis(Z-Y*(.251f+.152f*tap),X):basis(Z-Y*.234f,-X);
   auto hand=reach*transpose(plane);
   pose[j+2]=place(hand,arm.tip,wrist);
   if(!side)pose[24]=pose[j+2];
   auto curl=mat3(rotate(mat4(1),side?.288f:.891f,X))*hand;
   pose[j+3]=pose[22+side]=place(curl,finger,wrist+hand*(finger-arm.tip));
   if(!side)item=wrist+vec3(.003f,-.052f,.078f);
  }
 }
 void draw(const Crowd&crowd,const FixtureMesh&counter,u32 id,bool female,int lod,float phase)const{
  auto&room=counter.room;auto&m=counter.m;
  vec3 base=counter.attendant();
  auto axes=mat3(counter.r,Y,counter.n);
  u32 shirt=room.seven?0x086351:room.tech()?0x315e89:room.trade==Beauty?0x834663:
            room.supermarket?room.colors.bg:room.boutique()?0x303139:0x3f5154;
  crowd.people[female].draw(m,base,axes,phase,id,female,lod,Cycle::Idle,0,false,&pose,shirt);
  m.pane(base+Y*.017f,counter.r*.621f,counter.n*.514f,{0x15120e,SHADOW,1});
  vec3 center=base+axes*item;
  float w=.087f,h=.108f,d=.054f;
  bool pack=room.trade==Grocery||room.trade==Pharmacy||room.trade==Beauty;
  if(pack){
   int cell=room.trade==Grocery?22+int(id%11):44+int(id%11);
   m.box(center,counter.r,w,h,d,wrapper(cell));
   print(m,center+counter.n*(d*.5f+.002f),counter.r*w,Y*h,cell,.143f);
  }else{
   m.box(center,counter.r,w,h,.008f,0xf5eddb);
   m.rect(center+counter.n*.006f,counter.r*.073f,Y*.021f,0x56352c);
  }
 }
};
} // namespace retail
