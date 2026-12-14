#pragma once
#include "choi_hung_plan.hpp"
namespace choi_hung {
inline void elevation(Groups&groups,int quality){
 // Twenty storeys. Pairs of recessed kitchens with washing rails alternate
 // with broad half-height balcony panels under the ribbon windows.
 constexpr u32 bands[]={0xf88f53,0xffdb71,0xffea9f,0xc0e2b9,0x93d8c6,0x94d6e8,0xa9d1f6,0xc7cef3,0xded1f0,0xeee2ea};
 constexpr u32 cloth[]={0xf5ebd0,0xbb4546,0x1e3549,0x4386bc,0xf5f2ee,0x6f647e,0x548278};
 constexpr u32 panes[]={0x283642,0x1a292f,0x6e8992,0x808d8c,0x2d4346,0x566268};
 Paint tile(0xfff5dc,PLAIN,.15f),frame(0xe4e4d7,METAL,.083f),brick(0xb44137),shade(0x26313b);
 RNG rnd(1108224227u);
 constexpr float mid=-17.08f,z=-41.35f;
 for(int floor=0;floor<20;floor++){
  float y=6.5f-level+(floor+.5f)*2.635f;
  bool fine=quality>=2||(quality&&floor<9);
  auto&m=groups.get(point(mid,y,z),64);
  auto slab=[&](float x,float v,float w,float h,float depth,Paint c){
   m.rect(point(x,y+v,z+depth),right*w,Y*h,c);
  };
  m.box(point(mid,y,z-.34f),right,94.52f,2.64f,.52f,tile);
  m.box(point(mid,y+1.17f,z),right,94.54f,.31f,.34f,tile);
  for(float sign:{-1.f,1.f}){
   float base=mid+sign*2.39f;
   for(int bay=0;bay<5;bay++){
    float x=base+sign*(bay*8.96f+4.48f);
    slab(x,0,8.94f,2.2f,.01f,shade);
    m.box(point(x,y-.477f,z+.103f),right,4.23f,1.35f,.2f,Paint(rgb(bands[floor/2])*rnd.range(.93f,1.04f),PLAIN,.115f));
    for(int col=0;col<6;col++){
     float u=x+(col-2.5f)*.7f;
     slab(u,.61f,.67f,.71f,.047f,{rnd.pick(panes),GLASS});
     if(fine&&rnd.yes(.25f)){
      vec3 a=point(u,y+.92f,z+.082f);
      m.rect(a-Y*.29f+back*.11f,right*.643f,Y*.58f-back*.22f,{0x799092,GLASS});
      m.bar(a-Y*.58f+back*.22f-right*.32f,a-Y*.58f+back*.22f+right*.32f,.039f,.028f,frame);
     }
    }
    for(float side:{-1.f,1.f}){
     float u=x+side*3.35f;
     m.box(point(x+side*2.19f,y,z+.08f),right,.21f,2.36f,.42f,tile);
     m.box(point(x+side*4.48f,y,z+.09f),right,.125f,2.5f,.39f,tile);
     slab(u,-.76f,2.06f,.78f,.15f,bay==0&&side==-sign?brick:tile);
     for(int pane=0;pane<3;pane++)
      slab(u+(pane-1)*.674f,.342f,.64f,1.25f,.054f,{rnd.pick(panes),GLASS});
     if(!fine)continue;
     m.box(point(u,y+.32f,z+.09f),right,2.01f,.041f,.058f,frame);
     for(int j=-1;j<=1;j+=2){
      m.box(point(u+.34f*j,y+.31f,z+.095f),right,.042f,1.32f,.064f,frame);
      m.box(point(u+.87f*j,y-.28f,z+.404f),right,.043f,.044f,.82f,frame);
     }
     m.box(point(u,y-.26f,z+.76f),right,1.94f,.042f,.043f,frame);
     if(rnd.yes(.64f)){
      float a=u+side*.61f;
      m.box(point(a,y+.676f,z+.293f),right,.67f,.53f,.52f,Paint(rnd.yes(.7f)?0xc6c7bb:0x9b9b8c,PLATE));
      slab(a,.676f,.55f,.39f,.563f,0x5e6564);
      for(int j=-2;j<=2;j++)slab(a,.676f+.079f*j,.56f,.025f,.57f,frame);
     }
     if(rnd.yes(.42f)){
      int count=1+rnd.i(4);
      for(int j=0;j<count;j++){
       float u0=u+(j-.5f*(count-1))*.39f,h=rnd.range(.33f,.92f);
       vec3 a=point(u0,y-.235f,z+.79f),b=a-Y*h+back*rnd.range(.027f,.26f)+right*rnd.range(-.12f,.12f);
       Paint c(rnd.pick(cloth));
       m.quad(b-right*.156f,b+right*.16f,a+right*.179f,a-right*.18f,c);
       m.bar(a-Y*.01f-right*.1f,b-right*.09f,.016f,.021f,Paint(c.c*.75f));
      }
     }
    }
   }
  }
  // Projecting red ventilation block in the communal stair core.
  float face=-39.18f;
  m.box(point(mid,y,face-.18f),right,4.92f,2.65f,.34f,tile);
  m.rect(point(mid,y,face+.012f),right*4.56f,Y*2.12f,brick);
  for(int j=-7;j<=7;j++){
   m.box(point(mid+j*.299f,y,face+.057f),right,.071f,2.13f,.106f,Paint(0xde8f7e));
   if(fine)for(int i=-3;i<=3;i++)
    m.rect(point(mid+j*.299f+.083f,y+i*.284f,face+.078f),right*.118f,Y*.151f,shade);
  }
  for(int j=-3;j<=3;j++)m.box(point(mid,y+j*.285f+.14f,face+.063f),right,4.56f,.051f,.115f,Paint(0xf7ceb0));
 }
}
inline void goal(Mesh&m,float x,float side,int quality){
 vec3 d=back*side;
 auto at=[&](float y,float z){return point(x,y,side*z);};
 Paint blue(0x12697d,METAL),black(0x161b23),red(0xb3341e,METAL);
 m.box(at(.119f,15.18f),right,1.37f,.238f,1.65f,blue);
 m.box(at(.29f,15.57f),right,1.31f,.29f,.782f,0x374852);
 for(float s:{-1.f,1.f}){
  vec3 b=at(.15f,14.53f)+right*(s*.59f),top=b+Y*3.31f;
  m.bar(b,top,.079f,.087f,blue);
  m.bar(top,at(.18f,15.93f)+right*(s*.59f),.078f,.085f,blue);
  m.bar(b,top-right*(s*1.18f)-Y*.66f,.066f,.065f,blue);
  m.bar(top,at(3.41f,12.81f)+right*(s*.6f),.088f,.094f,blue);
  m.bar(top-Y*.54f,at(3.41f,12.81f)+right*(s*.6f),.071f,.076f,blue);
 }
 m.box(at(3.429f,12.8f),right,1.84f,1.22f,.093f,black);
 m.box(at(3.429f,12.74f),right,1.723f,1.105f,.034f,0xfff6df);
 m.box(at(3.274f,12.712f),right,.642f,.485f,.026f,black);
 m.box(at(3.274f,12.693f),right,.55f,.389f,.022f,0xfff6df);
 auto rim=at(3.05f,12.32f);
 m.bar(rim+d*.22f,rim+d*.398f,.114f,.045f,red);
 for(int j=0;j<20;j++){
  float t=j*PI*.1f,a=t+PI*.1f;
  vec3 u=cos(t)*right+sin(t)*d,v=cos(a)*right+sin(a)*d;
  m.bar(rim+u*.231f,rim+v*.231f,.023f,.023f,red);
  if(quality){
   m.bar(rim+u*.22f,rim+v*.14f-Y*.38f,.008f,.009f,0xfff3d9);
   m.bar(rim+v*.22f,rim+u*.14f-Y*.38f,.008f,.009f,0xfff3d9);
  }
 }
}
// The row of royal palms stands on the street below the playing surface.
// Individual pinnae separate against the light-coloured apartment wall.
inline void royalPalm(Mesh&m,vec3 p,float h,int quality,u32 id){
 if(quality<2){parks::palm(m,nullptr,p,h,5.43f,.155f,id,quality?2:0);return;}
 RNG rng(id);
 vec3 root=p+Y*(h-1.6f)+right*rng.range(-.68f,.68f);
 m.tube(p,root,.207f,.134f,{0xa59575,nature::bark},10);
 m.tube(root-Y*1.07f,root+Y*.23f,.18f,.128f,0x74803f,10);
 for(int j=0;j<20;j++){
  float t=(j%5)*.25f,angle=j*2.399963f+rng.range(-.16f,.16f);
  vec3 dir=forward(angle),side=out(dir);
  float span=rng.range(2.44f,3.54f);
  auto at=[&](float a){
   return root+span*(dir*a*(1-.5f*t)+Y*(a*(.68f+.88f*t)-a*a*(1.59f-.75f*t)));
  };
  vec3 tint=mix(rgb(0x243b20),rgb(0x819447),.17f+t*.73f)*rng.range(.82f,1.08f);
  for(int n=0;n<6;n++)m.bar(at(n/6.f),at((n+1)/6.f),.032f,.037f,Paint(tint*1.2f));
  int count=quality==3?24:15;
  for(float sign:{-1.f,1.f})for(int i=1;i<=count;i++){
   float a=(i-.45f)/count;
   vec3 base=at(a);
   float length=span*.197f*sqrt(sin(a*PI))*rng.range(.84f,1.16f);
   vec3 tip=base+length*(side*sign*.69f+dir*(.33f+.28f*a)-Y*rng.range(.51f,.98f));
   vec3 b=at(min(1.f,a+1.18f/count)),mid=mix(base,tip,.45f)+Y*length*.14f;
   Paint blade(tint*rng.range(.77f,1.17f),PLAIN,.034f);
   m.quad(base,b,mid+(b-base)*.63f,mid,blade);
   m.tri(mid,mid+(b-base)*.63f,tip,blade);
  }
 }
}
inline void build(Groups&groups,Key k,int quality){
 if(k!=Key{27,-11})return;
 elevation(groups,quality);
 auto&m=groups.get(origin);
 Paint line(0xfff7df),blue(0x275f97,parks::court),sea(0x567b68,parks::court);
 Paint gold(0xe5922b,parks::court),clay(0xcb503a,parks::court),wall(0xb8d8e5,PLASTER);
 // Leave the surveyed folded staircases open at all four corners.
 auto slab=[&](float l,float r,float a,float b){
  m.box(point((l+r)*.5f,-.15f,(a+b)*.5f),right,r-l,.27f,b-a,{0xabb7bb,CONCRETE});
 };
 slab(-42.77f,42.77f,-20.16f,20.16f);
 slab(-33.22f,39.41f,-23.8f,-20.16f);
 slab(-38.66f,39.41f,20.16f,23.8f);
 for(float s:{-1.f,1.f}){
  // Parking levels have long ventilation slots between concrete bands.
  for(float y:{-1.11f,-3.69f}){
   m.box(point(0,y-1.28f,23.52f*s),right,68.12f,1.26f,.416f,0x8299a2);
   m.box(point(0,y-1.28f,22.94f*s),right,68.12f,2.68f,.27f,0x242d34);
   for(int j=-7;j<=7;j++)
    m.box(point(j*4.74f,y,23.58f*s),right,.45f,2.61f,.41f,0xadbac3);
   m.box(point(42.32f*s,y-.49f,0),back,40.34f,2.68f,.44f,0x85969a);
  }
  m.box(point(0,-5.84f,23.35f*s),right,68.12f,3.8f,.42f,0x758289);
  m.box(point(s*42.32f,-5.84f,0),back,40.34f,3.8f,.44f,0x758289);
 }
 auto pad=[&](float x,float z,float w,float l,float y,Paint c){
  m.rect(point(x,y,z),right*w,-back*l,c);
 };
 auto arc=[&](float x,float z,float radius,float start,float sweep){
  vec3 last{};
  for(int j=0;j<=56;j++){
   float t=start+sweep*j/56.f;
   vec3 next=point(x,.043f,z)+(right*cos(t)+back*sin(t))*radius;
   if(j){vec3 a=next-last;m.rect((next+last)*.5f,unit(a)*(length(a)+.008f),-out(unit(a))*.06f,line);}
   last=next;
  }
 };
 pad(1,0,56,35.8f,-.006f,blue);
 for(float x:hoops){
  pad(x,0,15,28,0,sea);
  m.circle(point(x,.012f,0),right*1.82f,-back*1.82f,clay,64);
  arc(x,0,1.82f,0,2*PI);
  pad(x,0,15,.063f,.032f,line);
  for(float s:{-1.f,1.f}){
   m.circle(point(x,.009f,s*8.2f),right*1.81f,-back*1.81f,clay,64);
   pad(x,s*11.1f,4.9f,5.8f,.017f,gold);
   pad(x,s*14,15.05f,.06f,.031f,line);
   pad(x+s*7.5f,0,.062f,28,.031f,line);
   pad(x,s*8.2f,4.9f,.06f,.032f,line);
   for(float h:{-1.f,1.f})pad(x+h*2.45f,s*11.1f,.062f,5.8f,.031f,line);
   arc(x,s*8.2f,1.81f,PI,PI*s);
   arc(x,s*12.32f,6.75f,PI,PI*s);
   for(float h:{-1.f,1.f})pad(x+h*6.75f,s*13.16f,.062f,1.69f,.038f,line);
   goal(m,x,s,quality);
  }
 }
 for(float x:{-21.1f,-13.1f}){
  pad(x,0,6.1f,13.4f,.004f,gold);
  pad(x,0,6.1f,3.98f,.017f,clay);
  for(float s:{-1.f,1.f}){
   for(float z:{1.99f,5.94f,6.7f})pad(x,s*z,6.1f,.05f,.033f,line);
   for(float u:{2.58f,3.05f})pad(x+s*u,0,.051f,13.4f,.033f,line);
   pad(x,s*4.35f,.051f,4.7f,.033f,line);
  }
 }
 for(float side:{-1.f,1.f}){
  float bridge=side<0?-17.6f:34.5f;
  for(float s:{-1.f,1.f}){
   float end=s*42.7f,start=bridge+s*1.21f,x=(end+start)*.5f;
   m.box(point(x,.61f,side*23.65f),right,abs(end-start),1.27f,.248f,wall);
   m.box(point(x,1.268f,side*23.65f),right,abs(end-start),.086f,.32f,0xe3e6dc);
  }
  m.box(point(side*42.62f,.61f,0),back,40.31f,1.27f,.235f,wall);
  for(float x:benches){
   vec3 q=point(x,0,side*22.43f);
   m.rect(q+Y*.88f+back*(side*1.065f),right*(-side*.32f),Y*.24f,0xf5ebca);
   m.sign(q+Y*.88f+back*(side*1.053f),right*(-side),.301f,.13f,"彩虹邨",0x357675,.25f);
   if(quality&&side<0&&(x==-4||x==6||x==-21)){
    // Two-tone laundry draped over the backrest and front of the bench.
    for(int strip=0;strip<12;strip++){
     float u=(strip-5.5f)*.132f;
     Paint cloth(strip%4<2?0xf9eed5:x==6?0xd2806b:x==-4?0xecb3a5:0x5890ad);
     vec3 a=q+right*u+Y*.909f-back*.238f;
     vec3 b=q+right*u+Y*.513f-back*.035f;
     vec3 c=q+right*u+Y*.513f+back*.272f;
     vec3 d=q+right*u+Y*(.266f+.032f*sin(strip*1.49f))+back*.308f;
     for(auto pair:{std::pair{a,b},std::pair{b,c},std::pair{c,d}})
      m.rect((pair.first+pair.second)*.5f,right*.133f,pair.first-pair.second,cloth);
    }
   }
   for(float s:{-.81f,.81f})m.box(q+right*s+Y*.23f,right,.09f,.46f,.48f,0x324a53);
   for(int i=-2;i<=2;i++)m.box(q+back*(i*.105f)+Y*.467f,right,2.14f,.069f,.097f,0x407d86);
   for(float s:{-.82f,.82f})m.box(q+right*s+back*(side*.238f)+Y*.63f,right,.042f,.53f,.062f,0x254655);
   for(int i=0;i<3;i++)m.box(q+back*(side*.27f)+Y*(.604f+i*.108f),right,2.14f,.096f,.041f,0x598f9f);
  }
 }
 for(int j=-5;j<=4;j++){
  vec3 p=point(-1.6f+j*8.48f,0,-29.54f);
  p=db.floorPoint(p);
  royalPalm(m,p,14.83f+sin(j*3.71f)*.95f,quality,1250+j);
 }
 for(float x:lamps)for(float z:{-17.7f,0.f,17.7f}){
  vec3 p=point(x,0,z);
  m.tube(p,p+Y*5.8f,.079f,.044f,{0xe4e5e3,METAL});
  m.tube(p,p+Y*.24f,.187f,.131f,0xeee4d5);
  for(float s:{-1.f,1.f}){
   vec3 q=p+Y*5.8f+right*(s*.28f);
   m.bar(p+Y*5.39f,q,.055f,.054f,0x949696);
   m.tube(q,q+Y*.16f,.198f,.156f,{0xd7d8d0,METAL});
   m.circle(q-Y*.006f,right*.175f,back*.175f,{0xfff3dc,PLAIN,.62f});
  }
 }
}
// Use the game's idle clip for the weight shift. Solve a two-link arm in
// bind space so the hand catches the top of the bounce at full scale.
inline Cycle::Pose dribble(const Cycle&rig,float t,float height){
 const auto&cycle=rig.motion[Cycle::Idle];
 float f=fract(t*.16f)*cycle.size();int i=int(f);
 auto pose=cycle[i];
 for(int j=0;j<Cycle::Bones;j++)
  pose[j]+=(cycle[(i+1)%cycle.size()][j]-pose[j])*fract(f);
 const vec3 shoulder(.19435f,1.40493f,.01439f),elbow(.36360f,1.21064f,.01204f);
 const vec3 wrist(.50044f,1.08085f,.2057f),finger(.54947f,1.02577f,.29429f);
 auto basis=[](vec3 a,vec3 b){
  auto u=unit(a),n=unit(cross(u,b));return mat3(u,cross(n,u),n);
 };
 auto place=[](mat3 r,vec3 from,vec3 to){
  return mat4x3(r[0],r[1],r[2],to-r*from);
 };
 float lift=smoothstep(.33f,1.05f,height);
 vec3 a=pose[2]*vec4(shoulder,1),c(.316f,.982f+.221f*lift,.226f+.055f*lift);
 float l=distance(a,c),u=distance(shoulder,elbow),v=distance(elbow,wrist);
 float d=(u*u-v*v+l*l)/(2*l);
 vec3 axis=(c-a)/l,pole(.22f,-.43f,-1);
 vec3 b=a+axis*d+unit(pole-axis*dot(axis,pole))*sqrt(max(.00001f,u*u-d*d));
 pose[5]=place(basis(b-a,c-b)*transpose(basis(elbow-shoulder,wrist-elbow)),shoulder,a);
 pose[6]=place(basis(c-b,a-b)*transpose(basis(wrist-elbow,shoulder-elbow)),elbow,b);
 mat3 hand=basis(Z+Y*(lift*.31f-.39f),-X)*transpose(basis(finger-wrist,vec3(-.02868f,.0328f,.05989f)));
 pose[7]=pose[24]=place(hand,wrist,c);
 mat3 curl=mat3(rotate(mat4(1),.43f,X))*hand;
 pose[8]=pose[22]=place(curl,finger,c+hand*(finger-wrist));
 return pose;
}
inline void ball(Mesh&m,vec3 p,float spin,int quality){
 int steps=quality>=2?20:12;
 auto sphere=[&](float a,float b){
  return right*(cos(a)*cos(b))+back*(sin(a)*cos(b))+Y*sin(b);
 };
 for(int j=0;j<=steps/2;j++){
  float b=PI*(float(j)*2/steps-.5f);
  for(int i=0;i<=steps;i++){
   vec3 n=sphere(i*2*PI/steps,b);u32 k=m.v.size();
   m.vertex(p+n*.12f,n,{},0xd96928);
   if(i&&j){
    if(j!=steps/2)m.idx.insert(m.idx.end(),{k-steps-2,k-1,k});
    if(j!=1)m.idx.insert(m.idx.end(),{k-steps-2,k,k-steps-1});
   }
  }
 }
 for(int j=0;j<3;j++){
  vec3 u=j==0?right:back,v=j==2?right:Y,last;
  for(int i=0;i<=steps;i++){
   float a=i*2.f*PI/steps;
   vec3 q=p+mat3(rotate(mat4(1),spin,right))*(u*cos(a)+v*sin(a))*.121f;
   if(i)m.bar(last,q,.004f,.004f,0x382018);
   last=q;
  }
 }
}
inline void practice(Mesh&m,const Crowd&crowd,const Camera&c,float time,int quality){
 if(distance(c.eye,origin)>105.f||c.eye.y<level-.6f)return;
 auto shadow=[&](vec3 p,float w,float h){
  m.pane(p+Y*.037f,right*w,-back*h,{0x0b1216,SHADOW,1});
 };
 auto visible=[&](vec3 p){
  return distance(c.eye,p)>.75f&&c.intersects(p-vec3(.91f,.1f,.91f),p+vec3(.91f,2.1f,.91f));
 };
 vec3 p=point(1.11f,.039f,-7.12f);
 if(visible(p)){
  float u=fract(time/.866f);
  float h=.121f+3.68f*u*(1-u);
  vec3 d=unit(-back-right*.36f);
  const auto&rig=crowd.people[0];
  auto pose=dribble(rig,time,h);
  rig.draw(m,p,{out(d),Y,d},time*.153f,92342,false,quality?min(1,Crowd::level(distance(c.eye,p))):2,Cycle::Idle,0,false,&pose);
  auto center=p+out(d)*.321f+d*.37f;
  ball(m,center+Y*h,time*2.7f,quality);
  shadow(p,.84f,1.29f);shadow(center,.38f+h*.19f,.44f+h*.21f);
 }
 // Friends using the far court and neighbours on the sideline benches.
 for(int i=0;i<(quality?6:2);i++){
  vec3 q=point(i<2?-5.7f+i*.91f:i<4?12.4f+i*1.53f:-24.f+i*.18f,.038f,
               i<2?-17.4f+i*.37f:i<4?-4.f+i*1.19f:-2.f+i*.21f);
  if(!visible(q))continue;
  vec3 d=unit(right*(i%2?-1.f:1.f)+back*.38f);
  crowd.idle(m,q,d,distance(q,c.eye)*.72f,time,28042+i,i>1);
  shadow(q,.85f,1.05f);
 }
 if(!quality)return;
 for(int i:{0,2,5,7}){
  vec3 q=point(benches[i]-.33f,.027f,-22.43f);
  if(!visible(q))continue;
  crowd.people[i%2].draw(m,q,{-right,Y,back},time*.17f+i*.11f,1042+i,i%2,
                          Crowd::level(distance(c.eye,q)*.68f),i==5?Cycle::Browse:Cycle::Seat);
 }
}
}
