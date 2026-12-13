#pragma once
// Three by three rolling window of true orthophoto tiles. Each world cell
// owns a unique slot inside a live window. A one-cell move only decodes its
// leading row or column. The camera can also jump directly to any station.
struct District {
 GLuint tex=0;
 int pages[9]={-1,-1,-1,-1,-1,-1,-1,-1,-1};
 int column=-100,row=-100;
 bool enabled=false;
 static constexpr int width=1536,height=1236;
 void init(){
  enabled=!std::getenv("HARBOUR_NO_DISTRICT")&&bool(std::ifstream("data/district/sources.json"));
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
 void bind(Shader&shader,vec3 p,bool visible){
  int cx=int(floor((p.x+5000.f)/3750.f)),cz=int(floor((p.z+13000.f)/3000.f));
  bool near=enabled&&visible&&cx>=-1&&cx<=4&&cz>=-1&&cz<=7;
  shader.set("hasDistrict",int(near));
  if(!near)return;
  shader.set("region",vec2(cx,cz));
  if(cx==column&&cz==row)return;
  bool changed=false;
  glActiveTexture(GL_TEXTURE10);glBindTexture(GL_TEXTURE_2D_ARRAY,tex);
  for(int z=max(0,cz-1);z<=min(6,cz+1);++z)for(int x=max(0,cx-1);x<=min(3,cx+1);++x){
   int id=x+4*z,slot=x%3+3*(z%3);
   if(pages[slot]==id)continue;
   string path="data/district/"+to_string(id)+".jpg";
   int w,h,n;auto pixels=stbi_load(path.c_str(),&w,&h,&n,3);
   if(!pixels||w!=width||h!=height){stbi_image_free(pixels);throw std::runtime_error(path);}
   glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,slot,width,height,1,GL_RGB,GL_UNSIGNED_BYTE,pixels);
   stbi_image_free(pixels);
   pages[slot]=id;changed=true;
  }
  if(changed)glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
  column=cx;row=cz;
 }
};
