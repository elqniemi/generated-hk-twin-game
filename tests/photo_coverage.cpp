#include "photo_coverage.hpp"
#include <cstdint>
#include <cstring>
#include <iostream>

namespace {
void require(bool ok,const char*message){
 if(!ok)throw std::runtime_error(message);
}

void coverage(){
 // Sweep the entire camera-relative cut-off, including samples across
 // seams. Move the scan position by the largest possible cached offset.
 constexpr float tau=6.283185307f;
 int cases=0;
 for(int ix=-100;ix<=100;ix++)for(int iz=-80;iz<=80;iz++){
  float x=ix*37.51f,z=iz*41.11f;
  auto mask=photos::harbour(x,z);
  for(int heading=0;heading<128;heading++){
   float t=heading*tau/128,dx=std::cos(t),dz=std::sin(t);
   int cx=int(std::floor((x+2840*dx+5000)/3750));
   int cz=int(std::floor((z+2840*dz+13000)/3000));
   float scanX=x-std::copysign(photos::rescan,dx);
   float scanZ=z-std::copysign(photos::rescan,dz);
   require(photos::district(scanX,scanZ,cx,cz),"missing visible district");
   float u=x+2120*dx,v=z+2120*dz;
   bool south=v>=3104;
   float s=u-(south?-944.f:-362.f),h=v-(south?3096.f:2088.f);
   if(s<9||s>=2039||h<9||h>=1015)continue;
   ++cases;
   int band=(south?4:0)+int(h/256);
   require((mask&(1u<<band))!=0,"missing harbour strip");
   // Every neighbouring strip that a mip-5 bilinear footprint can read.
   for(float d:{-8.f,8.f}){
    int neighbor=(south?4:0)+int((h+d)/256);
    require(mask&(1u<<neighbor),"missing filtered seam");
   }
  }
 }
 require(cases>150000,"insufficient harbour coverage samples");
 require(!photos::harbour(552,-104)&&!photos::harbour(476,-177),"needless 4K street atlas");
 require(photos::harbour(508,-20)==1u,"first northern shop strip");
 require(photos::harbour(-310,3406)==255u,"incomplete ferry view");
 std::cout<<cases<<" filtered harbour samples and "<<201*161*128<<" district directions\n";
}

void decode(const char*reference,int level){
 int width=4096,height=4096,n=0;
 std::unique_ptr<unsigned char,decltype(&stbi_image_free)> original(
   reference?stbi_load(reference,&width,&height,&n,3):nullptr,stbi_image_free);
 if(reference){
  require(original&&width==4096&&height==4096,"invalid comparison photo");
  TextureBudget::downsample(original.get(),width,height,3,level);
 }
 std::uint64_t hash=14695981039346656037ull;
 int rows=0;
 for(int i=0;i<photos::bands;i++)photos::load(i,level,[&](const unsigned char*p,int w,int h,int y){
  require(w==(4096>>level)&&h==(512>>level)&&y==rows,"unexpected strip bounds");
  if(reference)require(!std::memcmp(p,original.get()+y*width*3,w*h*3),"harbour reconstruction changed");
  for(int j=0;j<w*h*3;j++)hash=(hash^p[j])*1099511628211ull;
  rows+=h;
 });
 require(rows==(4096>>level),"partial atlas");
 std::cout<<(4096>>level)<<" x "<<rows<<" RGB, checksum "<<hash<<'\n';
}
}
int main(int argc,char**argv){
 coverage();
 for(int level=0;level<=1;level++)decode(argc>1?argv[1]:nullptr,level);
}
