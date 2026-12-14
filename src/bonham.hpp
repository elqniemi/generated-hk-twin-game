#pragma once
// Sai Ying Pun C. The stair head, four lifts and level 62.75 hall come
// from the network. The Bonham Road elevation is modelled from the street
// photograph in docs/entrances.md. Local +Z points towards the pavement.
namespace bonham {
inline void pavilion(Mesh&m,const Threshold&t){
 vec3 p=t.p,r=t.r,n=t.n;
 auto pt=[&](float x,float y,float z){return p+x*r+y*Y+z*n;};
 Paint steel(0x79878a,METAL),aluminium(0xa6ada9,METAL),edge(0x35444c,METAL);
 Paint base(0x6d706e,STONE),slate(0x3b4141,STONE),soffit(0xece7da,PLATE,.09f);
 Paint night(0x0d1520),pearl(0xd7d5c9,PLATE),lamp(0xfff8dd,PLAIN,2.2f);
 auto box=[&](float x,float y,float z,float w,float h,float d,Paint a){m.box(pt(x,y,z),r,w,h,d,a);};
 // Retaining walls reach down to the downhill service road. Build a
 // hollow shell so the surveyed lift shafts and passages remain open.
 box(0,-.165f,-7.41f,23.71f,.295f,15.14f,base);
 for(float x:{-13.35f,13.35f}){
  box(x,1.53f,-8.25f,.31f,3.8f,13.55f,slate);
  box(x,-5.63f,-7.96f,.31f,11.02f,14.4f,base);
 }
 box(0,-1.23f,-15.18f,26.99f,18.3f,.31f,slate);
 box(0,5.95f,-7.55f,26.7f,5.07f,14.75f,edge);
 box(0,8.48f,-7.53f,27.3f,.24f,15.5f,aluminium);
 box(0,8.59f,-7.53f,26.8f,.08f,15.12f,slate);
 for(float x:{-13.f,13.f}){
  box(x,8.79f,-7.6f,.23f,.58f,14.8f,edge);
  box(x,8.98f,-7.6f,.31f,.073f,15.f,aluminium);
 }
 for(int j=0;j<4;j++){
  float x=-8.55f+5.73f*j;
  box(x,9.12f,-9.41f,3.44f,1.14f,2.34f,steel);
  for(int s=0;s<8;s++)box(x,8.73f+.105f*s,-8.23f,3.19f,.048f,.085f,edge);
 }
 box(0,8.86f,-14.72f,26.22f,.55f,.13f,edge);
 box(0,8.86f,-.41f,26.29f,.55f,.13f,edge);
 box(0,5.60f,-.11f,16.33f,4.52f,.34f,pearl);
 for(int j=0;j<12;j++){
  float x=-7.55f+j*1.374f;
  box(x,5.51f,.079f,1.358f,4.1f,.044f,Paint(j%3==1?0xd7d8cb:0xd9d9cc,PLATE,.13f));
 }
 for(int j=0;j<3;j++)box(0,4.36f+1.15f*j,.106f,16.3f,.025f,.023f,steel);
 // Terracotta cassette panels, dark granite footings and drained joints.
 for(float side:{-1.f,1.f}){
  float x=10.82f*side;
  box(x,5.62f,-.01f,5.31f,5.41f,2.66f,edge);
  box(x,2.49f,.31f,4.68f,1.48f,1.75f,slate);
  for(int k=0;k<10;k++)for(int j=0;j<4;j++){
   u32 tint=(j+k*3)%5==0?0xb37145:(j+k)%3?0xb9774c:0xc08051;
   box(x+(j-1.5f)*1.269f,3.38f+k*.419f,1.35f,1.235f,.383f,.108f,Paint(tint,PLATE));
  }
  for(int i=0;i<6;i++)box(x,7.53f+.135f*i,1.384f,5.19f,.075f,.125f,slate);
  for(float off:{-2.59f,2.59f})box(x+off,5.34f,1.364f,.067f,5.74f,.143f,aluminium);
  // A return wing runs to the side entrance without impeding its landing.
  if(side>0)box(x,1.34f,.23f,4.71f,2.94f,1.88f,slate);
  else box(x,1.47f,-1.49f,4.74f,3.27f,.41f,slate);
  for(int j=0;j<5;j++)box(x,3.28f+.24f*j,-4.59f,5.24f,.033f,8.64f,base);
  box(x,2.94f,1.92f,5.37f,.115f,2.31f,steel);
  box(x,2.878f,3.06f,5.42f,.17f,.083f,aluminium);
 }
 // Shallow cornice and two distinct rows of lit wayfinding signs.
 box(0,3.7f,.73f,16.58f,.92f,.42f,night);
 box(0,3.74f,.955f,16.45f,.788f,.024f,Paint(0x1d3948,PLATE,.18f));
 box(0,3.34f,.965f,16.49f,.063f,.032f,Paint(0x50a4cc,PLAIN,.64f));
 m.sign(pt(-3.92f,3.765f,.984f),r,6.99f,.514f,"西營盤站    Sai Ying Pun Station",0xffffff,.94f);
 m.sign(pt(4.05f,3.765f,.984f),r,6.43f,.43f,"港島綫    Island Line",0xffffff,.91f);
 mtrDisc(m,pt(3.12f,5.59f,.235f),r,1.01f);
 for(float x:{-4.45f,4.45f}){
  box(x,2.731f,-.013f,6.13f,.64f,.35f,night);
  m.sign(pt(x-.34f,2.734f,.182f),r,4.95f,.36f,"西營盤站    Sai Ying Pun",0xf6f5ee,.98f);
  box(x+2.626f,2.73f,.167f,.57f,.559f,.039f,Paint(0xffd12e,PLATE,.24f));
  m.sign(pt(x+2.626f,2.73f,.195f),r,.385f,.39f,"C",0x13181e,.12f);
 }
 box(0,3.163f,-.12f,16.65f,.22f,2.65f,soffit);
 for(int j=-7;j<=7;j++){
  box(j*1.1f,3.028f,.481f,.88f,.038f,.105f,lamp);
  if(j%3==0)m.light(pt(j*1.1f,2.99f,.381f),{.82f,.91f,.92f},2.91f);
 }
 // A suspended laminated glass roof on a steel grid. Bolted stanchions
 // sit to each side of the open stair lanes, independent of the lintel.
 for(float x:{-7.82f,.89f,7.82f}){
  float z=1.47f;
  auto y=t.height(pt(x,0,z))-p.y;
  m.rod(pt(x,y,z),pt(x,7.95f,z),.142f,steel,14);
  box(x,y+.166f,z,.408f,.35f,.415f,slate);
  box(x,7.95f,z,.375f,.165f,.46f,aluminium);
  m.bar(pt(x,7.27f,z),pt(x,7.964f,2.37f),.085f,.114f,steel);
  m.bar(pt(x,7.27f,z),pt(x,7.952f,.37f),.085f,.114f,steel);
  box(x,8.084f,2.68f,.145f,.251f,5.63f,edge);
  box(x,7.941f,2.68f,.231f,.048f,5.7f,aluminium);
 }
 for(int j=0;j<=8;j++)box(0,8.214f,.012f+j*.683f,18.48f,.069f,.087f,steel);
 for(int j=0;j<=12;j++)box((j-6)*1.537f,8.205f,2.726f,.058f,.162f,5.513f,aluminium);
 for(int x=0;x<12;x++)for(int j=0;j<4;j++){
  float u=(x-5.5f)*1.537f,v=(j+.5f)*1.366f;
  Paint glass(0x86b9c3,RAILGLASS,.37f);
  m.pane(pt(u,8.277f,v),r*1.52f,n*1.35f,glass);
  m.pane(pt(u,8.292f,v),-r*1.52f,n*1.35f,glass);
  for(float off:{-.544f,0.f,.544f})box(u,8.294f,v+off,1.51f,.009f,.021f,Paint(0xd0e4df));
 }
 box(0,8.197f,5.527f,18.68f,.214f,.128f,edge);
 box(0,8.222f,5.596f,18.69f,.056f,.018f,aluminium);
 // Make all visible treads match the actual collision function, including
 // the half tread at each landing. The two cautions occupy their own tiles.
 float half=t.width*.5f;
 int count=max(1,t.steps());
 const float step=t.run/count;
 for(int j=0;j<=count;j++){
  float a=j==0?-.38f:(j-.5f)*step,b=j<count?(j+.5f)*step:t.run+.41f;
  float y=(t.ground-p.y)*j/count+.017f;
  float h=y-min(0.f,t.ground-p.y)+.94f;
  box(0,y-h*.5f,(a+b)*.5f,t.width+.14f,h,b-a,base);
  box(0,y+.021f,(a+b)*.5f,t.width+.14f,.041f,b-a-.002f,Paint(j%2?0xa9a69a:0xb1b1a7,URBAN_TREAD));
  box(0,y+.046f,b-.048f,t.width+.11f,.007f,.044f,j<1||j==count-1?Paint(0xf0c345):slate);
  for(int z=-7;z<=7;z++)box(z*1.1f,y+.043f,(a+b)*.5f,.009f,.005f,b-a,slate);
 }
 for(float x:{-half,-t.divider(),t.divider(),half}){
  vec3 start=pt(x,.97f,-.41f),end=pt(x,t.ground-p.y+.97f,t.run+.29f);
  for(float h:{-.39f,0.f}){
   m.rod(start+h*Y,end+h*Y,.034f,aluminium,9);
   m.rod(end+h*Y,end+h*Y+.37f*n,.034f,aluminium,9);
  }
  for(int j=0;j<6;j++){
   auto q=mix(start,end,j/5.f);
   m.rod(q-Y*1.16f,q,.024f,steel,8);
  }
 }
 for(float side:{-1.f,1.f}){
  float x=side*(half+.23f);
  box(x,-1.23f,t.run*.48f,.43f,2.86f,t.run+.42f,base);
  box(x,.218f,t.run*.48f,.462f,.088f,t.run+.47f,pearl);
  for(int j=0;j<5;j++){
   float z=j*(t.run-.12f)/4;
   m.rod(pt(x,.25f,z),pt(x,1.026f,z),.032f,steel);
   if(j<4)m.pane(pt(x,.615f,z+.73f),n*1.4f,Y*.716f,{0x93bac5,RAILGLASS,.41f});
  }
  m.rod(pt(x,1.034f,-.08f),pt(x,1.034f,t.run-.06f),.048f,aluminium,10);
 }
 for(int i=-18;i<19;i++)box(i*.401f,.039f,-.816f,.392f,.024f,.389f,{0xe3aa38,TACTILE});
}
}
