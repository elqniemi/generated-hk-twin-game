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
   vec3 target=side?vec3(registerX+.034f*cos(2*a)-(female?.002f:.004f),
                         (female?1.097f:1.109f)-.013f*tap,(female?.258f:.245f)+.009f*look):
                    vec3(registerX+.36f+.121f*cos(a),1.208f-.063f*scan,.437f+.033f*scan);
   vec3 wrist=arm.solve(pose[j],pose[j+1],shoulder,target,side?vec3(-.26f,-.46f,-1):vec3(.54f,-.48f,-.729f));
   // The two models have different palm lengths. Use their actual middle
   // knuckle and second phalanx rather than rotating one rigid finger fan.
   vec3 finger=female?vec3(s*.48189f,.96283f,.24214f):vec3(s*.54947f,1.02577f,.29429f);
   vec3 tip=female?vec3(s*.488967f,.93764f,.26092f):vec3(s*.557844f,.99777f,.31829f);
   auto plane=basis(finger-arm.tip,vec3(-s*.02868f,.0328f,.05989f));
   // The index side dips into a key. The other hand spans a 41 mm
   // packet with the pads against its face and the thumb on the edge.
   auto reach=side?basis(Z-Y*(.097f+.058f*tap)-X*.162f,X-Y*.275f):
                   basis(Z-Y*(female?.214f:.17945f),-X);
   auto hand=reach*transpose(plane);
   pose[j+2]=place(hand,arm.tip,wrist);
   float grip=side?.244f+.069f*tap:female?.5376f:.6534f;
   auto curl=mat3(rotate(mat4(1),grip,X))*hand;
   pose[j+3]=place(curl,finger,pose[j+2]*vec4(finger,1));
   auto pad=mat3(rotate(mat4(1),side?.386f:.606f,X))*curl;
   pose[22+side]=place(pad,tip,pose[j+3]*vec4(tip,1));
   if(!side){
    vec3 thumb=female?vec3(.441008f,1.00498f,.21147f):vec3(.501114f,1.07372f,.25548f);
    vec3 turn=female?vec3(.053f,-.302f,.154f):vec3(.11f,-.129f,.354f);
    auto roll=mat3(rotate(mat4(1),length(turn),normalize(turn)));
    pose[24]=place(roll*hand,thumb,pose[j+2]*vec4(thumb,1));
    item=wrist+(female?vec3(.0009f,-.087f,.06565f):vec3(.00224f,-.086f,.07935f));
   }
  }
 }
 // Spread pronation between elbow and wrist. Concentrating a quarter
 // turn at the palm collapses the forearm where the two weights meet.
 // The elbow, palm, scan target and contact fingertips stay fixed.
 void forearmRoll(Mesh&m,size_t start,const Cycle&rig,const mat3&axes,bool female)const{
  struct Roll{vec3 root,axis;float length,angle;};
  Roll roll[2];
  for(int side:{0,1}){
   auto arm=anatomy::arm(female,side?-1.f:1.f);
   auto axis=unit(arm.tip-arm.hinge),across=unit(cross(axis,X));
   int j=side?13:6;
   auto turned=transpose(mat3(pose[j]))*(mat3(pose[j+1])*across);
   roll[side]={arm.hinge,axis,distance(arm.tip,arm.hinge),
               std::atan2(dot(cross(across,turned),axis),dot(across,turned))};
  }
  auto&body=rig.mesh[0][Cycle::Body].samples;
  for(size_t i=0;i<body.size();i++){
   auto&s=body[i];
   int j=(s.a==6||s.a==13)?s.a:s.b;
   if(j!=6&&j!=13)continue;
   auto&bend=roll[j==13];
   auto q=s.p-bend.root;
   float t=smoothstep(.096f,.954f,dot(q,bend.axis)/bend.length);
   if(t<.001f)continue;
   float angle=t*bend.angle;
   auto turn=mat3(rotate(mat4(1),angle,bend.axis));
   float weight=s.a==j?1.f-s.w:s.w;
   auto world=axes*mat3(pose[j]);
   auto&v=m.v[start+i];
   v.pos+=world*((turn*q-q)*weight);
   vec3 normal=world*(turn*s.n)*weight;
   int joint=s.a==j?s.b:s.a;
   normal+=axes*(mat3(pose[joint])*s.n)*(1.f-weight);
   v.normal=packSnorm4x8(vec4(unit(normal),0));
  }
 }
 void draw(const Crowd&crowd,const FixtureMesh&counter,u32 id,bool female,int lod,float phase)const{
  auto&room=counter.room;auto&m=counter.m;
  vec3 base=counter.attendant();
  auto axes=mat3(counter.r,Y,counter.n);
  u32 shirt=room.seven?0x086351:room.tech()?0x315e89:room.trade==Beauty?0x834663:
            room.supermarket?room.colors.bg:room.boutique()?0x303139:0x3f5154;
  size_t start=m.v.size();
  crowd.people[female].draw(m,base,axes,phase,id,female,lod,Cycle::Idle,0,false,&pose,shirt);
  if(!lod)forearmRoll(m,start,crowd.people[female],axes,female);
  m.pane(base+Y*.017f,counter.r*.621f,counter.n*.514f,{0x15120e,SHADOW,1});
  if(lod<2){
   // Anchor the enamel name plate to the chest, including the slight
   // turn towards the register. A retail uniform has a clipped badge.
   mat4x3 chest=axes*pose[2];
   vec3 q=base+chest*vec4(.078f,female?1.237f:1.319f,female?.178f:.145f,1);
   mat3 rotation=mat3(chest);
   vec3 right=unit(rotation*vec3(1,0,female?-.161f:-.041f));
   vec3 up=unit(rotation*vec3(0,1,female?-.267f:-.166f));
   vec3 normal=unit(cross(right,up));
   m.box3(q,right*.087f,up*.036f,normal*.012f,0xf6ebd9);
   m.rect(q+normal*.007f-up*.009f,right*.087f,up*.008f,room.seven?0xf06722:shirt);
   m.rect(q+normal*.008f+up*.005f,right*.058f,up*.005f,0x354147);
  }
  vec3 center=base+axes*item;
  float w=.083f,h=.094f,d=.041f;
  bool pack=room.trade==Grocery||room.trade==Pharmacy||room.trade==Beauty;
  if(pack){
   int cell=room.trade==Grocery?22+int(id%11):44+int(id%11);
   m.box(center,counter.r,w,h,d,wrapper(cell));
   print(m,center+counter.n*(d*.5f+.002f),counter.r*w,Y*h,cell,.143f);
   if(!lod){
    // Seen past the clerk, the reverse carries a paper ingredient
    // panel and striped barcode. Keep it flush with the folded packet.
    auto back=center-counter.n*(d*.5f+.0007f);
    m.rect(back-Y*.006f,-counter.r*.056f,Y*.057f,0xf6edda);
    for(int k=0;k<4;k++){
     auto p=back-counter.n*.0006f+Y*(.017f-k*.006f);
     m.rect(p,-counter.r*(.031f+.004f*((k+cell)%5)),Y*.002f,0x414044);
    }
    for(int k=-9;k<=9;k++){
     auto p=back-counter.n*.0006f+counter.r*(.00228f*k)-Y*.019f;
     m.rect(p,-counter.r*(k%3?.0011f:.0018f),Y*.017f,0x22231e);
    }
    print(m,center+counter.r*(.5f*w+.0006f),-counter.n*d,Y*h,cell,.062f);
    for(float side:{-1.f,1.f})
     m.rect(back+Y*(side*.043f),-counter.r*w,Y*.005f,rgb(wrapper(cell))*.719f);
   }
  }else{
   m.box(center,counter.r,w,h,.008f,0xf5eddb);
   m.rect(center+counter.n*.006f,counter.r*.073f,Y*.021f,0x56352c);
  }
  // Pulse the scanner through the packet as it crosses the read line,
  // then show the result on the customer display and feed the receipt.
  float x=counter.tillX(),mid=counter.front-.329f;
  float sweep=1.f-smoothstep(.011f,.082f,abs(item.x-x-.36f));
  float t=fract(phase);
  if(pack&&t<.5f&&sweep>.025f)
   m.rect(center+counter.n*(d*.5f+.005f),counter.r*(w*.976f),Y*.005f,{0xff1a12,PLAIN,1.67f*sweep});
  if(room.seven&&counter.lod)
   convenience::Counter(m,counter.p,counter.r).sale(x,mid,id,counter.total(),t>.257f&&t<.849f);
  if(t>.257f&&t<.849f){
   counter.face(x,1.213f,mid+.021f,.329f,.205f,{0x143e47,PLAIN,.925f});
   counter.label(x,1.257f,mid+.024f,.277f,.048f,"TOTAL   HKD",0xa9dacc,.823f);
   counter.label(x,1.179f,mid+.024f,.257f,.071f,counter.total(),0xfffaeb,1.027f);
  }
  float feed=smoothstep(.628f,.751f,t)-smoothstep(.874f,.963f,t);
  if(feed>.013f){
   auto top=counter.at(x-.276f,1.156f,mid+.016f);
   vec3 strip=(Y*.126f+counter.n*.047f)*feed;
   m.rect(top+strip*.5f,counter.r*.088f,strip,0xf5f2e7);
   for(float row:{.21f,.31f,.41f,.59f,.71f})
    m.rect(top+strip*row+counter.n*.002f,counter.r*.062f,Y*.004f,0x796f63);
  }
 }
};
} // namespace retail
