#pragma once
namespace mobility {
namespace detail {
// Ambient launches and tugs share the water with the passenger simulation.
// Use the four horizontal separating axes of each pair of hulls, not an
// oversized exclusion circle that would clear boats from adjacent berths.
struct ReservedHull {
 vec3 p,axis;
 float length,beam;
 bool overlaps(vec3 other,vec3 f,float l,float w)const{
  vec3 d=horiz(other-p);
  if(len2(d)>sq(length+l+2))return false;
  float c=abs(dot(axis,f)),s=abs(dot(axis,out(f)));
  return abs(dot(d,axis))<length+l*c+w*s+.5f&&abs(dot(d,out(axis)))<beam+w*c+l*s+.5f&&
         abs(dot(d,f))<l+length*c+beam*s+.5f&&abs(dot(d,out(f)))<w+beam*c+length*s+.5f;
 }
};
inline vector<ReservedHull> passengerTraffic;
}
inline void beginPassengerTraffic(){detail::passengerTraffic.clear();}
inline void reserveFerry(vec3 centre,vec3 axis,float length,float beam){
 detail::passengerTraffic.push_back({centre,unit(horiz(axis)),length*.5f,beam*.5f});
}
namespace detail {
enum Boat { Ferry, Cat, Tug, Junk, Launch, Lighter, BoatCount };
struct Dimensions {float length,beam,height;};
inline constexpr Dimensions hulls[]={{33.6f,9.1f,12},{28.4f,8.4f,10},{16.6f,6.35f,10},
                                     {25.4f,6.66f,21},{11.6f,3.54f,5},{47.f,12.f,14}};
struct Knot {vec2 p,heading;float t;};
struct Pose {vec3 p,f;float speed;};
struct Voyage {
 Boat kind;
 float phase,cycles;
 vector<Knot> path;
 vec3 lo{1e6f},hi{-1e6f};
 Pose sample(float seconds)const{
  float t=fract((seconds+phase)*(cycles/3600.f));
  bool reverse=false;
  float duration=3600.f/cycles;
  if(kind==Ferry){
   // Double-ended ferries brake, dwell and depart from the opposite end;
   // only the wake and navigation lights reverse. The hull never spins.
   reverse=t>=.5f;t=reverse?1-t:t;
   t=clamp((t-.025f)/.45f,0.f,1.f);
   duration*=.45f;
  }
  auto it=std::lower_bound(path.begin()+1,path.end()-1,t,[](const Knot&a,float b){return a.t<b;});
  auto&a=it[-1];auto&b=*it;
  float u=(t-a.t)/(b.t-a.t);
  vec2 point=mix(a.p,b.p,u),dir=mix(a.heading,b.heading,u);
  float speed=length(b.p-a.p)/((b.t-a.t)*duration);
  if(kind==Ferry&&(t==0||t==1))speed=0;
  return {xyz(point,.69f),unit(xyz(dir)),reverse?-speed:speed};
 }
};
inline const vector<Voyage>& fleet(){
 static const vector<Voyage> voyages=[]{
  auto file=slurp("data/mobility.hk");Reader r(file);
  if(r.get<u32>()!=0x314d4b48u)throw std::runtime_error("Invalid harbour lanes");
  vector<Voyage> list(r.get<u16>());
  for(auto&v:list){
   int type=r.get<u8>();v.cycles=r.get<u8>();v.phase=r.get<u16>();
   int n=r.get<u16>();
   if(type>=BoatCount||!v.cycles||n<3)throw std::runtime_error("Invalid vessel");
   v.kind=Boat(type);
   v.path.resize(n);
   float last=-1;
   for(auto&k:v.path){
    k.p.x=r.get<float>();k.p.y=r.get<float>();k.t=r.get<float>();
    if(!(last<k.t&&k.t<=1))throw std::runtime_error("Invalid sailing time");
    last=k.t;
    v.lo=min(v.lo,xyz(k.p));v.hi=max(v.hi,xyz(k.p));
   }
   if(v.path.front().t!=0||last!=1)throw std::runtime_error("Incomplete sailing");
   // Average unit tangents, not raw segment vectors. Long straights in the
   // source must not overpower adjacent short turning arcs.
   for(int i=0;i<n;i++){
    auto&k=v.path[i];
    vec2 a=v.path[i?i-1:v.kind==Ferry?0:n-2].p;
    vec2 b=v.path[i+1<n?i+1:v.kind==Ferry?n-1:1].p;
    k.heading=flat(unit(unit(xyz(k.p-a),vec3(0))+unit(xyz(b-k.p),vec3(0))));
   }
   float span=hulls[type].length*.6f;
   v.lo-=vec3(span,1,span);v.hi+=vec3(span,hulls[type].height+2,span);
  }
  return list;
 }();
 return voyages;
}

inline const Paint ivory(0xeee8d7,PLAIN,.083f),marineGlass(0x102733,GLASS,.024f);
inline const Paint timber(0x894327),orange(0xe65a21,PLAIN,.155f);
struct Ship:Frame {
 Boat kind;
 u32 id;
 int lod;
 float time,dir;
 Ship(Mesh&m,Pose pose,Boat type,u32 key,int level,float clock):
  Frame(m,pose.p,pose.f),kind(type),id(key),lod(level),time(clock),dir(pose.speed<0?-1.f:1.f){
  float phase=float(key%137);
  p.y+=(kind==Launch?.126f:.065f)*sin(clock*1.41f+phase)+.034f*sin(clock*2.15f+phase);
 }
 // Hull stations run stern to bow, with a sheer line and flared topsides.
 struct Section {float z,x,y;};
 void hull(std::initializer_list<Section> sections,Paint paint,Paint deck,float shift=0){
  const auto&first=*sections.begin();
  for(auto it=sections.begin()+1;it!=sections.end();it++){
   auto&a=it[-1];auto&b=*it;
   for(float s:sides){
    auto lower=[&](Section q){return pt(shift+s*q.x*.736f,-.58f,q.z*.935f);};
    auto rim=[&](Section q){return pt(shift+s*q.x,q.y,q.z);};
    auto belt=[&](Section q){return mix(lower(q),rim(q),.362f);};
    auto u=rim(a),v=rim(b);
    if(lod>=2){
     m.quad(lower(a),lower(b),belt(b),belt(a),0x642e27);
     m.quad(belt(a),belt(b),v,u,paint);
     m.bar(u,v,.142f,.131f,tyre);
    }else m.quad(lower(a),lower(b),v,u,paint);
   }
   m.quad(pt(shift-a.x,a.y,a.z),pt(shift+a.x,a.y,a.z),pt(shift+b.x,b.y,b.z),pt(shift-b.x,b.y,b.z),deck);
  }
  for(auto q:{first,*(sections.end()-1)}){
   m.quad(pt(shift-q.x*.736f,-.58f,q.z*.935f),pt(shift+q.x*.736f,-.58f,q.z*.935f),
          pt(shift+q.x,q.y,q.z),pt(shift-q.x,q.y,q.z),paint);
  }
 }
 // Frustum with independently sloped bow, stern and side windows.
 struct Level {float y,x,back,front;};
 void tier(Level a,Level b,Paint paint,bool cap=false){
  for(float s:sides){
   m.quad(pt(s*a.x,a.y,a.back),pt(s*a.x,a.y,a.front),pt(s*b.x,b.y,b.front),pt(s*b.x,b.y,b.back),paint);
   float za=s>0?a.front:a.back,zb=s>0?b.front:b.back;
   m.quad(pt(-a.x,a.y,za),pt(a.x,a.y,za),pt(b.x,b.y,zb),pt(-b.x,b.y,zb),paint);
  }
  if(cap)m.rect(pt(0,b.y,(b.back+b.front)*.5f),r*(b.x*2),f*(b.front-b.back),paint);
 }
 void nav(float x,float y,float z,float mast){
  for(float s:sides){
   Paint light=s*dir>0?Paint(0x21ff85,PLAIN,2.1f):red;
   float size=lod>=2?.185f:lod?.34f:.76f;
   box(s*x,y,z,size,size,size,light);
   if(lod==3)m.light(pt(s*x,y,z),light.c*.41f,2.87f);
  }
  box(0,mast,z,.274f,.263f,.278f,white);
 }
 void radio(float z,float bottom,float top){
  box(0,(bottom+top)*.5f,z,.114f,top-bottom,.119f,ivory);
  if(!lod)return;
  box(0,top-.773f,z,1.841f,.088f,.138f,ivory);
  if(lod>=2){
   m.box(pt(0,top-.481f,z),forward(time*1.63f),1.465f,.111f,.186f,ivory);
   m.bar(pt(0,top-.735f,z),pt(.886f,bottom,z),.045f,.043f,steel);
   m.bar(pt(0,top-.735f,z),pt(-.886f,bottom,z),.045f,.043f,steel);
  }
 }
 void ring(vec3 c,float radius,bool life){
  int steps=life?12:10;
  vec3 prev=Y;
  for(int j=1;j<=steps;j++){
   float t=2*PI*j/steps;
   vec3 next=Y*cos(t)+f*sin(t);
   Paint col=life?(j%3==0?ivory:orange):tyre;
   m.quad(c+prev*radius,c+next*radius,c+next*(radius*.614f),c+prev*(radius*.614f),col);
   prev=next;
  }
 }
 void rail(vec3 a,vec3 b,int count,Paint color){
  m.bar(a+Y*.836f,b+Y*.836f,.066f,.065f,color);
  if(lod<3)return;
  m.bar(a+Y*.408f,b+Y*.408f,.046f,.043f,color);
  for(int i=0;i<=count;i++){
   vec3 q=mix(a,b,float(i)/count);m.bar(q,q+Y*.866f,.051f,.054f,color);
  }
 }
 void ferry();
 void express(bool launch);
 void work(bool cargo);
 void junk();
 void draw(){
  switch(kind){
   case Ferry:ferry();break;
   case Launch:case Cat:express(kind==Launch);break;
   case Tug:case Lighter:work(kind==Lighter);break;
   case Junk:junk();break;
   default:break;
  }
  if(!lod){
   // At skyline distances individual mullions would be subpixel. Keep a
   // strip of lit windows and the opposite-colour navigation lamps.
   for(float s:sides){
    switch(kind){
     case Ferry:side(s,3.813f,6.177f,0,20.642f,.329f,warm);break;
     case Cat:side(s,4.047f,3.543f,-1.993f,18.42f,.299f,warm);break;
     case Junk:side(s,2.436f,3.899f,-2.047f,11.917f,.221f,warm);break;
     case Launch:side(s,1.429f,2.388f,-.516f,4.496f,.184f,warm);break;
     case Tug:side(s,2.553f,4.599f,1,4.49f,.233f,warm);break;
     case Lighter:side(s,4.475f,8.35f,-16,4.684f,.266f,warm);break;
     default:break;
    }
   }
  }
 }
};

inline void Ship::ferry(){
 bool near=lod>=2;
 Paint green(id%2?0x0d684a:0x146347,METAL,.083f);
 if(lod)hull({{-16.8f,.42f,2.25f},{-15.54f,2.43f,2.06f},{-13.29f,3.98f,1.87f},
              {-9.58f,4.55f,1.74f},{9.58f,4.55f,1.74f},{13.29f,3.98f,1.87f},
              {15.54f,2.43f,2.06f},{16.8f,.42f,2.25f}},green,0x645542);
 else hull({{-16.8f,1.12f,2.11f},{-11.f,4.53f,1.8f},{11.f,4.53f,1.8f},{16.8f,1.12f,2.11f}},green,timber);
 // Open gangways on the lower saloon and a glazed gallery above. The
 // wheelhouses are duplicated because this boat works in both directions.
 for(int upper=0;upper<2;upper++){
  float y=upper?4.305f:1.75f,l=upper?11.27f:12.48f,w=upper?3.768f:3.93f;
  float sill=y+.748f,top=y+2.145f;
  box(0,y+.362f,0,w*2,.772f,l*2,upper?ivory:green);
  box(0,top+.115f,0,w*2+.224f,.272f,l*2+.153f,ivory);
  box(0,top+.266f,0,w*2+.433f,.124f,l*2+.41f,green);
  if(!near)box(0,(sill+top)*.5f,0,w*2-.059f,top-sill,l*2-.05f,marineGlass);
  else{
   box(0,y+1.273f,0,2.614f,2.364f,6.927f,ivory);
   for(float s:sides){
    if(upper)m.pane(pt(s*w,(sill+top)*.5f,0),s*f*(2*l),Y*(top-sill),pane);
    m.pane(pt(0,(sill+top)*.5f,s*l),-s*r*(2*w),Y*(top-sill),pane);
    box(s*(w-.94f),top-.061f,0,.179f,.075f,l*1.94f,warm);
    if(lod==2){
     box(s*2.612f,y+.979f,0,1.046f,.529f,18.614f,0x69402d);
     continue;
    }
    for(int j=0;j<12;j++){
     float z=(j-5.5f)*1.772f;
     box(s*2.438f,y+.878f,z,2.037f,.667f,.095f,{0x894327,PLAIN,.196f});
     if(lod==3)box(s*2.438f,y+.577f,z+.144f,2.04f,.099f,.558f,timber);
     if(hash32(id+j+upper*32+(s>0?16:0))%3==0){
      box(s*3.145f,y+1.01f,z+.23f,.402f,.526f,.283f,j%2?0x416476:0xb18466);
      m.tube(pt(s*3.145f,y+1.257f,z+.23f),pt(s*3.145f,y+1.49f,z+.23f),.124f,.097f,0x604536,6);
     }
    }
   }
  }
  if(!lod)continue;
  for(float s:sides){
   int bays=near?16:10;
   // Vertical mullions with varnished timber rail and light under the eave.
   side(s,w+.036f,sill-.067f,0,2*l,.126f,timber);
   for(int j=0;j<=bays;j++){
    float z=mix(-l,l,float(j)/bays);
    if(lod==3)box(s*w,(sill+top)*.5f,z,.141f,top-sill,.121f,ivory);
    else side(s,w+.043f,(sill+top)*.5f,z,near?.145f:.182f,top-sill,ivory);
    if(j==bays)break;
    float mid=z+l/bays;
    side(s,w+.086f,top-.119f,mid,l*1.49f/bays,.087f,{0xffe6ae,PLAIN,1.163f});
    if(lod==3){
     float off=l/bays;
     m.bar(pt(s*w,top-.304f,z),pt(s*w,top,mid-off*.45f),.092f,.126f,ivory);
     m.bar(pt(s*w,top-.304f,z+2*off),pt(s*w,top,mid+off*.45f),.092f,.126f,ivory);
    }
   }
   for(float x:{-2.33f,-.786f,.786f,2.33f})
    end(s,x,(sill+top)*.5f,l+.07f,.141f,top-sill,ivory);
   if(lod==3){
    for(float z:{-8.68f,8.68f})ring(pt(s*(w+.141f),sill-.13f,z),.398f,true);
    if(upper){
     side(s,w+.057f,y+.282f,0,5.121f,.53f,green);
     m.text(pt(s*(w+.089f),y+.286f,0),s*f,Y,.425f,"香 港    HONG KONG",{0xfff9e2,LABEL,.28f},4.75f);
    }else{
     for(float z:{-8.866f,-4.823f,0.f,4.823f,8.866f}){
      m.bar(pt(s*4.63f,1.35f,z),pt(s*4.55f,1.855f,z),.063f,.066f,tyre);
      ring(pt(s*4.64f,1.328f,z),.417f,false);
     }
    }
   }
  }
 }
 for(float s:sides){
  // Green bridge wings at each end with a projecting white visor.
  box(0,4.236f,s*12.768f,5.927f,.221f,3.731f,ivory);
  box(0,4.665f,s*12.519f,4.215f,.881f,2.662f,green);
  box(0,5.592f,s*12.526f,4.256f,1.038f,2.624f,marineGlass);
  box(0,6.166f,s*12.54f,4.689f,.187f,3.007f,ivory);
  if(!lod)continue;
  for(int j=-2;j<=2;j++)end(s,j*1.038f,5.584f,13.868f,.113f,1.018f,ivory);
  end(s,0,5.983f,13.921f,3.616f,.068f,warm);
  for(float a:sides){
   m.bar(pt(a*2.766f,1.875f,s*13.421f),pt(a*2.766f,4.163f,s*13.421f),.139f,.134f,ivory);
   rail(pt(a*3.862f,1.924f,s*12.709f),pt(a*.391f,2.25f,s*16.734f),4,ivory);
   if(near){
    rail(pt(a*2.913f,4.315f,s*11.163f),pt(a*2.913f,4.315f,s*14.522f),3,ivory);
    box(a*2.114f,5.589f,s*12.544f,.109f,1.03f,.104f,ivory);
   }
  }
  if(near){
   rail(pt(-2.911f,4.315f,s*14.522f),pt(2.911f,4.315f,s*14.522f),6,ivory);
   end(s,0,4.687f,13.868f,1.434f,.483f,0x184d39);
   m.text(pt(0,4.695f,s*13.894f),-s*r,Y,.343f,"HK  "+to_string(id%900+100),{0xf6eede,LABEL,.217f},1.337f);
   for(float a:sides){
    box(a*1.462f,2.361f,s*14.468f,.264f,.642f,.246f,trim);
    box(a*1.462f,2.675f,s*14.468f,.381f,.104f,.352f,trim);
   }
  }
 }
 // Crown the roof transversely rather than using a flat lid.
 if(lod){
  for(int i=0;i<=6;i++){
   float t=i/3.f-1,y=7.231f-.44f*t*t;
   vec3 n=unit(Y+r*(t*.26f));
   strip(pt(t*3.946f,y,-11.387f),pt(t*3.946f,y,11.387f),n,n,ivory,i==0);
  }
  for(int i=1;i<=6;i++){
   float t=i/3.f-1,y=7.231f-.44f*t*t;
   for(float s:sides){
    float a=t-1.f/3;
    m.tri(pt(0,6.779f,s*11.387f),pt(a*3.946f,7.231f-.44f*a*a,s*11.387f),pt(t*3.946f,y,s*11.387f),ivory);
   }
  }
  for(float s:sides){
   box(s*2.88f,7.083f,0,.759f,.212f,11.11f,ivory);
   if(lod==3)for(int j=-3;j<=3;j++)box(s*2.882f,7.205f,j*1.634f,.806f,.244f,1.421f,0xcacbc1);
   box(0,8.672f,s*8.331f,.129f,3.081f,.127f,ivory);
   box(0,9.726f,s*8.331f,2.356f,.099f,.113f,ivory);
   if(near){
    m.bar(pt(0,10.15f,s*8.331f),pt(0,11.14f,0),.036f,.039f,trim);
    m.bar(pt(0,10.15f,s*8.331f),pt(0,6.299f,s*13.734f),.036f,.039f,trim);
   }
  }
 }
 if(near){
  m.tube(pt(0,7.052f,0),pt(0,9.761f,0),1.122f,1.013f,trim,14);
  m.tube(pt(0,9.631f,0),pt(0,9.817f,0),1.092f,1.092f,tyre,14);
  for(float s:sides){
   auto center=pt(s*1.093f,8.685f,0);
   for(int i=0;i<10;i++){
    auto star=[&](int j){return center+(Y*cos(PI*j/5.f)+f*sin(PI*j/5.f))*(j%2?.288f:.675f);};
    m.tri(center,star(i),star(i+1),ivory);
   }
  }
 }else box(0,8.391f,0,1.944f,2.817f,2.07f,trim);
 radio(0,9.818f,11.986f);
 nav(3.932f,6.825f,0,11.986f);
}

inline void Ship::express(bool launch){
 constexpr u32 colours[]={0xb61c35,0x0d7099,0x152f52,0xc54623,0x15836d};
 Paint accent(colours[id%5],METAL,.078f);
 if(launch){
  hull({{-5.8f,1.42f,1.09f},{-3.78f,1.75f,.99f},{2.314f,1.77f,1.092f},
        {4.43f,1.184f,1.43f},{5.8f,.05f,1.706f}},accent,ivory);
  tier({1,1.543f,-3.727f,3.669f},{1.61f,1.48f,-3.513f,3.002f},ivory);
  tier({1.61f,1.48f,-3.513f,3.002f},{2.684f,1.351f,-3.599f,1.862f},marineGlass);
  box(0,2.756f,-.816f,3.065f,.163f,6.179f,ivory);
  if(lod){
   for(float s:sides){
    for(int j=0;j<5;j++)
     m.bar(pt(s*1.49f,1.612f,-3.45f+j*1.538f),pt(s*1.365f,2.703f,-3.454f+j*1.323f),.081f,.082f,ivory);
    rail(pt(s*1.643f,1.111f,2.153f),pt(s*.082f,1.723f,5.755f),4,steel);
    side(s,1.503f,1.433f,-.437f,4.76f,.071f,accent);
    side(s,1.392f,2.55f,-.716f,5.53f,.046f,warm);
    box(s*.568f,.691f,-5.875f,.438f,.942f,.674f,trim);
    box(s*.568f,1.19f,-5.89f,.516f,.229f,.689f,0x252c34);
    end(-1,s*.568f,1.13f,6.253f,.401f,.038f,red);
    m.bar(pt(s*1.484f,1.612f,-3.521f),pt(s*1.354f,2.706f,-3.618f),.088f,.094f,ivory);
    m.bar(pt(s*.486f,1.615f,-3.536f),pt(s*.486f,2.699f,-3.632f),.081f,.082f,ivory);
    rail(pt(s*1.397f,1.14f,-5.715f),pt(s*1.631f,1.086f,-3.784f),3,steel);
    if(lod>=2){
     ring(pt(s*1.586f,1.691f,-3.71f),.316f,true);
     box(s*.944f,1.302f,-4.199f,.682f,.448f,.526f,0x26445d);
    }
   }
   end(-1,0,2.547f,3.64f,2.593f,.071f,warm);
   m.bar(pt(0,1.631f,3.012f),pt(0,2.685f,1.888f),.072f,.083f,ivory);
  }
  radio(-.413f,2.814f,4.516f);
  nav(1.47f,2.895f,-.413f,4.516f);
  return;
 }
 for(float s:sides){
  hull({{-14.2f,.887f,1.498f},{-9.16f,1.189f,1.48f},{8.277f,1.17f,1.52f},
        {12.185f,.824f,1.927f},{14.2f,.04f,2.471f}},accent,ivory,s*2.961f);
 }
 box(0,1.541f,-1.471f,8.162f,.386f,24.859f,ivory);
 tier({1.65f,4.062f,-13.091f,11.337f},{2.459f,4.132f,-12.631f,10.586f},ivory);
 tier({2.459f,4.132f,-12.631f,10.586f},{3.831f,3.89f,-12.631f,8.362f},marineGlass);
 tier({3.831f,3.89f,-12.631f,8.362f},{4.234f,3.914f,-12.663f,8.176f},ivory,true);
 tier({4.235f,3.51f,-10.842f,7.877f},{4.771f,3.485f,-9.716f,7.282f},accent);
 tier({4.771f,3.485f,-9.716f,7.282f},{5.952f,3.169f,-8.836f,5.925f},marineGlass);
 tier({5.952f,3.169f,-8.836f,5.925f},{6.242f,3.162f,-8.531f,5.91f},ivory,true);
 for(float s:sides){
  auto q=[&](float x,float y,float z){return pt(s*x,y,z);};
  m.quad(q(4.151f,1.804f,-12.8f),q(4.168f,1.985f,9.575f),
         q(4.182f,2.119f,7.623f),q(4.19f,2.432f,-12.655f),accent);
  if(!lod)continue;
  for(int j=0;j<=9;j++){
   float z=-12.58f+2.538f*j;
   m.bar(q(4.14f,2.46f,z),q(3.897f,3.835f,z-.455f),.127f,.141f,ivory);
   if(j<=6){
    float z=-9.45f+j*2.764f;
    m.bar(q(3.49f,4.771f,z),q(3.193f,5.966f,mix(-8.774f,5.812f,j/6.f)),.124f,.126f,ivory);
    side(s,3.224f,5.819f,-7.55f+j*2.025f,1.627f,.073f,warm);
   }
   if(j<=7)side(s,3.944f,3.652f,z+1.134f,2.167f,.063f,warm);
  }
  box(s*2.243f,6.556f,-3.879f,1.026f,.591f,5.237f,0xcdc9b9);
  if(lod>=2){
   rail(q(3.907f,1.739f,10.774f),q(2.961f,2.476f,14.18f),4,steel);
   rail(q(3.899f,4.243f,-12.55f),q(3.899f,4.243f,8.017f),15,ivory);
   m.text(q(4.174f,2.047f,-7.21f),s*f,Y,.273f,"香港   HONG KONG",{0xfaf5e9,LABEL,.19f},5.217f);
   for(int j=0;j<3;j++)ring(q(4.164f,1.428f,-9.38f+j*6.37f),.419f,false);
  }
 }
 if(lod)for(int j=-2;j<=2;j++){
  m.bar(pt(j*1.313f,4.762f,7.304f),pt(j*1.262f,5.944f,5.96f),.076f,.108f,ivory);
  m.bar(pt(j*1.537f,2.456f,10.617f),pt(j*1.503f,3.858f,8.376f),.079f,.111f,ivory);
 }
 radio(1.056f,6.219f,9.618f);
 nav(3.187f,6.292f,1.056f,9.618f);
}

inline void Ship::work(bool cargo){
 Paint cabin(cargo?0xe3e5d6:0xffb530,METAL,.134f);
 float z=cargo?-16.f:1.f,y=cargo?3.264f:1.824f,x=cargo?4.18f:2.271f;
 if(cargo){
  hull({{-23.5f,4.724f,3.367f},{-21.186f,6,3.232f},{17.12f,6,3.232f},
        {21.669f,4.325f,3.624f},{23.5f,.61f,4.295f}},0x193c4b,0x79675e);
  constexpr u32 freight[]={0x8c4334,0x337171,0x325181,0x9f4b2d,0xbcaaa0,0x9c3634};
  for(int j=0;j<4;j++)for(int i=0;i<4;i++){
   float cx=(i-1.5f)*2.534f,cz=-7.971f+j*6.24f;
   int levels=1+int(hash32(j*4+id+i)%2);
   if(!lod){
    box(cx,y+levels*1.235f,cz,2.497f,levels*2.47f,6.137f,freight[hash32(j*4+id+i)%6]);
    continue;
   }
   for(int layer=0;layer<levels;layer++){
    Paint tint(freight[hash32(j*4+id+i+layer*16)%6],METAL);
    float cy=y+layer*2.494f+1.239f;
    box(cx,cy,cz,2.473f,2.445f,6.11f,tint);
    if(lod>=2&&(i==0||i==3)){
     float s=i==0?-1:1;
     for(int rib=-8;rib<=8;rib++)
      side(s,5.053f,cy,cz+rib*.344f,.097f,2.25f,Paint(tint.c*.71f));
    }
    if(lod==3&&(j==3||j==0)){
     float endSign=j==0?-1.f:1.f;
     float back=cz+endSign*3.068f;
     for(float a:sides){
      box(cx+a*.576f,cy,back,.051f,2.284f,.057f,steel);
      box(cx+a*.617f,cy-.527f,back,.353f,.052f,.065f,steel);
     }
     end(endSign,cx,cy,abs(back),.034f,2.402f,trim);
    }
   }
  }
  if(lod){
   for(float s:sides){
    rail(pt(s*5.746f,y,13.61f),pt(s*4.137f,3.643f,21.5f),6,ivory);
    box(s*2.621f,4.099f,19.812f,.383f,1.211f,.474f,trim);
    box(s*2.621f,4.704f,19.812f,.605f,.164f,.68f,trim);
    box(s*3.236f,8.75f,-19.041f,.836f,5.568f,1.331f,tyre);
    box(s*3.236f,10.703f,-19.041f,.871f,.514f,1.356f,orange);
    if(lod>=2){
     m.text(pt(s*5.993f,2.28f,15.863f),f*s,Y,.64f,"HK  "+to_string(id%9000+1000),{0xf6f5eb,LABEL,.14f},3.996f);
     for(int j=0;j<6;j++)side(s,4.723f,4.637f,z-2.95f+j*1.13f,.682f,.512f,marineGlass);
    }
   }
  }
  box(0,y+1.141f,z,9.402f,2.291f,7.761f,cabin);y+=2.291f;
 }else{
  hull({{-8.3f,1.84f,1.912f},{-6.73f,3.027f,1.807f},{4.84f,3.175f,1.846f},
        {7.223f,2.405f,2.139f},{8.3f,.236f,2.662f}},0x223640,0x537172);
  for(float s:sides){
   box(s*1.543f,3.639f,-1.94f,.792f,3.587f,.975f,trim);
   box(s*1.543f,5.162f,-1.94f,.831f,.284f,.992f,orange);
   if(lod)for(int i=0;i<6;i++)ring(pt(s*3.184f,1.451f,-5.773f+2.073f*i),.564f,false);
   box(s*.763f,2.219f,-5.417f,.35f,.83f,.343f,tyre);
  }
  box(0,2.541f,-5.418f,2.171f,.222f,.28f,tyre);
 }
 box(0,y+.942f,z,x*2,1.911f,4.753f,cabin);
 tier({y+1.895f,x,z-2.37f,z+2.37f},{y+3.156f,x+.316f,z-2.663f,z+2.661f},marineGlass);
 box(0,y+3.24f,z,x*2+.873f,.21f,5.739f,ivory);
 if(lod)for(float s:sides){
  for(int j=-2;j<=2;j++){
   m.bar(pt(s*x,y+1.9f,z+j*1.162f),pt(s*(x+.331f),y+3.157f,z+j*1.312f),.099f,.095f,cabin);
   m.bar(pt(x*j*.493f,y+1.9f,z+s*2.381f),pt((x+.317f)*j*.493f,y+3.157f,z+s*2.668f),.113f,.096f,cabin);
  }
  side(s,x+.29f,y+2.943f,z,4.57f,.093f,warm);
  side(s,x+.018f,y+.94f,z,1.391f,1.884f,0x26373e);
  ring(pt(s*(x+.122f),y+.98f,z+1.509f),.419f,true);
  if(lod>=2)rail(pt(s*(x+.55f),y,z-2.645f),pt(s*(x+.55f),y,z+2.636f),5,ivory);
 }
 radio(z,y+3.347f,y+7.771f);
 nav(x+.316f,y+3.461f,z,y+7.771f);
}

inline void Ship::junk(){
 Paint wood(0x53271e),ochre(0xc87b34);
 hull({{-12.7f,1.98f,3.58f},{-10.2f,2.854f,2.65f},{-6.48f,3.252f,1.917f},{4.379f,3.33f,1.72f},
       {9.9f,2.179f,2.307f},{12.7f,.186f,3.784f}},wood,timber);
 box(0,2.535f,-2.047f,4.836f,1.662f,12.978f,timber);
 box(0,3.785f,-2.047f,4.819f,.931f,12.987f,marineGlass);
 box(0,4.287f,-2.047f,5.737f,.229f,13.835f,wood);
 if(lod)for(float s:sides){
  for(int j=0;j<=8;j++){
   box(s*2.417f,3.783f,-8.498f+j*1.621f,.105f,.977f,.119f,ochre);
   if(j<8)side(s,2.469f,4.018f,-7.732f+j*1.621f,1.302f,.127f,warm);
  }
  if(lod>=2){
   for(int i=0;i<5;i++){
    box(s*2.865f,4.107f,-7.384f+i*2.53f,.161f,.372f,.189f,orange);
    box(s*2.867f,3.843f,-7.384f+i*2.53f,.038f,.151f,.041f,warm);
   }
   for(float z:{-5.8f,2.17f})ring(pt(s*3.341f,1.273f,z),.393f,false);
   box(s*2.891f,2.281f,-9.265f,.426f,1.67f,.534f,wood);
  }
  rail(pt(s*3.247f,1.904f,-6.47f),pt(s*3.306f,1.797f,4.321f),7,timber);
  m.bar(pt(s*3.313f,1.794f,4.294f),pt(s*2.229f,2.379f,9.977f),.145f,.14f,ochre);
  m.bar(pt(s*2.229f,2.379f,9.977f),pt(s*.229f,3.861f,12.674f),.145f,.14f,ochre);
 }
 // Battened lugsails. The leech fans out aft; each cloth panel has a
 // shallow transverse billow, with bamboo battens and independent sheets.
 auto sail=[&](float z,float foot,float h,float width,int panels){
  box(0,(foot+h+2)*.5f,z,.196f,foot+h-2,.193f,timber);
  auto cloth=[&](float u,float v){
   float chord=width*(.768f+.28f*sin(v*PI)-.346f*v*v);
   float lift=h*(v+.131f*u*v-.144f*u);
   float billow=sin(u*PI)*width*.154f*(.92f+.08f*sin(time*1.338f+v));
   return pt(u*chord*.312f+billow,foot+lift,z+chord*(.177f-u));
  };
  int across=lod>=2?5:lod?3:2;
  for(int j=0;j<panels;j++){
   float v=float(j)/panels,v1=float(j+1)/panels;
   for(int i=0;i<across;i++){
    float u=float(i)/across,u1=float(i+1)/across;
    auto a=cloth(u,v),b=cloth(u1,v),c=cloth(u1,v1),d=cloth(u,v1);
    m.quad(a,b,c,d,Paint(j%2?0xb1291d:0xc13325,PLAIN,.209f));
    if(lod>=2){
     m.bar(a,b,.061f,.081f,wood);
     if(j==panels-1)m.bar(c,d,.069f,.095f,wood);
    }
   }
   if(lod==1)m.bar(cloth(0,v),cloth(1,v),.078f,.087f,wood);
  }
  if(lod>=2){
   for(float u:{0.f,1.f})for(int i=0;i<panels;i++)
    m.bar(cloth(u,float(i)/panels),cloth(u,(i+1.f)/panels),.047f,.052f,wood);
   m.bar(cloth(0,0),pt(-2.51f,2.008f,z+.75f),.036f,.038f,trim);
  }
  if(lod){
   m.bar(pt(0,foot+h,z),cloth(1,1),.065f,.078f,wood);
   m.bar(cloth(1,0),pt(2.34f,2.166f,z-width*.83f),.049f,.052f,timber);
  }
 };
 sail(9.4f,4.47f,8.87f,6.008f,lod?6:3);
 sail(2.266f,5.943f,14.316f,10.583f,lod?8:4);
 sail(-6.692f,5.45f,8.195f,6.443f,lod?6:3);
 if(lod){
  m.bar(pt(0,20.246f,2.266f),pt(0,13.352f,9.4f),.041f,.043f,trim);
  m.bar(pt(0,20.246f,2.266f),pt(0,13.662f,-6.692f),.041f,.043f,trim);
 }
 nav(2.879f,4.461f,2.266f,20.297f);
}

// SHADOW is the renderer's existing soft, elliptical alpha falloff. Tint
// short overlapping splashes instead of allocating a foam texture or a
// new shader branch. Sample the past path so the wake bends round turns.
inline void wake(Mesh&m,const Voyage&v,Pose pose,float clock,int lod,float distance,u32 id){
 auto dims=hulls[v.kind];
 float speed=abs(pose.speed),sign=pose.speed<0?-1.f:1.f;
 float l=dims.length,w=dims.beam;
 float level=.738f+min(.204f,distance*.00031f);
 vec3 forward=pose.f*sign,right=out(forward),center=at(pose.p,level);
 if(lod>=2)m.pane(center,right*w*1.584f,forward*l*1.363f,{0x122732,SHADOW,1});
 if(speed<.52f)return;
 float power=clamp(speed*.191f,.17f,1.f);
 int steps=lod==3?15:lod==2?10:lod==1?6:3;
 int bows=lod>=2?8:lod?4:1;
 // Paired bow waves begin at the waterline and broaden towards the stern.
 for(float s:sides)for(int j=0;j<bows;j++){
  float t=(j+.5f)/bows;
  float flare=v.kind==Cat?.335f:0;
  float x=w*(mix(flare,.457f,smoothstep(0.f,.348f,t))+t*.162f);
  vec3 axis=unit(forward-right*s*(t<.35f?.317f:.113f));
  auto p=center+forward*l*(.467f-.876f*t)+right*s*x;
  m.pane(p,out(axis)*(w*power*(.091f+.179f*t)),axis*(1.962f*l/bows),{0x9ec2c1,SHADOW,1});
  if(lod>=2){
   float t2=fract(clock*.609f+j*.613f);
   auto q=p+right*(s*w*(.052f+.091f*t2))-axis*(t2-.5f)*(l/bows);
   m.pane(q,out(axis)*(.045f+w*.064f*sin(t2*PI)),axis*(1.194f*l/bows),{0xb3cec7,SHADOW,1});
  }
 }
 float age=min(11.f,(.984f*l+23.f)/max(1.f,speed));
 for(int j=0;j<steps;j++){
  float t=(j+.5f)/steps;
  auto past=v.sample(clock-age*t);
  if(past.speed*sign<=0)break;
  vec3 axis=past.f*sign,n=out(axis);
  auto p=at(past.p,level)-axis*l*.428f;
  float gain=power*(1-.832f*t);
  vec3 tint=mix(rgb(0x476878),rgb(0x99b9ba),gain);
  float span=2.276f*age*speed/steps;
  m.pane(p,n*(w*(.653f+t*.741f)),axis*span,{tint,SHADOW,1});
  if(!lod)continue;
  for(float s:sides){
   float shift=sin(t*22.39f-clock*.548f)*w*.043f;
   auto crest=p+s*n*(w*.574f+t*age*speed*.21f+shift);
   auto drift=unit(axis-n*(s*.21f));
   m.pane(crest,out(drift)*(w*(.235f+.244f*t)),drift*(span*.947f),{tint,SHADOW,1});
   if(lod<2)continue;
   if(j%2==0){
    auto lateral=unit(n*s-axis*1.63f);
    m.pane(crest+n*s*w*.124f,lateral*(w*.784f),out(lateral)*(.173f+w*.046f),{tint,SHADOW,1});
   }
   RNG random(id+u32(j*19)+(s>0?1u:0u));
   for(int i=0;i<(lod==3?4:2);i++){
    float a=fract(random.f()+clock*.596f);
    float foam=sin(PI*a)*gain;
    vec3 spot=crest+n*(w*random.range(-.181f,.171f))-drift*(span*(a-.5f));
    auto spray=unit(drift+n*random.range(-.21f,.21f));
    m.pane(spot,out(spray)*(.072f+w*.065f*foam),spray*(.41f+span*.459f*foam),
           {mix(tint,vec3(.789f,.867f,.851f),foam),SHADOW,1});
   }
  }
 }
}
} // detail

inline void marine(Mesh&m,const Camera&camera,float time,int quality){
 using namespace detail;
 float range=quality>=2?4360.f:quality==1?3160.f:1950.f;
 vec3 eye=camera.eye;
 if(camera.interior>=.99f||eye.y>range+27||eye.y<-.9f)return;
 // Conservative ocean slab, followed by route then individual hull bounds.
 vec3 sea=at(eye,0);
 if(!camera.intersects(sea-vec3(range,1,range),sea+vec3(range,24,range)))return;
 float clock=std::fmod(time,3600.f)+float(hash32(seed^852u)%3600);
 float scale=clamp(tan(radians(camera.fov)*.5f)*1.51f,.46f,1.9f)*(quality>=2?1.f:quality==1?1.39f:2.27f);
 u32 index=0;
 for(const auto&v:fleet()){
  index++;
  if(len2(eye-clamp(eye,v.lo,v.hi))>range*range||!camera.intersects(v.lo,v.hi))continue;
  Pose pose=v.sample(clock);
  auto dim=hulls[v.kind];
  float limit=min(range,dim.length*146.f),d2=len2(eye-pose.p);
  if(d2>limit*limit)continue;
  if(!passengerTraffic.empty()){
   // The two Central–Tsim Sha Tsui tracks in the legacy pack now have
   // scheduled sailings. Keep both of the tracks originating at Wan Chai.
   if(v.kind==Ferry&&length(v.path.front().p-vec2(-334,3436))<65.f)continue;
   if(std::any_of(passengerTraffic.begin(),passengerTraffic.end(),[&](const ReservedHull&h){
    return h.overlaps(pose.p,pose.f,dim.length*.5f,dim.beam*.5f);
   }))continue;
  }
  float span=dim.length*.56f;
  if(!camera.intersects(pose.p-vec3(span,1,span),pose.p+vec3(span,dim.height+1,span)))continue;
  float distance=sqrt(d2),relative=distance*scale/dim.length;
  int lod=relative<2.45f&&quality>0?3:relative<5.4f?2:relative<16?1:0;
  u32 id=hash32(index^hash32(seed));
  Ship ship(m,pose,v.kind,id,lod,time);
  Span spanStart(m);
  ship.draw();
  if(lod>=2){
   float phase=time+float(id%193),size=clamp(20.f/dim.length,.54f,1.52f);
   float roll=.016f*size*sin(phase*1.704f),pitch=.008f*size*sin(phase*1.244f);
   auto rotation=rotate(rotate(mat4(1),roll,ship.f),pitch,ship.r);
   spanStart.rotate(m,ship.p,mat3(rotation));
  }
  if(relative<33.f)wake(m,v,pose,clock,lod,distance,id);
 }
}
} // mobility
