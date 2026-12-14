#pragma once
namespace cameraMode {
 enum { Eyes, Tape, Body, Film, Count };
 inline const char* name[]={"Eyes","Camcorder","Body cam","35 mm"};
 inline bool optical(int mode){return mode==Body||mode==Film;}
}

// Lens and emulsion defects belong to the finished frame. They should
// neither change ray reconstruction nor accumulate in the TAA history.
struct Optics {
 Shader lens;
 GLuint target=0,image=0;
 int width=0,height=0;
 float wet=0,previous=-1;
 void weather(int mode,float now,float rain){
  if(mode==cameraMode::Eyes){wet=0;previous=-1;return;}
  if(previous<0||now<previous||now-previous>2.5f)wet=rain;
  // Simulated time, independent of resolution, sample count and fps.
  // Stop depositing indoors. Water already on the lens runs off.
  else wet=mix(wet,rain,1.f-exp((previous-now)*(rain>wet?1.9f:1.55f)));
  previous=now;
 }
 void prepare(int mode,int w,int h){
  if(!cameraMode::optical(mode)){
   if(target){
    glDeleteFramebuffers(1,&target);glDeleteTextures(1,&image);
    target=image=0;width=height=0;
   }
   return;
  }
  if(!lens.id){
   lens.init("full.vert","optics.frag");
   lens.use();lens.set("source",6);
  }
  if(!target){glGenFramebuffers(1,&target);glGenTextures(1,&image);}
  if(w==width&&h==height)return;
  width=w;height=h;
  glActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_2D,image);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glBindFramebuffer(GL_FRAMEBUFFER,target);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,image,0);
  if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
   throw std::runtime_error("Camera image buffer unavailable");
 }
 template<class Engine>
 void finish(Engine&r){
  if(!target)return;
  glBindFramebuffer(GL_FRAMEBUFFER,0);glActiveTexture(GL_TEXTURE6);
  glBindTexture(GL_TEXTURE_2D,image);lens.use();
  lens.set("lens",r.lens);lens.set("time",r.visualTime());lens.set("day",r.climate().day);
  lens.set("wetLens",wet);
  lens.set("size",vec2(width,height));lens.set("readout",r.readout);
  r.fullscreen();
 }
};
