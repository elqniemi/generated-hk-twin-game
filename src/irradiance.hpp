#pragma once
#include "mesh.hpp"
#include "wall_base.hpp"

// A small world-aligned diffuse transport volume. All coordinates here are
// metres, with Y up. We trace between surfaces, never from the camera, so a
// shop behind the player can still illuminate the facing wall. Retain just
// the filtered irradiance after a solve, not a second copy of the city.
struct Irradiance {
 struct Cell {
  vec3 colour{},source{},incoming{};
  bool solid=false;
 };
 struct Ray {
  int dx,dy,dz,offset;
  float weight;
  vec3 direction;
 };
 int width=0,height=0,plane=0;
 float spacing=2.f;
 vec3 lower{},centre{};
 vector<Cell> cells;
 vector<u32> pixels;
 vector<Ray> rays;
 vector<float> tops;
 WallBase pavement;
 int index(int x,int y,int z)const{return x+width*z+plane*y;}
 vec3 position(int x,int y,int z)const{return lower+vec3(x+.5f,y+.5f,z+.5f)*spacing;}
 bool valid(int x,int y,int z)const{
  return unsigned(x)<unsigned(width)&&unsigned(y)<unsigned(height)&&unsigned(z)<unsigned(width);
 }
 vec3 span()const{return vec3(width,height,width)*spacing;}
 void start(vec3 anchor,int quality){
  centre=anchor;
  int w=quality==3?48:quality==2?40:quality==1?28:18;
  int h=quality==3?18:quality==2?14:quality==1?10:9;
  startGrid(w,h,2.f,centre-vec3(w/2,h/3,w/2)*2.f,quality);
 }
 void startGrid(int w,int h,float pitch,vec3 origin,int quality){
  width=w;height=h;spacing=pitch;plane=width*width;lower=origin;
  cells.assign(height*plane,{});
  tops.assign(plane,lower.y);
  pixels.resize(cells.size());
  rays.clear();
  // Quadrature on the six faces, twelve edges and eight corners of a
  // cube. The lighter modes omit the edge directions.
  for(int z=-1;z<=1;z++)for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){
   int count=x*x+y*y+z*z;
   if(!count||(count==2&&quality<3))continue;
   rays.push_back({x,y,z,index(x,y,z),count==1?1.f:count==2?.85f:.77f,normalize(vec3(x,y,z))});
  }
  float sum=0;
  for(auto&ray:rays)sum+=ray.weight;
  for(auto&ray:rays)ray.weight/=sum;
 }
 void column(int x,int z,float bottom,float top,vec3 albedo){
  if(top<=bottom)return;
  tops[x+width*z]=max(tops[x+width*z],top);
  int a=max(0,int(ceil((bottom-lower.y)/spacing-.5f)));
  int b=min(height,int(ceil((top-lower.y)/spacing-.5f)));
  for(int y=a;y<b;y++){
   auto&c=cells[index(x,y,z)];
   c.solid=true;c.colour=albedo;
  }
 }
 // Fill concave footprints using the even-odd rule. A station podium or
 // bridge is a slab with a real underside. Never extrude it down to grade.
 void building(const vector<vec3>&polygon,float base,float roof,vec3 paint){
  if(polygon.size()<3||roof<lower.y)return;
  float low=1e6f,high=-1e6f;
  for(vec3 p:polygon){low=min(low,p.z);high=max(high,p.z);}
  int start=max(0,int(ceil((low-lower.z)/spacing-.5f)));
  int end=min(width,int(ceil((high-lower.z)/spacing-.5f)));
  vector<float> cut;
  for(int z=start;z<end;z++){
   float row=position(0,0,z).z;
   cut.clear();vec3 a=polygon.back();
   for(auto b:polygon){
    if((a.z>row)!=(b.z>row))cut.push_back(a.x+(b.x-a.x)*((row-a.z)/(b.z-a.z)));
    a=b;
   }
   std::sort(cut.begin(),cut.end());
   for(size_t j=1;j<cut.size();j+=2){
    int u=max(0,int(ceil((cut[j-1]-lower.x)/spacing-.5f)));
    int v=min(width,int(ceil((cut[j]-lower.x)/spacing-.5f)));
    for(int x=u;x<v;x++)column(x,z,base,roof,paint*paint*.76f);
   }
  }
 }
 // Splat luminaires into the receiving air cells. Don't send energy
 // through the solid middle of a wall. The nearest point lights are
 // evaluated separately in the material shader for their specular lobe.
 void illuminate(const Light&light,vector<float>*potential=nullptr){
  float radius=min(14.f,light.radius);
  if(radius<.1f)return;
  vec3 q=(light.p-lower)/spacing;
  ivec3 a=max(ivec3(0),ivec3(floor(q-radius/spacing)));
  ivec3 b=min(ivec3(width-1,height-1,width-1),ivec3(floor(q+radius/spacing)));
  for(int y=a.y;y<=b.y;y++)for(int z=a.z;z<=b.z;z++)for(int x=a.x;x<=b.x;x++){
   float d2=len2(position(x,y,z)-light.p);
   if(d2>=radius*radius)continue;
   auto&c=cells[index(x,y,z)];
   if(c.solid)continue;
   float aperture=light.distribution(light.p-position(x,y,z));
   if(aperture<=0.f)continue;
   vec3 energy=light.color*(aperture*sq(1.f-d2/sq(radius))/(1.f+.13f*d2));
   if(potential)(*potential)[index(x,y,z)]+=energy.r+energy.g+energy.b;
   vec3 path=q-vec3(x+.5f,y+.5f,z+.5f);
   int steps=int(ceil(max(abs(path.x),max(abs(path.y),abs(path.z)))));
   bool clear=true;
   for(int j=1;j<steps;j++){
    ivec3 p=ivec3(floor(vec3(x+.5f,y+.5f,z+.5f)+path*(float(j)/steps)));
    if(valid(p.x,p.y,p.z)&&cells[index(p.x,p.y,p.z)].solid){clear=false;break;}
   }
   if(clear)c.source+=energy;
  }
 }
 // Trace direct sunlight once per voxel using the vertical extent of
 // each column. This affects the diffuse bounce only. Fine shadow tests
 // (railings, trees, overhangs) stay in the high-resolution depth maps.
 bool sunlit(int x,int y,int z,vec3 sun)const{
  vec3 p(x+.5f,y+.5f,z+.5f);
  vec3 step=sun/max(.001f,max(abs(sun.x),abs(sun.z)));
  for(int i=1;i<width;i++){
   p+=step;
   if(p.x<0||p.z<0||p.x>=width||p.z>=width)break;
   if(p.y<height){
    if(cells[index(int(p.x),int(p.y),int(p.z))].solid)return false;
   }else if(tops[int(p.x)+width*int(p.z)]>lower.y+p.y*spacing+.15f)return false;
  }
  return true;
 }
 vector<vec3> flux,previous;
 vector<u8> lit;
 int pass=0;
 void prepare(vec3 sun,vec3 direct){
  pass=0;
  flux.resize(cells.size());
  previous.resize(cells.size());
  lit.assign(cells.size(),0);
  if(len2(direct)>.0001f)for(int y=0;y<height;y++)for(int z=0;z<width;z++)for(int x=0;x<width;x++){
   int i=index(x,y,z);
   if(!cells[i].solid)lit[i]=sunlit(x,y,z,sun);
  }
 }
 // Travel along each discrete ordinate from the source toward the
 // receiver. Front-to-back sweeps reuse every upstream ray segment.
 // A solid-to-air boundary starts a new ray. No propagation across
 // solids or wrap from one row into the next.
 bool advance(vec3 sun,vec3 direct,vec3 sky,int budget){
  int count=int(rays.size());
  while(pass<2*count&&budget-->0){
    bool bounce=pass>=count;
    auto&r=rays[pass%count];
    float cosSun=max(0.f,dot(r.direction,sun));
    vec3 diffuse=sky*(.46f+.42f*r.direction.y);
    float decay=exp(-spacing*length(vec3(r.dx,r.dy,r.dz))/17.f);
    int dir=r.offset<0?-1:1;
    int first=dir<0?int(cells.size())-1:0;
    for(int y=0;y<height;y++)for(int z=0;z<width;z++)for(int x=0;x<width;x++){
     int i=first+dir*index(x,y,z);
     auto&receiver=cells[i];
     if(receiver.solid)continue;
     if(!valid(x-dir*r.dx,y-dir*r.dy,z-dir*r.dz)){flux[i]={};continue;}
     int j=i-r.offset;
     auto&surface=cells[j];
     if(surface.solid){
      vec3 energy=bounce?previous[i]:diffuse+direct*(lit[i]*cosSun)+receiver.source;
      flux[i]=surface.colour*energy;
     }else flux[i]=flux[j]*decay;
     receiver.incoming+=flux[i]*r.weight;
    }
    if(++pass==count)for(size_t i=0;i<cells.size();i++)previous[i]=cells[i].incoming;
  }
  if(pass<2*count)return false;
  // Square-root encoding preserves dim coloured returns. The validity
  // weight prevents trilinear filtering from darkening probes next to
  // invalid samples inside a building or just below the pavement.
  for(size_t i=0;i<cells.size();i++){
   auto&c=cells[i];
   vec3 e=c.incoming+.095f*c.source;
   pixels[i]=c.solid?0:packUnorm4x8(vec4(sqrt(clamp(e,vec3(0),vec3(1))),1));
  }
  return true;
 }
 void solve(vec3 sun,vec3 direct,vec3 sky){
  prepare(sun,direct);
  advance(sun,direct,sky,2*int(rays.size()));
 }
};

// Two-phase publication keeps the last complete volume bound while a
// new neighbourhood is solved. Stills, regeneration and hard camera
// cuts finish synchronously. An ordinary walk amortizes the same work.
struct LightVolume {
 Irradiance job;
 GLuint texture=0;
 int quality=-1,weather=-1,allocatedWidth=0;
 u32 signature=0;
 size_t damage=0;
 vec3 anchor{1e6},minimum{},inverseExtent{};
 bool pending=false,valid=false,rebuild=false;
 bool enabled=!std::getenv("HARBOUR_NO_GI");
 void init(){
  glGenTextures(1,&texture);
  glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_3D,texture);
  glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  for(auto axis:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T,GL_TEXTURE_WRAP_R})
   glTexParameteri(GL_TEXTURE_3D,axis,GL_CLAMP_TO_EDGE);
  const u32 black=0;
  glTexImage3D(GL_TEXTURE_3D,0,GL_RGBA8,1,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,&black);
 }
 template<class Engine,class Gather>
 void update(Engine&r,bool streaming,size_t down,Gather gather){
  if(!enabled||r.cam.interior>=.99f)return;
  // The Fast grid tracks a shorter reach. Keep the 1 m contact layer
  // centred on the walker without refreshing it on every step.
  float stride=r.quality==0?4.f:8.f;
  vec3 target=round(r.cam.eye/stride)*stride;
  bool cut=signature!=seed||quality!=r.quality||weather!=r.weather||damage!=down||
           distance(anchor,target)>18.f||!valid||r.temporal.still;
  if(streaming)rebuild=true;
  const auto&climate=r.climate();
  vec3 sun=r.sunlight.beam;
  vec3 direct=r.weather==4?vec3(1.76,.736,.232)*.88f:vec3(1.69,1.48,1.27)*sq(climate.day);
  direct*=1.f-.942f*climate.cloud;
  vec3 sky=mix(vec3(.018,.04,.084),vec3(.391,.491,.638),climate.day);
  if(r.weather==4)sky*=vec3(1.31,1.,.72);
  if(r.weather==3)sky*=vec3(.76,.79,.79);
  if((!pending||cut)&&(anchor!=target||signature!=seed||quality!=r.quality||weather!=r.weather||
      damage!=down||(!streaming&&rebuild)||!valid)){
   job.start(target,r.quality);
   gather(job,climate.day);
   job.prepare(sun,direct);
   pending=true;rebuild=streaming;
   signature=seed;quality=r.quality;weather=r.weather;damage=down;
  }
  if(pending&&job.advance(sun,direct,sky,cut?64:4)){
   glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_3D,texture);
   // The final layer goes to the same texture in the same upload. Street
   // and rain shaders clamp the light lookup to the last irradiance slice.
   int layers=job.height+1;
   job.pixels.resize(layers*job.plane);
   job.pavement.encode(job.pixels.data()+job.height*job.plane,job.lower.y,job.span().y);
   if(allocatedWidth!=job.width){
    glTexImage3D(GL_TEXTURE_3D,0,GL_RGBA8,job.width,job.width,layers,0,GL_RGBA,GL_UNSIGNED_BYTE,job.pixels.data());
    allocatedWidth=job.width;
   }else glTexSubImage3D(GL_TEXTURE_3D,0,0,0,0,job.width,job.width,layers,GL_RGBA,GL_UNSIGNED_BYTE,job.pixels.data());
   minimum=job.lower;inverseExtent=1.f/job.span();anchor=job.centre;
   valid=true;pending=false;
  }
  r.world.set("volumeOrigin",minimum);r.world.set("volumeScale",inverseExtent);
 }
};
