#pragma once
#include "lamp_shadows.hpp"
// Depth caches in a world-space frame avoid redrawing the entire city for
// every step. One covers the sun, the other supplies local sky visibility.
struct Sunlight{
 Shader depth;
 LampShadows lamps;
 int nightSize=1;
 GLuint fbo{},maps[2]{};
 int side=0,maxSide=4096;
 bool direct=true;
 int lastWeather=-1;
 u32 lastSeed=0;
 vec3 anchor{1e6},beam{};
 mat4 solar{},sky{};
 bool dirty=true;
 void init(int limit=4096){
  maxSide=limit;
  depth.init("solar.vert","solar.frag");
  depth.use();depth.set("crown",9);
  glGenFramebuffers(1,&fbo);
  glGenTextures(2,maps);
  allocate(4);
 }
 void allocate(int n,bool withSun=true){
  n=min(n,maxSide);
  if(n==side&&direct==withSun)return;
  // High and Ultra repurpose the daylight unit for four small
  // projections. Balanced retains only the overhead sky map at night.
  nightSize=!withSun&&n>=2048?min(n/4,1024):1;
  for(int i=0;i<2;i++){
   if(n==side&&i==1)continue;
   glActiveTexture(i?GL_TEXTURE15:GL_TEXTURE13);
   glBindTexture(GL_TEXTURE_2D,maps[i]);
   int size=i?n/2:withSun?n:nightSize;
   glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,size,size,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
   glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  }
  side=n;direct=withSun;dirty=true;
 }
 template<class Collect>
 void prepare(Shader&world,GLuint target,int w,int h,vec3 eye,bool outside,int weather,int quality,bool streaming,Collect collect){
  bool enabled=outside&&quality>=1;
  vec3 sun=weather==4?vec3(-.95,.243,.224):vec3(.474,.746,.511);
  beam=normalize(sun);
  world.set("sun",beam);
  bool sunActive=weather!=2&&weather!=5;
  world.set("shaded",enabled?(sunActive?1:2):0);
  if(!enabled){lamps.reset(eye);dirty=true;return;}
  allocate(quality==3?4096:quality==2?3072:1536,sunActive);
  vec3 targetCell=round(eye/vec3(4,16,4))*vec3(4,16,4);
  if(lastSeed!=seed||lastWeather!=weather||(!streaming&&(pending||anchor!=targetCell))||dirty){
   anchor=targetCell;
   lastSeed=seed;lastWeather=weather;
   float radius=quality>=2?109.f:81.f;
   auto proj=ortho(-radius,radius,-radius,radius,-705.f,705.f);
   solar=proj*lookAt(vec3(0),-beam,Y);
   sky=proj*lookAt(vec3(0),-Y,Z);
   depth.use();depth.set("anchor",anchor);
   glBindFramebuffer(GL_FRAMEBUFFER,fbo);
   GLenum none=GL_NONE;glDrawBuffers(1,&none);glReadBuffer(GL_NONE);
   glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
   glEnable(GL_DEPTH_TEST);
   glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1.42f,2.f);
   int inst=depth.loc("instanced");
   // Collect outside the view frustum too. A tower behind the lens can
   // shadow the street ahead. Ignore clusters outside each light volume.
   vector<const GPU*> casters[2];
   lamps.reset(anchor);
   collect([&](vec3 lo,vec3 hi,const GPU&g){
    if(hi.y<anchor.y-130||lo.x>hi.x||(!g.cubes&&!g.indices))return;
    if(len2(clamp(anchor,lo,hi)-anchor)>610.f*610.f)return;
    if(nightSize>1)lamps.add(lo,hi,g);
    for(int i=direct?0:1;i<2;i++){
     auto&matrix=i?sky:solar;
     vec3 midpoint=(hi+lo)*.5f-anchor;
     vec3 span=(hi-lo)*.5f;
     vec3 u=vec3(matrix*vec4(midpoint,1));
     vec3 halfSize=abs(vec3(matrix[0]))*span.x+abs(vec3(matrix[1]))*span.y+abs(vec3(matrix[2]))*span.z;
     if(abs(u.x)-halfSize.x>1||abs(u.y)-halfSize.y>1)continue;
     casters[i].push_back(&g);
    }
   },[&](const Light&l){if(nightSize>1)lamps.select(l);});
   for(int i=direct||nightSize>1?0:1;i<2;i++){
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,maps[i],0);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
     throw std::runtime_error("Light buffer unavailable");
    int n=i?side/2:direct?side:nightSize;glViewport(0,0,n,n);glClear(GL_DEPTH_BUFFER_BIT);
    if(!i&&!direct){
     lamps.draw(depth,inst,nightSize);
     depth.set("anchor",anchor);
     continue;
    }
    depth.set("lightVP",i?sky:solar);
    for(auto g:casters[i])g->draw(inst);
   }
   glDisable(GL_POLYGON_OFFSET_FILL);
   glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glViewport(0,0,w,h);
   glBindFramebuffer(GL_FRAMEBUFFER,target);world.use();
   // If the lens moved before the area finished streaming, refresh once on
   // settling, never perpetually while walking.
   dirty=false;pending=streaming;
  }else if(streaming)pending=true;
  world.set("lampTexel",1.f/nightSize);
  world.set("solarVP",solar);world.set("zenithVP",sky);
  world.set("lightCenter",anchor);world.set("pcfStep",1.f/side);
 }
 bool pending=false;
};
