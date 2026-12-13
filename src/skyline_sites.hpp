#pragma once

// Supplement the photographic shells with a few surveyed building outlines.
// These carry their own block IDs and levels. The forms above the footprints
// are reconstructions, so they never need an invented photographic skin.
namespace landmark_detail {
struct Site {
 enum Type {Planter,PlusTower,PlusPodium,Henderson,CheungKongII,Palace,PalacePodium};
 static constexpr int firstLayer=256;

 static vec3 middle(const Feature&f){
  vec3 c(0);
  for(auto p:f.p)c+=p;
  return horiz(c/float(f.p.size()));
 }
 static void roof(Mesh&m,const Feature&f,float h,Paint paint){
  auto p=f.p;
  for(auto&v:p)v.y=h;
  m.polygon(p,{},paint);
 }
 static void wall(Mesh&m,vec3 a,vec3 b,float base,float top,Paint paint,float bays=1,float floors=1){
  m.quad(at(a,base),at(b,base),at(b,top),at(a,top),paint,{0,0},{bays,floors});
 }

 static void planter(Mesh&m,const Feature&f){
  // The Galleria's little outlying footprint coincides with the Findlay
  // Path shrub bed (OSM 829557876). Extruding its recorded upper level
  // suspends a concrete box six metres above the sloping pedestrian path.
  auto soil=f.p;
  for(auto&p:soil)p=db.floorPoint(p,.34f);
  m.polygon(soil,{},0x413931);
  auto a=soil.back();
  for(auto b:soil){
   m.quad(a-Y*.65f,b-Y*.65f,b,a,{0x938776,STONE},{0,0},{dist(a,b)*.65f,.4f});
   m.bar(a,b,.14f,.22f,{0xc2b7ab,SLAB});
   a=b;
  }
  RNG rng(f.id);
  for(int j=0;j<14;j++)for(int k=0;k<4;k++){
   float t=(j+rng.range(.23f,.78f))/14;
   auto p=mix(mix(soil[0],soil[1],t),mix(soil[3],soil[2],t),(k+.5f)*.25f);
   float h=rng.range(.35f,.85f);
   auto leaf=Paint(rgb(0x46603c)*rng.range(.72f,1.3f),LEAF);
   auto r=forward(rng.f()*PI);
   m.rect(p+Y*h*.46f,r*.93f,Y*h*1.35f,leaf);
   m.rect(p+Y*h*.46f,out(r)*.89f,Y*h*1.28f,leaf);
   m.rect(p+Y*h*.83f,r*.93f,out(r)*.88f,leaf);
  }
 }

 // West Kowloon. Keep the low masses and tower separate so no automated
 // window field breaks the large, ribbed museum walls into tiny offices.
 static void podium(Mesh&m,const Feature&f,int level,bool plus){
  float base=f.a-3.5f,y=f.b,sill=f.a+(plus?6.9f:2.7f);
  roof(m,f,y,plus?Paint(0x6a766a,SLAB):Paint(0xbfb5a4,STONE));
  auto a=f.p.back();
  for(auto b:f.p){
   float w=dist(a,b);
   vec3 r=unit(horiz(a-b)),n=out(r);
   wall(m,b,a,base,f.a+.2f,{0x575958,CONCRETE},w*.25f,1);
   wall(m,b,a,f.a+.2f,sill,{0x395058,TOWER,.11f},max(1.f,round(w/1.94f)),1);
   wall(m,b,a,sill,y,plus?Paint(0x415853,METAL):Paint(0xa18b6e,STONE),w*.2f,(y-sill)*.24f);
   wall(m,b+n*.06f,a+n*.06f,y-.54f,y,{0x777e70,METAL});
   if(level&&w>2){
    int bays=max(1,int(round(w/5.38f)));
    for(int i=0;i<bays;i++){
     auto p=mix(b,a,(i+.5f)/bays);
     m.box(at(p,(sill+base)*.5f),r,.47f,sill-base,.67f,{0x7d807c,CONCRETE});
    }
    m.box(at((a+b)*.5f+n*.19f,sill),r,w,.35f,.94f,{0x5d6866,METAL});
    if(plus){
     int ribs=max(1,int(round(w/.89f)));
     for(int i=0;i<ribs;i++){
      auto p=mix(b,a,(i+.5f)/ribs);
      m.rect(at(p+n*.085f,(y+sill)*.5f),r*.27f,Y*(y-sill),{0x283c39,METAL});
     }
    }
   }
   a=b;
  }
 }

 static void tower(Mesh&m,const Feature&f,int level){
  const float y=f.b;
  roof(m,f,y,{0x3e5554,METAL});
  auto a=f.p.back();
  for(auto b:f.p){
   float w=dist(a,b);
   vec3 r=unit(horiz(a-b)),n=out(r);
   float bays=max(1.f,round(w/1.54f));
   wall(m,b,a,f.a,y,{0x334f4e,TOWER,.48f},bays,f.flags);
   int courses=level?int(f.flags):9;
   float step=(y-f.a)/courses;
   for(int j=0;j<courses;j++){
    float h=f.a+(j+1)*step;
    wall(m,b+n*.12f,a+n*.12f,h-step*.39f,h,{0x374b48,METAL});
    if(level)wall(m,b+n*.16f,a+n*.16f,h-.18f,h,{0x526862,METAL});
   }
   if(level){
    int ribs=int(bays)*2;
    for(int j=0;j<ribs;j++){
     auto p=mix(b,a,(j+.5f)/ribs);
     m.rect(at(p+n*.22f,(y+f.a)*.5f),r*.19f,Y*(y-f.a),{0x293d39,METAL});
    }
   }
   a=b;
  }
 }

 // The harbour-facing LED facade displays an original, deterministic wave
 // field. No third-party artwork or advertising is embedded in the model.
 static void media(Mesh&m,bool close){
  const vec3 a(-613.74f,0,2018.61f),b(-503.98f,0,2010.96f);
  auto r=unit(b-a),n=out(r);
  float phase=float(hash32(seed)%100)/100.f;
  // The gaps between individual LED strips alias badly across the
  // harbour. There, join the same colour stops into a continuous surface.
  int columns=close?84:34;
  for(int i=0;i<columns+int(!close);i++){
   float t=(i+(close?.5f:0.f))/columns;
   auto p=mix(a,b,t)+n*(close?.36f:.8f);
   float wave=.49f+.13f*sin(8*t+phase)+.055f*cos(15*t);
   float wave2=wave+.095f+.041f*sin(13*t);
   auto c=mix(rgb(0x337afc),rgb(0x47e2df),.5f+.5f*cos(t*5));
   auto d=mix(rgb(0xff5d73),rgb(0xffad52),.5f+.5f*sin(t*4.4f));
   float width=close?dist(a,b)*.405f/columns:0;
   u32 j=m.v.size();
   auto knot=[&](float v,vec3 colour,float strength){
    auto q=at(p,33.9f+v*67.92f);
    Paint c(colour,PLAIN,strength*(close?.74f:.57f));
    m.vertex(q-r*width,n,{0,0},c);
    if(close)m.vertex(q+r*width,n,{0,0},c);
   };
   knot(0,c,.36f);knot(wave-.18f,c,1.15f);knot(wave,c,3.54f);
   knot(wave2,d,2.4f);knot(wave2+.16f,d,.75f);knot(1,rgb(0x543a89),.58f);
   if(close)for(int k=0;k<5;k++,j+=2)m.idx.insert(m.idx.end(),{j,j+1,j+3,j,j+3,j+2});
   else if(i)for(int k=0;k<5;k++,j++)m.idx.insert(m.idx.end(),{j-6,j,j+1,j-6,j+1,j-5});
  }
 }

 static void palace(Mesh&m,const Feature&f,int level){
  auto c=middle(f);
  auto point=[&](vec3 p,float h){
   float t=(h-f.a)/(f.b-f.a);
   return at(mix(c,p,.805f+.195f*t),h);
  };
  auto a=f.p.back();
  for(auto b:f.p){
   float w=dist(a,b);
   vec3 n=out(unit(horiz(a-b)));
   int rows=level?10:4;
   for(int i=0;i<rows;i++){
    float lo=mix(f.a,f.b,float(i)/rows),hi=mix(f.a,f.b,float(i+1)/rows);
    vec3 tint=mix(rgb(0xac8c6a),rgb(0xdac29b),float(i)/rows);
    m.quad(point(b,lo),point(a,lo),point(a,hi),point(b,hi),{tint,METAL,.083f});
    if(level)m.quad(point(b,hi-.11f)+n*.048f,point(a,hi-.11f)+n*.048f,
                    point(a,hi)+n*.048f,point(b,hi)+n*.048f,0x806248);
   }
   if(w>12){
    int slats=max(1,int(round(w/(level?1.26f:5.2f))));
    for(int i=0;i<slats;i++){
     auto p=mix(b,a,(i+.5f)/slats);
     auto d=(a-b)*(level?.098f:.045f)/float(slats);
     m.quad(point(p-d,f.a)+n*.08f,point(p+d,f.a)+n*.08f,
            point(p+d,f.b)+n*.08f,point(p-d,f.b)+n*.08f,{0x905e40,METAL});
    }
   }
   if(w>40){
    auto l=mix(b,a,.34f),r=mix(b,a,.69f),bias=n*.18f;
    m.quad(point(l,21)+bias,point(r,21)+bias,point(r,32)+bias,point(l,32)+bias,{0x36434b,TOWER,.18f},{0,0},{8,2});
   }
   a=b;
  }
  roof(m,f,f.b,{0xc0ad8e,SLAB});
 }

 static void office(Mesh&m,const Feature&f,int level,bool flowing){
  // The Henderson uses the actual rounded outline. Sweep it through a
  // recessed entrance, a folded waist and the curved glass crown. The
  // adjacent Cheung Kong Center II has straight, chamfered elevations.
  auto c=middle(f);
  auto point=[&](vec3 p,float t){
   float h=f.a+(f.b-f.a)*t;
   if(!flowing)return at(p,h);
   float angle=atan2(p.z-c.z,p.x-c.x);
   float s=1-.19f*max(0.f,1.f-t*9)-.159f*max(0.f,1.f-(1.f-t)*12);
   s-=.036f*sq(sin(2*angle+5*t))+.042f*exp(-sq((t-.495f)*15));
   return at(mix(c,p,s),h);
  };
  auto edge=flowing?Paint(0xc5d7d8,METAL):Paint(0x5f7983,METAL);
  auto glass=flowing?Paint(0x7da7bb,TOWER,.112f):Paint(0x618b99,TOWER,.13f);
  auto ring=f.p;
  for(auto&p:ring)p=point(p,1);
  m.polygon(ring,{},edge);
  float offset=0;
  auto a=f.p.back();
  for(auto b:f.p){
   float w=dist(a,b),bays=max(1.f,round(w/1.68f));
   auto r=unit(horiz(a-b)),n=out(r);
   int count=flowing?(level?17:8):1;
   for(int i=0;i<count;i++){
    float lo=float(i)/count,hi=float(i+1)/count;
    auto u=point(b,lo),v=point(a,lo),s=point(a,hi),t=point(b,hi);
    m.quad(u,v,s,t,glass,{offset,(1-hi)*f.flags},{offset+bays,(1-lo)*f.flags});
    if(flowing&&(i==count-1||i==0||i==count/2||level)){
     float depth=i==count/2?.76f:.22f;
     auto bias=n*.09f;
     m.quad(t+bias-Y*depth,s+bias-Y*depth,s+bias,t+bias,edge);
    }
    if(!flowing&&w>3){
     int fins=max(2,int(round(w/(level?1.68f:5.f))));
     for(int j=0;j<fins;j++){
      auto p=mix(u,v,(j+.5f)/fins);
      m.rect(at(p+n*.105f,(f.b+f.a)*.5f),r*(level?.12f:.26f),Y*(f.b-f.a),edge);
     }
     for(float y:{16.5f,97.3f,192.7f,201.4f})
      wall(m,b+n*.12f,a+n*.12f,y-.98f,y,{0x415c6c,METAL,.08f});
    }
   }
   if(level){
    auto u=point(b,0),v=point(a,0);
    wall(m,u,v,f.a-1.6f,f.a+.07f,{0x707575,STONE},bays,1);
    if(w>2.65f){
     auto p=(u+v)*.5f+n*.35f;
     m.box(p+Y*1.61f,r,min(3.1f,w),3.22f,.13f,{0x333e47,GLASS});
     m.box(p+Y*3.4f,r,min(3.4f,w),.27f,1.6f,edge);
    }
   }
   offset+=bays;
   a=b;
  }
 }

 static Mesh build(const Feature&f,int level){
  Mesh m;
  switch(f.sub){
  case Planter:planter(m,f);break;
  case PlusTower:tower(m,f,level);break;
  case PlusPodium:case PalacePodium:podium(m,f,level,f.sub==PlusPodium);break;
  case Palace:palace(m,f,level);break;
  case Henderson:case CheungKongII:office(m,f,level,f.sub==Henderson);break;
  default:throw std::runtime_error("Unknown landmark site");
  }
  return m;
 }
};
} // namespace landmark_detail
