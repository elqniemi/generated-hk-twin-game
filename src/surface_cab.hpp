#pragma once
#include "surface_models.hpp"

namespace surface {
// Driver-only instruments. The wheel follows the steered axle and the
// controller handle travels from braking through neutral to full power.
inline void controls(Mesh&m,Kind kind,vec3 p,vec3 dir,float speed,float steer,float power,float doors){
 using namespace mobility::detail;
 auto size=dimensions(kind);
 bool bus=isBus(kind),classic=kind==Kind::Tram;
 float x=bus?.484f:.347f,y=size.cabHeight,z=size.halfLength;
 vec3 side=unit(out(dir)),up=cross(side,dir);
 auto at=[&](float a,float b,float c){return p+side*(x+a)+up*(y+b)+dir*(z+c);};
 Paint housing(classic?0x66412a:0x283336),face(0x10191e);
 vec3 panel=at(0,bus?-.247f:-.339f,bus?-.228f:-.275f);
 auto normal=-dir*.838f+up*.546f,vertical=up*.838f+dir*.546f;
 m.box3(panel,side*.674f,vertical*.249f,normal*.116f,housing);
 auto point=[&](float dx,float dy){return panel+normal*.062f+side*dx+vertical*dy;};
 // Speedometer, amber needle and door status lamp.
 m.circle(point(0,0),side*.108f,vertical*.108f,steel,28);
 m.circle(point(0,0)+normal*.003f,side*.099f,vertical*.099f,face,28);
 auto pointer=[&](float t){return -side*cos(t)+vertical*sin(t);};
 for(int i=0;i<=12;i++){
  auto u=pointer(PI*(i/10.f-.098f));
  m.bar(point(0,0)+u*.081f+normal*.006f,point(0,0)+u*.093f+normal*.006f,.004f,.003f,warm);
 }
 auto needle=pointer(PI*(1.2f*clamp(abs(speed)*3.6f/100.f,0.f,1.f)-.098f));
 m.bar(point(0,0)+normal*.01f,point(0,0)+normal*.01f+needle*.076f,.006f,.004f,mobility::detail::amber);
 m.text(point(0,-.043f)+normal*.009f,side,vertical,.041f,to_string(int(abs(speed)*3.6f+.5f)),
        {0xd4f8e6,LABEL,.84f},.097f);
 for(float s:sides){
  m.rect(point(s*.203f,0),side*.157f,vertical*.139f,face);
  for(int i=0;i<3;i++)
   m.rect(point(s*.203f,.039f-i*.039f)+normal*.004f,side*.111f,vertical*.017f,
       s<0?(power>(i+.5f)/3?Paint(0x6fffba,PLAIN,1.1f):body::iron):
           (i==0&&doors>0?mobility::detail::amber:i==1&&power<-.04f?mobility::detail::red:body::iron));
 }
 if(bus){
  auto center=at(0,-.396f,-.533f),v=up*.57f+dir*.822f;
  auto rim=[&](float a){return center+(side*cos(a)+v*sin(a))*.182f;};
  for(int i=0;i<28;i++)m.bar(rim(2*PI*i/28),rim(2*PI*(i+1)/28),.026f,.027f,trim);
  for(int i=0;i<3;i++)m.bar(center,rim(-steer*3.8f+2*PI*i/3),.036f,.024f,housing);
  m.tube(center-up*.069f+dir*.074f,center,.049f,.059f,trim,16);
  m.circle(center+up*.008f-dir*.009f,side*.033f,v*.033f,steel,14);
 }else{
  auto base=at(-.298f,-.41f,-.554f);
  auto tip=base+up*.177f+dir*power*.104f;
  m.tube(base,tip,.023f,.019f,classic?body::bronze:steel,9);
  m.tube(tip-side*.061f,tip+side*.061f,.032f,.032f,trim,12);
 }
}
}
