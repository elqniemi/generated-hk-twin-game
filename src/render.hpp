#pragma once
#include "mesh.hpp"
#include "texture_budget.hpp"
#include "draw_distance.hpp"
struct Shader{
 GLuint id=0;
 // Keep the stage handles until link status is available. Querying
 // COMPILE_STATUS here would synchronise the browser with the compiler
 // before it could start the texture transfers.
 GLuint pending[2]{};
 unordered_map<string,int> locations;
 int loc(const string&name){
  auto i=locations.find(name);if(i!=locations.end())return i->second;
  return locations[name]=glGetUniformLocation(id,name.c_str());
 }
 void use(){glUseProgram(id);}
 void set(string n,int v){glUniform1i(loc(n),v);}
 void set(string n,float v){glUniform1f(loc(n),v);}
 void set(string n,vec2 v){glUniform2fv(loc(n),1,value_ptr(v));}
 void set(string n,vec3 v){glUniform3fv(loc(n),1,value_ptr(v));}
 void set(string n,const mat4&m){glUniformMatrix4fv(loc(n),1,GL_FALSE,value_ptr(m));}
 void list(string n,const vector<vec4>&v){if(!v.empty())glUniform4fv(loc(n),v.size(),value_ptr(v[0]));}
 static void libraries(string&source,const string&file){
  if(file=="ui.frag"||file=="solar.frag"||file=="rain.frag"||
     file=="cafe_depth.frag"||file=="bloom.frag"||file=="meter.frag")return;
  auto append=[&](const char*name){source+=slurp(string("data/")+name);};
  append("shaders/common.glsl");
  bool street=file=="world.frag"||file=="lite.frag";
  if(file=="core.frag"){
   source+="#define TRAIL_LITE\n";
   for(auto name:{"shaders/atmosphere.glsl","shaders/city_surfaces.glsl","station_mask.glsl",
                  "shaders/harbour_signs.glsl","shaders/citizens.glsl","shaders/waves.glsl"})append(name);
   return;
  }
  if(street||file=="sky.frag"||file=="distant.frag"||file=="ozone.frag"||file=="post.frag")
   append("shaders/atmosphere.glsl");
  if(street||file=="post.frag")append("shaders/waves.glsl");
  if(street){
   append("shaders/city_surfaces.glsl");append("shaders/shore.glsl");
   if(file=="lite.frag")source+="#define TRAIL_LITE\n";
   for(auto name:{"trails.glsl","nature.glsl","fitout.glsl","station_mask.glsl",
                  "shaders/harbour_signs.glsl","shaders/city_lights.glsl","shaders/ferry.glsl"})append(name);
  }
  if(street||file=="cafe.frag"||file=="ozone.frag")append("shaders/citizens.glsl");
  if(file=="world.frag")append("facade.glsl");
  if(file=="post.frag")append("shaders/street_mist.glsl");
 }
 void submit(const string&vs,const string&fs){
  id=glCreateProgram();
  for(auto file:{vs,fs}){
#ifdef __EMSCRIPTEN__
   string source="#version 300 es\nprecision highp float;precision highp int;precision highp sampler2D;precision highp sampler2DArray;precision highp sampler3D;precision highp sampler2DShadow;\n";
#else
   string source="#version 330 core\n";
#endif
   if(file==fs){
    if(sight::master)source+="#define FILM_MASTER\n";
    source+="const float cameraFar="+std::to_string(sight::farPlane)+";\n";
    libraries(source,file);
   }
   source+=slurp("data/shaders/"+file);auto ptr=source.c_str();
   auto&s=pending[file==vs?0:1];
   s=glCreateShader(file==vs?GL_VERTEX_SHADER:GL_FRAGMENT_SHADER);
   glShaderSource(s,1,&ptr,nullptr);glCompileShader(s);
   glAttachShader(id,s);
  }
  glLinkProgram(id);
 }
 void check(const string&fs){
  int ok=0;glGetProgramiv(id,GL_LINK_STATUS,&ok);
  string reason;
  for(int i=0;i<2;++i)if(auto s=pending[i]){
   if(!ok){
    char log[4096]={};glGetShaderInfoLog(s,sizeof log,nullptr,log);
    if(log[0])reason+=string(i?"\nFragment: ":"\nVertex: ")+log;
   }
   glDetachShader(id,s);glDeleteShader(s);pending[i]=0;
  }
  if(!ok){
   char log[4096]={};glGetProgramInfoLog(id,sizeof log,nullptr,log);
   glDeleteProgram(id);id=0;
   throw std::runtime_error("Shader link failed in "+fs+" "+log+reason);
  }
 }
 void init(const string&vs,const string&fs){submit(vs,fs);check(fs);}
};
#ifdef __EMSCRIPTEN__
#include "web_materials.hpp"
#endif
#include "district.hpp"
#include "illumination.hpp"
#include "irradiance.hpp"
#include "light_masks.hpp"
struct RectHole{vec3 center,r;float hw,hd,lo,hi;};
#include "occlusion.hpp"
struct Camera{
 Coverage coverage;
 vec2 halfViewport{};
 float focal=750,nearPlane=.075f;
 vec3 eye{},dir=vec3(0,0,-1);float fov=71,roll=0,interior=0;
 mat4 vp,inv;
 array<vec4,6> planes;
 bool intersects(vec3 lo,vec3 hi)const{
  vec3 center=(hi+lo)*.5f-eye,half=(hi-lo)*.5f;
  for(vec4 p:planes){
   if(dot(vec3(p),center)+p.w+dot(abs(vec3(p)),half)<-.1f)return false;
  }
  return !coverage.hidden(lo,hi);
 }
 void update(float aspect){
  coverage.reset();
  vec3 up=Y*cos(roll)+unit(cross(dir,Y))*sin(roll);
  // Project relative to the lens. With a world-space translation inside VP,
  // subtracting 20 km floats after projection loses the millimetres separating
  // signs, glazing, lane paint and the surfaces directly behind them.
  vp=perspective(radians(fov),aspect,nearPlane,sight::farPlane)*lookAt(vec3(0),dir,up);inv=inverse(vp);
  mat4 tr=transpose(vp);int j=0;
  for(int axis=0;axis<3;axis++)for(float s:{-1.f,1.f}){
   auto p=tr[3]+tr[axis]*s;planes[j++]=p/max(1e-8f,length(vec3(p)));
  }
 }
};
#include "optics.hpp"
#include "bloom.hpp"
#include "exposure.hpp"
#include "temporal.hpp"
struct Weather{float day=.19f,cloud=.8f,wet=1,rain=.62f;};
const Weather presets[]={{.21f,.85f,1,.65f},{1,.1f,.14f,0},{.03f,.52f,.89f,0},{.88f,1,1,1},{.45f,.34f,.45f,0},{.067f,.91f,1.f,.88f}};
const string skies[]={"Blue hour","Clear noon","Midnight","Monsoon","Sunset","Neon rain"};
static_assert(std::size(presets)==std::size(skies));
struct Renderer{
 int w=0,h=0,sw=0,sh=0,quality=2,triangles=0,draws=0,inst=-1;
 float ratio=1,time=0,fade=1;int weather=0,lens=0;
 // Vessel timetables may run at 48x. Keep weather, exposure and lens
 // artefacts on the presentation clock, including across a return trip.
 float advance=0;
 // Preserve sub-tick remainders without widening the public float clock
 // used by geometry, shaders and timetables. At hour-long offsets adding a
 // float tick directly can lose multiple seconds over a single crossing.
 double timeError=0,advanceError=0;
 static void addSeconds(float&value,double&error,double delta){
  double exact=double(value)+delta+error;
  value=float(exact);error=exact-double(value);
 }
 void tickClocks(float dt,float rate,bool vessel){
  addSeconds(time,timeError,double(dt)*rate);
  if(vessel&&rate!=1.f)addSeconds(advance,advanceError,double(dt)*(rate-1));
 }
 float visualTime()const{return float(double(time)-advance+timeError-advanceError);}
 Shader world,sky,post,ui,precipitation;
#ifdef __EMSCRIPTEN__
 WebMaterials materials;
#else
 Shader spare;
#endif
 bool streetRain=false,covered=false;
 vec3 rainFront{0,0,1};
 bool fast=false,hdr=false,skyPending=false;
 int flushedTriangles=0;
 bool streetField=false;
 int maxTexture=4096;
 bool floatScene=true;
 float anisotropy=1;
 int filterQuality=-1;
 void capabilities(){
  // Half floats are filterable in core WebGL 2, but rendering into
  // them needs a colour-buffer extension. The RGBA8 path stays viable.
#ifdef __EMSCRIPTEN__
  floatScene=EM_ASM_INT({
   const gl=Module.ctx;
   return (gl.getExtension('EXT_color_buffer_float')||gl.getExtension('EXT_color_buffer_half_float'))?1:0;
  });
  bool filter=EM_ASM_INT({return Module.ctx.getExtension('EXT_texture_filter_anisotropic')?1:0;});
#else
  bool filter=GLEW_EXT_texture_filter_anisotropic;
#endif
  if(filter)glGetFloatv(0x84ff,&anisotropy); // MAX_TEXTURE_MAX_ANISOTROPY_EXT
  if(std::getenv("HARBOUR_NO_HDR"))floatScene=false;
  if(std::getenv("HARBOUR_NO_ANISO"))anisotropy=1;
 }
 void filterMaterials(){
  if(filterQuality==quality||anisotropy<=1)return;
  filterQuality=quality;
  // Normal maps fade earlier than albedo. Spend the longest kernels
  // on the colour texture where a grazing footprint loses most detail.
  for(int unit:{0,1,2,3,4}){
   if(unit==1&&fast)continue;
   GLenum target=unit==2||unit==4?GL_TEXTURE_2D:GL_TEXTURE_2D_ARRAY;
   glActiveTexture(GL_TEXTURE0+unit);glBindTexture(target,tex[unit]);
   float budget=quality==3?12.f:quality==2?8.f:quality==1?4.f:2.f;
   glTexParameterf(target,0x84fe,min(anisotropy,unit==0?budget:min(4.f,budget)));
  }
 }
 const Weather&climate()const{return presets[weather];}
 Sunlight sunlight;
 LightVolume indirect;
 District district;
 Temporal temporal;
 Optics optics;
 Bloom bloom;
 Exposure exposure;
 vec2 readout{};
 GLuint atlasTex=0;
 // Cache the static street, building and rail layers at display resolution.
 // Pan, tilt and zoom invalidate it. The player, route, pins and controls
 // remain live without uploading the city mesh every frame.
 GLuint atlasFrame=0,atlasLayer=0;
 int atlasWidth=0,atlasHeight=0;
 GLuint blank=0,fbo=0,depth=0,scene=0,tex[16]={};
 bool profile=false;
 double prevStamp=0;
 int lastTriangles=0;
 void mark(const char*label){
  if(!profile)return;
  glFinish();double t=glfwGetTime();
  if(prevStamp>0)std::cerr<<label<<" "<<(t-prevStamp)*1000<<" ms "<<triangles-lastTriangles<<" tri\n";
  lastTriangles=triangles;prevStamp=t;
 }
 int skyIndex=-1;
 Camera cam;
 GPU overlay;
 struct Layer {const GPU*mesh;mat4 frame;bool local;};
 vector<Layer> glassQueue;
 bool local=false;
 mat4 frame{1};
 void model(const mat4&basis){
  if(!local)world.set("transformed",1);
  frame=basis;local=true;world.set("object",frame);
 }
 void global(){
  if(local)world.set("transformed",0);
  local=false;
 }
 void loadTexture(int unit,string name,int channels=3){
  int w,h,n;auto p=stbi_load(("data/"+name).c_str(),&w,&h,&n,channels);
  if(!p)throw std::runtime_error("Cannot load "+name);
  int level=unit==2?0:TextureBudget::materialLevel(quality);
  // Preserve bilingual text. Only shrink the glyph atlas on a device which
  // cannot accept it at its original dimensions.
  while((max(w,h)>>level)>maxTexture)++level;
  TextureBudget::downsample(p,w,h,channels,level);
  glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,tex[unit]);
  glTexImage2D(GL_TEXTURE_2D,0,channels==1?GL_R8:GL_RGB8,w,h,0,channels==1?GL_RED:GL_RGB,GL_UNSIGNED_BYTE,p);
  // A 48-pixel glyph owns exactly six texels at the last permitted mip.
  // Smaller global mip levels would combine glyphs from adjacent cells.
  if(unit==2)glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,max(0,3-level));
  glGenerateMipmap(GL_TEXTURE_2D);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  stbi_image_free(p);
 }
 void loadArray(int unit,int size,string prefix){
  constexpr int layers=26;
  int level=TextureBudget::materialLevel(quality);
  glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D_ARRAY,tex[unit]);
  glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGB8,size>>level,size>>level,layers,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);
  for(int i=0;i<layers;i++){
   string name="data/materials/"+prefix+to_string(i)+".jpg";
   int w,h,n;auto p=stbi_load(name.c_str(),&w,&h,&n,3);
   if(!p||w!=size||h!=size){stbi_image_free(p);throw std::runtime_error(name);}
   TextureBudget::downsample(p,w,h,3,level);
   glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,i,w,h,1,GL_RGB,GL_UNSIGNED_BYTE,p);stbi_image_free(p);
  }
  glGenerateMipmap(GL_TEXTURE_2D_ARRAY);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
 }
 // One array for the equal-sized photographic and stock atlases frees a
 // fragment sampler for indirect light on a 16-unit WebGL 2 context.
 void loadFrontage(){
  int level=TextureBudget::materialLevel(quality);
  constexpr int extent=1254;
  glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D_ARRAY,tex[3]);
  glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGB8,extent>>level,extent>>level,3,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);
  const char* images[]={"data/posters.jpg","data/shops.jpg","data/packaging.jpg"};
  for(int layer=0;layer<3;layer++){
   const char*name=images[layer];
   int width,height,n;
   auto p=stbi_load(name,&width,&height,&n,3);
   if(!p||width!=extent||height!=extent){stbi_image_free(p);throw std::runtime_error(name);}
   TextureBudget::downsample(p,width,height,3,level);
   glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,layer,width,height,1,GL_RGB,GL_UNSIGNED_BYTE,p);
   stbi_image_free(p);
  }
  glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
 }
 void configureMaterial(){
  world.use();inst=world.loc("instanced");world.set("surfaces",0);world.set("details",1);world.set("letters",2);
  world.set("frontage",3);world.set("windows",4);world.set("landscape",14);world.set("district",10);world.set("basin",6);world.set("landmark",11);world.set("dome",12);
  world.set("probeField",5);world.set("lampField",7);world.set("stationMask",8);world.set("natureAtlas",9);world.set("solarDepth",13);world.set("zenithDepth",15);
 }
 // The depth buffer uses a 2D target on unit 7 only during compositing.
 // The world shader can use that same unit for an independent array.
 void loadLampField(){
  int width,height,n;
  auto pixels=stbi_load("data/lamps.jpg",&width,&height,&n,1);
  if(!pixels||width!=2048||height!=6144){stbi_image_free(pixels);throw std::runtime_error("Invalid data/lamps.jpg");}
  glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D_ARRAY,tex[7]);
  glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_R8,width,height/3,3,0,GL_RED,GL_UNSIGNED_BYTE,pixels);
  stbi_image_free(pixels);glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  streetField=true;
 }
 void clearLampField(){
  // The world shader also samples this binding before the first night scene.
  glActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D_ARRAY,tex[7]);
  u8 black=0;glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_R8,1,1,1,0,GL_RED,GL_UNSIGNED_BYTE,&black);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  streetField=false;
 }
 // On the web each step runs on a separate animation frame. Keep the
 // colour, detail and aerial uploads out of the same driver submission.
 static constexpr int materialStep=5,setupSteps=7;
 const char* materialShader()const{return fast?"lite.frag":"world.frag";}
 void textures(int step){
  switch(step){
  case 1: loadArray(0,768,"");break;
  case 2:
   if(!TextureBudget::browser||!fast)loadArray(1,512,"n");
   break;
  case 3:
   loadFrontage();loadTexture(4,"windows.jpg");
   loadTexture(9,"nature.jpg");break;
  case 4:
   loadTexture(8,"relief.jpg");loadTexture(14,"land.jpg");
   loadTexture(10,std::ifstream("data/places.jpg")?"places.jpg":"relief.jpg");
   break;
  }
 }
 void setup(int step){
  if(step==0){
   auto renderer=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
   std::cerr<<"Renderer: "<<(renderer?renderer:"unknown")<<std::endl;
#ifndef __EMSCRIPTEN__
   PacketList::llvmpipe=renderer&&std::strstr(renderer,"llvmpipe");
#endif
   capabilities();glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxTexture);
   if(maxTexture<2048)throw std::runtime_error("The graphics device cannot allocate 2048 px textures");
   fast=quality==0;
   // Submit the first program while the CPU decodes images. Fast
   // never compiles or links the High/Ultra material program.
#ifdef __EMSCRIPTEN__
   materials.start(fast);
#else
   world.submit("world.vert",materialShader());
#endif
   glGenVertexArrays(1,&blank);glBindVertexArray(blank);
   glPixelStorei(GL_UNPACK_ALIGNMENT,1);
   glGenTextures(16,tex);loadTexture(2,"letters.png",1);
   return;
  }
  if(step<=4){textures(step);return;}
  if(step==materialStep){
#ifdef __EMSCRIPTEN__
   materials.update(world,fast,true);
#else
   world.check(materialShader());
#endif
   configureMaterial();
   return;
  }
  clearLampField();
  district.init(maxTexture);sunlight.init(maxTexture);indirect.init();sky.init("full.vert","sky.frag");
  post.init("full.vert","post.frag");ui.init("ui.vert","ui.frag");
  sky.use();sky.set("dome",12);
  post.use();post.set("scene",6);post.set("depthTex",7);post.set("dome",12);post.set("mistShadows",13);
  ui.use();ui.set("letters",2);ui.set("relief",8);ui.set("atlasMap",8);ui.set("destinations",10);ui.set("depthTex",7);
  glGenFramebuffers(1,&fbo);glGenTextures(1,&depth);glGenTextures(1,&scene);
 }
 void init(){for(int step=0;step<setupSteps;step++)setup(step);}
 void resize(int ww,int hh){
  sw=ww;sh=hh;int nx=max(16,int(sw*ratio)),ny=max(16,int(sh*ratio));
  bool floating=floatScene&&quality>0;
  if(nx==w&&ny==h&&floating==hdr)return;
  hdr=floating;
  w=nx;h=ny;glBindFramebuffer(GL_FRAMEBUFFER,fbo);
  for(int i=0;i<2;i++){
   GLuint target=i?depth:scene;
   glActiveTexture(GL_TEXTURE6+i);glBindTexture(GL_TEXTURE_2D,target);
   glTexImage2D(GL_TEXTURE_2D,0,i?GL_DEPTH_COMPONENT24:(hdr?GL_RGBA16F:GL_RGBA8),w,h,0,i?GL_DEPTH_COMPONENT:GL_RGBA,i?GL_UNSIGNED_INT:(hdr?GL_HALF_FLOAT:GL_UNSIGNED_BYTE),nullptr);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,i?GL_NEAREST:GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,i?GL_NEAREST:GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
   glFramebufferTexture2D(GL_FRAMEBUFFER,i?GL_DEPTH_ATTACHMENT:GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,target,0);
  }
  if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){
   if(!hdr)throw std::runtime_error("Framebuffer incomplete");
   // Some drivers expose the extension but reject the depth/colour
   // pairing. Retry once and keep the result for subsequent resizes.
   floatScene=false;resize(ww,hh);return;
  }
  temporal.reset();
  std::cerr<<"Scene "<<w<<" x "<<h<<(hdr?" RGBA16F":" RGBA8")<<"\n";
  glBindFramebuffer(GL_FRAMEBUFFER,0);
 }
 void uniforms(Shader&s){
  const Weather& a=presets[weather];s.use();s.set("vp",cam.vp);s.set("invVP",cam.inv);
  s.set("eye",cam.eye);s.set("nearPlane",cam.nearPlane);s.set("time",visualTime());s.set("day",a.day);s.set("wet",a.wet);s.set("cloud",a.cloud);s.set("rain",a.rain);
  s.set("weather",weather);s.set("quality",quality);s.set("hdr",int(hdr));s.set("seed",float(seed%10000)*.01f);
 }
 void fullscreen(){glBindVertexArray(blank);glDrawArrays(GL_TRIANGLES,0,3);}
 void begin(){
  if(fast!=(quality==0)){
   fast=quality==0;
#ifndef __EMSCRIPTEN__
   std::swap(world,spare);
   if(!world.id)world.init("world.vert",materialShader());
   configureMaterial();
#endif
   if(TextureBudget::browser){
    if(fast){
     temporal.release();sunlight.allocate(4);district.allocate(-1);
     glDeleteTextures(1,&tex[1]);glGenTextures(1,&tex[1]);
     glDeleteTextures(1,&tex[7]);glGenTextures(1,&tex[7]);
     clearLampField();
    }
    for(int step=1;step<=4;step++)textures(step);
    skyIndex=-1;
    if(atlasTex){
     glDeleteTextures(1,&atlasTex);atlasTex=0;releaseAtlasLayer();
     ui.use();ui.set("atlasMap",8);
    }
   }
  }
#ifdef __EMSCRIPTEN__
  if(materials.update(world,fast)){
   configureMaterial();
   temporal.reset();
  }
#endif
  filterMaterials();
  if(profile){prevStamp=0;lastTriangles=triangles=0;}
  mark("start");
  if(weather!=skyIndex){
   skyIndex=weather;loadTexture(12,"sky"+to_string(weather==5?3:weather)+".jpg");
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  }
  if(!streetField&&!fast&&presets[weather].day<.6f&&cam.interior<.99f)loadLampField();
  cam.halfViewport=vec2(w,h)*.5f;
  cam.update(float(sw)/sh);cam.focal=.5f*h/tan(radians(cam.fov*.5f));
  bool rainOnGlass=quality>=2&&optics.cabin.active()&&climate().rain>.03f;
  optics.focus.update(visualTime(),rainOnGlass&&optics.cabin.sweep.z==0);
  optics.prepare(lens,sw,sh,rainOnGlass);
  temporal.begin(*this);
  flushedTriangles=triangles=draws=0;glBindFramebuffer(GL_FRAMEBUFFER,fbo);glViewport(0,0,w,h);
  glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glDisable(GL_DEPTH_TEST);
  glClearColor(.055f,.065f,.08f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  skyPending=cam.interior<.99f;streetRain=covered=false;rainFront={0,0,1};
  glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);uniforms(world);world.set("hasStationMask",0);world.set("volumeScale",vec3(0));
  district.bind(world,cam.eye,cam.interior<.99f,quality);mark("sky");
 }
 void environment(bool interior,vector<Light>&ls,const vector<RectHole>&holes={}){
  world.set("inside",int(interior));
  vec3 p=cam.eye+cam.dir*7.f;
  // Select a small, stable set without sorting every fixture in view.
  // The lens and a point ahead both count. This keeps the shop beside
  // a walker lit even when a bus crosses the street further ahead.
  auto cost=[&](const Light&l){
   float d=min(len2(p-l.p),len2(cam.eye-l.p)+9.f);
   return l.downlight?d*.4f:d-dot(l.halfSpan,l.halfSpan);
  };
  if(climate().day>=.6f)
   ls.erase(std::remove_if(ls.begin(),ls.end(),[](auto&l){return l.downlight;}),ls.end());
  int n=min(int(ls.size()),quality==0?4:quality==1?12:LightMasks::limit);
  std::partial_sort(ls.begin(),ls.begin()+n,ls.end(),[&](const Light&a,const Light&b){
   float d=cost(a),e=cost(b);if(d!=e)return d<e;
   if(a.p.x!=b.p.x)return a.p.x<b.p.x;
   if(a.p.y!=b.p.y)return a.p.y<b.p.y;
   return a.p.z<b.p.z;
  });
  array<vec4,24> a,b;
  array<vec2,24> axes;
  bool panels=false;
  LightMasks masks;
  for(int i=0;i<n;++i){
   const auto&l=ls[i];
   if(n>4)masks.insert(i,l,cam.eye);
   float span=l.span();
   // The fourth power component tags point lights (0), window half
   // widths (>0), and downlights (-1, or -2..-5 for a shadow tile).
   float tag=l.downlight?float(-2-sunlight.lamps.find(l.p)):span;
   float gain=l.downlight?1.f-smoothstep(.15f,.6f,climate().day):1.f;
   a[i]=vec4(l.p,1.f/sq(l.radius));b[i]=vec4(l.color*gain,tag);
   axes[i]=l.downlight?l.halfSpan:span>0?l.halfSpan/span:vec2(0);
   panels|=span>0||l.downlight;
  }
  world.set("numLights",n);
  if(n){
   if(n>4)glUniform3uiv(world.loc("lightMasks"),LightMasks::bins,masks.bits.data());
   glUniform4fv(world.loc("lights"),n,value_ptr(a[0]));
   glUniform4fv(world.loc("power"),n,value_ptr(b[0]));
   if(panels)glUniform2fv(world.loc("shopAxis"),n,value_ptr(axes[0]));
  }
  n=0;
  for(auto&g:holes){
   if(n>=24)break;
   if(dist(g.center,cam.eye)>52)continue;
   a[n]=vec4(flat(g.center),flat(g.r));b[n]=vec4(g.hw,g.hd,g.lo,g.hi);n++;
  }
  world.set("numHoles",n);
  if(n){
   glUniform4fv(world.loc("holes"),n,value_ptr(a[0]));
   glUniform4fv(world.loc("limits"),n,value_ptr(b[0]));
  }
 }
 void draw(const GPU&g){
  bool packets=PacketList::enabled&&!local;
  bool aboveWater=!packets&&!local&&cam.eye.y>1.f;
  triangles+=packets?g.drawVisible(inst,cam):g.draw(inst,aboveWater);
  draws+=int(g.indices>(aboveWater?g.bed:0))+int(g.cubes>0);
  // Let llvmpipe rasterize early batches while this thread culls and
  // submits the rest. Flush at most four times per frame.
  constexpr int batch=6000;
  if(PacketList::llvmpipe&&fast&&flushedTriangles<4*batch&&triangles-flushedTriangles>=batch){
   glFlush();flushedTriangles=triangles;
  }
  if(g.panes)glassQueue.push_back({&g,frame,local});
 }
 void layers(){
  if(glassQueue.empty())return;
  world.use();glUniform1i(inst,0);world.set("inside",1);
  glDepthMask(GL_FALSE);glEnable(GL_BLEND);
  glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);
  for(auto&entry:glassQueue){
   if(entry.local)model(entry.frame);else global();
   auto g=entry.mesh;g->glass();triangles+=g->panes/3;draws++;
  }
  global();
  glDisable(GL_BLEND);glDepthMask(GL_TRUE);glassQueue.clear();
 }
 void shower(){
  if(!streetRain||!quality||!presets[weather].rain||cam.interior>.95f)return;
  auto&shader=precipitation;
  if(!shader.id){
   shader.init("rain.vert","rain.frag");
   shader.use();shader.set("zenithDepth",15);shader.set("probeField",5);
  }
  uniforms(shader);
  shader.set("volumeOrigin",indirect.minimum);
  shader.set("volumeScale",indirect.valid&&indirect.enabled?indirect.inverseExtent:vec3(0));
  shader.set("viewport",vec2(w,h));shader.set("nearFade",covered?3.8f:.48f);
  shader.set("rainFront",rainFront);
  shader.set("alphaScale",(quality==1?1.26f:quality==3?.79f:1.f)*(1.f-cam.interior));
  shader.set("zenithVP",sunlight.sky);shader.set("lightCenter",sunlight.anchor);
  glDepthMask(GL_FALSE);glEnable(GL_BLEND);
  glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);
  glBindVertexArray(blank);
  int drops=int((quality==3?7850:quality==2?5400:2900)*presets[weather].rain);
  glDrawArrays(GL_TRIANGLES,0,drops*6);triangles+=drops*2;draws++;
  glDisable(GL_BLEND);glDepthMask(GL_TRUE);
 }
 void finish(){
  if(skyPending){
   // The fullscreen sky has depth one. Let early depth rejection skip
   // everything covered by the opaque city before compositing panes.
   glDepthMask(GL_FALSE);uniforms(sky);fullscreen();glDepthMask(GL_TRUE);
  }
  shower();layers();mark("glass");
  glBindFramebuffer(GL_FRAMEBUFFER,0);
  glDisable(GL_DEPTH_TEST);glActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_2D,scene);
  // Fast reuses the scene pyramid for night glow and rough reflections,
  // so it does not allocate or render a separate bloom pass.
  bool mips=quality>0||climate().day<.6f;
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,mips?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
  if(mips)glGenerateMipmap(GL_TEXTURE_2D);
  mark("post_mips");
  bool adapted=exposure.sample(*this);
  bloom.gather(*this);
  glBindFramebuffer(GL_FRAMEBUFFER,temporal.active?temporal.fbo[0]:optics.target);glViewport(0,0,sw,sh);
  uniforms(post);post.set("halo",bloom.target?5:6);
  post.set("meter",adapted?0:6);post.set("adapted",int(adapted));
  post.set("lens",lens);post.set("pixel",vec2(1.f/w,1.f/h));post.set("interior",cam.interior);post.set("fade",fade);
  sunlight.lamps.scatter(post,cam,rainFront,streetRain&&quality>=2&&cam.interior<.17f&&
                          (weather==2||weather==5)&&!std::getenv("HARBOUR_NO_MIST"));
  bool exposed=streetRain&&!covered&&rainFront.z>=-.05f&&cam.interior<.17f;
  if(!quality&&!exposed)post.set("rain",0.f);
  optics.weather(lens,visualTime(),exposed?climate().rain:0.f);
  post.set("temporalPhase",temporal.active?temporal.phase:-1);
  fullscreen();mark("composite");
  temporal.finish(*this);mark("temporal");
  if(!temporal.active||!temporal.still||temporal.still==temporal.total)optics.finish(*this);
 }
 // The map shares a texture unit with the material array of the world
 // shader. Each program only samples one target at this unit.
 void openAtlas(){
  if(!atlasTex){
   auto array=tex[1];glGenTextures(1,&atlasTex);tex[1]=atlasTex;
   loadTexture(1,"atlas.jpg");tex[1]=array;
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
   ui.use();ui.set("atlasMap",1);
  }
  glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,atlasTex);
 }
 void hud(Mesh&m,vec2 size){
  if(m.idx.empty())return;
  ui.use();ui.set("extent",size);ui.set("nearPlane",cam.nearPlane);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
  overlay.upload(m,GL_STREAM_DRAW);overlay.draw(-1);glDisable(GL_BLEND);
 }
 bool atlasReady()const{return atlasLayer&&sw==atlasWidth&&sh==atlasHeight;}
 void releaseAtlasLayer(){
  if(atlasFrame)glDeleteFramebuffers(1,&atlasFrame);
  if(atlasLayer)glDeleteTextures(1,&atlasLayer);
  atlasFrame=atlasLayer=0;atlasWidth=atlasHeight=0;
 }
 bool storeAtlas(Mesh&base,vec2 extent){
  if(!atlasReady()){
   releaseAtlasLayer();
   glGenTextures(1,&atlasLayer);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,atlasLayer);
   glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,sw,sh,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
   glBindTexture(GL_TEXTURE_2D,atlasTex);
   glGenFramebuffers(1,&atlasFrame);
   glBindFramebuffer(GL_FRAMEBUFFER,atlasFrame);
   glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,atlasLayer,0);
   if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){
    glBindFramebuffer(GL_FRAMEBUFFER,0);releaseAtlasLayer();return false;
   }
   atlasWidth=sw;atlasHeight=sh;
  }else glBindFramebuffer(GL_FRAMEBUFFER,atlasFrame);
  hud(base,extent);
  glBindFramebuffer(GL_FRAMEBUFFER,0);
  base.clear();return true;
 }
 void showAtlas(Mesh&m,vec2 extent,vec2 offset=vec2(0),vec2 scale=vec2(1)){
  glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,atlasLayer);
  vec2 span=extent*scale;
  m.rect(vec3(offset+span*.5f,0),X*span.x,-Y*span.y,{0xffffff,70,1},{0,1},{1,0});
 }
 void capture(const string&name){
  vector<u8> pixels(sw*sh*4);glReadPixels(0,0,sw,sh,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  stbi_flip_vertically_on_write(1);
  auto dot=name.rfind('.');
  string ext=dot==string::npos?"":name.substr(dot);
  for(auto&c:ext)if(c>='A'&&c<='Z')c+='a'-'A';
  bool saved=ext==".jpg"||ext==".jpeg"?
    stbi_write_jpg(name.c_str(),sw,sh,4,pixels.data(),93):
    stbi_write_png(name.c_str(),sw,sh,4,pixels.data(),sw*4);
  if(!saved)throw std::runtime_error("Could not save "+name);
 }
};
