#pragma once
namespace interchange {
// A buffered path ends in a round cap in each station's independent
// floor survey. Open both caps and clip the projecting floor and ceiling
// back to the same plane. Keep the rest of the neighbouring shops intact.
inline void opening(vector<fitout::Passage>&cuts,const Join&j){
 auto aperture=[&](float start,float end,float width,float bottom,float top){
  auto&c=cuts.emplace_back(j.p+j.axis*start,j.p+j.axis*end);
  c.doorway=true;c.limit={end-start,0,width,width,top,-bottom};
  auto half=abs(out(j.axis))*width+vec3(.01f);
  c.lo=min(c.origin,c.origin+c.delta)-half+Y*bottom;
  c.hi=max(c.origin,c.origin+c.delta)+half+Y*top;
 };
 aperture(-1.68f,1.68f,j.half(),.015f,2.77f);
 aperture(0,1.52f,j.half(),-.24f,3.54f);
}
// A pair of independently surveyed wall ends can leave a narrow slit
// beside a portal. Connect only corresponding side walls on this level.
inline void reveals(Mesh&m,const vector<Feature>&first,const Join&j){
 if(j.stairs)return;
 auto second=db.metro.load({j.other,0});
 for(float side:{-1.f,1.f}){
  auto end=[&](const vector<Feature>&plan,float inward){
   vec3 result{};float least=1e6f;
   for(auto&f:plan)if(f.k==8&&f.p.size()==2)for(int e:{0,1}){
    auto p=f.p[e],q=f.p[1-e];
    if(abs(p.y-j.p.y)>.06f||abs(j.along(p))>1.14f)continue;
    float width=j.lateral(p)*side;
    if(width<j.half()+.14f||width>j.half()+1.95f)continue;
    if(dot(unit(horiz(q-p)),j.axis)*inward<.88f)continue;
    float cost=abs(j.along(p))+width*.12f;
    if(cost<least)least=cost,result=p;
   }
   return result;
  };
  auto a=end(first,-1),b=end(second,1);
  if(dist(a,b)<.05f||dist(a,b)>1.34f||j.along(a)>=j.along(b))continue;
  auto d=unit(horiz(b-a)),p=(a+b)*.5f;
  m.box(p+Y*1.625f,d,dist(a,b)+.015f,3.25f,.046f,fitout::stainless);
  m.box(p+Y*.077f,d,dist(a,b)+.017f,.16f,.072f,fitout::ink);
 }
}
// One owner, with signs facing both approaches.
inline void lintel(Mesh&m,int id,const vector<Feature>&plan,const Join&j){
 reveals(m,plan,j);
 auto p=j.p,n=j.axis,r=rightOf(n);
 float w=j.half()*2;
 auto head=p+Y*2.561f;
 m.box(head,r,w+.125f,.432f,.194f,fitout::ink);
 m.box(head+Y*.329f,r,w+.129f,.226f,.187f,fitout::stainless);
 for(float side:{-1.f,1.f}){
  auto u=r*side,d=n*side,q=head+d*.101f;
  auto&station=db.stations[side<0?j.other:id];
  auto color=lineColor(station.lines.substr(0,3));
  m.rect(q-Y*.173f,u*w,Y*.047f,{color,PLAIN,.53f});
  fitout::horizontal(m,q+u*.124f+Y*.017f,u,w-.48f,.256f,station.zh+"|"+station.en,fitout::paper,.85f);
  fitout::pointer(m,q-u*(j.half()-.202f),u,-d,.222f,{fitout::paper,PLAIN,.87f});
  m.box(p+u*(j.half()+.012f)+Y*1.173f,r,.11f,2.346f,.192f,fitout::stainless);
 }
 m.rect(head-Y*.221f,r*(w-.24f),n*.11f,fluoro);
 m.light(p+Y*2.216f,vec3(.72f,.73f,.70f),4.4f);
 if(!j.stairs)m.rect(p+Y*.016f,r*w,n*.39f,{0xe4b945,TACTILE,.16f},{0,0},{w*1.45f,.68f});
}
// The upper slab ends at the joint. Unlike an ordinary flight there is
// no room overhead on this side of the boundary to enclose the well.
inline void lining(Mesh&m,const Feature&f,u32 tile){
 auto a=f.p[0],b=f.p[1],d=unit(horiz(b-a)),r=out(d);
 auto u=r*(f.a*.5f+.045f),h=Y*3.18f;
 for(float side:{-1.f,1.f}){
  auto p=a+u*side,q=b+u*side;
  m.quad(p-Y*.21f,q-Y*.21f,q+h,p+h,{tile,MOSAIC,.19f},{0,0},{dist(a,b),3.39f});
  m.bar(p+Y*2.92f,q+Y*2.92f,.047f,.084f,fitout::edge);
 }
 m.quad(a-u+h,b-u+h,b+u+h,a+u+h,{0xd7d5cd,PLATE,.26f});
 for(float t=1.f;t<dist(a,b)-.65f;t+=2.68f){
  auto p=mix(a,b,t/dist(a,b))+h-Y*.12f;
  m.box(p,r,f.a*.68f,.09f,.237f,dark);
  m.rect(p-Y*.05f,r*(f.a*.66f),d*.175f,fluoro);
  m.light(p-Y*.27f,vec3(.51f,.54f,.56f),5.4f);
 }
}
}
