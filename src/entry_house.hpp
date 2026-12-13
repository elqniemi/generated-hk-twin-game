#pragma once
// A covered stair head. Its rear wall meets the upper landing of the
// sloping tunnel roof, with the steps continuing below the back wall.
// The front opening and the flight are measured, the cladding is inferred.
inline void entryHouse(Mesh&m,const Threshold&t,const Station&s){
 if(t.depth<=0||!t.flight)return;
 vec3 r=t.r,n=t.n,p=t.p;
 float w=t.shaftWidth+.38f,d=t.depth;
 vec3 rear=p-n*d,center=p-n*(d*.5f);
 const Paint shadow(0x243038),steel(0x9ca5a6,METAL),ribs(0x566367,METAL);
 const Paint ceramic(mosaic(s),MOSAIC,.10f);
 Paint plinth(0xa6a59f,STONE),white(0xecefe8,PLATE,.12f);
 // Join a surveyed flight to the door with an actual landing. Their
 // centrelines often differ. The two stone cheeks taper to the sides of
 // the flight, leaving its entire stair width open below the handrails.
 auto a=t.flight->p[0],b=t.flight->p[1];
 if(a.y>b.y)std::swap(a,b);
 auto axis=unit(horiz(b-a));
 auto side=rightOf(axis);
 float half=w*.5f-.174f,sill=t.flight->a*.5f-.052f;
 float gap=-t.along(b);
 auto top=at(b,b.y+.039f);
 auto landing=Paint(0xc3c1b6,STONE,.163f);
 if(gap>.14f){
  auto lip=p+Y*.037f-n*.051f;
  auto end=top-axis*.011f;
  m.quad(lip-r*half,lip+r*half,end+side*half,end-side*half,landing,
         {0,0},{half*.68f,gap*.34f});
  if(gap>.8f){
   auto q=mix(end,lip,.32f)+Y*.011f;
   m.rect(q,r*(half*1.83f),n*min(.43f,gap*.28f),{0xe7bd4c,TACTILE,.142f});
  }
 }
 auto back=top-axis*max(.1f,(d-.137f-gap)/max(.8f,dot(n,axis)));
 for(float s:{-1.f,1.f}){
  auto start=top+side*(s*sill),stop=back+side*(s*sill);
  auto edge=rear+n*.109f+r*(s*half)+Y*.042f;
  m.quad(start,top+side*(s*half),edge,stop,plinth,{0,0},{1,d*.33f});
  m.quad(stop,start,start-Y*3.58f,stop-Y*3.58f,ceramic,{0,0},{d-gap,3.58f});
  m.bar(start+Y*.039f,stop+Y*.039f,.083f,.076f,steel);
 }
 // The roof is closed into the lintel at the street end. A standing
 // seam and folded silver edge run the full length of the pavilion.
 m.box(center+Y*3.301f,r,w+.16f,.164f,d+.108f,ribs);
 m.box(center+Y*3.215f,r,w-.194f,.041f,d,white);
 int seams=clamp(int(round(w/.49f)),4,22);
 for(int i=1;i<seams;i++)
  m.box(center+Y*3.39f+r*(w*(float(i)/seams-.5f)),r,.022f,.028f,d,steel);
 auto lamp=Paint(0xf0fbff,PLAIN,1.42f);
 int sections=max(1,int(round(d/1.94f)));
 for(int i=0;i<sections;i++){
  vec3 c=p-n*((i+.5f)*d/sections)+Y*3.166f;
  m.box(c,r,w*.694f,.076f,.235f,shadow);
  m.rect(c-Y*.043f,r*(w*.662f),n*.202f,lamp);
  m.rect(c-Y*.046f,r*(w*.663f),n*.015f,steel);
  if(i%2==0)m.light(c-Y*.328f,vec3(.73f,.756f,.748f),4.3f);
 }
 // Retaining walls cover the cut through the pavement. Tall glazed
 // strips facing the street sit between real profiled steel mullions.
 for(float side:{-1.f,1.f}){
  vec3 u=r*side;
  auto c=center+u*(w*.5f-.092f);
  m.box(c+Y*.213f,r,.194f,2.369f,d,plinth);
  m.rect(c-u*.102f+Y*.698f,n*side*d,Y*1.371f,ceramic,
         {0,0},{d,1.371f});
  m.box(c+Y*1.363f,r,.241f,.126f,d+.02f,steel);
  m.box(c+Y*2.997f,r,.194f,.453f,d,shadow);
  m.box(c+Y*3.29f,r,.282f,.162f,d+.135f,steel);
  for(int j=0;j<4;j++)m.box(c+u*.104f+Y*(2.868f+.089f*j),r,.058f,.04f,d,ribs);
  int bays=clamp(int(round(d/1.54f)),2,10);
  for(int j=0;j<=bays;j++){
   vec3 v=c+n*(d*(float(j)/bays-.5f));
   m.box(v+Y*2.122f,r,.169f,1.398f,.09f,steel);
   if(j==bays)continue;
   vec3 g=v+n*(d*.5f/bays)+Y*2.101f;
   m.pane(g,n*(d/bays-.076f),Y*1.408f,{0x365969,47});
   for(float h:{-.198f,-.161f})
    m.rect(g+Y*h+u*.012f,n*(d/bays-.094f),Y*.014f,white);
  }
  // Tiled reveals, heel plate and a service channel for the rainwater.
  m.box(c+u*.105f+Y*.081f,r,.044f,.19f,d,ribs);
  auto e=rear+u*(w*.5f-.089f);
  m.rod(e+Y*3.344f,e-Y*.348f,.062f,steel,8);
  for(int j=0;j<3;j++)m.box(e+Y*(.37f+j*1.17f),r,.165f,.04f,.144f,ribs);
 }
 vec3 end=rear+n*.099f;
 m.box(end+Y*1.608f,r,w,3.301f,.198f,plinth);
 m.rect(end+n*.103f+Y*1.617f,r*(w-.351f),Y*3.246f,ceramic,{0,0},{w,3.25f});
 m.box(end+Y*2.399f+n*.148f,r,w-.43f,.579f,.084f,shadow);
 m.sign(end+Y*2.405f+n*.201f,r,(w-.86f)*.86f,.508f,"往月台|To platforms",0xf4f7fb,.77f);
 m.rect(end+n*.124f+Y*.061f,r*(w-.331f),Y*.154f,steel);
 // Recessed louvers on the weather-facing back give a clean, closed
 // silhouette even looking along the pavement away from the escalator.
 m.box(rear+Y*2.387f-n*.021f,r,w-.405f,1.179f,.073f,shadow);
 for(int j=0;j<11;j++)m.box(rear+Y*(1.891f+.096f*j)-n*.061f,r,w-.458f,.049f,.052f,ribs);
}
