#include "city.hpp"
#include <iostream>

static void valid(bool ok,const char*message){
 if(!ok)throw std::runtime_error(message);
}
static bool finite3(vec3 p){
 return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);
}
int main(){
 db.init();
 Pack map;map.open("parks");
 size_t trees=0,palms=0,courts=0,fences=0,pools=0,faces=0;
 std::array<int,256> materials={};
 auto mesh=[&](const Mesh&m){
  for(u32 index:m.idx)valid(index<m.v.size(),"index beyond mesh");
  for(auto&v:m.v){
   valid(finite3(v.pos)&&std::isfinite(v.uv.x+v.uv.y),"non-finite vertex");
   ++materials[v.color>>24];
  }
  for(auto&b:m.boxes)valid(finite3(b.center)&&finite3(b.r+b.u+b.n),"non-finite instance");
  faces+=m.idx.size()/3+m.boxes.size()*12;
 };
 for(auto&[key,dir]:map.index){
  auto data=parks::block(key);
  valid(!data.empty(),"empty park tile");
  for(auto&f:data){
   valid(f.k>=70&&f.k<=73,"unknown facility");
   valid(f.p.size()&&std::isfinite(f.a+f.b),"invalid feature");
   if(f.k==70){
    ++trees;if(f.sub==2)++palms;
    valid(f.a>=2&&f.a<=28&&f.b>=1&&f.b<=24&&f.flags>=85&&f.flags<=1400,"tree dimensions");
    valid(f.sub<6&&!f.name.empty()&&f.p.size()==1,"missing tree identity");
    valid(dist(center(key),f.p.front())<114.f,"wrong tree tile");
   }
   if(f.k==71){
    ++courts;
    valid(f.a>=3.75f&&f.b>=7.6f&&f.b<=136&&f.a<=f.b,"invalid court bounds");
    valid(f.p.size()==2&&abs(dist(f.p.front(),f.p.back())-10)<.01f,"invalid bearing");
   }
   if(f.k==72){++fences;valid(f.p.size()==2&&f.a>.37f&&f.a<=7.01f,"invalid fence");}
   if(f.k==73){++pools;valid(f.p.size()>=3&&f.a>=27,"invalid pool");}
  }
  Mesh ground;Groups roads,nearby;
  parks::facilities(data,ground,roads,nearby,2,2);
  mesh(ground);
  for(auto*group:{&roads,&nearby})for(auto&[cell,c]:group->parts)mesh(c.m);
 }
 std::cout<<trees<<" mapped park trees, "<<palms<<" palms, "<<courts<<" courts, "
          <<fences<<" barrier segments, "<<pools<<" pools, "<<faces<<" validated triangles\n";
 valid(trees==29873&&palms==3801&&courts==2589&&fences>289&&pools==378,"facility count");
 valid(materials[parks::net]&&materials[parks::court]&&materials[parks::pool],"missing material");
}
