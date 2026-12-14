#pragma once
// The A1 street hall is wider than its public opening. Position the
// signs by its actual escalator pair, stair and offset lift. Dimensions
// of the finishes and the sign housings are reconstructed.
namespace sai_ying_pun {
inline void entrance(Mesh&m,const Threshold&t){
 vec3 r=t.r,n=t.n;
 auto pt=[&](float x,float y,float depth){return t.p+r*x+Y*y-n*depth;};
 Paint steel(0xb6b8b2,METAL),dark(0x151f2c,PLAIN,.039f);
 Paint ceramic(0x9286a4,MOSAIC,.10f),light(0xfffcf3,PLAIN,1.32f);
 // Close the void between the top of each inclined soffit and the
 // scalloped surveyed ceiling. The lower edge follows the walk grade.
 for(float x:{-2.057f,.269f,2.52f}){
  bool fixed=x<0;
  float z=fixed?13.08f:11.2f,w=fixed?2.36f:1.9f;
  float slope=fixed?.417f:.387f,run=fixed?9.10f:5.55f;
  float lift=3.194f-(z-run)*slope;
  auto base=pt(x,lift+.058f,z);
  m.box(base+Y*((3.24f-lift)*.5f),r,w,3.24f-lift,.096f,ceramic);
  m.box(base,r,w+.012f,.114f,.15f,steel);
  m.box(base+Y*.165f+n*.053f,r,w-.05f,.245f,.037f,dark);
  m.rect(base+Y*.162f+n*.074f,r*(w-.24f),Y*.063f,light);
 }
 // Continuous tile returns beside the three descents.
 for(float x:{-3.292f,-.842f,1.383f,3.533f}){
  auto a=pt(x,0,9.f),b=pt(x,0,13.3f);
  m.box((a+b)*.5f+Y*1.601f,r,.1f,3.24f,4.36f,ceramic);
  m.box((a+b)*.5f+Y*.104f,r,.12f,.209f,4.36f,steel);
 }
 // Suspended split sign references both ways through the hall.
 float z=3.77f;
 for(float x:{-1.935f,1.9f,4.73f}){
  m.rod(pt(x,2.91f,z),pt(x,3.245f,z),.023f,steel,8);
  m.box(pt(x,3.192f,z),r,.16f,.043f,.173f,steel);
 }
 auto c=pt(1.40f,2.693f,z);
 m.box(c,r,7.452f,.598f,.19f,steel);
 m.box(c,r,7.41f,.556f,.212f,dark);
 auto front=c+n*.116f;
 m.circle(front-r*3.367f,r*.197f,Y*.197f,{lineColor("ISL"),PLAIN,.48f},24);
 fitout::arrow(m,front-r*3.367f+n*.006f,r,Y,.299f,light);
 fitout::horizontal(m,front-r*2.09f,r,1.799f,.289f,"列車|Trains",0xf4f8ff,.77f);
 m.rect(front-r*.891f,r*.016f,Y*.4f,steel);
 fitout::horizontal(m,front+r*.263f,r,1.948f,.252f,"港島綫|Island Line",0xf4f8ff,.74f);
 m.rect(front+r*.29f-Y*.206f,r*2.10f,Y*.038f,{lineColor("ISL"),PLAIN,.58f});
 m.rect(front+r*1.506f,r*.016f,Y*.4f,steel);
 fitout::horizontal(m,front+r*2.37f,r,1.44f,.24f,"升降機|Lift",0xf4f8ff,.76f);
 fitout::arrow(m,front+r*3.376f,-Y,r,.322f,light);
 auto back=c-n*.116f;
 m.rect(back+r*2.986f,-r*.51f,Y*.416f,{0xf5c738,PLAIN,.41f});
 m.text(back+r*2.986f-n*.005f,-r,Y,.35f,"A1",{fitout::ink,LABEL},.44f);
 fitout::arrow(m,back+r*3.459f,-r,Y,.343f,light);
 fitout::horizontal(m,back+r*1.643f,-r,1.798f,.27f,"出口|Way out",fitout::amber,.72f);
 fitout::horizontal(m,back-r*1.53f,-r,3.783f,.24f,"皇后大道西|Queen's Road West",0xfefdfa,.78f);
 // Lighting in the ceiling, out of the surveyed path and head volume.
 for(float depth:{2.32f,5.67f,8.04f}){
  auto lamp=pt(.54f,3.135f,depth);
  m.box(lamp,r,5.66f,.082f,.235f,dark);
  m.rect(lamp-Y*.046f,r*5.56f,n*.179f,light);
  for(float x:{-1.425f,0.f,1.425f})m.rect(lamp-Y*.048f+r*x,r*.023f,n*.187f,steel);
  m.light(lamp-Y*.257f,vec3(.39f,.42f,.47f),4.63f);
 }
 // The warning field stops short of the platform lip and the two
 // stainless comb plates. The tile pitch is a local visual detail.
 for(float x:{-2.05f,.26f,2.5f}){
  float d=x<0?8.21f:4.71f;
  m.rect(pt(x,.052f,d),r*(x<0?1.86f:1.32f),n*.393f,{0xe1b043,TACTILE,.193f});
 }
}
}
