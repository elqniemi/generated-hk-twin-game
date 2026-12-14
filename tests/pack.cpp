#include "base.hpp"
#include <chrono>
#ifdef __EMSCRIPTEN__
#include <emscripten/heap.h>
#include <malloc.h>
#endif

namespace {
void require(bool ok,const char*what){
 if(!ok)throw std::runtime_error(what);
}
void terrainCodec(){
 array<int16_t,1024> target{},decoded{},deltas{};
 string page(2049,0);
 page[0]='D';
 for(int i=0;i<1024;++i){
  // Test sign changes and both 16-bit boundaries, including the first
  // row and column where the missing predictor must be zero.
  target[i]=int16_t(i==0?32767:i==1?-32768:int(hash32(i)&65535)-32768);
  deltas[i]=int16_t(target[i]-(i%32?target[i-1]:0));
  int change=int16_t(deltas[i]-(i>=32?deltas[i-32]:0));
  unsigned value=change<0?(-change*2-1):change*2;
  page[i+1]=char(value&255);page[i+1025]=char(value>>8);
 }
 Ground::decodeTerrain(page,decoded);
 require(decoded==target,"two-dimensional terrain predictor");
 Ground::decodeTerrain(string(reinterpret_cast<char*>(deltas.data()),2048),decoded);
 require(decoded==target,"legacy horizontal terrain predictor");
 Ground::decodeTerrain({},decoded);
 require(decoded==array<int16_t,1024>{},"empty terrain must be at sea level");
 page[0]='?';
 bool bad=false;
 try{Ground::decodeTerrain(page,decoded);}catch(const std::runtime_error&){bad=true;}
 require(bad,"unknown terrain codec");
}
void boundaries(){
 PackFile file;
 file.assign("original");
 auto copy=file;
 file.assign("second");
 require(!std::memcmp(file.read(1,5),"econd",5),"memory-backed grade");
 require(!std::memcmp(copy.read(0,8),"original",8),"owned pack lost after replacement");
 for(auto offset:{size_t(5),size_t(6),size_t(-1)}){
  bool caught=false;
  try{file.read(offset,2);}catch(const std::runtime_error&){caught=true;}
  require(caught,"accepted an invalid offset");
 }
 Pack p;
 p.open("terrain");
 Pack q=p;
 auto key=p.index.front().first;
 auto data=p.decode(key);
 p.open("blocks");
 require(q.decode(key)==data,"old mapping invalidated by reopen");
 require(p.index.size()!=q.index.size(),"old directory not replaced");
 require(!q.contains({40000,40000})&&q.decode({40000,40000}).empty(),"missing tile must be empty");
 require(p.contains(p.index.front().first)&&p.contains(p.index.back().first),"directory endpoints");
 bool duplicate=false;
 p.index.push_back(p.index.front());
 try{Pack::order(p.index);}catch(const std::runtime_error&){duplicate=true;}
 require(duplicate,"duplicate tile");
}
}

int main(int argc,char**argv){
 // --benchmark runs the same load and tile walk without a second copy
 // of the survey. Default mode compares each page against the file bytes.
 bool bench=argc==2&&string(argv[1])=="--benchmark";
 using Clock=std::chrono::steady_clock;
 auto elapsed=[](Clock::time_point t){return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-t).count();};
 vector<string> names={"terrain","grade","blocks","structures","paths","metro","access","stops","traffic","streets","streetscape"};
 auto start=Clock::now();
 vector<Pack> maps(names.size());
 for(size_t i=0;i<names.size();++i)maps[i].open(names[i]);
 std::cout<<maps.size()<<" survey packs opened in "<<elapsed(start)<<" ms\n";
#ifdef __EMSCRIPTEN__
 std::cout<<emscripten_get_heap_size()<<" heap, "<<mallinfo().uordblks<<" live allocated bytes\n";
#endif
 u32 h=0;
 for(int pass=0;pass<(bench?3:1);++pass){
  start=Clock::now();
  size_t sum=0,tiles=0;
  for(size_t i=0;i<names.size();++i){
   const auto&pack=maps[i];
   string file;
   if(!bench)file=slurp("data/"+names[i]+".hk");
   size_t n=0;
   for(const auto&[tile,d]:pack.index){
    if(n++%7)continue;
    auto bytes=pack.decode(tile);
    if(!bench){
     require(d.pos<=file.size()&&d.sz<=file.size()-d.pos,"invalid payload offset");
     string ref(d.raw,0);
     require(stbi_zlib_decode_buffer(ref.data(),int(d.raw),file.data()+d.pos,int(d.sz))==int(d.raw),"reference decompression");
     require(bytes==ref&&pack.contains(tile),"random access tile differs");
    }
    sum+=bytes.size();++tiles;
    for(unsigned char v:bytes)h=h*16777619u^v;
   }
  }
  std::cout<<tiles<<" tiles, "<<sum<<" bytes, checksum "<<h<<", "<<elapsed(start)<<" ms\n";
 }
 if(!bench){boundaries();terrainCodec();}
}
