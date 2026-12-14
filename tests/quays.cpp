#include "city.hpp"
#include <iostream>
static void check(bool ok,const char*what){if(!ok)throw std::runtime_error(what);}
int main(){
 db.init();
 int cells=0,triangles=0,walls=0,probes=0,decks=0,piles=0;double length=0,rail=0;
 float worst=0;
 for(auto&[tile,dir]:quays::data().index){
  quays::Strip strip;strip.load(tile);
  std::set<pair<u8,u32>> used;
  for(auto&f:strip.segments){
   if(f.k==90){
    auto roads=db.streets.load(tile);auto before=roads.size();
    strip.filter(roads);
    check(roads.size()<before,"orphan footbridge suppression");
    for(auto&road:roads)check(road.id!=f.id,"duplicate footbridge retained");
    continue;
   }
   if(f.k==91){
    auto blocks=db.blocks.load(tile);strip.fit(blocks);
    check(f.p.size()>=3&&std::any_of(blocks.begin(),blocks.end(),[&](const Feature&b){
     return b.id==f.id&&b.p==f.p;
    }),"orphan corrected footprint");
    continue;
   }
   if(f.k==92){
    check(f.p.size()>=2&&f.a>=1.6f&&f.a<=6.f&&key(f.p.front())==tile,"bad boardwalk centreline");
    for(auto p:f.p)check(std::isfinite(p.x+p.y+p.z),"invalid survey point");
    continue;
   }
   check(f.id<1024&&f.k>=85&&f.k<=89,"invalid strip record");
   for(auto p:f.p)check(std::isfinite(p.x+p.y+p.z)&&p.y>=1.15f&&p.y<35,"non-finite bank height");
   if(f.k==85||f.k==87){
    check(f.p.size()%3==0&&used.emplace(f.k,f.id).second,"duplicate strip");
    if(f.k==85){check(strip.replaced(f.id/32,f.id%32),"cell selection");++cells;}
    else ++decks;
    for(size_t j=2;j<f.p.size();j+=3){
     vec3 a=f.p[j-2],b=f.p[j-1],c=f.p[j];++triangles;
     float area=cross(b-a,c-a).y;
     check(area>=-.001f&&area<25.1f,"bad orientation");
     if(area<.03f)continue;
     vec3 p=a+((b-a)+(c-a))/3.f;
     float y=f.k==85?strip.onBank(p,-5):strip.onDeck(p);
     worst=max(worst,abs(p.y-y));++probes;
    }
   }else if(f.k==89){
    check(f.p.size()==1&&abs(strip.onDeck(f.p[0])-f.p[0].y)<.28f,"unsupported pile");++piles;
   }else for(size_t j=1;j<f.p.size();j++){
    float s=dist(f.p[j-1],f.p[j]);check(s<=7.08f,"long wall");
    if(f.k==88)rail+=s;
    else{length+=s;++walls;}
   }
  }
  for(int lod:{0,2}){
   Mesh m;Surface::terrain(m,tile,true,lod,&strip);
   for(auto i:m.idx)check(i<m.v.size(),"invalid index");
   for(auto&v:m.v)check(std::isfinite(v.pos.x+v.pos.y+v.pos.z+v.uv.x+v.uv.y),"non-finite shore geometry");
  }
 }
 std::cout<<quays::data().index.size()<<" tiles, "<<cells<<" replaced cells, "<<triangles<<" faces, "<<walls
          <<" wall segments, "<<length<<" m, "<<decks<<" deck cells, "<<rail<<" m of rail, "
          <<piles<<" piles, "<<probes<<" surface probes, maximum error "<<worst<<" m"<<std::endl;
 check(worst<.08f&&length>60000&&probes>30000,"quay coverage or support");
 check(decks>1000&&rail>4800&&piles>150,"boardwalk coverage");
}
