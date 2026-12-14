#include "skyline.hpp"

namespace {
using namespace harbour_media;
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}

// Cast towards the supporting skin. Allow a small negative interval so a
// facade intersecting the front of a display also registers as a failure.
float contact(const Mesh&mesh,vec3 p,vec3 ray){
 float best=500;
 for(size_t j=0;j<mesh.idx.size();j+=3){
  auto u=mesh.v[mesh.idx[j]].pos,b=mesh.v[mesh.idx[j+1]].pos-u,c=mesh.v[mesh.idx[j+2]].pos-u;
  auto n=cross(ray,c);float a=dot(b,n);if(abs(a)<1.e-6f)continue;
  vec3 v=p-u;float x=dot(v,n)/a;if(x<0||x>1)continue;
  vec3 d=cross(v,b);float y=dot(ray,d)/a;if(y<0||x+y>1)continue;
  float t=dot(c,d)/a;
  if(t> -5)best=min(t,best);
 }
 return best;
}
void verifyMount(const Site&s,const Mesh&host){
 auto r=s.axis(),n=out(r);
 int posts=max(3,int(ceil(s.width()/4.7f)));
 for(int i=0;i<posts;i++){
  auto p=s.centre()+r*(s.width()*((i+.5f)/posts-.5f));
  if(s.roof){
   for(float back:{.72f,.72f+min(3.4f,s.height*.38f)}){
    float t=contact(host,at(p,s.datum+1.f)-n*back,-Y);
    require(abs(t-1.f)<.055f,"roof contact "+to_string(s.building)+" at "+to_string(i)+" depth "+to_string(back));
   }
  }else{
   for(float y:{-.36f,0.f,.36f}){
    float gap=contact(host,p+Y*(y*s.height),-n);
    require(gap>.06f&&gap<2.61f,"wall contact "+to_string(s.building)+" at "+to_string(i));
   }
  }
 }
}
}
int main(){
 db.init();skyline.init();
 int w,h,n;
 auto pixels=stbi_load("data/harbour_marks.png",&w,&h,&n,2);
 require(pixels&&w==1024&&h==1024&&n==2,"coverage channels");
 for(int i=0;i<16;++i){
  int area=0;
  for(int y=0;y<128;y++)for(int x=0;x<512;x++){
   auto p=pixels+2*((y+128*(i/2))*1024+x+512*(i%2));
   area+=max(p[0],p[1])>127;
  }
  require(area>4500&&area<42000,"wordmark bounds "+to_string(i));
 }
 stbi_image_free(pixels);
 map<u32,Feature> blocks;
 for(auto&[tile,dir]:skyline.sky.index){
  auto p=center(tile)*3.f;
  if(p.x<-2110||p.x>2000||p.z<2100||p.z>4950)continue;
  for(auto&f:skyline.sky.load(tile))if(roofHost(f.id))blocks.emplace(f.id,f);
 }
 Mesh front,frame;
 std::set<u32> ids;
 for(int i=0;i<16;i++){
  auto&s=sites[i];
  require(ids.insert(s.building).second,"duplicate rooftop sign");
  require(dot(out(s.axis()),unit(horiz(vec3(0,0,3230)-s.centre())))>0.f,"inland sign "+to_string(i));
  for(int level:{0,1}){
   Mesh host;
   if(skyline.has(s.building)){
    auto&o=skyline.landmarks.at(s.building);
    require(o.range(0)>1920&&o.range(1)>3110&&o.range(2)>3810,"landmark retires before its sign");
    host=o.geometry(skyline.models,level);
   }else Skyline::block(host,blocks.at(s.building),level);
   verifyMount(s,host);
  }
  panel(front,frame,i,false);
  auto&v=front.v.back();
  require(int(v.color>>24)==HARBOUR_SIGN&&v.emit==float(i)&&v.uv==vec2(0),"atlas addressing");
 }
 require(front.idx.size()==16*6&&frame.boxes.size()==16,"distant geometry budget");
 std::cout<<"16 harbour signs, both host meshes, 32 face triangles, 16 cabinets\n";
}
