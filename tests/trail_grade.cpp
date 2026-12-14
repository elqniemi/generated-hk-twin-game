#include "highways.hpp"
#include "trail_steps.hpp"
#include "path_finish.hpp"

namespace {
void require(bool valid,const string&what){if(!valid)throw std::runtime_error(what);}
struct Sample {
 int count=0,large=0;
 double total=0;
 float peak=0;
 void add(float value){
  count++;total+=sq(value);peak=max(peak,abs(value));large+=abs(value)>.15f;
 }
 double rms()const{return std::sqrt(total/count);}
};
void finishes(){
 const auto&db=nature::habitat();
 require(db.finishIds.size()==db.finishes.size()&&db.finishes.size()>7000,"missing surveyed finishes");
 require(std::is_sorted(db.finishIds.begin(),db.finishIds.end()),"unsorted path IDs");
 for(auto item:std::array<std::pair<u32,int>,9>{{
   {759795046,PATH_PLATES},{382867335,PATH_STONE},{1243113948,PATH_PAVERS},
   {29554897,PATH_GRAVEL},{1052366519,PATH_TIMBER},{58047526,PATH_SETTS},
   {112783318,HILL_SLAB},{90774922,PATH_EARTH},{776756376,HILL_WALK}}})
  require(nature::pathFinish(db.finish(item.first),-1)==item.second,"incorrect mapped finish "+to_string(item.first));
 require(nature::pathFinish(db.finish(0),HILL_SLAB)==HILL_SLAB,"unknown surface lost fallback");
 // A bevelled end crosses the near and far sides at different world z.
 // Both sides must carry the same slab joint at the end of the run.
 Mesh m;vec3 p(20,0,0),q(20,0,9),u=-X,v=-X+Z*.6f;
 m.quad(p-u,p+u,q+v,q-v,{0xffffff,PATH_PLATES});
 nature::pathCoords(m,0,p,q,u,v,Z,1,7,9);
 for(int j=0;j<4;j++){
  float across=j==0||j==3?-1.f:1.f;
  require(distance(m.v[j].uv,vec2(across,j<2?7.f:16.f))<.0005f,"joint missed mitre");
 }
 std::cout<<db.finishes.size()<<" mapped path finishes, aligned expansion joints\n";
}
void recovery(){
 int count=0,tied=0,far=0;
 for(auto&[tile,_]:db.grade.index){
  int x=tile.first-Ground::recoveryOffset,z=tile.second;
  if(abs(x)>350)continue;
  auto&source=db.raw(x*32,z*32);
  require(bool(source.recovered),"missing sparse hillside controls");
  for(int j=0;j<1024;j++)if((*source.recovered)[j]){
   int i=x*32+(j&31),k=z*32+j/32;
   if(!((i|k)&3)){
    int level=db.horizon.at((k/4+1400)*3188+i/4+1750);
    require(level==((*source.recovered)[j]+5)/10,"foreground obscured by uncorrected contour");
    far++;
   }
   if(source.shift[j]){
    bool span=(i>=1456&&i<=1457&&k>=1705&&k<=1707)||(i>=1460&&i<=1462&&k>=1709&&k<=1710);
    require(span&&source.shift[j]==-128,"a protected tie moved");
    tied++;
   }
   count++;
  }
 }
 require(count>10000&&count<11000&&tied==12&&far>600,"incomplete rural correction");
 // Ground surveys agree on both sides of the former false shelf near
 // the stairs. The raw grid remains available for direct comparisons.
 vec3 step(-13930,0,-5862),hk(7242.62f,0,8508.2f),violet(902,0,8585);
 require(abs(db.ground(step)-153)<2.f&&db.measured(step)-db.ground(step)>16,"broken hillside stair");
 require(abs(db.ground(hk)-46.2f)<1.6f&&db.measured(hk)-db.ground(hk)>9,"catchwater cliff");
 require(abs(db.ground(violet)-277)<2.f&&db.ground(violet)-db.measured(violet)>30,"Violet Hill stair");
 for(auto p:{step,hk,violet})for(auto dir:{X,Z})
  require(abs(db.ground(p+dir)-db.ground(p-dir))<2.1f,"unrepaired cliff");
 // The village and stair links meet below the catchwater. Here the
 // previous road envelope put a 32 m cliff in a short pedestrian run.
 Sample descent;
 for(auto&f:db.paths.load({45,53}))if(f.id==270009494||f.id==270009495||f.id==270014463)
  for(auto p:f.p)descent.add(db.ground(p)-p.y);
 require(descent.count==65&&descent.peak<1.3f&&descent.rms()<.47,"displaced Shek O approach");
 auto&ways=nature::habitat();
 require(ways.path(1307021992)==2&&ways.path(658206232)==2,"missing hillside footway");
 for(auto&f:highways::load({45,53}))if(f.id==1307021992)for(size_t j=1;j<f.p.size();j++){
  auto a=f.p[j-1],b=f.p[j];int n=int(ceil(dist(a,b)/.15f));
  float h=db.ground(a);
  for(int i=1;i<=n;i++){
   float next=db.ground(mix(a,b,float(i)/n));
   require(abs(next-h)<.095f,"Shek O footway cliff");
   h=next;
  }
 }
 std::cout<<count<<" recovered survey controls including "<<tied<<" bridge landing controls\n";
}
void paths(){
 // Use exactly the same quantised road bed, with only the final trail
 // layer removed. This catches changes to urban streets near a hillside.
 Ground old;old.initGround();
 for(auto it=old.grade.index.begin();it!=old.grade.index.end();){
  if(abs(it->first.first-Ground::benchOffset)<512)it=old.grade.index.erase(it);
  else ++it;
 }
 old.resetFit();
 // The road reference also excludes the corrected rural elevations.
 // A trail correction must leave every actual motor lane untouched.
 Ground roadBase;roadBase.initGround();
 for(auto it=roadBase.grade.index.begin();it!=roadBase.grade.index.end();){
  int i=it->first.first;
  if(abs(i-Ground::benchOffset)<512||abs(i-Ground::recoveryOffset)<350)
   it=roadBase.grade.index.erase(it);
  else ++it;
 }
 roadBase.resetFit();
 auto&land=nature::habitat();
 Sample road,before,after,cecil,elevation,paving;
 array<Sample,4> routed{};
 for(auto&[tile,_]:db.streets.index)for(auto&f:highways::load(tile)){
  if(f.k!=2||((f.flags&96)&&f.id!=nature::lugardViaduct))continue;
  bool motor=f.sub<=6;
  auto mode=motor?0:land.path(f.id);
  if(!motor&&(!mode||f.sub>8))continue;
  auto routes=motor?0:land.route(f.id);
  float half=f.a*.5f;
  if(!motor)half=mode==3?1.69f:clamp(half,.39f,2.5f);
  for(size_t j=1;j<f.p.size();j++){
   auto a=f.p[j-1],b=f.p[j];float length=dist(a,b);if(length<.07f)continue;
   auto r=out(unit(horiz(b-a)))*half;
   int n=int(ceil(length/1.5f));
   for(int i=0;i<=n;i++){
    auto p=mix(a,b,float(i)/n);
    if(motor){
     for(auto q:{p,p-r,p+r})road.add(db.ground(q)-roadBase.ground(q));
     continue;
    }
    auto side=r*.8f;
    float slope=(db.ground(p-side)-db.ground(p+side))/(half*1.6f);
    before.add((old.ground(p-side)-old.ground(p+side))/(half*1.6f));
    after.add(slope);elevation.add(db.ground(p)-old.ground(p));
    if(mode==2)paving.add(slope);
    for(int k=0;k<4;k++)if(routes&(1<<k))routed[k].add(slope);
    if(dist(p,{4284.4f,0,4163.3f})<50)cecil.add(slope);
   }
  }
 }
 std::cout<<road.count<<" road centre and edge samples, max displacement "<<road.peak<<" m\n"
          <<after.count<<" hillside samples, RMS crossfall "<<before.rms()<<" to "<<after.rms()
          <<", >15% "<<before.large<<" to "<<after.large<<", centre elevation RMS change "<<elevation.rms()<<" m\n"
          <<"Sir Cecil's Ride RMS crossfall "<<cecil.rms()<<"\n";
 require(road.count>14000000&&road.peak<.0005f,"bench affects a road");
 require(after.count>2050000&&after.rms()<before.rms()*.27&&after.large<before.large*.05,
         "insufficient trail coverage");
 require(cecil.count>90&&cecil.rms()<.05&&elevation.rms()<.12,"footpath shifted off measured relief");
 require(paving.count>500000&&paving.large<paving.count*.04,"sideways slope on paved paths");
 array<string,4> names{"MacLehose","Hong Kong","Wilson","Lantau"};
 for(int i=0;i<4;i++){
  auto&s=routed[i];
  require(s.count>23000&&s.large<s.count*.035&&s.rms()<.065,"steep or missing sections of "+names[i]);
  std::cout<<names[i]<<" Trail, "<<s.count<<" path samples, RMS crossfall "<<s.rms()
           <<", >15% "<<s.large<<"\n";
 }
}
void seams(){
 int count=0;
 for(auto&[tile,_]:db.grade.index){
  int x=tile.first-Ground::benchOffset,z=tile.second;
  if(abs(x)>512)x=tile.first-Ground::recoveryOffset;
  if(abs(x)>350)continue;
  for(int n=0;n<4;n++){
   int u=x*64,v=z*64,offset=n*16;
   auto&left=db.patch(u-1,v+offset);auto&right=db.patch(u,v+offset);
   auto&north=db.patch(u+offset,v-1);auto&south=db.patch(u+offset,v);
   for(int i=0;i<=16;i++){
    require(left.h[16+17*i]==right.h[17*i]&&north.h[16*17+i]==south.h[i],"crack in trail shoulder");
    if(i<=8)require(left.n[8+9*i]==right.n[9*i]&&north.n[72+i]==south.n[i],"normal seam at trail tile");
    count++;
   }
  }
 }
 require(count>1000000,"bench tiles missing");
 std::cout<<count<<" matching seam levels on both axes\n";
}
void walking(){
 int pieces=0,risers=0,treads=0,misses=0,joints=0,shortRuns=0;
 Mesh m;
 for(const auto&entry:nature::HillSteps::sources()){
  auto k=entry.first;
  nature::HillSteps steps;
  steps.load(k,2,[&](const nature::HillRun&run,const nature::HillFlight*flight){
   require(flight&&key(run.mid())==k&&dist(run.a,run.b)<9.02f,"bad stair owner");
   pieces++;m.clear();flight->draw(m,run);
   shortRuns+=dist(run.a,run.b)<1.25f;
   // The centre of a physical step is the easiest contact to hit.
   // Also verify every boundary where separate quads, runs or arms meet.
   int count=int(flight->steps.size());
   for(int i=0;i<=count;i++){
    auto p=mix(run.a,run.b,i?flight->steps[i-1].end:0.f);
    auto h=flight->support(p,-1e6f);
    require(h>db.ground(p)+.014f,"lost contact at a stair joint");
    joints++;
   }
   if(run.id==148900162&&dist(run.a,{4295.7f,0,4148.19f})<.1f){
    // Approaching from the nearly level Sir Cecil branch should yield a
    // landing and regular risers. Equal spacing used to make 28 mm lips.
    require(flight->steps.front().end*dist(run.a,run.b)>1.f,"no landing before hill");
    for(int i=1;i<count;i++){
     float rise=flight->steps[i].a.y-flight->steps[i-1].a.y;
     require(rise>.07f&&rise<.21f,"uneven first stair flight");
    }
   }
   for(auto&t:flight->steps){
    auto p=(t.a+t.b+t.c+t.d)*.25f;
    if(abs(flight->support(p,-1e6f)-t.a.y)>.002f)misses++;
    require(t.a.y==t.b.y&&t.c.y==t.a.y&&t.d.y==t.a.y,"tilted tread");
   }
   for(size_t i=0;i<m.v.size();i+=4){
    auto&a=m.v[i];auto&b=m.v[i+1];auto&d=m.v[i+3];
    int mat=a.color>>24;
    if(mat==HILL_TREAD||mat==STONE_TREAD||mat==PATH_EARTH||mat==PATH_GRAVEL||mat==PATH_TIMBER){
     require(a.emit<0&&abs(b.uv.x+a.emit)<.0001f&&a.uv.x==0&&min(a.uv.y,d.uv.y)==0,"missing tread profile");
     treads++;
    }else{
     require((mat==HILL_RISER||mat==STONE_RISER)&&a.uv.y<0&&d.uv.y==0&&b.uv.x>0,"invalid riser profile");
     risers++;
    }
   }
  });
 }
 std::cout<<pieces<<" stair runs, "<<treads<<" treads, "<<risers<<" risers, "<<misses<<" contact misses\n"
          <<joints<<" stair joints, including "<<shortRuns<<" short flights\n";
 require(joints==pieces+treads&&shortRuns>950,"incomplete stair joint coverage");
 require(pieces>17000&&treads>350000&&risers>treads*2&&misses==0,"stair support mismatch");
}
}
int main(){db.init();finishes();recovery();walking();seams();paths();}
