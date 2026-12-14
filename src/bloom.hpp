#pragma once
// Split out bright pixels before downsampling. Thresholding an ordinary
// scene mip loses the energy from thin shop lettering and vehicle lights.
// The pyramid occupies a third of one colour buffer, independent of how
// many radii are sampled. Render-scale changes reuse the framebuffer.
struct Bloom {
 Shader extract;
 GLuint target=0,pyramid=0;
 int width=0,height=0;
 bool floating=false;
 void release(){
  if(!target)return;
  glDeleteFramebuffers(1,&target);glDeleteTextures(1,&pyramid);
  target=pyramid=0;width=height=0;
 }
 template<class Engine>
 void gather(Engine&r){
  if(r.quality<2){
   release();
   return;
  }
  if(!extract.id){
   extract.init("full.vert","bloom.frag");
   extract.use();extract.set("scene",6);
  }
  if(!target){glGenFramebuffers(1,&target);glGenTextures(1,&pyramid);}
  glBindFramebuffer(GL_FRAMEBUFFER,target);
  glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D,pyramid);
  int w=(r.w+1)/2,h=(r.h+1)/2;
  if(width!=w||height!=h||r.hdr!=floating){
   width=w;height=h;floating=r.hdr;
   glTexImage2D(GL_TEXTURE_2D,0,floating?GL_RGBA16F:GL_RGBA8,w,h,0,GL_RGBA,
                floating?GL_HALF_FLOAT:GL_UNSIGNED_BYTE,nullptr);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
   glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,pyramid,0);
   if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
    throw std::runtime_error("Light scatter framebuffer incomplete");
  }
  glViewport(0,0,w,h);
  extract.use();extract.set("pixel",vec2(1.f/r.w,1.f/r.h));
  float threshold=mix(.415f,.884f,r.climate().day);
  extract.set("threshold",floating?threshold:min(.573f,threshold));
  r.fullscreen();
  glGenerateMipmap(GL_TEXTURE_2D);
 }
};
