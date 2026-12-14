#include "terrain.hpp"
#include "harbour_shingle.hpp"
#include <iostream>
static void check(bool ok,const char*what){if(!ok)throw std::runtime_error(what);}
struct Contact {
 double wall=0,coast=0;
 size_t wetTerrain=0,panels=0;
 void verify(Mesh&m,Key tile,const quays::Strip&strip){
  auto start=m.v.size(),solid=m.idx.size(),panes=m.transparent.size();
  harbourWater::Shore shore{tile,strip};shore.build(m);
  check(m.idx.size()==solid&&(m.v.size()-start)%4==0,"shoreline altered solid terrain");
  for(size_t j=0;j<start;j++){
   auto&v=m.v[j];auto material=v.color>>24;
   if(material==quays::seawall){
    check(abs(unpackSnorm4x8(v.normal).y)<.01f,"tide stain on a walking surface");
    panels++;
   }
   if(v.emit<-.001f){
    check((material==GRASS||material==GROUND)&&v.emit>=-1.f,"shoreline reached non-terrain geometry");
    wetTerrain++;
   }
  }
  check(m.transparent.size()-panes==6*((m.v.size()-start)/4),"missing contact edge");
  for(size_t j=start;j<m.v.size();j+=4){
   auto a=m.v[j],b=m.v[j+1],c=m.v[j+2],d=m.v[j+3];
   float face=cross(b.pos-a.pos,c.pos-a.pos).y,back=cross(b.pos-c.pos,d.pos-c.pos).y;
   check(face*back>0,"folded contact edge");
   for(auto&v:{a,b,c,d})check((v.color>>24)==SHADOW&&v.pos.y>.69f&&v.pos.y<.76f&&
       std::isfinite(v.uv.x+v.uv.y),"shoreline material or height");
   check(shore.wet((b.pos+d.pos)*.5f),"wash edge on dry ground");
   if(a.emit==-4.f){
    check(a.uv.y==0&&c.uv.y==0,"displaced seawall contact");
    wall+=dist(a.pos,c.pos);
   }else{
    check(a.emit==-5.f&&a.uv.y>0&&c.uv.y>0,"missing run-up on a sloping coast");
    coast+=dist(a.pos,c.pos);
   }
  }
 }
};
void shingle(){
 for(auto&walk:ferry::pier::approaches()){
  check(harbourWater::Shingle::protectedLanding(walk.stop.berth,1.f),"shingle in docked hull");
  check(harbourWater::Shingle::protectedLanding(walk.stop.berth+walk.stop.axis*41.7f,.01f),"shingle in berth approach");
  check(harbourWater::Shingle::protectedLanding(walk.lo-X*6.9f-Z*6.9f,.01f)&&
        harbourWater::Shingle::protectedLanding(walk.hi+X*6.9f+Z*6.9f,.01f),"shingle at a landing corner");
  for(auto p:walk.line)check(harbourWater::Shingle::protectedLanding(p,1.f),"shingle in ferry walk");
 }
 for(vec3 root:{vec3(818,0,2862),vec3(-14100,0,12220),vec3(-13100,0,3820),vec3(-12483,0,3293)}){
  Key tile=key(root);
  quays::Strip strip;strip.load(tile);
  Mesh m;Surface::terrain(m,tile,false,2,&strip);
  size_t start=m.v.size();harbourWater::Shore shore{tile,strip};shore.build(m);
  for(int quality:{0,1,3}){
   Groups g;harbourWater::Shingle{shore,quality}.build(m,start,g);
   size_t faces=0;
   for(auto&item:g.parts){
    check(strip.segments.empty(),"shingle on surveyed quay");
    const auto&part=item.second.m;
    faces+=part.idx.size()/3;
    for(auto&v:part.v){
     check(shore.wet(v.pos)&&!harbourWater::Shingle::protectedLanding(v.pos,.01f),"rock in dry terrain or landing");
     check(!quays::data().index.count(key(v.pos))&&v.pos.y<1.25f,"shingle reaches deck height");
    }
    for(size_t j=2;j<part.idx.size();j+=3){
     auto&a=part.v.at(part.idx[j-2]);auto&b=part.v.at(part.idx[j-1]);auto&c=part.v.at(part.idx[j]);
     auto n=vec3(unpackSnorm4x8(a.normal))+vec3(unpackSnorm4x8(b.normal))+vec3(unpackSnorm4x8(c.normal));
     check(dot(n,cross(b.pos-a.pos,c.pos-a.pos))>0,"fold in rounded waterline");
     auto mid=a.pos+((b.pos-a.pos)+(c.pos-a.pos))/3.f;
     check(shore.wet(mid),"shingle reaches above the intertidal zone");
    }
   }
   if(root.x==-12483)check(faces>120,"bare Peng Chau bank");
   check(faces<=size_t(quality==0?4200:quality==1?9200:19800),"shingle budget exceeded");
  }
 }
}
int main(){
 db.init();
 shingle();
 Contact wash;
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
   if(lod==2)wash.verify(m,tile,strip);
   for(auto i:m.idx)check(i<m.v.size(),"invalid index");
   for(auto&v:m.v)check(std::isfinite(v.pos.x+v.pos.y+v.pos.z+v.uv.x+v.uv.y),"non-finite shore geometry");
  }
 }
 for(vec3 p:{vec3(-14692,0,11698),vec3(-12483,0,3293)}){
  Key tile=key(p);quays::Strip strip;strip.load(tile);Mesh m;
  Surface::terrain(m,tile,false,2,&strip);
  double before=wash.coast;auto coloured=wash.wetTerrain;
  wash.verify(m,tile,strip);
  check(wash.coast>before+20,"missing outer-island contact wash");
  check(wash.wetTerrain>coloured,"missing foreshore material");
 }
 check(wash.wall>60000&&wash.panels>100000,"incomplete seawall contact coverage");
 std::cout<<quays::data().index.size()<<" tiles, "<<cells<<" replaced cells, "<<triangles<<" faces, "<<walls
          <<" wall segments, "<<length<<" m, "<<decks<<" deck cells, "<<rail<<" m of rail, "
          <<piles<<" piles, "<<probes<<" surface probes, maximum error "<<worst<<" m"<<std::endl;
 check(worst<.08f&&length>60000&&probes>30000,"quay coverage or support");
 check(decks>1000&&rail>4800&&piles>150,"boardwalk coverage");
}
