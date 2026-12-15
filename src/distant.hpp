#pragma once
// On CPU OpenGL the skyline can take longer than a train interior.
// A depth image stores only terrain and towers beyond the near tiles. The
// lens and origin of that image live on a world grid. Returning from a
// different direction never reuses a view from an arbitrary previous pose.
struct Distant{
 GLuint target=0,colour=0,depth=0,material=0;
 int width=0,height=0,sky=-1;
 vec3 anchor{1e6},sight{},tile{};
 u32 signature=0;
 float angle=0,aspect=0,nearPlane=0;
 Shader display;
 mat4 projection{1};
 void init(){
  if(target)return;
  display.init("full.vert","distant.frag");
  display.use();display.set("backdrop",6);display.set("rangeMap",7);display.set("dome",12);
  glGenFramebuffers(1,&target);glGenTextures(1,&colour);glGenTextures(1,&depth);
 }
 void allocate(int w,int h){
  init();
  if(w==width&&h==height)return;
  width=w;height=h;
  glBindFramebuffer(GL_FRAMEBUFFER,target);
  for(int n=0;n<2;n++){
   GLuint name=n?depth:colour;
   glActiveTexture(GL_TEXTURE6+n);
   glBindTexture(GL_TEXTURE_2D,name);
   glTexImage2D(GL_TEXTURE_2D,0,n?GL_DEPTH_COMPONENT24:GL_RGBA8,w,h,0,n?GL_DEPTH_COMPONENT:GL_RGBA,n?GL_UNSIGNED_INT:GL_UNSIGNED_BYTE,nullptr);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,n?GL_NEAREST:GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,n?GL_NEAREST:GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
   glFramebufferTexture2D(GL_FRAMEBUFFER,n?GL_DEPTH_ATTACHMENT:GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,name,0);
  }
  if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
   throw std::runtime_error("Distant texture buffer unavailable");
 }
 template<class Draw>void draw(Renderer&r,vec3 horizonTile,Draw geometry){
  auto&c=r.cam;
  vec3 newAnchor=round(c.eye*.125f)*8.f;
  float ratio=float(r.sw)/r.sh;
  // Limit angular bins on telephoto and narrow portrait lenses. Quantize yaw
  // and pitch separately to preserve the horizon, even looking straight up.
  // The lens widens by up to nine degrees at a run. Keep the 66–75°
  // range within one overscanned view. Only the backdrop lens is stepped.
  // The final projection below uses the true, continuously moving camera.
  float newAngle=4.f+12.f*ceil((c.fov-4.f)/12.f);
  int slots=int(ceil(360.f/clamp(newAngle*min(1.f,ratio)*.085f,1.3f,6.f)));
  float step=2.f*PI/slots;
  float yaw=round(atan2(c.dir.x,-c.dir.z)/step)*step;
  float pitch=clamp(round(asin(clamp(c.dir.y,-1.f,1.f))/step)*step,-1.566f,1.566f);
  vec3 newDirection(sin(yaw)*cos(pitch),sin(pitch),-cos(yaw)*cos(pitch));
  // The cache lens is 37% wider than the final camera. Recover most
  // of the extra angular pitch on small screens without exceeding the
  // presentation resolution or enlarging an already large buffer.
  float density=clamp(min(1130.f/max(1,r.w),1.f/r.ratio),1.f,1.31f);
  int w=max(128,int(round(r.w*density))),h=max(96,int(round(r.h*density)));
  if(!target||material!=r.world.id||w!=width||h!=height||angle!=newAngle||aspect!=ratio||nearPlane!=c.nearPlane||sight!=newDirection||
     signature!=seed||sky!=r.weather||anchor!=newAnchor||tile!=horizonTile){
   material=r.world.id;signature=seed;sky=r.weather;angle=newAngle;aspect=ratio;tile=horizonTile;nearPlane=c.nearPlane;
   sight=newDirection;anchor=newAnchor;
   allocate(w,h);
   auto saved=c;
   c.eye=anchor;c.dir=sight;c.roll=0;
   c.fov=degrees(2.f*atan(1.37f*tan(radians(angle)*.5f)));
   c.update(ratio);projection=c.vp;c.focal=.5f*h/tan(radians(c.fov*.5f));
   glBindFramebuffer(GL_FRAMEBUFFER,target);glViewport(0,0,w,h);
   glClearColor(.0f,.0f,.0f,.0f);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   r.uniforms(r.world);r.world.set("hasStationMask",0);r.world.set("numHoles",0);
   r.world.set("numLights",0);r.world.set("time",0.f);
   geometry();
   c=saved;
   glBindFramebuffer(GL_FRAMEBUFFER,r.fbo);glViewport(0,0,r.w,r.h);
   r.uniforms(r.world);
  }
  glActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_2D,colour);
  glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D,depth);
  r.uniforms(display);display.set("remote",projection*c.inv);
  display.set("parallax",vec3(projection*vec4(c.eye-anchor,1.f)));
  display.set("offsetW",dot(c.eye-anchor,sight));
  r.fullscreen();
  glBindTexture(GL_TEXTURE_2D,r.depth);glActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_2D,r.scene);
  r.world.use();
 }
};
