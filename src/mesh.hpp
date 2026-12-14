#pragma once
#include "base.hpp"
enum Mat{ASPHALT,PAVING,PLASTER,CONCRETE,FACADE,STONE,TERRAZZO,MOSAIC,SHUTTER,PLATE,GRASS,WORN,SLAB,STAINS,BRICK,ROCK,
 PLAIN,GLASS,METAL,LABEL,SHOP,WINDOWS,POSTER,TOWER,SEA,ROOM,LEAF,SHADOW,RAILGLASS,TACTILE,STRIPE,GROUND,
 LED=39,UI=64,UITEXT,UICIRCLE,
 HILL_TREAD=90,HILL_RISER,URBAN_TREAD,URBAN_RISER,HILL_WALK,HILL_SLAB,
 PATH_PAVERS,PATH_STONE,PATH_SETTS,PATH_EARTH,PATH_GRAVEL,PATH_TIMBER,
 PATH_PLATES,STONE_TREAD,STONE_RISER,LUMINAIRE,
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
  float full=width(s);if(full<.001f)return;
  float scale=min(size,maxw/full);
  // Preserve the shape of the lettering on a very long sign.
  vec3 r=dir*scale,h=up*min(size,scale*1.19f);
  vec3 p=center-r*full*(.5f+.5f*align);
  for(auto ch:utf8(s)){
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
struct GPU{
 PacketList packets;
 static inline GLuint clipIndices=0,clipInstances=0,clipVao=0;
 GLuint vao=0,vbo=0,ibo=0,inst=0,boxvao=0;
 int indices=0,cubes=0,panes=0;
 static inline GLuint unitVBO=0,unitIBO=0;
 GPU()=default;GPU(const GPU&)=delete;GPU&operator=(const GPU&)=delete;
 ~GPU(){release();}
 void release(){
  if(!vao)return;
  glDeleteBuffers(1,&vbo);glDeleteBuffers(1,&ibo);glDeleteBuffers(1,&inst);glDeleteVertexArrays(1,&vao);glDeleteVertexArrays(1,&boxvao);vao=0;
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
  if(!vao){
   glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glGenBuffers(1,&ibo);
   glBindVertexArray(vao);if(!unitVBO)initBox();setup(vbo,ibo);
   glGenVertexArrays(1,&boxvao);glBindVertexArray(boxvao);setup(unitVBO,unitIBO);
   glGenBuffers(1,&inst);glBindBuffer(GL_ARRAY_BUFFER,inst);
   for(int i=0;i<4;i++)attr(i+5,3,GL_FLOAT,sizeof(Instance),12*i,1);
   attr(9,4,GL_UNSIGNED_BYTE,sizeof(Instance),48,1);attr(10,1,GL_FLOAT,sizeof(Instance),52,1);
  }
  glBindVertexArray(vao);
  indices=m.idx.size();cubes=m.boxes.size();panes=m.transparent.size();
  if(indices||panes){
   glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,m.v.size()*sizeof(Vertex),m.v.data(),usage);
   glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
   if(panes){
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,(indices+panes)*4,nullptr,usage);
    if(indices)glBufferSubData(GL_ELEMENT_ARRAY_BUFFER,0,indices*4,m.idx.data());
    glBufferSubData(GL_ELEMENT_ARRAY_BUFFER,indices*4,panes*4,m.transparent.data());
   }else glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices*4,m.idx.data(),usage);
  }
  if(cubes){glBindBuffer(GL_ARRAY_BUFFER,inst);glBufferData(GL_ARRAY_BUFFER,cubes*sizeof(Instance),m.boxes.data(),usage);}
  glBindVertexArray(0);
 }
 void glass()const{
  glBindVertexArray(vao);glDrawElements(GL_TRIANGLES,panes,GL_UNSIGNED_INT,reinterpret_cast<void*>(size_t(indices)*4));
 }
 template<class Camera> int drawVisible(int u,const Camera&c)const{
  static vector<u32> elements;
  static vector<Instance> boxes;
  if(!clipVao){
   glGenVertexArrays(1,&clipVao);
   glBindVertexArray(clipVao);setup(unitVBO,unitIBO);
   glGenBuffers(1,&clipIndices);glGenBuffers(1,&clipInstances);
   glBindBuffer(GL_ARRAY_BUFFER,clipInstances);
   for(int i=0;i<4;i++)attr(i+5,3,GL_FLOAT,sizeof(Instance),12*i,1);
   attr(9,4,GL_UNSIGNED_BYTE,sizeof(Instance),48,1);attr(10,1,GL_FLOAT,sizeof(Instance),52,1);
  }
  int count=packets.elements.empty()?indices:packets.trim(c,elements);
  if(count){
   glUniform1i(u,0);glBindVertexArray(vao);
   if(count<indices){
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,clipIndices);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,count*4,elements.data(),GL_STREAM_DRAW);
   }
   glDrawElements(GL_TRIANGLES,count,GL_UNSIGNED_INT,nullptr);
   if(count<indices)glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
  }
  int number=packets.boxes.empty()?cubes:packets.instances(c,boxes);
  if(number){
   glEnable(GL_CULL_FACE);glUniform1i(u,1);
   if(number<cubes){
    glBindVertexArray(clipVao);glBindBuffer(GL_ARRAY_BUFFER,clipInstances);
    glBufferData(GL_ARRAY_BUFFER,number*sizeof(Instance),boxes.data(),GL_STREAM_DRAW);
   }else glBindVertexArray(boxvao);
   glDrawElementsInstanced(GL_TRIANGLES,36,GL_UNSIGNED_INT,nullptr,number);
   glDisable(GL_CULL_FACE);
  }
  return count/3+12*number;
 }
 int draw(int u)const{
  if(indices){if(u>=0)glUniform1i(u,0);glBindVertexArray(vao);glDrawElements(GL_TRIANGLES,indices,GL_UNSIGNED_INT,nullptr);}
  if(cubes){
   glEnable(GL_CULL_FACE);glUniform1i(u,1);glBindVertexArray(boxvao);
   glDrawElementsInstanced(GL_TRIANGLES,36,GL_UNSIGNED_INT,nullptr,cubes);glDisable(GL_CULL_FACE);
  }
  return indices/3+12*cubes;
 }
};
