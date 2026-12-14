#pragma once
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#include <GLES3/gl3.h>
#else
#include <GL/glew.h>
#endif
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <queue>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "stb_image.h"
#include "stb_image_write.h"
#include "feature_points.hpp"
#include "earcut.hpp"
#include "pack_file.hpp"
using namespace glm;
using std::string;
using std::vector;
using std::array;
using std::pair;
using std::map;
using std::unordered_map;
using std::to_string;
using u32=uint32_t;
using u16=uint16_t;
using u8=uint8_t;
constexpr vec3 X(1,0,0),Y(0,1,0),Z(0,0,1);
constexpr float PI=3.14159265359f;
constexpr float T=160;
vec2 flat(vec3 p){return {p.x,p.z};}
vec3 xyz(vec2 xz,float h=0){return {xz.x,h,xz.y};}
vec3 horiz(vec3 v){return {v.x,0,v.z};}
vec3 at(vec3 p,float h){p.y=h;return p;}
vec3 unit(vec3 v,vec3 alt=X){float l=length(v);return l>.00001f?v/l:alt;}
vec3 forward(float a){return {sin(a),0,-cos(a)};}
vec3 rightOf(vec3 n){return cross(Y,n);}
vec3 out(vec3 r){return cross(r,Y);}
float yawOf(vec3 v){return atan2(v.x,-v.z);}
float sq(float a){return a*a;}
float dist(vec3 a,vec3 b){return length(flat(a-b));}
float len2(vec3 v){return dot(v,v);}
float proj(vec3 p,vec3 a,vec3 b){vec3 d=horiz(b-a);return clamp(dot(d,p-a)/max(.000001f,dot(d,d)),0.f,1.f);}
vec3 foot(vec3 p,vec3 a,vec3 b){return mix(a,b,proj(p,a,b));}
u32 hash32(u32 n){n^=n>>16;n*=0x7feb352d;n^=n>>15;n*=0x846ca68b;return n^(n>>16);}
u32 seed=852;
struct RNG{
 u32 s;
 explicit RNG(u32 id):s(hash32(id^hash32(seed))){}
 u32 next(){s+=0x9e3779b9;return hash32(s);}
 float f(){return (next()>>8)*(1.f/16777216.f);}
 float range(float a,float b){return mix(a,b,f());}
 bool yes(float p){return f()<p;}
 int i(int n){return next()%n;}
 template<class A> auto pick(const A&ar){return ar[i(int(std::size(ar)))];}
};
vec3 rgb(u32 c){return vec3((c>>16)&255,(c>>8)&255,c&255)/255.f;}
vector<string> split(const string&s,char ch){
 std::istringstream ss(s);vector<string> r;string a;while(std::getline(ss,a,ch))r.push_back(a);return r;
}
string slurp(const string&name){
 std::ifstream f(name,std::ios::binary);if(!f)throw std::runtime_error("Missing "+name);
 f.seekg(0,std::ios::end);string r(size_t(f.tellg()),' ');f.seekg(0);f.read(r.data(),r.size());return r;
}
struct Reader{
 const char*cur,*end;
 Reader(const string&s):cur(s.data()),end(cur+s.size()){}
 bool more(){return cur<end;}
 void bytes(void*p,size_t n){if(size_t(end-cur)<n)throw std::runtime_error("Truncated map");if(n)memcpy(p,cur,n);cur+=n;}
 template<class A>A get(){A a;bytes(&a,sizeof(A));return a;}
 string str(){auto n=get<u16>();string s(n,' ');bytes(s.data(),n);return s;}
};
struct Shop{u16 edge;float t;u8 type;string name;};
struct Feature{
 u8 k,sub;u16 flags;u32 id;float a,b;string name;vector<vec3> p;vector<Shop> shops;vector<u16> ends;
 Feature(Reader&r,FeaturePoints*columns=nullptr){
  k=r.get<u8>();sub=r.get<u8>();flags=r.get<u16>();id=r.get<u32>();a=r.get<float>();b=r.get<float>();
  static_assert(sizeof(vec3)==12);
  p.resize(r.get<u16>());name=r.str();
  if(columns&&columns->planes)columns->take(p.data(),p.size());
  else r.bytes(p.data(),12*p.size());
  if(k==1){int n=r.get<u16>();while(n--)shops.push_back({r.get<u16>(),r.get<float>(),r.get<u8>(),r.str()});}
  if(k==7){ends.resize(r.get<u16>());r.bytes(ends.data(),2*ends.size());}
 }
};
using Key=pair<int,int>;
Key key(vec3 p){return {(int)floor(p.x/T),(int)floor(p.z/T)};}
vec3 corner(Key k){return vec3(k.first*T,0,k.second*T);}
vec3 center(Key k){return corner(k)+vec3(80,0,80);}
struct Pack{
 struct Dir{int16_t x,z;u32 pos,sz,raw;};
 // The survey directory is immutable between loads. Store it in order
 // so lookups don't have to chase a tree node per tile.
 using Entry=pair<Key,Dir>;
 vector<Entry> index;
 PackFile file;
 static void order(vector<Entry>&pages){
  auto before=[](const Entry&a,const Entry&b){return a.first<b.first;};
  if(!std::is_sorted(pages.begin(),pages.end(),before))
   std::sort(pages.begin(),pages.end(),before);
  if(std::adjacent_find(pages.begin(),pages.end(),[](auto&a,auto&b){return a.first==b.first;})!=pages.end())
   throw std::runtime_error("Duplicate map page");
 }
 auto lower(Key k)const{
  return std::lower_bound(index.begin(),index.end(),k,[](const Entry&v,Key key){return v.first<key;});
 }
 bool contains(Key k)const{
  auto it=lower(k);return it!=index.end()&&it->first==k;
 }
 void open(const string&name){
  static_assert(sizeof(Dir)==16&&sizeof(u32)==4);
  PackFile next;next.open("data/"+name+".hk");
  u32 n;std::memcpy(&n,next.read(0,4),4);
  if(n>(next.size()-4)/sizeof(Dir))throw std::runtime_error("Invalid directory in "+name);
  size_t bytes=size_t(n)*sizeof(Dir);
  auto*data=n?next.read(4,bytes):nullptr;
  vector<Entry> pages;pages.reserve(n);
  for(size_t i=0;i<n;++i){
   Dir v;std::memcpy(&v,data+i*sizeof(Dir),sizeof(Dir));
   if(v.pos<4+bytes||v.pos>next.size()||!v.sz||v.sz>next.size()-v.pos||v.raw>INT_MAX)
    throw std::runtime_error("Invalid page in "+name);
   pages.emplace_back(Key{v.x,v.z},v);
  }
  order(pages);
  file=std::move(next);index=std::move(pages);
 }
 string decode(Key k)const{
  auto it=lower(k);if(it==index.end()||it->first!=k)return {};
  auto d=it->second;
  auto*data=file.read(d.pos,d.sz);
  string raw(d.raw,0);
  if(stbi_zlib_decode_buffer(raw.data(),int(d.raw),data,int(d.sz))!=int(d.raw))
   throw std::runtime_error("Bad world chunk");
  return raw;
 }
 vector<Feature> load(Key k)const{
  string s=decode(k);Reader r(s);vector<Feature> v;
  FeaturePoints columns(r);
  while(r.more())v.emplace_back(r,&columns);
  columns.finish();return v;
 }
};
struct Station{string code,zh,en,lines;vec3 platform,street;float yaw;};
struct Route{string code;vector<int> stops;};
#include "grade.hpp"
struct Atlas:Ground{
 Pack blocks,streets,paths,metro,structures,traffic,access,stops;
 vector<Station> stations;vector<Route> lines;
 unordered_map<string,int> ids;
 vector<int16_t> horizon;
 struct Glyph{vec2 uv;float width;};
 unordered_map<u32,Glyph> glyphs;
 vec2 glyphSize;
 void init(bool fit=true){
  initGround(fit);blocks.open("blocks");streets.open("streets");paths.open("paths");metro.open("metro");structures.open("structures");traffic.open("traffic");access.open("access");stops.open("stops");
  {
   auto h=slurp("data/contours.hk");
   horizon.resize(3188*2401);
   int bytes=int(horizon.size()*2);
   if(stbi_zlib_decode_buffer(reinterpret_cast<char*>(horizon.data()),bytes,h.data(),h.size())!=bytes)
    throw std::runtime_error("Invalid landscape");
   for(size_t i=1;i<horizon.size();i++)if(i%3188)horizon[i]+=horizon[i-1];
   fitHorizon(horizon);
  }
  auto g=slurp("data/letters.hk");Reader r(g);int i=0;
  glyphSize=vec2(1.f/80,1.f/float((g.size()/8+79)/80));
  while(r.more()){u32 c=r.get<u32>();float w=r.get<float>();glyphs[c]={vec2(i%80,i/80)*glyphSize,w};i++;}
  for(auto&line:split(slurp("data/stations.txt"),'\n')){
   auto t=split(line,'\t');if(t.size()<11)continue;
   ids[t[0]]=stations.size();
   stations.push_back({t[0],t[1],t[2],t[3],{stof(t[4]),stof(t[5]),stof(t[6])},{stof(t[8]),stof(t[9]),stof(t[10])},stof(t[7])});
  }
  for(auto&line:split(slurp("data/lines.txt"),'\n')){
   auto t=split(line,' ');if(t.empty())continue;Route rt{t[0],{}};
   for(size_t j=1;j<t.size();j++)rt.stops.push_back(ids.at(t[j]));lines.push_back(rt);
  }
  if(stations.size()!=98)throw std::runtime_error("Incomplete station data");
 }
 vec3 floorPoint(vec3 p,float off=0){return at(p,ground(p)+off);}
 int nearest(vec3 p){
  int k=0;float best=1e10;
  for(int i=0;i<int(stations.size());i++){float d=dist(stations[i].platform,p);if(d<best){best=d;k=i;}}return k;
 }
} db;
u32 lineColor(const string&c){
 static map<string,u32> color={{"TWL",0xe6333e},{"ISL",0x198bdb},{"KTL",0x23bd69},{"TKL",0xa469d4},{"EAL",0x6fd4fa},{"SIL",0xbace31},{"TML",0xb27755},{"AEL",0x21b3ab},{"TCL",0xff9f28},{"DRL",0xf282ab}};
 auto i=color.find(c);return i==color.end()?0xf3cb54:i->second;
}
vector<u32> utf8(const string&s){
 vector<u32> r;
 for(size_t i=0;i<s.size();){
  u8 c=s[i++];int k=c<128?0:c<224?1:c<240?2:3;
  u32 n=k?c&(127>>(k+1)):c;
  while(k-->0&&i<s.size())n=(n<<6)|(s[i++]&63);
  r.push_back(n);
 }return r;
}
float width(const string&s){float w=0;for(auto c:utf8(s))w+=db.glyphs.count(c)?db.glyphs[c].width:.58f;return w;}
