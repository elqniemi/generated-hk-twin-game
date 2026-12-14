#include "city.hpp"
#include <iostream>

static void check(bool valid,const char*message){
 if(!valid)throw std::runtime_error(message);
}

namespace {
using namespace streets;

void fixtures(){
 for(int code=0;code<32;code++){
  Post post{{17,3,-2},forward(2.329f),Lamp,code,"VC0208",code>=8?3.7f:6.3f};
  Luminaire fixture{post.p,post.face,post.mast,post.type};
  for(int quality:{0,1,3}){
   Mesh m,detail,fallen;
   post.lamp(m,&detail,quality);
   check(m.lights.size()==1&&detail.lights.empty(),"a pole needs exactly one source");
   auto&lamp=m.lights[0];
   check(lamp.downlight&&distance(lamp.p,fixture.lens())<.08f&&
         distance(lamp.halfSpan,flat(post.face))<.001f&&lamp.color==fixture.flux(),"emitter outside fixture");
   check(length(lamp.halfSpan)>.99f&&lamp.radius>10&&lamp.radius<16,"lamp throw");
   int glass=0,labels=0;
   auto inspect=[&](vec3 p,u32 color,bool powered){
    auto d=p-post.p;
    check(d.y<=post.mast+.001f&&dist(post.p,p)<2.16f,"fitting exceeds clearance envelope");
    if((color>>24)==LUMINAIRE){check(powered,"detached lamp still emitting");glass++;}
    if((color>>24)==LABEL)labels++;
   };
   auto inspectMesh=[&](const Mesh&mesh,bool powered){
    for(auto&v:mesh.v)inspect(v.pos,v.color,powered);
    for(auto&b:mesh.boxes)
     for(float i:{-.5f,.5f})for(float j:{-.5f,.5f})for(float k:{-.5f,.5f})
      inspect(b.center+i*b.r+j*b.u+k*b.n,b.color,powered);
    for(auto i:mesh.idx)check(i<mesh.v.size(),"lamp vertex index");
   };
   inspectMesh(m,true);
   check(glass>0&&labels==0,"missing glass or permanent fine trim");
   inspectMesh(detail,true);
   check(quality?labels>=6*4:!labels,"lost or unbounded serial overlay");
   post.build(fallen,quality,false);
   inspectMesh(fallen,false);
   check(fallen.lights.empty(),"detached lamp casts light");
   check(m.v.size()<=170&&m.boxes.size()<=4,"excessive base lamp detail");
  }
 }
}

void district(Key k,const vector<NightLighting::Source>&sources){
 Map sector;sector.load(k);
 Layout layout{sector,{}};layout.reserveApproaches();
 vector<Post> posts;
 layout.posts(highways::load(k),posts);
 std::map<PostKey,const Post*> mounted;
 for(auto&post:posts)if(post.kind==Lamp){
  check(mounted.emplace(post.id(),&post).second,"duplicate mounted lamp");
  if(post.name.empty())check(!lamps().nearby(post.p,7.f),"inferred lamp duplicates survey");
 }
 auto&book=lamps();auto row=book.row(k);
 for(u32 i=row.start;i<row.end;i++){
  auto p=book.anchor(i,k);
  auto it=mounted.find(postKey(p,Lamp));
  if(!book.live(i)){
   check(it==mounted.end()||it->second->name!=book.serial(i),"unfitted serial mounted");
   continue;
  }
  check(it!=mounted.end(),"active lamp missing in street mesh");
  auto&post=*it->second;
  check(post.name==book.serial(i)&&post.face==book.face(i)&&post.type==book.model(i)&&
        distance(post.p,db.floorPoint(p,book.rise(i)))<.001f,"inconsistent lamp placement");
  LampArm aim{book.yaw[i],u8(post.type>>3)};
  check(aim.reach==3||!aim.obstructed(layout,post.p,post.mast),"arm intersects scenery");
 }
 for(auto&s:sources){
  auto it=mounted.find(postKey(xyz(s.anchor),Lamp));
  check(it!=mounted.end(),"orphaned sprite");
  Mesh m;
  it->second->lamp(m,nullptr,0);
  check(m.lights.size()==1&&distance(m.lights[0].p,s.lens)<.08f,"sprite does not match local lens");
  Damage hit;
  hit.strike(*it->second,X,7.f,X);
  check(!s.lit(&hit),"knocked down pole still glows at distance");
 }
}
}

int main(int argc,char**argv){
 bool all=argc>1&&string(argv[1])=="--all";
 db.init();skyline.init();fixtures();
 int usable=0;
 for(auto&entry:skyline.landmarks){
  auto&l=entry.second;if(!l.surveyed())continue;
  check(l.storey>2.6f&&l.storey<5.13f&&l.cornice>=l.grade,"bad window pitch");
  if(l.storey!=3.85f)usable++;
 }
 check(usable>=70,"missing floor records");
 NightLighting light;
 long long records=0,active=0,kept=0,duplicates=0,checks=0;
 std::set<string> serials;
 std::set<streets::PostKey> anchors;
 auto&book=streets::lamps();
 for(auto&entry:streets::survey().index){
  auto k=entry.first;
  streets::Map sector;sector.load(k,true);
  check(sector.surface.empty()&&sector.paths.empty(),"loaded road meshes for lights");
  records+=sector.counts[streets::Lamp];
  auto row=book.row(k);
  check(row.end-row.start==u32(sector.counts[streets::Lamp]),"lamp tile count");
  auto&sources=light.sources(k);int count=0;
  for(auto&mark:sector.marks)if(mark.layer==streets::Lamp){
   auto i=row.start++;
   check(book.anchor(i,k)==mark.p,"moved survey anchor");
   auto serial=book.serial(i);
   check(serial.size()>=3&&serial.size()<=6&&serials.insert(serial).second,"corrupt post number");
   if(!book.live(i)){duplicates+=(book.code[i]>>5)==6;continue;}
   kept++;
   check(anchors.insert(streets::postKey(mark.p,streets::Lamp)).second,"duplicate mounted anchor");
   auto mast=highways::lampHeight(mark.p);check(mast>0,"lamp through deck");
   vec3 base=db.floorPoint(mark.p);if(base.y<.85f)continue;
   auto&s=sources.at(count++);
   streets::Luminaire lamp{base+Y*book.rise(i),book.face(i),mast,book.model(i)};
   check(s.anchor==flat(mark.p)&&distance(lamp.lens(),s.lens)<.001f&&s.gain>0&&s.hue==lamp.hue(),"incorrect light position or colour");
  }
  check(int(sources.size())==count,"unexpected light");
  if(sector.counts[streets::Lamp]&&(all||k==Key{3,-1}||k==Key{9,26}||k==Key{-2,-9}||
     hash32(u32(k.first)*197u+u32(k.second))%137==0)){district(k,sources);checks++;}
  active+=count;
 }
 check(records==144995&&kept>135000&&active>130000&&duplicates>0,"unexpected lamp count");
 check(serials.count("08830")&&serials.count("AF3549")&&serials.count("40343"),"incorrect shaft labels");
 std::cout<<kept<<" fitted, "<<duplicates<<" overlapping base plates, "<<checks<<" districts checked\n";
 Key k{3,-1};auto sample=light.sources(k);
 light.retain(k,20);
 check(light.lamps.size()<=43*43&&light.lamps.count(k),"lamp cache exceeds local atlas window");
 light.retain({162,99},10);
 check(!light.lamps.count(k)&&light.lamps.size()<=23*23,"stale lamp tile across travel");
 light.retain(k,20);
 check(sample.size()==light.sources(k).size(),"lost lamp sources on return");
 int w=0,h=0,n=0;
 auto pixels=stbi_load("data/lamps.jpg",&w,&h,&n,1);
 check(pixels&&w==2048&&h==6144&&n==1,"lamp field");
 int bright[3]{};
 for(int i=0;i<w*h;i++)bright[i/(w*w)]+=pixels[i]>72;
 stbi_image_free(pixels);
 for(auto v:bright)check(v>10000,"empty field level");
 std::cout<<records<<" mapped lamps, "<<active<<" ground lights, "
          <<bright[0]<<" / "<<bright[1]<<" / "<<bright[2]<<" bright texels\n";
}
