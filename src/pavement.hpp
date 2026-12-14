#pragma once
#include "base.hpp"

// Highways Department patches and Transport Department drawing geometry.
// The pack holds only 2D observations. The same 5 m terrain triangles used
// by pedestrians and traffic are sampled when building the local scene.
namespace streets {
enum Layer {Land=1, Crossing=2, Guidance=3, PaintLine=16, YellowBox=17, Fence=18,
            Planter=21, Channel=22, Arrow=32, Signal=33, Lamp=34, NamePlate=35,
            Drain=36, Tree=37, LaneFinish=38};
struct Shape{
 int layer=0,type=0;
 vector<vec3> p;
 vector<u16> ends;
 float phase=0;
 int finish=0;
};
struct Mark{
 vec3 p;
 int layer=0,type=0;
 float angle=0,spread=0,radius=0;
 u32 id=0;
 int species=0;
 string name;
};
inline const Pack& survey(){
 static Pack input;
 if(input.file.empty())input.open("streetscape");
 return input;
}
constexpr float roadway=.068f;
inline bool raised(int k){return k>=3&&k<=7;}
inline float top(int k){
 if(k==7)return .224f;
 if(raised(k))return .179f;
 if(k==8||k==9)return .085f;
 return k?roadway:0.f;
}
struct Map{
 static constexpr int grid=512;
 static constexpr float scale=grid/T;
 vec3 origin{};
 vector<u8> surface;
 vector<Shape> paths;
 vector<Mark> marks;
 array<int,40> counts{};
 // Even/odd scan lines include courtyards and refuge island holes. Keep
 // this small support map independent of visibility or the render LOD.
 void fill(const Shape&f){
  if(surface.empty())surface.resize(grid*grid);
  array<vector<float>,grid> rows;
  int start=0,lo=grid,hi=0;
  for(int end:f.ends){
   int j=end-1;
   for(int i=start;i<end;j=i++){
    vec2 a=flat(f.p[j]-origin)*scale,b=flat(f.p[i]-origin)*scale;
    if(a.y>b.y)std::swap(a,b);
    int l=clamp(int(ceil(a.y-.5f)),0,grid),h=clamp(int(ceil(b.y-.5f)),0,grid);
    lo=min(l,lo);hi=max(h,hi);
    for(int y=l;y<h;y++)rows[y].push_back(a.x+(b.x-a.x)*((y+.5f-a.y)/(b.y-a.y)));
   }
   start=end;
  }
  for(int y=lo;y<hi;y++){
   auto&row=rows[y];std::sort(row.begin(),row.end());
   for(size_t j=1;j<row.size();j+=2){
    int l=clamp(int(ceil(row[j-1]-.5f)),0,grid),h=clamp(int(ceil(row[j]-.5f)),0,grid);
    for(int i=l;i<h;i++){
     u8& cell=surface[y*grid+i];
     if(!raised(cell)||raised(f.type))cell=u8(f.type);
    }
   }
  }
 }
 int atPoint(vec3 p)const{
  if(surface.empty())return 0;
  auto d=flat(p-origin)*scale;
  if(d.x<0||d.y<0||d.x>=grid||d.y>=grid)return 0;
  return surface[int(d.y)*grid+int(d.x)];
 }
 // Only keep the small coverage masks needed by estimated road
 // fragments crossing a tile edge. This query does not load a City tile.
 int atWorld(vec3 p)const{
  auto k=key(p);
  if(k==key(origin))return atPoint(p);
  return coverage(p);
 }
 static int coverage(vec3 p){
  auto k=key(p);
  if(std::getenv("HARBOUR_NO_SURVEY"))return 0;
  static map<Key,Map> nearby;
  if(auto it=nearby.find(k);it!=nearby.end())return it->second.atPoint(p);
  if(nearby.size()>=12)nearby.clear();
  auto&next=nearby[k];next.load(k,false,true);
  next.discardVectors();
  return next.atPoint(p);
 }
 bool nearLayer(vec3 p,int layer,float radius)const{
  if(!counts[layer])return false;
  if(layer>=32){
   for(auto&m:marks)if(m.layer==layer&&dist(m.p,p)<radius)return true;
  }else{
   for(auto&f:paths)if(f.layer==layer)for(auto q:f.p)if(dist(p,q)<radius)return true;
  }
  return false;
 }
 enum class Part {All,Marks,Land,Boundary,Vectors};
 void load(Key k,bool marksOnly=false,bool landOnly=false){
  load(k,marksOnly?Part::Marks:landOnly?Part::Land:Part::All);
 }
 void load(Key k,Part part){
  bool marksOnly=part==Part::Marks;
  bool landOnly=part==Part::Land||part==Part::Boundary;
  origin=corner(k);
  string buf=survey().decode(k);Reader data(buf);
  while(data.more()){
   int layer=data.get<u8>(),type=data.get<u8>();
   if(layer<1||layer>=int(counts.size()))throw std::runtime_error("Bad street layer");
   if(landOnly&&layer!=Land)break; // Land records are packed first.
   counts[layer]++;
   if(layer<32){
    if(marksOnly){
     size_t skip=size_t(data.get<u16>())*4+(layer==PaintLine?2:0);
     if(skip>size_t(data.end-data.cur))throw std::runtime_error("Truncated street vectors");
     data.cur+=skip;continue;
    }
    auto&f=paths.emplace_back();
    f.layer=layer;f.type=type;
    int count=data.get<u16>();
    if(layer==PaintLine)f.phase=data.get<u16>()*.02f;
    if(layer==Channel)f.phase=(type-1)*.002f;
    f.p.reserve(count);
    for(int j=0;j<count;j++){
     int x=data.get<u16>(),z=data.get<u16>();
     f.p.push_back(origin+vec3((x&32767)*.02f,0,z*.02f));
     if(x&32768)f.ends.push_back(j+1);
    }
    if(layer==Land&&part!=Part::Boundary&&part!=Part::Vectors)fill(f);
   }else if(layer==LaneFinish){
    // Optional side/back lane surface and orientation. Older packs use
    // the same Land class, elevation and footprint but omit the finish.
    size_t i=data.get<u16>();int angle=data.get<u16>();
    if(marksOnly)continue;
    if(i>=paths.size()||paths[i].layer!=Land||paths[i].type!=10||angle>=7200)
     throw std::runtime_error("Invalid lane finish");
    paths[i].finish=type;paths[i].phase=angle*(PI/7200);
   }else{
    auto&m=marks.emplace_back();
    int x=data.get<u16>(),z=data.get<u16>();
    m.p=origin+vec3(x*.02f,0,z*.02f);m.layer=layer;m.type=type;
    m.id=hash32((x+(z<<14))^hash32(u32(k.first)*719u+u32(k.second)))+layer;
    if(layer==NamePlate){m.angle=type*(2*PI/256);m.name=data.str();}
    if(layer==Signal||layer==Arrow)m.angle=-data.get<u16>()*(2*PI/65536);
    if(layer==Tree){
     m.spread=data.get<u8>()*.25f;m.radius=data.get<u8>()*.003f;m.species=data.get<u8>();
    }
   }
  }
 }
 void discardVectors(){vector<Shape>().swap(paths);vector<Mark>().swap(marks);}
};
}
