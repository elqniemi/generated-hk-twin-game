#pragma once
#include "photo_coverage.hpp"
// Three by three rolling window of true orthophoto tiles. Each world cell
// owns a unique slot inside a live window. A one-cell move only decodes its
// leading row or column. The camera can also jump directly to any station.
struct District {
 GLuint tex=0,basin=0;
 int basinLevel=-1,pageLevel=-2,minBasinLevel=0;
 // A separate array binding can share a texture unit with the 2-D scene
 // texture used by the later post pass. Keep just a dummy texel on GPUs
 // away from Central and in Fast mode.
 unsigned uploaded=0;
 float scanX=0,scanZ=0;
 void setBasin(int level,unsigned needed){
  glActiveTexture(GL_TEXTURE6);
  bool changed=basin==0||level!=basinLevel;
  if(!basin)glGenTextures(1,&basin);
  glBindTexture(GL_TEXTURE_2D_ARRAY,basin);
  if(changed){
   int side=level<0?1:photos::size>>level;
   const u8 black[3]={};
   glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGB8,side,side,1,0,GL_RGB,GL_UNSIGNED_BYTE,
                level<0?black:nullptr);
   glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
   glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
   glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
   glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,level>=0?5:0);
   basinLevel=level;uploaded=0;
  }
  unsigned missing=needed&~uploaded;
  if(!missing||level<0)return;
  for(int i=0;i<photos::bands;i++)if(missing&(1u<<i)){
   photos::load(i,level,[](const u8*rgb,int w,int h,int y){
    glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,y,0,w,h,1,GL_RGB,GL_UNSIGNED_BYTE,rgb);
   });
  }
  glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
  uploaded|=missing;
 }
 int pages[9]={-1,-1,-1,-1,-1,-1,-1,-1,-1};
 int column=-100,row=-100,mask=0;
 std::map<pair<int,int>,int> lookup;
 // GLSL mod rounds down. C++ % truncates towards zero on the negative
 // sheets west and north of the original atlas, so adjust it explicitly.
 static int slotAt(int x,int z){return ((x%3)+3)%3+3*(((z%3)+3)%3);}
 bool enabled=false;
 static constexpr int width=1536,height=1236;
 void init(int limit=4096){
  minBasinLevel=limit<4096?1:0;
  if(!std::getenv("HARBOUR_NO_DISTRICT")){
   std::ifstream index("data/district/grid.txt");
   int c,z,page;
   while(index>>c>>z>>page)lookup[{c,z}]=page;
   enabled=!lookup.empty();
  }
  glGenTextures(1,&tex);
  // Underground launches have no use for a nine-sheet aerial atlas.
  // Allocate the real pages only once there is terrain to draw.
  allocate(-1);
 }
 void allocate(int level){
  if(pageLevel==level)return;
  pageLevel=level;column=row=-100;mask=0;
  std::fill_n(pages,9,-1);
  glActiveTexture(GL_TEXTURE10);glBindTexture(GL_TEXTURE_2D_ARRAY,tex);
  const u8 black[3]={};
  glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGB8,level<0?1:width>>level,level<0?1:height>>level,level<0?1:9,
               0,GL_RGB,GL_UNSIGNED_BYTE,level<0?black:nullptr);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,level<0?0:4);
 }
 void bind(Shader&shader,vec3 p,bool visible,int quality){
  int level=TextureBudget::photoLevel(quality);
  bool allow=enabled&&quality>0&&!std::getenv("HARBOUR_NO_BASIN");
  unsigned need=allow&&visible?photos::harbour(p.x,p.z):0;
  // A shop door or a step back across the fade boundary must not force a
  // second decode. An underground start still allocates only a dummy texel.
  bool retain=allow&&basinLevel>=0&&photos::harbour(p.x,p.z,2384.f);
  setBasin(need?max(level,minBasinLevel):retain?basinLevel:-1,need);
  shader.set("hasBasin",int(need!=0));
  int cx=int(floor((p.x+5000.f)/3750.f)),cz=int(floor((p.z+13000.f)/3000.f));
  if(!enabled||!visible){shader.set("hasDistrict",0);return;}
  shader.set("region",vec2(cx,cz));
  if(cx==column&&cz==row&&pageLevel==level&&abs(p.x-scanX)<=photos::rescan&&abs(p.z-scanZ)<=photos::rescan){
   shader.set("hasDistrict",mask);return;
  }
  scanX=p.x;scanZ=p.z;
  bool changed=pageLevel!=level;
  allocate(level);mask=0;
  glActiveTexture(GL_TEXTURE10);glBindTexture(GL_TEXTURE_2D_ARRAY,tex);
  for(int z=cz-1;z<=cz+1;++z)for(int x=cx-1;x<=cx+1;++x){
   if(!photos::district(p.x,p.z,x,z))continue;
   auto found=lookup.find({x,z});
   if(found==lookup.end())continue;
   int id=found->second,slot=slotAt(x,z);
   mask|=1<<slot;
   if(pages[slot]==id)continue;
   string path="data/district/"+to_string(id)+".jpg";
   int w,h,n;auto pixels=stbi_load(path.c_str(),&w,&h,&n,3);
   if(!pixels||w!=width||h!=height){stbi_image_free(pixels);throw std::runtime_error(path);}
   TextureBudget::downsample(pixels,w,h,3,level);
   glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,slot,w,h,1,GL_RGB,GL_UNSIGNED_BYTE,pixels);
   stbi_image_free(pixels);
   pages[slot]=id;changed=true;
  }
  if(changed)glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
  column=cx;row=cz;shader.set("hasDistrict",mask);
 }
};
