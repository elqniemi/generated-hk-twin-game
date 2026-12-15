#include "night_walker.hpp"
#include "keepsake.hpp"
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
void recognitionModel(const Crowd&extras,const Cycle&rig){
 // The crop is open along the hairline. A missed shared midpoint
 // would leave a second seam with its own floating strip of fringe.
 auto boundary=[](const Cycle::Piece&hair){
  map<pair<u16,u16>,int> uses;
  for(size_t i=0;i<hair.indices.size();i+=3)for(int j=0;j<3;j++){
   auto a=hair.indices[i+j],b=hair.indices[i+(j+1)%3];
   check(a!=b&&a<hair.samples.size()&&b<hair.samples.size(),"invalid crop edge");
   check(++uses[{min(a,b),max(a,b)}]<=2,"overlapping crop triangles");
  }
  return std::count_if(uses.begin(),uses.end(),[](auto&edge){return edge.second==1;});
 };
 auto crop=extras.people[0].mesh[0][Cycle::Crop];
 auto open=boundary(crop);
 check(open>0,"missing hairline");
 for(int k=0;k<2;k++){
  recognition::smoothCrop(crop);
  open*=2;
  check(boundary(crop)==open,"subdivision split the scalp seam");
 }
 auto&close=recognition::actor(extras);
 auto&mesh=close.crowd.people[0].mesh[0];
 check(!close.wisps.empty(),"missing hair coverage");
 for(auto&w:close.wisps){
  check(std::isfinite(length(w.root+w.d+w.bend))&&w.width>0&&w.width<.002f,"invalid hair ribbon");
 }
 check(mesh[Cycle::Body].samples.size()==rig.mesh[0][Cycle::Body].samples.size(),
       "recognition rig no longer shares the clerk's facial controls");
 for(auto part:{Cycle::Crop,Cycle::Specs}){
  auto&piece=mesh[part];
  check(piece.samples.size()>rig.mesh[0][part].samples.size()&&piece.samples.size()<65536,
        "lost close detail or exceeded packed index");
  for(auto index:piece.indices)check(index<piece.samples.size(),"invalid close accessory index");
  for(auto&v:piece.samples)check(std::isfinite(length(v.p))&&length(v.n)>.6f,"invalid close accessory");
 }
}
void counterShot(const Crowd&extras,const Cycle&rig){
 // Build the ordinary Mong Kok fixtures. The measured branch uses the
 // same aisle widths, keyboard and scanner positions in every film take.
 retail::Lot lot;
 lot.p={512.26855f,5.080743f,-21.26264f};lot.r=out(across());lot.n=out(lot.r);
 lot.width=5.02214f;lot.depth=10.3765f;lot.front=lot.ceiling=3.391f;
 lot.seven=true;lot.name="7-Eleven";lot.setDoor(.71357f);
 retail::Plan branch(lot);
 auto it=std::find_if(branch.furniture.begin(),branch.furniture.end(),
    [](auto&p){return p.kind==retail::Fixture::Checkout;});
 check(it!=branch.furniture.end(),"branch lost its counter");
 auto desk=*it;desk.id=employee;
 Mesh m;Camera cam;
 retail::FixtureMesh counter(m,branch,desk,2);
 check(distance(counter.attendant(),till())<.001f&&counter.staffed(),"till mark moved");
 auto&face=rig.mesh[0][Cycle::Body].samples;
 keepsake::Site strip(keepsake::Shot::Checkout);
 auto worldToPrint=transpose(strip.paper());
 for(auto shot:{Shot::Register,Shot::Strip,Shot::Notice}){
  int frames=shot==Shot::Register?50:shot==Shot::Notice?30:60;
  vec3 last{};
  vector<vec3> fringe;
  for(int j=0;j<=frames;j++){
   float seconds=j*.1f;
   take(shot,seconds);night_walker::camera(cam);
   if(shot==Shot::Strip)
    keepsake::camera(cam,keepsake::Shot::Checkout,mat4(1),smoothstep(.04f,4.25f,seconds));
   m.clear();
   check(checkout(extras,counter),"lost clerk in a checkout take");
   validate(m);
   int glass=0,hair=0;
   for(auto i:m.transparent){
    check(i<m.v.size(),"invalid transparent actor index");
    auto&v=m.v[i];
    if((v.color>>24)==47&&v.emit>.5f)glass++;
    if((v.color>>24)==SHADOW&&v.emit==2.f)hair++;
   }
   if(shot==Shot::Notice)check(glass>=2*120*3&&hair,"lost prescription glass or hair coverage");
   else check(!glass&&!hair,"close optics leaked into another setup");
   for(auto&v:m.v){
    check(distance(cam.eye,v.pos)>cam.nearPlane,"actor passed through lens");
    if(abs(v.pos.y-strip.center.y)>.021f)continue;
    auto q=worldToPrint*(v.pos-strip.center);
    check(abs(q.x)>.118f||abs(q.z)>.027f,"clerk clipped the print");
   }
   if(shot==Shot::Register){
    vec3 q=cam.eye-till();
    check(dot(q,out(across()))>-.263f&&abs(dot(q,across()))<desk.w*.49f,"lens in steamer or side wall");
   }
   if(shot!=Shot::Notice)continue;
   // The viewpoint moves relative to each wisp. Its filtered edges
   // may widen, but the fibre must remain continuous through the nod.
   size_t tips=0;
   for(auto&v:m.v)if((v.color>>24)==SHADOW&&v.emit==2.f&&v.uv.x==0.f){
    check(v.uv.y>=.75f&&v.uv.y<=1.f,"hair coverage outside the falloff");
    if(!j)fringe.push_back(v.pos);
    check(tips<fringe.size()&&distance(fringe[tips],v.pos)<.045f,"fringe jumped");
    fringe[tips++]=v.pos;
   }
   check(tips&&tips==fringe.size(),"transient hair topology");
   cam.update(16.f/9);
   vec3 gaze[2]{};
   int count[2]{};
   for(size_t i=0;i<face.size();i++){
    auto&p=face[i];
    if(p.slot!=Cycle::Eye||p.n.z<.999f)continue;
    int side=p.p.x>0;
    gaze[side]+=m.v[i].pos;
    ++count[side];
   }
   check(count[0]&&count[1],"missing pupils");
   for(int eye=0;eye<2;eye++){
    gaze[eye]/=count[eye];
    auto p=cam.vp*vec4(gaze[eye]-cam.eye,1.f);
    check(p.w>cam.nearPlane&&abs(p.x)<.75f*p.w&&abs(p.y)<.64f*p.w,"eyes outside close up");
   }
   float gap=distance(gaze[0],gaze[1]);
   check(gap>.055f&&gap<.069f,"eye positions diverged");
   if(j)check(distance(last,gaze[1])<.034f,"pupil movement discontinuity");
   last=gaze[1];
  }
 }
 // At the real counter the scene already contains geometry before the
 // actor. Verify both index buffers against a standalone performance.
 take(Shot::Notice,2.625f);
 Mesh loaded;
 loaded.tri(X,Y,Z,0xffffff);
 retail::FixtureMesh placed(loaded,branch,desk,2);
 m.clear();checkout(extras,counter);checkout(extras,placed);
 wardrobe::Portrait photo;
 if(photo.pixels&&photo.w>=64&&photo.h>=64){
  auto count=std::count_if(m.v.begin(),m.v.end(),[](auto&v){return (v.color>>24)==Cycle::Flesh;});
  check(count>65535,"skin refinement did not reach the 32-bit film mesh");
 }
 check(loaded.v.size()==m.v.size()+3&&loaded.idx.size()==m.idx.size()+3&&
       loaded.transparent.size()==m.transparent.size(),"refinement discarded surrounding geometry");
 check(loaded.v[0].pos==X&&loaded.idx[0]==0&&loaded.idx[2]==2,"refinement overwrote a fixture");
 for(size_t i=0;i<m.idx.size();i++)check(loaded.idx[i+3]==m.idx[i]+3,"skinned triangle offset");
 for(size_t i=0;i<m.transparent.size();i++)check(loaded.transparent[i]==m.transparent[i]+3,"lens or fringe offset");
}
void photographs(){
 for(auto shot:{keepsake::Shot::Checkout,keepsake::Shot::Ferry}){
  keepsake::Stock paper(shot);
  auto m=paper.print();
  check(m.idx.size()>4200*3&&m.idx.size()<6800*3,"print geometry changed");
  for(auto j:m.idx)check(j<m.v.size(),"invalid photographic mesh");
  if(paper.deck){
   auto mesh=paper.penumbra();
   auto toSeat=transpose(paper.axes)*paper.paper();
   check(mesh.idx.size()==18,"shadow should contact three slats");
   for(size_t j=0;j<mesh.idx.size();j+=3){
    int slat=0;
    for(int k=0;k<3;k++){
     vec3 q=toSeat*mesh.v.at(mesh.idx[j+k]).pos;
     if(!k)slat=int(round(q.x/.064f));
     check(abs(slat)<=1&&abs(q.x-.064f*slat)<.0258f,"shadow spans the air gap");
    }
   }
  }
  mat4 f=shot==keepsake::Shot::Ferry?mat4(vec4(Z,0),vec4(Y,0),vec4(X,0),vec4(493,1,2861,1)):mat4(1);
  auto center=vec3(f*vec4(paper.center,1));
  vec3 last{};Camera cam;
  for(int i=0;i<=120;i++){
   keepsake::camera(cam,shot,f,i/120.f);cam.update(16.f/9);
   if(i)check(distance(last,cam.eye)<.048f,"print camera jumped");
   last=cam.eye;
   for(float x:{0.f,1.f})for(float y:{0.f,1.f}){
    auto q=center+mat3(f)*paper.paper()*paper.surface({x,y})-cam.eye;
    auto p=cam.vp*vec4(q,1.f);
    check(p.w>cam.nearPlane,"print crossed near plane");
    if(i==120)check(abs(p.x)<p.w&&abs(p.y)<p.w,"print cut off at end of dolly");
   }
  }
 }
}
void film(){
 Crowd extras;extras.load();
 auto&rig=wardrobe::cast(extras).people[0];
 for(auto&piece:rig.mesh[0]){
  check(piece.samples.size()<65536,"actor exceeded packed index");
  for(auto index:piece.indices)check(index<piece.samples.size(),"invalid rest index");
 }
 recognitionModel(extras,rig);counterShot(extras,rig);photographs();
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
 try{db.init();film();}
 catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
