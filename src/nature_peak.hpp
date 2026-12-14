#pragma once
namespace nature {
// The 3D-BIT00 upper station in landmarks.hk stops at 397 m. Extend the
// measured bottom outline to the local terrain without moving its photo mesh.
inline void peakBase(Mesh&m,int lod){
 constexpr vec3 outline[]={
  {-1535.4375f,397,5272.125f},{-1539,397,5292.625f},{-1539.5f,397,5297.4375f},
  {-1477.5625f,397,5305.5f},{-1467.9375f,397,5301.8125f},
  {-1466.125f,397,5284.9375f},{-1471.6875f,397,5279.6875f}
 };
 vec3 c(-1503.8f,397,5289);
 for(size_t i=0;i<std::size(outline);i++){
  vec3 a=outline[i],b=outline[(i+1)%std::size(outline)];
  float len=dist(a,b);int count=max(1,int(round(len/3.15f)));
  vec3 r=unit(b-a),n=out(r);
  if(dot(n,a-c)<0)n=-n;
  // A continuous skirt avoids gaps on near-vertical cuts in the DTM.
  m.quad(at(a,365),at(b,365),b,a,{0x877f71,CONCRETE},{0,0},{len*.24f,7.68f});
  m.bar(a-Y*.17f,b-Y*.17f,.31f,.34f,{0xbdb7a7,SLAB});
  if(lod<1)continue;
  for(int j=0;j<count;j++){
   vec3 p=mix(a,b,(j+.5f)/count);
   float ground=db.ground(p),height=p.y-ground;
   if(height<.4f)continue;
   m.box(p-Y*(height*.5f+.19f)+n*.06f,r,len/count-.056f,height-.12f,.114f,{0xb5ab9a,SLAB});
   if(height>4){
    m.box(p-Y*2.15f+n*.13f,r,len/count-.23f,1.43f,.105f,0x29302d);
    for(int k=-3;k<=3;k++)m.box(p-Y*(2.15f+k*.18f)+n*.22f,r,len/count-.18f,.077f,.132f,{0x898581,METAL});
   }
  }
 }
 if(lod<1)return;
 // Findlay Road forecourt paving follows the same terrain as the walker.
 Surface::groundPoly(m,{{-1541,0,5296},{-1465,0,5300},{-1466,0,5324},{-1546,0,5338}},
                     {0xbeb7ab,SLAB},.025f,.285f);
}
inline vec3 hex(int side){return vec3(cos(side*PI/3),0,sin(side*PI/3));}
inline void pavilionBay(Mesh&m,vec3 p,float radius,int lod,bool tall){
 Paint tile(0x166354,METAL),cap(0x0d4039,METAL),trim(0xe4ddbf);
 Paint red(0xa32a20),darkRed(0x661d18),gold(0xd29939,METAL);
 // Curved tiled hips and raised tips. The edge rolls up near each corner.
 int strips=lod==2?8:lod==1?4:2;
 float rise=tall?1.49f:1.04f;
 for(int i=0;i<6;i++){
  vec3 u=hex(i),v=hex(i+1);
  auto roof=[&](float t,float f){
   float curl=.37f*pow(abs(t*2-1),3.f)*f*f*f;
   return p+mix(u,v,t)*(radius*f)+Y*(rise*sq(1-f)+curl);
  };
  vec3 a=p+u*radius*.71f,b=p+v*radius*.71f;
  if(lod)m.bar(a-Y*.385f,b-Y*.385f,.166f,.266f,darkRed);
  m.bar(a-Y*.198f,b-Y*.198f,.184f,.148f,tile);
  for(int j=0;j<strips;j++){
   float t=float(j)/strips,s=float(j+1)/strips;
   vec3 x=roof(t,1),y=roof(s,1);
   m.quad(x-Y*.173f,y-Y*.173f,y,x,trim);
   m.tri(p-Y*.105f,x-Y*.173f,y-Y*.173f,trim);
   int courses=lod>=2?4:2;
   for(int k=0;k<courses;k++){
    float hi=(k+1.f)/courses,lo=max(.012f,float(k)/courses);
    vec3 a0=roof(t,lo),a1=roof(t,hi),b0=roof(s,lo),b1=roof(s,hi);
    m.quad(a0,b0,b1,a1,j%2?tile:Paint(0x216f5e,METAL));
    if(j==0)m.bar(a0+Y*.066f,a1+Y*.066f,.152f,.136f,cap);
    else if(lod>=2){
     vec3 axis=unit(v-u)*.041f;
     m.quad(a0-axis,a1-axis,a1+Y*.057f,a0+Y*.057f,cap);
     m.quad(a0+Y*.057f,a1+Y*.057f,a1+axis,a0+axis,tile);
    }
    if(k==courses-1&&lod>=2)m.bar(a1,b1,.088f,.061f,cap);
   }
  }
  vec3 e=roof(0,1);
  m.bar(e,e+u*.14f+Y*.225f,.122f,.123f,cap);
  if(lod>0){
   m.bar(a-Y*.75f,a+(b-a)*.31f-Y*.34f,.117f,.12f,red);
   m.bar(b-Y*.75f,b+(a-b)*.31f-Y*.34f,.117f,.12f,red);
   m.bar(a-Y*.296f,b-Y*.296f,.05f,.046f,gold);
  }
  vec3 base=db.floorPoint(a,-.135f);
  m.tube(base,a-Y*.24f,.137f,.123f,red,lod>=2?10:6,false);
  if(lod>=1)m.tube(base,base+Y*.41f,.194f,.173f,{0xaaa18d,CONCRETE},8);
  if(lod>=1)m.tube(a-Y*.62f,a-Y*.19f,.142f,.146f,tile,8,false);
  if(lod>=2)m.tube(a-Y*.66f,a-Y*.614f,.15f,.15f,gold,8,false);
 }
 m.tube(p+Y*(rise-.07f),p+Y*(rise+.18f),.21f,.1f,cap,8);
 m.tube(p+Y*(rise+.18f),p+Y*(rise+.39f),.09f,.016f,gold,8);
}
// Small stone guardians stand on the gateposts, modelled with shared rings.
inline void guardian(Mesh&m,vec3 p,float side){
 auto carving=[&](vec3 at,vec3 scale,float tone){
  int slices=7;u32 start=m.v.size();
  for(int j=0;j<=4;j++){
   float latitude=(j-2)*PI*.25f;
   for(int i=0;i<slices;i++){
    vec3 n=forward(i*2*PI/slices)*cos(latitude)+Y*sin(latitude);
    vec3 q=p+at+n*scale;
    m.vertex(q,unit(n/scale),{q.x+q.z,q.y},{vec3(.76f,.72f,.62f)*tone,CONCRETE});
    if(j){
     u32 a=start+(j-1)*slices+i,b=start+(j-1)*slices+(i+1)%slices;
     m.idx.insert(m.idx.end(),{a,b,b+7,a,b+7,a+7});
    }
   }
  }
 };
 carving({0,.165f,-.044f},{.133f,.177f,.146f},1.f);
 carving({0,.353f,.052f},{.151f,.15f,.145f},.91f);
 carving({0,.32f,.174f},{.084f,.073f,.067f},1.1f);
 carving({0,.351f,.226f},{.045f,.031f,.034f},.57f);
 for(float s:{-1.f,1.f}){
  carving({s*.081f,.135f,.098f},{.043f,.132f,.051f},.99f);
  carving({s*.081f,.039f,.145f},{.057f,.042f,.075f},1.12f);
  carving({s*.119f,.443f,.023f},{.05f,.058f,.044f},.97f);
  carving({s*.064f,.392f,.181f},{.022f,.021f,.017f},.43f);
  carving({s*.112f,.096f,-.08f},{.07f,.093f,.104f},.93f);
 }
 carving({side*.09f,.264f,-.18f},{.079f,.085f,.07f},.94f);
}
inline void moonGate(Mesh&m,int lod){
 // The plaster opening faces Findlay Road. Extend the lower edge into the
 // DTM so that a sloping approach never ends in a floating sill.
 vec3 center(-1424.11f,397.95f,5322.14f);
 Paint plaster(0xece7da,PLASTER),edge(0x832b22),cap(0x18534a,METAL);
 auto ring=[&](int i,int radius){
  float t=i*2*PI/40;vec3 d=X*cos(t)+Y*sin(t);
  return center+d*(radius==0?1.31f:radius==1?1.4f:1.55f/max(abs(d.x),abs(d.y)));
 };
 for(int i=0;i<40;i++){
  vec3 a=ring(i,0),b=ring(i+1,0),z=Z*.127f;
  m.quad(a-z,b-z,b+z,a+z,edge);
  for(float side:{-1.f,1.f}){
   vec3 delta=z*side;
   vec3 u=ring(i,1)+delta,v=ring(i+1,1)+delta;
   m.quad(a+delta,b+delta,v,u,edge);
   m.quad(u,v,ring(i+1,2)+delta,ring(i,2)+delta,plaster);
  }
 }
 for(float side:{-1.f,1.f}){
  vec3 wing=center+X*side*2.39f;
  m.block(wing-Y*.76f,1.688f,1.58f,.246f,plaster);
  m.block(wing+Y*1.33f,1.688f,.44f,.246f,plaster);
  for(float s:{-1.f,1.f})m.block(wing+Y*.57f+X*s*.64f,.411f,1.09f,.246f,plaster);
  for(float offset:{.04f,1.07f})m.block(wing+Y*offset,.97f,.118f,.28f,edge);
  for(int j=-2;j<=2;j++)m.block(wing+Y*.54f+X*(j*.192f),.055f,1.06f,.065f,edge);
  for(int j=0;j<3;j++)m.block(wing+Y*(.3f+j*.244f),.94f,.054f,.062f,edge);
  vec3 post=db.floorPoint(wing+Z*.46f);
  m.block(post+Y*.465f,.37f,1.14f,.37f,{0xb7af9c,CONCRETE});
  m.block(post+Y*1.055f,.433f,.108f,.45f,{0xd5cfbd,SLAB});
  if(lod>=2)guardian(m,post+Y*1.11f,side);
 }
 m.block(center+Y*1.56f,6.53f,.122f,.44f,cap);
 for(float side:{-1.f,1.f}){
  vec3 p=center+Y*1.5f+Z*side*.246f;
  m.block(p,1.66f,.354f,.085f,0x80622d);
  m.rect(p+Z*side*.046f,X*1.61f*side,Y*.316f,0x163c36);
  m.sign(p+Z*side*.051f,X*side,1.45f,.276f,"獅子亭|LIONS PAVILION",0xffdf96,.14f);
 }
}

// The lookout parapet is the curved fence in the survey. A second,
// straight railing on the slope behind it left grass and daylight
// between two barriers, and made the stone one unreachable.
inline bool pavilionEdge(vec3 p){
 return p.x>-1436.f&&p.x<-1410.f&&p.z>=5312.f&&p.z<5318.f&&p.y>390.f;
}
inline void pavilionRail(Mesh&m,vec3 a,vec3 b,vector<vec3>&supports){
 auto axis=unit(horiz(b-a));
 auto post=[&](vec3 at){
  for(auto p:supports)if(dist(p,at)<.2f)return;
  supports.push_back(at);
  m.box(at+Y*.414f,axis,.224f,1.346f,.224f,{0xcac1ab,CONCRETE});
  m.box(at+Y*.151f,axis,.268f,.297f,.268f,{0xafa695,CONCRETE});
  m.box(at+Y*1.073f,axis,.261f,.083f,.261f,{0xcbbfa6,SLAB});
  m.box(at+Y*1.14f,axis,.301f,.069f,.301f,{0xe1d5bc,SLAB});
 };
 post(a);post(b);
 m.bar(a+Y*.92f,b+Y*.92f,.176f,.14f,{0xd9ccb8,SLAB});
 m.bar(a+Y*.24f,b+Y*.24f,.18f,.18f,{0xafa695,CONCRETE});
 int gaps=max(1,int(round(dist(a,b)/.32f)));
 for(int j=1;j<gaps;j++){
  auto c=mix(a,b,float(j)/gaps);
  m.box(c+Y*.56f,axis,.103f,.68f,.117f,{0xc3b89f,CONCRETE});
 }
}
inline void lions(Mesh&m,int lod){
 // LandsD 1103118632 is a series of connected hexagonal bays. Leave the
 // sides open and the footway at DTM height. North faces the harbour.
 constexpr vec3 bays[]={{-1433,400.1f,5322.1f},{-1429.1f,399.86f,5319.67f},
  {-1425.28f,399.62f,5317.51f},{-1421.05f,399.61f,5319.65f},
  {-1416.67f,399.49f,5317.43f},{-1412.97f,399.52f,5319.68f},
  {-1416.86f,399.83f,5322.13f}};
 for(int j=0;j<7;j++)pavilionBay(m,bays[j],j==0||j==6?2.91f:2.55f,lod,j==0||j==6);
 // Extend the continuous paving under the surveyed path and toe of
 // the parapet. Keep its lift below the measured concrete pavement.
 Surface::groundPoly(m,{{-1436,0,5316.7f},{-1430,0,5313.75f},{-1425,0,5312.75f},
                        {-1419,0,5312.65f},{-1413.1f,0,5313.94f},{-1409.8f,0,5316},
                        {-1411,0,5325},{-1435,0,5325}},
                     {0xbbb5aa,STONE},.052f,.285f);
 if(!lod)return;
 if(lod<2||std::getenv("HARBOUR_NO_SURVEY")){
  streets::Map survey;survey.load({-9,33});
  vector<vec3> supports;
  for(auto&f:survey.paths)if(f.layer==streets::Fence)
   for(size_t j=1;j<f.p.size();j++){
    auto a=db.floorPoint(f.p[j-1],streets::roadway),b=db.floorPoint(f.p[j],streets::roadway);
    int n=max(1,int(round(dist(a,b)/2.01f)));
    for(int k=0;k<n;k++){
     auto p=mix(a,b,float(k)/n),q=mix(a,b,float(k+1)/n);
     if(pavilionEdge((p+q)*.5f))pavilionRail(m,p,q,supports);
    }
   }
 }
 moonGate(m,lod);
}
} // namespace nature
