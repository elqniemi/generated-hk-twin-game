#pragma once
#include "ozone_plan.hpp"
#include "render.hpp"

namespace ozone {
// The hotel room needs much finer indirect transport than a district.
// Solve once in room coordinates. The small GPU field is the only copy
// retained while the player is on this floor.
inline void lightField(Irradiance&v,const vector<Light>&lamps,int quality){
 int n=quality==3?84:quality==2?72:quality?56:40;
 float pitch=36.f/n;
 v.startGrid(n,2+int(ceil(4.31f/pitch)),pitch,{-18,-pitch,5},quality);
 for(int z=0;z<n;z++)for(int x=0;x<n;x++){
  vec3 p=v.position(x,0,z);
  if(abs(p.x)>width+.5f||p.z>rim+.52f||abs(p.x)+p.z>corner+.51f||p.z<liftZ-1)continue;
  v.column(x,z,-pitch,0,p.z>front?vec3(.183f,.162f,.142f):vec3(.149f,.131f,.153f));
  if(p.z<=front)v.column(x,z,3.911f,4.633f,vec3(.43f,.51f,.64f));
  if(p.z<liftZ||(p.z<back&&abs(p.x-liftX)>1.861f))
   v.column(x,z,0,4.25f,vec3(.193f,.139f,.182f));
  if(p.x>barLeft&&p.x<barRight){
   if(p.z<back+.55f)v.column(x,z,0,4.03f,vec3(.563f,.401f,.252f));
   if(p.z<barFront&&p.z>barFront-.731f)v.column(x,z,0,1.161f,vec3(.588f,.525f,.483f));
  }
  if(p.x>4.61f&&p.x<7.51f&&p.z<13.f)v.column(x,z,0,1.09f,vec3(.192f,.156f,.227f));
  for(auto seat:sofas){
   vec2 d=flat(p)-seat.p;
   float t=dot(d,seat.facing);
   if(abs(t)<.49f&&abs(dot(d,seat.tangent()))<seat.span()*.5f)
    v.column(x,z,0,t<-.27f?.869f:.474f,vec3(.194f,.102f,.087f));
  }
  for(auto q:columns)if(length(q-flat(p))<.539f)v.column(x,z,0,4.3f,vec3(.665f,.571f,.539f));
 }
 for(auto&lamp:lamps)v.illuminate(lamp);
 v.solve(Y,{},vec3(.038f,.041f,.073f));
}
struct LoungeLight {
 Shader finish;
 GLuint field=0,room=0,floor=0,frame=0,depth=0,blackCube=0;
 int season=-1,w=0,h=0,inst=0;
 static constexpr vec3 probe{-3.68f,1.594f,17.42f};
 LoungeLight()=default;
 LoungeLight(const LoungeLight&)=delete;
 LoungeLight&operator=(const LoungeLight&)=delete;
 ~LoungeLight(){release();}
 void release(){
  if(!field)return;
  GLuint list[]={field,room,floor,blackCube};glDeleteTextures(4,list);
  if(frame){glDeleteFramebuffers(1,&frame);glDeleteRenderbuffers(1,&depth);}
  field=room=floor=blackCube=frame=depth=0;w=h=0;season=-1;
 }
 static void filter(GLenum target,bool mip=false){
  glTexParameteri(target,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(target,GL_TEXTURE_MIN_FILTER,mip?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
  glTexParameteri(target,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(target,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  if(target!=GL_TEXTURE_2D)glTexParameteri(target,GL_TEXTURE_WRAP_R,GL_CLAMP_TO_EDGE);
 }
 void init(const vector<Light>&lamps,int quality){
  if(!finish.id){
   finish.init("world.vert","ozone.frag");finish.use();
   finish.set("surfaces",0);finish.set("letters",2);finish.set("irradiance",3);
   finish.set("roomView",5);finish.set("floorView",7);finish.set("probe",probe);
   finish.set("transformed",0);inst=finish.loc("instanced");
  }
  finish.use();
  if(!field){
   glGenTextures(1,&field);glGenTextures(1,&blackCube);
   // WebGL requires a complete, detached input even in the capture pass
   // where execution never samples roomView.
   glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_CUBE_MAP,blackCube);
   u32 clear=0;
   for(int i=0;i<6;i++)glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X+i,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,&clear);
   filter(GL_TEXTURE_CUBE_MAP);
  }
  Irradiance v;lightField(v,lamps,quality);
  glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_3D,field);filter(GL_TEXTURE_3D);
  glTexImage3D(GL_TEXTURE_3D,0,GL_RGBA8,v.width,v.width,v.height,0,GL_RGBA,GL_UNSIGNED_BYTE,v.pixels.data());
  finish.set("fieldOrigin",v.lower);finish.set("fieldScale",1.f/v.span());
  season=-1;
 }
 void target(int width,int height){
  if(!frame){glGenFramebuffers(1,&frame);glGenRenderbuffers(1,&depth);}
  glBindFramebuffer(GL_FRAMEBUFFER,frame);glBindRenderbuffer(GL_RENDERBUFFER,depth);
  if(width!=w||height!=h){
   w=width;h=height;
   glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);
   glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
  }
  glViewport(0,0,w,h);
 }
 void attach(GLenum target,GLuint id){
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,target,id,0);
  if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
   throw std::runtime_error("Lounge reflection buffer unavailable");
 }
 void photograph(Renderer&r,const GPU&scene){
  int size=r.quality==3?384:r.quality==2?256:144;
  target(size,size);
  glActiveTexture(GL_TEXTURE5);
  if(!room)glGenTextures(1,&room);
  glBindTexture(GL_TEXTURE_CUBE_MAP,room);
  for(unsigned i=0;i<6;i++)glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X+i,0,GL_RGBA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  filter(GL_TEXTURE_CUBE_MAP,true);glBindTexture(GL_TEXTURE_CUBE_MAP,blackCube);
  vec3 direction[]={X,-X,Y,-Y,Z,-Z},up[]={-Y,-Y,Z,-Z,-Y,-Y};
  finish.set("baking",2);finish.set("eye",probe);
  for(int j=0;j<6;j++){
   attach(GL_TEXTURE_CUBE_MAP_POSITIVE_X+j,room);
   glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   finish.set("vp",perspective(PI*.5f,1.f,.029f,50.f)*lookAt(vec3(0),direction[j],up[j]));
   scene.draw(inst);
  }
  glBindTexture(GL_TEXTURE_CUBE_MAP,room);glGenerateMipmap(GL_TEXTURE_CUBE_MAP);season=r.weather;
 }
 // Reflect about y=0 before applying the view matrix. Furniture and
 // figures move across a polished floor without a second city submission.
 void planar(Renderer&r,const GPU&scene,const GPU&people,vec3 eye,const mat4&vp){
  float scale=r.quality==3?.672f:r.quality==2?.512f:.331f;
  int width=max(16,int(r.w*scale)),height=max(16,int(r.h*scale));
  glActiveTexture(GL_TEXTURE7);
  if(!floor||w!=width||h!=height){
   if(!floor)glGenTextures(1,&floor);
   glBindTexture(GL_TEXTURE_2D,floor);
   glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
   filter(GL_TEXTURE_2D,true);
   glBindTexture(GL_TEXTURE_2D,r.tex[2]);
  }
  target(width,height);attach(GL_TEXTURE_2D,floor);
  glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  finish.set("baking",1);finish.set("eye",vec3(eye.x,-eye.y,eye.z));
  finish.set("vp",vp*mat4(mat3(X,-Y,Z)));
  glFrontFace(GL_CW);
  r.triangles+=scene.draw(inst)+people.draw(inst);
  r.draws+=int(scene.indices>0)+int(scene.cubes>0)+int(people.indices>0)+int(people.cubes>0);
  glFrontFace(GL_CCW);
  glBindTexture(GL_TEXTURE_2D,floor);glGenerateMipmap(GL_TEXTURE_2D);
 }
 void render(Renderer&r,const GPU&scene,const GPU&people){
  mat3 basis(east,Y,south);
  vec3 eye=transpose(basis)*(r.cam.eye-origin);
  mat4 vp=r.cam.vp*mat4(basis);
  r.uniforms(finish);finish.set("viewport",vec2(r.w,r.h));
  glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_3D,field);
  glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D,r.tex[2]);
  float sky=presets[r.weather].day;
  glClearColor(.088f+.451f*sky,.104f+.541f*sky,.18f+.618f*sky,1);
  bool seeFloor=eye.z<front+2.34f||dot(r.cam.dir,south)<.48f;
  if(r.quality&&season!=r.weather)photograph(r,scene);
  glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_CUBE_MAP,room?room:blackCube);
  if(r.quality&&seeFloor)planar(r,scene,people,eye,vp);
  glBindFramebuffer(GL_FRAMEBUFFER,r.fbo);glBindRenderbuffer(GL_RENDERBUFFER,0);
  glViewport(0,0,r.w,r.h);
  finish.set("baking",r.quality?(seeFloor?0:3):2);
  finish.set("eye",eye);finish.set("vp",vp);
  r.triangles+=scene.draw(inst)+people.draw(inst);
  r.draws+=int(scene.indices>0)+int(scene.cubes>0)+int(people.indices>0)+int(people.cubes>0);
  mat4 frame(basis);frame[3]=vec4(origin,1);
  if(scene.panes)r.glassQueue.push_back({&scene,frame,true});
  if(people.panes)r.glassQueue.push_back({&people,frame,true});
  glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D,r.depth);
  glClearColor(.055f,.065f,.08f,1);
  r.world.use();
 }
};
} // namespace ozone
