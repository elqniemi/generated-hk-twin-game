#include "night_walker.hpp"
#include <iostream>

namespace {
using namespace night_walker;
void check(bool value,const char*why){
 if(!value)throw std::runtime_error(why);
}
void validate(const Mesh&m){
 int tape=0;
 for(auto&v:m.v){
  check(std::isfinite(length(v.pos)),"invalid actor vertex");
  if(v.color==Paint(0xc33220,Cycle::Cloth).pack())++tape;
 }
 check(tape>80,"missing shoulder stripes");
 for(auto j:m.idx)check(j<m.v.size(),"invalid actor index");
}
void film(){
 Crowd extras;extras.load();
 auto&rig=wardrobe::cast(extras).people[0];
 for(auto&piece:rig.mesh[0]){
  check(piece.samples.size()<65536,"actor exceeded packed index");
  for(auto index:piece.indices)check(index<piece.samples.size(),"invalid rest index");
 }
 Cycle::Look clerk(employee,false);
 check(clerk.glasses&&clerk.hair==Cycle::Crop,"changed clerk identity");
 auto&v=ferry::spec(ferry::Vessel::Star);
 auto origin=marker();float floor=0;
 check(ferry::support(v,origin,origin,floor)&&abs(floor-origin.y)<.001f,"clerk is outside the aisle");
 auto seat=ferry::seats(v).at(89).p;
 check(!ferry::occupied(v,89),"reveal seat has a passenger");
 mat4 frame(vec4(Z,0),vec4(Y,0),vec4(X,0),vec4(493,1,2861,1));
 Camera cam;Mesh m;
 take(Shot::None,0);
 auto before=cam.dir;night_walker::camera(cam,frame);
 check(cam.dir==before&&!reserved(seat)&&!reserved(v,4,seat),"inactive filmmaker changed gameplay");
 float near=1e6f,far=0;
 auto rail=vec2(ferry::deck::sideWall(v,false)-.119f,v.deck+1.157f);
 auto&skin=rig.mesh[0][Cycle::Body].samples;
 for(int k=0;k<120;++k){
  float t=k/24.f;
  take(Shot::Portrait,t);night_walker::camera(cam,frame);
  m.clear();aboard(m,extras,v,length(origin));validate(m);
  check(reserved(v,7,seat)&&!reserved(v,7,seat+Y*3.f),"wrong deck reserved");
  check(!reserved(ferry::spec(ferry::Vessel::HKKF),7,seat),"unrelated sailing changed");
  float d=distance(cam.eye,vec3(frame*vec4(origin+Y*1.6f,1)));
  check(d>=1.8f&&d<=2.5f,"camera outside the rear shoulder shot");
  float wrist[2]={100.f,100.f};
  for(size_t i=0;i<skin.size();++i){
   const auto&s=skin[i];
   if(s.slot!=Cycle::Skin||abs(s.p.x)<.485f)continue;
   auto&gap=wrist[s.p.x>0];
   gap=min(gap,distance(vec2(m.v[i].pos),rail));
  }
  for(float gap:wrist){
   near=min(near,gap);far=max(far,gap);
   check(gap>.018f&&gap<.031f,"hand missed or penetrated the gallery rail");
  }
  take(Shot::Reverse,t);night_walker::camera(cam,frame);
  m.clear();aboard(m,extras,v,6);
  check(m.v.empty(),"first-person reverse shows a second clerk");
  if(k==0)check(dot(cam.dir,Z)>.98f,"reverse does not start on the water");
  if(k==119){
   auto cushion=vec3(frame*vec4(seat+.511f*Y,1));
   check(dot(cam.dir,unit(cushion-cam.eye))>.9998f,"reverse missed the print seat");
  }
  take(Shot::Crossing,t);night_walker::camera(cam);
  check(reserved(position())&&!reserved(position()+Y*3.1f),"street reservation reached another floor");
  anatomy::Ground ground=[](vec3){return 5.08f;};
  m.clear();walk(m,extras,ground);validate(m);
  float heel=100;
  for(size_t i=0;i<skin.size();i++)if(skin[i].slot==Cycle::Trim)
   heel=min(heel,m.v[i].pos.y-ground(m.v[i].pos));
  check(heel>-.021f&&heel<.054f,"feet left the pavement");
 }
 std::cout<<"120 frames per action, hand clearance from rail axis "<<near<<" to "<<far<<" m\n";
}
}
int main(){
 try{film();}
 catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
