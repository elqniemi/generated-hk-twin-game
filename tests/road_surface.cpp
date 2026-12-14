#include "city.hpp"

namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}

// Measure a grade jump as the difference between the slopes immediately
// before and after the same point. A steep straight incline scores zero.
struct Kinks{
 int samples=0,large=0;
 double total=0;
 float peak=0;
 void add(float change){
  samples++;large+=abs(change)>.1f;peak=max(peak,abs(change));total+=sq(change);
 }
 double rms()const{return std::sqrt(total/samples);}
};
void slopeSurvey(){
 Kinks raw,fit,rawSide,fitSide;
 for(auto&[tile,dir]:db.streets.index)for(auto&f:highways::load(tile)){
  if(f.k!=2||f.sub>6||(f.flags&96))continue;
  for(size_t j=1;j<f.p.size();j++){
   auto a=f.p[j-1],b=f.p[j];float length=dist(a,b);if(length<.7f)continue;
   int count=int(ceil(length));float step=length/count;
   vec3 side=out(unit(horiz(b-a)))*1.65f;
   float before=db.measured(a),after=db.ground(a),last=0,slope=0;
   for(int i=1;i<=count;i++){
    auto p=mix(a,b,float(i)/count);float old=db.measured(p),h=db.ground(p);
    auto previous=(old-before)/step,current=(h-after)/step;
    if(i>1){raw.add(previous-last);fit.add(current-slope);}
    if(i%3==0){
     rawSide.add((db.measured(p+side)+db.measured(p-side)-2*old)/1.65f);
     fitSide.add((db.ground(p+side)+db.ground(p-side)-2*h)/1.65f);
    }
    if(!std::isfinite(current)||abs(current)>=.31f)throw std::runtime_error("grade spike on "+to_string(f.id));
    last=previous;slope=current;before=old;after=h;
   }
  }
 }
 std::cout<<raw.samples<<" one-metre changes in slope, RMS "<<raw.rms()<<" to "<<fit.rms()
          <<", >10 percentage points "<<raw.large<<" to "<<fit.large<<"\n";
 std::cout<<rawSide.samples<<" cross sections, RMS "<<rawSide.rms()<<" to "<<fitSide.rms()
          <<", >10 percentage points "<<rawSide.large<<" to "<<fitSide.large<<"\n";
 require(raw.samples>5500000&&rawSide.samples>1800000,"incomplete street sweep");
 require(fit.rms()<raw.rms()*.60&&fit.large<raw.large*.15,"sharp longitudinal folds");
 require(fitSide.rms()<rawSide.rms()*.62&&fitSide.large<rawSide.large*.15,"sharp lateral folds");
}
void alignment(){
 // Detect ground protruding through a stripe in the *interior* of a
 // triangle, not just at its vertices. Span positive and negative tile
 // boundaries, both diagonals and edges running exactly along a grid line.
 int checks=0;
 float worst=0;
 for(auto p:{vec3(429.67f,0,4701.63f),vec3(-800,0,4160),vec3(-1440,0,5280),
             vec3(7118,0,1410.56f),vec3(-12923,0,-13895),vec3(2345.4f,0,1682.2f)}){
  for(float yaw:{0.f,PI/4,-PI/4,PI/2,-1.92f,2.4f})for(float w:{.1f,3.8f,10.f}){
   auto d=forward(yaw)*17.5f,r=out(forward(yaw))*(w*.5f);
   Mesh m;
   Surface::groundPoly(m,{p-r-d,p+r-d,p+r+d,p-r+d},streets::white,.085f,.24f);
   double area=0;
   for(size_t i=0;i<m.idx.size();i+=3){
    auto a=m.v.at(m.idx[i]).pos,b=m.v.at(m.idx[i+1]).pos,c=m.v.at(m.idx[i+2]).pos;
    area+=abs(cross(b-a,c-a).y)*.5;
    for(auto q:{a,a+((b-a)+(c-a))/3.f,mix(a,c,.5f)}){
     worst=max(worst,abs(q.y-db.ground(q)-.085f));checks++;
    }
   }
   require(abs(area-35*w)<max(.055,area*.001),"gap or double coverage in asphalt");
   for(auto&v:m.v)require(v.normal==packSnorm4x8(vec4(db.groundNormal(v.pos),0)),
                           "asphalt has a different normal from the supporting surface");
  }
 }
 std::cout<<checks<<" samples on paint and asphalt, worst error "<<worst<<" m\n";
 require(checks>10000&&worst<.003f,"draping exceeds three millimetres");
}
void seams(){
 for(Key k:{Key{-5,25},Key{3,0},Key{-88,-74},Key{-10,33}}){
  Mesh low,high;
  Surface::terrain(low,k,true,0);Surface::terrain(high,k,true,2);
  auto origin=corner(k);
  for(auto&v:high.v){
   require(abs(db.ground(v.pos)-v.pos.y)<.0002f,"terrain detached from feet");
   if(auto q=v.pos-origin;q.x>0&&q.z>0&&q.x<T&&q.z<T)continue;
   auto found=std::find_if(low.v.begin(),low.v.end(),[&](const Vertex&other){
    return v.pos==other.pos&&v.normal==other.normal;
   });
   require(found!=low.v.end(),"coarse tile omitted a boundary sample");
  }
  for(size_t i=0;i<high.idx.size();i+=3){
   auto a=high.v[high.idx[i]].pos,b=high.v[high.idx[i+1]].pos,c=high.v[high.idx[i+2]].pos;
   auto mid=a+((b-a)+(c-a))/3.f;
   require(abs(mid.y-db.ground(mid))<.0035f,"terrain face misses its collision plane");
  }
 }
}
void coveredTerminal(){
 // An apparent zero-height plateau beneath Queensway Plaza submerged
 // the station entrances and buses. The footway observations are in
 // HKPD, above the road by approximately one kerb.
 int lanes=0,walks=0;double error=0;
 bool canopy=false;
 for(int x=-2;x<=1;x++)for(int z=26;z<=28;z++){
  for(auto&f:highways::streetBlocks({x,z}))if(f.id==surface::queenswayPlaza){
   require(f.a>=10.65f&&f.a<10.89f&&abs(f.b-17.8f)<.01f,"closed bus interchange");
   canopy=true;
  }
  for(auto&f:db.paths.load({x,z}))if((f.flags&15)==1&&f.sub==1)for(auto p:f.p){
   if(dist(p,{0,0,4430})>103||p.y>6.36f||p.y<4.8f||db.measured(p)>4.f)continue;
   float change=db.ground(p)+.12f-p.y;
   require(abs(change)<.24f,"infill misses footway");
   walks++;error+=sq(change);
  }
  for(auto&f:highways::load({x,z}))if(f.k==2&&f.sub<=6&&!(f.flags&96)){
   for(size_t j=1;j<f.p.size();j++){
    auto a=f.p[j-1],b=f.p[j];
    int n=1+int(dist(a,b)/.8f);
    for(int i=0;i<=n;i++){
     auto p=mix(a,b,float(i)/n);if(dist(p,{0,0,4430})>180.f)continue;
     require(db.ground(p)>4.4f,"missing street surface in Admiralty");
     lanes++;
    }
   }
  }
 }
 require(canopy&&lanes>5800&&walks>150&&sqrt(error/walks)<.08,"Admiralty survey coverage");
 surface::load();
 int tyres=0;
 for(auto&line:surface::routes)if(surface::isBus(line.kind)){
  for(auto p:line.path){
   if(dist(p,{0,0,4430})>140||abs(db.measured(p)-p.y+streets::roadway)>.18f)continue;
   require(abs(db.ground(p)-db.measured(p))<.005f,"terminal repair lifted a bus approach");
   tyres++;
  }
 }
 require(tyres>240,"Admiralty bus approach survey missing");
 std::cout<<lanes<<" road samples near Admiralty, "<<walks<<" recovered footways, RMS "<<sqrt(error/walks)<<" m\n";
}
}
int main(){
 db.init();alignment();seams();coveredTerminal();slopeSurvey();
}
