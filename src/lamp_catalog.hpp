#pragma once
#include "pavement.hpp"
#include "lamp_layout.hpp"

namespace streets {
// One lookup serves distant sprites and close, serialled lamp columns.
// The six-byte anchor/pose record lets night views skip the street survey
// tile altogether. Four more bytes encode up to six alphanumeric digits.
struct LampCatalog {
 struct Tile {int16_t x,z;u32 start;};
 vector<Tile> tiles;
 vector<u16> x,z;
 vector<u8> yaw,code;
 string numbers;
 LampCatalog(){
  Pack book;book.open("luminaires");
  auto index=book.decode({0,0});Reader directory(index);
  static_assert(sizeof(Tile)==8);
  if(index.size()%sizeof(Tile))throw std::runtime_error("Invalid lamp index");
  tiles.resize(index.size()/sizeof(Tile));directory.bytes(tiles.data(),index.size());
  auto poses=book.decode({0,1});Reader points(poses);
  size_t count=poses.size()/6;
  x.resize(count);z.resize(count);yaw.resize(count);code.resize(count);
  points.bytes(x.data(),2*count);points.bytes(z.data(),2*count);
  points.bytes(yaw.data(),count);points.bytes(code.data(),count);
  numbers=book.decode({0,2});
  if(numbers.size()!=4*count||points.more())throw std::runtime_error("Mismatched lamp records");
 }
 struct Row {u32 start=0,end=0;};
 Row row(Key k)const{
  auto it=std::lower_bound(tiles.begin(),tiles.end(),k,
    [](const Tile&t,Key v){return Key{t.x,t.z}<v;});
  if(it==tiles.end()||Key{it->x,it->z}!=k)return {};
  return {it->start,it+1==tiles.end()?u32(x.size()):(it+1)->start};
 }
 vec3 anchor(u32 i,Key k)const{return corner(k)+vec3(x[i]*.02f,0,z[i]*.02f);}
 // Inferred OSM lamps and road-chain fillers can straddle two survey
 // tiles. Test all owners in the gap before accepting either substitute.
 bool nearby(vec3 p,float gap)const{
  auto a=key(p-gap),b=key(p+gap);
  for(int tx=a.first;tx<=b.first;tx++)for(int tz=a.second;tz<=b.second;tz++){
   Key k{tx,tz};
   auto span=row(k);
   for(auto i=span.start;i<span.end;i++)if(live(i)&&dist(anchor(i,k),p)<gap)return true;
  }
  return false;
 }
 vec3 face(u32 i)const{return LampArm{yaw[i]}.axis();}
 int model(u32 i)const{return code[i]&31;}
 bool live(u32 i)const{return (code[i]>>5)<5;}
 float rise(u32 i)const{
  constexpr int surfaces[]={0,1,3,7,8};
  return live(i)?top(surfaces[code[i]>>5]):0;
 }
 string serial(u32 i)const{
  u32 value=0;
  for(int j=3;j>=0;j--)value=value*256+u8(numbers[i+j*x.size()]);
  string name;
  while(value){
   u32 digit=value%37;
   if(!digit)throw std::runtime_error("Invalid lamp serial");
   name.push_back("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"[digit-1]);value/=37;
  }
  std::reverse(name.begin(),name.end());return name;
 }
};
inline const LampCatalog& lamps(){
 static const LampCatalog catalog;
 return catalog;
}
}
