#pragma once
// Covered concourse, footbridge and tunnel connectors. All dimensions in
// metres. The opening, width, end level and direction of the incoming path
// come from the link table. Service fittings and finishes are synthesized.
inline void linkwayMesh(Mesh&m,const Threshold&t,const Station&s){
 auto n=t.n,r=t.r;
 float length=t.run,w=t.width+.24f,half=w*.5f;
 const Paint edge(0x3e474b,METAL),steel(0xa6b2b1,METAL),rubber(0x222525);
 const Paint beam(0x697478,METAL),sky(0xb9cece,47),panel(0xe4e4dd,PLATE,.3125f);
 const Paint granite(0xbeb9b1,STONE,.11f),tile(mosaic(s),MOSAIC,.19f);
 bool bridge=t.walkway==2,subway=t.walkway==4;
 vec3 a=t.p-n*.116f,b=t.outer()+n*.293f,c=(a+b)*.5f,d=b-a;
 float top=bridge?3.5f:3.37f;
 // A sloping deck with separate fascias, open ends and slip-resistant inlays.
 m.box3(c-Y*.132f,r*w,Y*.248f,d,granite);
 // On an oblique underground threshold the two jambs meet the edge of
 // the station slab at different depths. Bed the sill into the floor so
 // the corners between the two finishes never open into the void below.
 if(subway){
  float back=min(2.6f,half+.62f);
  m.box3(a-n*(back*.5f)-Y*.148f,r*(w+.29f),Y*.234f,n*(back+.18f),granite);
 }
 m.rect(c+Y*.006f,r*w,d,{0xdbd6c7,TERRAZZO,.23f},{0,0},{w*.68f,length*.68f});
 m.rect(c+Y*.017f,r*.336f,d,{0xe1b441,TACTILE,.1f},{0,0},{.674f,length*1.6f});
 for(float u:{-1.f,1.f}){
  m.rect(c+Y*.012f+r*u*(half-.26f),r*.138f,d,{0x595c5c,STONE,.084f});
  m.rect(c+Y*.018f+r*u*.186f,r*.021f,d,steel);
 }
 for(int end:{0,1}){
  auto q=mix(a,b,end?.945f:.08f)+Y*.02f;
  m.rect(q,r*(w-.58f),n*.298f,{0xdbb348,TACTILE,.17f},{0,0},{w*1.41f,.59f});
 }
 // A row of twin lamps sits between acoustic tiles and return-air slots.
 int bays=t.bays();
 m.box3(c+Y*top,r*(w+.34f),Y*.202f,d,beam);
 m.rect(c+Y*(top-.116f),r*w,d,panel,{0,0},{w*.36f,length*.066f});
 for(float side:{-1.f,1.f}){
  auto u=r*side;
  auto off=u*(half-.052f);
  vec3 wall=c+off;
  float skirt=bridge?.112f:.73f;
  m.box3(wall+Y*(top-.303f),r*.167f,Y*.561f,d,beam);
  m.box3(wall+Y*(top-.078f),r*.226f,Y*.082f,d,steel);
  m.rod(a+off-u*.111f+Y*2.824f,b+off-u*.111f+Y*2.824f,.049f,steel,8);
  m.rect(c+u*(half-.418f)+Y*(top-.123f),r*.206f,d,rubber);
  auto open=[&](int j){return t.openBay(side,j);};
  for(int j=0;j<=bays;j++){
   auto pt=mix(a,b,float(j)/bays)+off,next=mix(a,b,float(j+1)/bays)+off;
   bool post=j==0?!t.openMouth(side):j==bays?!t.openEnd(side):!open(j-1)||!open(j);
   if(post){
    m.box(pt+Y*1.531f,r,.152f,3.042f,.116f,steel);
    m.bar(pt-u*.13f+Y*.931f,pt+Y*.817f,.034f,.046f,edge);
   }
   if(j==bays)continue;
   auto mid=(pt+next)*.5f;auto span=next-pt;
   if(open(j)){
    m.box3(mid+Y*(top-.613f),r*.141f,Y*.089f,span,steel);
    m.rect(mid+Y*(top-.667f),r*.078f,span*.876f,fluoro);
    m.rect(mid+Y*.021f,r*.334f,span,{0xd9b95c,TACTILE,.16f});
    continue;
   }
   m.box3(mid+Y*(skirt*.5f),r*.101f,Y*skirt,span,bridge?steel:granite);
   m.box3(mid+Y*.078f,r*.129f,Y*.15f,span,edge);
   m.box3(mid-u*.131f+Y*.805f,r*.044f,Y*.037f,span,edge);
   m.rod(pt-u*.126f+Y*.961f,next-u*.126f+Y*.961f,.035f,steel,8);
   auto center=mid+Y*((skirt+top-.552f)*.5f);
   float h=top-.552f-skirt;
   bool solid=subway||(!bridge&&(!t.anchored||j%3!=1));
   if(solid){
    m.rect(center,span*side,Y*h,panel,{0,0},{length/bays*.49f,h*.077f});
    m.rect(mid-u*.009f+Y*1.192f,span*side,Y*.255f,tile,{0,0},{length/bays,.255f});
    if(j%2==0){
     auto z=mid-u*.065f+Y*1.888f;
     float width=min(1.96f,length/bays-.252f),height=width*.616f;
     m.box(z,n*side,width,height,.081f,edge);
     m.image(z-u*.045f,n*side*(width-.075f),Y*(height-.076f),POSTER,(j+int(side+1)+int(s.en.size()))%9,3,.43f);
    }
   }else{
    m.pane(center,span*side,Y*h,sky);
    for(float y:{1.08f,1.19f})m.rect(mid+Y*y,span*side,Y*.035f,steel);
    if(bridge)for(int j=0;j<12;j++){
     auto p=pt+span*((j+.5f)/12.f);
     m.box(p+Y*.582f,r,.032f,1.015f,.024f,steel);
    }
   }
   for(float offset:{-.051f,.029f}){
    auto q=mid-u*(half*.48f)+Y*(top-.152f)+r*offset;
    m.rect(q,r*.066f,span*.812f,fluoro);
   }
  }
 }
 for(int j=0;j<bays;j++){
  auto q=mix(a,b,(j+.5f)/bays);
  m.box(q+Y*(top-.145f),r,w,.042f,.058f,edge);
  m.light(q+Y*2.534f,vec3(.66f,.69f,.7f),5.44f);
 }
}
