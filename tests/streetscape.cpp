#include "city.hpp"

// Read the complete compressed edition and exercise the real draping,
// material and fixture code on a sample of urban tiles. No GL required.
static void require(bool test,const string&what){if(!test)throw std::runtime_error(what);}
int main(){
 db.init();
 std::array<int,40> counts{};
 size_t samples=0;int unknown=0;bool clay=false,concrete=false,cross=false,nathan=false;
 int tile=0;
 for(auto&[k,entry]:streets::survey().index){
  streets::Map map;map.load(k);
  bool test=tile++%131==0||k==Key(3,-1);
  auto valid=[&](vec3 p){
   auto local=p-map.origin;
   require(local.x>-.021f&&local.z>-.021f&&local.x<T+.021f&&local.z<T+.021f,"street observation escaped its tile");
  };
  for(auto&f:map.paths){
   counts[f.layer]++;
   require(f.p.size()>=2,"street vector too short");
   if(f.layer<16){
    require(f.ends.size()&&f.ends.back()==f.p.size(),"unclosed polygon");
    int last=0;
    for(int e:f.ends){require(e-last>=3,"invalid street ring");last=e;}
   }
   for(auto p:f.p)valid(p);
  }
  for(auto&m:map.marks){
   counts[m.layer]++;valid(m.p);
   if(m.layer==streets::NamePlate){
    auto words=split(m.name,'|');require(words.size()==2&&!words[0].empty()&&!words[1].empty(),"missing translated plate");
    for(auto c:utf8(m.name))if(!db.glyphs.count(c))++unknown;
    if(m.name=="彌敦道|Nathan Road")nathan=true;
   }
   if(m.layer==streets::Tree)require(m.spread>=1&&m.radius>0,"invalid tree survey");
  }
  if(k==Key(3,-1)){
   cross=map.counts[streets::Crossing]>0;
   for(auto&f:map.paths)if(f.layer==streets::Land){
    clay|=f.type==4;concrete|=f.type==2;
   }
  }
  if(test){
   Groups roads,fixtures,close;auto data=db.streets.load(k);
   streets::Build{map,roads,fixtures,close,2}.create(data);
   for(auto&[cell,c]:roads.parts){
    for(auto i:c.m.idx)require(i<c.m.v.size(),"triangle index");
    for(auto&v:c.m.v){
     require(std::isfinite(v.pos.y),"road surface height");
     float off=v.pos.y-db.ground(v.pos);
     require(off>-.31f&&off<.52f,"road paint or kerb detached from ground");samples++;
    }
   }
  }
 }
 std::cout<<counts[1]<<" surveyed patches, "<<counts[16]<<" paint paths, "<<counts[2]<<" crossing stripes, "
  <<counts[35]<<" nameplates, "<<unknown<<" missing glyphs, "<<counts[37]<<" trees, "
  <<counts[34]<<" lights and "<<samples<<" draped vertices\n";
 require(unknown==0&&counts[35]>30000&&nathan,"street plate data");
 require(clay&&concrete&&cross,"Mong Kok ground features");
 require(counts[37]>=300000&&counts[1]>110000&&counts[16]>320000&&samples>150000,"street survey incomplete");
}
