#pragma once
#ifndef __EMSCRIPTEN__
#include "render.hpp"
#include "ferry_deck.hpp"

// Native filming insert. The shop and boat retain their normal lighting,
// depth, reflections and occupancy. The camera and the print follow the
// same local deck pose. No image or GL state is allocated during gameplay.
namespace keepsake {
enum class Shot { None, Checkout, Ferry };
struct Site {
 vec3 center;
 mat3 axes; // +X reads left to right, +Z runs down the print
 vec2 size;
 float turn;
 bool deck;
 explicit Site(Shot shot):deck(shot==Shot::Ferry){
  if(deck){
   const auto&v=ferry::spec(ferry::Vessel::Star);
   constexpr int seat=89; // lower gallery, outboard, permanently unoccupied
   const auto&window=ferry::seats(v).at(seat);
   center=window.p+.511f*Y;
   // The ship's local bow frame is reflected. Face the open window
   // from the aisle and preserve the original image's handedness.
   axes={-Z,Y,-X};size={.143f,.081f};turn=.112f;
  }else{
   // Fitted 7-Eleven, Mong Kok. The customer side of the scanner has
   // 22 cm of clear stone. Leave room on the left for the card reader.
   vec3 r(.98205876f,0,-.18857515f),n=out(r);
   center=vec3(513.1699829f,5.0807433f,-23.1174717f)+Y*.9495f+n*.610f+r*.025f;
   axes={r,Y,n};size={.228f,.04535f};turn=-.192f;
  }
 }
 mat3 paper()const{
  return axes*mat3(rotate(mat4(1),-turn,Y));
 }
};

namespace detail {
// Retain the lens-to-paper vector before adding kilometre-scale world
// coordinates. A float rounding error there is visible at macro scale.
struct Pose {
 Shot shot=Shot::None;
 vec3 eye{},relative{};
 mat4 vessel{1};
};
inline thread_local Pose pose{};
}

// Progress 0 establishes the counter or the seat. Progress 1 fills the
// frame with the photograph. The caller controls the clock and easing.
inline void camera(Camera&cam,Shot shot,const mat4&vessel=mat4(1),float progress=1.f){
 if(shot==Shot::None)return;
 Site s(shot);
 float t=clamp(progress,0.f,1.f);
 vec3 a=s.deck?vec3(-.325f,.969f,1.421f):vec3(-.128f,.655f,.942f);
 vec3 b=s.deck?vec3(.012f,.151f,.082f):vec3(.013f,.208f,.109f);
 // Interpolate on a logarithmic distance scale so that a dolly move
 // still spends time on the small print at the end of the shot.
 float ratio=length(a)/length(b),u=(ratio-pow(ratio,1.f-t))/(ratio-1.f);
 vec3 offset=mix(a,b,u)+vec3(-.036f,.009f,0)*sin(PI*u);
 float tilt=1.f-pow(max(0.f,1.f-u),s.deck?1.64f:1.55f);
 vec3 target=mix(s.deck?vec3(-.565f,.419f,-.488f):vec3(-.046f,.294f,-.24f),
                 s.deck?vec3(0,.001f,.0062f):vec3(.003f,.001f,.001f),tilt);
 mat3 basis=mat3(vessel)*s.axes;
 cam.eye=vec3(vessel*vec4(s.center,1))+basis*offset;
 cam.dir=unit(basis*(target-offset));
 cam.nearPlane=.045f;cam.fov=mix(s.deck?46.f:49.5f,s.deck?36.4f:35.6f,t);
 detail::pose={shot,cam.eye,-basis*offset,vessel};
 // Compensate for the deck's pitch and roll, including near overhead.
 vec3 right=unit(cross(cam.dir,Y)),up=unit(cross(right,cam.dir));
 cam.roll=atan2(dot(right,basis[1])*length(cross(cam.dir,Y)),dot(up,basis[1]));
}

// A 0.26 mm photographic stock with rolled edges and a shallow warp.
// Measure the surface in paper space before translating it to the city.
struct Stock:Site {
 explicit Stock(Shot shot):Site(shot){}
 vec3 surface(vec2 uv)const{
  auto q=(uv-.5f)*size;
  float u=uv.x,v=uv.y;
  float left=max(0.f,1.f-u/(deck?.178f:.106f));
  float right=max(0.f,1.f-(1.f-u)/(deck?.252f:.143f));
  float curl=sq(left)*(.0029f+.0037f*sq(v))+sq(right)*(.0033f+.0077f*sq(1.f-v));
  float wave=.00061f*sq(sin(5.1f*u+1.23f*v-.29f))+.00058f*sq(v-.43f);
  float shrink=.0019f*left*left*left-.0027f*right*right*right;
  return {q.x+shrink,.00042f+curl+wave,q.y};
 }
 vec3 normal(vec2 uv)const{
  vec2 x(.002f,0),y(0,.003f);
  return normalize(cross(surface(uv+y)-surface(uv-y),surface(uv+x)-surface(uv-x)));
 }
 void bead(Mesh&m,vec2 uv,float radius)const{
  vec3 p=surface(uv),up=normal(uv),r=unit(X-up*up.x),z=cross(r,up);
  int count=radius>.001f?19:11;
  constexpr int bands=5;
  float arc=1.037f,sphere=radius/sin(arc);
  Paint water(0xffffff,2,radius);
  u32 tip=u32(m.v.size());
  m.vertex(p+up*(sphere*(1-cos(arc))),up,uv,water);
  for(int j=1;j<=bands;j++){
   float latitude=arc*j/bands;
   u32 start=u32(m.v.size());
   for(int k=0;k<count;k++){
    float a=2*PI*k/count;
    auto radial=r*cos(a)+z*sin(a);
    auto n=up*cos(latitude)+radial*sin(latitude);
    vec3 dp=sphere*(n-up*cos(arc));
    m.vertex(p+dp+up*.000017f,n,uv+vec2(dp.x,dp.z)/size,water);
   }
   for(int k=0;k<count;k++){
    u32 a=start+k,b=start+(k+1)%count;
    if(j==1)m.idx.insert(m.idx.end(),{tip,b,a});
    else m.idx.insert(m.idx.end(),{a-count,b-count,a,b-count,b,a});
   }
  }
 }
 Mesh print()const{
  Mesh m;
  int w=deck?72:102,h=deck?36:20;
  for(int j=0;j<=h;j++)for(int i=0;i<=w;i++){
   vec2 uv(float(i)/w,float(j)/h);
   m.vertex(surface(uv),normal(uv),uv,{0xffffff,0});
  }
  for(int j=0;j<h;j++)for(int i=0;i<w;i++){
   u32 a=j*(w+1)+i,b=a+1,c=a+w+1;
   m.idx.insert(m.idx.end(),{a,c,b,c,c+1,b});
  }
  for(int k=0;k<4;k++){
   vec2 corner(k==1||k==2,k>=2);
   vec2 delta(k==0?1:k==2?-1:0,k==1?1:k==3?-1:0);
   int n=k%2?h:w;
   for(int i=0;i<n;i++){
    auto a=surface(corner+delta*(float(i)/n)),b=surface(corner+delta*(float(i+1)/n));
    m.quad(a-.00026f*Y,b-.00026f*Y,b,a,{0xffffff,1});
   }
  }
  // Small beads belong to the paper, never to the lens or screen.
  bead(m,{.079f,.858f},.00126f);
  bead(m,{.095f,.898f},.00056f);
  bead(m,{.764f,.112f},.00084f);
  bead(m,{.965f,.217f},.00061f);
  if(deck){
   bead(m,{.846f,.883f},.00171f);
   bead(m,{.869f,.852f},.00073f);
   bead(m,{.883f,.904f},.00043f);
  }
  return m;
 }
 Mesh penumbra()const{
  Mesh m;
  if(deck){
   // Match the footprint of the existing window-seat cushion. Its
   // plain upholstery needs a little fibre at this working distance.
   auto q=transpose(paper())*axes;
   m.rect(Y*.000104f,q[0]*.4058f,-q[2]*.4468f,{0xffffff,3});
  }else{
   vec2 margin=.015f/size;
   m.rect(Y*.000104f,X*(size.x+.03f),-Z*(size.y+.03f),{0xffffff,3},-margin,vec2(1)+margin);
  }
  return m;
 }
};

namespace detail {
constexpr const char* vertex=R"GLSL(#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec2 coordinates;
layout(location=2) in vec4 normal;
layout(location=3) in vec4 tint;
layout(location=4) in float amount;
uniform mat4 vp,placement;
out vec3 p,n;
out vec2 uv;
flat out int kind;
out float radius;
void main(){
 p=position;n=normal.xyz;uv=coordinates;
 radius=amount;kind=int(tint.a*255.+.5);
 gl_Position=vp*placement*vec4(position,1.);
}
)GLSL";
constexpr const char* fragment=R"GLSL(#version 330 core
in vec3 p,n;
in vec2 uv;
in float radius;
flat in int kind;
uniform sampler2DArray photos;
uniform vec3 lens;
uniform bool deck,cushion;
uniform vec2 size;
out vec4 frag;
float grain(vec2 cell){
 vec3 v=fract(cell.xyx*vec3(.1031,.103,.0973));
 v+=dot(v,v.yzx+33.33);
 return fract((v.x+v.y)*v.z);
}
vec3 exposed(vec2 st){
 vec2 area=size;
 float layer=0.;
 if(!deck){
  float gutter=.00172,edge=.00214;
  area.x=(size.x-2.*(gutter+edge))/3.;
  area.y=area.x*.5625;
  float x=st.x*size.x-edge;
  layer=clamp(floor((x+gutter*.5)/(area.x+gutter)),0.,2.);
  st=vec2((x-layer*(area.x+gutter))/area.x,.5+(st.y-.5)*size.y/area.y);
 }
 vec2 dx=dFdx(uv)*size/area,dy=dFdy(uv)*size/area;
 vec2 w=max(abs(dx)+abs(dy),vec2(.00003));
 vec2 mask=smoothstep(-w*.54,w*.54,min(st,1.-st));
 vec3 base=textureGrad(photos,vec3(clamp(st,0.,1.),layer),dx*.76,dy*.76).rgb;
 // A dye print retains a dark toe and cannot emit the highlights of
 // the original scene. Simulate reflected light off a satin emulsion.
 base=pow(max(base,vec3(.0)),vec3(.918))*.956+.026;
 return mix(vec3(.948,.942,.916),base,deck?1.:mask.x*mask.y);
}
void main(){
 if(kind==3){
  // The lifted wet edge casts a softer and more displaced penumbra.
  float edge=smoothstep(.22,.51,abs(p.x)/size.x);
  float softness=.0006+.0029*edge;
  vec2 d=abs(p.xz-vec2(.00081,.00096)*(.42+edge))-.5*size;
  float outside=length(max(d,vec2(0.)))+min(max(d.x,d.y),0.);
  float shadow=.423*(1.-smoothstep(-softness,softness*2.,outside));
  shadow+=.124*(1.-smoothstep(-.004,.0076,outside));
  vec3 penumbra=vec3(.051,.035,.032);
  if(cushion){
   vec2 seat=(uv-.5)*vec2(.4058,.4468);
   vec2 dUV=.5-abs(uv-.5);
   float seam=min(.4058*dUV.x,.4468*dUV.y);
   float pixel=max(.00001,length(fwidth(seat)));
   vec2 q=seat*vec2(902.,737.);
   float weave=sin(q.x*6.283)*cos(q.y*3.142)+.6*cos(q.y*6.283);
   float grain1=grain(floor(q))-.5;
   float grain2=grain(floor(q*2.7))-.5;
   float groove=1.-smoothstep(.00068,.00129+pixel,abs(seam-.0084));
   float seamGlow=1.-smoothstep(.0006,.0023+pixel,abs(seam-.0117));
   float surface=(.015*weave+.035*grain1)*(1.-smoothstep(.00034,.00094,pixel));
   surface+=.049*grain2*(1.-smoothstep(.0002,.00052,pixel));
   surface+=.075*seamGlow-.173*groove-.071*(1.-smoothstep(.0,.004,seam));
   float fibre=clamp(abs(surface),0.,1.);
   vec3 tint=surface<0.?vec3(.124,.077,.032):vec3(1.,.928,.81);
   float opacity=shadow+fibre*(1.-shadow);
   frag=vec4(mix(tint,penumbra,shadow/max(.0001,opacity)),opacity);return;
  }
  frag=vec4(penumbra,shadow);return;
 }
 vec3 normal=normalize(n),view=normalize(lens-p);
 if(kind==1){frag=vec4(.451,.425,.371,.0);return;}
 vec2 st=uv;
 if(kind==2)st-=normal.xz*radius*.39/size;
 vec3 colour=exposed(st);
 vec3 key=normalize(deck?vec3(-.44,1.,.51):vec3(-.41,1.,-.51));
 float wrap=.626+.375*max(.0,dot(key,normal));
 vec3 gain=deck?vec3(.913,.88,.875):vec3(.986,.956,.916);
 float pixel=max(.00001,length(fwidth(p.xz)));
 float paper=grain(floor(p.xz*6350.))-.5;
 float mottle=grain(floor(p.xz*1660.))-.5;
 colour*=gain*wrap*(1.+.037*paper*(1.-smoothstep(.00017,.00059,pixel))+.017*mottle);
 vec3 ray=reflect(-view,normal);
 float rim=pow(1.-clamp(dot(view,normal),.0,1.),4.);
 // Project the moving reflection of a long ceiling fitting over each
 // curl. Soft cool window light fills the opposite edge on the ferry.
 vec2 q=p.xz+ray.xz*(.431-p.y)/max(.047,ray.y);
 float lamp=abs(q.y+q.x*.23+(deck?.288:.246));
 float strip=(1.-smoothstep(.009,.025,lamp))*(1.-smoothstep(.178,.318,abs(q.x)));
 float lobe=1.-smoothstep(.0,.109,lamp);
 vec3 shine=vec3(1.,.949,.844)*(.029*lobe+.081*strip);
 shine+=vec3(.179,.227,.303)*rim;
 if(deck)shine+=vec3(.026,.054,.083)*smoothstep(.53,1.08,-ray.z);
 if(kind==2){
  float glint=smoothstep(.908,.993,dot(ray,key));
  float side=smoothstep(.949,.999,dot(ray,normalize(vec3(.18,.46,-.82))));
  colour*=.78+.23*normal.y;
  colour+=vec3(1.,.92,.82)*(1.43*glint+.594*strip)+vec3(.615,.813,1.)*side;
  colour+=vec3(.131,.172,.229)*(1.-normal.y);
 }
 frag=vec4(colour+shine,0.);
}
)GLSL";

struct Print {
 GPU photo,shadow;
 Shader program;
 GLuint array=0;
 void compile(GLenum stage,const char*source){
  GLuint shader=glCreateShader(stage);
  glShaderSource(shader,1,&source,nullptr);glCompileShader(shader);
  GLint compiled=0;glGetShaderiv(shader,GL_COMPILE_STATUS,&compiled);
  if(!compiled){
   char log[2048]={};glGetShaderInfoLog(shader,sizeof(log),nullptr,log);
   glDeleteShader(shader);throw std::runtime_error(string("Film print shader: ")+log);
  }
  glAttachShader(program.id,shader);glDeleteShader(shader);
 }
 void init(Shot shot,const char*last){
  Stock s(shot);
  program.id=glCreateProgram();compile(GL_VERTEX_SHADER,vertex);compile(GL_FRAGMENT_SHADER,fragment);
  glLinkProgram(program.id);program.check("photograph");
  glGenTextures(1,&array);glBindTexture(GL_TEXTURE_2D_ARRAY,array);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  const char*strip[]={"raw/one-frame/plates/flight.png","raw/one-frame/plates/clock.png","raw/one-frame/plates/ferry.png"};
  int layers=s.deck?1:3,w=0,h=0;
  for(int i=0;i<layers;i++){
   int width=0,height=0,channels=0;
   const char*name=s.deck?last:strip[i];
   std::unique_ptr<stbi_uc,decltype(&stbi_image_free)> image(stbi_load(name,&width,&height,&channels,4),stbi_image_free);
   if(!image||width*9!=height*16||(i&&(width!=w||height!=h)))
    throw std::runtime_error(string("Expected matching 16:9 film plate at ")+name);
   if(!i){w=width;h=height;glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGB8,w,h,layers,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);}
   glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,i,w,h,1,GL_RGBA,GL_UNSIGNED_BYTE,image.get());
  }
  glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
  photo.upload(s.print());shadow.upload(s.penumbra());
 }
 void reset(){
  if(array)glDeleteTextures(1,&array);
  if(program.id)glDeleteProgram(program.id);
  photo.release();shadow.release();
  array=program.id=0;program.locations.clear();
 }
 // Process exit may run static destructors after the context was lost.
 ~Print(){photo.vao=shadow.vao=0;}
};
inline std::array<Print,2> cache{};
} // namespace detail

// Release context-owned resources at the end of a capture session.
inline void reset(){
 for(auto&item:detail::cache)item.reset();
 detail::pose={};
}

// Call once between the 3D scene and Renderer::finish, before transparent
// panes and the camera passes. The two prints need no gameplay residency.
inline void draw(Renderer&r,Shot shot,const mat4&vessel=mat4(1),
                 const char*last="raw/one-frame/plates/last.png"){
 if(shot==Shot::None)return;
 Site site(shot);
 auto&item=detail::cache[site.deck];
 GLint active=0,previous=0;
 glGetIntegerv(GL_ACTIVE_TEXTURE,&active);glActiveTexture(GL_TEXTURE15);
 glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY,&previous);
 if(!item.array)try{
  item.init(shot,last);
 }catch(...){
  item.reset();glBindTexture(GL_TEXTURE_2D_ARRAY,GLuint(previous));glActiveTexture(GLenum(active));
  throw;
 }
 glBindTexture(GL_TEXTURE_2D_ARRAY,item.array);
 mat3 basis=mat3(vessel)*site.paper();
 vec3 center=(vec3(vessel[3])-r.cam.eye)+mat3(vessel)*site.center;
 auto&pose=detail::pose;
 if(pose.shot==shot&&pose.eye==r.cam.eye&&pose.vessel==vessel)
  center=pose.relative;
 // The fastest cabin model has only the varnished bench beneath the cushion.
 if(site.deck&&!r.quality)center-=basis[1]*.0295f;
 mat4 placement(basis);placement[3]=vec4(center,1);
 auto&program=item.program;
 program.use();program.set("vp",r.cam.vp);program.set("placement",placement);
 program.set("lens",transpose(basis)*(-center));
 program.set("deck",int(site.deck));program.set("cushion",int(site.deck&&r.quality));
 program.set("size",site.size);program.set("photos",15);
 glEnable(GL_DEPTH_TEST);glEnable(GL_BLEND);glDepthMask(GL_FALSE);
 glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO,GL_ONE);
 r.triangles+=item.shadow.draw(-1);
 glDisable(GL_BLEND);glDepthMask(GL_TRUE);
 r.triangles+=item.photo.draw(-1);r.draws+=2;
 glBindTexture(GL_TEXTURE_2D_ARRAY,GLuint(previous));glActiveTexture(GLenum(active));
 r.world.use();
}
} // namespace keepsake
#endif
