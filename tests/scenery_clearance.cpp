#include "terrain.hpp"

namespace {
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}

void volumes(){
 scenery::Field field;
 field.id={-1,0};
 field.add({{-96,47,82},{-64,55,82},1.7f,scenery::Deck,1});
 require(!field.path({-80,45,82},.18f,2.1f,true),"clear under a sloping deck");
 require(field.path({-80,45,82},.18f,6.1f,true),"tree passing through a sloping deck");
 require(!field.path({-80,54,82},.18f,5.f,true),"clear planting on a higher terrace");
 require(!field.path({-80,51,84},.22f,1.8f,true),"deck edge over-reaches");
 require(field.path({-80,51,84},.33f,1.8f,true),"missed deck edge");
 auto f=db.blocks.load({3,-1}).at(0);
 f.id=418;f.a=6;f.b=18;
 f.p={{-80,0,40},{-70,0,40},{-70,0,50},{-75,0,50},{-75,0,45},{-80,0,45}};
 field.mass.emplace_back(f);
 require(field.built({-74,5,47},.12f,2),"missed soffit");
 require(!field.built({-74,1,47},.12f,4),"underpass lost");
 require(!field.built({-78,6,47},.12f,5),"filled the notch of a concave building");
 require(field.built({-75.2f,6,47},.24f,5),"missed grazing footprint");
 require(!field.built({-75.2f,6,47},.24f,5,418),"owner exemption lost");
 auto room=[&](vec3 p,float radius,float h){return scenery::roofSpaceAt(field,p,radius,h);};
 require(room({-80,45,82},3.f,3.1f)==3.f&&room({-80,45,82},3.f,9.1f)==0.f,"aerial penetrates deck");
 float tight=room({-80,45,87},6.f,9.1f);
 require(tight>2.91f&&tight<=3.21f,"missed opportunity for a smaller pad");
 require(room({-74,18,44},3.f,9.f)==3.f&&room({-74,8,44},3.f,9.f)==0.f,"tower on a lower podium");
}

void projections(){
 using frontage::Projection;
 Projection full({0,5,0},X,.39f,2,4.28f);
 auto overhead=full;
 overhead.crossing({-3,10,2},{3,10,2},1.7f,.45f,2.38f,false);
 require(overhead.room==full.room,"clear sign below bridge shortened");
 auto slope=full;
 slope.crossing({0,1,.5f},{0,8,4},.2f,.31f,2.36f,false);
 require(slope.room>.87f&&slope.room<1.17f,"sloping stair did not trim sign bracket");
 auto post=full;
 post.crossing({.142f,0,2.24f},{.142f,0,2.24f},.12f,0,7,false);
 require(post.room>2&&post.room<2.1f,"post missed inside bracket");
 Projection extended({0,5,0},X,.39f,2,retail::marquee::maximum);
 extended.crossing({-4,9.12f,6.42f},{4,4.27f,6.42f},.426f,.29f,2.38f,false);
 require(extended.room>5.9f&&extended.room<5.96f,"extended frame missed a raised walkway");
 auto f=db.blocks.load({3,-1}).at(0);
 f.id=123;f.a=4;f.b=18;
 f.p={{-7,0,6},{7,0,6},{7,0,10},{-7,0,10}};
 auto opposite=full;
 opposite.wall(scenery::Building(f),41);
 require(opposite.room>2.91f&&opposite.room<2.99f,"opposite facade did not preserve its half of lane");
 size_t tested=0,fitted=0,shortened=0,bays=0,clipped=0,recovered=0;
 for(Key k:{Key{3,-1},Key{4,-1},Key{2,-2},Key{-2,-7},Key{2,24}}){
  for(const auto&building:db.blocks.load(k)){
   Architecture style(building);
   for(size_t i=0;i<building.p.size();i++){
    Edge e(building,int(i),style);
    if(!e.shop||e.w<3)continue;
    auto p=db.floorPoint(e.center,5.25f);
    for(float span:{retail::bladeReach,retail::marquee::maximum}){
     float reach=Projection(p,e.r,.39f,3.8f,span).fit(building.id);
     require(reach>=0&&reach<=span,"invalid bracket limit");
     ++tested;fitted+=reach>=2.2f;shortened+=reach<span;
     if(reach>0)require(Projection(p,e.r,.39f,3.8f,reach).fit(building.id)>=reach-.001f,"inconsistent re-fit");
    }
    if(e.levels<3||e.top<=e.podium+3)continue;
    int count=frontage::modules(e,style);
    frontage::WindowClearance mask(at(e.center,e.podium),e.r,e.w,e.top-e.podium,count,e.levels,0,building.id);
    for(int col=0;col<count;col++){
     float stack=mask.sweep(col,0,e.levels);
     for(int level=0;level<min(4,e.levels);level++){
      float room=mask.opening(col,level,stack,.059f);
      auto c=at(e.b,e.podium+level*mask.pitch)+e.r*(mask.module*(col+.5f));
      float limit=Projection(c,e.r,mask.module-.038f,mask.pitch,mask.reach).fit(building.id);
      require(room<=max(0.f,limit-.059f)+.005f,"batched balcony test missed an obstacle");
      bays++;clipped+=room<1.13f;recovered+=mask.room<1.13f&&room>=1.13f;
     }
    }
   }
  }
 }
 require(tested>50&&shortened>0&&fitted>tested/3,"poor frontage coverage");
 require(bays>100&&clipped&&recovered,"missing detailed balcony clearance cases");
 std::cout<<bays<<" window sweeps, "<<clipped<<" restricted, "<<recovered<<" recovered by stack or storey\n";
 std::cout<<fitted<<" / "<<tested<<" bracket trials fit a projecting sign, "<<shortened<<" need shorter brackets or omission\n";
}

void remote(){
 // The first point of the path is nineteen tiles west. A conventional
 // neighbour search misses the entire route near its opposite end.
 vec3 p=db.floorPoint({-449.6683f,0,-22207.0742f});
 const auto&field=scenery::local(p);
 require(field.test(p,.03f,[](const scenery::Span&s,vec3,float d2){
  return s.id==290031516u&&s.kind==scenery::Link&&d2<.01f;
 }),"long outdoor path lost across tile seams");
 require(trailConflict(p,.03f),"remote path was not protected");
 for(int i=1;i<=16;i++)scenery::local(p+X*(8*T*i));
 require(trailConflict(p,.03f),"clearance changed after cache eviction");
}

void trailCentres(){
 size_t tested=0;
 for(Key k:{Key{20,25},Key{21,25},Key{26,26},Key{-12,28},Key{-10,32}}){
  for(const auto&f:db.streets.load(k)){
   if(f.k!=2||f.sub<7||f.sub>8||(f.flags&64)||!nature::habitat().ways.count(f.id))continue;
   if((f.flags&32)&&f.id!=nature::lugardViaduct)continue;
   for(size_t j=1;j<f.p.size();j++){
    vec3 a=f.p[j-1],b=f.p[j];
    if(dist(a,b)<.26f)continue;
    auto p=db.floorPoint((a+b)*.5f);
    require(!nature::Tree(p,f.id,7.3f).fit(),"tree growing in a trail");
    require(!nature::Tree(p,f.id,8.2f).fit(true),"survey trunk occupying trail centre");
    require(!scenery::bench(p,unit(horiz(b-a))),"bench blocks a trail");
    Mesh m;
    nature::shrub(m,p,f.id,1.18f,5);
    nature::rock(m,p,f.id,.73f);
    nature::fern(m,p,f.id,.84f,X,4);
    nature::rosette(m,p,f.id,.78f);
    require(m.v.empty()&&m.boxes.empty(),"verge clump grows into another trail");
    ++tested;
   }
  }
 }
 require(tested>50,"trail coverage");
 std::cout<<tested<<" trail segments free of solid fixtures and understorey at their centres\n";
}

// An independent pass over actual retained positions. Check all measured
// tree records with --all, or a deterministic sample in the ordinary suite.
void roofHardware(bool all){
 size_t roofs=0,original=0,conflicts=0,retained=0,smaller=0;
 auto sample=[&](Key key){
  auto tags=roofs::annotations(key);
  for(auto&f:highways::streetBlocks(key)){
   if(f.sub==3||f.sub>=10||f.b-f.a<6.4f||f.p.size()<3)continue;
   roofs::Profile profile(f,tags);
   if(profile.rise>.09f||!profile.fixtures.empty())continue;
   roofs::Plant survey(f);
   if(survey.pads.empty())continue;
   roofs++;
   for(size_t j=0;j<survey.pads.size();j++){
    auto pad=survey.pads[j];
    original++;
    if(scenery::roofSpace(pad.p,pad.space,roofs::Plant::headroom(f,j))<pad.space)conflicts++;
   }
   roofs::Plant fitted(f,scenery::roofSpace);
   for(size_t j=0;j<fitted.pads.size();j++){
    auto pad=fitted.pads[j];
    retained++;
    float h=roofs::Plant::headroom(f,j);
    const auto&field=scenery::local(pad.p);
    require(!field.built(pad.p,pad.space,h),"roof plant intersects another tower");
    require(pad.space>=2.15f&&roofs::clearance(f.p,pad.p)>pad.space,"roof plant overhangs perimeter");
    smaller+=pad.space<min(7.7f,roofs::clearance(f.p,pad.p)-.24f)-.005f;
    for(auto&s:field.spans){
     auto q=foot(pad.p,s.a,s.b);
     require(dist(q,pad.p)>=s.half+pad.space||!s.crosses(pad.p,h,q),"blocked route or fixture on roof");
    }
   }
  }
 };
 if(all){
  for(int x=-18;x<=18;x++)for(int z=-20;z<=35;z++)sample({x,z});
 }else for(auto k:{Key{-15,22},{3,-1},{1,25},{-2,26},{-3,26},{12,26},{-2,-9}})sample(k);
 std::cout<<roofs<<" surveyed roofs, "<<conflicts<<" / "<<original<<" candidate mounts obstructed, "
          <<retained<<" clear pads, "<<smaller<<" reduced to fit\n";
 require(roofs>35&&retained>45,"insufficient roof coverage");
 if(all)require(conflicts>200&&smaller>100,"roof obstacle coverage");
}

void trees(bool all){
 size_t count=0,retained=0,pruned=0,paths=0,built=0;
 auto plant=[&](vec3 p,float h,float rad,float w,u32 id){
  ++count;
  nature::Tree t(p,id,h);
  t.radius=rad;t.width=w;
  bool kept=t.fit(true),walk=false;
  const auto& field=scenery::local(p);
  for(auto&s:field.spans)if(s.walk()){
   auto q=foot(p,s.a,s.b);
   if(dist(p,q)<s.width(true)+rad-.00001f&&s.crosses(p,h,q)){walk=true;break;}
  }
  paths+=walk;
  bool inside=field.built(p,rad,h);
  built+=inside;
  if(!kept)return;
  ++retained;pruned+=t.pruned;
  require(!walk&&!inside,"retained a blocked trunk");
  require(!streets::LaneClearance::blocksTraffic(p,rad,h),"retained a trunk on a vehicle sweep");
  require(t.p==p&&t.h==h&&t.radius==rad,"changed surveyed position or dimensions");
  require(t.width<=w+.0001f&&t.width>0&&t.branchPoint().y<p.y+h,"invalid crown trim");
 };
 auto sample=[&](Key k){return all||hash32(u32(k.first)*4571u+u32(k.second))%19==2;};
 auto&parks=scenery::parkSurvey();
 for(auto&entry:parks.index)if(sample(entry.first)){
  for(auto&f:parks.load(entry.first))if(f.k==70)
   plant(db.floorPoint(f.p[0]),f.a,clamp(.0005f*f.flags,.045f,.62f),f.b,f.id);
 }
 for(auto&entry:streets::survey().index)if(sample(entry.first)){
  streets::Map survey;survey.load(entry.first,true);
  for(auto&f:survey.marks)if(f.layer==streets::Tree){
   float h=clamp(f.type*.25f,1.72f,28.f);
   plant(db.floorPoint(f.p),h,clamp(f.radius,.041f,.66f),clamp(f.spread*1.05f,.97f,h*1.47f),f.id);
  }
 }
 std::cout<<retained<<" / "<<count<<" surveyed trees kept in place, "<<pruned<<" pruned, "
          <<paths<<" roots in walking corridors, "<<built<<" roots in buildings\n";
 require(count>1000&&retained>count*.94&&paths>10&&pruned>20,"poor survey retention or coverage");
}
}

int main(int argc,char**argv){
 db.init();
 bool all=argc>1&&string(argv[1])=="--all";
 volumes();projections();remote();trailCentres();roofHardware(all);trees(all);
}
