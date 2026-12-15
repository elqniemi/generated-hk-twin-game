#include "metro.hpp"

namespace {
void require(bool ok,const char*reason){
 if(!ok)throw std::runtime_error(reason);
}

void checkLayout(const Mesh&m,MeshElements::Layout expected){
 require(MeshElements::layout(m)==expected,"unexpected index layout");
 if(expected==MeshElements::Wide)return;
 vector<u16> temp;
 if(expected==MeshElements::Short)MeshElements::narrow(m,temp);
 auto&indices=expected==MeshElements::Shared?MeshElements::quads():temp;
 require(indices.size()>=m.idx.size()+m.transparent.size(),"short upload");
 require(std::equal(m.idx.begin(),m.idx.end(),indices.begin()),"solid triangle order changed");
 require(std::equal(m.transparent.begin(),m.transparent.end(),indices.begin()+m.idx.size()),"glass order changed");
}

void layouts(){
 Mesh m;
 checkLayout(m,MeshElements::Short);
 for(int j=0;j<4096;j++)m.rect(X*float(j),X,Y,0xffffff);
 checkLayout(m,MeshElements::Shared);
 m.pane(vec3(0),X,Y,0xffffff);
 checkLayout(m,MeshElements::Short);
 m.v.resize(65535);m.transparent.push_back(65534);
 checkLayout(m,MeshElements::Short);
 m.v.resize(65536);m.transparent.push_back(65535);
 checkLayout(m,MeshElements::Wide);
 m.clear();
 m.rect(X,X,Y,0xffffff);
 m.pane(Y,X,Y,0xffffff);
 checkLayout(m,MeshElements::Shared);
 m.rect(Z,X,Y,0xffffff);
 checkLayout(m,MeshElements::Short);
 m.clear();
 m.rect(Y,X,Y,0xffffff);
 std::swap(m.idx[1],m.idx[2]);checkLayout(m,MeshElements::Short);
}

// Street fronts share one CPU builder while each cluster retains its own
// bounds, lights, draw counts and graphics buffers.
void sharedBuilder(){
 Mesh work;
 Cluster left,right;
 work.rect(Y*2.f,X,Y,0xffffff);
 work.pane(Y*2.f,X,Y,0xffffff);
 work.block(Y*2.f,2,2,2,0xffffff);
 work.light(Y*3.f,X,7);
 auto capacity=work.v.capacity();
 left.bake(work);
 require(work.v.empty()&&work.idx.empty()&&work.transparent.empty()&&work.boxes.empty()&&work.lights.empty(),
         "stale staging mesh");
 require(work.v.capacity()==capacity&&left.gpu.indices==6&&left.gpu.panes==6&&left.gpu.cubes==1,
         "lost wall staging capacity or draw range");
 work.rect(X*4.f,X,Y,0xffffff);
 work.light(X*4.f,Z,2);
 right.bake(work);
 require(left.lo==vec3(-1,1,-1)&&left.hi==vec3(1,3,1)&&right.lo.x==3.5f&&right.hi.x==4.5f,
         "wall bounds crossed uploads");
 require(left.lights.size()==1&&left.lights[0].color==X&&right.lights.size()==1&&right.lights[0].color==Z,
         "light ownership crossed uploads");
 left.bake(work);
 require(!left.gpu.indices&&!left.gpu.panes&&!left.gpu.cubes&&left.lights.empty()&&work.lights.empty()&&
         right.lights.size()==1&&right.gpu.indices==6,"empty elevation did not retire previous detail");
 require(glGetError()==GL_NO_ERROR,"shared builder GL error");
}

// Read back bound element lists after uploads and clipping. The same
// dynamic buffer can change representation on any frame, including a
// glass-only frame or one containing no geometry at all.
void graphics(){
 require(glfwInit(),"GLFW init");
 glfwWindowHint(GLFW_VISIBLE,0);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
 glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 auto*win=glfwCreateWindow(64,64,"mesh uploads",nullptr,nullptr);
 require(win!=nullptr,"no GL window");glfwMakeContextCurrent(win);
 glewExperimental=true;require(glewInit()==GLEW_OK,"GLEW init");
 while(glGetError()!=GL_NO_ERROR){}
 sharedBuilder();
 {
  GPU gpu,other;
  Mesh m;
  auto verify=[&]{
   glBindVertexArray(gpu.vao);
   GLint current=0;glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING,&current);
   require(current&&GLuint(current)==gpu.indexBuffer(),"VAO lost its index buffer");
   vector<u32> copy=m.idx;copy.insert(copy.end(),m.transparent.begin(),m.transparent.end());
   if(gpu.indexType()==GL_UNSIGNED_SHORT){
    vector<u16> packed(copy.size());
    glGetBufferSubData(GL_ELEMENT_ARRAY_BUFFER,0,packed.size()*2,packed.data());
    require(std::equal(copy.begin(),copy.end(),packed.begin()),"16-bit GPU round trip");
   }else{
    vector<u32> packed(copy.size());
    glGetBufferSubData(GL_ELEMENT_ARRAY_BUFFER,0,packed.size()*4,packed.data());
    require(copy==packed,"32-bit GPU round trip");
   }
   require(glGetError()==GL_NO_ERROR,"GL error in upload");
  };
  m.rect(-3.f*Z,X,Y,0xffffff);m.pane(-2.f*Z,X,Y,0xffffff);
  gpu.upload(m);verify();other.upload(m);
  require(gpu.indexBuffer()==other.indexBuffer()&&!gpu.ibo&&!gpu.boxvao,"shared index reuse");
  m.rect(X,X,Y,0xffffff);gpu.upload(m);verify();
  m.v.resize(65536);m.idx[3]=65535;gpu.upload(m);verify();
  m.clear();m.pane(Y,X,Y,0xffffff);gpu.upload(m);verify();
  m.clear();gpu.upload(m);require(!gpu.cubes&&!gpu.indices&&!gpu.panes,"stale empty mesh");
  m.block(Y,1,1,1,0xffffff);gpu.upload(m);
  require(gpu.boxvao&&gpu.inst&&gpu.cubes==1,"missing instance mesh");
  gpu.release();
  require(!gpu.vao&&!gpu.ibo&&!gpu.boxvao&&!gpu.vbo&&!gpu.inst,"stale names on release");
  require(glIsBuffer(other.indexBuffer()),"shared buffer prematurely deleted");
  PacketList::enabled=true;
  Camera c;c.update(1);c.focal=32;c.halfViewport=vec2(32);
  // Keep the stage objects alive while the driver links asynchronously.
  // Release both on success and on a real compiler failure.
  Shader shadow;
  shadow.submit("solar.vert","ui.vert"); // gl_Position is illegal in the fragment stage
  auto failed=shadow.id,vertex=shadow.pending[0],fragment=shadow.pending[1];
  bool diagnosed=false;
  try{shadow.check("ui.vert");}catch(const std::runtime_error&e){
   diagnosed=string(e.what()).find("ui.vert")!=string::npos;
  }
  require(diagnosed&&!shadow.id&&!glIsProgram(failed)&&!glIsShader(vertex)&&!glIsShader(fragment),
          "failed shader left a program or lost the diagnostic");
  shadow.submit("solar.vert","solar.frag");
  vertex=shadow.pending[0];fragment=shadow.pending[1];
  require(glIsShader(vertex)&&glIsShader(fragment),"stage handles released before link");
  shadow.check("solar.frag");
  GLint attached=0;glGetProgramiv(shadow.id,GL_ATTACHED_SHADERS,&attached);
  require(!attached&&!glIsShader(vertex)&&!glIsShader(fragment),"linked shader retained stages");
  shadow.use();
  shadow.set("lightVP",c.vp);int instance=shadow.loc("instanced");
  for(int j=0;j<2;j++){
   m.clear();
   for(int i=0;i<16;i++)m.rect((i<8?-4.f:4.f)*Z,X,Y,0xffffff);
   m.pane(-2.f*Z,X,Y,0xffffff);
   if(j)std::swap(m.idx[0],m.idx[1]);
   gpu.upload(m);verify();
   require(gpu.drawVisible(instance,c)==16,"expected exactly half the solid panels");
   gpu.glass();verify();
  }
  m.clear();
  for(int j=0;j<20;j++)m.block((j<11?-4.f:4.f)*Z,1,1,1,0xffffff);
  gpu.upload(m);
  require(gpu.drawVisible(instance,c)==11*12,"clipped instanced boxes");
  require(glGetError()==GL_NO_ERROR,"instance GL error");
  glUseProgram(0);glDeleteProgram(shadow.id);
 }
 glfwDestroyWindow(win);glfwTerminate();
}
}

int main(int argc,char**argv){
 layouts();
 if(argc>1&&string(argv[1])=="--gl")graphics();
}
