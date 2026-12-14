#pragma once
#include "ferry_plaza.hpp"

namespace ferry::arcade {
// The 3DS roof and the pedestrian survey disagree at the eaves. Use
// the measured ridge, tower and footprint and carry the eaves above
// the 13.48 m public bridge. Keep the undercroft open from end to end.
struct Hall {
 Mesh&m;bool close;
 const Paint white{0xf3f0e8,ARCADE_PLASTER,1.03f},cream{0xd3c8b3,ARCADE_PLASTER,.872f};
 const Paint sill{0x8a8275,CONCRETE},bronze{0x434d48,METAL};
 const Paint green{0x36554b,METAL},edge{0x758176,METAL};
 const Paint frame{0x32473f,PLAIN,.239f},glass{0x719593,73,.284f};
 const Paint glazing{0x43575c,GLASS,.09f},light{0xffedcb,PLAIN,1.56f};
 void block(float x,float y,float z,float w,float h,float depth,Paint c){
  m.box(point(x,y,z),axis,w,h,depth,c);
 }
 void pillars(){
  columns([&](Post post){
   float x=post.x,z=post.z;
   bool wing=abs(x)>15;
   float floor=pier::plaza().sample(pier::Plaza::grid(point(x,0,z)))-.139f;
   float top=wing?16.883f:10.45f;
   if(wing&&close)m.rod(point(x,floor,z),point(x,top,z),.307f,white,10);
   else block(x,.5f*(top+floor),z,1.52f*post.halfX,top-floor,1.61f*post.halfZ,white);
   if(!close)return;
   for(float h:{.094f,.261f,.538f}){
    float width=h<.14f?2.f:h<.35f?1.87f:1.75f;
    block(x,floor+h,z,width*post.halfX,h<.35f?.176f:.381f,width*post.halfZ,sill);
   }
   for(float h:{.784f,top-floor-.265f})block(x,floor+h,z,1.78f*post.halfX,.15f,1.78f*post.halfZ,cream);
   if(wing)for(float y:{12.113f,13.63f,16.57f})
    m.tube(point(x,y-.116f,z),point(x,y+.107f,z),.36f,.455f,cream,10);
   else for(float sign:{-1.f,1.f})
    block(x+.498f*sign,(floor+top)*.5f,z,.155f,top-floor,1.405f,cream);
  });
 }
 // Recessed sash assembly. The street and harbour glazing looks through
 // the actual gallery, with the jambs cut back at the arch. The impost of
 // the two side windows is much shallower than the central lunette.
 void window(vec3 centre,vec3 r,bool main){
  auto n=out(r);
  float radius=main?4.379f:1.132f,leg=main?3.113f:3.739f,rise=main?4.089f:.439f;
  float full=main?13.22f:9.39f,top=(main?20.119f:17.682f)-centre.y;
  float rim=main?.249f:.144f,depth=main?.828f:1.334f;
  int count=close?(main?32:12):8;
  auto p=centre+Y*leg;
  auto shell=[&](float x,float a,float b,float w){
   m.box(centre+r*x+Y*((a+b)*.5f)-n*(depth*.5f),r,w,b-a,depth,white);
  };
  if(!close){
   shell(0,9.f-centre.y,top,full);
   m.rect(centre+Y*(leg*.5f)+n*.023f,r*(radius*2),Y*leg,glazing);
  }else{
   float side=(full*.5f-radius);
   for(float sign:{-1.f,1.f})shell(sign*(radius+side*.5f),9.f-centre.y,top,side);
   shell(0,9.f-centre.y,0,radius*2);
   shell(0,leg+rise+.113f,top,radius*2);
   m.pane(centre+Y*(leg*.5f)-n*.168f,r*(radius*2),Y*leg,glass);
  }
  auto arc=[&](int i,float extra){
   float a=PI*i/count;
   return p+r*((radius+extra)*cos(a))+Y*((rise+extra)*sin(a));
  };
  for(int j=0;j<count;j++){
   auto a=arc(j,0),b=arc(j+1,0);
   if(close){
    auto h=centre.y+leg+rise+.113f;
    m.quad(a,b,at(b,h),at(a,h),white);
    m.quad(a-n*depth,b-n*depth,at(b,h)-n*depth,at(a,h)-n*depth,cream);
    m.quad(a,b,b-n*depth,a-n*depth,cream);
    m.tri(p-n*.168f,a-n*.168f,b-n*.168f,glass);
    m.transparent.insert(m.transparent.end(),m.idx.end()-3,m.idx.end());m.idx.resize(m.idx.size()-3);
    auto lip=n*.081f;
    m.quad(a+lip,b+lip,arc(j+1,rim)+lip,arc(j,rim)+lip,white);
    m.quad(arc(j,rim),arc(j+1,rim),arc(j+1,rim)+lip,arc(j,rim)+lip,cream);
    m.quad(arc(j,-.081f),arc(j+1,-.081f),b,a,frame);
   }else m.tri(p+n*.023f,a+n*.023f,b+n*.023f,glazing);
  }
  if(!close)return;
  for(float sign:{-1.f,1.f}){
   auto base=centre+n*.038f+r*(sign*(radius+rim*.5f));
   m.box(base+Y*(leg*.5f),r,rim,leg,.086f,white);
   m.box(centre-n*.078f+Y*(leg*.5f)+r*(sign*(radius-.043f)),r,.087f,leg,.163f,frame);
  }
  int bars=main?9:3,rows=main?7:5;
  for(int i=1;i<bars;i++){
   float x=radius*(2.f*i/bars-1);
   float h=leg+rise*sqrt(max(0.f,1.f-sq(x/radius)));
   bool jamb=main&&(i==2||i==7);
   m.box(centre-n*.083f+r*x+Y*(h*.5f),r,jamb?.164f:.065f,h,jamb?.263f:.142f,jamb?cream:frame);
  }
  float pitch=(leg+rise)/rows;
  for(int j=0;j<rows;j++){
   float y=pitch*j;
   float half=radius*sqrt(max(0.f,1.f-sq(max(.0f,y-leg)/rise)));
   m.box(centre-n*.093f+Y*y,r,half*2,.073f,.15f,frame);
  }
  // Individually tilted hopper lights at the sill, as in the actual sash.
  for(int j=0;j<bars;j++){
   if(main&&(j==0||j==bars-1||j==4))continue;
   float w=radius*2/bars-.083f;
   auto q=centre+r*(radius*((2.f*j+1)/bars-1))+Y*(pitch-.051f)-n*.069f;
   auto tilt=n*.261f-Y*(pitch-.123f);
   m.pane(q+tilt*.5f,r*w,tilt,{0x6a9494,73,.21f});
   for(float s:{-1.f,1.f})m.bar(q+r*(s*w*.49f),q+r*(s*w*.49f)+tilt,.029f,.038f,frame);
   m.box(q+tilt,r,w,.053f,.057f,frame);
  }
  m.box(centre+n*.075f-Y*.099f,r,radius*2+rim*2,.208f,.341f,sill);
 }
 void front(float side){
  vec3 r=axis*side,n=out(r);
  auto p=[&](float x,float y,float z){return point(x,y,z*side);};
  auto course=[&](float x,float y,float z,float w,float h,float d,Paint paint){
   m.box(p(x,y,z),r,w,h,d,paint);
  };
  // The clock is set a bay back. There is a second, matching entrance
  // on the seaward side of the upper galleries.
  window(p(0,10.441f,9.82f),r,true);
  course(0,9.53f,9.29f,13.91f,1.11f,1.533f,white);
  for(float y:{8.96f,10.03f,19.92f,20.23f})
   course(0,y,9.571f,13.68f,.277f,1.201f,cream);
  for(float s:{-1.f,1.f}){
   float x=9.94f*s;
   window(p(x,10.916f,10.863f),r,false);
   for(float y:{9.05f,10.14f,17.35f,17.688f})
    course(x,y,10.779f,9.51f,.201f,.649f,cream);
   for(float dx:{-4.39f,-1.69f,1.69f,4.39f})
    course(x+dx,13.724f,10.938f,.423f,7.193f,.238f,cream);
   if(close){
    for(int j=-7;j<=7;j++)
     course(x+j*.599f,17.054f,11.103f,.137f,.378f,.29f,cream);
    for(float t:{-1.f,1.f}){
     course(x+t*3.04f,14.52f,10.927f,2.52f,.316f,.192f,cream);
     course(x+t*3.04f,16.98f,10.98f,2.43f,.143f,.324f,cream);
     course(x+t*3.04f,10.42f,10.944f,2.45f,.281f,.224f,cream);
    }
    course(x,17.569f,11.142f,9.574f,.086f,.177f,white);
    course(x,17.824f,10.889f,9.694f,.104f,.846f,white);
    // Moulded pediment above the shallow segmental arch.
    for(float t:{-1.f,1.f}){
     m.bar(p(x,15.863f,10.982f),p(x+t*.876f,15.69f,10.982f),.231f,.13f,cream);
     course(x+t*1.175f,15.69f,10.982f,.622f,.136f,.234f,cream);
    }
   }
   auto upright=[&](float u,float y,float z){
    course(u,y+1.132f,z,.69f,2.276f,.692f,cream);
    course(u,y+2.274f,z,1.135f,.152f,1.145f,white);
    if(close){
     course(u,y+2.096f,z,.868f,.223f,.893f,cream);
     course(u,y+2.389f,z,1.17f,.091f,1.207f,sill);
     course(u,y+.17f,z,.908f,.371f,.912f,cream);
    }
   };
   upright(13.836f*s,17.664f,10.674f);
   upright(5.966f*s,20.144f,9.468f);
  }
  if(!close)return;
  for(int j=-9;j<=9;j++)course(j*.643f,19.703f,9.926f,.126f,.244f,.228f,cream);
  course(0,20.391f,9.501f,13.775f,.081f,1.438f,white);
  if(db.glyphs.empty())return;
  auto letter=[&](vec3 q,vec3 right,vec3 up,float height,const string&text){
   m.text(q+n*.012f+r*.039f+Y*.037f,right,up,height,text,{0x582e26,LABEL,.182f});
   m.text(q+n*.146f,right,up,height,text,{0xb93826,LABEL,.568f});
  };
  const char* titleZh[]={"中","環","碼","頭"};
  for(int i=0;i<4;i++)letter(p(0,19.163f,9.835f)+r*((i-1.5f)*2.617f),r,Y,1.085f,titleZh[i]);
  string title="CENTRAL PIER";
  for(int i=0;i<int(title.size());i++)if(title[i]!=' '){
   float a=(i-5.5f)*.164f;
   auto u=Y*cos(a)+r*sin(a);
   letter(p(0,13.29f,9.835f)+u*5.037f,r*cos(a)-Y*sin(a),u,1.149f,title.substr(i,1));
  }
 }
 void canopy(){
  // The cantilevered green canopy is on the street face only. Both end
  // bays wrap around the corner. Keep its gutter above the public path.
  auto mount=point(0,10.181f,10.031f);
  vec3 run=street*3.351f-Y*1.164f;
  auto lip=mount+run;
  Paint iron(0x283e36,METAL),lens(0xfaf6d9,LUMINAIRE,1.44f);
  m.box(lip,axis,32.916f,.173f,.189f,iron);
  if(!close){
   m.rect(mount+run*.5f,axis*31.643f,run,{0x4a695e,METAL});
   return;
  }
  auto beam=[&](vec3 a,vec3 b,float w,float h){
   m.bar(a,b,w,h,iron);
   m.bar(a+Y*(h*.57f),b+Y*(h*.57f),w*.68f,.019f,edge);
  };
  beam(mount-axis*14.64f,mount+axis*14.64f,.113f,.147f);
  for(int j=-12;j<=12;j++){
   float offset=j*1.18f;
   auto root=mount+axis*offset,tip=lip+axis*offset;
   beam(root,tip,.097f,.136f);
   if(j<12)m.pane(root+axis*.59f+run*.5f,axis*1.171f,run,{0x609573,73,.594f});
   if(j%3)continue;
   // Small tilted floodlights throw the beam back onto the facade.
   m.box(tip+Y*.151f,axis,.116f,.214f,.097f,iron);
   vec3 up=Y*.61f+street*.7924f,in=out(axis)*(-.61f)+Y*.7924f;
   m.box3(tip+Y*.27f,axis*.418f,up*.276f,in*.136f,iron);
   m.rect(tip+Y*.27f+in*.079f,axis*.334f,up*.214f,lens);
   // A narrow warm strip sits under the gutter above the entrances.
   m.rect(tip-Y*.093f,axis*2.087f,street*.142f,{0xffeac7,LUMINAIRE,.777f});
  }
  for(float side:{-1.f,1.f}){
   auto base=mount+axis*(14.16f*side),outer=lip+axis*(16.357f*side);
   auto corner=outer-street*3.46f,wall=base-street*3.46f;
   beam(base,outer,.137f,.14f);beam(outer,corner,.119f,.146f);
   beam(wall,corner,.116f,.135f);beam(base,corner+street*1.63f,.109f,.136f);
   u32 start=m.idx.size();
   Paint wrap(0x639372,73,.615f);
   m.tri(base,base+run,outer,wrap);m.quad(base,outer,corner,wall,wrap);
   m.transparent.insert(m.transparent.end(),m.idx.begin()+start,m.idx.end());m.idx.resize(start);
  }
  for(float s:{-1.f,1.f})for(float x:{5.47f,13.71f})
   m.bar(point(x*s,9.083f,10.284f),point(x*s,9.079f,13.26f),.116f,.131f,iron);
 }
 void parapet(vec3 a,vec3 b){
  if(!close)return;
  auto u=unit(b-a),span=b-a;
  Paint iron(0x26312f,PLAIN,.076f);
  auto centre=(a+b)*.5f;
  m.box(centre+Y*1.017f,u,length(span)+.03f,.056f,.068f,iron);
  m.box(centre+Y*.117f,u,length(span),.039f,.058f,iron);
  int bars=int(ceil(length(span)/.193f));
  for(int i=0;i<bars;i++){
   auto p=a+span*(float(i)/bars);
   if(i%9==0)m.box(p+Y*.546f,u,.067f,1.092f,.067f,iron);
   else m.rect(p+Y*.564f,u*.027f,Y*.892f,iron);
  }
 }
 void lantern(){
  // Standing seams follow the curve of the cap above the measured dome.
  const Paint zinc(0x7d8383,PLAIN,.297f),rib(0x3e4649,METAL);
  int rings=close?7:3;
  auto section=[&](int i){
   float t=(1.376f*i)/rings;
   return vec2(2.177f*cos(t),28.015f+2.061f*sin(t));
  };
  for(int i=0;i<rings;i++){
   auto a=section(i),b=section(i+1);
   m.tube(at(origin,a.y),at(origin,b.y),a.x,b.x,zinc,close?32:12,false);
   if(!close)continue;
   for(int j=0;j<12;j++){
    float angle=PI*j/6;
    auto d=axis*cos(angle)+street*sin(angle),r=rightOf(d)*.036f;
    auto u=at(origin,a.y+.018f)+d*(a.x+.019f),v=at(origin,b.y+.018f)+d*(b.x+.019f);
    m.quad(u-r,u+r,v+r,v-r,rib);
   }
  }
  m.tube(at(origin,29.953f),at(origin,30.119f),.528f,.374f,rib,12);
  m.tube(at(origin,30.113f),at(origin,mastTop),.057f,.029f,{0xc4c5c6,PLAIN,.327f},6);
  if(!close)return;
  for(float h:{30.218f,31.687f,mastTop-.063f})m.tube(at(origin,h),at(origin,h+.063f),.084f,.081f,edge,8);
  for(auto n:{-axis,axis,-street,street}){
   auto r=rightOf(n),p=at(origin,28.384f)+n*2.139f;
   m.box(p,r,.835f,.674f,.612f,white);
   m.box(p+Y*.374f,r,.974f,.097f,.832f,cream);
   m.rect(p+n*.314f,r*.473f,Y*.403f,bronze);
   for(int j=-1;j<2;j++)m.box(p+n*.334f+Y*(j*.115f),r,.45f,.027f,.067f,edge);
   m.box(p-Y*.209f+n*.472f,r,.394f,.198f,.316f,bronze);
   m.rect(p-Y*.101f+n*.472f,r*.312f,n*.219f,{0xe4efff,LUMINAIRE,1.62f});
  }
 }
 void tower(){
  block(0,20.094f,0,13.39f,.294f,20.25f,cream);
  block(0,24.073f,0,4.612f,7.756f,4.614f,white);
  // Close the vertical sides of the raised centre over the gallery roof.
  for(float s:{-1.f,1.f}){
   block(s*6.399f,18.547f,0,.42f,2.947f,19.436f,cream);
   block(s*14.489f,17.102f,0,.378f,.893f,20.716f,white);
   // The side wall sits above the through walk. Only the parapet returns
   // along the open gable ends, leaving both gallery levels clear.
   parapet(point(s*6.144f,20.227f,-9.484f),point(s*6.144f,20.227f,9.484f));
   parapet(point(-5.96f,20.227f,s*9.367f),point(5.96f,20.227f,s*9.367f));
   parapet(point(s*13.837f,17.684f,-10.711f),point(s*13.837f,17.684f,10.711f));
   for(float t:{-1.f,1.f}){
    parapet(point(s*6.479f,17.676f,t*10.589f),point(s*13.837f,17.676f,t*10.589f));
    block(s*2.174f,24.017f,t*2.174f,.703f,7.611f,.703f,cream);
    block(s*2.177f,27.399f,t*2.177f,.834f,.348f,.853f,white);
   }
  }
  for(float y:{20.535f,22.406f,27.527f,27.926f})
   block(0,y,0,5.364f,.268f,5.364f,cream);
  for(auto n:{-axis,axis,-street,street}){
   auto r=rightOf(n);
   auto p=point(0,dialHeight,0)+n*2.364f;
   m.circle(p,r*1.694f,Y*1.694f,cream,close?40:12);
   m.circle(p+n*.023f,r*1.458f,Y*1.458f,bronze,close?40:12);
   m.circle(p+n*.047f,r*1.305f,Y*1.305f,{0xdcefea,PLAIN,.411f},close?40:12);
   if(!close)continue;
   for(int j=-3;j<=3;j++)m.box(p+n*.212f+r*(j*.668f)+Y*2.312f,r,.17f,.319f,.34f,cream);
   m.box(p+n*.12f+Y*1.614f,r,.361f,.537f,.227f,white);
   for(float s:{-1.f,1.f}){
    m.box(p+r*(s*1.837f)-Y*.051f,r,.136f,4.496f,.159f,white);
    m.box(p+r*(s*1.18f)-Y*3.761f,r,.457f,1.573f,.216f,cream);
   }
   for(float radius:{1.413f,1.592f,1.742f}){
    auto vec=[&](int i){float a=PI*i/24.f;return Y*cos(a)+r*sin(a);};
    for(int j=0;j<48;j++){
     auto u=vec(j),v=vec(j+1),q=p+n*.064f;
     m.quad(q+u*(radius-.057f),q+v*(radius-.057f),q+v*radius,q+u*radius,white);
     m.quad(q+u*radius,q+v*radius,p+v*radius,p+u*radius,bronze);
    }
   }
  }
  lantern();
 }
 void wing(float side){
  const float inner=14.32f,limit=65.5f;
  float x=.5f*(inner+limit)*side,w=limit-inner;
  block(x,16.849f,0,w,.171f,21.68f,white);
  for(float sense:{-1.f,1.f}){
   auto from=point(x,17.f,sense*11.024f),to=point(x,18.015f,0);
   auto span=axis*(w*.5f);
   auto a=from-span,b=from+span,c=to+span,d=to-span;
   if(sense<0){std::swap(a,b);std::swap(c,d);}
   m.quad(a,b,c,d,green);
   m.quad(a-Y*.187f,b-Y*.187f,b,a,green);
   block(x,16.778f,sense*10.91f,w+.103f,.528f,.434f,green);
   block(x,16.83f,sense*11.132f,w+.176f,.092f,.214f,edge);
   block(x,16.359f,sense*9.706f,w,.813f,.681f,cream);
   if(!close)continue;
   int count=int(ceil(w/1.04f));
   for(int j=0;j<=count;j++){
    float offset=w*(float(j)/count-.5f);
    m.bar(from+axis*offset,to+axis*offset,.036f,.059f,edge);
   }
   for(int j=0;j<7;j++){
    float bay=x+w*((j+.5f)/7.f-.5f);
    block(bay,16.681f,sense*6.11f,2.781f,.19f,.32f,edge);
    block(bay,16.57f,sense*6.11f,2.64f,.038f,.241f,light);
   }
  }
  block(x,18.032f,0,w+.142f,.119f,.41f,edge);
  for(float t:{inner,limit}){
   auto a=point(t*side,16.933f,-11.019f),b=point(t*side,16.933f,11.019f);
   m.tri(a,b,point(t*side,18.015f,0),green);
  }
 }
 void ceiling(){
  // Clear wells above the two staircases. The independent surveyed
  // strips still span the approaches and own all movement at this level.
  block(-1.39f,12.76f,0,100.95f,.794f,16.815f,white);
  for(float side:{-1.f,1.f}){
   block(0,12.793f,side*8.46f,99.9f,.912f,.282f,cream);
   block(0,13.24f,side*8.46f,99.91f,.172f,.37f,white);
   block(9.822f*side,17.493f,0,9.79f,.37f,21.96f,cream);
  }
  block(0,18.178f,0,11.68f,.408f,18.48f,white);
  if(!close)return;
  // Recessed strips above the real gallery level are visible through
  // the upper lights of the central sash. The lower row lights the soffit.
  for(float side:{-1.f,1.f}){
   for(int j=-2;j<=2;j++){
    float x=j*2.013f;
    block(x,17.789f,side*7.31f,.123f,.376f,3.319f,cream);
    block(x,17.568f,side*7.31f,.089f,.071f,2.787f,light);
    block(x,12.251f,side*7.877f,1.687f,.281f,.223f,edge);
    block(x,12.08f,side*7.877f,1.593f,.071f,.146f,light);
   }
   for(float h:{12.503f,12.707f,12.91f,13.114f}){
    block(0,h,side*8.622f,8.851f,.092f,.184f,frame);
   }
  }
  for(int i=-5;i<=5;i++){
   float x=i*8.37f;
   block(x,12.288f,0,.454f,.352f,16.732f,cream);
   for(float sign:{-1.f,1.f}){
    block(x,12.032f,sign*4.97f,.28f,.135f,2.613f,edge);
    block(x,11.942f,sign*4.97f,.201f,.052f,2.488f,light);
   }
  }
  auto sign=[&](float x,float z,float side,const string&what){
   auto n=axis*side,r=rightOf(n);
   auto p=point(x,8.78f,z);
   if(side>0){
    for(float s:{-1.f,1.f})m.bar(p+r*(s*1.591f),at(p,12.36f)+r*(s*1.591f),.054f,.069f,edge);
    m.box(p,r,4.436f,.754f,.144f,green);
   }
   m.rect(p+n*.075f,r*4.34f,Y*.657f,{0x174374,PLAIN,.103f});
   if(!db.glyphs.empty())m.sign(p+n*.083f,r,4.105f,.647f,what,0xfffcf4,.821f);
   m.rect(p+n*.081f-Y*.299f,r*4.28f,Y*.033f,{0xf3cb59,PLAIN,.173f});
  };
  for(int j=-2;j<=2;j++){
   sign(j*18.f,-3.04f,1.f,"七號碼頭  尖沙咀|Pier 7     Tsim Sha Tsui");
   sign(j*18.f,-3.04f,-1.f,"八號碼頭  海事博物館|Pier 8     Maritime Museum");
  }
 }
 void build(){
  pier::plaza().draw(m,close);
  pillars();ceiling();canopy();
  for(float side:{-1.f,1.f}){wing(side);front(side);}
  tower();
 }
};
}
