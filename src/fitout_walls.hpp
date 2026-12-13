#pragma once
namespace fitout {
void rainbow(Mesh&m,vec3 p,vec3 r,float w){
 constexpr u32 band[]={0xd03339,0xf17b35,0xf3cb46,0x52ad68,0x3780ad,0x5b6187};
 for(int i=0;i<6;i++)m.rect(p+Y*(1.304f+.128f*(5-i)),r*w,Y*.129f,{band[i],MOSAIC,.125f},{0,0},{w,.131f});
}
void finishWall(Mesh&m,vec3 p,vec3 r,float w,float h,u32 hue,const Finish&finish){
 auto n=out(r);
 if(finish.panels&&w>.8f){
  m.rect(p+Y*.354f,r*w,Y*.708f,{hue,MOSAIC,.125f},{0,0},{w, .708f});
  m.rect(p+Y*((h+.708f)*.5f),r*w,Y*(h-.708f),{hue,PLAIN,.191f});
  for(float y=.704f;y<h-.06f;y+=.662f)m.rect(p+Y*y+n*.006f,r*w,Y*.011f,{rgb(hue)*.46f,PLAIN,.077f});
  int joints=int(w/2.09f);
  for(int j=1;j<=joints;j++)m.rect(p+r*(w*(float(j)/(joints+1)-.5f))+Y*((h+.708f)*.5f)+n*.007f,
                                  r*.012f,Y*(h-.708f),{rgb(hue)*.57f,PLAIN,.077f});
 }else m.rect(p+Y*(h*.5f),r*w,Y*h,{hue,MOSAIC,.125f},{0,0},{w*1.013f,h*1.013f});
 m.rect(p+Y*.094f+n*.013f,r*w,Y*.188f,0x28272a);
 m.rect(p+Y*(h-.029f)+n*.011f,r*w,Y*.058f,rubber);
 if(w>.81f){
  m.rect(p+Y*.188f+n*.014f,r*w,n*.028f,stainless);
  m.rect(p+Y*.007f+n*.048f,r*w,n*.097f,{0x7d7770,STONE,.12f},{0,0},{w*.33f,.027f});
 }
}
void pillar(Mesh&m,Mesh&detail,vec3 c,vec3 r,float h,const Station&s,u32 hue,const Finish&finish){
 m.box(c+Y*.11f,r,1.08f,.22f,1.08f,0x2d2b2b);
 m.box(c+Y*(h-.067f),r,1.136f,.134f,1.136f,charcoal);
 // Each straight face ends in a short diagonal piece of the same tile.
 for(vec3 d:{r,-r,out(r),-out(r)}){
  vec3 u=out(d),v=c+u*.525f;
  auto mid=Y*((h+.15f)*.5f);
  float ht=h-.29f;
  m.rect(v+mid,d*.928f,Y*ht,{hue,MOSAIC,.125f},{0,0},{.928f,ht});
  auto edgePoint=c+(d+u)*.4945f;
  m.rect(edgePoint+mid,(d-u)*.061f,Y*ht,{rgb(hue)*.91f,MOSAIC,.125f},{0,0},{.089f,ht});
  detail.rect(v+Y*.237f+u*.006f,d*.951f,Y*.027f,stainless);
  if(s.code=="CHH"){
   rainbow(m,v+u*.008f,d,.931f);rainbow(m,edgePoint+unit(d+u)*.009f,unit(d-u),.09f);
  }
  float labelY=s.code=="CHH"?2.42f:1.635f;
  m.sign(v+u*.013f+Y*labelY,d,.79f,.491f,s.zh+"|"+s.en,finish.letter,.354f);
 }
}
void counter(Mesh&m,Mesh&detail,vec3 p,vec3 r,float w,float h){
 auto n=out(r);
 m.rect(p+Y*.524f,r*w,Y*1.05f,stainless);
 m.rect(p+Y*1.601f,r*w,Y*1.106f,{0x576867,GLASS});
 m.rect(p+Y*((h+2.151f)*.5f),r*w,Y*(h-2.151f),0x29354a);
 m.box(p+n*.068f+Y*1.021f,r,w,.071f,.233f,dark);
 m.rect(p+n*.023f+Y*2.114f,r*w,Y*.04f,fluoro);
 m.rect(p+n*.019f+Y*.143f,r*w,Y*.286f,dark);
 detail.rect(p+n*.018f-r*(w*.5f-.023f)+Y*1.58f,r*.047f,Y*1.061f,stainless);
 if(w>.738f){
  m.sign(p+n*.024f+Y*2.46f,r,min(2.42f,w*.91f),w>1.6f?.451f:.316f,w>1.6f?"客務中心|Customer Service Centre":"客務中心|Service",paper,.79f);
  detail.circle(p+n*.01f+Y*1.501f,r*.093f,Y*.093f,stainless,12);
  for(int j=-2;j<=2;j++)detail.rect(p+n*.017f+Y*(1.501f+j*.018f),r*.104f,Y*.009f,dark);
 }
}
void shopfront(Mesh&m,Mesh&detail,const Feature&f){
 auto a=f.p[0],b=f.p[1],r=unit(a-b),n=out(r),p=(a+b)*.5f+n*.04f;
 float w=min(8.1f,dist(a,b)-.062f);
 int cell=f.flags;
 u32 color=cell==9?0x17574c:cell==8?0x72442c:cell==0?0x9b2625:cell==5?0x9a4935:0x144b56;
 m.box(p+Y*1.396f,r,w,2.795f,.087f,dark);
 m.box(p+Y*2.554f+n*.071f,r,w,.496f,.203f,{color,PLAIN,.18f});
 m.sign(p+Y*2.547f+n*.185f,r,min(3.256f,w*.9f),.426f,f.name,paper,.67f);
 m.rect(p+n*.136f+Y*2.304f,r*(w-.071f),n*.153f,fluoro);
 if(cell==9){
  m.rect(p+Y*1.146f+n*.058f,r*(w-.094f),Y*2.257f,stainless);
  int count=clamp(int(w/1.26f),1,3);
  for(int j=0;j<count;j++){
   auto v=p+r*(w*((j+.5f)/count-.5f))+n*.07f;
   m.box(v+Y*1.151f,r,.934f,1.228f,.161f,0x243b42);
   detail.rect(v+n*.09f+Y*1.354f,r*.573f,Y*.414f,{0x5daac3,PLAIN,.38f});
   detail.text(v+n*.102f+Y*1.368f,r,Y,.132f,"ATM",{paper,LABEL,.59f});
   detail.box(v+n*.16f+Y*1.048f,r,.738f,.066f,.206f,stainless);
   detail.rect(v+n*.094f+Y*.779f,r*.375f,Y*.072f,ink);
  }
  return;
 }
 int bays=max(1,int(round(w/2.5f)));
 float pitch=w/bays;
 for(int i=0;i<bays;i++){
  auto t=p+r*(pitch*(i+.5f)-w*.5f);
  m.image(t+Y*1.184f+n*.062f,r*(pitch-.083f),Y*2.212f,SHOP,cell);
  if(i)detail.box(t-r*(pitch*.5f)+Y*1.163f+n*.118f,r,.072f,2.283f,.102f,stainless);
  // A glazed display case occupies only the side of the storefront.
  auto v=t+r*(pitch*.289f)+n*.127f;
  detail.pane(v+Y*1.193f,r*(pitch*.364f),Y*2.118f,{0x8eaaad,47});
  detail.box(v-r*(pitch*.182f)+Y*1.163f,r,.041f,2.176f,.075f,stainless);
  detail.rect(v+n*.014f+Y*1.027f,r*(pitch*.366f),Y*.062f,porcelain);
  detail.box(v+Y*.143f,r,pitch*.37f,.271f,.206f,edge);
  detail.rod(v-r*(pitch*.17f)+n*.048f+Y*.834f,v-r*(pitch*.17f)+n*.048f+Y*1.315f,.017f,stainless,6);
 }
 for(float side:{-1.f,1.f})m.box(p+n*.094f+Y*1.146f+r*side*(w*.5f-.039f),r,.078f,2.294f,.12f,stainless);
 m.light(p+n*.586f+Y*1.932f,vec3(.513,.422,.311),4.3f);
}
void poster(Mesh&m,Mesh&detail,vec3 p,vec3 r,float w,int cell){
 auto n=out(r),c=p+Y*1.56f+n*.047f;
 float aw=min(w-.383f,3.257f),ah=min(1.812f,aw*.621f);
 m.box(c,r,aw,ah,.105f,edge);
 m.rect(c+n*.059f,r*(aw-.041f),Y*(ah-.041f),ink);
 m.image(c+n*.067f,r*(aw-.119f),Y*(ah-.119f),POSTER,cell,3,.34f);
 detail.rect(c+n*.071f+Y*(ah*.5f-.063f),r*(aw-.164f),Y*.009f,porcelain);
 m.light(c+n*.431f,vec3(.39,.337,.32),3.7f);
}
void seat(Mesh&m,Mesh&detail,vec3 p,vec3 r){
 // Two pressings over a recessed pedestal, curved around the front edge.
 auto n=out(r);
 const vec2 profile[]={{.051f,.683f},{.108f,.648f},{.153f,.475f},{.209f,.423f},{.431f,.44f},{.501f,.473f},
                       {.552f,.461f},{.569f,.417f},{.543f,.371f},{.447f,.351f},{.099f,.353f}};
 m.box(p+Y*.186f+n*.226f,r,.974f,.352f,.244f,edge);
 for(float side:{-.324f,.324f}){
  auto q=p+r*side;
  for(size_t j=1;j<std::size(profile);j++){
   auto pt=[&](vec2 v){return q+n*v.x+Y*v.y;};
   auto a=pt(profile[j-1]),b=pt(profile[j]);
   m.rect((a+b)*.5f,r*.619f,b-a,j>=4&&j<=7?Paint(0xbc4636,PLAIN,.19f):porcelain);
   for(float end:{-1.f,1.f}){
    auto e=r*.3095f*end;
    detail.tri(a+e,b+e,q+e+n*.183f+Y*.387f,porcelain);
   }
  }
 }
}
void serviceDoor(Mesh&m,Mesh&detail,vec3 p,vec3 r,bool utility){
 auto n=out(r),q=p+n*.039f;
 auto c=q+Y*1.124f;
 m.rect(c,r*1.171f,Y*2.248f,dark);
 m.rect(c+n*.01f,r*1.072f,Y*2.175f,stainless);
 detail.box(q+Y*1.063f+r*.382f+n*.044f,r,.173f,.035f,.062f,chrome);
 for(int j=0;j<6;j++)detail.rect(q+n*.017f+Y*(.242f+.046f*j),r*.686f,Y*.018f,dark);
 m.rect(q+Y*1.587f+n*.018f,r*.562f,Y*.213f,ink);
 m.sign(q+Y*1.589f+n*.026f,r,.512f,.184f,utility?"職員|Staff":"洗手間|Toilets",paper,.54f);
}
}
