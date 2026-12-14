#pragma once
// Jitter in projection space, integrate in display space. Keep the HUD and
// the walking camera out of the sample sequence. Teleports, seed changes
// and lens cuts always start a new history. No simulation tick is consumed
// by additional still samples.
struct Temporal {
 Shader resolve,present;
 GLuint colour[3]={},fbo[3]={};
 int w=0,h=0,write=1,phase=0,still=0,total=1;
 float shutter=0;
 int lastWeather=-1,lastQuality=-1,lastLens=-1;
 u32 lastSeed=0;
 bool enabled=true,active=false,valid=false;
 vec3 previousEye{},previousDirection{};
 mat4 stable{1},previousVP{1};
 float lastFov=0,lastInterior=0;
 void reset(){valid=false;phase=0;write=1;}
 void release(){
  if(!colour[0])return;
  glDeleteFramebuffers(3,fbo);glDeleteTextures(3,colour);
  std::fill_n(fbo,3,0);std::fill_n(colour,3,0);
  w=h=0;reset();
 }
 void allocate(int width,int height){
  if(w==width&&h==height)return;
  if(!resolve.id){
   resolve.init("full.vert","temporal.frag");resolve.use();
   resolve.set("nowColour",6);resolve.set("previous",1);resolve.set("depthTex",7);
   present.init("full.vert","present.frag");present.use();present.set("imageColour",6);
   present.set("depthTex",7);
  }
  if(!colour[0]){
   glGenTextures(3,colour);glGenFramebuffers(3,fbo);
  }
  w=width;h=height;
  glActiveTexture(GL_TEXTURE1);
  for(int j=0;j<3;j++){
   glBindTexture(GL_TEXTURE_2D,colour[j]);
   glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
   glBindFramebuffer(GL_FRAMEBUFFER,fbo[j]);
   glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,colour[j],0);
   if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
    throw std::runtime_error("Temporal history buffer unavailable");
  }
  glBindFramebuffer(GL_FRAMEBUFFER,0);reset();
 }
 // Each consecutive pair is centred on the pinhole. The first four
 // positions are a rotated grid. The next four fill its largest gaps.
 static vec2 sample(int frame){
  static constexpr vec2 offsets[]={
   {-.375f,-.125f},{.375f,.125f},{.125f,-.375f},{-.125f,.375f},
   {-.0625f,-.1875f},{.0625f,.1875f},{.3125f,-.4375f},{-.3125f,.4375f},
   {-.4375f,.1875f},{.4375f,-.1875f},{.1875f,.4375f},{-.1875f,-.4375f},
   {.21875f,-.03125f},{-.21875f,.03125f},{.40625f,.34375f},{-.40625f,-.34375f}};
  return offsets[frame&15];
 }
 template<class Engine>
 void begin(Engine&r){
  active=enabled&&r.quality>0&&r.lens!=cameraMode::Tape&&(!still||total>1);
  if(!active){reset();return;}
  auto&c=r.cam;
  allocate(r.sw,r.sh);
  if(lastLens!=r.lens||lastSeed!=seed||lastWeather!=r.weather||lastQuality!=r.quality||
     distance(previousEye,c.eye)>6.f||dot(previousDirection,c.dir)<.74f||
     abs(lastFov-c.fov)>9.f||abs(lastInterior-c.interior)>.5f||still==1)reset();
  lastLens=r.lens;lastSeed=seed;lastWeather=r.weather;lastQuality=r.quality;
  lastFov=c.fov;lastInterior=c.interior;
  stable=c.vp;
  vec2 jitter=sample(phase)*2.f/vec2(r.w,r.h);
  for(int i=0;i<4;i++){c.vp[i][0]+=jitter.x*c.vp[i][3];c.vp[i][1]+=jitter.y*c.vp[i][3];}
  c.inv=inverse(c.vp);
 }
 template<class Engine>
 void finish(Engine&r){
  if(!active)return;
  auto&c=r.cam;
  c.vp=stable;c.inv=inverse(c.vp);
  glBindFramebuffer(GL_FRAMEBUFFER,fbo[write]);glActiveTexture(GL_TEXTURE6);
  glBindTexture(GL_TEXTURE_2D,colour[0]);
  glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,colour[3-write]);
  resolve.use();resolve.set("invVP",c.inv);resolve.set("nearPlane",c.nearPlane);
  resolve.set("previousVP",previousVP);resolve.set("deltaEye",c.eye-previousEye);
  resolve.set("reuse",int(valid));resolve.set("stillSample",still);
  r.fullscreen();
  if(!still||still==total){
   glBindFramebuffer(GL_FRAMEBUFFER,r.optics.target);
   glActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_2D,colour[write]);
   present.use();present.set("quality",r.quality);
   present.set("shutter",valid&&!still?shutter:0.f);
   if(valid&&!still&&shutter>0){
    present.set("invVP",c.inv);present.set("nearPlane",c.nearPlane);
    present.set("previousVP",previousVP);present.set("deltaEye",c.eye-previousEye);
   }
   r.fullscreen();
  }
  previousEye=c.eye;previousDirection=c.dir;previousVP=c.vp;
  valid=true;write=3-write;phase=(phase+1)&15;
 }
};
