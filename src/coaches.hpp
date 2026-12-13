#pragma once
// All coaches share a local frame. +X is the train's right side, -Z is the
// direction of travel. Only the transform, sliding leaves and route display
// change in motion. Cached models stay on the GPU between frames.
namespace coaches {
constexpr int steel=48,vinyl=49,enamel=50,jamb=51;
const Paint brushed(0xc5c3bb,steel);
const Paint black(0x171b1c),resin(0xa61c29,enamel),ivory(0xe4e3db,enamel);
vec3 local(float x,float y,float z){return {x,y,-z};}
struct Kit {
 GPU body,doors[2][2];
 vector<Light> lights;
 int seen=0;
};
struct Build {
 Mesh m,doors[2][2];
 const Service&line;
 int quality,grade;
 bool detailed,high;
 Build(const Service&s,int q,int lod):line(s),quality(q),grade(lod),detailed(lod==2),high(q>0&&lod==2){}
 void box(float x,float y,float z,float w,float h,float d,Paint c){
  m.block(local(x,y,z),w,h,d,c);
 }
 void pole(vec3 a,vec3 b,float radius,Paint paint){
  m.rod(a,b,radius,paint,high?10:6);
 }
 void upright(float x,float z,float low,float top,bool handle){
  auto p=local(x,0,z);
  pole(p+Y*low,p+Y*top,.021f,brushed);
  if(handle){
   pole(p+Y*(low+(top-low)*.39f),p+Y*(low+(top-low)*.853f),.0226f,resin);
   for(float h:{low,top-.029f})pole(p+Y*h,p+Y*(h+.029f),.034f,brushed);
  }
 }
 void strap(float side,float z){
  auto b=local(side*.72f,2.025f,z);
  if(!high){
   m.bar(b,b+Y*.133f,.022f,.021f,brushed);
   for(float s:{-.076f,.076f})m.bar(b,b+Z*s-Y*.117f,.023f,.024f,resin);
   m.bar(b-Z*.073f-Y*.117f,b+Z*.073f-Y*.117f,.023f,.026f,resin);return;
  }
  pole(b,b+Y*.153f,.013f,brushed);
  m.tube(b+Y*.099f,b+Y*.134f,.018f,.018f,brushed,8,false);
  // Rounded triangular grips, including the loop back to the clasp.
  const vec2 pts[]={{0,0},{.023,-.01},{.069,-.087},{.072,-.113},{.051,-.128},{-.051,-.128},{-.072,-.113},{-.069,-.087},{-.023,-.01},{0,0}};
  for(int i=1;i<int(std::size(pts));i++){
   auto pt=[&](vec2 v){return b+v.x*Z+v.y*Y;};
   m.rod(pt(pts[i-1]),pt(pts[i]),.0138f,resin,6);
  }
 }
 void bench(float side,float z,int station){
  float w=2.57f;
  box(1.235f*side,.226f,z,.425f,.428f,w-.053f,{0x505452,steel});
  if(!detailed){
   box(1.179f*side,.454f,z,.51f,.083f,w,brushed);
   box(1.376f*side,.721f,z,.069f,.55f,w,brushed);return;
  }
  box(1.06f*side,.105f,z,.208f,.15f,w-.08f,black);
  // A continuous pressed-metal shell. The section curves around the front
  // lip, into shallow seat depressions, then back up into the backrest.
  const vector<vec2> section={{1.03f,.342f},{.974f,.356f},{.944f,.39f},{.945f,.432f},{.978f,.463f},
    {1.016f,.474f},{1.142f,.459f},{1.281f,.45f},{1.331f,.468f},{1.357f,.517f},
    {1.369f,.623f},{1.398f,.801f},{1.43f,.885f},{1.466f,.9f}};
  int span=high?24:6;
  for(int j=0;j<=span;j++){
   float u=float(j)/span;
   float depression=.022f*(1-cos(u*12*PI))*.5f;
   float bend=-.022f*sin(u*12*PI)*(12*PI)/(2*w);
   for(int i=0;i<int(section.size());i++){
    auto p=section[i],t=section[min(i+1,int(section.size())-1)]-section[max(0,i-1)];
    float f=smoothstep(.35f,.48f,p.y)*(1.f-smoothstep(.71f,.91f,p.y));
    auto n=unit(vec3(-t.y*side,t.x,0));
    n=unit(n+Z*(bend*f));
    vec3 q=local(p.x*side,p.y,z+w*(u-.5f))-n*(f*depression);
    u32 a=m.v.size(),b=a-section.size();
    m.vertex(q,n,{u*6,p.y},brushed);
    if(i>0&&j>0)m.idx.insert(m.idx.end(),{a-1,a,b-1,b-1,a,b});
   }
  }
  for(float end:{-1.f,1.f}){
   float edge=z+end*(w*.5f-.025f);
   auto o=local(1.17f*side,.832f,edge);
   m.pane(o+Y*.303f,X*.477f,Y*1.14f,{0x75908b,47});
   box(side*1.163f,.584f,edge,.49f,.527f,.032f,{0xc7c8c0,enamel});
   upright(side*.929f,edge,.436f,1.475f,true);
   pole(local(side*.929f,1.48f,edge),local(side*1.426f,1.48f,edge),.022f,brushed);
   if(high){
    for(int j=0;j<4;j++)box(1.008f*side,.167f+.041f*j,edge-.21f*end,.02f,.012f,.312f,black);
    box(side*1.17f,.779f,edge,.475f,.019f,.044f,brushed);
   }
  }
  if(station==2){
   auto p=local(1.374f*side,1.738f,z);
   m.rect(p,-Z*side*.584f,Y*.144f,{0x75529b,PLAIN,.18f});
   m.text(p-X*side*.006f,Z*side,Y,.093f,"關愛座 Priority seat",{0xffffff,LABEL,.28f},.54f);
  }
 }
 void stripMap(vec3 p,vec3 r,vec3 up,int next,float w){
  vec3 n=unit(cross(r,up));
  m.rect(p,r*w,up*.276f,{0xf4f1de,PLAIN,.29f});
  float span=w-.122f;
  vec3 o=p+n*.004f;
  m.rect(o,r*span,up*.017f,{lineColor(line.line),PLAIN,.15f});
  int count=int(line.stops.size());
  for(int i=0;i<count;i++){
   vec3 q=o+r*span*(float(i)/(count-1)-.5f)+n*.003f;
   bool target=i==next;
   m.circle(q,r*.017f,up*.017f,target?Paint(0xff2914,PLAIN,1):Paint(0x283536),8);
   m.circle(q+n*.002f,r*.0098f,up*.0098f,i<next?Paint(0x849396):Paint(0xfaf8ef),8);
   m.text(q+n*.003f+up*(i%2?.057f:-.058f),r,up,.049f,db.stations[line.stops[i].station].zh,
          {target?0xb5181eu:0x151f26u,LABEL,.12f},min(.27f,1.84f*span/count));
   if(target){
    auto lamp=q+up*(i%2?-.097f:.098f);
    m.rect(lamp,r*.038f,up*.015f,{0xff2e16,PLAIN,1.5f});
   }
  }
 }
 void entrance(float side,int index,int next){
  float z=index*4.32f;
  float x=1.48f*side;
  vec3 r=-Z*side;
  // Each pair of leaves moves as two cached meshes behind the side panels.
  for(float a:{-1.f,1.f}){
   auto&leaf=doors[side>0][a>0];
   float dz=z+a*.367f;
   auto panel=[&](float x1,float y,float a,float dx,float h,float w,Paint tint){
    leaf.block(local(x+x1*side,y,dz+a),dx,h,w,tint);
   };
   panel(-.036f,.4f,0,.074f,.79f,.73f,brushed);
   panel(-.036f,1.959f,0,.074f,.323f,.73f,brushed);
   for(float k:{-1.f,1.f}){
    panel(-.036f,1.303f,k*.332f,.074f,1.042f,.066f,brushed);
    panel(-.036f,1.303f,k*.294f,.079f,1.044f,.034f,black);
   }
   for(float h:{.809f,1.797f})panel(-.036f,h,0,.084f,.041f,.585f,black);
   auto win=local(x-side*.036f,1.303f,dz);
   leaf.pane(win,r*.584f,Y*.988f,{0x324142,47});
   panel(-.036f,1.058f,-a*.349f,.102f,2.1f,.036f,black);
   panel(.005f,.565f,0,.018f,.119f,.73f,{0xa21925,enamel});
   if(detailed){
    auto sign=local(x-side*.082f,1.946f,dz);
    leaf.rect(sign,-r*.597f,Y*.115f,{0xf5c332,PLAIN,.18f});
    leaf.text(sign-X*side*.004f,-r,Y,.066f,a<0?"小心月台空隙":"Please mind the gap",{0x201c15,LABEL,.09f},.56f);
    leaf.rect(win-X*side*.05f-Y*.285f,-r*.28f,Y*.049f,{0xab2028,PLAIN,.19f});
    leaf.text(win-X*side*.052f-Y*.285f,-r,Y,.047f,"請勿靠近車門",{0xffffff,LABEL,.32f},.26f);
   }
  }
  for(float a:{-1.f,1.f}){
   box(x,1.063f,z+a*.768f,.19f,2.124f,.094f,ivory);
   m.rect(local(x-.101f*side,1.067f,z+a*.759f),-r*.054f,Y*2.097f,{0xffcf21,jamb,a*side});
  }
  box(x,2.134f,z,.193f,.082f,1.588f,black);
  box(x-side*.068f,2.151f,z,.071f,.04f,.287f,{0x70dc93,PLAIN,.81f});
  box(side*1.336f,.024f,z,.218f,.026f,1.5f,brushed);
  if(detailed){
   m.rect(local(side*1.19f,.021f,z),Z*1.45f,X*.034f,{0xebc94b,PLAIN,.21f});
   for(float v:{-.64f,.64f}){
    auto p=local(side*1.156f,.02f,z+v);
    m.tri(p+X*side*.043f,p-X*side*.016f-Z*.025f,p-X*side*.016f+Z*.025f,{0xdeb72b});
   }
   vec3 up=unit(Y-X*side*.87f);
   vec3 p=local(side*1.279f,2.322f,z);
   m.rect(p,-r*4.315f,up*.379f,{0xc7cbc8,steel});
   auto n=unit(cross(-r,up));
   if(index==0||abs(index)==2||quality==0)
    stripMap(p+n*.012f,-r,up,next,2.49f);
   else{
    auto panel=p+n*.011f;
    m.rect(panel,-r*1.685f,up*.302f,{0xe8edeb,PLAIN,.18f});
    m.image(panel+n*.002f+r*.575f,-r*.498f,up*.297f,POSTER,(line.id+index+5)%9,3,.34f);
    m.sign(panel+n*.004f-r*.254f,-r,1.023f,.266f,index<0?"海港假期|HARBOUR HOLIDAYS":"漫步香港|ON FOOT IN HONG KONG",0x164360,.14f);
    vec3 screen=p+n*.011f-r*1.36f;
    m.rect(screen,-r*.925f,up*.259f,{0x141d18});
    auto&stop=db.stations[line.stops[next].station];
    m.sign(screen+n*.005f,-r,.83f,.221f,stop.zh+"|"+stop.en,0xffbf42,1.12f);
   }
   auto mark=p+n*.01f+r*1.522f;
   m.rect(mark,-r*.35f,up*.181f,{0x16603e,PLAIN,.18f});
   m.text(mark+n*.005f,-r,up,.108f,"出口  EXIT",{0xf5fff6,LABEL,.43f},.32f);
   m.circle(mark-r*.329f,-r*.067f,up*.067f,{0xbd2020});
   m.rect(mark-r*.329f+n*.004f,-r*.084f,up*.021f,{0xf7eed4});
  }
  if(index==0||abs(index)==2){
   auto p=local(x+side*.082f,2.341f,z);
   m.rect(p,r*1.38f,Y*.204f,{0x161b18});
   m.text(p+X*side*.004f,r,Y,.185f,line.terminal(),{0xffb345,LABEL,1},1.312f);
  }
 }
 void gangway(float end,bool cab){
  if(cab){
   box(0,1.31f,end*10.622f,3.01f,2.877f,.361f,{0xc52c32,enamel});
   box(0,1.6f,end*10.836f,2.874f,1.673f,.14f,{0x101c28,GLASS});
   box(0,.381f,end*10.867f,2.91f,.529f,.182f,rubber);
   for(float side:{-1.f,1.f}){
    box(side*1.114f,.461f,end*11.014f,.54f,.109f,.068f,end>0?fluoro:Paint(0xff2420,PLAIN,1.5f));
    box(1.452f*side,1.244f,end*10.72f,.106f,2.78f,.21f,black);
   }
   if(grade>0){
    mtrDisc(m,local(0,.756f,end*10.937f),X*end,.16f);
    m.text(local(0,2.215f,end*10.923f),-X*end,Y,.25f,line.terminal(),{0xffb93c,LABEL,1},2.63f);
   }
   if(detailed){
    box(0,1.181f,10.392f*end,2.88f,2.38f,.123f,ivory);
    box(0,1.06f,10.293f*end,.883f,2.11f,.115f,brushed);
    box(0,1.502f,10.23f*end,.692f,.59f,.041f,{0x213332,GLASS});
    m.text(local(0,1.048f,10.228f*end),X*end,Y,.11f,"乘務員專用",{0x292d2a,LABEL,.08f},.72f);
   }
   return;
  }
  // The flexible bridge spans both car ends with overlapping bellows.
  for(float side:{-1.f,1.f}){
   box(side*1.139f,1.253f,end*10.62f,.687f,2.52f,.337f,ivory);
   box(side*.847f,1.054f,end*10.902f,.09f,2.16f,.657f,rubber);
   if(grade>0)for(int j=0;j<4;j++)box(side*.817f,1.04f,end*(10.694f+j*.106f),.084f,2.099f,.053f,{0x545956,steel});
  }
  box(0,2.312f,end*10.86f,1.694f,.428f,.786f,black);
  box(0,-.013f,end*10.998f,1.691f,.058f,.684f,brushed);
  if(grade>0)for(int j=0;j<5;j++)box(0,.022f,end*(10.756f+j*.077f),1.63f,.011f,.023f,dark);
 }
 void generate(Kit&output,bool first,bool last,int next){
  constexpr float length=21.55f;
  Paint silver(0xbbbfbe,steel),stripe(0xbb1623,enamel);
  box(0,-.18f,0,3.044f,.353f,length,silver);
  box(0,-.45f,0,2.376f,.382f,length-.73f,dark);
  box(0,2.689f,0,3.061f,.317f,length,ivory);
  box(0,2.881f,0,2.76f,.217f,length-.234f,brushed);
  for(float end:{-1.f,1.f}){
   box(0,3.025f,5.6f*end,2.07f,.293f,4.78f,chrome);
   box(0,-.723f,7.408f*end,2.5f,.64f,2.733f,rubber);
   if(grade>0)for(float w:{-.9f,.9f})m.rod(local(-1.22f,-.79f,7.4f*end+w),local(1.22f,-.79f,7.4f*end+w),.372f,dark,10);
   gangway(end,(end>0&&first)||(end<0&&last));
  }
  if(grade==0){
   box(0,1.29f,0,3.03f,2.6f,length,silver);
   box(0,1.55f,0,3.07f,1.28f,length,{0x243b4b,GLASS});
   for(int j=-5;j<=5;j++)box(0,1.53f,j*2.08f,3.11f,1.33f,.21f,silver);
   box(0,.71f,0,3.104f,.19f,length,stripe);
   output.body.upload(m);return;
  }
  m.rect(local(0,.012f,0),X*2.994f,Z*length,{0x767675,vinyl},{0,0},{1.35,9});
  for(float side:{-1.f,1.f}){
   float x=1.48f*side;
   vec3 r=-Z*side;
   box(x,2.37f,0,.136f,.44f,length,silver);
   box(x+side*.072f,2.361f,0,.021f,.198f,length,stripe);
   box(side*.806f,2.498f,0,.28f,.075f,length-.14f,ivory);
   for(int j=-4;j<=4;j++)box(side*.805f,2.445f,j*2.36f,.225f,.049f,2.259f,fluoro);
   for(int i=-2;i<=2;i++){
    entrance(side,i,next);
    if(i==2)continue;
    float center=4.32f*i+2.16f;
    box(x,.419f,center,.14f,.854f,2.78f,ivory);
    box(x+side*.081f,.565f,center,.017f,.122f,2.78f,stripe);
    for(float a:{-1.f,1.f})box(x,1.481f,center+a*1.202f,.14f,1.363f,.397f,ivory);
    box(x,2.041f,center,.14f,.267f,2.78f,ivory);
    m.pane(local(x,1.383f,center),r*2.02f,Y*1.065f,{0x435361,47});
    for(float y:{.862f,1.915f})box(x,y,center,.157f,.06f,2.044f,rubber);
    for(float a:{-1.f,1.f})box(x,1.39f,center+a*.99f,.155f,1.105f,.066f,rubber);
    bench(side,center,i+2);
    if(!detailed)mtrDisc(m,local(x+side*.11f,1.48f,center-1.19f),r,.148f);
    else{
     auto q=local(x-side*.097f,1.453f,center+1.191f);
     m.image(q,-r*.312f,Y*.494f,POSTER,(i+2+line.id)%9,3,.3f);
     if(high)m.rect(q+Y*.326f,-r*.229f,Y*.073f,{0x1b7048,PLAIN,.17f});
    }
   }
   for(float end:{-1.f,1.f})box(x,1.058f,end*10.086f,.146f,2.26f,1.309f,ivory);
   if(detailed){
    pole(local(side*.72f,2.15f,-10.51f),local(side*.72f,2.15f,10.51f),.023f,brushed);
    box(side*1.051f,2.501f,0,.188f,.044f,length-.07f,black);
    for(int j=0;j<(high?7:3);j++)box(side*(.965f+j*(high?.026f:.074f)),2.473f,0,.015f,.014f,length-.2f,brushed);
    for(int j=-4;j<=4;j++){
     float z=j*2.16f;
     if(j%2)upright(side*.72f,z,.014f,2.428f,true);
     else upright(side*.72f,z,2.13f,2.426f,false);
     if(quality>0)for(float t:{-.45f,.46f})strap(side,z+t);
     else strap(side,z+.39f);
    }
    for(int j=-6;j<=6;j++)box(side*.831f,2.512f,j*1.604f,1.62f,.042f,.009f,dark);
   }
  }
  if(detailed)for(int j=-2;j<=2;j++){
   float z=j*4.32f;
   upright(0,z,.016f,2.485f,true);
   pole(local(-.72f,2.432f,z),local(.72f,2.432f,z),.021f,brushed);
   m.light(local(0,2.223f,z),vec3(.69,.7,.65),4.4f);
  }
  output.lights=m.lights;output.body.upload(m);
  for(int s=0;s<2;s++)for(int k=0;k<2;k++)output.doors[s][k].upload(doors[s][k]);
 }
};
struct Pose {
 vec3 p{},dir{},axis{},up{},right{};
 mat4 matrix;
 Pose(const Service&line,float s){
  // Adjacent vehicles share a coupling point sampled once in arc length.
  // The chord contracts very slightly in a turn, keeping the join exact.
  vec3 a=line.pos(s-11.f),b=line.pos(s+11.f);
  p=(a+b)*.5f;axis=(b-a)/22.f;
  dir=unit(b-a,line.dir(s));right=unit(out(dir));up=cross(right,dir);
  matrix=mat4(vec4(right,0),vec4(up,0),vec4(-axis,0),vec4(p,1));
 }
};
struct Fleet{
 map<array<int,6>,Kit> cache;
 struct Draw{mat4 frame;Kit*kit;int grade,side;float shift;u32 id;};
 vector<Draw> cars;
 vector<Light> lights;
 int stamp=0;
 void begin(){
  ++stamp;cars.clear();lights.clear();
  for(auto it=cache.begin();it!=cache.end();){
   if(it->second.seen<stamp-45)it=cache.erase(it);else ++it;
  }
 }
 void add(const Service&svc,const Train&tr,float s,bool first,bool last,int grade,int quality,int car=0){
  int next=grade==2?tr.next:0;
  auto&slot=cache[{svc.id,first,last,next,grade,quality}];
  if(!slot.seen)Build(svc,quality,grade).generate(slot,first,last,next);
  slot.seen=stamp;
  auto pose=Pose(svc,s);
  u32 id=hash32(svc.id)^hash32(u32(tr.run)+718u)^hash32(car+99);
  cars.push_back({pose.matrix,&slot,grade,tr.side>0,tr.open*.741f,id});
  for(auto&light:slot.lights)lights.push_back({vec3(pose.matrix*vec4(light.p,1)),light.color,light.radius});
 }
 void draw(Renderer&r){
  for(auto&car:cars){
   r.model(car.frame);r.draw(car.kit->body);
   if(car.grade==0)continue;
   for(int s=0;s<2;s++)for(int k=0;k<2;k++){
    float slide=car.side==s?car.shift*(k?-1.f:1.f):0.f;
    r.model(translate(car.frame,Z*slide));r.draw(car.kit->doors[s][k]);
   }
  }
  r.global();
 }
};
}
