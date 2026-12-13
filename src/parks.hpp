#pragma once
// Measured tree positions and OSM recreational facilities. Dimensions for
// LCSD trees are estimates drawn from the Highways tree inventory.
namespace parks {
inline vector<Feature> block(Key key){
 static Pack archive;
 if(archive.file.empty())archive.open("parks");
 return archive.load(key);
}
constexpr int net=59,court=60,pool=62;
struct Grove{
 const vector<Feature>&items;
 bool hasTree(vec3 p,float radius=2.3f)const{
  for(const auto&f:items)if(f.k==70&&dist(p,f.p[0])<radius)return true;
  return false;
 }
};
// Curving, tapered fronds with a different roll and reach at each level.
// Individual pinnae are part of the near mesh, not a flat tree photograph.
inline void palm(Mesh&middle,Mesh*detail,vec3 p,float h,float span,float radius,u32 id,int lod){
 RNG rng(id^0x9fe523U);
 float base=rng.range(0,PI*2);
 float reach=clamp(span*.59f,1.21f,4.7f);
 vec3 root=p+Y*(h-.43f*reach)+forward(base)*rng.range(-.084f,.084f)*h;
 float trunk=clamp(radius,.089f,.268f);
 auto&g=middle;
 g.bar(p-Y*.18f,root,trunk*1.72f,trunk*1.72f,{0xa49675,nature::bark});
 if(detail){
  detail->rod(p-Y*.23f,root,trunk,{0xada593,nature::bark},9);
  detail->tube(root-Y*.53f,root+Y*.23f,trunk*1.21f,trunk*.78f,0x84864d,8,false);
  for(float y=.18f;y<min(4.5f,h*.52f);y+=.18f){
   vec3 q=mix(p,root,y/h);
   detail->tube(q,q+Y*.023f,trunk+.009f,trunk+.006f,0x766c52,7,false);
  }
 }
 int n=lod>1?12:lod?9:7;
 for(int j=0;j<n;j++){
  float t=float(j%3)*.5f,angle=base+j*2.39996f+rng.range(-.095f,.095f);
  vec3 d=forward(angle),s=out(d);
  float l=reach*rng.range(.81f,1.19f);
  vec3 tint=mix(vec3(.107f,.197f,.061f),vec3(.29f,.42f,.162f),t)*rng.range(.82f,1.18f);
  auto atLeaf=[&](float a){
   return root+(d*a*(1.f-.39f*t)+s*(sin(a*PI)*.053f)+Y*((1.17f+t*.41f)*a-(1.63f-.66f*t)*a*a))*l;
  };
  int parts=lod>1?5:lod?3:2;
  for(int i=1;i<=parts;i++){
   float a=float(i-1)/parts,b=float(i)/parts;
   vec3 start=atLeaf(a),end=atLeaf(b);
   float wa=pow(max(0.f,sin(a*PI)),.65f)*l*.161f;
   float wb=pow(max(0.f,sin(b*PI)),.65f)*l*.161f;
   for(float sign:{-1.f,1.f}){
    vec3 side=s*sign-Y*.47f-d*.18f;
    vec3 ca=start+side*wa,cb=end+side*wb;
    Paint c(tint*(sign>0?1.12f:.91f));
    if(i==1)g.tri(start,end,cb,c);
    else if(i==parts)g.tri(start,end,ca,c);
    else g.quad(start,end,cb,ca,c);
   }
  }
  if(detail){
   for(int i=0;i<12;i++){
    float a=.075f+i*.071f;
    float w=sin(a*PI)*l*rng.range(.165f,.23f);
    vec3 q=atLeaf(a),v=atLeaf(a+.059f);
    for(float side:{-1.f,1.f}){
     vec3 tip=q+(s*side-Y*(.46f+.2f*a)-d*.22f)*w;
     detail->tri(q+Y*.014f,v+Y*.013f,tip,Paint(tint*rng.range(.83f,1.26f)));
    }
   }
  }
 }
}
inline void tree(const Feature&f,int lod,int quality,Mesh&terrain,Groups&nearby){
 vec3 p=db.floorPoint(f.p[0]);
 if(p.y<.85f)return;
 float height=f.a,span=f.b,rad=clamp(.0005f*f.flags,.045f,.62f);
 if(f.sub==2){
  palm(terrain,lod==2&&quality?&nearby.get(p,16):nullptr,p,height,span,rad,f.id,quality?lod:0);
  return;
 }
 nature::Tree t(p,f.id,height);t.radius=rad;t.width=clamp(span,1.47f,height*1.66f);
 if(f.sub==1)t.tint*=vec3(.83f,.947f,.887f);
 if(f.sub==4){t.width=min(t.width,height*.48f);t.tint*=vec3(.73f,.86f,.86f);}
 if(f.sub==5)t.tint*=vec3(.93f,1.f,.9f);
 t.crown(terrain,lod>=1?1:0);
 if(lod>=2&&quality)t.detail(nearby.get(p,14),false);
}

inline void wire(Mesh&m,vec3 a,vec3 b,float height,float base,u32 color,float spacing){
 float l=length(a-b);
 m.quad(a+Y*base,b+Y*base,b+Y*(base+height),a+Y*(base+height),
        {color,net},{0,0},{l/spacing,height/spacing});
}
inline void fence(const Feature&f,Mesh&m,int lod){
 vec3 start=f.p[0],end=f.p[1];
 float height=f.a;
 float length=dist(start,end);
 int segments=max(1,int(ceil(length/2.95f)));
 RNG rng(f.id);
 const Paint steel(0x2d594d,METAL);
 vec3 prev=db.floorPoint(start,.018f);
 for(int j=1;j<=segments;j++){
  vec3 p=db.floorPoint(mix(start,end,float(j)/segments),.018f);
  if(f.sub==1){
   float ds=dist(p,prev);
   int n=max(1,int(ceil(ds/.53f)));
   for(int k=0;k<n;k++)
    nature::shrub(m,mix(prev,p,float(k)/n),rng.next(),height,6,lod==2?3:1);
  }else{
   if(j==1)m.bar(prev,prev+Y*(height+.076f),.083f,.083f,steel);
   m.bar(p,p+Y*(height+.076f),.083f,.083f,steel);
   m.bar(prev+Y*height,p+Y*height,.057f,.044f,steel);
   m.bar(prev+Y*.12f,p+Y*.12f,.053f,.036f,steel);
   if(f.sub==3)wire(m,prev,p,max(.19f,height-.12f),.12f,0x305949,.074f);
   else if(lod==2)for(int k=1;k<14;k++){
    vec3 v=mix(prev,p,k/14.f);
    m.bar(v+Y*.12f,v+Y*height,.021f,.031f,steel);
   }
  }
  prev=p;
 }
}
struct Court{
 Mesh&field;
 Mesh&props;
 vec3 p,r,d;
 float w,l;
 int detail;
 // Court coordinates are transverse and longitudinal. The field and
 // every stripe use the same clipped terrain triangles as the pavement.
 vec3 at(float x,float z)const{return p+r*x+d*z;}
 void pad(float x,float z,float span,float length,Paint color,float lift=.044f){
  vec3 c=at(x,z),a=r*span*.5f,b=d*length*.5f;
  Surface::groundPoly(field,{c-a-b,c+a-b,c+a+b,c-a+b},color,lift,.23f);
 }
 void stroke(float x,float z,float u,float v,float width=.069f){
  vec3 a=at(x,z),b=at(u,v);
  if(dist(a,b)<.012f)return;
  auto side=out(unit(b-a))*width*.5f;
  Surface::groundPoly(field,{a+side,a-side,b-side,b+side},Paint(0xfaf5e2,52),.068f,.28f);
 }
 void frame(float x,float z,float span,float length){
  float a=span*.5f,b=length*.5f;
  for(float sign:{-1.f,1.f}){
   stroke(x-a,z+b*sign,x+a,z+b*sign);
   stroke(x+a*sign,z-b,x+a*sign,z+b);
  }
 }
 void arc(float x,float z,float radius,float start=0,float end=2*PI){
  int steps=clamp(int(ceil(radius*abs(end-start)*1.27f)),14,50);
  for(int i=1;i<=steps;i++){
   float a=mix(start,end,float(i-1)/steps),b=mix(start,end,float(i)/steps);
   stroke(x+cos(a)*radius,z+sin(a)*radius,x+cos(b)*radius,z+sin(b)*radius,.083f);
  }
 }
 void hoop(float side){
  vec3 n=d*side;
  vec3 g=db.floorPoint(p+n*(l+.52f),.052f);
  vec3 board=db.floorPoint(p+n*(l-1.17f),3.49f);
  vec3 top=g+Y*2.85f;
  Paint frame(0x314d50,METAL),rim(0xe85d32,METAL);
  props.box(g+Y*.165f,r,.61f,.33f,.71f,0x93938c);
  props.bar(g,top,.157f,.177f,frame);
  props.bar(top,board,.13f,.19f,frame);
  props.bar(top-Y*.87f,board-Y*.32f,.107f,.105f,frame);
  props.box(board,r,1.81f,1.065f,.081f,0xccd6ce);
  vec3 q=board-n*.052f-Y*.171f;
  for(float sign:{-1.f,1.f}){
   props.box(q+r*(sign*.295f),r,.043f,.477f,.028f,rim);
   props.box(q+Y*(sign*.215f),r,.62f,.043f,.028f,rim);
   props.box(board+r*(sign*.91f),r,.038f,1.09f,.116f,frame);
  }
  vec3 center=q-n*.376f-Y*.22f;
  props.bar(center+n*.19f,q-Y*.22f,.13f,.052f,rim);
  for(int i=0;i<14;i++){
   float a=i*PI/7,b=(i+1)*PI/7;
   vec3 u=r*cos(a)+n*sin(a),v=r*cos(b)+n*sin(b);
   vec3 A=center+u*.225f,B=center+v*.225f;
   props.bar(A,B,.023f,.023f,rim);
   if(detail>1){
    props.bar(A,center+v*.135f-Y*.39f,.0095f,.0095f,0xf5ebd6);
    props.bar(B,center+u*.135f-Y*.39f,.0095f,.0095f,0xf5ebd6);
   }
  }
 }
 void goal(float side,bool small){
  vec3 n=d*side;
  float span=min(w*.64f,small?1.54f:l<42?2.54f:3.66f),height=small?2.02f:2.43f;
  Paint paint(0xf1eddd,METAL);
  vec3 center=db.floorPoint(p+n*l,.074f);
  for(float sign:{-1.f,1.f}){
   vec3 a=db.floorPoint(center+r*span*sign,.072f);
   auto b=center+r*span*sign+Y*height;
   props.bar(a,b,.104f,.104f,paint);
   props.bar(a,a+n*1.35f,.078f,.082f,paint);
   props.bar(a+n*1.35f,b+n*.42f,.039f,.043f,paint);
   props.bar(b,b+n*.42f,.047f,.047f,paint);
   props.quad(a,a+n*1.35f,b+n*.42f,b,{0xd9ddce,net},{0,0},{12,22});
  }
  vec3 a=center-r*span,b=center+r*span;
  props.bar(a+Y*height,b+Y*height,.11f,.11f,paint);
  props.quad(a+n*1.35f,b+n*1.35f,b+n*.42f+Y*height,a+n*.42f+Y*height,
             {0xaabeb7,net},{0,0},{span*20,24});
  props.quad(a+n*.42f+Y*height,b+n*.42f+Y*height,b+Y*height,a+Y*height,
             {0xdfdcd1,net},{0,0},{span*20,4});
 }
 void racket(int kind){
  float base=kind==4?1.41f:kind==5?.782f:.036f;
  float height=kind==4?2.39f:kind==5?1.54f:kind==9?.91f:1.074f;
  float span=w+(kind==1?.76f:.38f);
  for(float sign:{-1.f,1.f}){
   vec3 a=db.floorPoint(at(span*sign,0),.052f);
   props.bar(a,a+Y*(height+.093f),.069f,.069f,{0x344c47,METAL});
   props.box(a+Y*.055f,r,.16f,.108f,.16f,0x485d58);
  }
  vec3 center=db.floorPoint(p,.06f);
  auto top=[&](float x){return center+Y*(height-(1-x*x)*(kind==1?.159f:.05f))+r*(x*span);};
  for(int j=0;j<8;j++){
   float a=-1.f+j*.25f,b=a+.25f;
   vec3 u=top(a),v=top(b);
   props.bar(u,v,.035f,.055f,0xe7ede8);
   props.quad(center+r*(a*span)+Y*base,center+r*(b*span)+Y*base,v,u,
               {0x34443f,net},{a*span*19,0},{b*span*19,(height-base)*19});
  }
  if(kind==1)props.bar(center,top(0),.043f,.042f,0xe5e6da);
 }
 void create(const Feature&f){
  RNG rng(f.id);int k=f.sub;
  bool lawn=(f.flags&15)==1||(f.flags&15)==2||((f.flags&15)==0&&k==3&&f.b>76);
  u32 tint=0x5c836e;
  if(lawn)tint=0x507840;
  else if((f.flags&15)==3)tint=0xc6ab7a;
  else if((f.flags&15)==4)tint=0xae5e3b;
  else if(k==2)tint=rng.yes(.62f)?0xa4604d:0x507773;
  else if(k==1)tint=0x4c766b;
  else if(k==3)tint=0x588776;
  pad(0,0,w*2,l*2,Paint(tint,lawn?GRASS:court));
  w-=.14f;l-=.14f;
  if(k==1){w=min(w,5.485f);l=min(l,11.89f);}
  if(k==2){w=min(w,7.53f);l=min(l,14.05f);}
  if(k==5){w=min(w,3.05f);l=min(l,6.7f);}
  if(k==9){w=min(w,3.05f);l=min(l,6.7f);}
  if(k==1)pad(0,0,w*1.475f,l*2,Paint(0x386585,court),.055f);
  if(!detail)return;
  frame(0,0,2*w,2*l);
  stroke(-w,0,w,0);
  if(k==2||k==6){
   float radius=min(w*.28f,1.81f);arc(0,0,radius);
   for(float sign:{-1.f,1.f}){
    float boxWidth=min(4.91f,w*.69f),length=min(5.8f,l*.43f);
    float mark=sign*(l-length);
    pad(0,sign*(l-length*.5f),boxWidth,length,Paint(0x47726b,court),.055f);
    frame(0,sign*(l-length*.5f),boxWidth,length);
    arc(0,mark,radius);
    float r3=min(w*.896f,6.75f);
    arc(0,sign*(l-1.57f),r3,sign<0?0:PI,sign<0?PI:2*PI);
    for(float side:{-1.f,1.f})stroke(side*r3,sign*l,side*r3,sign*(l-1.57f));
    hoop(sign);
   }
  }else if(k==1||k==4||k==5||k==9){
   float inner=k==1?.75f:k==5?.849f:1.f;
   if(k==1||k==5)frame(0,0,2*w*inner,l*2);
   for(float sign:{-1.f,1.f}){
    float line=k==1?.538f:k==9?.32f:.297f;
    stroke(-w*inner,l*line*sign,w*inner,l*line*sign);
    if(k==5)stroke(-w,l*.89f*sign,w,l*.89f*sign);
    if(k!=4)stroke(0,l*line*sign,0,k==1?0:l*sign);
   }
   racket(k);
  }else{
   arc(0,0,min(w*.27f,9.15f));
   for(float sign:{-1.f,1.f}){
    float length=min(l*.31f,16.5f),span=min(w*.62f,20.16f);
    frame(0,sign*(l-length*.5f),2*span,length);
    frame(0,sign*(l-length/6),span*.93f,length/3);
    goal(sign,k==7||k==8);
   }
  }
 }
};
inline void swimming(const Feature&f,Mesh&field,Mesh&trim,int detail){
 vector<vector<array<float,2>>>poly(1);
 for(vec3 p:f.p)poly[0].push_back({p.x,p.z});
 auto idx=mapbox::earcut<u32>(poly);
 for(size_t i=0;i<idx.size();i+=3)
  Surface::groundPoly(field,{f.p[idx[i]],f.p[idx[i+1]],f.p[idx[i+2]]},
                      Paint(0x2b96ad,pool),.043f,.19f);
 if(!detail)return;
 auto a=db.floorPoint(f.p.back(),.063f);
 for(auto&p:f.p){
  auto b=db.floorPoint(p,.063f);
  if(dist(a,b)>.08f)trim.bar(a,b,.156f,.163f,{0xd9d4c6,SLAB});
  a=b;
 }
}
inline void facilities(const vector<Feature>&items,Mesh&ground,Groups&roads,Groups&nearby,int lod,int quality){
 for(auto&f:items){
  if(f.k==70){tree(f,lod,quality,ground,nearby);continue;}
  auto&flat=roads.get(f.p[0],76);auto&objects=roads.get(f.p[0],53);
  if(f.k==71){
   vec3 d=unit(f.p[1]-f.p[0]);
   Court shape{flat,objects,f.p[0],out(d),d,f.a*.5f,f.b*.5f,lod};
   shape.create(f);
  }else if(f.k==72&&lod>0)fence(f,objects,lod);
  else if(f.k==73)swimming(f,flat,objects,lod);
 }
}
}
