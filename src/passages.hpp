#pragma once
#include "terrain.hpp"
float passageWidth(const Feature&f){
 if(f.sub==10)return 1.65f;
 if(f.sub==8)return 1.64f;
 if(f.sub==12)return 2.25f;
 if(f.sub==4)return 4.65f;
 return f.sub==2?3.7f:2.86f;
}
bool underground(const Feature&f){return (f.flags&7)==4;}
struct Passages{
 vector<Feature> edges;
 Groups elevated,subways;
 vector<RectHole> cuts;
 void build(Key k){
  edges=db.structures.load(k);
  for(auto&f:edges){
   bool tube=underground(f);
   for(size_t j=1;j<f.p.size();j++){
    vec3 a=f.p[j-1],b=f.p[j],p=(a+b)*.5f;
    float l=dist(a,b);if(l<.05f)continue;
    float w=passageWidth(f),h=2.86f;
    vec3 d=unit(horiz(b-a)),r=out(d);auto u=r*(w*.5f);
    auto&m=tube?subways.get(p):elevated.get(p);
    auto bend=[&](vec3 prev,vec3 next){
     auto z=unit(out(unit(horiz(next-prev)))+r,r);
     return z*w*.5f/max(.67f,dot(z,r));
    };
    vec3 x=j>1?bend(f.p[j-2],a):u,y=j+1<f.p.size()?bend(b,f.p[j+1]):u;
    bool flight=(f.sub==8||f.sub==12)&&abs(b.y-a.y)>.25f;
    if(flight){
     if(a.y<b.y)stair(m,a,b,w,f.sub==8);else stair(m,b,a,w,f.sub==8);
    }else m.quad(a-x-d*.12f,a+x-d*.12f,b+y+d*.12f,b-y+d*.12f,{0xb7b9b5,tube?TERRAZZO:STONE},{0,0},{w*.33f,l*.33f});
    if(tube){
     for(float side:{-1.f,1.f}){
      vec3 start=a+x*side,end=b+y*side;
      float gap0=j==1?min(l*.36f,1.34f):0.f,gap1=j+1==f.p.size()?min(l*.36f,1.34f):0.f;
      auto v=mix(start,end,gap0/l),q=mix(start,end,1-gap1/l);
      m.quad(v-Y*.17f,q-Y*.17f,q+Y*h,v+Y*h,{0xabc6c0,MOSAIC},{0,0},{l*.65f,h*.65f});
      m.bar(v+Y*1.04f,q+Y*1.04f,.074f,.075f,chrome);
      m.bar(v+Y*1.93f,q+Y*1.93f,.055f,.19f,0x236881);
      if(l>6.2f){
       vec3 mid=(start+end)*.5f-r*side*.04f;
       m.image(mid+Y*1.51f,d*side*1.36f,Y*1.68f,POSTER,(f.id+j)%9,3,.4f);
      }
     }
     if(!flight)m.quad(a-u+Y*.018f,a-u*.76f+Y*.018f,b-u*.76f+Y*.018f,b-u+Y*.018f,{0xe4c147,TACTILE},{0,0},{.4f,l});
     if(flight||f.sub==11){
      float top=max(a.y,b.y),ground=db.ground(a.y>b.y?a:b);
      if(abs(top-ground)<2.7f)cuts.push_back({p,r,w*.51f,l*.5f+.18f,min(a.y,b.y)-.1f,top+2.7f});
     }
    }else{
     for(float side:{-1.f,1.f}){
      auto v=a+x*side,q=b+y*side;
      m.quad(v-Y*.39f,q-Y*.39f,q+Y*.065f,v+Y*.065f,{0x787d77,CONCRETE},{0,0},{l*.4f,.24f});
      if(!flight)handrail(m,v,q,1.1f);
     }
     m.quad(a-x-Y*.38f,a+x-Y*.38f,b+y-Y*.38f,b-y-Y*.38f,{0x737973,CONCRETE});
     if(l>10&&db.ground(p)<p.y-2.8f){
      auto b0=db.floorPoint(p);m.bar(b0,p,.64f,.65f,{0x909088,CONCRETE});
     }
    }
    if(tube||(f.flags&8)){
     m.quad(a-x+Y*h,a+x+Y*h,b+y+Y*h,b-y+Y*h,{0xb1b5b4,PLATE},{0,0},{.96f,l*.2f});
     for(float t=1.5f;t<l;t+=4.2f){
      auto q=mix(a,b,t/l);
      m.box(q+Y*(h-.107f),r,min(w*.8f,1.64f),.084f,.22f,fluoro);
      m.light(q+Y*2.52f,vec3(.55,.65,.68),5);
      if(!tube)for(float s:{-1.f,1.f})m.box(q+u*s+Y*h*.5f,r,.11f,h,.108f,chrome);
     }
    }
   }
  }
  subways.bake();elevated.bake();
 }
};
