#pragma once
#include "macchina_fitout.hpp"
#include "citizens.hpp"
namespace macchina {
struct Gallery {
 GPU stock,figures;
 Shader finish,shadow;
 GLuint ambient=0,shadowTarget=0;
 static constexpr int directions=9;
 GLuint reflection=0,framebuffer=0,buffer=0;
 int level=-1,season=-1;
 u32 built=0;
 static constexpr vec3 probe{14.84f,1.691f,3.15f};
 void init(){
  if(finish.id)return;
  finish.init("world.vert","cafe.frag");finish.use();
  finish.set("surfaces",0);finish.set("letters",2);finish.set("roomView",3);
  finish.set("dome",12);finish.set("probe",probe);
  finish.set("transformed",0);finish.set("canopy",5);
  shadow.init("world.vert","cafe_depth.frag");
 }
 // A small light field for the fixed room. Project opaque furniture from a
 // disk of directions above the ceiling. At run time the separation between
 // an object and its receiver controls contact darkening. No frame history.
 void occlusion(Renderer&r){
  const int width=r.quality==3?1472:r.quality==2?1056:576,height=width*3/4;
  if(!ambient){glGenTextures(1,&ambient);glGenFramebuffers(1,&shadowTarget);}
  glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D_ARRAY,ambient);
  glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_DEPTH_COMPONENT16,width,height,directions,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_SHORT,nullptr);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glBindFramebuffer(GL_FRAMEBUFFER,shadowTarget);
  GLenum none=GL_NONE;glDrawBuffers(1,&none);glReadBuffer(GL_NONE);
  glViewport(0,0,width,height);shadow.use();
  shadow.set("eye",vec3(0));shadow.set("transformed",0);
  for(int j=0;j<directions;j++){
   float angle=j*PI*.25f;
   float x=2.f/24.f,y=2.f/18.f,k=j?(j%2?.63f:1.04f):0.f;
   mat4 projection(vec4(x,0,0,0),vec4(k*cos(angle)*x,k*sin(angle)*y,-.5f,0),
                   vec4(0,y,0,0),vec4(-16.94f*x,-5.1f*y,.55f,1));
   glFramebufferTextureLayer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,ambient,0,j);
   if(j==0&&glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
    throw std::runtime_error("Macchina light field unavailable");
   glClear(GL_DEPTH_BUFFER_BIT);shadow.set("vp",projection);stock.draw(shadow.loc("instanced"));
  }
  glBindFramebuffer(GL_FRAMEBUFFER,r.fbo);glViewport(0,0,r.w,r.h);finish.use();
 }
 // A colour cube taken from inside the room. Rebuild only at a change in
 // geometry or daylight. Exclude the animated figures from its six faces.
 void reflect(Renderer&r){
  const int width=r.quality==3?560:r.quality==2?384:192;
  if(!reflection){
   glGenTextures(1,&reflection);
   glGenFramebuffers(1,&framebuffer);glGenRenderbuffers(1,&buffer);
  }
  glActiveTexture(GL_TEXTURE3);
  glBindTexture(GL_TEXTURE_CUBE_MAP,reflection);
  for(unsigned i=0;i<6;i++)glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X+i,0,GL_RGBA8,width,width,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_WRAP_R,GL_CLAMP_TO_EDGE);
  glBindTexture(GL_TEXTURE_CUBE_MAP,0);
  glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);
  glBindRenderbuffer(GL_RENDERBUFFER,buffer);
  glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,width,width);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,buffer);
  glViewport(0,0,width,width);
  vec3 direction[]={X,-X,Y,-Y,Z,-Z},up[]={-Y,-Y,Z,-Z,-Y,-Y};
  finish.set("baking",1);finish.set("eye",probe);
  for(int i=0;i<6;i++){
   glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_CUBE_MAP_POSITIVE_X+i,reflection,0);
   if(i==0&&glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
    throw std::runtime_error("Macchina reflection buffer unavailable");
   float daylight=presets[r.weather].day;
   glClearColor(.18f+.53f*daylight,.195f+.59f*daylight,.213f+.63f*daylight,1.f);
   glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   finish.set("vp",perspective(PI*.5f,1.f,.036f,39.f)*lookAt(vec3(0),direction[i],up[i]));
   stock.draw(finish.loc("instanced"));
  }
  glBindFramebuffer(GL_FRAMEBUFFER,r.fbo);glBindRenderbuffer(GL_RENDERBUFFER,0);
  glViewport(0,0,r.w,r.h);glBindTexture(GL_TEXTURE_CUBE_MAP,reflection);
  glGenerateMipmap(GL_TEXTURE_CUBE_MAP);season=r.weather;
 }
 void visitors(Renderer&r,const Crowd&crowd,vec3 p){
  Mesh mesh;
  auto person=[&](vec3 at,vec3 dir,bool female,u32 id,Cycle::Clip pose,float rise=0,bool uniform=false){
   float d=distance(at,p);
   if(d<.42f||d>27.f)return;
   dir=unit(dir);
   crowd.people[female].draw(mesh,at,{out(dir),Y,dir},(uniform?(female?.217f:.159f):.273f)*r.time+id*.019f,id,female,
      Crowd::level(d*(r.quality>=2?1.f:1.75f)),pose,rise,uniform);
  };
  person({14.27f,.009f,9.004f},{-.22f,0,-1},true,8802,Cycle::Idle,0,true);
  person({12.92f,.009f,9.020f},{.16f,0,-1},false,8828,Cycle::Idle,0,true);
  person({14.72f,.009f,7.284f},{.116f,0,1},false,3741,Cycle::Seat,.335f);
  person({19.40f,.007f,1.01f},Z,true,5507,Cycle::Seat);
  person({19.40f,.007f,2.31f},-Z,false,8535,Cycle::Browse);
  person({21.31f,.007f,4.96f},-Z,true,2004,Cycle::Seat);
  person({23.19f,.007f,3.67f},Z,false,6752,Cycle::Browse);
  figures.upload(mesh,GL_STREAM_DRAW);
 }
 void render(Renderer&r,const Crowd&crowd){
  vec3 p=local(r.cam.eye);
  float near=length(p-clamp(p,vec3(3,-.48f,0),vec3(27.8f,4.44f,back)));
  if(near>322.f){
   if(level>=0){level=-1;season=-1;stock.release();figures.release();}
   return;
  }
  if(near>106.f&&!r.cam.intersects({1447,3,4310},{1481,9,4334}))return;
  int lod=near<16?2:near<(r.quality?39.f:26.f)?1:0;
  if(level!=lod||built!=seed){
   auto mesh=room::build(lod);
   stock.upload(mesh);level=lod;season=-1;built=seed;
  }
  init();
  r.uniforms(finish);
  if(lod>=1&&season!=r.weather&&r.quality){occlusion(r);reflect(r);}
  glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D_ARRAY,ambient);
  glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_CUBE_MAP,reflection);
  finish.set("eye",p);finish.set("vp",r.cam.vp*mat4(mat3(side,Y,depth)));
  finish.set("baking",lod>=1&&r.quality?0:1);
  int inst=finish.loc("instanced");
  r.triangles+=stock.draw(inst);r.draws+=2;
  if(stock.panes)r.glassQueue.push_back({&stock,matrix(),true});
  if(lod==2){
   visitors(r,crowd,p);
   r.triangles+=figures.draw(inst);r.draws+=int(figures.indices>0)+int(figures.cubes>0);
  }
  r.world.use();
 }
};
}
