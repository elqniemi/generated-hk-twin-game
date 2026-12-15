#pragma once
#include "texture_budget.hpp"
#include "stb_image.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>

// Conservative XZ footprints for mapDetail() in shaders/city_surfaces.glsl.
// A turn or change in FOV never causes a new page to be loaded.
namespace photos {
constexpr int size=4096,rows=512,bands=size/rows,apron=16;
constexpr float rescan=32.f;
inline bool intersects(float x,float z,float left,float top,float width,float depth,float radius){
 float dx=std::max({left-x,x-(left+width),0.f});
 float dz=std::max({top-z,z-(top+depth),0.f});
 return dx*dx+dz*dz<=radius*radius;
}
inline bool district(float x,float z,int column,int row){
 // Even a diagonal page can enter the 148 m seam fade. Between scans
 // the eye may also move 32 m on each axis. 2840 + sqrt(2)*(148+32).
 return intersects(x,z,3750.f*column-5000,3000.f*row-13000,3750,3000,3104);
}
inline unsigned harbour(float x,float z,float radius=2160.f){
 // The two banks start at different eastings. The shader fades out at
 // 2120 m. Cover filtering at mip 5 (16 m) and a little forward travel.
 unsigned mask=0;
 for(int i=0;i<bands;i++){
  bool south=i>=bands/2;
  float from=(south?3096.f:2088.f)+float(i%(bands/2))*(rows*.5f);
  if(intersects(x,z,south?-944.f:-362.f,from,2048,rows*.5f,radius))mask|=1u<<i;
 }
 return mask;
}

// Keep one full MCU row on each shared JPEG edge during decoding. Its
// chroma supplies the same interpolation as the original continuous image.
// Drop that row before any in-place mip reduction or GPU upload.
template<class Transfer>
void load(int band,int level,Transfer send){
 const std::string name="data/basin/"+std::to_string(band)+".jpg";
 const int before=band>0?apron:0,after=band+1<bands?apron:0;
 int w,h,n;
 std::unique_ptr<unsigned char,decltype(&stbi_image_free)> image(
   stbi_load(name.c_str(),&w,&h,&n,3),stbi_image_free);
 if(!image||w!=size||h!=before+rows+after)throw std::runtime_error("Invalid "+name);
 auto*start=image.get()+3*before*w;
 h=rows;
 TextureBudget::downsample(start,w,h,3,level);
 send(start,w,h,h*band);
}
}
