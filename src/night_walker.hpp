#pragma once
#ifndef __EMSCRIPTEN__
#include "night_uniform.hpp"
#include "ferry_deck.hpp"

// Native filming helper for One Frame Ahead. The director supplies local
// seconds before each frame, including on stills and repeated samples.
namespace night_walker {
enum class Shot { None, Register, Notice, Crossing, Portrait, Reverse };
inline Shot shot=Shot::None;
inline float seconds=0;
inline void take(Shot scene,float localSeconds){
 shot=scene;seconds=max(0.f,localSeconds);
}
inline bool checkoutShot(){return shot==Shot::Register||shot==Shot::Notice;}
inline bool onBoard(){return shot==Shot::Portrait||shot==Shot::Reverse;}

// The clerk looks up from the keys, stops scanning and leans towards the
// prints beyond the scanner. Keep both wrists and the packet on the till.
inline bool checkout(const Crowd&extras,const retail::FixtureMesh&counter){
 if(counter.piece.id!=employee)return false;
 if(shot==Shot::Crossing)return true;
 if(!checkoutShot())return false;
 const auto&crowd=wardrobe::cast(extras);
 bool react=shot==Shot::Notice;
 float t=seconds;
 float phase=react?.753f+.094f*(1.f-exp(-t*1.7f)):.073f+.136f*t;
 retail::Cashier sale(crowd.people[0],false,phase,counter.tillX());
 if(react){
  float focus=smoothstep(.22f,1.19f,t),hold=smoothstep(1.43f,2.77f,t);
  auto&pose=sale.pose;
  vec3 neck=pose[4]*vec4(0,1.547f,.015f,1);
  auto tilt=rotate(rotate(rotate(mat4(1),.247f*focus-.052f*hold,Y),
                   .346f*focus-.066f*hold+.015f*sin(2.61f*t),X),-.083f*hold,Z);
  anatomy::pivot(pose[4],neck,mat3(tilt));
 }
 auto&m=counter.m;auto start=m.idx.size();
 sale.draw(crowd,counter,employee,false,0,phase);
 wardrobe::tailor(m,start);return true;
}

// The actor catches warm edge light from the fluorescent backstock
// cabinet, and cooler green light reflected from the register display.
inline vec3 till(){return {513.13464f,5.08274f,-23.30161f};}
inline vec3 across(){return {.98205876f,0,-.18857515f};}
inline void fill(vector<Light>&lights){
 if(!checkoutShot())return;
 auto r=across(),n=out(r);
 lights.push_back({till()+Y*1.769f-r*.527f-n*.354f,{.361f,.315f,.179f},1.53f});
 lights.push_back({till()+Y*1.243f-r*.219f+n*.472f,{.054f,.167f,.123f},1.37f});
}

// The same enamel badge as the register rig, attached to its rolled chest.
inline void figure(Mesh&m,const Crowd&crowd,vec3 p,vec3 d,float phase,Cycle::Clip clip,
                   const Cycle::Pose&pose,const anatomy::Ground* pavement=nullptr){
 auto start=m.idx.size();
 auto axes=mat3(cross(Y,d),Y,d);
 crowd.people[0].draw(m,p,axes,phase,employee,false,0,clip,0,false,&pose,shirt,pavement);
 wardrobe::tailor(m,start);
 mat4x3 chest=axes*pose[2];
 vec3 q=p+chest*vec4(.078f,1.319f,.145f,1);
 vec3 right=unit(mat3(chest)*vec3(1,0,-.041f)),up=unit(mat3(chest)*vec3(0,1,-.166f));
 vec3 normal=unit(cross(right,up));
 m.box3(q,right*.087f,up*.036f,normal*.012f,0xf6ebd9);
 m.rect(q+normal*.007f-up*.009f,right*.087f,up*.008f,0xf06722);
 m.rect(q+normal*.008f+up*.005f,right*.058f,up*.005f,0x354147);
}

inline vec3 frontage(){return {512.269f,5.081f,-21.263f};}
inline vec3 track(){return out(across());}
inline vec3 position(){
 return frontage()-across()*1.52f+track()*((seconds-2.5f)*1.145f);
}
inline bool reserved(vec3 p){
 if(shot!=Shot::Crossing)return false;
 vec3 q=p-frontage();
 // Keep the crossing lane open throughout the shot. Excluding only the
 // immediate capsule would make a passer-by pop away in the middle.
 return abs(q.y)<.96f&&abs(dot(q,track()))<6.45f&&abs(dot(q,across())+1.52f)<1.296f;
}
inline void walk(Mesh&m,const Crowd&extras,const anatomy::Ground&ground){
 if(shot!=Shot::Crossing)return;
 const auto&crowd=wardrobe::cast(extras);
 vec3 p=position();p.y=ground(p)+.013f;
 float phase=.122f+seconds*1.145f/1.30f;
 auto pose=Cycle::sample(crowd.people[0].motion[Cycle::Walk],phase);
 float glance=smoothstep(.47f,1.47f,seconds)-smoothstep(2.121f,3.719f,seconds);
 auto neck=pose[4]*vec4(0,1.55f,.015f,1);
 auto turn=rotate(rotate(mat4(1),-.235f*glance,Y),.081f+.027f*sin(2.87f*seconds),X);
 anatomy::pivot(pose[4],neck,mat3(turn));
 figure(m,crowd,p,track(),phase,Cycle::Walk,pose,&ground);
}

inline bool featured(const ferry::Spec&v,float distance){
 return onBoard()&&v.kind==ferry::Vessel::Star&&distance<13.f;
}
inline bool reserved(const ferry::Spec&v,float distance,vec3 p){
 return featured(v,distance)&&p.y<v.upper&&p.x>0&&abs(p.z-5.516f)<4.2f;
}
inline vec3 marker(){return {3.602f,ferry::spec(ferry::Vessel::Star).deck,6.081f};}

inline Cycle::Pose lean(const Cycle&rig,float phase){
 using namespace anatomy;
 auto pose=Cycle::sample(rig.motion[Cycle::Idle],phase);
 auto waist=pose[0]*vec4(0,.935f,.01f,1);
 float bend=.211f+.009f*sin(phase*6.28f);
 auto lean=rotate(rotate(mat4(1),bend,X),-.061f,Z);
 pivot(pose[1],waist,mat3(rotate(mat4(1),bend*.58f,X)));
 for(int j:{2,3,4})pivot(pose[j],waist,mat3(lean));
 vec3 neck=pose[4]*vec4(0,1.548f,.015f,1);
 float look=-.396f-.115f*smoothstep(.20f,.67f,phase);
 pivot(pose[4],neck,mat3(rotate(rotate(rotate(mat4(1),look,Y),-.111f,X),.093f,Z)));

 // The rail is an actual 45 mm tube at deck + 1.157 m. Reach it with
 // both hands. The fingers curl over the tube while the weight transfer
 // moves the elbows and shoulders independently of those two anchors.
 float rail=ferry::deck::sideWall(ferry::spec(ferry::Vessel::Star),false)-.119f-marker().x;
 for(int side:{0,1}){
  float s=side?-1.f:1.f;
  auto limb=arm(false,s);
  int j=side?12:5;
  auto shoulder=pose[2]*vec4(limb.root,1);
  auto target=vec3(s*(side?.238f:.287f),1.233f,rail-(side?.077f:.075f));
  auto wrist=limb.solve(pose[j],pose[j+1],shoulder,target,{s*.324f,-.787f,-1});
  vec3 finger(s*.54947f,1.02577f,.29429f);
  auto palm=basis(finger-limb.tip,vec3(-s*.02868f,.0328f,.05989f));
  auto hand=basis(Z-X*(.169f*s)-Y*.047f,-X*s)*transpose(palm);
  pose[j+2]=place(hand,limb.tip,wrist);
  if(!side)pose[24]=pose[j+2];
  auto curl=mat3(rotate(mat4(1),1.06f,X))*hand;
  pose[j+3]=pose[22+side]=place(curl,finger,wrist+hand*(finger-limb.tip));
 }
 return pose;
}
inline void aboard(Mesh&m,const Crowd&extras,const ferry::Spec&v,float distance){
 if(!featured(v,distance)||shot!=Shot::Portrait)return;
 const auto&crowd=wardrobe::cast(extras);
 float phase=.147f+seconds*.126f;
 auto pose=lean(crowd.people[0],phase);
 figure(m,crowd,marker(),X,phase,Cycle::Idle,pose);
}
inline void fill(vector<Light>&lights,const ferry::Spec&v,float distance,const mat4&frame){
 if(!featured(v,distance))return;
 auto point=[&](vec3 p){return vec3(frame*vec4(p,1));};
 lights.push_back({point(marker()+vec3(-.43f,2.24f,.56f)),{.264f,.158f,.071f},2.12f});
 lights.push_back({point(marker()+vec3(.69f,1.76f,-.663f)),{.079f,.173f,.238f},2.51f});
}

inline void lens(Camera&cam,const mat4&frame,vec3 eye,vec3 target,float fov){
 cam.eye=vec3(frame*vec4(eye,1));cam.dir=unit(mat3(frame)*(target-eye));
 cam.nearPlane=.045f;cam.fov=fov;cam.roll=0;cam.interior=0;
}
inline void camera(Camera&cam,const mat4&frame=mat4(1)){
 float t=seconds;
 if(shot==Shot::Portrait){
  auto p=marker();
  float push=smoothstep(0.f,4.73f,t);
  lens(cam,frame,p+vec3(-2.104f+.192f*push,1.606f,-.187f+.041f*push),p+vec3(.21f,1.411f,-.214f),29.5f);
 }else if(shot==Shot::Reverse){
  float spin=smoothstep(.592f,2.927f,t);
  vec3 eye=marker()+vec3(.158f-.182f*spin,1.632f+.036f*spin,-.056f*sin(PI*spin));
  vec3 aim=vec3(3.0275f,2.161f,5.516f)-eye;
  float yaw=mix(.063f,atan(aim.z,aim.x),spin);
  float pitch=mix(-.037f,atan(aim.y,length(flat(aim))),smoothstep(1.16f,3.071f,t));
  lens(cam,frame,eye,eye+vec3(cos(yaw)*cos(pitch),sin(pitch),sin(yaw)*cos(pitch)),50.f);
  cam.roll=-.048f*sin(PI*spin);
 }else if(shot==Shot::Crossing){
  vec3 origin=frontage(),d=track(),n=-across();
  lens(cam,mat4(1),origin+d*(-1.16f-.171f*t)+Y*1.427f+n*8.94f,
       origin+d*((t-2.5f)*.81f)+Y*1.664f+n*.16f,30.75f);
 }else if(checkoutShot()){
  auto at=[](float x,float y,float z){return till()+across()*x+Y*y+out(across())*z;};
  if(shot==Shot::Register){
   float u=smoothstep(0.f,5.f,t);
   lens(cam,mat4(1),at(-.417f+.027f*u,1.649f-.021f*u,-.548f+.046f*u),
        at(-.123f-.048f*u,1.381f,.242f-.038f*u),60.f+3.85f*u);
  }else{
   float u=smoothstep(0.f,3.f,t);
   lens(cam,mat4(1),at(.769f-.142f*u,1.607f-.045f*u,.879f+.091f*u),
        at(.028f,1.494f+.008f*u,.134f),41.f-.62f*u);
  }
 }
}
}
#endif
