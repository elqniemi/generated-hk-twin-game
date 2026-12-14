#include "texture_budget.hpp"
#include <iostream>
#include <stdexcept>
#include <vector>

// Compare the in-place upload against an independent, out-of-place filter.
// Include real pack sizes as well as tiny, odd and non-square textures.
static void check(int w,int h,int channels,int levels){
 std::vector<uint8_t> pixels(w*h*channels);
 for(size_t i=0;i<pixels.size();i++)pixels[i]=uint8_t(i*137+(i/29)*23);
 auto reference=pixels;
 int width=w,height=h;
 TextureBudget::downsample(pixels.data(),width,height,channels,levels);
 for(int l=0;l<levels&&w>=2&&h>=2;l++){
  std::vector<uint8_t> output;
  for(int y=0;y+1<h;y+=2)for(int x=0;x+1<w;x+=2)for(int c=0;c<channels;c++){
   int sum=0;
   for(int dy:{0,1})for(int dx:{0,1})sum+=reference[((y+dy)*w+x+dx)*channels+c];
   output.push_back(uint8_t((sum+2)/4));
  }
  reference.swap(output);w/=2;h/=2;
 }
 if(w!=width||h!=height||!std::equal(reference.begin(),reference.end(),pixels.begin()))
  throw std::runtime_error("Incorrect WebGL texture mip");
}

int main(){
 for(int w=1;w<20;w++)for(int h=1;h<23;h++)
  for(int c:{1,3})for(int levels:{0,1,2})check(w,h,c,levels);
 check(2126,1601,3,1);check(1536,1236,3,2);check(3840,2160,1,1);
 std::cout<<"Colour, glyph and aerial texture mip checks passed\n";
}
