#pragma once
#include "ultra_street_shapes.hpp"
#include "mesh_sweep.hpp"

// Street fittings on surveyed blank returns. Nothing here opens a door,
// invents a frontage, overlaps a shop bay or changes pedestrian clearance.
// Depth is measured from the masonry, positive towards the pavement.
namespace frontage::lane {
struct Fittings : ultra_street::Bench {
 using Bench::Bench;
 const Paint steel{0x848782,METAL},edge{0xb6b8ad,METAL},seam{0x282e2e};

 // Notice on an existing surface, with a folded corner, an older paper
 // edge and tape. Print follows the paper, including its small rotation.
 void notice(float x,float y,float z,float w,u32 id,bool closed=false)const{
  RNG rng(id+9203);
  float angle=rng.range(-.096f,.096f);
  vec3 u=r*cos(angle)+Y*sin(angle),v=Y*cos(angle)-r*sin(angle);
  float h=w*(closed?.741f:1.393f);
  vec3 c=at(x,y,z);
  auto pos=[&](float a,float b,float depth){return c+u*(a*w)+v*(b*h)+n*depth;};
  auto strip=[&](float a,float b,float d,float j,float depth,Paint paint){
   m.rect(pos(a,b,depth),u*(w*d),v*(h*j),paint);
  };
  constexpr u32 sheets[]={0xece3cd,0xd4ceb4,0xe6ca77,0xebd2bc,0xd6ded6};
  constexpr u32 inks[]={0x92221a,0x353934,0x952b23,0x254557,0x9b2824};
  constexpr const char* trades[]={"電器維修","裝修工程","專業清潔","冷氣安裝","紙皮回收"};
  u32 ink=rng.pick(inks);
  vec3 paper=rgb(closed?0xece7d7:rng.pick(sheets));
  strip(-.019f,-.015f,1.04f,1.021f,0,paper*.54f);
  strip(.037f,.014f,.974f,.977f,.001f,paper*.78f);
  // A cut lower corner curls away perpendicular to the diagonal.
  vec3 a=pos(-.5f,-.5f,.002f),b=pos(.321f,-.5f,.002f),d=pos(.5f,-.362f,.002f);
  vec3 e=pos(.5f,.5f,.002f),f=pos(-.5f,.5f,.002f);
  m.quad(a,b,e,f,paper);
  m.tri(b,d,e,paper);
  m.tri(b,pos(.447f,-.452f,.002f+w*.082f),d,paper*.82f);
  auto line=[&](float row,float size,const char* text,u32 color){
   m.text(pos(0,row,.0046f),u,v,w*size,text,{color,LABEL},w*.874f);
  };
  strip(0,.381f,.937f,.129f,.0033f,ink);
  line(.381f,closed?.084f:.136f,closed?"通告":"告示",0xf4ead8);
  line(.132f,.209f,closed?"今日休息":rng.pick(trades),ink);
  strip(0,-.015f,.878f,.015f,.0032f,ink);
  if(closed)line(-.193f,.124f,"CLOSED",0x382f25);
  else{
   for(int i=0;i<4;i++){
    float width=rng.range(.478f,.835f);
    strip(width*.5f-.409f,-.101f-i*.058f,width,.016f,.0032f,0x4f4a3e);
   }
   for(int i=0;i<6;i++)strip(-.362f+.112f*i,-.396f,.022f,.111f,.0032f,ink);
  }
  for(float j:{-.36f,.36f})
   m.rect(pos(j,.5f,.006f),u*(w*.229f)+v*w*(j*.137f),v*(w*.087f)-u*w*(j*.051f),0xcbb88c);
 }

 void bills(float x,float y,float w,u32 id,float z=.002f)const{
  RNG rng(id+1661);
  // Slivers of older bills remain beside the relatively new one.
  for(int j=0;j<5;j++){
   float dx=rng.range(-.361f,.361f)*w,dy=rng.range(-.469f,.437f);
   float size=rng.range(.059f,.21f)*w;
   auto q=at(x+dx,y+dy,z+.0008f*j);
   vec3 tint=rgb(j%3==0?0xc0ad76:0xd9d3bb)*rng.range(.61f,.934f);
   m.quad(q-r*size*.48f,q+r*size*.38f-Y*size*.138f,
          q+r*size*.454f+Y*size*.591f,q-r*size*.314f+Y*size*.469f,tint);
  }
  float size=min(.277f,.627f*w);
  notice(x-.061f*w,y+.094f,z+.004f,size,id);
  if(rng.yes(.614f))notice(x+.143f*w,y-.23f,z+.009f,size*.701f,id+947);
 }

 // Hinged enamel covers, pressed pull cups and bilingual lettering.
 void inlet(float x,float y,float w)const{
  face(x,y-.027f,.012f,w+.076f,.564f,0x4c4941);
  box(x,y,.032f,w,.494f,.071f,{0xb7b8ab,METAL});
  face(x,y+.233f,.07f,w-.016f,.011f,0xe8e5d7);
  face(x,y,.069f,w-.045f,.445f,seam);
  for(float s:{-1.f,1.f}){
   float px=x+s*(w-.051f)*.25f,d=(w-.064f)*.5f;
   m.rect(at(px,y,.072f),r*d,Y*.427f,{0xe9ebdb,PLASTER},{.14f,.22f},{.376f,.382f});
   label(px,y+.084f,.075f,d-.067f,.058f,"F.S. INLET",0x452920,0);
   label(px,y+.007f,.075f,d-.061f,.063f,"消防入水掣",0x762d23,0);
   face(px,y-.106f,.075f,.094f,.043f,steel);
   face(px,y-.103f,.077f,.072f,.028f,seam);
   face(px,y-.09f,.079f,.074f,.008f,edge);
   for(float dy:{-.156f,.156f})face(px+s*d*.492f,y+dy,.078f,.021f,.064f,steel);
  }
 }

 // Owners' committee bulletin board. Separate leaflets share one
 // shallow aluminium frame and a projecting rain lip.
 void board(float x,float y,float w,u32 id)const{
  RNG rng(id+1287);
  float height=rng.range(.736f,.856f);
  Paint felt(rng.yes(.58f)?0x324d49:0x5d3633);
  face(x,y-.026f,.003f,w+.046f,height+.04f,0x423e38);
  box(x,y,.028f,w,height,.062f,steel);
  face(x,y,.061f,w-.027f,height-.026f,seam);
  face(x,y,.063f,w-.061f,height-.064f,felt);
  box(x,y+height*.5f,.054f,w+.049f,.035f,.128f,edge);
  label(x,y+height*.5f-.125f,.066f,w-.262f,.103f,"大廈通告",0xe4cc91,0);
  face(x,y+height*.5f-.196f,.066f,w-.149f,.009f,0xb7a175);
  float page=(w-.165f)/3.f;
  for(int j=-1;j<=1;j++){
   float center=x+j*(page+.021f);
   float right=page*.441f;
   float top=y+height*.5f-rng.range(.25f,.307f);
   float rise=rng.range(.323f,.382f);
   vec3 tint=rgb(j==1?0xe0c88d:j?0xe2ddcf:0xe9e9df);
   face(center,top-rise*.5f,.066f,page,rise,tint);
   label(center,top-.055f,.068f,page*.841f,.042f,
         j==1?"送貨時間":j?"維修通告":"清潔時間",j?0x782521:0x333333,0);
   for(int k=0;k<7;k++){
    float width=page*rng.range(.436f,.847f),py=top-.108f-k*.026f;
    face(center-right+width*.5f,py,.068f,width,rng.range(.003f,.0062f),0x6a655b);
   }
   face(center+.209f*page,top-rise+.024f,.068f,page*.296f,.009f,0x8e3725);
   m.circle(at(center,top-.013f,.07f),r*.01f,Y*.01f,0x932820,6);
  }
  for(float s:{-1.f,1.f})face(x+s*(w*.5f-.023f),y,.065f,.012f,height-.024f,edge);
 }
 // Satin-metal mail compartments beneath a ventilated grille. Slightly
 // mismatched doors, upturned slot lips and scraps of adhesive labels.
 void letters(float x,float w,float h,u32 id)const{
  RNG rng(id+2833);
  int cols=w<1.064f?2:3,rows=3+rng.i(2);
  float top=min(h-.297f,rng.range(2.28f,2.52f));
  float dx=(w-.089f)/cols,dy=.761f/rows,step=w/(cols*4+1);
  vec3 paint=rgb(rng.yes(.63f)?0x9da197:0x788782);
  box(x,top*.5f-.137f,.037f,w,top+.274f,.08f,{paint*.59f,METAL});
  face(x,top*.5f,.079f,w-.073f,top-.084f,0x1f2929);
  for(int i=1;i<=cols*4;i++){
   float px=x-w*.5f+i*step;
   float gap=top-1.752f;
   auto c=at(px,1.711f+.5f*gap,.093f);
   // Three folded faces give the bars their dark returns as the
   // observer moves from the end of the lane to the front of the gate.
   m.rect(c+n*.014f,r*.028f,Y*gap,edge);
   for(float side:{-1.f,1.f})
    m.rect(c+r*(side*.014f),-n*(side*.028f),Y*gap,{paint*.59f,METAL});
  }
  box(x,top-.012f,.056f,w+.027f,.051f,.115f,steel);
  for(float side:{-1.f,1.f})
   box(x+side*(w*.5f-.018f),top*.5f-.109f,.051f,.04f,top+.218f,.112f,steel);
  for(int j=0;j<cols;j++){
   float px=x+dx*(j+.5f-cols*.5f);
   face(px,.482f,.081f,dx-.009f,.834f,{paint*rng.range(.58f,.78f),METAL});
   face(px,.156f,.084f,dx-.04f,.084f,{paint*.43f,METAL});
   for(float y:{.281f,.32f,.359f})face(px,y,.084f,dx-.09f,.014f,seam);
   for(int k=0;k<rows;k++){
    float y=1.695f-(k+.5f)*dy;
    m.rect(at(px,y,.082f),r*(dx-.008f),Y*(dy-.007f),{paint*rng.range(.764f,1.11f),METAL});
    float lip=y+.217f*dy;
    face(px,lip,.085f,dx-.078f,.033f,seam);
    m.rect(at(px,lip+.021f,.091f),r*(dx-.068f),Y*.013f-n*.018f,edge);
    face(px+.301f*dx,y-.163f*dy,.086f,.025f,.027f,edge);
    face(px+.301f*dx,y-.163f*dy,.088f,.005f,.017f,seam);
    if(rng.yes(.73f)){
     float q=px-.112f*dx;
     face(q,y-.149f*dy,.085f,.361f*dx,.036f,rng.yes(.31f)?0x954032:0xe5dfcf);
     face(q,y-.15f*dy,.087f,.264f*dx,.009f,0x534636);
    }
   }
  }
  for(float y:{.918f,1.713f})box(x,y,.083f,w,.037f,.05f,edge);
  if(rng.yes(.66f))notice(x+.19f,.686f,.086f,.166f,id+832);
  for(int j=0;j<4;j++){
   float px=x+w*rng.range(-.348f,.319f),y=rng.range(.42f,.794f);
   m.rect(at(px,y,.084f+.001f*j),r*.047f+Y*.006f,Y*.017f,j%2?0xa29777:0x737369);
  }
 }

 // Wall penetration, conduit elbows, strap clips and a service loop. Keep
 // the loop as a ribbon along the plane of the masonry, with no free ends.
 void conduit(float x,float h,float side,u32 id,bool loop)const{
  RNG rng(id+1247);
  constexpr u32 colors[]={0x919187,0x6a726b,0x725d49,0x9a4635,0xb7b8ac};
  Paint pipe(rng.pick(colors),METAL);
  float z=.079f,d=.053f,j=1.92f,dx=-side*.103f;
  mesh_detail::pipe(m,d,pipe,{
   at(x,-.338f,z),at(x,j-.059f,z),at(x+.135f*dx,j+.019f,z),
   at(x+.87f*dx,j+.173f,z),at(x+dx,j+.235f,z),at(x+dx,h-.291f,z),
   at(x+dx,h-.228f,.067f),at(x+dx,h-.179f,.022f),at(x+dx,h-.163f,-.059f)},7);
  face(x+dx,h-.163f,.002f,.151f,.173f,seam);
  for(float y:{.313f,1.701f,h-.361f}){
   float atX=x+(y>j?dx:0);
   box(atX,y,.036f,.162f,.035f,.08f,steel);
   m.rod(at(atX,y-.024f,z),at(atX,y+.024f,z),.061f,edge,7);
  }
  Paint boot(0x494941,METAL);
  turn(at(x,0,z),Y,7,{{-.339f,.066f,boot},{.184f,.066f,boot},{.203f,.05f,boot}});
  if(!loop)return;
  float px=x-side*.319f;
  m.rod(at(px,h-.214f,.043f),at(px,1.85f,.043f),.012f,seam,5);
  box(px,h-.205f,.021f,.056f,.062f,.068f,steel);
  box(px,1.922f,.06f,.176f,.248f,.122f,{0x6c736d,METAL});
  face(px,1.922f,.123f,.148f,.223f,edge);
  face(px,1.943f,.125f,.106f,.053f,0xe8b44a);
  face(px,1.947f,.127f,.078f,.018f,seam);
  vec3 prev{},delta{};
  for(int i=0;i<=18;i++){
   float t=i*(2*PI/18.f),s=sin(t),c=cos(t);
   vec3 q=at(px+.094f*s,1.571f+.266f*c,.095f);
   vec3 across=unit(r*(.266f*s)+Y*(.094f*c))*.012f;
   if(i)m.quad(prev+delta,prev-delta,q-across,q+across,seam);
   prev=q;delta=across;
  }
 }

 // Wide returns may have a service drop beside the compact fitting.
 // Carry the run behind the risers, terminate both ends at the masonry
 // and tuck the junction and switch clear of the main grille.
 void feed(float w,float h,u32 id)const{
  RNG rng(id+3321);
  float span=w*.5f-.287f,top=min(h-.241f,3.073f);
  float x=rng.yes(.5f)?-span:span;
  float y=rng.range(1.462f,1.861f);
  float sag=rng.range(.073f,.171f);
  for(float end:{-span,span}){
   box(end,top,.033f,.112f,.146f,.073f,steel);
   face(end,top,.073f,.088f,.112f,edge);
  }
  for(float d:{.025f,-.023f}){
   vec3 prev=at(-span,top+d,.021f);
   float gauge=d<0?.009f:.015f;
   for(int j=1;j<=9;j++){
    float s=j/9.f;
    auto q=at((2.f*s-1.f)*span,top+d-4.f*s*(1.f-s)*(sag+d),.021f);
    m.quad(prev-Y*gauge,q-Y*gauge,q+Y*gauge,prev+Y*gauge,seam);
    prev=q;
   }
  }
  m.rod(at(x,y,.043f),at(x,top-.062f,.043f),.021f,steel,6);
  box(x,y,.059f,.259f,.362f,.119f,{0x5f615b,METAL});
  face(x,y,.121f,.233f,.334f,edge);
  face(x,y+.094f,.123f,.182f,.087f,0xe5b443);
  label(x,y+.093f,.125f,.157f,.036f,"小心電力",0x362311,0);
  face(x,y-.046f,.123f,.074f,.108f,seam);
  box(x,y-.051f,.141f,.044f,.058f,.044f,{0x933e2d,METAL});
 }
 // Returns too narrow for a shop, or a gap left by a blocked service span.
 // Keep pipe centres at least 120 mm from the sides of the clear strip.
 void compact(float w,float h,u32 id,bool old)const{
  RNG rng(id+6199);
  int mode=rng.i(8);
  float side=rng.i(2)?1.f:-1.f;
  float width=min(w,2.784f),flank=width*.5f-.121f;
  h=min(h,3.98f);
  if(w>4.42f&&h>3.29f)feed(w,h,id);
  if(mode==0||mode==5){
   float span=min(1.372f,width-.592f),x=-side*(flank-.5f*span);
   letters(x,span,h,id);
   float pier=min(.526f,width-span-.176f),cx=x+side*(span+pier)*.5f;
   float top=min(h-.088f,2.738f);
   m.rect(at(cx,.5f*top-.166f,.008f),r*pier,Y*(top+.332f),
          {old?0xb7a391u:0xbcbab1u,MOSAIC},{0,0},{pier*.8f,(top+.332f)*.8f});
   face(cx,top-.028f,.01f,pier,.045f,edge);
   bills(cx,1.435f,pier,id,.01f);
   return;
  }
  bool loop=mode==1||mode==4||mode==7;
  conduit(side*flank,h,side,id,loop);
  float room=width-(loop?.794f:.487f),x=-side*(flank-room*.5f);
  if(mode==6){
   float span=min(room,1.234f);
   inlet(x,.842f,span);
   m.rod(at(x-side*span*.314f,1.087f,.044f),at(x-side*span*.314f,h-.114f,.044f),
         .037f,{0x854135,METAL},7);
   for(float y:{1.234f,h-.321f})box(x-side*span*.314f,y,.042f,.096f,.032f,.097f,steel);
   box(x-side*span*.314f,h-.111f,.034f,.096f,.064f,.098f,steel);
   if(old)bills(x+side*span*.172f,1.581f,.46f,id);
  }else if(mode==2){
   float span=min(room,.862f),tap=x-side*.249f;
   m.rod(at(tap,-.33f,.043f),at(tap,.776f,.043f),.034f,steel,7);
   box(tap,.292f,.043f,.096f,.042f,.094f,steel);
   box(x,1.101f,.041f,span,.831f,.103f,steel);
   face(x,1.101f,.095f,span-.031f,.792f,seam);
   m.rect(at(x,1.101f,.098f),r*(span-.053f),Y*.762f,{0x77938b,PLASTER},{.1f,.2f},{.41f,.59f});
   for(float dy:{-.234f,.234f})box(x-.5f*span+.028f,1.101f+dy,.104f,.047f,.101f,.033f,edge);
   m.circle(at(x+span*.351f,1.086f,.103f),r*.029f,Y*.029f,edge,8);
   face(x+span*.351f,1.086f,.106f,.009f,.029f,seam);
   for(int k=0;k<4;k++)face(x,.853f+.032f*k,.101f,span-.177f,.012f,0x41554d);
   label(x,1.287f,.104f,span*.57f,.088f,"水錶",0xebe4cc,0);
   if(old)notice(x-.137f,1.898f,.004f,.191f,id);
  }else if(mode==3||mode==7){
   float span=min(1.287f,room);
   box(x,1.235f,.021f,span,.921f,.049f,steel);
   face(x,1.235f,.049f,span-.032f,.883f,seam);
   for(float dx:{-1.f,1.f})
    box(x+dx*(.5f*span-.021f),1.235f,.064f,.04f,.908f,.067f,{0x737870,METAL});
   for(int k=0;k<11;k++){
    float y=.848f+.077f*k;
    m.rect(at(x,y,.067f),r*(span-.061f),Y*.062f-n*.044f,
            {k<2?0x626963u:k%4?0x868981u:0x81867du,METAL});
   }
   if(old)notice(x+.16f,1.979f,.003f,.246f,id);
  }else if(old)bills(x,1.513f,.56f,id);
  else{
   box(x,1.354f,.024f,.427f,.281f,.06f,steel);
   face(x,1.354f,.056f,.409f,.261f,0xd6cdad);
   label(x,1.354f,.059f,.34f,.074f,"私人地方",0x642c23,0);
  }
 }
};

// Paint is clipped to the working face of each folded slat. Its normal
// tilts with the sheet metal and the real breaks remain visible under
// glancing light. A whole curtain shares the same chip and brush seed.
struct Curtain : Fittings {
 using Fittings::Fittings;
 // A brush stroke crosses the roller at an arbitrary angle. Clip the
 // pressure-varying ribbon in wall space and fold each piece back onto
 // the working face of a slat. Adjacent ribs need no additional texture.
 void mark(float w,float pitch,RNG& rng)const{
  float width=min(w*.516f,rng.range(1.348f,1.956f));
  float x=w*rng.range(-.116f,.116f),y=rng.range(.36f,.51f);
  float h=rng.range(.498f,.713f),shear=rng.range(.032f,.133f);
  float gauge=rng.range(.017f,.028f);
  constexpr u32 inks[]={0x84241c,0x28272d,0x782637,0x233141,0x37312b};
  Paint ink(rng.pick(inks));
  float flip=rng.yes(.38f)?-1.f:1.f,phase=rng.range(0,2*PI),tilt=rng.range(-.116f,.116f);
  auto point=[&](vec3 v){
   float wave=sin(v.x*8.f+phase);
   float u=flip*(v.x+.023f*wave)+shear*(v.y-.5f);
   return vec2(x+width*u,y+h*(v.y+tilt*v.x+.068f*wave));
  };
  auto stroke=[&](std::initializer_list<vec3> path){
   vec3 last=*path.begin();
   for(auto it=path.begin()+1;it!=path.end();++it){
    vec2 a=point(last),b=point(*it),axis=normalize(b-a);
    vec2 edge=vec2(-axis.y,axis.x)*gauge;
    vec2 u=edge*last.z,v=edge*it->z;
    a-=axis*.006f;b+=axis*.006f;
    last=*it;
    int first=int((min(a.y-abs(u.y),b.y-abs(v.y))-.124f)/pitch);
    int end=int((max(a.y+abs(u.y),b.y+abs(v.y))-.124f)/pitch);
    for(int i=first;i<=end;i++){
     float low=.124f+(i+.153f)*pitch;
     vec2 q[8]={a+u,a-u,b-v,b+v},clipped[8];
     auto cut=[](vec2*src,int count,vec2*dst,float plane,float side){
      int n=0;
      for(int j=0;j<count;j++){
       vec2 a=src[(j+count-1)%count],b=src[j];
       bool inside=(b.y-plane)*side>=0;
       if(inside!=((a.y-plane)*side>=0))dst[n++]=mix(a,b,(plane-a.y)/(b.y-a.y));
       if(inside)dst[n++]=b;
      }
      return n;
     };
     int count=cut(q,4,clipped,low,1);
     count=cut(clipped,count,q,low+.727f*pitch,-1);
     if(count<3)continue;
     auto fold=[&](vec2 v){return at(v.x,v.y,.0019f-(v.y-low)*.004f/(.727f*pitch));};
     vec3 start=fold(q[0]),prev=fold(q[1]);
     for(int k=2;k<count;k++){
      auto next=fold(q[k]);
      if(len2(cross(prev-start,next-start))>1.e-13f)m.tri(start,prev,next,ink);
      prev=next;
     }
    }
   }
  };
  if(rng.yes(.5f)){
   stroke({{-.51f,.51f,.18f},{-.38f,.894f,.661f},{-.30f,.957f,.836f},
    {-.263f,.762f,1.23f},{-.371f,.219f,1.116f},{-.42f,.169f,.741f},
    {-.358f,.441f,.91f},{-.154f,.814f,.721f},{-.11f,.721f,1.02f},
    {-.219f,.266f,1.19f},{-.121f,.371f,.864f},{.053f,.847f,.856f},
    {.007f,.364f,1.247f},{.104f,.621f,.882f},{.18f,.69f,1.13f},
    {.11f,.303f,.968f},{.356f,.719f,.377f}});
   stroke({{.08f,.958f,.181f},{.327f,1.012f,.886f},{.421f,.897f,.96f},
    {.39f,.66f,1.34f},{.173f,.078f,.314f}});
  }else{
   stroke({{-.489f,.509f,.247f},{-.388f,.776f,.698f},{-.238f,.809f,1.03f},
    {-.301f,.628f,.941f},{-.431f,.41f,1.271f},{-.342f,.194f,.833f},
    {-.157f,.242f,.657f},{-.038f,.761f,.892f},{-.128f,.963f,.656f},
    {-.201f,.837f,.877f},{-.211f,.557f,1.173f},{.061f,.27f,.471f}});
   stroke({{.03f,1.01f,.26f},{.148f,.383f,1.242f},{.312f,.86f,.861f},
    {.273f,.397f,1.113f},{.326f,.208f,.813f},{.471f,.704f,.14f}});
  }
  stroke({{-.461f,.046f,.16f},{-.211f,.137f,.678f},{.261f,.227f,.887f},{.491f,.189f,.179f}});
 }
 void finish(float w,float h,int rows,float pitch,u32 id,bool loading,bool posted)const{
  RNG rng(id+18221);
  int style=rng.i(4);
  auto rib=[&](int i,float t){return at(0,.124f+pitch*(i+.153f+.727f*t),.0017f-.004f*t);};
  // Flaked enamel at the damp ends of the rails and beneath their cap.
  for(float side:{-1.f,1.f})for(int j=0;j<7;j++){
   int i=j<5?rng.i(7):rows-1-rng.i(4);
   float right=w*.5f-rng.range(.073f,.126f);
   float length=rng.range(.067f,min(.317f,.164f*w));
   float t=rng.range(.061f,.698f);
   vec3 a=rib(i,t),b=rib(i,t+rng.range(.072f,.266f));
   float x=side*(right-.5f*length);
   m.quad(a+r*(x-length*.541f),a+r*(x+length*.453f),
          b+r*(x+length*.262f),b+r*(x-length*.191f),
          {rng.yes(.62f)?0x775642u:0x9d8164u,METAL});
  }
  if(w<1.799f||h<1.837f)return;
  if(!loading&&(style==0||style==3)){
   float x=rng.range(-.136f,.136f)*w;
   float y=min(h-.352f,rng.range(1.34f,1.644f));
   notice(x,y,.003f,rng.range(.469f,.624f),id,true);
   if(w>2.46f&&rng.yes(.449f))notice(x+.422f,y-.064f,.005f,.199f,id+825);
  }
  if(loading&&!posted&&style==1){
   // Old stencilling on the shutter itself, never a new business name.
   const char* text=rng.yes(.518f)?"貨物出入":"請勿泊車";
   auto glyphs=utf8(text);
   float size=min(w*.159f,.478f),y=min(1.601f,h-.442f);
   float x=rng.range(-.09f,.09f)*w-.5f*size*float(glyphs.size());
   for(auto code:glyphs){
    auto g=db.glyphs.at(code);
    for(int i=0;i<rows;i++){
     float low=.124f+(i+.153f)*pitch;
     float a=clamp((y-size*.5f-low)/(.727f*pitch),0.f,1.f);
     float b=clamp((y+size*.5f-low)/(.727f*pitch),0.f,1.f);
     if(b-a<.053f)continue;
     vec3 u=rib(i,a)+r*x,v=rib(i,b)+r*x;
     float top=.5f+(y-low-b*.727f*pitch)/size;
     float bottom=.5f+(y-low-a*.727f*pitch)/size;
     Paint ink(mix(rgb(0x932c23),vec3(.516f),rng.range(.154f,.572f)),LABEL);
     m.quad(u,u+r*size,v+r*size,v,ink,
            g.uv+vec2(0,top)*db.glyphSize,g.uv+vec2(1,bottom)*db.glyphSize);
    }
    x+=size;
   }
  }else if((loading&&style==0)||(!loading&&style==1)){
   mark(w,pitch,rng);
  }
 }
};
} // namespace frontage::lane
