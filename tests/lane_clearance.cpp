#include "city.hpp"

namespace {
void require(bool ok,const char*message){if(!ok)throw std::runtime_error(message);}
using namespace streets;

void topology(){
 // Ground traffic crosses a tile border. A sign plate can overhang the
 // roof of a saloon, but not a double-decker on the same road.
 LaneClearance::Index idx;
 idx.id={-1,0};
 idx.add({{-2,0,80},{3,0,80},.94f,-1.63f});
 idx.add({{-15,0,87},{.3f,0,87},1.27f,-4.52f});
 auto hit=[&](vec3 p,float r){
  return idx.test(p,r,[&](auto&span,vec3 nearest){return abs(span.body)>p.y;});
 };
 require(hit({-.02f,0,80},.06f),"missed road at its tile border");
 require(!hit({-1,0,81.1f},.12f),"bad lane width");
 require(!hit({-1,2.4f,80},.12f)&&hit({-1,2.4f,87},.12f),"height of projected sign");
}

void walker(){
 vector<Post> posts={{{1,0,1},X,Lamp},Post::railing({3,0,-1},{3,0,2},true)};
 vector<Obstruction> land={{{4,0,-1},{4,0,2},.16f,.66f},{{7,0,0},{7,0,0},.2f,9}};
 FootwayCollision index;index.build(posts,land);
 Damage damage;
 auto blocked=[&](vec3 a,vec3 b,float jump=0.f){return index.blocks(posts,land,damage,a,b,jump,1.8f+jump);};
 require(blocked({.6f,0,1},{.76f,0,1}),"walked through a post");
 require(!blocked({.76f,0,1},{.67f,0,1}),"trapped by a streamed post");
 require(!blocked({.6f,5,1},{.76f,5,1},2.f),"wrong storey");
 require(blocked({2.7f,0,0},{2.85f,0,0}),"missed guard rail");
 require(blocked({3.6f,0,0},{3.74f,0,0})&&!blocked({3.6f,0,0},{3.74f,0,0},.82f),"jump over planter");
 require(blocked({6.52f,0,0},{6.67f,0,0}),"missed trunk");
 damage.strike(posts[0],X,12.f,X);
 require(!blocked({.6f,0,1},{.76f,0,1}),"sheared mast left an invisible obstacle");
}
void districts(bool all){
 size_t surveyed=0,kept=0,generated=0,protectedLanes=0,cutPanels=0,tiles=0;
 for(auto&entry:survey().index){
  Key k=entry.first;
  if(!all&&hash32(u32(k.first)*7229u+u32(k.second))%103!=3&&k!=Key{3,-1}&&k!=Key{9,25})continue;
  Map map;map.load(k);Layout layout{map,{}};
  layout.reserveApproaches();
  auto ways=highways::load(k);
  LaneClearance lanes(k,&map);
  vector<Post> posts;
  layout.posts(ways,posts);
  std::multiset<PostKey> fixed;
  for(auto&m:map.marks)if(m.layer==Lamp||m.layer==Signal||m.layer==NamePlate){
   fixed.insert(postKey(m.p,m.layer));++surveyed;
   protectedLanes+=lanes.blocksTraffic(layout.seat(m.p),.065f);
  }
  for(auto&post:posts){
   if(post.kind==Fence)continue;
   require(!lanes.blocksTraffic(post.p,post.radius(),post.height()),"standing mast on vehicle path");
   auto it=fixed.find(post.id());
   if(it!=fixed.end()){
    // The survey stores this exact anchor, down to two centimetres.
    auto m=std::find_if(map.marks.begin(),map.marks.end(),[&](const Mark&m){return m.layer==post.kind&&m.p.x==post.p.x&&m.p.z==post.p.z;});
    require(m!=map.marks.end(),"survey moved");
    ++kept;fixed.erase(it);
   }else{
    require(!lanes.conflicts(post.p,post.radius()),"inferred post on carriageway");
    require(!trailConflict(post.p,post.radius(),false),"inferred post on trail");
    ++generated;
   }
  }
  // Clip a diagonal fence through every nearby vehicle corridor. Its
  // midpoint tile need not own either endpoint of the road.
  for(auto&span:lanes.get(k).spans){
   vec3 mid=.5f*(span.a+span.b);
   if(span.body>0||key(mid)!=k||dist(span.a,span.b)<.3f)continue;
   vec3 delta=out(unit(horiz(span.b-span.a)))*2.f;
   walkway::Gaps cut;lanes.cut(db.floorPoint(mid-delta),db.floorPoint(mid+delta),.08f,cut);
   bool gap=true;
   cut.solid([&](float lo,float hi){if(lo<.5f&&hi>.5f)gap=false;});
   require(gap&&!cut.gaps.empty(),"fence crosses a lane");
   ++cutPanels;
  }
  if(k==Key{3,-1}||k==Key{9,25}){
   vector<Post> solids,drawn;
   vector<Obstruction> observed,visual;
   Layout{map,{}}.physical(ways,solids,observed);
   Groups roads,fixtures,details;
   Build{map,roads,fixtures,details,2}.create(ways,&drawn,&visual);
   require(solids.size()==drawn.size()&&visual.size()==observed.size(),"physical and visible counts differ");
   for(size_t i=0;i<observed.size();i++){
    auto a=visual[i],b=observed[i];
    require(a.a==b.a&&a.b==b.b&&a.radius==b.radius&&a.height==b.height,"invisible landscaping");
   }
   for(size_t i=0;i<solids.size();i++)require(solids[i].id()==drawn[i].id(),"invisible pole");
  }
  if(k==Key{9,25}){
   auto p=std::find_if(posts.begin(),posts.end(),[](auto&o){return o.kind==CrossingPost&&dist(o.p,{1489.767f,0,4112.478f})<2.21f;});
   require(p!=posts.end()&&raised(map.atWorld(p->p)),"crossing post missed the kerb");
   // Building a distant tile must not change a previous placement.
   for(int i=1;i<=9;i++)lanes.get({k.first+8*i,k.second});
   vector<Post> repeat;layout.posts(ways,repeat);
   require(repeat.size()==posts.size(),"count changed after cache eviction");
   for(size_t j=0;j<posts.size();j++)require(repeat[j].p==posts[j].p,"stream-dependent placement");
  }
  ++tiles;
 }
 std::cout<<tiles<<" tiles, "<<kept<<" of "<<surveyed<<" surveyed posts preserved, "
          <<protectedLanes<<" direct vehicle conflicts, "<<generated<<" procedural fixtures and "
          <<cutPanels<<" barrier intersections checked\n";
 require(kept>surveyed*.85&&generated>0&&cutPanels>10&&surveyed>100,"insufficient coverage or lost survey");
}
}
int main(int argc,char**argv){
 db.init();topology();walker();districts(argc>1&&string(argv[1])=="--all");
}
