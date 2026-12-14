#pragma once
#include "walkway_mesh.hpp"
#include "bearing_mesh.hpp"
#include "hillside_motion.hpp"

namespace hillside {
inline void supports(const Machine&motor,Mesh&mesh){
 if(motor.number==9)return;
 auto&net=walkway::network();auto&ids=axes[motor.number-first];
 for(auto index:net.driveBearings){
  auto&source=net.strips[index];
  if(source.id!=ids.along&&source.id!=ids.opposite)continue;
  bearings::survey().each({source.id,float(index),bearings::Walkway},[&](bearings::Pier pier){
   float u=motor.along(pier.seat);
   pier.seat.y=motor.level(u)-.43f;
   pier.grade=dot(motor.d,-out(pier.r))*(motor.level(u+.5f)-motor.level(u-.5f));
   bearings::draw(mesh,pier,true);
  });
 }
}
template<class F> void profile(const Machine&m,F emit){
 float s=0.f;
 auto to=[&](float t){emit(m.point(s),m.point(t));s=t;};
 to(m.flat);
 for(int j=1;j<=4;j++)to(m.flat+m.transition*(.25f*j));
 to(m.run-m.flat-m.transition);
 for(int j=3;j>=0;j--)to(m.run-m.flat-m.transition*(.25f*j));
 to(m.run);
}
constexpr float clearHalf=.648f,grip=.706f,wheel=.326f;
const Paint demarcation(0xf8c32e,PLAIN,.128f),rubberBand(0x151819,METAL);
const Paint blackSlot(0x212629),stile(0x809394,METAL),green(0x297266,METAL);
const Paint board(0x195d51,PLAIN,.128f),frosted(0xe9f9e8,PLAIN,1.04f);

// Each interval is the exposed part of one pallet. Keep comb boundaries
// stationary while the links pass through them. At a reversal the riser
// still belongs to the physically higher step.
template<class Emit>
void pallets(const Machine&m,double time,Emit emit){
 float begin=m.split(0,time);
 int serial=int(floor(-m.offset(time)/m.pitch));
 for(int i=0;;i++){
  float x=begin+m.pitch*i;
  if(x>=m.run)break;
  float y=begin+m.pitch*(i+1),s=max(x,0.f),t=min(m.run,y);
  if(t-s<.0005f)continue;
  auto a=m.point(s),b=m.point(t);
  if(m.travelator()){
   float lo=m.level(x),hi=m.level(y);
   a.y=mix(lo,hi,(s-x)/m.pitch);b.y=mix(lo,hi,(t-x)/m.pitch);
  }else a.y=b.y=m.level(x+.5f*m.pitch);
  emit(a,b,s,t,serial+i);
 }
}
inline void band(const Machine&m,Mesh&mesh,double time,bool close){
 auto r=m.r,u=r*clearHalf;
 auto previous=m.a;
 pallets(m,time,[&](vec3 a,vec3 b,float s,float t,int serial){
  float l=t-s;
  if(abs(a.y-previous.y)>.0005f&&!m.travelator())
   mesh.quad(previous-u,previous+u,a+u,a-u,{0x626765,METAL,-1},{0,0},{clearHalf*2,abs(a.y-previous.y)});
  previous=b;
  // A folded edge catches the light on the upper surface. One dark
  // separation stripe per pallet also shows motion on the inclined belts.
  auto step=Paint(serial%7==0?0x9ca5a3:0x939c9c,METAL,-1);
  mesh.quad(a-u,a+u,b+u,b-u,step,{0,0},{clearHalf*2,l});
  if(l<.018f) return;
  auto k=(b-a)/l;
  bool front=m.slope>0;
  auto edge=front?a:b;
  auto inward=front?k:-k;
  float nose=min(.028f,l*.4f);
  auto nosing=m.travelator()?blackSlot:demarcation;
  float strip=m.travelator()?.009f:nose;
  mesh.rect(edge+Y*.003f+inward*(strip*.5f),u*2.f,k*strip,nosing);
  if(close){
   for(float side:{-1.f,1.f}){
    auto h=(a+b)*.5f+r*(side*(clearHalf-.045f))+Y*.0042f;
    mesh.rect(h,r*.022f,b-a,demarcation);
   }
   if(!m.travelator())
    mesh.rect(edge+Y*.004f+inward*nose,r*1.173f,k*.009f,blackSlot);
  }
 });
}
inline vec3 gripRoute(const Machine&m,float s,float side){
 if(s>=0&&s<=m.run)return m.point(s,side*grip)+Y*.973f;
 bool end=s>m.run;
 float theta=(end?s-m.run:-s)/wheel;
 return (end?m.b:m.a)+m.d*((end?wheel:-wheel)*sin(theta))+
        Y*(.973f+wheel*(cos(theta)-1))+m.r*(side*grip);
}
inline void handStraps(const Machine&m,Mesh&mesh,double time){
 // Narrow mould seams ride on the rubber grip and disappear back
 // through the slot on each newel, including at the curved ends.
 float period=m.pitch*5.f;
 float phase=float(std::fmod(m.offset(time),double(period)));
 for(float s=phase-period*2;s<m.run+wheel*PI;s+=period){
  if(s< -wheel*PI)continue;
  for(float side:{-1.f,1.f}){
   auto p=gripRoute(m,s-.014f,side),q=gripRoute(m,s+.014f,side);
   mesh.bar(p,q,.096f,.067f,{0x57615c,METAL});
  }
 }
}
inline void indicator(const Machine&m,Mesh&mesh,bool end){
 auto n=end?m.d:-m.d,r=rightOf(n);
 auto centre=(end?m.b:m.a)+n*.376f+Y*.184f;
 bool accept=m.sign()==(end?-1:1);
 Paint go(accept?0x51fa88:0xe83229,PLAIN,1.23f);
 for(float side:{-1.f,1.f}){
  auto p=centre+r*(side*grip);
  if(accept){
   mesh.rect(p,r*.019f,Y*.082f,go);
   auto top=p+Y*.048f;
   for(float u:{-1.f,1.f}){
    auto axis=r*(u*.033f)-Y*.04f;
    mesh.rect(top+axis*.5f,axis,unit(cross(n,axis))*.018f,go);
   }
  }else{
   mesh.circle(p,r*.053f,Y*.053f,go,14);
   mesh.rect(p+n*.003f,r*.078f,Y*.021f,{0xffffff,PLAIN,1.22f});
  }
 }
}
template<class Crowd,class Camera>
void moving(Mesh&mesh,const Crowd&crowd,const Camera&cam,double time,int quality){
 vec3 eye=cam.eye;
 if(eye.x< -1610||eye.x> -832||eye.z<3755||eye.z>4580||eye.y>285)return;
 for(auto&m:line().machines){
  auto extent=vec3(1.7f,2.4f,1.7f);
  if(!cam.intersects(min(m.a,m.b)-extent,max(m.a,m.b)+extent))continue;
  float range=distance(cam.eye,foot(cam.eye,m.a,m.b));
  if(range>(quality==0?48.f:quality>=2?119.f:78.f))continue;
  band(m,mesh,time,range<(quality==0?10.f:30.f));
  if(range>36.f)continue;
  if(range<18.f)handStraps(m,mesh,time);
  indicator(m,mesh,false);indicator(m,mesh,true);
  m.riders(time,[&](float s,float side,u32 id){
   auto p=m.tread(s,time,side);
   auto d=m.d*float(m.sign());
   float dis=distance(p+Y*1.43f,cam.eye);
   if(dis<.43f||dis>(quality==0?15.f:34.f)||dot(p-cam.eye,cam.dir)<-1.6f)return;
   if(!cam.intersects(p-vec3(.48f,.1f,.48f),p+vec3(.48f,2.3f,.48f)))return;
   crowd.idle(mesh,p+Y*.006f,d,dis,float(time),id,false);
   mesh.pane(p+Y*.013f,m.r*.48f,m.d*.37f,{0x101715,SHADOW,1});
  });
 }
}

inline void comb(const Machine&m,Mesh&mesh,Groups&g,bool end){
 auto n=end?m.d:-m.d,r=rightOf(n);
 auto p=end?m.b:m.a;
 auto&near=g.detail(p);
 // Ribbed inspection plates lead up to a row of interleaving comb teeth.
 mesh.rect(p+n*.226f+Y*.018f,r*1.35f,-n*.45f,{0xa2a9a8,METAL,-1},{0,0},{1.35f,.45f});
 mesh.rect(p+n*.043f+Y*.022f,r*1.35f,-n*.085f,demarcation);
 for(int j=-39;j<=39;j++)
  near.rect(p+r*(j*.016f)+Y*.023f-n*.008f,r*.009f,-n*.025f,demarcation);
 near.rect(p+n*.342f+Y*.021f,r*1.34f,-n*.009f,blackSlot);
 for(int i:{-1,1}){
  auto v=r*float(i),base=p+v*grip;
  mesh.box(base+n*.183f+Y*.155f,r,.163f,.311f,.382f,stile);
  mesh.box(base+n*.332f+Y*.237f,r,.168f,.196f,.077f,rubberBand);
  mesh.box(base+n*.375f+Y*.184f,r,.149f,.146f,.017f,blackSlot);
  // Newel glass follows the end wheel. The rubber grip curls back
  // under the moving tread and the safety switch sits above the lens.
  auto hub=base+Y*(.973f-wheel),prev=hub+Y*wheel;
  for(int j=1;j<=14;j++){
   float t=float(j)*PI/14;
   auto q=hub+(Y*cos(t)+n*sin(t))*wheel;
   mesh.bar(prev,q,.089f,.057f,rubberBand);
   size_t start=mesh.idx.size();
   mesh.tri(hub,prev,q,{0x7d9d9a,47});
   mesh.transparent.insert(mesh.transparent.end(),mesh.idx.begin()+start,mesh.idx.end());mesh.idx.resize(start);
   prev=q;
  }
  auto box=base+n*.194f+Y*.313f;
  near.box(box,r,.104f,.019f,.103f,{0xe2ba37,METAL});
  near.tube(box+Y*.006f,box+Y*.033f,.025f,.034f,{0xc33220,METAL});
  for(float h:{.134f,.412f})near.circle(p+n*h+v*.602f+Y*.022f,r*.012f,-n*.012f,blackSlot,8);
 }
}
inline const char* stop(int n){
 // A sign names the public street at the far end of this bank, even
 // when the next tread is separated by a short level landing.
 if(n<=4)return "皇后大道中|Queen's Road Central";
 if(n==5)return "威靈頓街|Wellington Street";
 if(n==6)return "擺花街|Lyndhurst Terrace";
 if(n==7||n==8)return "荷李活道|Hollywood Road";
 if(n==9)return "些利街|Shelley Street";
 if(n<=11)return "士丹頓街|Staunton Street";
 if(n<=13)return "伊利近街|Elgin Street";
 if(n<=15)return "堅道|Caine Road";
 if(n<=17)return "芝古臺|Chico Terrace";
 if(n==18)return "摩羅廟街|Mosque Street";
 if(n==19)return "摩羅廟交加街|Mosque Junction";
 if(n<=21)return "羅便臣道|Robinson Road";
 return "干德道|Conduit Road";
}
inline void nameplate(const Machine&m,Mesh&mesh,bool end){
 auto n=end?m.d:-m.d,r=rightOf(n);
 auto p=(end?m.b:m.a)-n*.31f+Y*2.445f;
 mesh.box(p,r,1.614f,.414f,.073f,stile);
 mesh.box(p+n*.04f,r,1.579f,.381f,.015f,board);
 for(float side:{-1.f,1.f})mesh.box(p+r*(side*.574f)+Y*.364f,r,.039f,.341f,.047f,stile);
 auto face=p+n*.053f;
 int bank=m.hollywood()?(end?7:9):m.number-(end?1:0);
 mesh.sign(face+r*.151f,r,1.176f,.322f,stop(bank),0xf5f2d9,.74f);
 mesh.rect(face-r*.475f,r*.009f,Y*.288f,{0xcad3b5,PLAIN,.49f});
 string label=to_string(m.number)+(m.travelator()?"T":"E");
 mesh.text(face-r*.632f,r,Y,.186f,label,{0xffd865,LABEL,.84f},.262f);
}
inline void hood(const Machine&m,Mesh&mesh,Groups&g){
 float width=m.hollywood()?.897f:1.04f;
 // Fitted shallow arch, split at every change of grade to preserve
 // constant headroom. The roof skin and ribs are static tile geometry.
 auto arc=[&](vec3 p,float x){return p+m.r*(x*width)+Y*(2.792f+.221f*(1.f-x*x));};
 profile(m,[&](vec3 a,vec3 b){
  auto c=(a+b)*.5f;
  for(int i=0;i<8;i++){
   float x=i*.25f-1.f,y=x+.25f;
   auto u=arc(a,x),v=arc(a,y),s=arc(b,x),t=arc(b,y);
   mesh.quad(s,t,v,u,{i&1?0xc1cfbcu:0xcdd4c4u,PLAIN,.068f});
   mesh.quad(u+Y*.051f,v+Y*.051f,t+Y*.051f,s+Y*.051f,{0x669485,METAL});
  }
  for(float side:{-1.f,1.f}){
   mesh.box3(arc(c,side),m.r*.119f,Y*.143f,b-a,green);
   mesh.box3(arc(c,side*.585f),m.r*.072f,Y*.073f,b-a,green);
  }
  mesh.box3(arc(c,0)-Y*.04f,m.r*.23f,Y*.111f,b-a,{0x848f86,METAL});
 });
 int count=max(3,int(ceil((m.run-1.42f)/3.7f)));
 for(int i=0;i<=count;i++){
  float s=.71f+(m.run-1.42f)*float(i)/count;
  auto p=m.point(s);
  for(float side:{-1.f,1.f}){
   auto v=m.r*(side*(width-.058f)),q=p+v;
   mesh.box(q+Y*1.322f,m.r,.102f,2.95f,.113f,green);
   mesh.box(q+Y*.101f,m.r,.158f,.44f,.186f,stile);
   mesh.bar(q+Y*2.298f,arc(p,side*.47f)-Y*.046f,.06f,.091f,green);
   mesh.box(q+Y*2.719f,m.r,.166f,.134f,.153f,green);
  }
  for(int j=0;j<8;j++)
   mesh.bar(arc(p,j*.25f-1.f)-Y*.018f,arc(p,j*.25f-.75f)-Y*.018f,.101f,.081f,green);
  if(i==count)continue;
  auto q=m.point(s+(m.run-1.42f)*.5f/count);
  auto span=m.point(m.along(q)+.68f)-m.point(m.along(q)-.68f);
  mesh.box3(q+Y*2.881f,m.r*.193f,Y*.081f,span,stile);
  for(float side:{-1.f,1.f}){
   auto e=q+Y*2.837f+m.r*(side*.044f);
   mesh.box3(e,m.r*.058f,Y*.035f,span*.935f,frosted);
   auto&near=g.detail(q);
   for(float h:{-.475f,.475f})near.box(e+span*h,m.r,.086f,.056f,.032f,stile);
  }
  if(!(i%2))mesh.light(q+Y*2.579f,{.604f,.696f,.631f},4.52f);
 }
 nameplate(m,mesh,false);nameplate(m,mesh,true);
}
inline void fixed(const Machine&m,Mesh&mesh,Groups&g,vector<walkway::Barrier>&guards){
 supports(m,mesh);
 profile(m,[&](vec3 a,vec3 b){
  auto q=(a+b)*.5f,span=b-a;
  mesh.box3(q-Y*.29f,m.r*1.684f,Y*.28f,span,{0x50646a,METAL});
  for(float side:{-1.f,1.f}){
   auto v=m.r*(grip*side);
   guards.push_back({a+v,b+v,.068f,1.04f,-.43f});
   mesh.pane(q+v+Y*.598f,span,Y*.74f,{0x709a9c,47});
   mesh.box3(q+v-Y*.056f,m.r*.139f,Y*.641f,span,chrome);
   mesh.box3(q+v*1.147f-Y*.129f,m.r*.086f,Y*.574f,span,stile);
   mesh.box3(q+v*.913f+Y*.063f,m.r*.032f,Y*.058f,span,blackSlot);
   mesh.box3(q+v+Y*.311f,m.r*.133f,Y*.116f,span,stile);
   mesh.box3(q+v*.903f+Y*.297f,m.r*.018f,Y*.037f,span,{0xfcf1b6,PLAIN,.654f});
   mesh.bar(a+v+Y*.937f,b+v+Y*.937f,.064f,.052f,chrome);
   mesh.bar(a+v+Y*.973f,b+v+Y*.973f,.088f,.061f,rubberBand);
  }
 });
 int panels=max(2,int(ceil(m.run/1.76f)));
 for(int i=0;i<=panels;i++){
  auto p=m.point(m.run*float(i)/panels);
  for(float side:{-1.f,1.f}){
   auto q=p+m.r*(grip*side);
   mesh.box(q+Y*.625f,m.r,.028f,.616f,.026f,chrome);
   mesh.box(q+Y*.216f,m.r,.151f,.234f,.054f,stile);
  }
 }
 comb(m,mesh,g,false);comb(m,mesh,g,true);hood(m,mesh,g);
}
}
