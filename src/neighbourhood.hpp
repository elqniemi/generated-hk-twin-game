#pragma once

// A double-sided graphic isn't needed here. All of the artwork is in
// the local plane of a wall, rebuilt from the ordinary street chunks.
// More expensive street lines, type and callouts live in the close LOD.
namespace fitout {
struct Neighbourhood {
 bool mounted=false;
 vec3 position{},facing{};
 int segments=0,labels=0,exits=0;
 void install(Mesh&shell,Mesh&detail,vec3 p,vec3 r,const Station&s,const vector<Threshold>&doors,
              const vector<const Feature*>&entries){
  if(mounted)return;
  mounted=true;position=p;facing=out(r);
  vec3 n=facing,base=p+Y*1.537f+n*.073f;
  auto point=[&](float x,float y,float z){return base+r*x+Y*y+n*z;};
  shell.box(base,r,2.531f,1.598f,.131f,edge);
  shell.box(base+n*.046f,r,2.485f,1.559f,.064f,ink);
  shell.rect(point(0,-.078f,.081f),r*2.424f,Y*1.318f,{0xe1e7de,PLAIN,.29f});
  for(float k:{-1.f,1.f}){
   shell.box(point(k*1.244f,0,.066f),r,.022f,1.57f,.039f,stainless);
   shell.box(point(0,k*.768f,.067f),r,2.492f,.018f,.03f,stainless);
  }
  mtrDisc(shell,point(-1.111f,.663f,.083f),r,.072f);
  horizontal(shell,point(-.545f,.664f,.085f),r,.915f,.112f,s.zh+"|"+s.en,paper,.61f);
  shell.text(point(.615f,.662f,.085f),r,Y,.082f,"NEIGHBOURHOOD",{paper,LABEL,.61f},.932f);
  shell.rect(point(-.883f,-.076f,.084f),r*.64f,Y*1.301f,{0x233d50,PLAIN,.18f});
  shell.rect(point(-.554f,-.076f,.084f),r*.014f,Y*1.304f,{lineColor(s.lines.substr(0,3)),PLAIN,.62f});
  mtrDisc(shell,point(-.882f,.306f,.091f),r,.132f);
  shell.sign(point(-.881f,.017f,.092f),r,.529f,.208f,s.zh+"站|"+s.en,paper,.61f);
  shell.sign(point(-.88f,-.231f,.092f),r,.54f,.146f,"出口|Way out",amber,.74f);
  shell.circle(point(-1.093f,-.476f,.089f),r*.047f,Y*.047f,paper,14);
  shell.circle(point(-1.093f,-.476f,.093f),r*.034f,Y*.034f,{0xd5213b,PLAIN,.44f},14);
  shell.circle(point(-1.093f,-.476f,.097f),r*.012f,Y*.012f,paper,12);
  shell.text(point(-.809f,-.476f,.091f),r,Y,.05f,"YOU ARE HERE",{paper,LABEL,.52f},.386f);
  shell.text(point(-.884f,-.636f,.091f),r,Y,.068f,s.code,{0xb7d2d6,LABEL,.45f},.44f);
  shell.light(point(0,.35f,.38f),vec3(.18f,.222f,.249f),2.3f);

  // Fit every entrance and the actual reader location. One name may
  // have several openings. Keep their dots and print the name once.
  constexpr float halfW=.834f,halfH=.621f;
  auto lo=flat(p),hi=lo;
  map<string,vec3> representative;
  // The door mesh can have a single sign for several named exits
  // (East Tsim Sha Tsui P and P3). Index the original names, then
  // associate each one with the closest usable entrance point.
  for(auto f:entries){
   auto label=exitCode(f->name);if(label=="MTR"||label=="EXIT")continue;
   vec3 anchor=f->p[0];float best=1e6f;
   for(auto&t:doors){
    float gap=distance(t.p,f->p[0]);
    if((t.label==label||gap<1.02f)&&gap<best)best=gap,anchor=t.p;
   }
   auto it=representative.find(label);
   if(it==representative.end()||dist(p,anchor)<dist(p,it->second))representative[label]=anchor;
   lo=min(lo,flat(anchor));hi=max(hi,flat(anchor));
  }
  for(auto&t:doors){lo=min(lo,flat(t.p));hi=max(hi,flat(t.p));}
  float scale=min(.00263f,min(1.425f/max(hi.x-lo.x,1.f),1.023f/max(hi.y-lo.y,1.f)));
  auto centre=(lo+hi)*.5f;
  auto projected=[&](vec3 at){return vec2((at.x-centre.x)*scale,(centre.y-at.z)*scale);};
  auto onMap=[&](vec2 v,float z){return point(v.x+.327f,v.y-.076f,z);};
  auto clip=[](vec2&u,vec2&v){
   float lo=0,hi=1;
   for(int axis:{0,1}){
    float size=axis?halfH:halfW,x=u[axis],d=v[axis]-x;
    if(abs(d)<1e-6f){if(abs(x)>size)return false;continue;}
    float a=(-size-x)/d,b=(size-x)/d;
    lo=max(lo,min(a,b));hi=min(hi,max(a,b));if(hi<=lo)return false;
   }
   auto start=u;u=mix(start,v,lo);v=mix(start,v,hi);return true;
  };
  struct Road{float span;vec2 p;string title;};
  map<string,Road> names;
  auto [i,j]=key(xyz(centre));
  int hx=int(ceil(halfW/(scale*T)))+1,hz=int(ceil(halfH/(scale*T)))+1;
  for(int x=i-hx;x<=i+hx;x++)for(int z=j-hz;z<=j+hz;z++){
   for(auto&f:db.streets.load({x,z})){
    if(f.k!=2||f.sub>7||(f.flags&64))continue;
    for(size_t k=1;k<f.p.size();k++){
     vec2 a=projected(f.p[k-1]),b=projected(f.p[k]);if(!clip(a,b))continue;
     float l=length(b-a);if(l<.003f)continue;
     float w=clamp(f.a*scale,.005f,.036f);
     bool main=f.sub<=4;
     vec3 along=r*(b.x-a.x)+Y*(b.y-a.y);
     detail.rect(onMap((a+b)*.5f,main?.092f:.088f),along,cross(n,along)*(w/l),
                 {main?0xeab150u:0xfcfffeu,PLAIN,.31f});segments++;
     if(!f.name.empty()&&l>.056f){
      auto it=names.find(f.name);
      if(it==names.end()||it->second.span<l)names[f.name]={l,(a+b)*.5f,f.name};
     }
    }
   }
  }
  // Prioritise actual exits and the wall location before placing names.
  vector<pair<vec2,vec2>> used;
  auto room=[&](vec2 v,vec2 size){
   if(abs(v.x)+size.x>halfW||abs(v.y)+size.y>halfH)return false;
   for(auto&[q,half]:used)if(all(lessThan(abs(q-v),half+size)))return false;
   used.push_back({v,size});return true;
  };
  vec2 here=projected(p);
  room(here,{.067f,.061f});
  bool right=here.x<.535f||here.y<.34f;
  float compassX=right?.753f:-.753f;
  float scaleX=here.x<.405f||here.y>-.36f?.656f:-.656f;
  room({compassX,.509f},{.064f,.092f});
  room({scaleX,-.539f},{.153f,.07f});
  detail.circle(onMap(here,.111f),r*.057f,Y*.057f,paper,18);
  detail.circle(onMap(here,.115f),r*.042f,Y*.042f,{0xd5213b,PLAIN,.44f},18);
  detail.circle(onMap(here,.119f),r*.016f,Y*.016f,paper,12);
  for(auto&t:doors){
   auto v=projected(t.p);
   detail.circle(onMap(v,.096f),r*.017f,Y*.017f,ink,8);
   detail.circle(onMap(v,.098f),r*.011f,Y*.011f,amber,8);
  }
  vector<vec2> shifts;
  for(int j=-7;j<=7;j++)for(int i=-7;i<=7;i++)shifts.push_back({i*.062f,j*.048f});
  std::stable_sort(shifts.begin(),shifts.end(),[](auto a,auto b){return dot(a,a)<dot(b,b);});
  for(auto&[label,at]:representative){
   auto v=projected(at);
   for(auto offset:shifts){
    vec2 tag=v+offset;
    if(!room(tag,{.059f,.045f}))continue;
    if(dot(offset,offset)>.0001f){
     auto axis=r*offset.x+Y*offset.y;
     detail.rect(onMap((v+tag)*.5f,.097f),axis,unit(cross(n,axis))*.007f,ink);
    }
    detail.rect(onMap(tag,.101f),r*.101f,Y*.078f,ink);
    detail.rect(onMap(tag,.104f),r*.092f,Y*.069f,{amber,PLAIN,.38f});
    detail.text(onMap(tag,.108f),r,Y,.061f,label,{ink,LABEL},.083f);
    exits++;break;
   }
  }
  vector<Road> streets;for(auto&item:names)streets.push_back(item.second);
  std::stable_sort(streets.begin(),streets.end(),[](auto&a,auto&b){return a.span>b.span;});
  for(auto&street:streets){
   if(labels>=7)break;
   if(!room(street.p,{.219f,.058f}))continue;
   auto c=onMap(street.p,.103f);labels++;
   detail.rect(c,r*.401f,Y*.089f,{0xf9fcf6,PLAIN,.41f});
   detail.sign(c+n*.004f,r,.383f,.083f,street.title,0x243b51,.14f);
  }
  auto north=onMap({compassX,.50f},.112f);
  arrow(detail,north,r,Y,.111f,ink);
  detail.text(north+Y*.078f,r,Y,.049f,"N",{ink,LABEL});
  auto bar=onMap({scaleX,-.565f},.108f);
  detail.rect(bar,r*(scale*100),Y*.011f,ink);
  detail.text(bar+Y*.043f,r,Y,.048f,"100 m",{ink,LABEL});
 }
};
}
