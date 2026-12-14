#pragma once
#include "bearings.hpp"
#include "mesh.hpp"

namespace bearings {
// Flat at the ground, square to gravity on the shaft, parallel to the
// deck at the seat. A pitched deck with a horizontal box for a head can
// give daylight on one end and a lump in the road on the other.
inline void draw(Mesh&m,const Pier&p,bool detail,bool terminal=false){
 auto base=p.base(),tangent=p.along(),r=p.r;
 Paint stone{terminal?0xb7b5adu:0xa7a8a2u,CONCRETE},concrete{terminal?0xc1bfb5u:0xa4a7a4u,CONCRETE};
 if(!detail){
  float h=p.seat.y-base.y-p.drop*.54f;
  m.box(base+Y*(h*.5f),r,p.width,h,p.depth,concrete);
  m.box3(p.seat-Y*(p.drop*.5f),r*p.span,Y*p.drop,tangent*p.run,stone);
  return;
 }
 float phase=0;
 auto lower=p.post()-Y*(p.drop-.014f);
 float height=lower.y-base.y;
 // A concrete plinth and the joint at the first cast. The small
 // projection remains within the shaft clearance reserved by the fit.
 float kick=clamp(db.ground(base)-base.y+.355f,.42f,.74f);
 bool plinth=height>kick+1.6f;
 float inset=plinth?.031f:0;
 float x=p.width*.5f-inset,z=p.depth*.5f-inset,b=min(.129f,min(x,z)*.29f);
 // Chamfer the exposed corners. One continuous texture projection runs
 // across each pour around the perimeter and repeats up the shaft.
 vec2 rim[]={{-x,z-b},{-x+b,z},{x-b,z},{x,z-b},{x,-z+b},{x-b,-z},{-x+b,-z},{-x,-z+b}};
 for(int j=0;j<8;j++){
  auto a=rim[j],c=rim[(j+1)%8];
  float next=phase+.32f*length(c-a);
  auto u=r*a.x+out(r)*a.y,v=r*c.x+out(r)*c.y;
  auto from=base;
  if(plinth){
   auto q=base+Y*kick;
   auto s=u+(r*sign(a.x)+out(r)*sign(a.y))*inset,t=v+(r*sign(c.x)+out(r)*sign(c.y))*inset;
   m.quad(base+s,base+t,q+t,q+s,{concrete.c*.71f,CONCRETE},{phase,0},{next,.32f*kick});
   from=q+Y*.052f;
   m.quad(q+s,q+t,from+v,from+u,stone,{phase,0},{next,.021f});
  }
  m.quad(from+u,from+v,
         lower+r*c.x+tangent*c.y,lower+r*a.x+tangent*a.y,concrete,
         {phase,0},{next,.32f*(lower.y-from.y)});
  phase=next;
 }
 float joint=clamp(p.drop*.22f,.027f,.069f);
 float reach=max(p.width+2*abs(p.offset)+.02f,p.span-min(p.span*.24f,p.drop*2.7f));
 // Haunches grow outwards from the shaft. The narrower face still
 // contains the full shifted shaft on a cantilevered crosshead.
 auto lo=p.seat-Y*p.drop,hi=p.seat-Y*joint;
 vec3 foot=r*(reach*.5f),edge=r*(p.span*.5f),depth=tangent*(p.run*.5f);
 m.rect(lo,foot*2.f,depth*2.f,concrete);
 m.rect(hi,edge*2.f,-depth*2.f,stone);
 for(float side:{-1.f,1.f}){
  auto u=foot*side,v=edge*side,w=depth*side;
  m.quad(lo-u+w,lo+u+w,hi+v+w,hi-v+w,stone,{0,0},{.32f*p.span,.32f*p.drop});
  m.quad(lo+u+w,lo+u-w,hi+v-w,hi+v+w,stone,{0,0},{.32f*p.run,.32f*p.drop});
 }
 // Elastomer pads project into the slab by 16 mm. The small tolerance
 // covers a mitred deck on a curve and quantisation of the grade.
 auto pad=[&](float x,float width){
  m.box3(hi+r*x+Y*(joint*.5f+.006f),r*width,Y*(joint+.02f),tangent*(p.run*.78f),{0x484b47,METAL});
 };
 if(p.span<1.6f)pad(0,p.span*.76f);
 else{
  pad(0,min(.84f,p.span*.16f));
  for(float x:{-.26f,.26f})pad(p.span*x,min(1.38f,p.span*.29f));
 }
}
}
