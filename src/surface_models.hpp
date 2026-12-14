#pragma once
#include "surface_transit.hpp"
#include "mobility.hpp"

namespace surface {
namespace body {
using namespace mobility::detail;
inline const Paint enamel(0x07503d,METAL),cream(0xffefd0),bronze(0xbf9250,METAL),
 timber(0x874329),garnet(0xb32438,METAL),sill(0xedece2,METAL),iron(0x353d40,METAL),
 railYellow(0xffbe30),led(0xffae38,LABEL,1.35f),ivory(0xfff4d5,LABEL,.37f);

struct RailCar:Vehicle {
 const Route&line;
 float open;
 bool cab;
 RailCar(Mesh&m,vec3 p,vec3 dir,u32 key,int lod,float s,const Route&line_,float doors,bool brake,bool cab_):
  Vehicle(m,p,dir,key,lod,s),line(line_),open(doors),cab(cab_){braking=brake;}
 void blind(vec3 c,vec3 axis,float width,float height,bool classic){
  auto ink=classic?ivory:led;
  if(!lod)return;
  float space=classic?0:.26f;
  if(!classic)m.text(c-axis*width*.36f,axis,Y,height*.77f,line.code,ink,width*.245f);
  c+=axis*(space*.5f*width);
  if(!line.destinationZh.empty()){
   m.text(c+Y*(height*.171f),axis,Y,height*.57f,line.destinationZh,ink,width*(.97f-space));
   m.text(c-Y*(height*.277f),axis,Y,height*.30f,line.destination,ink,width*(.96f-space));
  }else m.text(c,axis,Y,height*.67f,line.destination,ink,width*(.96f-space));
 }
 // Equalized trucks, flanges and axle boxes. The two rail vehicles have
 // different axle spacing and wheel diameters.
 void truck(float z,float radius,float gauge,float spacing){
  box(0,.438f,z,1.46f,.43f,spacing+.45f,trim);
  for(float j:sides){
   box(j*(gauge+.12f),radius,z,.165f,.204f,spacing+.218f,iron);
   for(float end:sides){
    auto c=pt(j*gauge,radius,z+end*spacing*.5f);
    if(lod){
     m.tube(c-r*.089f,c+r*.089f,radius,radius,iron,lod>1?14:8);
     m.circle(c+r*(j*.09f),f*radius*.79f,Y*radius*.79f,trim,10);
    }
    if(lod>=2){
     m.tube(c+r*j*.112f,c+r*j*.231f,.134f,.119f,steel,10);
     m.circle(c+r*(j*.236f),f*.064f,Y*.064f,trim,8);
     box(j*(gauge+.12f),radius+.197f,z+end*spacing*.36f,.188f,.152f,.249f,steel);
    }
   }
  }
 }
 void glassSide(float j,float w,float y,float a,float b,float h){
  if(lod>1)m.pane(pt(j*w,y,(a+b)*.5f),f*(j*(b-a)),Y*h,pane);
  else side(j,w,y,(a+b)*.5f,b-a,h,glass);
 }
 void doors(float z,float x,float width,float floor,float top,bool classic){
  Paint panel=classic?enamel:sill;
  float height=top-floor,middle=(top+floor)*.5f;
  float spread=open*width*.47f;
  box(-x+.047f,floor-.053f,z,.303f,.107f,width,railYellow);
  for(float j:sides){
   box(-x,middle,z+j*.5f*width,.077f,height,.063f,trim);
   float center=z+j*(width*.249f+spread);
   float face=x+.027f+open*.064f;
   // Sliding leaves sit outside the wall when open.
   box(-face,floor+.29f,center,.049f,.58f,width*.494f,panel);
   box(-face,top-.073f,center,.055f,.147f,width*.494f,panel);
   glassSide(-1,face,(floor+.58f+top-.146f)*.5f,center-width*.244f,center+width*.244f,height-.72f);
   for(float edge:sides)box(-face,middle,center+edge*width*.228f,.063f,height,.05f,classic?timber:trim);
   if(!classic)side(-1,face+.026f,floor+.336f,center,width*.49f,.123f,garnet);
   if(lod>1){
    box(-face-.043f,floor+.89f,center-j*width*.154f,.043f,.431f,.028f,railYellow);
    box(-x+.157f,middle,z+j*.49f*width,.038f,height,.038f,railYellow);
   }
  }
  if(open>0)box(-x-.048f,top+.036f,z,.061f,.063f,.258f,mobility::detail::amber);
 }
 void pole(){
  // Trailing trolley pole, harp and wheel on a sprung roof mounting.
  box(0,4.717f,.95f,.48f,.128f,.751f,iron);
  auto a=pt(0,4.855f,1.01f),b=pt(0,5.558f,-3.02f);
  m.bar(a,b,.055f,.055f,iron);
  if(lod){
   for(float j:sides){
    m.bar(pt(j*.163f,4.751f,.721f),a,.054f,.054f,steel);
    m.bar(pt(j*.106f,4.752f,.652f),mix(a,b,.21f),.055f,.055f,trim);
   }
   m.tube(b-r*.058f,b+r*.058f,.067f,.067f,bronze,8);
   m.bar(b,pt(0,4.66f,-4.267f),.017f,.017f,trim);
  }
 }
 void tram(){
  // Rounded shoulders at the end platforms and arched timber roof.
  box(0,.521f,0,1.676f,.22f,8.48f,trim);
  truck(0,.366f,.5335f,1.92f);
  for(int i=0;i<8;i++){
   float x=i*.25f-1,u=x+.25f;
   auto roof=[&](float a,float j){return pt(a,4.7f-.163f*a*a,j*4.333f);};
   m.quad(roof(x,-1),roof(u,-1),roof(u,1),roof(x,1),cream);
   for(float j:sides)m.tri(roof(x,j),roof(u,j),pt(0,4.531f,4.333f*j),cream);
  }
  pole();
  string fleet=to_string(20+id%149);
  for(float j:sides){
   // End platform corners wrap into the long window sills.
   for(auto b:{vec2(.55f,1.21f),vec2(2.162f,3.074f),vec2(4.187f,4.536f)}){
    float y=(b.x+b.y)*.5f,h=b.y-b.x;
    end(j,0,y,4.467f,1.456f,h,enamel);
    for(float a:sides){
     vec3 q=pt(a*.728f,b.x,j*4.467f),v=pt(a,b.x,j*4.15f);
     m.quad(q,v,v+Y*h,q+Y*h,enamel);
    }
   }
   for(float y:{.62f,1.176f,2.206f,2.927f,3.061f,4.21f,4.483f})
    end(j,0,y,4.479f,1.49f,.037f,cream);
   end(j,0,2.568f,4.489f,1.456f,.523f,trim);
   blind(pt(0,2.568f,4.498f*j),-r*j,1.384f,.461f,true);
   end(j,0,4.343f,4.481f,.574f,.268f,cream);
   if(lod)m.text(pt(0,4.343f,4.491f*j),-r*j,Y,.256f,fleet,{0x143324,LABEL,.11f},.521f);
   end(j,0,.47f,4.451f,1.695f,.166f,trim);
   box(0,.354f,j*4.41f,1.596f,.072f,.14f,iron);
   if(j==1){
    auto lamp=pt(0,.939f,4.49f);
    m.circle(lamp,r*.208f,Y*.208f,bronze,14);
    m.circle(lamp+f*.023f,r*.165f,Y*.165f,warm,14);
    if(lod)m.light(lamp+f*.37f,vec3(1,.73f,.52f),4.6f);
   }else for(float a:sides)
    end(-1,a*.566f,.893f,4.497f,.118f,.193f,{0xe13a1c,PLAIN,braking?2.45f:.34f});
   for(int deck=0;deck<2;deck++){
    float floor=deck?2.557f:.606f,low=deck?3.074f:1.209f,high=deck?4.186f:2.162f;
    float mid=(low+high)*.5f;
    if(lod>=2){
     m.pane(pt(0,mid,j*4.443f),-r*(j*1.46f),Y*(high-low),pane);
     if(j>0)box(0,floor-.056f,0,1.953f,.112f,8.49f,timber);
    }else end(j,0,mid,4.455f,1.46f,high-low,glass);
    for(float a:sides){
     box(a*.727f,mid,j*4.45f,.069f,high-low,.065f,cream);
     vec3 q=pt(a*.732f,low,j*4.441f),v=pt(a*.993f,low,j*4.15f);
     window(q,v,v+Y*(high-low),q+Y*(high-low),lod>=2);
     if(lod)box(a*.237f,mid,j*4.46f,.035f,high-low,.055f,cream);
    }
    if(lod)end(j,0,high-.217f,4.49f,1.493f,.035f,cream);
    // The lower saloon has two open platforms on the kerb side.
    float length=(!deck&&j<0)?3.033f:4.15f;
    int bays=length>4?9:7;
    side(j,1,(floor+low)*.5f,0,2*length,low-floor,enamel);
    side(j,1,(high+(deck?4.54f:2.56f))*.5f,0,8.3f,(deck?4.54f:2.56f)-high,enamel);
    glassSide(j,.988f,mid,-length,length,high-low);
    for(int i=0;i<=bays;i++){
     float z=mix(-length,length,float(i)/bays);
     box(j*.996f,mid,z,.064f,high-low,i==0||i==bays?.087f:.048f,cream);
     if(lod&&i<bays){
      side(j,1.005f,high-.127f,z+length/bays,2*length/bays-.076f,.215f,timber);
      side(j,1.015f,high-.127f,z+length/bays,2*length/bays-.13f,.139f,glass);
     }
    }
    box(j*.991f,low,0,.092f,.068f,2*length,cream);
    if(lod)box(j*.991f,high-.238f,0,.061f,.038f,2*length,cream);
    if(lod>=2){
     box(j*.946f,low-.223f,0,.069f,.417f,2*length,timber);
     box(j*.578f,high+.022f,0,.164f,.042f,7.982f,warm);
     for(int i=0;i<9;i++){
      float z=-3.456f+.823f*i;
      if(!deck&&abs(z)>2.98f)continue;
      box(j*.633f,floor+.653f,z,.614f,.538f,.079f,timber);
      box(j*.633f,floor+.409f,z+.182f,.614f,.077f,.446f,timber);
      if(lod==3)box(j*.633f,floor+.938f,z,.64f,.051f,.087f,bronze);
      auto key=hash32(id+u32(i+33*deck+(j>0?17:0)));
      if(key%5<2)occupant(j*.635f,floor+1.153f,z+.192f,key,false,true);
     }
    }
   }
   // Cream waist lettering and enamel fleet plate.
   if(lod){
    side(j,1.009f,2.569f,0,8.3f,.493f,cream);
    m.text(pt(j*1.024f,2.635f,0),j*f,Y,.303f,"香港電車",{0x0d4936,LABEL,.18f},3.965f);
    m.text(pt(j*1.024f,2.404f,0),j*f,Y,.15f,"HONG KONG TRAMWAYS",{0x0d4936,LABEL,.18f},3.965f);
    for(float a:sides)m.text(pt(j*1.024f,2.567f,a*3.47f),j*f,Y,.366f,fleet,{0x0d4936,LABEL,.18f},.94f);
   }
  }
  for(float j:sides){
   doors(j*3.59f,1,1.12f,.501f,2.144f,true);
   box(-.948f,.356f,j*3.59f,.328f,.085f,1.097f,iron);
  }
  if(lod>=2){
   box(.237f,1.081f,4.184f,1.139f,.278f,.435f,timber);
   if(!cab)occupant(.343f,1.76f,3.52f,id,true);
   for(float x:{-.276f,.276f})box(x,1.407f,-2.61f,.041f,1.59f,.041f,bronze);
  }
 }
 void lightRail();
};
inline void RailCar::lightRail(){
 const float floor=.925f,low=1.492f,high=2.719f,width=1.325f;
 const Paint graphite(0x1b2b35,METAL),seat(0x26767b),gold(0xe4b858,METAL);
 box(0,.733f,0,2.38f,.272f,18.996f,iron);
 box(0,.885f,0,2.64f,.08f,19.36f,0x697175);
 for(float j:sides)truck(j*6.37f,.361f,.7175f,1.842f);
 box(0,.418f,.43f,2.187f,.494f,8.084f,iron);
 // Ceiling, curved roof edges, air conditioning and a sprung single-arm pantograph.
 box(0,3.012f,0,2.411f,.172f,18.88f,0xc0c8cb);
 for(float j:sides){
  box(0,3.283f,j*5.739f,1.954f,.39f,4.677f,0xc5c8c0);
  if(lod){
   for(int i=0;i<2;i++){
    auto q=pt(0,3.486f,j*(4.648f+2.036f*i));
    m.circle(q,r*.711f,f*.711f,iron,14);
    if(lod>=2)for(int l=-5;l<=5;l++)m.rect(q+Y*.006f+f*(.109f*l),r*1.286f,f*.031f,steel);
   }
   for(float a:sides)for(int l=0;l<5;l++)
    side(a,.98f,3.165f+l*.046f,j*5.739f,4.411f,.019f,iron);
  }
  auto end=[&](float a,float y,float inset){return pt(j*(width-inset),y,9.313f*a);};
  m.quad(end(-1,2.963f,0),end(1,2.963f,0),end(1,3.106f,.129f),end(-1,3.106f,.129f),sill);
  box(j*.896f,2.883f,0,.146f,.059f,18.2f,white);
  box(j*1.227f,2.84f,0,.185f,.249f,18.626f,sill);
  if(lod)box(j*1.31f,2.777f,0,.043f,.068f,18.58f,garnet);
 }
 box(0,3.242f,-1.307f,.861f,.217f,2.223f,iron);
 for(float a:sides){
  m.bar(pt(a*.312f,3.332f,-2.083f),pt(a*.142f,4.524f,-.656f),.084f,.078f,iron);
  m.bar(pt(a*.142f,4.524f,-.656f),pt(a*.37f,5.451f,-3.f),.065f,.052f,iron);
  m.bar(pt(a*.161f,4.398f,-.856f),pt(a*.37f,5.369f,-3.f),.027f,.036f,iron);
  m.bar(pt(a*.37f,5.369f,-3.f),pt(a*.37f,5.565f,-3.f),.068f,.063f,trim);
  m.bar(pt(a*.863f,5.59f,-3.f),pt(a*1.023f,5.439f,-3.f),.041f,.043f,iron);
 }
 box(0,5.59f,-3,1.76f,.06f,.137f,trim);
 for(float j:sides){
  auto bay=[&](float a,float b,int count){
   const float mid=(low+high)*.5f;
   float z=(a+b)*.5f,length=b-a;
   box(j*(width-.039f),(low+.638f)*.5f,z,.078f,low-.638f,length,sill);
   side(j,width+.007f,1.173f,z,length,.165f,garnet);
   side(j,width+.008f,1.039f,z,length,.061f,gold);
   side(j,width+.008f,.772f,z,length,.266f,graphite);
   glassSide(j,width-.016f,mid,a,b,high-low);
   for(int i=0;i<=count;i++){
    float q=mix(a,b,float(i)/count);
    box(j*(width-.031f),mid,q,.081f,high-low,.107f,graphite);
    if(lod&&i<count){
     side(j,width+.009f,high-.245f,q+.5f*length/count,length/count,.036f,iron);
     if(lod>=2&&abs(q)<7.46f)box(j*.786f,1.914f,q,.038f,1.929f,.038f,railYellow);
    }
   }
   for(float y:{low,high})box(j*(width-.031f),y,z,.081f,.073f,length,graphite);
   if(lod<2)return;
   for(int i=0;i<int(length/.535f);i++){
    float at=a+(i+.5f)*.535f;
    if(abs(at)>7.63f)continue;
    box(j*1.195f,1.611f,at,.088f,.567f,.514f,seat);
    box(j*1.011f,1.377f,at,.438f,.081f,.514f,seat);
    auto key=hash32(id^u32((at+20)*100+int(j)*371));
    if(key%5==1){
     // Longitudinal seats face the aisle.
     auto base=pt(j*1.027f,2.096f,at);
     Vehicle rider(m,base,-r*j,key,lod,0);
     rider.occupant(0,0,0,key,false,true);
    }
   }
  };
  if(j>0)bay(-9.313f,9.313f,12);
  else{
   bay(-9.313f,-7.739f,1);bay(-6.321f,-.709f,4);
   bay(.709f,6.321f,4);bay(7.739f,9.313f,1);
   for(float z:{-7.03f,0.f,7.03f})doors(z,width,1.418f,.921f,2.72f,false);
   box(-width-.02f,2.505f,5.533f,.052f,.408f,1.534f,trim);
   blind(pt(-width-.054f,2.505f,5.533f),-f,1.449f,.338f,false);
  }
  if(lod>=2){
   box(j*.691f,2.662f,0,.044f,.044f,16.76f,railYellow);
   for(int i=-8;i<=8;i++){
    box(j*.691f,2.559f,i*.947f,.027f,.185f,.027f,iron);
    box(j*.691f,2.471f,i*.947f,.04f,.052f,.16f,railYellow);
   }
  }
  // Faceted end mask. The windscreen leans back with the front panel.
  auto face=[&](float x,float y){return pt(x,y,j*(10.077f-max(0.f,y-1.42f)*.213f));};
  auto band=[&](float lo,float hi,Paint col,bool glazed=false){
   auto a=face(-1.022f,lo),b=face(1.022f,lo),c=face(1.022f,hi),d=face(-1.022f,hi);
   if(glazed)window(a,b,c,d,lod>=2);
   else m.quad(a,b,c,d,col);
   for(float e:sides)m.quad(face(e*1.022f,lo),pt(e*width,lo,j*9.313f),
                                pt(e*width,hi,j*9.313f),face(e*1.022f,hi),glazed?graphite:col);
  };
  band(.431f,.841f,graphite);band(.841f,1.025f,gold);
  band(1.025f,1.263f,garnet);band(1.263f,1.417f,sill);
  band(1.417f,1.517f,graphite);band(1.517f,2.617f,glass,true);
  band(2.617f,3.005f,graphite);band(3.005f,3.103f,sill);
  box(0,2.811f,j*9.817f,2.045f,.396f,.107f,trim);
  blind(pt(0,2.811f,j*9.88f),-r*j,1.896f,.363f,false);
  box(0,.547f,j*10.182f,.494f,.189f,.362f,iron);
  for(float a:sides){
   end(j,a*.747f,1.082f,10.086f,.492f,.271f,trim);
   for(float t:sides){
    auto lamp=pt(a*(.75f+t*.104f),1.088f,j*10.104f);
    Paint bulb=j>0?white:Paint(0xee351d,PLAIN,braking?2.8f:.57f);
    m.circle(lamp,r*.079f,Y*.079f,bulb,10);
    if(lod&&t>0&&j>0)m.light(lamp+f*.251f,vec3(.76f,.835f,1),5.4f);
   }
   if(lod){
    m.bar(face(a*.899f,1.56f)+f*.021f*j,face(a*.69f,1.721f)+f*.023f*j,.03f,.025f,iron);
    m.bar(face(a*.883f,1.733f)+f*.024f*j,face(a*.246f,1.733f)+f*.024f*j,.03f,.028f,trim);
    m.bar(face(a*1.017f,1.459f),face(a*1.017f,2.667f),.076f,.068f,graphite);
   }
  }
  if(lod)m.text(pt(0,1.332f,j*10.092f),-j*r,Y,.124f,to_string(1001+id%138),{0x272c32,LABEL,.1f},.63f);
  if(lod>=2){
   box(0,1.387f,j*9.643f,2.116f,.319f,.61f,graphite);
   for(float a:sides)box(a*.864f,1.945f,j*8.247f,.817f,2.008f,.068f,sill);
  }
 }
 if(!cab&&lod>=2)occupant(.345f,2.196f,9.027f,id,true);
}

}

inline void vehicle(Mesh&m,const Route&route,vec3 p,vec3 dir,float s,float distance,int quality,
                    float doors=0,bool braking=false,bool cab=false,float steer=0){
 using namespace mobility::detail;
 Span span(m);
 float d=distance*(quality>=2?1.f:quality==1?1.27f:1.55f);
 int lod=cab||d<16?3:d<31?2:d<83?1:0;
 u32 id=852;
 for(auto ch:route.code)id=hash32(id^u32(ch));
 vec3 flat=unit(horiz(dir));
 if(isBus(route.kind)){
  Vehicle bus(m,p,flat,id,lod,s);
  BusService service{route.code,route.destination,route.destinationZh,doors,cab};
  bus.steer=steer;bus.braking=braking;bus.fineStops=lod>=2;
  bus.bus(route.kind==Kind::Minibus,&service);
 }else{
  body::RailCar car(m,p,flat,id,lod,s,route,doors,braking,cab);
  if(route.kind==Kind::Tram)car.tram();else car.lightRail();
 }
 auto size=dimensions(route.kind);
 if(d<80)m.pane(p+Y*.036f,out(flat)*(2.37f*size.halfWidth),flat*(2.14f*size.halfLength),{0x040808,SHADOW,2});
 if(abs(dir.y)>.0001f)
  span.rotate(m,p,mat3(rotate(mat4(1),float(atan2(dir.y,length(horiz(dir)))),out(flat))));
}
}
