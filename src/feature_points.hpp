#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>

// Byte planes for each 32-bit component, predicted across vertices in
// survey order. An unfiltered tile has no header and still uses memcpy.
// The reader owns the decompressed bytes for this entire decode.
struct FeaturePoints {
 using Word=std::uint32_t;
 const unsigned char*planes=nullptr;
 std::size_t count=0,current=0;
 Word previous[3]={};
 template<class Input>
 explicit FeaturePoints(Input&in){
  if(in.end-in.cur<4||std::memcmp(in.cur,"\xffXY1",4)!=0)return;
  in.cur+=4;
  Word length;
  in.bytes(&length,sizeof(length));
  count=length;
  if(count>std::size_t(in.end-in.cur)/12)throw std::runtime_error("Truncated feature vertices");
  in.end-=12*count;
  planes=reinterpret_cast<const unsigned char*>(in.end);
 }
 void take(void*destination,std::size_t n){
  if(n>count-current)throw std::runtime_error("Missing feature vertices");
  auto*out=static_cast<unsigned char*>(destination);
  for(std::size_t j=0;j<n;++j,++current){
   for(unsigned axis=0;axis<3;++axis){
    auto*p=planes+current+4*count*axis;
    Word bits=Word(p[0])|(Word(p[count])<<8)|(Word(p[2*count])<<16)|(Word(p[3*count])<<24);
    previous[axis]+=(bits>>1)^(0u-(bits&1u));
   }
   std::memcpy(out,previous,12);
   out+=12;
  }
 }
 void finish()const{
  if(current!=count)throw std::runtime_error("Unused feature vertices");
 }
};
