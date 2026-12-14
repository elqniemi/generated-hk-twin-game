#pragma once
namespace fitout {
void stringer(Mesh&m,vec3 p,vec3 q,vec3 r,float w,float h,Paint mat){
 // Orient long extrusions along the grade, keeping a vertical end cut.
 vec3 x=r*(w*.5f),y=Y*(h*.5f);
 m.quad(p-x-y,q-x-y,q-x+y,p-x+y,mat);
 m.quad(q+x-y,p+x-y,p+x+y,q+x+y,mat);
 m.quad(p-x+y,q-x+y,q+x+y,p+x+y,mat);
 m.quad(p+x-y,q+x-y,q-x-y,p-x-y,mat);
}
// A switchback can reach the next flight through the side of the upper
// well. End that one rail and its glass return before the measured turn.
// Only level approaches crossing the end post need a setback.
inline float turnInset(vec3 post,vec3 inward,float run,const vector<const Feature*>&links){
 float inset=0;
 for(auto f:links)for(size_t j=1;j<f->p.size();j++){
  auto a=f->p[j-1],b=f->p[j];
  if(abs(a.y-post.y)>.13f||abs(b.y-post.y)>.13f||dist(a,b)<.06f)continue;
  auto q=foot(post,a,b);
  if(dist(post,q)>.32f||abs(dot(unit(horiz(b-a)),inward))>.71f)continue;
  inset=max(inset,dot(q-post,inward)+.38f);
 }
 return min(inset,min(.5f,run*.36f));
}
void flight(Mesh&m,Mesh&detail,vec3 a,vec3 b,float w,bool moving,bool enclosed,u32 hue,
            const vector<const Feature*>&links){
 if(b.y<a.y)std::swap(a,b);
 float l=dist(a,b),rise=b.y-a.y;
 if(l<.05f)return;
 vec3 d=unit(horiz(b-a)),r=out(d);
 int count=clamp(int(round(rise/(moving?.192f:.158f))),1,160);
 float run=l/count,dh=rise/count;
 bool ramp=run>.81f;
 Paint stone(0xd0cec6,STONE,.23f),cleat(0xa6a7a4,PLATE,.15625f),yellow(0xffcb36,PLAIN,.27f);
 float clear=w-.18f;
 if(ramp){
  m.quad(a-r*w*.5f,b-r*w*.5f,b+r*w*.5f,a+r*w*.5f,stone,{0,0},{l*.37f,w*.37f});
 }else{
  // Closed tread and riser, plus a narrow abrasive contrasting nosing.
  // Avoid a hidden bottom and four intersecting sides per step.
  for(int i=0;i<count;i++){
   vec3 q=mix(a,b,float(i)/count);
   if(moving){
    m.rect(q+Y*(.5f*dh),r*clear,Y*dh,{0x585852,PLATE,.15625f},{0,0},{clear*6.f,.08f});
    m.rect(q+Y*dh+d*(.5f*run),r*clear,d*run,cleat,{0,0},{clear*6.f,.095f});
   }else{
    m.rect(q+Y*(.5f*dh),r*clear,Y*dh,{0x9c9b95,URBAN_RISER,.08f},{0,0},{clear,-dh});
    m.rect(q+Y*dh+d*(.5f*run),r*clear,d*run,{stone.c,URBAN_TREAD,stone.e},{0,run},{clear,0});
   }
   m.rect(q+Y*(dh+.006f)+d*(.079f*run),r*clear,d*(.158f*run),moving||i==0||i+1==count?yellow:charcoal);
   if(moving)for(float side:{1.f,-1.f})
    detail.rect(q+r*(side*(clear*.5f-.023f))+Y*(dh+.005f)+d*(.58f*run),r*.034f,d*(.84f*run),yellow);
  }
  m.quad(a-r*w*.5f-Y*.18f,b-r*w*.5f-Y*.18f,b+r*w*.5f-Y*.18f,a+r*w*.5f-Y*.18f,edge);
 }
 for(float side:{-1.f,1.f}){
  vec3 v=r*side,off=v*(w*.5f-.063f),p=a+off,q=b+off;
  float start=moving?0.f:turnInset(p,d,l,links),end=moving?0.f:turnInset(q,-d,l,links);
  stringer(m,p,q,r,.159f,.446f,moving?stainless:edge);
  if(moving){
   m.pane((p+q)*.5f+Y*.555f,q-p,Y*.744f,{0x527777,47});
   stringer(m,p+Y*.242f,q+Y*.242f,r,.153f,.051f,ink);
   m.quad(p+Y*.27f-v*.048f,q+Y*.27f-v*.048f,q+Y*.297f-v*.048f,p+Y*.297f-v*.048f,{0xf9eed2,PLAIN,.85f});
   m.bar(p+Y*.901f,q+Y*.901f,.095f,.074f,stainless);
   m.rod(p+Y*.954f,q+Y*.954f,.056f,rubber,8);
   for(float end:{-1.f,1.f}){
    auto start=end<0?p:q;
    auto c=start+Y*.604f;
    vec3 last=c+Y*.35f;
    for(int j=1;j<=8;j++){
     float theta=PI*j/8.f;
     vec3 next=c+Y*(cos(theta)*.35f)+d*(end*sin(theta)*.35f);
     m.tri(c,last,next,{0x799393,RAILGLASS});
     m.bar(last,next,.107f,.091f,rubber);
     last=next;
    }
    m.box(start+Y*.115f+d*end*.178f,r,.17f,.232f,.383f,stainless);
    detail.circle(start+Y*.149f+d*(end*.38f),r*.058f,Y*.058f,{0x1aba8c,PLAIN,.68f},10);
    detail.circle(c+d*(end*.363f),r*.037f,Y*.037f,{0xcb252a,PLAIN,.4f},10);
   }
  }else{
   vec3 grip=Y*.967f-v*.069f;
   auto from=mix(p,q,start/l),to=mix(p,q,1.f-end/l);
   m.rod(from+grip,to+grip,.033f,stainless,8);
   m.bar(from+grip-Y*.37f,to+grip-Y*.37f,.037f,.041f,edge);
   int posts=clamp(int(ceil(l/1.76f)),1,52);
   for(int j=0;j<=posts;j++){
    auto base=mix(from,to,float(j)/posts)-v*.069f;
    m.bar(base+Y*.21f,base+Y*.952f,.039f,.046f,stainless);
   }
   for(float sign:{-1.f,1.f}){
    if((sign<0?start:end)>0)continue;
    auto c=(sign<0?p:q)+grip;
    m.rod(c,c+d*sign*.174f,.033f,stainless,7);
    m.rod(c+d*sign*.174f,c+d*sign*.174f-Y*.219f,.033f,stainless,7);
   }
  }
  if(enclosed&&rise>3.18f){
   // Cut the sloping enclosure off at the *upper floor*, leaving the
   // arriving passenger in an open well behind a glass balustrade.
   auto t=v*.104f,top=mix(p,q,1.f-3.194f/rise),soffit=top+Y*3.194f;
   Paint lining(mix(rgb(hue),vec3(.85f),.28f),MOSAIC,.125f);
   m.quad(p+t-Y*.225f,top+t-Y*.225f,soffit+t,p+t+Y*3.194f,lining,
          {0,0},{dist(p,top),3.42f});
   m.quad(top+t-Y*.225f,q+t-Y*.225f,q+t,soffit+t,lining,{0,0},{dist(q,top),3.42f});
   m.quad(p+t-v*.01f+Y*2.88f,top+t-v*.01f+Y*2.88f,top+t-v*.01f+Y*2.985f,p+t-v*.01f+Y*2.985f,edge);
   auto u=soffit+t,z=q+t-d*min(end,dist(soffit,q)*.6f);
   m.pane((u+z)*.5f+Y*.541f,z-u,Y*.913f,{0x677d81,47});
   m.bar(u+Y*.101f,z+Y*.101f,.081f,.196f,stainless);
   m.rod(u+Y*1.009f,z+Y*1.009f,.039f,stainless,7);
   int posts=clamp(int(ceil(dist(u,z)/2.118f)),1,20);
   for(int j=0;j<=posts;j++){
    auto base=mix(u,z,float(j)/posts);
    m.bar(base,base+Y*1.009f,.052f,.052f,edge);
   }
  }
 }
 if(!ramp)for(float end:{-1.f,1.f}){
  auto p=(end<0?a:b)+Y*.022f;
  m.rect(p+d*(end*.286f),r*(w-.189f),d*.559f,moving?cleat:Paint(0x7d7770,TACTILE,.1f),{0,0},
         moving?vec2(w*5.f,.061f):vec2(w*1.41f,.84f));
  if(moving)m.rect(p+Y*.006f+d*(end*.047f),r*clear,d*.077f,yellow);
 }
 if(enclosed&&rise>3.2f){
  // The mapped ceiling cut starts slightly above the first tread. Give
  // its open edge a proper return to the inclined soffit.
  auto front=-d;
  auto lintel=a+Y*3.073f+front*.066f;
  m.box(lintel,r,w+.213f,.333f,.125f,stainless);
  m.rect(a+Y*3.497f+front*.021f,r*(w+.164f),Y*.574f,edge);
  m.rect(lintel+front*.07f,r*(w+.138f),Y*.281f,ink);
  horizontal(m,lintel+front*.081f,r,w*.867f,.209f,
             moving?"自動扶梯|Escalator":"樓梯|Stairs",paper,.69f);
  for(float j:{1.f,-1.f}){
   auto p=a+r*j*(w*.5f+.052f);
   m.box(p+Y*1.492f,r,.074f,2.978f,.089f,stainless);
  }
  vec3 off=Y*3.194f,end=mix(a,b,1.f-3.194f/rise);
  float span=dist(a,end);
  m.rect((a+end)*.5f+off,end-a,r*(w+.164f),{0xd7d5cd,PLATE,.3125f},{0,0},{span*.29f,.19f});
  for(float t=1.36f;t<span;t+=3.25f){
   auto p=mix(a,b,t/l)+off-Y*.128f;
   m.box(p,r,w*.69f,.09f,.237f,dark);
   m.rect(p-Y*.05f,r*(w*.66f),d*.175f,fluoro);
   m.light(p-Y*.16f,vec3(.5,.53,.52),5.4f);
  }
 }
}
// The door POI is in the middle of the cabin. Expose a clear passage to
// this point and recess the open sliding leaves behind the outer jambs.
void lift(Mesh&m,Mesh&detail,vec3 p,vec3 r,float width,string level,bool up,bool down,
          float height,float depth,bool through){
 vec3 n=out(r);
 float w=clamp(width,1.04f,2.1f),half=w*.5f;
 float room=clamp(depth+.34f,1.3f,3.45f);
 float span=w+.104f;
 if(!through){
  // The mapped lift navigation point stays inside this open car. Stand it
  // a few centimetres off the walls of the polygonal route buffer.
  auto c=p-n*(room*.5f),back=p-n*room;
  m.rect(c+Y*.029f,r*span,n*room,{0x565960,STONE,.12f},{0,0},{span*.43f,room*.43f});
  m.rect(back+Y*1.138f,r*span,Y*2.29f,stainless);
  m.rect(back+n*.016f+Y*1.555f,r*(span-.147f),Y*1.04f,{0x9ca5a6,GLASS});
  m.rect(back+n*.019f+Y*.169f,r*span,Y*.34f,ink);
  m.rod(back+n*.082f+Y*.931f-r*(span*.469f),back+n*.082f+Y*.931f+r*(span*.469f),.032f,stainless,8);
  m.rect(c+Y*2.266f,r*span,n*room,edge);
  m.rect(c+Y*2.245f,r*(span*.735f),n*(room*.813f),fluoro);
  m.light(c+Y*2.093f,vec3(.6,.646,.704),3.1f);
  for(float side:{-1.f,1.f}){
   auto v=r*side,t=c+v*(span*.5f);
   m.rect(t+Y*1.126f,n*room,Y*2.25f,stainless);
   m.rect(t+Y*.161f-v*.01f,n*room,Y*.276f,ink);
   auto hand=t+Y*.93f-v*.07f;
   m.rod(hand+n*(room*.418f),hand-n*(room*.418f),.033f,stainless,7);
   auto panel=t-v*.017f+Y*1.362f+n*(room*.307f);
   detail.rect(panel,n*.266f,Y*.551f,dark);
   for(float h:{-.15f,0.f,.15f})detail.circle(panel-v*.008f+Y*h,n*.049f,Y*.049f,porcelain,12);
   m.rect(p+v*(half+.26f)+Y*(height*.5f),r*.353f,Y*height,edge);
  }
 }
 m.rect(p+Y*((height+2.86f)*.5f),r*(w+.873f),Y*(height-2.86f),edge);
 m.box(p+Y*2.56f,r,w+.382f,.628f,.204f,stainless);
 m.rect(p+n*.111f+Y*2.577f,r*(w+.275f),Y*.433f,0x141d25);
 m.sign(p+n*.12f+Y*2.575f-r*.205f,r,w-.382f,.357f,"升降機|Lift",paper,.79f);
 auto display=p+n*.124f+r*(half-.19f)+Y*2.58f;
 m.text(display,r,Y,.23f,level,{0xffcf53,LABEL,.96f},.33f);
 if(up)arrow(detail,display-r*.258f,r,Y,.152f,{0x58ffbc,PLAIN,.95f});
 if(down)arrow(detail,display+r*.258f,r,-Y,.152f,{0xffb05a,PLAIN,.95f});
 for(float side:{-1.f,1.f}){
  auto a=p+r*(half+.092f)*side;
  m.box(a+Y*1.122f,r,.202f,2.247f,.203f,stainless);
  m.box(a-r*side*.108f+Y*1.119f,r,.043f,2.238f,.155f,dark);
  m.box(a-r*side*.172f+Y*1.119f-n*.041f,r,.106f,2.238f,.079f,chrome);
  detail.rect(a+n*.109f+Y*1.14f,r*.131f,Y*.432f,ink);
  for(float j:{-1.f,1.f}){
   if(j>0?!up:!down)continue;
   auto key=a+n*.12f+Y*(1.145f+j*.094f);
   detail.circle(key,r*.052f,Y*.052f,chrome,12);
   arrow(detail,key+n*.009f,r,Y*j,.066f,{0x72d9f2,PLAIN,.69f});
  }
 }
 m.rect(p+Y*.023f,r*w,n*.386f,stainless);
 for(float j:{-.1f,-.044f,.017f,.077f})detail.rect(p+Y*.03f+n*j,r*w,n*.016f,dark);
 m.rect(p+n*.52f+Y*.021f,r*(w+.214f),n*.351f,{0x655f59,TACTILE,.1f},{0,0},{w*1.64f,.57f});
 m.rect(p-n*.079f+Y*2.232f,r*(w-.238f),n*.086f,fluoro);
}
void gate(Mesh&m,Mesh&detail,vec3 p,vec3 r,bool leave){
 auto n=out(r);
 m.box(p+Y*.133f,r,.235f,.265f,1.241f,dark);
 m.box(p+Y*.525f,r,.263f,.727f,1.461f,porcelain);
 m.box(p+Y*.841f,r,.272f,.12f,1.46f,0x243650);
 // Tapered instrument head with a sloping display and an Octopus pad.
 auto q=p+Y*.903f;
 m.rect(q+n*.21f,r*.273f,n*1.032f,0x1b2b4a);
 m.rect(q-n*.554f,r*.273f,n*.352f,0x1b2b4a);
 m.rect(q+n*.508f+Y*.009f,r*.234f,n*.289f,{0xffc239,PLAIN,.38f});
 detail.circle(q+n*.508f+Y*.016f,r*.081f,n*.081f,{0xf0af32,PLAIN,.35f},12);

 auto top=q+Y*.178f-n*.217f;
 m.box(top-Y*.08f,r,.255f,.16f,.291f,0x292f42);
 m.rect(top+n*.201f-Y*.079f,r*.254f,n*.119f-Y*.166f,ink);
 detail.rect(top+n*.21f-Y*.075f,r*.194f,n*.087f-Y*.122f,{0x8de2ef,PLAIN,.55f});
 detail.text(top+n*.218f-Y*.07f,r,unit(Y-n*.72f),.064f,leave?"出閘":"入閘",{ink,LABEL},.157f);
 for(float j:{1.f,-1.f}){
  auto c=p+n*j*.738f+Y*.571f;
  m.rect(c,r*.227f,Y*.641f,0x1b2742);
  if(j>0)arrow(detail,c+n*.01f+Y*.119f,r,Y,.165f,{0x54ffb9,PLAIN,1.f});
  else for(float x:{1.f,-1.f})detail.rect(c-n*.009f+Y*.119f,(r+Y*x)*.116f,(Y-r*x)*.021f,{0xff382a,PLAIN,.86f});
  // Retracted red flaps, clear of the actual walk lane.
  auto a=p+r*j*.14f+Y*.57f;
  m.tri(a+n*.308f+Y*.2f,a-n*.237f+Y*.2f,a-n*.2f-Y*.28f,{0xc32837,PLAIN,.12f});
 }
}
void gateHeader(Mesh&m,vec3 p,vec3 r,float w,float h,bool leave){
 auto n=out(r),c=p+Y*(h-.673f);
 float span=min(1.862f,w+.12f);
 m.box(c,r,span,.467f,.164f,dark);
 for(float j:{1.f,-1.f}){
  m.box(c+r*(j*span*.319f)+Y*.441f,r,.039f,.479f,.039f,chrome);
  auto a=c+n*j*.091f,d=r*j;
  if(j>0)arrow(m,a-d*(span*.34f),d,Y,.252f,{0x45f596,PLAIN,.83f});
  else for(float x:{1.f,-1.f})m.rect(a-d*(span*.34f),(d+Y*x)*.187f,(Y-d*x)*.033f,{0xf9303a,PLAIN,.79f});
  m.sign(a+d*(span*.105f),d,span*.584f,.39f,leave?"出閘|Exit":"入閘|Entry",paper,.67f);
 }
}
void machine(Mesh&m,Mesh&detail,vec3 p,vec3 r,bool value,bool small){
 vec3 n=out(r);float w=small?.572f:.893f;
 auto q=p+n*.315f;
 m.box(p+Y*.95f,r,w,1.9f,.622f,stainless);
 m.box(q+Y*.089f,r,w,.178f,.058f,dark);
 m.box(q+Y*1.761f,r,w+.018f,.305f,.116f,value?0x137783:0x264162);
 m.sign(q+Y*1.76f+n*.066f,r,w-.061f,.252f,small?"八達通|Octopus":value?"增值機|Add Value":"售票機|Tickets",paper,.67f);
 m.rect(q+Y*1.218f+n*.012f,r*(w-.066f),Y*.721f,0x313d4d);
 auto d=q+Y*1.273f+n*.03f-r*(w*.104f);
 m.rect(d,r*(w*.633f),Y*.442f,{0xb7e6ed,PLAIN,.43f});
 detail.rect(d+n*.006f+Y*.188f,r*(w*.633f),Y*.069f,0x15558a);
 detail.text(d+n*.012f+Y*.188f,r,Y,.055f,value?"八達通 Octopus":"地鐵 MTR",{paper,LABEL,.58f},w*.543f);
 for(int i=0;i<4;i++){
  auto t=d+n*.009f+Y*(.097f-.077f*i);
  detail.rect(t,r*(w*.573f),Y*.058f,{i%2?0x5480aeu:0x277591u,PLAIN,.29f});
  detail.text(t+n*.007f,r,Y,.05f,("$ "+to_string(10*(i+1))),{paper,LABEL,.47f});
 }
 auto pay=q+r*(w*.329f)+Y*1.249f+n*.019f;
 for(float j:{-.102f,.147f}){
  detail.rect(pay+Y*j,r*(w*.154f),Y*.064f,stainless);
  detail.rect(pay+Y*j+n*.008f,r*(w*.118f),Y*.021f,ink);
 }
 m.box(q+Y*.847f+n*.079f,r,w*.926f,.114f,.218f,edge);
 m.rect(q+n*.116f+Y*.914f,r*(w*.403f),n*.162f,{0xffba39,PLAIN,.36f});
 m.rect(q+Y*.65f+n*.011f,r*(w*.629f),Y*.172f,rubber);
 detail.rect(q+Y*.702f+n*.019f,r*(w*.51f),Y*.014f,{0x5bdd81,PLAIN,.69f});
 detail.box(q+Y*.553f+n*.057f,r,w*.637f,.032f,.13f,stainless);
}
void cabinet(Mesh&m,Mesh&detail,vec3 p,vec3 r,bool post){
 auto n=out(r);vec3 c=p+Y*1.248f;
 m.box(c,r,.524f,.626f,.221f,post?0x087759:0xb72d31);
 auto q=c+n*.119f;
 m.sign(q+Y*.197f,r,.449f,.14f,post?"郵箱|Post":"AED",paper,.64f);
 m.rect(q-Y*.068f,r*.419f,Y*(post?.068f:.341f),post?rubber:porcelain);
 if(!post){
  detail.rect(q+n*.009f-Y*.063f,r*.209f,Y*.069f,0x04915c);
  detail.rect(q+n*.011f-Y*.063f,Y*.209f,r*.069f,0x04915c);
 }
}
}
