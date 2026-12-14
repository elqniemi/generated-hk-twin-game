#pragma once
#include "driving_motion.hpp"
#include "macchina_car.hpp"
#include "driving_mirrors.hpp"

namespace driving_detail {
// The exhibit remains a single static mesh. On the road, keep expensive
// surfaces in local GPU buffers and articulate them with rigid transforms.
struct Model {
 GPU body,wheels[4],wheel,helmet,driver,lamps,contact;
 Mesh live,shadow;
 Mirrors mirrors;
 void release(){
  mirrors.release();for(auto&w:wheels)w.release();
  body.release();wheel.release();helmet.release();driver.release();lamps.release();contact.release();
 }
 static mat4 pivot(vec3 p,float angle,vec3 axis){
  return translate(rotate(translate(mat4(1),p),angle,axis),-p);
 }
 static void finish(Mesh&m,GPU&buffer){
  // The cafe shader encodes enamel roughness in E. Outdoors this channel
  // is emission. Keep a little fill on the white paint in deep street shade.
  auto paint=[](auto&v){
   if((v.color>>24)==77)v.emit=.063f;
  };
  for(auto&v:m.v)paint(v);
  for(auto&b:m.boxes)paint(b);
  buffer.upload(m);
 }
 void build(){
  Mesh chassis,rims[4],controls,head;
  macchina::racecarParts(chassis,rims,&controls);
  // Replace the flat display shadows with road-conforming contacts.
  chassis.transparent.clear();
  // Print the reverse face of the rear flap for the chase view. The
  // underside follows the cambered foil instead of a floating nameplate.
  macchina::car_detail::mclaren(chassis,[](float z,float y){
   float t=.19f+y*8.6f;
   return vec3(2.222f+.101f*t,.897f+.095f*t-.036f*t*(1-t)-.034f*sqrt(t)*(1-t),-z);
  },0,0,.62f,.086f,false);
  finish(chassis,body);finish(controls,wheel);
  for(int j=0;j<4;j++)finish(rims[j],wheels[j]);
  macchina::helmet(head);head.transparent.clear();finish(head,helmet);
 }
 static constexpr vec3 hub{-.425f,.582f,0};
 static vec3 column(){return unit(X+.25f*Y);}
 static void pilot(Mesh&m,mat4 steering,bool inside){
  Paint fabric(0xbe151b),reinforce(0x73151b),white(0xf6f2e7),hide(0x222127),seam(0x98989b);
  if(!inside){
   m.tube({-.13f,.23f,0},{-.078f,.551f,0},.133f,.158f,fabric,16);
   m.tube({-.078f,.551f,0},{-.108f,.62f,0},.152f,.10f,fabric,16);
   m.tube({-.109f,.614f,0},{-.127f,.704f,0},.093f,.092f,hide,14);
  }
  for(float s:{-1.f,1.f}){
   vec3 shoulder(-.087f,.54f,s*.129f),elbow(-.184f,.392f,.153f*s);
   vec3 wrist=vec3(steering*vec4(hub+vec3(.049f,.016f,s*.119f),1));
   elbow.y+=(wrist.y-.59f)*.41f;
   elbow.z=mix(elbow.z,wrist.z,.15f);
   m.tube(shoulder,elbow,.072f,.055f,fabric,12);
   m.tube(shoulder,mix(shoulder,elbow,.31f),.074f,.069f,white,12);
   vec3 cuff=mix(wrist,elbow,.31f);
   m.tube(elbow,cuff,.058f,.047f,fabric,12);
   m.tube(mix(wrist,elbow,.49f),mix(wrist,elbow,.46f),.052f,.052f,reinforce,12);
   m.tube(cuff,mix(cuff,wrist,.3f),.049f,.047f,white,12);
   m.tube(mix(cuff,wrist,.3f),wrist,.047f,.036f,hide,12);
   auto hand=[&](float x,float y,float z){return vec3(steering*vec4(hub+vec3(x,y,z*s),1));};
   m.tube(wrist,hand(.019f,.019f,.132f),.037f,.041f,hide,12);
   for(int i=0;i<4;i++){
    float y=.049f-.019f*i;
    vec3 a=hand(.028f,y,.134f),b=hand(.004f,y,.153f),c=hand(-.017f,y,.138f);
    m.tube(a,b,.012f,.011f,hide,8);m.tube(b,c,.011f,.0095f,hide,8);
    m.rod(a,hand(.016f,y,.145f),.0118f,i==0?white:seam,7);
   }
   m.tube(hand(.036f,.011f,.115f),hand(.008f,.041f,.097f),.017f,.012f,hide,9);
  }
 }
 static void dashboard(Mesh&m,const CarState&s){
  using namespace macchina::car_detail;
  vec3 n=column(),r=-Z,u=cross(n,r);
  auto screen=plane(hub+u*.067f-n*.053f,r,u);
  strip(m,screen,0x151c1c,-.064f,-.016f,.064f,.016f);
  auto digits=plane(hub+u*.067f-n*.052f,r,u);
  auto readout=[&](float x,float height,const string&text,u32 color){
   size_t start=m.v.size();
   label(m,digits,x,-.5f*height,height*.71f*text.size(),height,text,color);
   for(size_t i=start;i<m.v.size();i++)m.v[i].emit=1.48f;
  };
  readout(0,.021f,s.gear<0?"R":to_string(s.gear),0xffb449);
  readout(-.037f,.014f,to_string(int(abs(s.speed)*3.6f+.5f)),0xffeead);
  readout(.037f,.014f,to_string(int(s.rpm*.01f)),0xffeead);
  for(int j=0;j<9;j++)if(s.rpm>2550.f+j*1040.f)
   stud(m,hub+r*((j-4)*.012f)+u*.09f-n*.059f,n,.0033f,
    {j>=7?0xff2014u:j>=5?0xffab0au:0x42fa72u,PLAIN,2.4f},8);
 }
 static void tracks(Mesh&m,const Skids&marks){
  size_t first=m.idx.size();
  for(int j=1;j<marks.count;j++){
   auto&b=marks.latest(j-1);auto&a=marks.latest(j);
   float age=marks.clock-a.time;
   if(age>6.f)break;
   if(b.time-a.time>.18f||dist(a.center,b.center)>1.24f)continue;
   float opacity=.35f*a.strength*(1.f-smoothstep(2.f,6.f,age));
   if(opacity<.045f)continue;
   for(float side:{-1.f,1.f}){
    auto l=a.center+a.across*(side*.82f),r=b.center+b.across*(side*.82f);
    vec3 u=a.across*.14f,v=b.across*.14f;
    Surface::groundPoly(m,{l-u,l+u,r+v,r-v},{0x101115,73,opacity},.096f,1);
   }
  }
  m.transparent.insert(m.transparent.end(),m.idx.begin()+first,m.idx.end());m.idx.resize(first);
 }
 void lighting(Renderer&r,const CarState&s,const mat4&frame){
  auto& weather=presets[r.weather];
  bool braking=s.brake>.09f,wet=weather.rain>.3f;
  bool lit=s.active&&(braking||weather.day<.52f||wet);
  if(lit){
   live.clear();
   float bright=braking?2.36f:1.04f;
   for(int j=-3;j<=3;j++)for(int i=-3;i<=3;i++)
    live.rect({2.319f,.465f+j*.013f,i*.013f},Z*.010f,Y*.010f,{0xff2813,PLAIN,bright});
   if(r.quality)live.pane({2.329f,.465f,0},Z*.76f,Y*.57f,{0xff1608,88,bright*.24f});
   lamps.upload(live,GL_STREAM_DRAW);r.model(frame);r.draw(lamps);
  }
  r.global();
  shadow.clear();
  auto d=forward(s.yaw),right=out(d);
  if(s.deck){
   // The deck shadow follows the road grade independently of body roll.
   vec3 tangent=d*cos(s.pitch)+Y*sin(s.pitch);
   r.model(mat4(vec4(-tangent,0),vec4(cross(right,tangent),0),vec4(-right,0),vec4(s.p,1)));
   shadow.pane({.09f,.023f,0},-Z*2.7f,X*5.31f,{0x060809,SHADOW,2});
  }else{
   if(s.active&&s.view==0&&s.skids.count>1)tracks(shadow,s.skids);
   City::contact(shadow,s.p,d,2.55f,5.51f);
   for(int i=0;i<4;i++){
    auto a=s.axle(i);
    City::contact(shadow,db.floorPoint(s.p-d*a.x-right*a.z,.088f),d,.72f,.96f);
   }
   if(lit&&r.quality)City::lightPool(shadow,s.p-d*2.19f,-d,.61f,braking?2.9f:1.86f,
     {0xff200b,61,braking?.39f:.14f});
  }
  contact.upload(shadow,GL_STREAM_DRAW);r.draw(contact);r.global();
 }
 void draw(Renderer&r,const CarState&s,const Streets&map,const City*city){
  if(!s.active&&(r.cam.interior>.95f||distance(r.cam.eye,s.p)>95||
    !r.cam.intersects(s.p-vec3(2.7f,.5f,2.7f),s.p+vec3(2.7f,1.8f,2.7f))))return;
  if(!body.vao)build();
  mat4 basis=s.frame();r.world.use();
  if(s.active&&s.view==1&&city)mirrors.draw(r,s,map,*city,basis);
  r.model(basis);r.draw(body);
  for(int j=0;j<4;j++){
   vec3 point=s.axle(j);
   float steer=(j&1)?0.f:s.wheelAngle;
   // The inner front wheel traces a tighter radius than the outer.
   steer=atan(tan(steer)/(1.f+point.z*tan(steer)/s.base));
   mat4 pose=translate(basis,Y*s.suspension[j])*pivot(point,-steer,Y)*pivot(point,s.rotation[j],Z);
   r.model(pose);r.draw(wheels[j]);
  }
  mat4 steering=pivot(hub,-s.wheelAngle*2.64f,column());
  r.model(basis*steering);r.draw(wheel);
  if(s.active){
   if(s.view!=1){
    mat4 head=translate(basis,vec3(-.136f,.677f,0));
    head=rotate(head,-s.steer*.16f,Y);
    r.model(rotate(head,s.rollLoad.value*1.6f,X));r.draw(helmet);
   }
   live.clear();
   pilot(live,steering,s.view==1);
   if(s.view==1)dashboard(live,s);
   driver.upload(live,GL_STREAM_DRAW);r.model(basis);r.draw(driver);
  }
  lighting(r,s,basis);
 }
};
} // namespace driving_detail
