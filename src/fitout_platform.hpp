#pragma once
namespace fitout {
// Train centres in Railway::carS are 22 m apart. There are five doorway
// axes per simulated coach, with a slightly longer gap between cars.
constexpr float carPitch=22.f,doorPitch=4.32f;
void strip(Mesh&m,vec3 p,vec3 r,const ServiceBoard&b){
 vec3 n=out(r),d=r*(dot(b.travel,r)>0?1.f:-1.f);
 int first=max(0,b.index-1),end=min(int(b.stops.size()),first+5);
 first=max(0,end-5);
 float pitch=2.93f/(end-first),span=pitch*(end-first-1);
 vec3 a=p-d*(span*.5f);
 u32 hue=lineColor(b.line);
 m.rect(p,r*(span+.24f),Y*.026f,{hue,PLAIN,.18f});
 arrow(m,p+d*(span*.5f+.134f)+n*.005f,Y,d,.094f,{hue,PLAIN,.19f});
 for(int j=first;j<end;j++){
  const auto&s=db.stations.at(b.stops[j]);
  auto v=a+d*((j-first)*pitch)+n*.006f;
  bool current=j==b.index;
  m.circle(v,r*.04f,Y*.04f,current?Paint(hue,PLAIN,.23f):Paint(ink),8);
  if(!current)m.rect(v+n*.006f,r*.036f,Y*.036f,porcelain);
  u32 color=current?0x9b1520:j<b.index?0x686967:ink;
  m.text(v+Y*.114f,r,Y,current?.136f:.109f,s.zh,{color,LABEL,.08f},pitch*.91f);
  m.text(v-Y*.107f,r,Y,.088f,s.en,{color,LABEL,.08f},pitch*.91f);
 }
}
void nextStop(Mesh&m,vec3 p,vec3 r,float h,const Destination&dest){
 const auto&run=*dest.run;
 auto c=p+Y*(h-.851f),n=out(r);
 m.box(c,r,1.419f,.793f,.106f,0x26292b);
 for(float side:{1.f,-1.f}){
  auto u=r*side,off=n*side,q=c+off*.062f;
  m.box(c+Y*.626f+u*.485f,r,.047f,.476f,.044f,edge);
  m.rect(q,u*1.347f,Y*.718f,{0xc2e0eb,PLAIN,.61f});
  q+=off*.007f;
  m.rect(q+Y*.258f,u*1.348f,Y*.202f,{0x144269,PLAIN,.38f});
  horizontal(m,q+off*.007f+Y*.262f,u,1.235f,.163f,"下一站|Next station",paper,.8f);
  m.sign(q-Y*.064f,u,1.187f,.382f,dest.caption(true),ink,.074f);
  m.rect(q-Y*.309f,u*1.347f,Y*.072f,{lineColor(run.line),PLAIN,.193f});
 }
}
void marquee(Mesh&m,vec3 p,vec3 r,float h,const Destination&dest){
 const auto&b=*dest.run;
 vec3 n=out(r),c=p+Y*(h-.798f);
 float w=dest.termini.size()>1?2.36f:1.94f;
 m.box(c,r,w,.552f,.158f,stainless);
 for(float side:{-.35f,.35f})m.box(c+r*(w*side)+Y*.529f,r,.044f,.544f,.044f,edge);
 for(float side:{1.f,-1.f}){
  auto u=r*side,off=n*side,q=c+off*.087f;
  m.rect(q,u*(w-.036f),Y*.509f,0x101a1f);
  q+=off*.008f;
  float sign=dot(b.track-b.pad,u)>0?1.f:-1.f;
  arrow(m,q+u*(sign*(w*.5f-.209f)),Y,u*sign,.282f,{paper,PLAIN,.92f});
  q-=u*(sign*.159f);
  if(!b.number.empty()){
   disc(m,q-u*(w*.5f-.415f),u,.341f,b);q+=u*.198f;
  }
  m.sign(q,u,w-(b.number.empty()?.523f:.892f),.44f,dest.caption(),paper,.84f);
 }
}
// Long panels and door positions use independent partitions. The detailing
// therefore never accumulates a pitch error at the end of a long platform.
void door(Mesh&m,Mesh&detail,vec3 q,vec3 r,int car,int index,const Destination&dest,bool queue){
 auto n=out(r);
 const auto&b=*dest.run;
 Paint metal(0xb9baba,33,.13f),gasket(0x191c1e,33);
 m.rect(q+Y*1.18f+n*.04f,r*.058f,Y*2.36f,gasket);
 for(float side:{-1.f,1.f}){
  auto a=q+r*(side*.907f)+Y*1.188f;
  m.box(a,r,.099f,2.38f,.123f,metal);
  m.rect(a+n*.068f-r*side*.043f,r*.031f,Y*2.38f,gasket);
  detail.rect(a+n*.07f+r*side*.026f,r*.014f,Y*2.36f,{0xe2e1d7,33,.31f});
  auto t=q+r*(side*.158f)+Y*1.548f+n*.051f;
  detail.circle(t,r*.071f,Y*.071f,{0xc32228,33,.4f},12);
  detail.rect(t+n*.007f,r*.101f,Y*.026f,{paper,33,.42f});
 }
 // Fixed light and identification plaque above the shader's 2.22 m cut.
 auto plate=q+Y*2.312f+n*.096f;
 m.rect(plate,r*.236f,Y*.052f,{0xffb03f,PLAIN,.65f});
 int position=(b.cars()+1)/2-car;
 if(position>0&&position<=b.cars()){
  auto t=plate+r*.704f;
  detail.rect(t,r*.186f,Y*.139f,porcelain);
  detail.text(t+n*.009f,r,Y,.122f,to_string(position)+"-"+to_string(3-index),{ink,LABEL},.157f);
 }
 auto floor=q+Y*.018f;
 m.rect(floor+n*.435f,r*2.96f,n*.332f,0x2e363e);
 for(int j=-2;j<=2;j++){
  bool leave=!j;
  vec3 d=leave?n:unit(-n-r*float(j)*.41f);
  arrow(detail,floor+r*(j*.591f)+n*.44f+Y*.006f,out(d),d,.218f,
        {leave?0x47cf98u:0xfff9dfu,PLAIN,.31f});
 }
 m.rect(floor+n*.188f,r*1.79f,n*.145f,{0xedc336,PLAIN,.24f});
 detail.text(floor+n*.188f+Y*.006f,r,-n,.109f,"小心月台空隙   MIND THE GAP",{ink,LABEL},1.66f);
 if(queue)for(float side:{-1.f,1.f}){
  auto v=r*side;
  detail.rect(floor+v*.721f+n*1.034f,v*.046f,n*.824f,{0xd87933,PLAIN,.12f});
 }
}
void screen(Mesh&m,Mesh&detail,const Feature&f,vec3 a,vec3 b,int serial,const Station&s,
            const Destination&dest,bool queue){
 auto p=(a+b)*.5f,r=unit(a-b),n=out(r);float w=dist(a,b),h=f.a;
 RNG rng(f.id*6143+serial);
 // Recessed track box. Advertisements across the track show through the
 // glass when the platform is empty. Keep the train's swept volume clear.
 auto back=p-n*4.56f;
 // A track on a neighbouring platform can pass through the decorative
 // recess. Preserve the platform face and keep the adjacent bore open.
 if(f.b>=0)m.rect(back+Y*1.29f,r*(w+.15f),Y*4.86f,0x151b21);
 m.rect(p+Y*(h+.01f)-n*2.27f,r*(w+.1f),n*4.65f,0x242d36);
 m.rect(p-Y*1.134f-n*2.26f,r*(w+.1f),n*4.62f,0x242d36);
 if(w>5.f&&f.b>=0){
  auto t=back+n*.041f+Y*1.42f;
  m.rect(t,r*3.79f,Y*2.19f,0x505054);
  m.image(t+n*.016f,r*3.65f,Y*2.06f,POSTER,rng.i(9),3,.35f);
  detail.rect(back+n*.026f+Y*2.99f,r*w,Y*.12f,chrome);
 }
 // All glass and all material below the moving threshold are cut using
 // the existing moving door uniforms. Nothing opaque bridges an open door.
 m.pane(p+Y*1.135f,r*w,Y*2.27f,{0x26373c,32});
 m.rect(p+Y*.109f+n*.013f,r*w,Y*.218f,{0xa8aaa6,33,.11f});
 m.rect(p+Y*1.033f+n*.014f,r*w,Y*.055f,{0x293238,33});
 m.rect(p+n*.012f+Y*.237f,r*w,Y*.041f,{0x2e3031,33});
 detail.rect(p+Y*.049f+n*.021f,r*w,Y*.028f,{0x545e62,33});
 m.box(p+Y*2.325f,r,w,.153f,.169f,dark);
 m.box(p+Y*2.684f,r,w,.587f,.219f,porcelain);
 m.rect(p+n*.117f+Y*2.437f,r*w,Y*.037f,{dest.run?lineColor(dest.run->line):0x687683u,PLAIN,.26f});
 // Aluminium lamp trough and a chamfer to the dropped ceiling.
 m.rect(p+n*.093f+Y*((h+2.975f)*.5f),r*w,Y*(h-2.975f),{0xc3c3ba,METAL,.23f});
 m.rect(p+n*.151f+Y*3.135f,r*w,(Y-n*.35f)*.239f,{0xfffcf1,PLAIN,1.08f});
 m.rect(p+n*.204f+Y*3.006f,r*w,n*.235f,stainless);
 m.rect(p+n*.196f+Y*(h-.035f),r*w,n*.296f,0x212329);
 if(w>3.f)m.light(p+Y*2.945f+n*.47f,vec3(.69,.694,.663),6.f);
 // Granite safety apron and inset tactile path. If an edge runs into a
 // wall or a stair enclosure the wide markings end before that obstruction.
 m.rect(p+n*.376f+Y*.011f,r*w,n*.748f,{0xd8d9d3,STONE,.22f},{0,0},{w*.334f,.247f});
 m.rect(p+n*.072f+Y*.016f,r*w,n*.093f,edge);
 if(queue){
  m.rect(p+n*1.692f+Y*.012f,r*w,n*.302f,{0x636063,TACTILE,.063f},{0,0},{w*.096f,.588f});
  for(float j:{-.109f,-.036f,.036f,.109f})
   detail.rect(p+n*(1.692f+j)+Y*.018f,r*w,n*.023f,{0x878381,PLAIN,.1f});
 }
 if(!dest.run){
  if(w>2.66f)m.sign(p+n*.128f+Y*2.696f,r,w*.71f,.424f,f.name.empty()?s.zh+"|"+s.en:f.name,ink,.07f);
  int bays=max(1,int(round(w/2.1f)));
  for(int j=0;j<bays;j++)m.box(p+r*(w*(float(j)/bays-.5f))+Y*1.168f,r,.084f,2.336f,.094f,{0xbdc1c2,33});
  return;
 }
 const auto&run=*dest.run;
 auto d=dot(r,run.travel)>0?r:-r;
 float start=dot(b-run.pad,d),finish=dot(a-run.pad,d);
 // Own the lower end of each split and leave the upper end to its
 // neighbour. Anchor projected door axes to the same pad as the train.
 for(int i=int(floor(min(start,finish)/carPitch));i<=int(ceil(max(start,finish)/carPitch));i++){
  for(int j=-2;j<=2;j++){
   float offset=i*carPitch+j*doorPitch;
   if(offset<min(start,finish)||offset>=max(start,finish))continue;
   vec3 q=p+d*(offset-dot(p-run.pad,d));
   float end=min(dist(f.p[0],q),dist(f.p[1],q));
   if(end<1.02f)continue;
   if(i||j)door(m,detail,q,r,i,j,dest,queue);
   auto t=q+n*.124f+Y*2.707f;
   if(end<1.75f)continue;
   if(j%2){
    strip(detail,t,r,run);
   }else{
    disc(m,t-r*1.013f,r,.31f,run);
    horizontal(m,t+r*.129f,r,1.749f,.312f,dest.caption(),ink,.1f);
    if(run.departing())arrow(m,t+d*1.359f,Y,d,.261f,{ink,PLAIN,.117f});
   }
   detail.rect(t+r*1.925f,r*.016f,Y*.58f,edge);
  }
 }
}
}
