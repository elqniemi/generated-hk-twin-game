#pragma once
// Meter the HDR scene before lens scatter and film response. One fragment
// updates the eye response entirely on the GPU. Use a pair of universally
// renderable RGBA8 targets, even on WebGL without floating-point targets.
struct Exposure {
 Shader meter;
 GLuint tex[2]{},fbo[2]{};
 int previous=0,lastWeather=-1;
 float time=-1.f;
 vec3 eye{};
 bool enabled=!std::getenv("HARBOUR_NO_EXPOSURE");
 void init(){
  meter.init("full.vert","meter.frag");
  meter.use();meter.set("scene",6);meter.set("history",0);
  glGenFramebuffers(2,fbo);glGenTextures(2,tex);
  const u32 dark=0;
  glActiveTexture(GL_TEXTURE0);
  for(int i=0;i<2;i++){
   glBindTexture(GL_TEXTURE_2D,tex[i]);
   glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,&dark);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
   glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);
   glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[i],0);
   if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
    throw std::runtime_error("Light meter framebuffer incomplete");
  }
 }
 template<class Engine>
 bool sample(Engine&r){
  if(!enabled||r.climate().day>=.6f||r.cam.interior>.95f){
   lastWeather=-1;return false;
  }
  if(!meter.id)init();
  float now=r.visualTime();
  bool cut=lastWeather!=r.weather||time<0||now<time||r.temporal.still==1||
           len2(r.cam.eye-eye)>144.f;
  if(cut||time!=now){
   int next=previous^1;
   glBindFramebuffer(GL_FRAMEBUFFER,fbo[next]);glViewport(0,0,1,1);
   glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex[previous]);
   meter.use();
   meter.set("elapsed",cut?-1.f:clamp(now-time,0.f,.25f));
   meter.set("lod",max(1.f,log2(r.h/16.f)));
   r.fullscreen();
   previous=next;eye=r.cam.eye;time=now;lastWeather=r.weather;
  }
  glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex[previous]);
  return true;
 }
};
