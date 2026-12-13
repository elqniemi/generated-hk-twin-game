#include "rail.hpp"
#include <iomanip>

// CPU-only network regression. Intervals below are conservative occupations
// of track centreline segments by a full consist, including the end cars.
// Check periodic phase differences, so even two patterns with different
// headways are compared over every repeat, including negative run numbers.
namespace {
int errors=0;
void check(bool ok,const string&what){
 if(!ok){if(errors<35)std::cerr<<what<<"\n";errors++;}
}
string name(const Service&s){return s.branch+" "+s.direction;}
float area(vec3 a,vec3 b,vec3 c){return dot(out(b-a),c-a);}
float gap(vec3 a,vec3 b,vec3 c,vec3 d){
 if(area(a,b,c)*area(a,b,d)<0&&area(c,d,a)*area(c,d,b)<0)return 0;
 return min(min(dist(a,foot(a,c,d)),dist(b,foot(b,c,d))),
            min(dist(c,foot(c,a,b)),dist(d,foot(d,a,b))));
}
// First time reaching an arc coordinate, or last time before passing it.
// Invert the production state function independently of its motion table.
float crossing(const Service&s,float coord,bool last){
 float a=0,b=s.total;
 for(int k=0;k<23;k++){
  float t=(a+b)*.5f;
  auto tr=s.state(s.offset+t,0);
  if(tr.line>=0&&(tr.s<coord||(last&&tr.s==coord)))a=t;
  else b=t;
 }
 return (a+b)*.5f+s.offset;
}
struct Occupied{
 int line;
 vec3 a,b;
 float start,end;
};
using OccupancyGrid=map<Key,vector<Occupied>>;
Key cellOf(vec3 p){return {int(floor(p.x/16)),int(floor(p.z/16))};}

// Timetable separation alone cannot fix a wall, girder or track running
// through another coach. Probe the actual rendered mesh along the centre
// and both sides of each nearby occupied track, including other services.
// Passage tests boxes and opaque triangles at 0.72 m and 1.62 m.
void structures(Railway&rail,const OccupancyGrid&grid){
 Mesh mesh;
 int meshes=0,probes=0,blocked=0,aliases=0,joints=0;
 float jointGap=0;
 for(auto&s:rail.services)for(int j=1;j<int(s.path.size());j++){
  auto&a=s.path[j-1];auto&b=s.path[j];
  if(j>1&&a.has(RailSample::Shared)!=s.path[j-2].has(RailSample::Shared)){
   float nearest=1e6f;
   auto [i,k]=key(a.p);
   auto axis=unit(b.p-s.path[j-2].p);
   for(int x=i-1;x<=i+1;x++)for(int z=k-1;z<=k+1;z++){
    auto near=rail.sections.find({x,z});if(near==rail.sections.end())continue;
    for(auto [line,t]:near->second){
     if(line>=s.id)continue;
     auto&path=rail.services[line].path;
     auto p=path[t-1].p,q=path[t].p;
     if(abs(dot(axis,unit(q-p)))<.999f)continue;
     nearest=min(nearest,distance(a.p,foot(a.p,p,q)));
    }
   }
   check(nearest<.005f,name(s)+" disconnected branch at "+to_string(a.s)+" m");
   jointGap=max(jointGap,nearest);joints++;
  }
  mesh.clear();
  rail.railbed(mesh,s,j,true);
  if(a.has(RailSample::Shared)){
   check(mesh.v.empty()&&mesh.boxes.empty(),name(s)+" duplicate rail mesh");
   aliases++;
   continue;
  }
  meshes++;
  check(!mesh.v.empty()&&!mesh.idx.empty(),name(s)+" missing track");
  auto c=(a.p+b.p)*.5f;
  auto cell=cellOf(c);
  for(int x=-1;x<=1;x++)for(int z=-1;z<=1;z++){
   auto it=grid.find({cell.first+x,cell.second+z});if(it==grid.end())continue;
   for(auto&other:it->second){
    auto p=other.a,q=other.b,d=(p+q)*.5f;
    if(dist(c,d)>10.6f||d.y-c.y>5.f)continue;
    auto r=out(unit(horiz(q-p)));
    for(float side:{0.f,1.455f,-1.455f}){
     probes++;
     if(!fitout::Passage(p+r*side,q+r*side).obstructed(mesh))continue;
     if(blocked<5)std::cerr<<name(s)<<" mesh at "<<a.s<<" m across "<<name(rail.services[other.line])
                           <<" near "<<db.stations[db.nearest(c)].code<<"\n";
     blocked++;
     break;
    }
   }
  }
 }
 std::cout<<meshes<<" track meshes, "<<aliases<<" shared intervals, "<<probes
          <<" mesh probes, "<<blocked<<" obstructions\n"
          <<joints<<" shared track joins, maximum gap "<<jointGap<<" m\n";
 check(aliases>20000&&meshes>60000&&probes>1000000&&!blocked,"Rail structure regression");
 check(joints>=28,"Missing branch connections");
}
void clearance(Railway&rail){
 OccupancyGrid grid;
 map<Key,float> margins;
 int compared=0,conflicts=0;
 for(auto&s:rail.services){
  float tail=11+22*(s.cars/2),nose=22*s.cars-tail;
  for(size_t j=1;j<s.path.size();j++){
   auto&a=s.path[j-1];auto&b=s.path[j];
   if(b.s<s.stops.front().s-tail||a.s>s.stops.back().s+nose)continue;
   Occupied track{s.id,a.p,b.p,crossing(s,a.s-nose-.5f,false),crossing(s,b.s+tail+.5f,true)};
   auto c=(a.p+b.p)*.5f;
   auto cell=cellOf(c);
   for(int x=-1;x<=1;x++)for(int z=-1;z<=1;z++){
    auto it=grid.find({cell.first+x,cell.second+z});if(it==grid.end())continue;
    for(auto&other:it->second){
     if(s.id==other.line)continue;
     auto d=(other.a+other.b)*.5f;
     if(abs(c.y-d.y)>4.25f||dist(c,d)>10.5f||gap(a.p,b.p,other.a,other.b)>3.47f)continue;
     auto&u=rail.services[other.line];
     float cycle=std::gcd(int(s.period),int(u.period));
     float lo=track.start-other.end,hi=track.end-other.start;
     float next=ceil(lo/cycle)*cycle;
     float margin=min(next-hi,lo-(next-cycle));
     compared++;
     if(margin<=0){
      if(conflicts<4)std::cerr<<name(s)<<" near "<<db.stations[db.nearest(c)].code<<" at "<<a.s<<" m / "<<name(u)
                             <<" distance "<<gap(a.p,b.p,other.a,other.b)<<" height difference "<<c.y-d.y<<"\n";
      conflicts++;
     }
     Key pair={u.id,s.id};
     auto result=margins.emplace(pair,margin);
     result.first->second=min(result.first->second,margin);
    }
   }
   grid[cell].push_back(track);
   check(track.end-track.start<s.period-1,name(s)+" insufficient headway");
  }
 }
 float smallest=1e6;
 for(auto&[pair,value]:margins){
  auto&a=rail.services[pair.first];auto&b=rail.services[pair.second];
  check(value>1.f,name(a)+" / "+name(b)+" overlap or insufficient clearance, margin "+to_string(value)+" s");
  smallest=min(smallest,value);
 }
 std::cout<<margins.size()<<" nearby service pairs, "<<compared<<" segment comparisons, "<<conflicts
          <<" periodic conflicts, smallest time margin "<<smallest<<" s\n";
 check(compared>20000,"Expected shared track inspections");
 // A phase translation is safe only when the relative offsets on all
 // shared sections stay fixed modulo the two services' common cycle.
 u32 saved=seed;
 vector<float> base;
 for(auto&s:rail.services)base.push_back(s.offset);
 for(u32 n=0;n<64;n++){
  seed=hash32(n);rail.dispatch();
  for(auto&entry:margins){
   auto [i,j]=entry.first;
   auto&a=rail.services[i];auto&b=rail.services[j];
   float cycle=float(std::gcd(int(a.period),int(b.period)));
   float delta=(a.offset-base[i])-(b.offset-base[j]);
   check(abs(std::remainder(delta,cycle))<.002f,name(a)+" / "+name(b)+" dispatch changes separation");
  }
 }
 seed=saved;rail.dispatch();
 structures(rail,grid);
}
void geometry(Railway&rail){
 int stops=0,sections=0,tiny=0,offLevel=0,walls=0,missed=0,glazing=0,backs=0;
 int doors=0,onFloor=0,wrongSide=0;
 float worstGrade=0,bend=0,shortestTail=1e6f,clearance=1e6f,portalDelta=0;
 int approachPoses=0,approachConflicts=0;
 float approachGap=1e6f;
 for(auto&svc:rail.services){
  check(svc.period==floor(svc.period),name(svc)+" fractional phase cycle");
  float tail=11+22*(svc.cars/2),nose=22*svc.cars-tail;
  shortestTail=min(shortestTail,min(svc.stops.front().s-tail,svc.path.back().s-svc.stops.back().s-nose));
  for(size_t j=1;j<svc.path.size();j++){
   auto&a=svc.path[j-1];auto&b=svc.path[j];float ds=b.s-a.s;
   check(ds>0&&abs(ds-distance(a.p,b.p))<.012f,name(svc)+" invalid arc length");
   if(ds<2)tiny++;
   worstGrade=max(worstGrade,abs(b.p.y-a.p.y)/ds);
   if(a.s>11&&a.s+11<svc.path.back().s){
    auto pose=coaches::Pose(svc,a.s);
    bend=max(bend,dist(pose.p,a.p));
   }
   sections++;
  }
  for(size_t i=0;i<svc.stops.size();i++){
   auto&s=svc.stops[i];stops++;
   auto code=db.stations[s.station].code;
   string label=name(svc)+" "+code+" "+s.number;
   auto tr=svc.state(svc.offset+s.arrive+4.f,0);
   check(tr.stop==int(i)&&tr.open==1.f&&tr.speed==0,label+" dwell");
   auto q=svc.pos(s.s),to=s.pad-q;
   check(abs(length(to)-2.97f)<.015f&&dot(to,svc.right(s.s))*tr.side>2.965f,label+" platform alignment");
   check(!svc.inTunnel(s.s),label+" closed bore across doors");
   auto&point=svc.path[svc.segment(s.s)];
   check(point.has(RailSample::Platform)&&point.has(tr.side>0?RailSample::OpenRight:RailSample::OpenLeft),
         label+" wrong side of station box open");
   auto pose=coaches::Pose(svc,s.s);
   auto door=pose.p+pose.right*tr.side*1.72f;
   portalDelta=max(portalDelta,distance(door,q+unit(to)*1.72f));
   auto&ref=rail.departures[s.station];
   check(std::count_if(ref.begin(),ref.end(),[&](auto v){return v.line==svc.id&&v.index==int(i);})==1,label+" missing alias");
   if(i+1<svc.stops.size()){
    rail.meet({svc.id,int(i)},-4);
    auto pick=rail.closest(s.station,s.pad);
    if(pick.line!=svc.id||pick.index!=int(i))missed++;
   }
   Metro station;station.load(s.station,false);
   bool blocked=false,glass=false,back=false;
   for(int car=0;car<svc.cars;car++){
    float center=rail.carS(svc,tr,car);
    check(center>=11&&center+11<=svc.path.back().s,label+" clipped terminal car");
    // Sample all five door axes, not just the middle car. An island's
    // two boarding amenities can be offset by almost a full car length.
    if(i+1<svc.stops.size()){
     coaches::Pose frame(svc,center);
     for(int j=-2;j<=2;j++){
      doors++;
      auto p=frame.p+frame.axis*(j*4.32f)+frame.right*(2.97f*tr.side);
      if(!station.support(p))continue;
      onFloor++;
      auto chosen=rail.closest(s.station,p);
      if(chosen.line!=svc.id||chosen.index!=int(i)||s.platformDistance(p)>.01f)wrongSide++;
     }
    }
    auto a=svc.pos(center-11),b=svc.pos(center+11);
    if(max(abs(a.y-s.pad.y),abs(b.y-s.pad.y))>.01f)offLevel++;
    for(auto&wall:station.data){
     if(wall.k!=8||abs(wall.p[0].y-s.pad.y)>.2f)continue;
     auto c=wall.p[0],d=wall.p[1];
     float g=gap(a,b,c,d);
     clearance=min(clearance,g);
     if(wall.sub!=1){if(g<1.38f)blocked=true;continue;}
     if(g<1.53f)glass=true;
     if(wall.b>=0&&dist(c,d)>.8f){
      vec3 offset=out(unit(d-c))*4.56f;
      if(gap(a,b,c+offset,d+offset)<1.53f)back=true;
     }
    }
   }
   if(blocked){walls++;std::cerr<<label<<" closed wall in coach envelope\n";}
   if(glass){glazing++;std::cerr<<label<<" screen in coach envelope\n";}
   if(back){backs++;std::cerr<<label<<" backdrop in coach envelope\n";}
   // The end vehicles do not stay on their dwell chords while a train
   // enters or leaves. Sample every metre, including intermediate phases
   // of the four-metre sweep used by the streaming station fitter.
   int from=i?-215:-22*(svc.cars/2);
   int toOffset=i+1<svc.stops.size()?215:22*(svc.cars-svc.cars/2-1);
   float nearest=1e6;
   for(int offset=from;offset<=toOffset;offset++){
    auto a=svc.pos(s.s+offset-11),b=svc.pos(s.s+offset+11);
    if(abs(.5f*(a.y+b.y)-s.pad.y)>2.7f)continue;
    approachPoses++;
    for(auto wall:station.walls){
     auto c=wall->p[0],d=wall->p[1];
     if(abs(c.y-s.pad.y)>.2f||dist(a,foot(a,c,d))>31)continue;
     nearest=min(nearest,gap(a,b,c,d));
     if(wall->sub==1&&wall->b>=0&&dist(c,d)>.8f){
      vec3 shift=out(unit(d-c))*4.56f;
      nearest=min(nearest,gap(a,b,c+shift,d+shift));
     }
    }
   }
   approachGap=min(approachGap,nearest);
   if(nearest<1.53f){
    approachConflicts++;
    std::cerr<<label<<" moving coach clearance "<<nearest<<" m\n";
   }
   if(code=="UNI"||code=="AIR"||(code=="TSY"&&svc.line=="AEL"))
    check(s.number==(svc.direction=="DT"?"2":"1"),label+" incorrect direction");
   if(code=="TAP")check(s.number==(svc.direction=="DT"?"4":"1"),label+" wrong through road");
   if(code=="NAC"&&svc.line=="TCL")check(s.number==(svc.direction=="DT"?"4":"3"),label+" wrong island");
   if(code=="POA"||code=="AWE")check(s.number=="1",label+" missing terminus reference");
   if(code=="AIR")check(abs(s.pad.y-(svc.direction=="DT"?12.15f:16.95f))<.01f,label+" airport floor");
   if(code=="TSY")check(abs(s.pad.y-(svc.direction=="DT"?20.f:27.77f))<.01f,label+" Tsing Yi floor");
   if(i+1==svc.stops.size())continue;
   auto&next=svc.stops[i+1];
   float last=s.s,speed=0;
   for(float t=s.depart+.125f;t<next.arrive;t+=.125f){
    Train v=svc.state(svc.offset+t,0);
    check(v.stop<0&&v.next==int(i+1)&&v.open==0&&v.speed>=-.001f&&v.speed<32.01f&&
          v.s>=last-.005f&&v.s<=next.s+.005f&&abs(v.speed-speed)<.142f,label+" discontinuous motion");
    last=v.s;speed=v.speed;
   }
  }
 }
 std::cout<<sections<<" intervals, "<<tiny<<" short, peak grade "<<100*worstGrade
          <<"%, max coach chord displacement "<<bend<<" m\n"
          <<stops<<" stops, "<<offLevel<<" off-level coaches, "<<walls
          <<" closed-wall stops, "<<missed<<" unselected open branches\n"
          <<glazing<<" screen and "<<backs<<" backing conflicts, minimum axis clearance "<<clearance
          <<" m, maximum centre door offset "<<portalDelta<<" m, minimum terminal tail "<<shortestTail<<" m\n"
          <<approachPoses<<" approach poses, "<<approachConflicts<<" conflicting stops, minimum axis clearance "
          <<approachGap<<" m\n"
          <<doors<<" departure door axes, "<<onFloor<<" on a mapped floor, "<<wrongSide<<" wrong services\n";
 check(stops==304&&rail.services.size()==26&&rail.departures.size()==98,"Incomplete service coverage");
 check(!offLevel&&!tiny&&worstGrade<.04f&&bend<.63f,"Track envelope regression");
 check(!missed,"Unselected open branches");
 check(doors==11260&&onFloor>=10891&&!wrongSide,"Walk-up service at outer doors regressed");
 check(!walls,"Train intersects a closed station wall");
 check(!glazing&&!backs&&clearance>1.53f,"Coach clearance regression");
 check(!approachConflicts&&approachPoses>100000,"Coach clearance on the approach regressed");
 check(portalDelta<.01f&&shortestTail>22.f,"Door or end stop alignment regression");
}
// Exercise the exact horizontal dot products and vertical bounds used by
// both world shaders for discarding exterior fill. Test through bends and
// grades, with the player in the first, central and last coach.
void carClearance(Railway&rail){
 vector<RectHole> cuts;
 rail.carClearance(cuts);
 check(cuts.empty(),"Rail masks must be absent while walking");
 int poses=0,corners=0,misses=0;
 for(auto&line:rail.services){
  rail.riding=line.id;
  for(int j=line.stops.front().point;j<=line.stops.back().point;j+=7){
   rail.onboard.s=line.path[j].s;
   rail.currentCar=(j%3==0)?0:(j%3==1)?line.cars/2:line.cars-1;
   cuts.clear();rail.carClearance(cuts);poses++;
   int first=max(0,rail.currentCar-2),last=min(line.cars-1,rail.currentCar+2);
   check(int(cuts.size())==last-first+1&&cuts.size()<=5,name(line)+" excessive exterior masks");
   for(int car=first;car<=last;car++){
    const auto&cut=cuts.at(car-first);
    coaches::Pose pose(line,rail.carS(line,rail.onboard,car));
    for(float side:{-1.56f,1.56f})for(float dx:{-10.95f,10.95f})for(float up:{0.f,2.52f}){
     vec3 q=pose.p+pose.axis*dx+pose.right*side+pose.up*up;
     auto offset=q-cut.center;
     corners++;
     if(abs(dot(offset,cut.r))>=cut.hw||abs(dot(offset,out(cut.r)))>=cut.hd||
        q.y<=cut.lo||q.y>=cut.hi)misses++;
    }
   }
  }
 }
 rail.riding=-1;
 std::cout<<poses<<" exterior clearance poses, "<<corners<<" interior corners, "<<misses<<" outside masks\n";
 check(poses>14000&&!misses,"Exterior fill reaches a passenger compartment");
}
void replay(Railway&rail){
 auto phases=[](const Railway&r){vector<float> p;for(auto&s:r.services)p.push_back(s.offset);return p;};
 auto first=phases(rail);
 u32 saved=seed;
 auto&svc=rail.services.at(2);
 rail.meet({svc.id,3},-36.f);
 auto tr=svc.state(rail.clock,0);
 rail.board(tr);
 seed^=0x9efe132du;rail.tick(0);
 check(first!=phases(rail),"Seed does not affect service phases");
 check(rail.onboard==tr&&abs(rail.onboard.s-tr.s)<.01f,"Changing seed displaced an occupied car");
 seed=saved;rail.tick(0);
 check(first==phases(rail),"Seed did not restore service phases");
 rail.riding=-1;
 rail.clock=86400;
 for(int i=0;i<120*1800;i++)rail.tick(1.f/120);
 check(abs(rail.clock-88200.)<.001,"Rail clock drift after a long fixed-step session");
 auto count=rail.sections.size();
 rail.load();
 check(first==phases(rail)&&rail.sections.size()==count&&rail.services.size()==26,"Non-reproducible service reload");
 for(auto&s:rail.services){
  auto same=[&](int run){
   auto a=s.state(double(s.offset)+44.,0);
   auto b=s.state(double(s.offset)+double(run)*s.period+44.,run);
   check(a.s==b.s&&a.speed==b.speed&&a.next==b.next&&b.run==run,name(s)+" repeat mismatch");
  };
  same(-1327);same(8746);
 }
}
}
int main(){
 db.init();
 Railway rail;rail.load();
 std::cout<<std::fixed<<std::setprecision(3);
 geometry(rail);clearance(rail);carClearance(rail);replay(rail);
 std::cout<<errors<<" errors\n";
 return errors!=0;
}
