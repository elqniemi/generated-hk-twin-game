#pragma once
#include "base.hpp"
enum Mat{ASPHALT,PAVING,PLASTER,CONCRETE,FACADE,STONE,TERRAZZO,MOSAIC,SHUTTER,PLATE,GRASS,WORN,SLAB,STAINS,BRICK,ROCK,
 PLAIN,GLASS,METAL,LABEL,SHOP,WINDOWS,POSTER,TOWER,SEA,ROOM,LEAF,SHADOW,RAILGLASS,TACTILE,STRIPE,GROUND,
 LED=39,UI=64,UITEXT,UICIRCLE,
 HILL_TREAD=90,HILL_RISER,URBAN_TREAD,URBAN_RISER,HILL_WALK,HILL_SLAB,
 PATH_PAVERS,PATH_STONE,PATH_SETTS,PATH_EARTH,PATH_GRAVEL,PATH_TIMBER,
 PATH_PLATES,STONE_TREAD,STONE_RISER,LUMINAIRE,ARCADE_PLASTER,NEON_GLASS,DRAIN_IRON,
 HARBOUR_SIGN=120};
struct Paint {
 vec3 c;int m;float e;
 Paint(vec3 color,int mat=PLAIN,float emit=0):c(color),m(mat),e(emit){}
 Paint(u32 color=0xffffff,int mat=PLAIN,float emit=0):Paint(rgb(color),mat,emit){}
 u32 pack()const{return packUnorm4x8(vec4(c,m/255.f));}
};
struct Vertex{vec3 pos;vec2 uv;u32 normal,color;float emit;};
struct Instance{vec3 center,r,u,n;u32 color;float emit;};
struct Light{
 vec3 p,color;
 float radius;
 // Horizontal half-axis of a luminous opening, or the unit vector
 // pointing across the street for a directional luminaire.
 vec2 halfSpan{};
 u32 downlight=0; // Keep the packed mesh deterministic, including its last four bytes.
 float span()const{return downlight?0.f:length(halfSpan);}
 // Projected sideways throw of a shielded lamp. The mounting arm
 // biases the light away from the pole and towards the carriageway.
 float distribution(vec3 toLamp)const{
  if(!downlight)return 1;
  float cone=(toLamp.y-.19f*dot(flat(toLamp),halfSpan))/sqrtf(max(.0001f,len2(toLamp)));
  return smoothstep(.16f,.76f,cone)*(2.18f-.88f*cone*cone);
 }
};
struct Mesh{
 vector<Vertex> v;vector<u32> idx,transparent;vector<Instance> boxes;
 vector<Light> lights;
 void clear(){v.clear();idx.clear();transparent.clear();boxes.clear();lights.clear();}
 void light(vec3 p,vec3 c,float radius){lights.push_back({p,c,radius});}
 void streetLamp(vec3 p,vec3 c,float radius,vec3 arm){
  lights.push_back({p,c,radius,flat(unit(horiz(arm),X)),true});
 }
 void vertex(vec3 p,vec3 n,vec2 uv,Paint c){
  v.push_back({p,uv,packSnorm4x8(vec4(n,0)),c.pack(),c.e});
 }
 void tri(vec3 a,vec3 b,vec3 c,Paint color){
  vec3 n=unit(cross(b-a,c-a),Y);u32 j=v.size();
  vertex(a,n,{0,1},color);vertex(b,n,{1,1},color);vertex(c,n,{.5,0},color);
  idx.insert(idx.end(),{j,j+1,j+2});
 }
 // a,b at bottom, c,d at top. Texture coordinates start at the upper left.
 void quad(vec3 a,vec3 b,vec3 c,vec3 d,Paint color,vec2 uv0={0,0},vec2 uv1={1,1}){
  vec3 n=unit(cross(b-a,d-a),Y);u32 j=v.size();
  vertex(a,n,{uv0.x,uv1.y},color);vertex(b,n,uv1,color);
  vertex(c,n,{uv1.x,uv0.y},color);vertex(d,n,uv0,color);
  idx.insert(idx.end(),{j,j+1,j+2,j,j+2,j+3});
 }
 void rect(vec3 p,vec3 w,vec3 h,Paint c,vec2 uv0={0,0},vec2 uv1={1,1}){
  vec3 a=p-(w+h)*.5f;quad(a,a+w,a+w+h,a+h,c,uv0,uv1);
 }
 void pane(vec3 p,vec3 w,vec3 h,Paint c,vec2 size={1,1}){
  rect(p,w,h,c,{0,0},size);
  transparent.insert(transparent.end(),idx.end()-6,idx.end());idx.resize(idx.size()-6);
 }
 void image(vec3 p,vec3 w,vec3 h,int mat,int cell=0,int cols=3,float e=.7f,vec3 tint=vec3(1)){
  vec2 start=vec2(cell%cols,cell/cols);
  rect(p,w,h,{tint,mat,e},(start+.009f)/float(cols),(start+.991f)/float(cols));
 }
 void box3(vec3 p,vec3 r,vec3 u,vec3 n,Paint c){
  if(dot(cross(r,u),n)<0)n=-n;
  boxes.push_back({p,r,u,n,c.pack(),c.e});
 }
 void box(vec3 p,vec3 r,float w,float h,float d,Paint c){
  box3(p,r*w,Y*h,out(r)*d,c);
 }
 void block(vec3 p,float w,float h,float d,Paint c){box(p,X,w,h,d,c);}
 void bar(vec3 a,vec3 b,float w,float d,Paint c){
  vec3 u=b-a;vec3 r=unit(cross(Y,u),X);vec3 n=unit(cross(r,u),Z);
  box3((a+b)*.5f,r*w,u,n*d,c);
 }
 // Shared rim normals give cylindrical railings a continuous specular lobe.
 void rod(vec3 a,vec3 b,float radius,Paint c,int sides=9){
  vec3 d=unit(b-a),r=unit(cross(Y,d),X),up=cross(d,r);
  float l=length(a-b);
  for(int j=0;j<=sides;j++){
   float angle=j*(2.f*PI/sides);vec3 n=cos(angle)*r+sin(angle)*up;
   u32 base=v.size();
   vertex(a+n*radius,n,{float(j)/sides,0},c);
   vertex(b+n*radius,n,{float(j)/sides,l},c);
   if(j)idx.insert(idx.end(),{base-2,base-1,base,base,base-1,base+1});
  }
 }
 void tube(vec3 a,vec3 b,float r,float r2,Paint c,int sides=8,bool caps=true){
  vec3 n=unit(b-a),u=unit(cross(Y,n),X),v=cross(n,u);
  vec3 last=u;
  for(int i=1;i<=sides;i++){
   float t=i*2*PI/sides;vec3 s=cos(t)*u+sin(t)*v;
   quad(a+last*r,a+s*r,b+s*r2,b+last*r2,c);
   if(caps){tri(b,b+last*r2,b+s*r2,c);tri(a,a+s*r,a+last*r,c);}
   last=s;
  }
 }
 void circle(vec3 p,vec3 r,vec3 u,Paint c,int sides=16){
  vec3 last=r;
  for(int i=1;i<=sides;i++){
   float t=i*2*PI/sides;vec3 s=cos(t)*r+sin(t)*u;
   tri(p,p+last,p+s,c);last=s;
  }
 }
 void text(vec3 center,vec3 dir,vec3 up,float size,const string&s,Paint c,float maxw=1e5f,int align=0){
  if(s.empty())return;
  float full=width(s);
  text(center,dir,up,size,utf8(s),full,c,maxw,align);
 }
 // Reuse a fitted line for both faces of a lightbox and their relief shadows.
 void text(vec3 center,vec3 dir,vec3 up,float size,const vector<u32>&chars,float full,Paint c,float maxw,int align=0){
  if(full<.001f)return;
  float scale=min(size,maxw/full);
  // Preserve the shape of the lettering on a very long sign.
  vec3 r=dir*scale,h=up*min(size,scale*1.19f);
  vec3 p=center-r*full*(.5f+.5f*align);
  for(auto ch:chars){
   auto it=db.glyphs.find(ch);auto g=it!=db.glyphs.end()?it->second:db.glyphs.at('?');
   if(ch!=32)rect(p+r*(g.width*.5f),r,h,c,g.uv,g.uv+db.glyphSize);
   p+=r*g.width;
  }
 }
 void sign(vec3 center,vec3 dir,float w,float h,const string&s,u32 color=0xffffff,float e=1){
  auto t=split(s,'|');if(t.empty())return;
  if(t.size()==1)text(center,dir,Y,h*.89f,t[0],{color,LABEL,e},w);
  else{
   text(center+Y*h*.16f,dir,Y,h*.64f,t[0],{color,LABEL,e},w);
   text(center-Y*h*.29f,dir,Y,h*.34f,t[1],{color,LABEL,e},w);
  }
 }
 void polygon(const vector<vec3>&pts,const vector<u16>&ends,Paint mat,float height=0,float scale=.25f){
  if(pts.size()<3)return;
  vector<vector<array<float,2>>> poly(1);int ring=0;u32 j=v.size();
  for(size_t i=0;i<pts.size();i++){
   auto p=pts[i]+height*Y;
   if(ring<int(ends.size())&&i==ends[ring]){poly.emplace_back();ring++;}
   poly.back().push_back({p.x,p.z});vertex(p,Y,flat(p)*scale,mat);
  }
  auto indices=mapbox::earcut<u32>(poly);for(u32 i:indices)idx.push_back(j+i);
 }
};
#include "visibility.hpp"

// Most shop signs, panels, pavement strips and labels share a single
// topology. A VAO can use a prefix of one immutable index buffer for all
// of them. A different winding or a pane interleaved with solid geometry
// must preserve the generator's exact ordering instead.
struct MeshElements {
 enum Layout {Shared,Short,Wide};
 static inline bool keepBed=std::getenv("HARBOUR_NO_SEABED_CULL")!=nullptr;
 // The water is opaque. Pack only completely submerged base terrain
 // after the normal draw range. The lowest displaced water surface is
 // 0.534 m, leaving a margin even during peak chop. All other geometry,
 // including bridges, shore trim and tunnel interiors, stays in order.
 static int splitBed(Mesh&m){
  auto below=[&](u32 i){
   auto&v=m.v[i];u32 mat=v.color>>24;
   return v.pos.y<.34f&&(mat==GROUND||mat==GRASS);
  };
  vector<u32> hidden;
  size_t end=0;
  for(size_t i=0;i<m.idx.size();i+=3){
   auto p=m.idx.data()+i;
   if(below(p[0])&&below(p[1])&&below(p[2])){
    if(hidden.empty())hidden.reserve(m.idx.size()-i);
    hidden.insert(hidden.end(),p,p+3);
   }else{
    if(i!=end)std::copy(p,p+3,m.idx.data()+end);
    end+=3;
   }
  }
  std::copy(hidden.begin(),hidden.end(),m.idx.begin()+end);
  return int(hidden.size());
 }
 static const vector<u16>& quads(){
  static const vector<u16> sequence=[]{
   vector<u16> out;out.reserve(4096*6);
   for(int i=0;i<4096;i++)for(int j:{0,1,2,0,2,3})out.push_back(u16(4*i+j));
   return out;
  }();
  return sequence;
 }
 static Layout layout(const Mesh&m){
  // WebGL 2 reserves 0xffff for primitive restart.
  if(m.v.size()>65535)return Wide;
  size_t count=m.idx.size()+m.transparent.size();
  if(count&&count<=quads().size()&&count%6==0&&m.v.size()==count/6*4&&
     std::equal(m.idx.begin(),m.idx.end(),quads().begin())&&
     std::equal(m.transparent.begin(),m.transparent.end(),quads().begin()+m.idx.size()))return Shared;
  return Short;
 }
 static void narrow(const Mesh&m,vector<u16>&out){
  out.resize(m.idx.size()+m.transparent.size());
  auto end=std::copy(m.idx.begin(),m.idx.end(),out.begin());
  std::copy(m.transparent.begin(),m.transparent.end(),end);
 }
};
struct GPU{
 PacketList packets;
 static inline GLuint clipIndices=0,clipInstances=0,clipVao=0;
#ifndef __EMSCRIPTEN__
 // Cumulative upload traffic through this class, excluding transient
 // visibility lists, mirrors and the shared instance cube.
 static inline size_t indexSource=0,indexSent=0,meshes=0,objects=0;
 static void report(){
  std::cerr<<"Index uploads "<<indexSent<<" of "<<indexSource<<" bytes, "
           <<objects<<" GL objects for "<<meshes<<" meshes\n";
 }
#endif
 GLuint vao=0,vbo=0,ibo=0,inst=0,boxvao=0;
 int indices=0,cubes=0,panes=0,bed=0;
 MeshElements::Layout layout=MeshElements::Wide;
 static inline GLuint unitVBO=0,unitIBO=0,quadIBO=0;
 GLenum indexType()const{return layout==MeshElements::Wide?GL_UNSIGNED_INT:GL_UNSIGNED_SHORT;}
 GLuint indexBuffer()const{return layout==MeshElements::Shared?quadIBO:ibo;}
 GPU()=default;GPU(const GPU&)=delete;GPU&operator=(const GPU&)=delete;
 ~GPU(){release();}
 void release(){
  if(!vao)return;
  if(vbo)glDeleteBuffers(1,&vbo);
  if(ibo)glDeleteBuffers(1,&ibo);
  if(inst)glDeleteBuffers(1,&inst);
  if(boxvao)glDeleteVertexArrays(1,&boxvao);
  glDeleteVertexArrays(1,&vao);vao=vbo=ibo=inst=boxvao=0;
  indices=cubes=panes=bed=0;
 }
 static void attr(int loc,int size,GLenum type,int stride,size_t offset,int divisor=0){
  glEnableVertexAttribArray(loc);glVertexAttribPointer(loc,size,type,type==GL_FLOAT?GL_FALSE:GL_TRUE,stride,(void*)offset);
  if(divisor)glVertexAttribDivisor(loc,divisor);
 }
 static void setup(GLuint vertices,GLuint indices){
  glBindBuffer(GL_ARRAY_BUFFER,vertices);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,indices);
  int s=sizeof(Vertex);
  attr(0,3,GL_FLOAT,s,0);attr(1,2,GL_FLOAT,s,12);attr(2,4,GL_BYTE,s,20);attr(3,4,GL_UNSIGNED_BYTE,s,24);attr(4,1,GL_FLOAT,s,28);
 }
 static void initBox(){
  Mesh m;
  for(vec3 n:{X,-X,Z,-Z,Y,-Y}){
   vec3 r=unit(cross(Y,n),X);m.rect(n*.5f,r,cross(n,r),0xffffff);
  }
  glGenBuffers(1,&unitVBO);glGenBuffers(1,&unitIBO);
  glBindBuffer(GL_ARRAY_BUFFER,unitVBO);glBufferData(GL_ARRAY_BUFFER,m.v.size()*sizeof(Vertex),m.v.data(),GL_STATIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,unitIBO);glBufferData(GL_ELEMENT_ARRAY_BUFFER,m.idx.size()*4,m.idx.data(),GL_STATIC_DRAW);
 }
 void upload(const Mesh&m,GLenum usage=GL_STATIC_DRAW){
  if(usage==GL_STATIC_DRAW)packets.build(m);
#ifndef __EMSCRIPTEN__
  meshes+=!vao;objects+=!vao;
#endif
  if(!vao)glGenVertexArrays(1,&vao);
  indices=m.idx.size();cubes=m.boxes.size();panes=m.transparent.size();bed=0;
  if(cubes&&!boxvao){
#ifndef __EMSCRIPTEN__
   objects+=2;
#endif
   if(!unitVBO){glBindVertexArray(vao);initBox();}
   glGenVertexArrays(1,&boxvao);glBindVertexArray(boxvao);setup(unitVBO,unitIBO);
   glGenBuffers(1,&inst);glBindBuffer(GL_ARRAY_BUFFER,inst);
   for(int i=0;i<4;i++)attr(i+5,3,GL_FLOAT,sizeof(Instance),12*i,1);
   attr(9,4,GL_UNSIGNED_BYTE,sizeof(Instance),48,1);attr(10,1,GL_FLOAT,sizeof(Instance),52,1);
  }
  if(indices||panes){
   glBindVertexArray(vao);
   layout=MeshElements::layout(m);
#ifndef __EMSCRIPTEN__
   size_t n=size_t(indices)+size_t(panes);
   indexSource+=n*sizeof(u32);
   indexSent+=layout==MeshElements::Shared?(!quadIBO?MeshElements::quads().size()*sizeof(u16):0):
              n*(layout==MeshElements::Short?sizeof(u16):sizeof(u32));
   objects+=!vbo+(layout==MeshElements::Shared?!quadIBO:!ibo);
#endif
   if(layout==MeshElements::Shared){
    if(!quadIBO){
     auto&seq=MeshElements::quads();
     glGenBuffers(1,&quadIBO);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,quadIBO);
     glBufferData(GL_ELEMENT_ARRAY_BUFFER,seq.size()*sizeof(u16),seq.data(),GL_STATIC_DRAW);
    }
   }else if(!ibo)glGenBuffers(1,&ibo);
   if(!vbo){glGenBuffers(1,&vbo);setup(vbo,indexBuffer());}
   else glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexBuffer());
   glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,m.v.size()*sizeof(Vertex),m.v.data(),usage);
   if(layout==MeshElements::Short){
    static vector<u16> scratch;
    MeshElements::narrow(m,scratch);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,scratch.size()*sizeof(u16),scratch.data(),usage);
   }else if(layout==MeshElements::Wide&&panes){
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,(indices+panes)*4,nullptr,usage);
    if(indices)glBufferSubData(GL_ELEMENT_ARRAY_BUFFER,0,indices*4,m.idx.data());
    glBufferSubData(GL_ELEMENT_ARRAY_BUFFER,indices*4,panes*4,m.transparent.data());
   }else if(layout==MeshElements::Wide)glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices*4,m.idx.data(),usage);
  }
  if(cubes){glBindBuffer(GL_ARRAY_BUFFER,inst);glBufferData(GL_ARRAY_BUFFER,cubes*sizeof(Instance),m.boxes.data(),usage);}
  glBindVertexArray(0);
 }
 void glass()const{
  size_t offset=size_t(indices)*(layout==MeshElements::Wide?sizeof(u32):sizeof(u16));
  glBindVertexArray(vao);glDrawElements(GL_TRIANGLES,panes,indexType(),reinterpret_cast<void*>(offset));
 }
 template<class Camera> int drawVisible(int u,const Camera&c)const{
  static vector<u32> elements;
  static vector<Instance> boxes;
  int count=packets.elements.empty()?indices:packets.trim(c,elements);
  if(count){
   glUniform1i(u,0);glBindVertexArray(vao);
   if(count<indices){
    if(!clipIndices)glGenBuffers(1,&clipIndices);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,clipIndices);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,count*4,elements.data(),GL_STREAM_DRAW);
   }
   glDrawElements(GL_TRIANGLES,count,count<indices?GL_UNSIGNED_INT:indexType(),nullptr);
   if(count<indices)glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexBuffer());
  }
  int number=packets.boxes.empty()?cubes:packets.instances(c,boxes);
  if(number){
   glEnable(GL_CULL_FACE);glUniform1i(u,1);
   if(number<cubes){
    if(!clipVao){
     glGenVertexArrays(1,&clipVao);glBindVertexArray(clipVao);setup(unitVBO,unitIBO);
     glGenBuffers(1,&clipInstances);glBindBuffer(GL_ARRAY_BUFFER,clipInstances);
     for(int i=0;i<4;i++)attr(i+5,3,GL_FLOAT,sizeof(Instance),12*i,1);
     attr(9,4,GL_UNSIGNED_BYTE,sizeof(Instance),48,1);attr(10,1,GL_FLOAT,sizeof(Instance),52,1);
    }
    glBindVertexArray(clipVao);glBindBuffer(GL_ARRAY_BUFFER,clipInstances);
    glBufferData(GL_ARRAY_BUFFER,number*sizeof(Instance),boxes.data(),GL_STREAM_DRAW);
   }else glBindVertexArray(boxvao);
   glDrawElementsInstanced(GL_TRIANGLES,36,GL_UNSIGNED_INT,nullptr,number);
   glDisable(GL_CULL_FACE);
  }
  return count/3+12*number;
 }
 int draw(int u,bool surface=false)const{
  int n=indices-(surface?bed:0);
  if(n){if(u>=0)glUniform1i(u,0);glBindVertexArray(vao);glDrawElements(GL_TRIANGLES,n,indexType(),nullptr);}
  if(cubes){
   glEnable(GL_CULL_FACE);glUniform1i(u,1);glBindVertexArray(boxvao);
   glDrawElementsInstanced(GL_TRIANGLES,36,GL_UNSIGNED_INT,nullptr,cubes);glDisable(GL_CULL_FACE);
  }
  return n/3+12*cubes;
 }
};
