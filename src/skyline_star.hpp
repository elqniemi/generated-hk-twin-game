#pragma once
#include "ferry_arcade.hpp"

namespace ferry::arcade {
// Pier 7 has open galleries along both sides. The upper and lower
// waiting rooms sit back inside the colonnade. Do not put an opaque
// photographic wall or a coplanar window across the outermost piers.
struct StarHall {
 Mesh&m;bool close;
 const Paint white{0xe7e5d6,PLAIN,.104f},stone{0xa8a191,CONCRETE},bronze{0x5c7168,METAL};
 const Paint green{0x265143,METAL},edge{0x96a799,METAL};
 const Paint glass{0x405655,GLASS,.098f},light{0xffedcd,PLAIN,1.81f};
 const vec3 a{-374.69f,0,3566.75f},b{-349.06f,0,3577.44f};
 const vec3 c{-318.75f,0,3504.94f},d{-344.62f,0,3494.38f};

 void rails(vec3 a,vec3 b,float y,int bays){
  float length=dist(a,b);auto r=unit(b-a),n=out(r);
  auto p=at((a+b)*.5f,y)+n*.421f;
  for(float h:{.134f,.921f,1.087f})
   m.rect(p+Y*h,r*length,Y*(h>1?.091f:.048f),green);
  if(!close){
   m.rect(p+Y*.53f-n*.051f,r*length,Y*.702f,{0x384f49,PLAIN,.062f});return;
  }
  int uprights=int(round(length/.195f));
  for(int j=0;j<uprights;j++){
   auto at=p+r*(length*((j+.5f)/uprights-.5f));
   m.rect(at+Y*.525f+n*.012f,r*.031f,Y*.832f,green);
  }
  for(int j=0;j<bays*3;j++){
   auto base=p+r*(length*((j+.5f)/(bays*3)-.5f));
   m.box(base+Y*.516f,r,.077f,1.086f,.091f,green);
  }
 }
 void gallery(vec3 start,vec3 end,int bays,bool flank){
  auto r=unit(end-start),n=out(r),centre=(start+end)*.5f;
  float width=dist(start,end);
  auto course=[&](float h,float depth,float thick,Paint mat){
   m.rect(at(centre,h)+n*depth,r*(width+.02f),Y*thick,mat);
  };
  for(float level:{4.10f,7.50f,13.f}){
   course(level-.161f,.44f,.421f,white);
   course(level-.395f,.38f,.06f,stone);
   rails(start,end,level,bays);
  }
  course(15.195f,.229f,.401f,green);
  course(15.303f,.279f,.079f,edge);
  course(15.476f,.332f,.132f,bronze);
  for(int j=0;j<bays;j++){
   auto p=mix(start,end,float(j)/bays)+n*.207f;
   if(close){
    m.rod(at(p,4.03f),at(p,15.175f),.231f,white,10);
    for(float level:{4.10f,7.5f,13.f}){
     m.box(at(p,level+.377f),r,.692f,.72f,.693f,stone);
     m.box(at(p,level+.827f),r,.665f,.164f,.667f,white);
    }
    for(float level:{7.11f,12.61f,15.06f}){
     m.tube(at(p,level-.288f),at(p,level-.078f),.24f,.379f,white,8,false);
     m.box(at(p,level-.043f),r,.848f,.14f,.797f,white);
    }
    for(float h:{6.888f,12.293f,15.023f}){
     auto fixture=at(p,h)+r*(width/bays*.5f)-n*1.72f;
     m.box(fixture,r,2.382f,.14f,.334f,bronze);
     m.rect(fixture-Y*.073f,r*2.261f,-n*.225f,light);
    }
   }else m.rect(at(p,9.643f),r*.598f,Y*11.215f,white);
  }
  if(flank){
   auto p=at(mix(start,end,dot(point(0,0,-71.42f)-start,r)/width),13.56f)+n*.784f;
   m.box(p,r,5.67f,3.892f,.582f,white);
   m.tri(p+Y*1.912f-r*2.83f+n*.287f,p+Y*1.912f+r*2.83f+n*.287f,p+Y*4.283f+n*.287f,white);
   m.rect(p+n*.327f+Y*.769f,r*3.349f,Y*1.961f,glass);
   m.circle(p+n*.339f+Y*1.762f,r*1.664f,Y*1.638f,glass,close?20:8);
   m.rect(p+n*.356f-Y*.784f,r*3.419f,Y*.252f,green);
   for(float sign:{-1.f,1.f}){
    auto eave=p+Y*1.871f+r*(2.995f*sign);
    m.bar(eave+n*.378f,p+n*.378f+Y*4.396f,.162f,.174f,green);
    auto side=eave+r*(.11f*sign);
    m.quad(side,p+Y*4.396f,p+Y*4.396f-n*8.f,side-n*8.f,green);
   }
   if(close)for(int j=-3;j<=3;j++){
    float u=.469f*j,top=1.76f+sqrt(2.682f-u*u);
    m.bar(p+n*.366f+r*u-Y*.221f,p+n*.366f+r*u+Y*top,.054f,.045f,bronze);
    m.rect(p+n*.378f+Y*(.37f*j+1.018f),r*3.307f,Y*.061f,bronze);
   }
  }
 }
 void rooms(){
  for(float y:{7.5f,13.f}){
   auto floor=[&](vec3 p){return at(p,y-.061f);};
   m.quad(floor(a),floor(b),floor(c),floor(d),{0xafa998,STONE},{0,0},{9.72f,27.46f});
   auto soffit=[&](vec3 p){return at(p,y-.342f);};
   m.quad(soffit(b),soffit(a),soffit(d),soffit(c),white);
  }
  // Inner waiting room. The galleries, stair wells and the north
  // viewing platform stay open between this room and the water.
  for(float sign:{-1.f,1.f}){
   auto r=street*(-sign),n=out(r);
   auto centre=point(-49.177f+sign*8.01f,9.541f,-84.716f);
   auto back=point(-49.177f,9.541f,-84.716f+sign*15.745f);
   m.rect(centre,r*31.49f,Y*11.02f,{0x747267,PLAIN});
   m.rect(back,axis*(16.02f*sign),Y*11.02f,{0x737167,PLAIN});
   for(float level:{4.10f,7.5f,13.f}){
    m.rect(at(centre,level+1.24f)+n*.062f,r*31.426f,Y*1.722f,glass);
    m.rect(at(centre,level+2.146f)+n*.113f,r*31.49f,Y*.189f,green);
    m.rect(at(back,level+1.117f)+street*(sign*.062f),axis*(15.846f*sign),Y*1.485f,glass);
    if(close)for(int j=-9;j<=9;j++)
     m.box(at(centre,level+1.113f)+n*.14f+r*(j*1.736f),r,.091f,2.201f,.128f,bronze);
   }
  }
 }
 void waiting(){
  // The main concourse has two long, shallow bays of waiting seats.
  // Keep the entire footprint outside the public ramps and turnbacks.
  for(float floor:{4.03f,7.439f})for(float side:{-1.f,1.f}){
   auto r=street*side,n=out(r);
   for(int bay=0;bay<4;bay++){
    auto p=point(-49.183f+8.41f*side,floor,-45.42f-bay*5.61f);
    for(float end:{-1.f,1.f})m.box(p+r*(end*1.262f)+Y*.207f,r,.148f,.414f,.453f,bronze);
    m.box(p+Y*.354f,r,3.319f,.104f,.222f,bronze);
    for(int j=-2;j<=2;j++){
     auto chair=p+r*(j*.669f);
     auto paint=(j+bay)%2?Paint(0x415e56,METAL):Paint(0x597369,METAL);
     m.box(chair+Y*.452f,r,.628f,.105f,.569f,paint);
     m.box3(chair+Y*.691f-n*.29f,r*.628f,Y*.433f-n*.103f,n*.069f+Y*.016f,paint);
    }
   }
  }
  for(int j=0;j<7;j++){
   float z=-39.406f-j*4.878f;
   for(float h:{7.032f,12.558f}){
    m.box(point(-49.139f,h,z),axis,26.883f,.184f,.34f,white);
    for(float x:{-56.13f,-49.139f,-42.13f}){
     auto p=point(x,h-.16f,z);
     m.box(p,axis,3.144f,.137f,.323f,bronze);
     m.rect(p-Y*.072f,axis*3.06f,street*.256f,light);
    }
   }
  }
  if(db.glyphs.empty())return;
  auto board=[&](vec3 p,float w,float h,const string&text){
   m.box(p,axis,w,h,.148f,green);
   m.sign(p+street*.084f,axis,w-.17f,h*.923f,text,0xfffcf4,.73f);
   m.rect(p+street*.081f-Y*(.46f*h),axis*(w-.094f),Y*.027f,{0xecc750,PLAIN,.324f});
  };
  board(point(-51.62f,7.174f,-27.887f),4.336f,.534f,"七號碼頭|Pier 7     Star Ferry");
  board(point(-49.217f,6.11f,-68.848f),7.207f,.92f,"尖沙咀|Tsim Sha Tsui");
  board(point(-49.217f,10.448f,-68.848f),7.207f,.92f,"天星小輪|Star Ferry");
 }
 void roof(){
  auto ridgeNear=point(-49.23f,20.83f,-28.52f),ridgeFar=point(-49.03f,20.83f,-106.94f);
  m.bar(ridgeNear,ridgeFar,.224f,.184f,edge);
  for(float side:{-1.f,1.f}){
   auto eaveA=at(side<0?a:b,15.37f),eaveB=at(side<0?d:c,15.37f);
   auto highA=ridgeNear+axis*(side*6.99f)-Y*1.74f;
   auto highB=ridgeFar+axis*(side*6.97f)-Y*1.74f;
   auto lowA=highA-Y*1.391f,lowB=highB-Y*1.391f;
   m.quad(lowA,lowB,highB,highA,glass);
   m.bar(highA,highB,.219f,.281f,green);
   m.bar(lowA,lowB,.131f,.182f,edge);
   if(!close)continue;
   for(int j=0;j<=76;j++){
    float t=float(j)/76;
    auto eave=mix(eaveA,eaveB,t),low=mix(lowA,lowB,t),high=mix(highA,highB,t),ridge=mix(ridgeNear,ridgeFar,t);
    m.bar(eave+Y*.028f,low+Y*.072f,.053f,.123f,edge);
    m.bar(high+Y*.039f,ridge+Y*.051f,.042f,.08f,edge);
    if(!(j%2))m.bar(low,high,.073f,.097f,white);
   }
  }
 }
 void build(){
  gallery(a,b,4,false);gallery(b,c,10,true);gallery(c,d,4,false);gallery(d,a,10,true);
  rooms();roof();
  if(close)waiting();
 }
};
}
