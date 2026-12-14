// Offline bus lane fitting. Input from tools/surface_transit.py is a
// sequence of (kind, point count, xyz coordinates) in metres. Only adjusted
// positions go to stdout. No renderer or GL context is required.
#include "driving_world.hpp"
#include "surface_models.hpp"

namespace {
using namespace driving_detail;
constexpr int span=16,slopes=2,width=2*span+1;
constexpr float pitch=.2f;
struct Choice {float cost=1e20f;int previous=0;};
using Row=array<array<Choice,2*slopes+1>,width>;

// OSM centrelines give the route and direction, while the independent
// street survey gives the actual space between the painted lane edges.
// Intersect a cross section only with longitudinal markings. A stop bar
// or the paint on a lane crossing the route must not deflect the bus.
struct LaneLines {
 struct Edge {vec3 a,b;};
 map<Key,vector<Edge>> cache;
 vector<float> at(vec3 p,vec3 d){
  vector<float> lines;
  auto low=key(p-(X+Z)*5.f),high=key(p+(X+Z)*5.f);
  for(int x=low.first;x<=high.first;x++)for(int z=low.second;z<=high.second;z++){
   auto [it,load]=cache.try_emplace(Key(x,z));
   if(load){
    streets::Map sector;sector.load(it->first);
    for(auto&f:sector.paths)if(f.layer==streets::PaintLine){
     int k=f.type;
     if(!(k<=3||(k>=35&&k<=37)||k==40||k==41||(k>=101&&k<=107)))continue;
     for(size_t j=1;j<f.p.size();j++)it->second.push_back({f.p[j-1],f.p[j]});
    }
   }
   for(auto&e:it->second){
    vec3 u=e.b-e.a;
    float l=dot(u,d);
    if(abs(l)<.01f||sq(l)<.89f*len2(u))continue;
    float t=dot(p-e.a,d)/l;
    if(t<0||t>=1)continue;
    float side=dot(mix(e.a,e.b,t)-p,out(d));
    if(abs(side)<5.f)lines.push_back(side);
   }
  }
  return lines;
 }
};

struct Fitter {
 Streets world;
 LaneLines paint;
 Body hull;
 vector<vec3> path,direction;
 int count;

 // The lane survey is planar. Snap each sample to its actual carriageway,
 // retaining a higher deck only if the column above the street contains it.
 bool seat(vec3&q,vec3 d)const{
  // The route seed already follows the packed deck. Select it before
  // the lateral crossfall exceeds the ground-to-ramp step tolerance.
  bool high=q.y-world.ground(q)>.21f;
  auto floor=world.support(q,d,high,.69f);
  q.y=floor.valid?floor.height:world.ground(q);
  return floor.valid&&floor.deck;
 }
 float penalty(vec3 q,vec3 d,float offset,bool deck)const{
  float cost=offset*offset;
  if(!deck){
   int type=world.material(q);
   if(streets::raised(type))cost+=19;
   if(world.occupied(q,hull.height))cost+=8000;
  }
  auto hit=world.contact(q,d,.22f,false,deck,hull);
  if(hit.depth>0)cost+=.05f+68.f*hit.depth+5400.f*sq(hit.depth);
  return cost;
 }
 // The driver's axis spans several samples. The tail can swing into a
 // railing between two individually clear centre points. Measure the same
 // chord as Route::dir and refine the corresponding short stretch as a
 // whole. A tapered displacement preserves its ties to the rest of the road.
 vec3 along(int i,float delta)const{
  int step=delta<0?-1:1;
  float remaining=abs(delta);
  while(i+step>=0&&i+step<count){
   auto a=path[i],b=path[i+step];float span=dist(a,b);
   if(remaining<span)return mix(a,b,remaining/span);
   remaining-=span;i+=step;
  }
  return path[i];
 }
 float clearance(int index,float chord,float margin)const{
  float loss=0;
  for(int j=0;j<4;j++){
   float t=dist(path[index],path[index+1])*(j*.25f);
   auto q=along(index,t);
   auto d=unit(horiz(along(index,t+chord)-along(index,t-chord)));
   auto hit=world.contact(q,d,margin,false,q.y>db.ground(q)+.31f,hull);
   loss+=sq(hit.depth);
  }
  return loss;
 }
 void refine(float chord){
  for(int pass=0;pass<3;pass++){
   int changes=0;
   for(int i=0;i<count-1;i++){
    world.collect(path[i],39);
    if(clearance(i,chord,.055f)<.00001f)continue;
    int lo=max(i-14,0),hi=min(i+15,count-1);
    auto score=[&](){
     float sum=0;
     for(int j=lo;j<hi;j++){
      float step=dist(path[j],path[j+1]);
      if(step<.24f||step>3.32f)return 1e6f;
      sum+=clearance(j,chord,.093f);
     }
     return sum;
    };
    float best=score();
    vector<vec3> base(path.begin()+lo,path.begin()+hi+1);
    auto shift=[&](int centre,vec3 amount){
     for(int j=lo;j<=hi;j++){
      float t=clamp(abs(j-centre)/8.f,0.f,1.f);
      path[j]=base[j-lo]+amount*(1.f-smoothstep(0.f,1.f,t));
     }
    };
    int at=i;vec3 change{};
    for(int pivot:{i,i-3,i+3}){
     auto side=out(direction[clamp(pivot,0,count-1)]);
     for(float amount:{.083f,.168f,.32f,.58f,.92f,1.33f,1.85f}){
      if(.002f*sq(amount)>=best)break;
      for(float sign:{-1.f,1.f}){
       auto step=side*(amount*sign);
       shift(pivot,step);
       float loss=score()+.002f*sq(amount);
       if(loss<best){best=loss;at=pivot;change=step;}
      }
     }
    }
    shift(at,change);
    if(len2(change)>0){
     changes++;
     for(int j=lo;j<=hi;j++)seat(path[j],direction[j]);
    }
   }
   if(!changes)break;
  }
 }
 void fit(surface::Kind kind){
  auto size=surface::dimensions(kind);
  hull={size.halfLength+.094f,size.halfWidth+.018f,size.height};
  int ahead=kind==surface::Kind::Minibus?1:2;
  direction.resize(count);
  vector<bool> affected(count);
  vector<vector<float>> lines(count);
  for(int i=0;i<count;i++){
   auto&d=direction[i];
   d=unit(horiz(path[min(count-1,i+ahead)]-path[max(0,i-ahead)]));
   auto&q=path[i];
   world.collect(q,22);
   bool deck=seat(q,d);
   if(!deck){
    lines[i]=paint.at(q,d);
    for(float side:lines[i])if(abs(side)<hull.halfWidth+.2f){
     std::fill(affected.begin()+max(0,i-10),affected.begin()+min(count,i+11),true);
     break;
    }
   }
   if(world.contact(q,d,.34f,false,deck,hull).depth>0||world.occupied(q,hull.height))
    std::fill(affected.begin()+max(0,i-15),affected.begin()+min(count,i+16),true);
  }
  // Optimise lateral position and change of heading together. Penalising
  // the change in slope carries the turn up to a tight corner smoothly
  // instead of jumping to the next empty slot beside a post.
  vector<Row> table(count);
  for(int i=0;i<count;i++){
   if(affected[i])world.collect(path[i],22);
   auto d=direction[i],r=out(d);
   float step=i?dist(path[i],path[i-1]):1.6f;
   for(int j=0;j<width;j++){
    if(!affected[i]&&j!=span)continue;
    float offset=(j-span)*pitch;
    auto q=path[i]+r*offset;
    bool deck=affected[i]&&seat(q,d);
    float stripe=0;
    for(float side:lines[i])stripe=max(stripe,hull.halfWidth+.27f-abs(side-offset));
    // Let a route cross a line to change lanes or clear an obstacle,
    // but do not spend a whole block straddling a white divider.
    float marking=12.f*sq(stripe);
    for(int k=-slopes;k<=slopes;k++){
     if((!i||!affected[i])&&k)continue;
     int from=j-k;
     if(from<0||from>=width)continue;
     Choice&best=table[i][j][k+slopes];
     if(!i)best.cost=0;
     else for(int old=-slopes;old<=slopes;old++){
      float cost=table[i-1][from][old+slopes].cost+17.f*k*k+23.f*sq(k-old);
      if(cost<best.cost)best={cost,old};
     }
     if(affected[i])best.cost+=marking+penalty(q,unit(d*step+r*(pitch*k)),offset,deck);
    }
   }
  }
  int j=span,k=0;float best=1e20f;
  for(int at=0;at<width;at++)for(int s=-slopes;s<=slopes;s++){
   float cost=table.back()[at][s+slopes].cost;
   if(cost<best){best=cost;j=at;k=s;}
  }
  vector<float> offsets(count);
  for(int i=count-1;i>=0;i--){
   offsets[i]=(j-span)*pitch;
   int prev=table[i][j][k+slopes].previous;
   j-=k;k=prev;
  }
  auto original=path;
  for(int i=0;i<count;i++){
   // Small final blur removes the 20 cm grid from steering and camera yaw.
   int taps[]={1,6,15,20,15,6,1};
   float delta=0;
   for(int l=-3;l<=3;l++)delta+=taps[l+3]*offsets[clamp(i+l,0,count-1)]/64.f;
   if(abs(delta)<.002f)continue;
   auto r=out(direction[i]);
   auto q=original[i]+r*delta;
   // At the inside of a hairpin a parallel curve can fold up.
   // Preserve the ordering of consecutive survey points.
   if(i&&dot(direction[i],q-path[i-1])<.47f)q=original[i]+r*(delta*.5f);
   world.collect(q,22);seat(q,direction[i]);path[i]=q;
  }
  refine(kind==surface::Kind::Minibus?2.f:3.2f);
 }
};
}
int main(){
 db.init();
 Fitter fit;
 int kind=0;
 while(std::cin.read(reinterpret_cast<char*>(&kind),4)){
  if(kind<2||kind>3||!std::cin.read(reinterpret_cast<char*>(&fit.count),4)||fit.count<3||fit.count>65535)return 2;
  fit.path.resize(fit.count);
  if(!std::cin.read(reinterpret_cast<char*>(fit.path.data()),12*fit.count))return 2;
  fit.fit(surface::Kind(kind));
  std::cout.write(reinterpret_cast<const char*>(fit.path.data()),12*fit.count);
 }
 return std::cin.eof()?0:2;
}
