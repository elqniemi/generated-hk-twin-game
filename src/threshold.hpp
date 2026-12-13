#pragma once
// A doorway uses the surveyed opening, which may be several metres away from
// the catalogue label point. Its direction is the outward normal of the edge.
// Decide which side faces outside from the floor footprint and the walking
// links that approach the opening from the concourse.
struct Threshold{
 vec3 p{},n{},r{};
 float width=0,run=0,ground=0;
 bool surveyed=false;
 string label;
 vec3 outer()const{return at(p+n*run,ground);}
 float lateral(vec3 q)const{return dot(q-p,r);}
 float along(vec3 q)const{return dot(q-p,n);}
 bool includes(vec3 q,float extra=0)const{
  float s=along(q);
  return s>=-.54f-extra&&s<=run+.28f+extra&&abs(lateral(q))<width*.5f+.09f+extra;
 }
 float height(vec3 q)const{
  return mix(p.y,ground,clamp(along(q)/max(.1f,run),0.f,1.f));
 }
};
inline string exitCode(const string&name){
 auto p=name.find("Exit ");
 if(p==string::npos)p=0;else p+=5;
 auto end=p;
 while(end<name.size()&&((name[end]>='A'&&name[end]<='Z')||
   (name[end]>='a'&&name[end]<='z')||(name[end]>='0'&&name[end]<='9')))end++;
 return end>p&&end-p<=5?name.substr(p,end-p):"MTR";
}
inline Threshold measureEntry(const Feature&f,const vector<const Feature*>&floors,
                              const vector<const Feature*>&links,const vector<const Feature*>&ramps){
 Threshold t;
 t.p=f.p.front();t.label=exitCode(f.name);t.surveyed=f.p.size()>=3&&dist(f.p[1],f.p[2])>.63f;
 t.width=t.surveyed?clamp(dist(f.p[1],f.p[2]),1.62f,13.2f):3.1f;
 vec3 approach(0);
 for(auto g:links){
  for(size_t j=1;j<g->p.size();j++){
   vec3 a=g->p[j-1],b=g->p[j];
   if(abs(a.y-t.p.y)>2.f&&abs(b.y-t.p.y)>2.f)continue;
   if(distance(t.p,b)>distance(t.p,a))std::swap(a,b);
   float d=distance(t.p,b);
   if(d<5.5f&&dist(a,b)>.1f)approach+=unit(horiz(b-a))*(1.f/(.36f+d*d));
  }
 }
 float best=1e6f;vec3 stairs(0);
 for(auto g:ramps){
  vec3 a=g->p.front(),b=g->p.back();if(a.y>b.y)std::swap(a,b);
  float d=dist(b,t.p)+abs(b.y-t.p.y)*3.1f;
  if(d<best){best=d;stairs=unit(horiz(b-a));}
 }
 if(best<14)approach+=stairs*(1.71f/(1+best*.16f));
 t.n=t.surveyed?out(unit(horiz(f.p[2]-f.p[1]))):unit(approach,unit(stairs));
 auto cover=[&](vec3 q){
  for(auto g:floors)if(abs(g->p[0].y-t.p.y)<.69f&&contains(*g,q))return true;
  return false;
 };
 float score=clamp(dot(t.n,approach),-1.f,1.f)*1.31f;
 for(float s:{.39f,1.05f,2.1f,3.8f}){
  float w=1.44f/(.84f+s*.4f);
  score+=w*(int(cover(t.p-t.n*s))-int(cover(t.p+t.n*s)));
 }
 if(score<0)t.n=-t.n;
 t.r=rightOf(t.n);
 float rise=abs(db.ground(t.p)-t.p.y);
 t.run=clamp(.85f+rise*2.35f,.86f,6.45f);
 t.ground=db.ground(t.p+t.n*t.run)+.065f;
 return t;
}
// Some venues have two database records for one opening (an address node
// plus an edge). Keep the edge. Distinct adjacent portals share the sign
// code at several interchanges and must remain distinct.
inline vector<Threshold> publicThresholds(const vector<const Feature*>&entries,
 const vector<const Feature*>&floors,const vector<const Feature*>&links,const vector<const Feature*>&ramps){
 vector<Threshold> result;
 for(bool useEdge:{true,false})for(auto f:entries){
  if((f->p.size()>=3&&dist(f->p[1],f->p[2])>.63f)!=useEdge)continue;
  auto t=measureEntry(*f,floors,links,ramps);
  if(abs(db.ground(t.p)-t.p.y)>=(t.surveyed?3.6f:1.55f)||abs(t.ground-t.p.y)>=3.8f)continue;
  bool duplicate=false;
  for(auto&other:result)if(distance(other.p,t.p)<(useEdge?.6f:2.7f)&&
    (other.label==t.label||distance(other.p,t.p)<1.02f))duplicate=true;
  if(!duplicate)result.push_back(t);
 }
 return result;
}

inline void thresholdMesh(Mesh&m,const Threshold&t,const Station&s){
 vec3 p=t.p,r=t.r,n=t.n;
 float w=t.width+.47f,half=w*.5f;
 Paint enamel(0x101b2c,PLAIN,.044f),anodized(0x9ca5a6,METAL),stone(0xc5c5b7,STONE);
 const Paint ceramic(mosaic(s),MOSAIC);
 // Floor follows the displacement in the two surveys, with a cast stone
 // lip, closed risers and tread nosings. At a nearly flush landing use a
 // single continuous sloping slab, the same plane used for collision.
 vec3 a=p-n*.14f,b=t.outer()+n*.12f;
 float rise=b.y-a.y;
 if(abs(rise)>.205f){
  if(rise<0)std::swap(a,b);
  int steps=int(ceil(abs(rise)/.16f));float height=(b.y-a.y)/steps,run=dist(a,b)/steps;
  vec3 d=unit(horiz(b-a));
  for(int j=0;j<steps;j++){
   vec3 c=mix(a,b,(j+.5f)/steps)+Y*(height*.5f+.027f);
   m.box(c-Y*(height*.5f+.026f),r,w-.04f,height+.052f,run+.009f,stone);
   m.box(c-d*(run*.5f-.046f),r,w-.2f,.007f,.085f,{0x455158,PLATE});
   if(j==0||j==steps-1)m.box(c-d*(run*.5f-.022f)+Y*.007f,r,w-.11f,.007f,.036f,0xecc64b);
  }
  for(float side:{-1.f,1.f}){
   auto off=r*side*(half-.115f);
   handrail(m,a+off,b+off);
   m.bar(a+off+Y*.57f,b+off+Y*.57f,.039f,.037f,chrome);
  }
 }else{
  m.box3((a+b)*.5f-Y*.04f,r*(w-.02f),Y*.14f,b-a,stone);
  for(float offset:{-.048f,.048f})m.box(p+n*offset+Y*.038f,r,w-.38f,.016f,.035f,anodized);
 }
 // Gutters, canopy, fluorescent tubes and individual roof seams.
 vec3 ceiling=p-n*.43f+Y*3.345f;
 m.box(ceiling,r,w+.2f,.142f,2.25f,anodized);
 m.box(ceiling-Y*.065f+n*1.082f,r,w+.207f,.096f,.078f,chrome);
 int ribs=max(3,int(w/.61f));
 for(int i=0;i<=ribs;i++){
  vec3 c=ceiling+r*((i/float(ribs)-.5f)*w);
  m.box(c+Y*.079f,r,.029f,.024f,2.15f,chrome);
 }
 // Portal reveals. Keep the clear width of the survey edge between jambs.
 for(float side:{-1.f,1.f}){
  vec3 off=r*(half-.122f)*side,c=p+off;
  m.box(c+Y*1.59f-n*.13f,r,.245f,3.246f,.77f,ceramic);
  m.box(c+Y*.165f-n*.125f,r,.264f,.355f,.791f,anodized);
  for(float k:{-1.f,1.f})m.box(c+Y*1.32f+n*.252f+r*k*.115f,r,.022f,2.26f,.034f,chrome);
  m.box(c+Y*2.345f+n*.258f,r,.225f,.08f,.041f,anodized);
  m.box(ceiling+off-Y*.38f-n*.43f,r,.118f,.77f,.12f,anodized);
  m.bar(c+Y*2.54f-n*.31f,c+Y*3.24f-n*1.27f,.096f,.078f,anodized);
 }
 // The route plate stays readable even when the opening is very narrow.
 float signWidth=max(w+.072f,2.52f);
 vec3 panel=p+n*.138f+Y*2.855f;
 m.box(panel,r,signWidth,.824f,.493f,enamel);
 m.box(panel-Y*.416f,r,signWidth+.018f,.035f,.522f,chrome);
 m.box(panel-Y*.45f-n*.052f,r,signWidth-.41f,.045f,.22f,fluoro);
 for(float side:{-1.f,1.f}){
  vec3 axis=r*side;float hw=signWidth*.5f;
  vec3 c=panel+n*side*.253f;
  mtrDisc(m,c-axis*(hw-.397f),axis,.308f);
  m.sign(c,axis,min(5.2f,signWidth-1.566f),.707f,s.zh+"站|"+s.en,0xf5faff,.73f);
  vec3 exit=c+axis*(hw-.39f);
  m.rect(exit,axis*.601f,Y*.593f,{0xedb52b,PLAIN,.36f});
  m.text(exit+n*side*.012f,axis,Y,.455f,t.label,{0x13181f,LABEL,.04f},.518f);
 }
 m.light(p+Y*2.28f,vec3(.69f,.8f,.86f),5.4f);
}
