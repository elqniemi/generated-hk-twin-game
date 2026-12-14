#include "houses.hpp"
#include <iostream>

static void check(bool ok,const char*message){
 if(!ok)throw std::runtime_error(message);
}
static double parcelArea(const Feature&f){
 double a=0;
 vec3 last=f.p.back()-f.p[0];
 for(auto&v:f.p){
  vec3 q=v-f.p[0];a+=cross(last,q).y;
  last=q;
 }
 return std::abs(a)*.5;
}
static void validate(const Mesh&m){
 for(auto&v:m.v)check(std::isfinite(v.pos.x+v.pos.y+v.pos.z+v.uv.x+v.uv.y+v.emit),"non-finite roof vertex");
 for(auto&box:m.boxes){
  auto p=box.center+box.r+box.u+box.n;
  check(std::isfinite(p.x+p.y+p.z),"non-finite fixture");
 }
 for(auto j:m.idx)check(j<m.v.size(),"invalid roof triangle");
}
template<class Inspect> static void corners(const Mesh&m,Inspect inside){
 validate(m);
 for(const auto&v:m.v)inside(v.pos);
 for(auto&b:m.boxes)for(float x:{-.5f,.5f})for(float y:{-.5f,.5f})for(float z:{-.5f,.5f})
  inside(b.center+b.r*x+b.u*y+b.n*z);
}
static void drainage(){
 auto f=db.blocks.load({3,-1}).at(0);
 f.b=78.6f;
 for(int j=1;j<=64;j++){
  float width=3.64f+j*.613f,depth=width*.561f;
  auto r=forward(j*1.478f),d=out(r),p=vec3(436.72f,4,-177.57f);
  f.p={p,p+r*width,p+r*width+d*depth,p+d*depth};
  for(int winding=0;winding<2;winding++){
   roofs::Eave edge(f.p);
   roofs::Profile profile(f,{});
   Mesh deck,outlets;
   profile.cover(deck,f);edge.scuppers(outlets,f.b);
   check(deck.v.size()==4&&abs(edge.span-width)<.0002f,"roof edge registration");
   for(auto&v:deck.v){
    auto expected=at(edge.p,f.b)+edge.r*v.uv.x+edge.d*v.uv.y;
    check(distance(v.pos,expected)<.0004f&&v.uv.y>=-.0003f,"deck finish crossed surveyed eave");
    check(abs(16.f+v.emit+width)<.0002f,"missing low eave length");
   }
   check(int(outlets.v.size())==8*edge.inlets(),"missing physical scupper");
   for(int k=0;k<edge.inlets();k++){
    auto q=edge.local((outlets.v[8*k].pos+outlets.v[8*k+2].pos)*.5f);
    check(abs(q.x-(k+.5f)*width/edge.inlets())<.0004f&&abs(q.y-.102f)<.0004f,"floating roof drain");
   }
   std::reverse(f.p.begin(),f.p.end());
  }
 }
}
static void appliances(){
 auto sample=db.blocks.load({3,-1}).at(0);
 roofs::Plant plant(sample);
 int shapes=0,checks=0;
 for(int k=0;k<=34;k++)for(bool close:{true,false}){
  float radius=mix(2.15f,7.7f,float(k)/34.f);
  auto r=forward(k*1.13f),d=out(r);
  plant.r=r;plant.d=d;
  roofs::Pad pad{{223.56f,85.47f,-148.13f},radius};
  auto inPad=[&](vec3 p){
   check(dist(p,pad.p)<radius&&p.y>=pad.p.y-.001f&&p.y<=pad.p.y+9.1f,"roof fixture escaped pad");
  };
  Mesh base;
  auto lift=plant.liftRoom(base,pad,vec3(.69f),close);
  plant.condenser(base,pad,close,k);
  plant.collector(base,pad,close);
  plant.roofScreen(base,{lift.p,radius},vec3(.6f),close);
  if(radius>=3.14f)plant.terrace(base,pad,vec3(.73f),close);
  corners(base,inPad);
  for(auto deck:{lift,roofs::Deck::inscribed(pad.p,radius)})for(bool mast:{true,false}){
   auto bay=deck;
   if(mast){
    auto p=bay.reserveAerial(r);
    Mesh antenna;
    roofs::aerial(antenna,p,r,6.1f,k,close);
    corners(antenna,[&](vec3 p){
     inPad(p);
     check(dot(p-bay.p,r)<-bay.half.x,"aerial penetrates water tank");
     check(abs(dot(p-deck.p,r))<deck.half.x&&abs(dot(p-deck.p,d))<deck.half.y,"aerial overhang");
    });
   }
   for(int j=0;j<4;j++){
    Mesh tank;roofs::Storage vessel(bay,k*4+j);
    vessel.draw(tank,r,close);
    shapes|=1<<vessel.layout;
    corners(tank,[&](vec3 p){
     inPad(p);
     check(abs(dot(p-bay.p,r))<bay.half.x&&abs(dot(p-bay.p,d))<bay.half.y&&
           p.y>=bay.p.y-.001f&&p.y<bay.p.y+3.1f,"water plant overhang");
    });
    checks++;
   }
  }
 }
 check(shapes==7,"missing reservoir silhouettes");
 std::cout<<checks<<" equipment fits on rotated roof decks\n";
}
int main(){
 db.init();drainage();appliances();
 Pack roofs;roofs.open("roofs");
 size_t n=0,coverage=0,panels=0,pads=0,homes=0,numbers=0,forms=0,plants=0,errors=0;
 double worst=0;
 for(auto&[key,meta]:roofs.index){
  auto observed=roofs::annotations(key),buildings=db.blocks.load(key);
  n+=observed.size();
  for(auto&f:buildings){
   roofs::Profile profile(f,observed);
   if(profile.tag){
    ++coverage;
    check(profile.tag->b>=.54999f&&profile.tag->b<=1.00001f,"unreliable footprint match");
    if(profile.house){
     ++homes;
     check(f.sub==0&&f.shops.empty(),"a registered tenant is overwritten");
     if(!profile.number.empty())++numbers;
     roofs::Front front(f,profile);
     check(front.wall.b>=f.a+2.55f&&front.wall.b<=f.b,"bad eaves");
    }
    if(profile.rise>.1f){
     ++forms;
     Mesh m;profile.cover(m,f);validate(m);
     double area=0;
     for(size_t j=0;j<m.idx.size();j+=3){
      auto&a=m.v[m.idx[j]];auto&b=m.v[m.idx[j+1]];auto&c=m.v[m.idx[j+2]];
      if((a.color>>24)!=roofs::finish)continue;
      check(a.pos.y>=f.b-profile.rise-.001f&&a.pos.y<=f.b+.001f,"height spike");
      area+=.5*abs(cross(b.pos-a.pos,c.pos-a.pos).y);
     }
     double mismatch=std::abs(area-parcelArea(f))/parcelArea(f);
     worst=std::max(worst,mismatch);
     if(mismatch>.0025){
      if(++errors<6)std::cerr<<"area mismatch on "<<f.id<<" "<<area<<" "<<parcelArea(f)<<"\n";
     }
    }
   }
   if(!profile.fixtures.empty()){
    Mesh m;profile.equipment(m);validate(m);
    check(!m.boxes.empty(),"empty mapped equipment");
    for(auto g:profile.fixtures){
     check(abs(g->p[1].y-f.b)<.08f,"floating roof hardware");
     if(g->k==81)++panels;
     if(g->k==82)++pads;
    }
   }
   if(!(hash32(f.id)%13)&&f.b-f.a>=6.4f&&f.p.size()>=3&&profile.rise<.1f){
    roofs::Plant plant(f);
    if(plant.pads.empty())continue;
    ++plants;
    for(auto p:plant.pads)check(roofs::clearance(f.p,p.p)>p.space,"plant outside parcel");
    Mesh m;plant.detail(m,f,vec3(.59),f.sub==1,true);validate(m);
   }
  }
 }
 std::cout<<n<<" annotations, "<<coverage<<" envelopes, "<<forms<<" pitched / curved, "
          <<homes<<" houses, "<<numbers<<" numbers, "<<panels<<" arrays, "<<pads<<" helipads, "
          <<plants<<" plant checks, "<<errors<<" errors, worst projected area error "<<worst<<"\n";
 check(!errors,"roof coverage");
 check(n==coverage+pads+panels&&panels==26&&pads==5&&homes==34084&&numbers==22728,"unexpected annotation count");
 check(forms>2900&&plants>1000,"missing roof sample");
}
