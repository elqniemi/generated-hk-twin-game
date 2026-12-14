#pragma once
#include <algorithm>
#include <cstdint>

// Keep UVs and the source pack identical across presets. A smaller WebGL
// upload starts at the next mip, without ever allocating the full GPU image.
// The decoded image is consumed in order, so the first quarter of its own
// storage can hold the result. STB always returns tightly packed rows.
struct TextureBudget {
#ifdef __EMSCRIPTEN__
 static constexpr bool browser=true;
#else
 static constexpr bool browser=false;
#endif
 static int photoLevel(int quality){
  return !browser||quality>=2?0:quality==1?1:2;
 }
 static int materialLevel(int quality){return browser&&quality==0?1:0;}
 static void downsample(uint8_t* pixels,int& width,int& height,int channels,int levels){
  while(levels-->0&&width>=2&&height>=2){
   int stride=width*channels;
   width/=2;height/=2;
   auto* dst=pixels;
   for(int y=0;y<height;y++){
    const auto* src=pixels+2*y*stride;
    for(int x=0;x<width;x++,src+=2*channels)
     for(int c=0;c<channels;c++)
      *dst++=uint8_t((src[c]+src[channels+c]+src[stride+c]+src[stride+channels+c]+2)/4);
   }
  }
 }
};
