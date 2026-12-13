#pragma once
// Three by three rolling window of true orthophoto tiles. Each world cell
// owns a unique slot inside a live window. A one-cell move only decodes its
// leading row or column. The camera can also jump directly to any station.
struct District {
 GLuint tex=0,basin=0;
 bool detailed=false;
 // A separate array binding can share a texture unit with the 2-D scene
 // texture used by the later post pass. Keep just a dummy texel on GPUs
 // away from Central and in Fast mode.
 void setBasin(bool needed){
  glActiveTexture(GL_TEXTURE6);
  bool changed=basin==0||needed!=detailed;
  if(!basin)glGenTextures(1,&basin);
  glBindTexture(GL_TEXTURE_2D_ARRAY,basin);
  if(!changed)return;
  int w=1,h=1,n;unsigned char* pixels=nullptr;
  if(needed){
   pixels=stbi_load("data/basin.jpg",&w,&h,&n,3);
   if(!pixels||w!=4096||h!=4096){stbi_image_free(pixels);throw std::runtime_error("Invalid harbour orthophoto");}
  }
  glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGB8,w,h,1,0,GL_RGB,GL_UNSIGNED_BYTE,pixels);
  if(pixels)stbi_image_free(pixels);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,needed?5:0);
  glGenerateMipmap(GL_TEXTURE_2D_ARRAY);detailed=needed;
 }
 int pages[9]={-1,-1,-1,-1,-1,-1,-1,-1,-1};
 int column=-100,row=-100,mask=0;
 std::map<pair<int,int>,int> lookup;
 // GLSL mod rounds down. C++ % truncates towards zero on the negative
 // sheets west and north of the original atlas, so adjust it explicitly.
 static int slotAt(int x,int z){return ((x%3)+3)%3+3*(((z%3)+3)%3);}
 bool enabled=false;
 static constexpr int width=1536,height=1236;
 void init(){
  if(!std::getenv("HARBOUR_NO_DISTRICT")){
   std::ifstream index("data/district/grid.txt");
   int c,z,page;
   while(index>>c>>z>>page)lookup[{c,z}]=page;
   enabled=!lookup.empty();
  }
  glGenTextures(1,&tex);
  glActiveTexture(GL_TEXTURE10);glBindTexture(GL_TEXTURE_2D_ARRAY,tex);
  glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGB8,enabled?width:1,enabled?height:1,enabled?9:1,
               0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,4);
  glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
 }
 void bind(Shader&shader,vec3 p,bool visible,int quality){
  // The last 450 m are outside the shader's contribution radius.
  bool local=abs(p.x-370)<3590&&abs(p.z-3104)<3250;
  setBasin(enabled&&quality>0&&local&&visible&&!std::getenv("HARBOUR_NO_BASIN"));
  shader.set("hasBasin",int(detailed));
  int cx=int(floor((p.x+5000.f)/3750.f)),cz=int(floor((p.z+13000.f)/3000.f));
  if(!enabled||!visible){shader.set("hasDistrict",0);return;}
  shader.set("region",vec2(cx,cz));
  if(cx==column&&cz==row){shader.set("hasDistrict",mask);return;}
  bool changed=false;mask=0;
  glActiveTexture(GL_TEXTURE10);glBindTexture(GL_TEXTURE_2D_ARRAY,tex);
  for(int z=cz-1;z<=cz+1;++z)for(int x=cx-1;x<=cx+1;++x){
   auto found=lookup.find({x,z});
   if(found==lookup.end())continue;
   int id=found->second,slot=slotAt(x,z);
   mask|=1<<slot;
   if(pages[slot]==id)continue;
   string path="data/district/"+to_string(id)+".jpg";
   int w,h,n;auto pixels=stbi_load(path.c_str(),&w,&h,&n,3);
   if(!pixels||w!=width||h!=height){stbi_image_free(pixels);throw std::runtime_error(path);}
   glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,slot,width,height,1,GL_RGB,GL_UNSIGNED_BYTE,pixels);
   stbi_image_free(pixels);
   pages[slot]=id;changed=true;
  }
  if(changed)glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
  column=cx;row=cz;shader.set("hasDistrict",mask);
 }
};
