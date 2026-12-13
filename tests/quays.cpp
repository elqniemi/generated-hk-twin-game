#include "city.hpp"
#include <iostream>
static void check(bool ok,const char*what){if(!ok)throw std::runtime_error(what);}
int main(){
 db.init();
 int cells=0,triangles=0,walls=0,probes=0;double length=0;
 float worst=0;
 for(auto&[tile,dir]:quays::data().index){
  quays::Strip strip;strip.load(tile);
  std::set<u32> used;
  for(auto&f:strip.segments){
   check(f.id<1024&&(f.k==85||f.k==86),"invalid strip record");
   for(auto p:f.p)check(std::isfinite(p.x+p.y+p.z)&&p.y>=1.15f&&p.y<35,"non-finite bank height");
   if(f.k==85){
    check(f.p.size()%3==0&&used.insert(f.id).second,"duplicate strip");
    check(strip.replaced(f.id/32,f.id%32),"cell selection");++cells;
    for(size_t j=2;j<f.p.size();j+=3){
     vec3 a=f.p[j-2],b=f.p[j-1],c=f.p[j];++triangles;
     float area=cross(b-a,c-a).y;
     check(area>=-.001f&&area<25.1f,"bad orientation");
     if(area<.03f)continue;
     vec3 p=a+((b-a)+(c-a))/3.f;
     float y=strip.onBank(p,-5);
     worst=max(worst,abs(p.y-y));++probes;
    }
   }else for(size_t j=1;j<f.p.size();j++){
    float s=dist(f.p[j-1],f.p[j]);check(s<=7.08f,"long wall");length+=s;++walls;
   }
  }
  for(int lod:{0,2}){
   Mesh m;Surface::terrain(m,tile,true,lod,&strip);
   for(auto i:m.idx)check(i<m.v.size(),"invalid index");
   for(auto&v:m.v)check(std::isfinite(v.pos.x+v.pos.y+v.pos.z+v.uv.x+v.uv.y),"non-finite shore geometry");
  }
 }
 std::cout<<quays::data().index.size()<<" tiles, "<<cells<<" replaced cells, "<<triangles<<" faces, "<<walls
          <<" wall segments, "<<length<<" m, "<<probes<<" deck probes, maximum error "<<worst<<" m"<<std::endl;
 check(worst<.08f&&length>60000&&probes>30000,"quay coverage or support");
}
