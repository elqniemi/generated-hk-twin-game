#pragma once
namespace cameraMode {
 enum { Eyes, Tape, Body, Film, Count };
 inline const char* name[]={"Eyes","Camcorder","Body cam","35 mm"};
 // Softness is the width of the point-spread filter, in percent.
 // Shutter angle controls only camera motion. Settings are per lens.
 struct Filter{
  int softness;
  float degrees;
  void nextSoftness(){softness=softness>=100?0:min(100,(softness/10+1)*10);}
  void nextAngle(){
   for(float angle:{45.f,90.f,135.f,150.f,180.f,270.f,360.f}){
    if(angle>degrees+.001f){degrees=angle;return;}
   }
   degrees=0;
  }
 };
 inline bool optical(int mode){return mode!=Eyes;}
}

// Lens and emulsion defects belong to the finished frame. They should
// neither change ray reconstruction nor accumulate in the TAA history.
struct Optics {
 Shader lens;
 GLuint target=0,image=0;
 int width=0,height=0;
 array<cameraMode::Filter,cameraMode::Count> filters={{{0,0},{70,135},{30,90},{20,150}}};
 float wet=0,previous=-1;
 mat4 lastVP{1};
 vec3 lastEye{},lastDirection{};
 int previousMode=-1;
 float lastFov=0,lastTime=-1;
 bool mounted=false;
 // A seat inside a moving vehicle has two distinct velocities. Window
 // trim and other passengers move with it. The street behind them does
 // not. Map relative world positions back to the local saloon once.
 struct Cabin {
  mat4 local{1};
  vec3 bounds{},sweep{},windshield{},curve{};
  bool active()const{return bounds.x>0;}
  void place(vec3 side,vec3 up,vec3 heading,vec3 eye,float w,float l,float top){
   local=mat4(transpose(mat3(side,up,heading)));
   local[3]=vec4(mat3(local)*eye,1.f);
   bounds={w,top,l};
  }
 } cabin;
 // The focusing ring moves in optical power, independent of the look
 // controls. Only the passenger can move it manually. The driver
 // and exterior cameras always retain a sharp view of the road.
 struct PaneFocus {
  enum Mode {Street,Glass};
  Mode mode=Street;
  float start=-1,from=0,value=0;
  bool available=false;
  bool toggle(float now){
   from=value;start=now;
   mode=mode==Glass?Street:Glass;
   return mode==Glass;
  }
  void update(float now,bool inside){
   if(!inside){*this={};return;}
   available=true;
   if(start<0||now<start){
    start=now;from=mode==Glass?1.f:0.f;
   }
   float t=now-start;
   value=mix(from,mode==Glass?1.f:0.f,smoothstep(0.f,1.31f,t));
  }
 } focus;
 bool mipmapped=false;
 // Any change of lens, cut, resize or jump in simulated time starts
 // with a clean exposure. Keep a single transform even on Fast.
 float shutter(int mode,float now,const Camera&c,bool still)const{
  float elapsed=now-lastTime;
  if(mode!=previousMode||still||elapsed<=0||elapsed>.19f||
     dot(c.dir,lastDirection)<.80f||abs(c.fov-lastFov)>7.f||
     (!mounted&&distance(c.eye,lastEye)>5.f))return 0;
  return filters[mode].degrees/360.f*min(1.f,1.f/(30.f*elapsed));
 }
 void remember(int mode,float now,const Camera&c){
  previousMode=mode;lastTime=now;lastVP=c.vp;lastFov=c.fov;
  lastEye=c.eye;lastDirection=c.dir;
 }
 void weather(int mode,float now,float rain){
  if(mode==cameraMode::Eyes){wet=0;previous=-1;return;}
  if(previous<0||now<previous||now-previous>2.5f)wet=rain;
  // Simulated time, independent of resolution, sample count and fps.
  // Stop depositing indoors. Water already on the lens runs off.
  else wet=mix(wet,rain,1.f-exp((previous-now)*(rain>wet?1.9f:1.55f)));
  previous=now;
 }
 void prepare(int mode,int w,int h,bool rainOnGlass=false){
  auto&filter=filters[mode];
  if(!cameraMode::optical(mode)&&!filter.softness&&filter.degrees<=0&&!rainOnGlass){
   previousMode=-1;
   if(target){
    glDeleteFramebuffers(1,&target);glDeleteTextures(1,&image);
    target=image=0;width=height=0;
   }
   return;
  }
  if(!lens.id){
   lens.init("full.vert","optics.frag");
   lens.use();lens.set("source",6);lens.set("depthTex",7);
  }
  if(!target){glGenFramebuffers(1,&target);glGenTextures(1,&image);}
  if(w==width&&h==height)return;
  previousMode=-1;width=w;height=h;mipmapped=false;
  glActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_2D,image);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,5);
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
  glBindTexture(GL_TEXTURE_2D,image);
  // Only a defocused passenger view needs the lower resolutions. Each
  // aperture sample integrates a patch of street instead of a single pixel.
  bool blur=focus.value>.004f;
  if(blur!=mipmapped){
   mipmapped=blur;
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,blur?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
  }
  if(blur)glGenerateMipmap(GL_TEXTURE_2D);
  lens.use();lens.set("glassFocus",blur?focus.value:0.f);
  lens.set("lens",r.lens);lens.set("time",r.visualTime());lens.set("day",r.climate().day);
  lens.set("wetLens",wet);
  auto&c=r.cam;
  float angle=shutter(r.lens,r.visualTime(),c,r.temporal.still!=0);
  lens.set("softness",filters[r.lens].softness*.01f);
  lens.set("shutter",angle);lens.set("quality",r.quality);
  lens.set("cabin",cabin.bounds);
  if(angle>0||cabin.active()){
   lens.set("invVP",c.inv);lens.set("nearPlane",c.nearPlane);
  }
  if(cabin.active()){
   lens.set("vehicle",cabin.local);
   lens.set("sweep",cabin.sweep);
   lens.set("windshield",cabin.windshield);
   lens.set("curve",cabin.curve);
   lens.set("paneRain",r.quality<2?0.f:r.climate().rain);
  }
  if(angle>0){
   lens.set("previousVP",lastVP);
   // A seated camera follows the carriage. Use its angular change only,
   // so crossing at 48x cannot smear a stationary cabin or gangway.
   lens.set("deltaEye",mounted&&!cabin.active()?vec3(0):c.eye-lastEye);
  }
  remember(r.lens,r.visualTime(),c);
  lens.set("size",vec2(width,height));lens.set("readout",r.readout);
  r.fullscreen();
 }
};
