#include "shop_light.hpp"
#include <chrono>

namespace {
void require(bool ok,const char*reason){if(!ok)throw std::runtime_error(reason);}
void aisle(int quality,float angle){
 retail::Lot lot;
 lot.width=6.9f;lot.depth=9.7f;lot.ceiling=3.1f;lot.gap=1.6f;
 lot.front=2.61f;lot.door=0;lot.p={12896.47f,27.28f,-23264.39f};
 lot.r=forward(angle);lot.n=out(lot.r);lot.trade=retail::Grocery;
 retail::Plan room(lot);
 room.furniture.clear();
 // Two long rows and a short island. One emission path is occluded.
 room.furniture.push_back({retail::Fixture::Shelves,0,4.7f,7.8f,.72f,1,1});
 room.furniture.push_back({retail::Fixture::Chiller,-2.95f,5.2f,3.8f,.62f,-1,2});
 auto source=room.at(1.46f,1.56f,4.9f);
 vector<Light> lights={{source,{1.27f,.398f,.16f},5.65f}};
 Irradiance v;
 auto start=std::chrono::steady_clock::now();
 retail::ShopLight::solve(v,room,lights,quality);
 double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 auto at=[&](vec3 p){
  ivec3 cell=floor((p-v.lower)/v.spacing);
  require(v.valid(cell.x,cell.y,cell.z),"probe outside room");
  return unpackUnorm4x8(v.pixels.at(v.index(cell.x,cell.y,cell.z)));
 };
 auto blocked=at({-.83f,1.43f,3.54f}),lit=at({1.23f,1.44f,4.93f});
 require(blocked.a<.12f&&lit.a>.95f,"lost fixture occlusion");
 require(lit.r>1.3f*lit.b,"lost lamp colour");
 auto cooler=at({-2.27f,1.44f,5.22f});require(cooler.b>cooler.r,"cold case light missing");
 require(at({.018f,.97f,4.8f})==vec4(0),"solid shelf carries radiance");
 // Match the exact basis packed for the shader, including on skew streets.
 vec3 origin=room.at(v.lower.x,v.lower.y,v.lower.z),offset=source-origin;
 vec3 local(dot(flat(offset),flat(room.r)),offset.y,dot(flat(offset),vec2(room.r.z,-room.r.x)));
 require(distance(local+v.lower,room.local(source))<.004f,"light and mesh coordinates disagree");
 require(v.pixels.size()*4<88000,"local volume budget");
 std::cout<<quality<<" room "<<v.width<<" x "<<v.height<<" at "<<v.spacing<<" m: "
          <<ms<<" ms, "<<v.pixels.size()*4<<" bytes\n";
}
}
int main(){
 for(int q:{2,3})for(float angle:{0.f,1.381f,-2.787f})aisle(q,angle);
}
