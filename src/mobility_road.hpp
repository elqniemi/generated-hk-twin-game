#pragma once
namespace mobility {
namespace detail {
// A scheduled service overrides the generic traffic livery and blind.
struct BusService {
 const string&code;
 const string&destination;
 const string&zh;
 float doors;
 bool cab;
};
// Both passenger cameras use the left front pair on the top deck. Keep the
// rider count and identities, moving that one person to the nearest free
// row instead of putting the virtual camera inside their head.
inline int upperWindowSeat(u32 id){
 auto occupied=[&](int i){return hash32(id+u32(i+33))%5<2;};
 if(!occupied(11))return -1;
 for(int i=10;i>=0;--i)if(!occupied(i))return i;
 return 12; // full window column, use its rear aisle seat
}
struct Vehicle:Frame {
 u32 id;
 int lod;
 float spin;
 bool braking=false,fineStops=false;int indicator=0;float steer=0;
 Vehicle(Mesh&m,vec3 p,vec3 f,u32 i,int l,float roll):Frame(m,p,f),id(i),lod(l),spin(roll){}
 void plate(float s,float y,float z){
  end(s,0,y,z,.54f,.145f,s>0?0xf6f6ed:0xffbc28);
  if(lod>=2){
   static constexpr char letters[]="ABCDEFGHJKLMNPRSTUVWXYZ";
   string number={letters[(id/937)%23],letters[(id/17)%23],' '};
   m.text(pt(0,y,s*(z+.006f)),-s*r,Y,.123f,number+to_string(100+id%9900),{0x0b1217,LABEL},.506f);
  }
 }
 // Clear of the number plate and indicators, even in a close queue.
 void highStop(float x,float y,float z,float w){
  end(-1,x,y,z,w+.023f,.057f,trim);
  end(-1,x,y,z+.005f,w,.042f,{0x851220,PLAIN,.12f});
  if(braking)for(int j=-3;j<=3;j++)
   end(-1,x+w*j/7.f,y,z+.009f,w*.12f,.033f,{0xff281b,PLAIN,3.f});
 }
 void lamps(float s,float x,float y,float z,float w,float h,bool cool){
  bool front=s>0;
  auto base=front?(cool?white:warm):red;
  if(!front&&braking)base.e=2.9f;
  for(float a:sides){
   bool turn=indicator*a>0;
   Paint lamp=turn&&lod<2?Paint(0xff9916,PLAIN,2.32f):base;
   end(s,a*x,y,z,w,h,front?Paint(0x7d8992,METAL):Paint(0x9c1118));
   if(lod<2){
    end(s,a*x,y,z+.014f,w*.9f,h*.77f,lamp);continue;
   }
   end(s,a*x,y,z+.004f,w*.95f,h*.82f,front?Paint(0x333943):Paint(0xbc151d,PLAIN,.43f));
   end(s,a*(x+w*.405f),y,z+.01f,w*.21f,h*.71f,turn?Paint(0xffb837,PLAIN,3.f):Paint(0x9b4911,PLAIN,.18f));
   end(s,a*(x-w*.032f),y+h*.31f,z+.011f,w*.76f,h*.105f,lamp);
   if(front){
    for(float dx:{-.21f,.134f}){
     auto center=pt(a*(x+w*dx),y-h*.053f,s*(z+.012f));
     m.circle(center,r*w*.154f,Y*h*.322f,steel,8);
     m.circle(center+f*s*.004f,r*w*.103f,Y*h*.261f,lamp,8);
    }
   }else{
    for(float dy:{-.23f,.025f})end(s,a*(x-w*.06f),y+h*dy,z+.009f,w*.71f,h*.125f,lamp);
   }
   m.light(pt(a*x,y,s*(z+.38f)),lamp.c*(front?.79f:braking?1.365f:.341f),front?5.8f:2.55f);
  }
 }
 // The edge of the body stops at the wheel well. A recessed dark liner
 // closes the gap to the rotating tyre, including when viewed end-on.
 void wheel(float s,float x,float z,float rad,float depth){
  vec3 n=r*s,c=pt(s*(x-.008f),rad,z);
  int count=lod==3?20:lod==2?14:lod?10:8;
  // Unit directions shared by all wheels of all vehicles.
  static const auto rings=[]{
   array<array<vec2,21>,21> a{};
   for(int k:{8,10,14,20})for(int j=0;j<=k;j++){
    float u=2*PI*j/k;a[k][j]={sin(u),cos(u)};
   }
   return a;
  }();
  vec3 radial[21];
  for(int j=0;j<=count;j++){
   auto a=rings[count][j];
   vec3 v=radial[j]=f*a.y+Y*a.x,q=c+v*rad;
   if(lod)strip(q-n*depth,q-n*.023f,v,v,tyre,j==0);
  }
  auto disc=[&](float offset,float radius,Paint color){
   u32 start=u32(m.v.size());
   for(int j=0;j<count;j++){
    m.vertex(c+n*offset+radial[j]*radius,n,{0,0},color);
    if(j>=2)m.idx.insert(m.idx.end(),{start,start+j-1,start+j});
   }
  };
  if(lod==3){
   for(int j=0;j<=count;j++){
    vec3 v=radial[j],q=c+v*rad;
    strip(q-n*.023f,c+v*(rad*.89f),v,n,tyre,j==0);
   }
   for(int j=0;j<=count;j++){
    vec3 v=radial[j]*rad;
    strip(c+v*.89f,c+v*.61f,n,n,0x27282a,j==0);
   }
  }else{
   disc(-.023f,rad,tyre);
   if(lod<2){
    // A dark transverse face supports the visible wheel bottoms end-on.
    m.rect(c-n*depth*.5f,n*depth,Y*(1.93f*rad),tyre);
   }
  }
  float rim=rad*.624f;
  disc(0,rim,steel);
  if(lod<2)return;
  disc(.005f,rim*.88f,trim);
  float angle=spin/rad;
  for(int j=0;j<6;j++){
   float t=angle+j*(PI/3);
   vec3 arm=(Y*cos(t)+f*sin(t))*rim,tan=(Y*sin(t)-f*cos(t))*rim;
   auto hub=c+n*.02f;
   m.quad(hub+arm*.2f-tan*.132f,hub+arm*.2f+tan*.132f,
          hub+arm*.95f+tan*.158f-n*.019f,hub+arm*.95f-tan*.047f-n*.019f,steel);
   if(lod==3)m.tri(hub+arm*.52f,hub+arm*.8f-tan*.38f-n*.018f,hub+arm*.89f-tan*.285f-n*.018f,steel);
  }
  disc(.024f,rim*.31f,steel);
  if(lod==3){
   m.circle(c+n*.027f,Y*rim*.175f,f*rim*.175f,0x384043,8);
   // Bright rim lip and recessed lug caps.
   for(int j=0;j<=count;j++)strip(c+n*.008f+radial[j]*rim,c+n*.022f+radial[j]*(rim*.944f),radial[j],n,steel,j==0);
   for(int j=0;j<5;j++){
    float t=angle+2*PI*j/5;
    m.rect(c+n*.03f+(Y*cos(t)+f*sin(t))*rim*.237f,Y*.014f,f*.014f,trim);
   }
  }
 }
 // A shaped seated figure with a separate hair cap and shoulders. The
 // articulation below the belt line is hidden behind doors and seat backs.
 void occupant(float x,float y,float z,u32 key,bool driver,bool simple=false){
  constexpr u32 coats[]={0x346088,0xb5b3a5,0x493b48,0xb65338,0x243945,0xeee9d9,0x23756e};
  Paint coat(driver?0x7396aa:coats[key%7]);
  Paint skin(key%3==0?0xad7858:0xd59972);
  // Keep the seat occupants inexpensive by sharing each elliptical ring.
  // The head is slightly inclined and the neck is recessed under the jaw.
  bool longHair=!driver&&(key%5==1);
  auto a=pt(x,y,z);
  if((simple||lod==2)&&!driver){
   // Shared six-sided rings keep a full bus inexpensive.
   vec3 radial[7];
   for(int j=0;j<=6;j++)radial[j]=r*cos(j*(PI/3))+f*sin(j*(PI/3));
   auto ring=[&](float lo,float hi,float x,float y,Paint color){
    for(int j=0;j<=6;j++){
     auto n=radial[j];
     strip(a+Y*lo+n*x,a+Y*hi+n*y,n,n,color,j==0);
    }
   };
   ring(-.482f,-.219f,.149f,.169f,coat);
   ring(-.219f,-.129f,.169f,.061f,coat);
   ring(-.142f,.057f,.069f,.097f,skin);
   ring(.057f,.133f,.103f,.026f,trim);
   if(lod==3)for(float s:sides){
    auto b=a+r*s*.142f-Y*.225f;
    m.bar(b,b-Y*.221f+f*.092f,.086f,.085f,coat);
    m.bar(b-Y*.215f+f*.093f,b-Y*.257f+f*.267f,.048f,.047f,skin);
   }
   return;
  }
  float lean=driver?0.f:.03f*float(int(key%3)-1);
  vec3 right=unit(r+f*(lean*6)),front=out(-right);
  auto loft=[&](float y0,float x0,float z0,float offset0,
                float y1,float x1,float z1,float offset1,Paint color){
   for(int i=0;i<=8;i++){
    float q=.25f*PI*i;
    vec3 n=right*cos(q)+front*sin(q);
    auto point=[&](float dy,float rx,float rz,float off){
     return a+right*(rx*cos(q))+front*(rz*sin(q)+off)+Y*dy;
    };
    strip(point(y0,x0,z0,offset0),point(y1,x1,z1,offset1),n,n,color,i==0);
   }
  };
  loft(-.534f,.157f,.11f,0,-.224f,.19f,.111f,0,coat);
  loft(-.224f,.19f,.111f,0,-.143f,.084f,.078f,0,coat);
  loft(-.15f,.05f,.052f,0,-.075f,.052f,.05f,.008f,skin);
  loft(-.107f,.044f,.058f,.044f,-.044f,.084f,.096f,.019f,skin);
  loft(-.044f,.084f,.096f,.019f,.062f,.087f,.099f,.012f,skin);
  Paint hair(key%9==4?0x524438:0x211c1d);
  loft(.041f,.094f,.109f,.004f,.103f,.082f,.09f,-.004f,hair);
  loft(.103f,.082f,.09f,-.004f,.132f,.013f,.014f,-.005f,hair);
  loft(longHair?-.182f:-.055f,longHair?.114f:.069f,.059f,-.054f,.074f,.092f,.084f,-.03f,hair);
  if(lod==3||driver){
   auto nose=a+front*.122f-Y*.033f;
   m.tri(nose,nose-front*.016f+Y*.051f,nose-front*.021f-Y*.008f,skin);
   for(float s:sides){
    auto eye=a+right*s*.039f+front*.104f;
    m.rect(eye,right*.028f,Y*.009f,0x3f3028);
    m.rect(eye+Y*.016f,right*.038f,Y*.006f,0x51362a);
    m.rect(a+right*s*.085f-front*.01f,front*.032f,Y*.047f,skin);
    auto shoulder=a+r*s*.159f-Y*.234f;
    auto elbow=shoulder+f*(driver?.231f:.073f)-Y*(driver?.122f:.219f);
    auto hand=a+r*s*.135f+f*(driver?.438f:.24f)-Y*(driver?.222f:.47f);
    m.bar(shoulder,elbow,.092f,.096f,coat);
    m.bar(elbow,hand,.062f,.068f,skin);
   }
   m.rect(a+front*.109f-Y*.066f,right*.039f,Y*.008f,0x865248);
   if(driver)m.bar(a+Y*.055f-r*.063f-f*.012f,a-Y*.386f+r*.126f+f*.132f,.039f,.021f,trim);
  }
 }
 void mirror(float s,float x,float y,float z,Paint col){
  m.bar(pt(s*(x-.024f),y-.07f,z),pt(s*(x+.107f),y-.033f,z),.05f,.046f,trim);
  auto centre=pt(s*(x+.111f),y,z);
  for(int j=0;j<=8;j++){
   float t=PI*.25f*j;
   vec3 u=r*(cos(t)*.119f)+Y*(sin(t)*.068f);
   auto normal=r*cos(t)+Y*sin(t);
   strip(centre+u-f*.044f,centre+u*.44f+f*.062f,normal,unit(normal+f),col,j==0);
  }
  m.circle(centre+f*.062f,r*.054f,Y*.031f,col,8);
  m.circle(centre-f*.046f,r*.111f,Y*.064f,glass,8);
  if(lod==3)end(1,s*(x+.113f),y-.009f,z+.066f,.104f,.015f,amber);
 }
 // Lower side panels between the two end caps. Upper edge is continuous
 // across the wheel openings, including on the three-axle double decker.
 void arches(float s,float w,float half,float top,float bottom,Paint body,
             float radius,float depth,std::initializer_list<float> axles,bool entrances=false){
  float left=-half;
  vec3 n=r*s;
  auto panel=[&](float a,float b){
   // Curvature at the sill gives even pale paint a darker lower return.
   for(float z:{a,b})strip(pt(s*w,bottom,z),pt(s*w,top,z),unit(n-Y*.33f),unit(n+Y*.181f),body,z==a);
  };
  for(float z:axles){
   float radiusWell=radius*1.12f;
   Span start(m);
   wheel(s,w,z,radius,depth);
   if(z>0&&abs(steer)>.01f)
    start.rotate(m,pt(s*(w-depth*.53f),radius,z),mat3(rotate(mat4(1),-steer,Y)));
   if(!lod)continue;
   if(entrances&&z>0){
    float stop=w<1.1f?1.041f:.75f,span=w<1.1f?.467f:.643f;
    panel(left,stop-span);panel(stop+span,z-radiusWell);
   }else panel(left,z-radiusWell);
   left=z+radiusWell;
   int cuts=lod==3?12:lod==2?8:6;
   vec3 path[15];
   auto c=pt(s*w,radius,z);
   path[0]=pt(s*w,bottom,z-radiusWell);
   path[cuts+2]=pt(s*w,bottom,z+radiusWell);
   for(int i=0;i<=cuts;i++){
    float angle=PI*i/cuts;
    path[i+1]=c+(Y*sin(angle)-f*cos(angle))*radiusWell;
   }
   for(int i=0;i<=cuts+2;i++){
    auto a=path[i];
    strip(a,at(a,p.y+top),unit(n+Y*mix(-.33f,.181f,(a.y-p.y-bottom)/(top-bottom))),unit(n+Y*.181f),body,i==0);
   }
   for(int i=0;i<=cuts+2;i++){
    auto a=path[i],v=unit(c-a);
    strip(a,a-n*(depth+.05f),v,v,trim,i==0);
   }
   if(lod>=2)for(int i=0;i<=cuts+2;i++){
    auto a=path[i],v=unit(a-c);
    strip(a+n*.012f,a+v*.028f+n*.002f,n,n,body,i==0);
   }
  }
  if(lod){
   if(entrances&&w>1.1f){panel(left,half-1.339f);panel(half-.053f,half);}
   else panel(left,half);
  }
  else side(s,w-depth*.2f,(top+bottom)*.5f,0,2*half,top-bottom,body);
 }
 void sedan(bool taxi);
 void bus(bool mini,const BusService*service=nullptr);
};

inline void Vehicle::sedan(bool taxi){
 RNG rng(id);
 // Length / width / roof peak / belt / axle stations and glazing in profile.
 struct Shape{float l,w,h,b,axle,rad,back,front,c,d;};
 static constexpr Shape models[]={
  {2.32f,.871f,1.52f,.943f,1.34f,.313f,1.52f,1.227f,1.02f,.589f}, // saloon taxi
  {2.38f,.911f,1.46f,.954f,1.41f,.327f,1.79f,1.344f,.973f,.494f}, // fastback
  {2.04f,.854f,1.51f,.956f,1.262f,.305f,1.843f,1.342f,1.394f,.534f}, // hatch
  {2.34f,.94f,1.746f,1.075f,1.389f,.36f,2.073f,1.425f,1.777f,.671f}, // SUV
  {2.421f,.928f,1.865f,1.012f,1.468f,.341f,2.192f,1.764f,1.982f,1.033f}, // people carrier
  {2.265f,.888f,1.437f,.921f,1.359f,.318f,1.557f,1.239f,.819f,.514f}
 };
 int type=taxi?0:1+rng.i(5);
 const auto&shape=models[type];
 float l=shape.l,w=shape.w,h=shape.h,b=shape.b,axle=shape.axle,rad=shape.rad;
 float back=shape.back,front=shape.front,c=shape.c,d=shape.d;
 constexpr u32 colours[]={0xedece8,0xf5f2e9,0xcacccd,0x899198,0x40464e,0x1c232b,0x262a31,
                           0x40648b,0x293d54,0x789391,0xa7373a,0x67343a,0xd3c5b2,0xd7dfe3};
 Paint body(taxi?0xde2124:rng.pick(colours),METAL);
 Paint roof=taxi?Paint(0xe4e7e5,METAL):type>=2&&type<=4&&rng.yes(.32f)?Paint(0x282e36,METAL):body;
 bool clear=lod>=2,close=lod==3;
 float sill=rad*.57f,shoulder=b-.118f,base=w-.07f,rw=w-(type==4?.106f:.173f);
 float peak=h-.087f,corner=taxi?.127f:.169f,half=l-corner;
 float mid=type==4?.085f:-.156f;
 float edge=lod?w:w-.044f;
 box(0,(sill+shoulder)*.5f,0,2*w-.54f,shoulder-sill,2*half,trim);
 // Glazing sits on a dark parcel shelf. There is no body block behind it.
 m.rect(pt(0,b-.019f,(front-back)*.5f),r*(base*2),f*(front+back),0x212429);
 for(float s:sides){
  arches(s,w,half,shoulder,sill,body,rad,.22f,{-axle,axle});
  auto q=[&](float x,float y,float z){return pt(s*x,y,z);};
  // Roll the shoulder inward to the window seals.
  for(float endSign:sides){
   float z0=endSign*(endSign>0?front:back),z1=endSign*half;
   float drop=endSign>0?.113f:.042f;
   auto band=[&](float za,float zb,float fall){
    vec3 a=q(edge,shoulder,za),u=q(edge,shoulder,zb);
    vec3 v=q(base,b-fall,zb),t=q(base,b,za);
    if(!lod){m.quad(a,u,v,t,body);return;}
    vec3 j=q(w-.012f,b-.048f,za),k=q(w-.012f,b-.048f-fall*.55f,zb);
    vec3 n=s*r,ny=unit(n+Y),nt=unit(Y+n*.236f);
    strip(a,j,unit(n+Y*.181f),ny,body,true);strip(u,k,unit(n+Y*.181f),ny,body,false);
    strip(j,t,ny,nt,body,true);strip(k,v,ny,nt,body,false);
   };
   band(z0,z1,drop);
   if(endSign>0)band(-back,front,0);
  }
  vec3 a=q(base,b,-back),u=q(base,b,front),v=q(rw,peak,d),t=q(rw,peak,-c);
  window(a,u,v,t,clear);
  // A, B and C pillars. Body-coloured rear sail panel extends to parcel shelf.
  float sail=type==1?.33f:taxi?.221f:.162f;
  auto shift=s*r*.009f;
  m.quad(a+shift,a+shift+f*sail,t+shift+f*.102f,t+shift,roof);
  if(lod){
   if(clear)m.bar(u,v,.069f,.068f,roof);
   else m.quad(u+shift,u+shift-f*.094f,v+shift-f*.084f,v+shift,roof);
   if(clear)m.bar(a,t,.079f,.084f,roof);
   m.bar(q(base,b,mid),q(rw,peak,mid-.095f),.085f,.06f,trim);
   if(clear){
    m.bar(a,u,.033f,.036f,steel);
    m.bar(t,v,.046f,.054f,roof);
   }
   if(type>=2&&type<=4)m.bar(q(base,b,-1.215f),q(rw,peak,-1.217f),.06f,.047f,trim);
   if(clear)mirror(s,w,b+.103f,front-.354f,body);
   else box(s*(w+.088f),b+.084f,front-.354f,.227f,.104f,.142f,body);
   float length=axle*2-2.27f*rad;
   side(s,w+.004f,sill+.062f,0,length,.124f,type==3?trim:Paint(body.c*.66f,METAL));
   side(s,w+.008f,sill+.12f,0,length,.018f,steel);
   if(taxi){
    m.sign(q(w+.008f,.605f,.354f),s*f,.594f,.291f,"的士|TAXI",0xffffff,.34f);
    side(s,w+.004f,.411f,0,length,.048f,trim);
    side(s,w+.007f,.425f,0,length,.013f,steel);
   }
  }
  if(clear){
   for(float z:{mid+.137f,mid-.856f}){
    side(s,w+.004f,shoulder-.071f,z,.211f,.047f,trim);
    box(s*(w+.021f),shoulder-.059f,z,.039f,.028f,.179f,steel);
   }
   for(float z:{mid,mid+.996f,mid-.956f}){
    float low=abs(z)>axle-rad*1.18f?.698f:sill+.122f;
    side(s,w+.005f,(low+shoulder)*.5f,z,.012f,shoulder-low,trim);
    auto crease=q(w-.008f,b-.048f,z);
    m.bar(q(w+.004f,shoulder,z),crease,.012f,.014f,trim);
    m.bar(crease,q(base+.01f,b,z),.012f,.014f,trim);
   }
   if(close){
    m.bar(a+f*sail,t+f*.108f,.026f,.032f,trim);
    m.bar(u-f*.044f,v-f*.037f,.024f,.027f,trim);
    m.bar(q(base,b,-.866f),q(rw,peak,-.914f),.024f,.022f,trim);
    side(s,w+.01f,shoulder-.065f,axle,.101f,.037f,amber);
   }
  }
 }
 for(float s:sides){
  bool frontEnd=s>0;
  float drop=frontEnd?.113f:.042f,cap=frontEnd?.186f:.124f;
  float z0=frontEnd?front:back,z1=frontEnd?d:c;
  float face=w-corner,fy=b-cap;
  // Three transverse arcs for bonnet, deck and roof. The join with each
  // screen is crowned; the two outside facets carry a separate highlight.
  int cuts=lod?4:2;
  for(int j=0;j<=cuts;j++){
   float x=j*2.f/cuts-1,bulge=1-x*x;
   vec3 n=unit(Y+r*(x*.14f)+s*f*.102f);
   strip(pt(base*x,b+.025f*bulge,s*z0),pt(base*x,b-drop+.038f*bulge,s*half),n,n,body,j==0);
  }
  for(int j=0;j<cuts;j++){
   auto point=[&](int i,int level){
    float x=i*2.f/cuts-1,t=1-x*x;
    if(level==0)return pt(base*x,b+.025f*t,s*z0);
    if(level==1)return pt(rw*x,peak+.046f*t,s*z1);
    if(level==2)return pt(base*x,b-drop+.038f*t,s*half);
    return pt(face*x,fy,s*l);
   };
   window(point(j,0),point(j+1,0),point(j+1,1),point(j,1),clear);
   m.quad(point(j,2),point(j+1,2),point(j+1,3),point(j,3),body);
   if(clear){
    m.bar(point(j,0),point(j+1,0),.026f,.024f,trim);
    m.bar(point(j,1),point(j+1,1),.027f,.025f,trim);
   }
  }
  // Wrap the pressed-metal corners around the front and rear lamps.
  float belt=min(shoulder,fy-.034f);
  for(float a:sides){
   int n=clear?3:1;
   auto arc=[&](int j,float y){
    float t=.5f*PI*j/n;
    return pt(a*(face+(edge-face)*cos(t)),y,s*(half+corner*sin(t)));
   };
   if(lod)for(int j=0;j<=n;j++){
    float t=.5f*PI*j/n;
    vec3 normal=a*r*cos(t)+s*f*sin(t);
    strip(arc(j,sill)-s*f*(.088f*sin(t)),arc(j,sill+.117f),unit(normal-Y*.54f),normal,body,j==0);
   }
   for(int j=0;j<=n;j++){
    float t=.5f*PI*j/n;
    vec3 normal=a*r*cos(t)+s*f*sin(t);
    strip(arc(j,lod?sill+.117f:sill),arc(j,mix(shoulder,belt,float(j)/n)),normal,normal,body,j==0);
   }
   auto top=pt(a*base,b-drop,s*half);
   for(int j=0;j<n;j++)
    m.tri(top,arc(j,mix(shoulder,belt,float(j)/n)),arc(j+1,mix(shoulder,belt,float(j+1)/n)),body);
   m.tri(top,arc(n,belt),pt(a*face,fy,s*l),body);
   if(lod){
    m.tri(arc(0,shoulder),pt(a*(w-.012f),b-.048f-drop*.55f,s*half),top,body);
    auto offset=[&](int i,float y){
     float t=.5f*PI*i/n;
     float thickness=y<sill+.26f?.048f:.011f;
     return arc(i,y)+a*r*(.011f*cos(t))+s*f*(thickness*sin(t));
    };
    for(int j=0;j<n;j++){
     m.quad(offset(j,fy-.136f),offset(j+1,fy-.136f),offset(j+1,fy-.028f),offset(j,fy-.028f),frontEnd?amber:red);
     m.quad(offset(j,sill+.178f),offset(j+1,sill+.178f),offset(j+1,sill+.224f),offset(j,sill+.224f),trim);
     m.quad(arc(j,sill+.106f),arc(j+1,sill+.106f),offset(j+1,sill+.178f),offset(j,sill+.178f),body);
     m.quad(offset(j,sill+.224f),offset(j+1,sill+.224f),arc(j+1,sill+.253f),arc(j,sill+.253f),steel);
    }
    float span=max(.035f,half-axle-1.12f*rad);
    side(a,w+.008f,sill+.201f,s*(half-.5f*span),span,.046f,trim);
    side(a,w+.008f,fy-.085f,s*(half-.076f),.152f,.095f,frontEnd?amber:red);
   }
  }
  float valance=lod?sill+.117f:sill;
  end(s,0,(valance+fy)*.5f,l,face*2,fy-valance,body);
  if(lod)m.quad(pt(-face,sill,s*(l-.088f)),pt(face,sill,s*(l-.088f)),
                pt(face,valance,s*l),pt(-face,valance,s*l),trim);
  float lampY=fy-.102f;
  bool sport=type==1||type==3||type==5;
  lamps(s,face-.175f,lampY,l+.007f,.349f,sport?.112f:.153f,!taxi);
  if(!lod)continue;
  box(0,sill+.175f,s*(l+.013f),2*face,.129f,.068f,body);
  end(s,0,sill+.201f,l+.051f,2*face,.046f,trim);
  end(s,0,sill+.229f,l+.053f,2*face,.013f,steel);
  if(frontEnd){
   if(sport){
    float wide=face-.346f;
    m.quad(pt(-wide*.716f,lampY-.137f,l+.012f),pt(wide*.716f,lampY-.137f,l+.012f),
           pt(wide,lampY+.069f,l+.012f),pt(-wide,lampY+.069f,l+.012f),trim);
    end(s,0,lampY+.052f,l+.022f,wide*1.95f,.016f,steel);
    if(clear)for(float a:sides){
     end(s,a*(face-.182f),lampY+.046f,l+.034f,.32f,.022f,white);
     end(s,a*(face-.095f),sill+.334f,l+.012f,.167f,.132f,trim);
     end(s,a*(face-.112f),sill+.39f,l+.019f,.164f,.018f,steel);
    }
   }else end(s,0,lampY,l+.006f,2*face-.716f,.166f,trim);
   end(s,0,sill+.122f,l+.054f,1.06f,.087f,trim);
   if(!sport)for(int k=0;k<(clear?4:1);k++)end(s,0,lampY+.069f-k*.044f,l+.011f,2*face-.712f,.014f,steel);
   if(clear)for(float a:sides)end(s,a*.604f,sill+.132f,l+.061f,.174f,.044f,white);
  }else{
   end(s,0,lampY,l+.006f,.56f,.175f,trim);
   end(s,0,lampY+.097f,l+.011f,2*face-.695f,.028f,steel);
   if(!fineStops)end(s,0,b+.062f,back-.032f,.368f,.042f,red);
   else if(type<2||type>4){
    // Sit above the parcel shelf, inside the rake of the rear glass.
    float z=back-.14f*(back-c)/(peak+.021f-b);
    box(0,b+.113f,-z+.041f,.39f,.057f,.082f,trim);
    highStop(0,b+.113f,z+.003f,.368f);
   }
   if(close){
    m.tube(pt(-.551f,sill,-l+.187f),pt(-.551f,sill,-l-.06f),.058f,.049f,steel,8);
    m.circle(pt(-.551f,sill,-l-.067f),r*.038f,Y*.038f,trim,8);
   }
  }
  if(!frontEnd)end(s,0,fy-.241f,l+.008f,1.3f,.011f,trim);
  plate(s,frontEnd?sill+.278f:lampY,l+(frontEnd?.056f:.024f));
 }
 // Continuous arched roof with rain rails and a slightly raised centre.
 int pieces=lod?4:2;
 for(int k=0;k<2;k++)for(int j=0;j<=pieces;j++){
  float x=2.f*j/pieces-1,t=1-x*x;
  auto cap=[&](int i){return pt(x*rw,peak+.046f*t+(i==1?.041f:0),mix(-c,d,.5f*i));};
  vec3 n=unit(Y+r*x*.19f);
  strip(cap(k),cap(k+1),n,n,roof,j==0);
 }
 if(lod&&type>=2&&type<=4){
  box(0,h-.031f,-c-.065f,rw*2+.082f,.069f,.196f,roof);
  if(fineStops)highStop(0,h-.034f,c+.167f,.386f);
  else end(-1,0,h-.046f,c+.167f,.386f,.034f,red);
  if(type==3||type==4)for(float s:sides){
   box(s*(rw-.103f),h+.041f,(d-c)*.5f,.063f,.051f,(d+c)*.85f,steel);
   if(clear)for(float z:{-c+.284f,d-.284f})box(s*(rw-.103f),h-.004f,z,.081f,.132f,.146f,trim);
  }
 }
 if(clear){
  // Right-hand drive, bucket seats, rear bench, dash, steering wheel.
  float y=b+.075f,seat=mid+.242f;
  Paint fabric(taxi?0x4b4241:0x36393e);
  box(0,y-.064f,front-.217f,base*1.83f,.131f,.375f,0x24272b);
  box(0,y-.043f,-back+.283f,base*1.82f,.108f,.524f,fabric);
  for(float a:sides){
   float x=a*.363f;
   m.bar(pt(x,y-.154f,seat+.055f),pt(x,y+.094f,seat),.466f,.137f,fabric);
   for(float z:{seat,seat-.829f}){
    box(x,y+.174f,z,.246f,.178f,.132f,fabric);
    if(close)box(x,y+.164f,z+.061f,.218f,.123f,.019f,0x565152);
   }
   if(close)m.bar(pt(a*.349f-.249f,b+.067f,front-.06f),pt(a*.349f+.299f,b+.086f,front-.094f),.017f,.018f,trim);
  }
  occupant(.363f,y+.208f,seat+.179f,id,true);
  if(id%3==0)occupant(-.363f,y+.19f,seat-.651f,id/5,false);
  auto hub=pt(.363f,y-.01f,seat+.643f);
  m.tube(hub-f*.025f,hub+f*.021f,.139f,.139f,trim,10,false);
  m.bar(hub-r*.133f,hub+r*.133f,.022f,.04f,trim);
  box(0,peak-.039f,d+.002f,.217f,.074f,.043f,trim);
  if(taxi&&id%3!=0){
   box(-.344f,y+.043f,front-.264f,.248f,.103f,.072f,trim);
   m.text(pt(-.344f,y+.043f,front-.222f),-r,Y,.084f,"FOR HIRE",{0xff3925,LABEL,.97f},.204f);
  }
 }
 if(taxi){
  float z=(d-c)*.5f;
  box(0,h+.016f,z,.563f,.043f,.237f,trim);
  Paint light(0xfff9df,PLAIN,.87f);
  m.rect(pt(0,h+.196f,z),r*.467f,f*.203f,light);
  for(float s:sides){
   m.quad(pt(-.279f,h+.034f,z+s*.102f),pt(.279f,h+.034f,z+s*.102f),
          pt(.234f,h+.196f,z+s*.102f),pt(-.234f,h+.196f,z+s*.102f),light);
   m.quad(pt(s*.279f,h+.034f,z-.102f),pt(s*.279f,h+.034f,z+.102f),
          pt(s*.234f,h+.196f,z+.102f),pt(s*.234f,h+.196f,z-.102f),light);
   if(lod)m.text(pt(0,h+.112f,z+s*.108f),-r*s,Y,.175f,"TAXI",{0xcc171c,LABEL,.31f},.449f);
  }
 }
}

inline void Vehicle::bus(bool mini,const BusService*service){
 RNG rng(id);
 float w=mini?1.012f:1.235f,l=mini?3.47f:5.56f,h=mini?2.64f:4.334f;
 float k=mini?.214f:.262f,face=w-k,half=l-k;
 float rad=mini?.36f:.489f,bottom=mini?.253f:.22f,low=mini?1.124f:1.116f;
 float header=mini?2.043f:2.156f,ceiling=mini?2.45f:4.145f;
 int scheme=rng.i(4);
 if(service)scheme=mini?1:0;
 Paint body(mini?0xffedc6:scheme==0?0xd31e28:scheme==1?0xf9cb41:scheme==2?0xd6b77c:0xedebe1,METAL);
 Paint stripe(mini?(scheme==0?0xc62122:0x16864e):scheme==0?0x321f33:scheme==1?0x175eae:0x87232e,METAL);
 Paint roof=mini?stripe:Paint(0xe4e4dc,METAL);
 Paint chair(scheme%2?0x254972:0x6a3641);
 bool clear=lod>=2,close=lod==3;
 struct RouteSign{const char*number,*place,*en;};
 static constexpr RouteSign routes[]={
  {"1A","尖沙咀","TSIM SHA TSUI"},{"6","九龍城","KOWLOON CITY"},{"104","中環","CENTRAL"},
  {"2","旺角","MONG KOK"},{"112","銅鑼灣","CAUSEWAY BAY"},{"15","中環碼頭","CENTRAL PIERS"}};
 auto sign=rng.pick(routes);
 if(service)sign={service->code.c_str(),service->zh.c_str(),service->destination.c_str()};
 auto destination=[&](vec3 at,vec3 axis,float span,float height,bool english){
  Paint led(0xffa937,LABEL,1.19f);
  m.text(at-axis*(span*.34f),axis,Y,height*.86f,sign.number,led,span*.264f);
  if(!*sign.place){
   m.text(at+axis*(span*.139f),axis,Y,height*.65f,sign.en,led,span*.61f);return;
  }
  m.text(at+axis*(span*.139f)+Y*(english?.133f*height:0),axis,Y,height*(english?.585f:.779f),sign.place,led,span*.61f);
  if(english)m.text(at+axis*(span*.139f)-Y*(height*.281f),axis,Y,height*.28f,sign.en,led,span*.601f);
 };
 // Rounded end panels share the corner centres with the upper saloon.
 // Keep the side glazing planar, with narrow curved return panes.
 auto band=[&](float a,float b,Paint paint,bool transparent,bool sideWalls=true,float inset=0.f){
  for(float s:sides){
   vec3 dy=Y*(b-a);
   float z=l-inset,x=w-inset;
   if(sideWalls){
    if(transparent&&clear&&service&&s<0&&a==low){
     auto bay=[&](float start,float end){m.pane(pt(-x,(a+b)*.5f,(start+end)*.5f),-f*(end-start),dy,pane);};
     if(mini){bay(-half,.574f);bay(1.508f,half);}
     else{bay(-half,.107f);bay(1.393f,half-1.339f);bay(half-.053f,half);}
    }else if(transparent&&clear)m.pane(pt(s*x,(a+b)*.5f,0),f*(2*s*half),dy,pane);
    else side(s,x,(a+b)*.5f,0,2*half,b-a,paint);
   }
   if(transparent&&s>0&&lod){
    // A swept screen in front of the destination housing. The two
    // shoulders meet the quarter panes with no gap or opaque backing.
    auto screen=[&](float t,bool upper){
     float reach=upper?.047f:.189f;
     return pt(face*t,upper?b:a,z+reach*(1-t*t));
    };
    int segments=clear?6:2;
    for(int i=0;i<segments;i++){
     float u=2.f*i/segments-1,v=2.f*(i+1)/segments-1;
     auto bl=screen(u,false),br=screen(v,false),tr=screen(v,true),tl=screen(u,true);
     window(bl,br,tr,tl,clear);
     if(clear){
      m.quad(bl,br,pt(face*v,a-.044f,z),pt(face*u,a-.044f,z),trim);
      m.quad(tl,tr,pt(face*v,b+.032f,z),pt(face*u,b+.032f,z),trim);
      m.bar(bl,br,.044f,.058f,trim);
      m.bar(tl,tr,.041f,.058f,trim);
     }
    }
    if(clear){
     for(float j:sides)m.bar(screen(j,false),screen(j,true),.067f,.077f,trim);
     if(mini||a==low)m.bar(screen(0,false),screen(0,true),.061f,.063f,trim);
    }
   }else if(transparent&&clear)m.pane(pt(0,(a+b)*.5f,s*z),-r*(2*s*face),dy,pane);
   else end(s,0,(a+b)*.5f,z,2*face,b-a,paint);
   for(float j:sides){
    auto center=pt(j*face,a,s*half);
    int pieces=clear?4:lod?2:1;
    for(int q=0;q<=pieces;q++){
     float ang=.5f*PI*q/pieces;
     vec3 normal=r*(j*cos(ang))+f*(s*sin(ang)),v=center+normal*(k-inset);
     strip(v,v+dy,normal,normal,transparent?glass:paint,q==0);
    }
   }
  }
 };
 box(0,.438f,0,w*2-.68f,.39f,half*2,trim);
 for(float s:sides){
  bool entrances=service&&s<0&&clear;
  if(mini)arches(s,w,half,low,bottom,body,rad,.243f,{-1.817f,2.025f},entrances);
  else arches(s,w,half,low,bottom,body,rad,.295f,{-3.739f,-2.36f,3.073f},entrances);
 }
 band(bottom,low,body,false,false);
 band(low,header,glass,true);
 band(header,mini?ceiling:2.688f,mini?stripe:body,false);
 if(!mini)band(2.688f,ceiling,glass,true);
 band(ceiling,h-.065f,roof,false,true,.012f);
 // Curved roof and A/C pod.
 int segments=lod?6:2;
 for(int i=0;i<=segments;i++){
  float t=2.f*i/segments-1;
  vec3 n=unit(Y+t*.26f*r);
  float y=h-.065f*t*t;
  strip(pt((w-.012f)*t,y,-half),pt((w-.012f)*t,y,half),n,n,roof,i==0);
 }
 for(float s:sides){
  for(int j=0;j<segments;j++){
   auto point=[&](int i){
    float t=2.f*i/segments-1;
    return pt((w-.012f)*t,h-.065f*t*t,s*half);
   };
   m.tri(pt(0,h-.065f,s*half),point(j),point(j+1),roof);
  }
  m.quad(pt(-w+.012f,h-.065f,s*half),pt(w-.012f,h-.065f,s*half),
         pt(face,h-.065f,s*(l-.012f)),pt(-face,h-.065f,s*(l-.012f)),roof);
 }
 box(0,h+.062f,-l*.424f,w*1.52f,.188f,l*.715f,0xc3c7c6);
 if(lod){
  for(float z:{-.55f,-.298f}){
   auto center=pt(0,h+.163f,l*z);
   m.circle(center,r*.376f,f*.376f,0x434a4d,12);
   if(clear)for(int j=-3;j<=3;j++)m.rect(center+Y*.006f+f*(.081f*j),r*.749f,f*.023f,steel);
  }
  box(0,h+.037f,l*.51f,.899f,.097f,.764f,0xafb6b9);
 }
 float dh=(mini?ceiling:2.688f)-header;
 float ledY=header+dh*.5f;
 end(1,0,ledY,l+.012f,2*face,dh,trim);
 end(-1,0,ledY,l+.016f,.796f,dh*.803f,trim);
 if(fineStops)for(float s:sides)highStop(s*(face+.4f)*.5f,ledY,l+.012f,face-.537f);
 if(lod){
  destination(pt(0,ledY,l+.026f),-r,face*1.93f,dh*.88f,clear);
  m.text(pt(0,ledY,-l-.03f),r,Y,.31f,sign.number,{0xffaa23,LABEL,1.13f},.692f);
 }
 // Front valance, split bumper, cooling vents and lamp surrounds.
 for(float s:sides){
  end(s,0,bottom+.127f,l+.006f,2*face,.254f,stripe);
  end(s,0,bottom+.056f,l+.014f,2*face,.073f,trim);
  end(s,0,.689f,l+.007f,face*1.04f,.316f,trim);
  if(lod&&s>0){
   end(s,0,.874f,l+.011f,face*1.176f,.028f,steel);
   end(s,0,low-.039f,l+.012f,2*face,.083f,trim);
   for(float j:sides){
    auto corner=[&](float x,float y){return pt(j*(face-x),y,l+.015f);};
    m.quad(corner(0,.481f),corner(.294f,.496f),corner(.397f,.88f),corner(0,.942f),trim);
    m.quad(corner(0,.962f),corner(.388f,.895f),corner(.397f,.925f),corner(0,1.022f),stripe);
    m.quad(corner(.414f,.521f),corner(.395f,.529f),corner(.46f,.814f),corner(.483f,.836f),steel);
   }
  }
  lamps(s,face-.165f,.668f,l+.023f,.319f,.195f,mini);
  plate(s,.412f,l+.031f);
  if(!lod)continue;
  for(int j=0;j<5;j++)end(s,0,.57f+.06f*j,l+.014f,face*1.025f,.019f,steel);
  for(float a:sides){
   end(s,a*(face-.099f),ceiling+.048f,l+.005f,.124f,.056f,s>0?amber:red);
   if(clear)end(s,a*(face-.161f),.852f,l+.032f,.286f,.042f,s>0?white:red);
  }
  if(clear){
   m.text(pt(0,.956f,s*(l+.016f)),-s*r,Y,.124f,"HK  "+to_string(id%9000+1000),{0x272829,LABEL,.08f},.586f);
   auto blade=[&](float t,float height){
    return pt(face*s*t,low+height,l+.024f+(.19f-.141f*height/(header-low))*(1-t*t));
   };
   m.bar(blade(.804f,.034f),blade(.465f,.285f),.024f,.024f,trim);
   m.bar(blade(.148f,.255f),blade(.465f,.285f),.024f,.026f,trim);
   m.bar(blade(.465f,.285f),blade(.874f,.315f),.024f,.026f,trim);
  }
 }
 if(!mini){
  // Black engine intake and a narrow rear quarter with vertical brake lamps.
  end(-1,0,1.505f,l+.009f,2*face,.811f,0x323336);
  if(lod)for(int i=0;i<8;i++)end(-1,0,1.17f+i*.095f,l+.021f,face*1.91f,.037f,steel);
 }
 for(float s:sides){
  float x=w+.011f;
  auto skirt=[&](float a,float b){
   side(s,x,mini?.378f:.419f,(a+b)*.5f,b-a,mini?.148f:.072f,stripe);
   if(lod)side(s,x+.004f,mini?.472f:.489f,(a+b)*.5f,b-a,.017f,steel);
  };
  float gap=1.12f*rad;
  bool entrances=service&&s<0&&clear;
  if(mini){skirt(-half,-1.817f-gap);skirt(-1.817f+gap,entrances?.574f:2.025f-gap);skirt(2.025f+gap,half);}
  else{
   skirt(-half,-3.739f-gap);
   if(entrances){skirt(-2.36f+gap,.107f);skirt(1.393f,3.073f-gap);skirt(3.073f+gap,half-1.339f);}
   else{skirt(-2.36f+gap,3.073f-gap);skirt(3.073f+gap,half);}
  }
  if(!mini)side(s,x,2.32f,0,2*half,.09f,stripe);
  for(int deck=0;deck<(mini?1:2);deck++){
   float floor=deck?2.359f:mini?.555f:.395f;
   float lo=deck?2.688f:low,hi=deck?ceiling:header;
   if(lod){
    int bays=mini?5:8;
    for(int i=0;i<=bays;i++){
     float z=mix(-half,half,float(i)/bays);
     if(entrances&&!deck&&(abs(z-(mini?1.041f:.75f))<(mini?.47f:.65f)||(!mini&&z>half-1.34f&&i!=bays)))continue;
     if(clear)box(s*(w-.016f),(lo+hi)*.5f,z,.068f,hi-lo,.077f,trim);
     else side(s,w+.012f,(lo+hi)*.5f,z,.091f,hi-lo,trim);
    }
    for(float y:{lo,hi})side(s,w+.012f,y,0,2*half,.07f,trim);
    if(mini||clear)side(s,w+.013f,hi-.222f,0,2*half,.031f,trim);
    if(!clear)for(int j=0;j<bays;j++)
     side(s,w+.017f,hi-.127f,mix(-half,half,(j+.5f)/bays),2*half/bays-.24f,.043f,warm);
   }
   if(!clear)continue;
   if(s>0){
    box(0,floor-.067f,0,2*w-.118f,.134f,2*half,0x464646);
    box(0,hi+.038f,0,2*w-.11f,.076f,2*half,0xc7c8bb);
   }
   box(s*.577f,hi-.035f,0,.08f,.041f,half*1.91f,warm);
   if(!entrances||deck)box(s*(w-.091f),lo-.082f,0,.094f,.164f,2*half,0x36393e);
   // Upper deck rows have a central aisle. Leave the left door wells,
   // driver, and the forward stairwell unoccupied on the lower deck.
   int rows=mini?6:12;
   int transfer=service&&deck&&s<0?upperWindowSeat(id):-1;
   for(int i=0;i<rows;i++){
    float z=-half+.334f+i*.842f;
    if(!deck&&(z>half-1.6f||(s<0&&abs(z-(mini?1.041f:.739f))<.917f)))continue;
    float seatX=s*(w-.518f);
    if(close){
     box(seatX,floor+.778f,z,.811f,.669f,.112f,chair);
     m.rect(pt(seatX,floor+1.10f,z),r*.791f,f*.132f,0x858272);
     m.rect(pt(seatX,floor+.442f,z+.213f),r*.83f,f*.432f,chair);
    }else{
     m.rect(pt(seatX,floor+.781f,z),r*.811f,Y*.668f,chair);
     m.rect(pt(seatX,floor+1.133f,z),r*.81f,Y*.071f,0x858272);
    }
    if(i%3==1)box(s*(w-.912f),(floor+hi)*.5f,z,.036f,hi-floor,.036f,0xffb523);
    auto key=hash32(id+u32(i+33*deck+(s>0?17:0)));
    if(transfer==12&&i==0)
     occupant(s*(w-.74f),floor+1.192f,z+.208f,hash32(id+44u),false,!close);
    if(i==transfer)key=hash32(id+44u);
    if(key%5<2&&!(i==11&&transfer>=0)){
     bool simple=(!mini&&i%3!=0)||!close;
     occupant(s*(w-.313f),floor+1.192f,z+.208f,key,false,simple);
    }
   }
  }
  if(clear){
   for(float panel:{-half+.36f,half-.284f,-1.433f,-.322f,1.394f}){
    float lo=mini?.489f:.496f;
    if(mini&&abs(abs(panel)-1.973f)<.614f)continue;
    side(s,x+.004f,(lo+low)*.5f,panel,.013f,low-lo,0x514b44);
   }
   if(!mini)for(float panel:{-.94f,1.661f}){
    side(s,x+.008f,.95f,panel,.136f,.062f,trim);
    side(s,x+.012f,.949f,panel,.079f,.019f,steel);
   }
   side(s,x+.019f,.542f,-half+.358f,.465f,.072f,amber);
   side(s,x+.019f,.671f,-half+.358f,.465f,.104f,red);
  }
  if(lod){
   for(float marker:{-half+.132f,-.891f,half-.177f})side(s,x+.013f,.301f,marker,.108f,.041f,amber);
   // Mirror arms reach out from the front pillars.
   auto a=pt(s*(w-.086f),header-.097f,l-.052f),b=pt(s*(w+.182f),header-.187f,l+.108f);
   m.bar(a,b,.055f,.061f,trim);
   box(s*(w+.182f),header-.323f,l+.108f,.158f,.345f,.109f,trim);
   end(-1,s*(w+.182f),header-.323f,-l-.046f,.134f,.302f,glass);
   if(mini){
    m.text(pt(s*(x+.006f),2.284f,-.238f),s*f,Y,.226f,"公共小型巴士  19 座位",{0xfffaf0,LABEL,.31f},4.126f);
    m.text(pt(s*(x+.007f),.914f,-1.138f),s*f,Y,.152f,"PUBLIC LIGHT BUS  19 SEATS",{0x20262c,LABEL,.077f},2.612f);
   }else{
    // Bilingual vinyl wrap printed directly between the decks.
    side(s,x+.009f,2.421f,-1.15f,7.05f,.457f,0x16465b);
    auto ad=[&](float z,float y){return pt(s*(x+.015f),2.421f+y,-1.15f+s*z);};
    for(float a:sides){
     m.quad(ad(a*3.52f,-.225f),ad(a*1.36f,-.225f),ad(a*2.39f,.225f),ad(a*3.52f,.225f),0x198f9b);
     m.quad(ad(a*3.52f,-.225f)+s*r*.006f,ad(a*2.18f,-.225f)+s*r*.006f,ad(a*3.28f,.225f)+s*r*.006f,ad(a*3.52f,.225f)+s*r*.006f,0x7bc2c1);
    }
    m.text(ad(0,.051f)+r*s*.006f,f*s,Y,.252f,"維多利亞港",{0xfff4da,LABEL,.38f},2.89f);
    m.text(ad(0,-.129f)+r*s*.006f,f*s,Y,.121f,"VICTORIA  HARBOUR",{0xfff4da,LABEL,.38f},2.713f);
    side(s,x+.01f,ledY,half-1.201f,2.283f,.406f,trim);
    destination(pt(s*(x+.022f),ledY,half-1.201f),f*s,2.14f,.349f,clear);
    side(s,x+.002f,1.488f,-half+.496f,.972f,.732f,trim);
    if(clear)for(int i=0;i<7;i++)side(s,x+.013f,1.212f+i*.089f,-half+.496f,.949f,.037f,steel);
   }
  }
 }
 for(int i=0;i<(mini?1:2);i++){
  float z=mini?1.041f:i?.75f:half-.696f;
  float span=mini?.934f:1.286f,x=w+.036f;
  if(service&&clear){
   float floor=mini?.555f:.395f,open=service->doors;
   box(-w+.064f,floor-.053f,z,.234f,.106f,span,0xfabe22);
   for(float j:sides){
    box(-w,1.2f,z+j*span*.5f,.069f,header-.176f,.056f,trim);
    box(-w+.116f,1.3f,z+j*span*.49f,.043f,1.3f,.043f,0xffb323);
    // Two folding leaves retract against each jamb.
    float width=span*(.5f-.429f*open),at=z+j*(span-width)*.5f;
    box(-x,.64f,at,.042f,.77f,width,trim);
    m.pane(pt(-x,(1+header)*.5f,at),-f*width,Y*(header-1),pane);
    for(float a:sides)box(-x,1.536f,at+a*(width-.032f)*.5f,.055f,header-1,.035f,trim);
    if(open<.4f)side(-1,x+.025f,.714f,at,width*.76f,.517f,glass);
   }
   continue;
  }
  side(-1,x,.709f,z,span,low-.206f,trim);
  for(float s:sides){
   box(-x,1.2f,z+s*span*.485f,.07f,header-.176f,.063f,trim);
   side(-1,x+.025f,.718f,z+s*span*.236f,span*.392f,.656f,glass);
   if(clear)box(-w+.118f,1.294f,z+s*span*.278f,.057f,1.058f,.044f,0xffb323);
  }
  box(-x,1.17f,z,.073f,header-.232f,.068f,trim);
  side(-1,x+.03f,.282f,z,span,.052f,0xffb01d);
  if(clear){
   side(-1,x+.012f,1.583f,z+.235f,.263f,.123f,0x1d7053);
   m.text(pt(-x-.021f,1.581f,z+.235f),-f,Y,.104f,i?"出口":"入口",{0xf9faf3,LABEL,.197f},.237f);
   side(-1,x+.028f,.389f,z,span-.064f,.056f,0xddb428);
  }
 }
 if(clear){
  float y=mini?1.633f:1.592f;
  if(service&&service->cab)box(.484f,y-.515f,l-.231f,.824f,.327f,.427f,0x333333);
  else box(.484f,y-.427f,l-.368f,.812f,.243f,.601f,0x333333);
  box(.484f,y-.211f,l-1.21f,.536f,.746f,.138f,chair);
  if(!service||!service->cab)occupant(.484f,y,l-.982f,id,true);
  box(.014f,y-.364f,l-1.059f,.041f,1.802f,.041f,0xefaf14);
  if(!service||!service->cab)m.tube(pt(.484f,y-.297f,l-.481f),pt(.484f,y-.278f,l-.445f),.183f,.183f,trim,10,false);
  if(!mini)m.bar(pt(-face,2.91f,l-.124f),pt(face,2.91f,l-.124f),.044f,.054f,steel);
 }
}
} // detail

// Integrated travel keeps the wheels still under braking, including at the
// wrap of a closed circuit. Yaw the front axle into a bend.
inline void roadAtTravel(Mesh&m,vec3 base,vec3 facing,int kind,u32 stableID,float distance,float travel,
                         int quality,bool braking=false,int indicator=0,float steer=0){
 bool large=kind==2||kind==3;
 float d=distance*(quality>=2?1.f:quality==1?1.36f:1.94f)*(large?.84f:1.f);
 int lod=d<12.f&&quality>0?3:d<23.f?2:d<53.f?1:0;
 detail::Span start(m);
 detail::Vehicle car(m,base,unit(horiz(facing)),stableID,lod,travel);
 car.braking=braking;car.fineStops=quality>=3&&lod>=2;car.indicator=indicator;car.steer=steer;
 if(large)car.bus(kind==3);else car.sedan(kind==1);
 if(abs(facing.y)>.0001f){
  float grade=atan2(facing.y,length(horiz(facing)));
  start.rotate(m,base,mat3(rotate(mat4(1),grade,car.r)));
 }
}
inline void roadAtSpeed(Mesh&m,vec3 base,vec3 facing,int kind,u32 stableID,float distance,float time,int quality,float speed){
 roadAtTravel(m,base,facing,kind,stableID,distance,time*speed,quality);
}
inline void road(Mesh&m,vec3 base,vec3 facing,int kind,u32 stableID,float distance,float time,int quality){
 roadAtSpeed(m,base,facing,kind,stableID,distance,time,quality,7.2f);
}
} // mobility
