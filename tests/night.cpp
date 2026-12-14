#include "city.hpp"
#include <iostream>

static void check(bool valid,const char*message){
 if(!valid)throw std::runtime_error(message);
}

int main(){
 db.init();skyline.init();
 int usable=0;
 for(auto&entry:skyline.landmarks){
  auto&l=entry.second;if(!l.surveyed())continue;
  check(l.storey>2.6f&&l.storey<5.13f&&l.cornice>=l.grade,"bad window pitch");
  if(l.storey!=3.85f)usable++;
 }
 check(usable>=70,"missing floor records");
 NightLighting light;
 long long records=0,active=0;
 for(auto&entry:streets::survey().index){
  auto k=entry.first;
  streets::Map sector;sector.load(k,true);
  check(sector.surface.empty()&&sector.paths.empty(),"loaded road meshes for lights");
  records+=sector.counts[streets::Lamp];
  auto&sources=light.sources(k);int count=0;
  for(auto&mark:sector.marks)if(mark.layer==streets::Lamp){
   vec3 base=db.floorPoint(mark.p);if(base.y<.85f)continue;
   auto&s=sources.at(count++);
   check(distance(base+6.18f*Y,s.p)<.001f&&s.gain>0,"incorrect light position");
  }
  check(int(sources.size())==count,"unexpected light");
  active+=count;
 }
 check(records==144995&&active>130000,"unexpected lamp count");
 Key k{3,-1};auto sample=light.sources(k);
 light.retain(k,20);
 check(light.lamps.size()<=43*43&&light.lamps.count(k),"lamp cache exceeds local atlas window");
 light.retain({162,99},10);
 check(!light.lamps.count(k)&&light.lamps.size()<=23*23,"stale lamp tile across travel");
 light.retain(k,20);
 check(sample.size()==light.sources(k).size(),"lost lamp sources on return");
 int w=0,h=0,n=0;
 auto pixels=stbi_load("data/lamps.jpg",&w,&h,&n,1);
 check(pixels&&w==2048&&h==6144&&n==1,"lamp field");
 int bright[3]{};
 for(int i=0;i<w*h;i++)bright[i/(w*w)]+=pixels[i]>72;
 stbi_image_free(pixels);
 for(auto v:bright)check(v>10000,"empty field level");
 std::cout<<records<<" mapped lamps, "<<active<<" ground lights, "
          <<bright[0]<<" / "<<bright[1]<<" / "<<bright[2]<<" bright texels\n";
}
