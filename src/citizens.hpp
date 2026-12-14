#pragma once
#include "metro.hpp"
#include "citizen_stride.hpp"

// Indexed bind geometry, two weights per vertex. Motion is sampled once per
// joint, not once per triangle. The pack layout is shared with tools/citizens.py.
struct Cycle {
 enum Part {Body,Tail,Bun,Fringe,Specs,Pack,Tote,Phone,Umbrella,Collar,Lap,Jacket,Bob,Tie,Short,Long,Crop,Scalp,Parts};
 enum Clip {Walk,Carry,Read,Rain,Idle,Wait,Seat,Browse,Hold,Grip,GripPhone,Clips};
 enum Color {Fixed,Skin,Hair,Top,Pants,Shoes,Trim,Bag,Strap,Cover,Rim,Outer,Lining,Eye,Colors};
 // These material IDs are shared with data/shaders/citizens.glsl.
 // The boot trim and upper share vertices along their welt.
 enum Finish : u32 {Cloth=140,Twill,Flesh,Locks,Leather,Canopy,Hardware,Cornea};
 static constexpr u32 finish[Colors]={Hardware,Flesh,Locks,Cloth,Twill,Leather,Leather,
                                      Leather,Leather,Canopy,Hardware,Cloth,Cloth,Cornea};
 static constexpr int Bones=25;
 struct Sample {vec3 p,n,c;u8 slot,a,b;float w;vec4 shape{};};
 struct Piece {vector<Sample> samples;vector<u16> indices;};
 using Pose=array<mat4x3,Bones>;
 array<vector<Pose>,Clips> motion;
 vector<Pose> service;
 array<array<Piece,Parts>,3> mesh;
 array<array<anatomy::Sole,2>,3> soles;
 int frames=0; // also checked by the interior renderer
 // Analytic rest-space shape keys. Keep the nose, cheeks and jaw
 // independent of body build. Eyelids use a separate short-lived key.
 static vec4 sculpt(vec3 p,bool female){
  float x=abs(p.x),y=p.y-(female?1.553f:1.657f);
  float mask=smoothstep(.058f,.112f,p.z);
  float chin=exp(-sq((y+.103f)/.041f))*mask;
  float cheek=exp(-sq((y+.046f)/.034f))*mask;
  float nose=exp(-sq((y+.038f)/.024f)-sq(x/.018f))*mask;
  float lid=mask*exp(-sq(sq((x-.032f)/.018f))-sq((y+.001f)/.012f));
  return {p.x*(.155f*chin+.098f*cheek),-.010f*chin,.0077f*nose,-(y+.0014f)*lid};
 }
 void load(Reader&reader,bool female){
  for(auto&clip:motion){
   int count=reader.get<u16>();
   if(count<2||count>64)throw std::runtime_error("Invalid citizen clip");
   clip.resize(count);
   for(auto&pose:clip)for(auto&joint:pose)
    for(int row=0;row<3;row++)for(int col=0;col<4;col++)
     joint[col][row]=reader.get<int16_t>()*(1.f/8192);
  }
  for(auto&lod:mesh)for(auto&part:lod){
   part.samples.resize(reader.get<u16>());
   part.indices.resize(size_t(reader.get<u16>())*3);
   for(auto&v:part.samples){
    for(int i=0;i<3;i++)v.p[i]=reader.get<int16_t>()*(1.f/16384);
    for(int i=0;i<3;i++)v.n[i]=reader.get<int8_t>()*(1.f/127);
    for(int i=0;i<3;i++)v.c[i]=reader.get<u8>();
    v.slot=reader.get<u8>();v.a=reader.get<u8>();v.b=reader.get<u8>();v.w=reader.get<u8>()*(1.f/255);
    if(v.slot==Skin&&v.a==4)v.shape=sculpt(v.p,female);
    if(v.slot>=Colors||v.a>=Bones||v.b>=Bones)throw std::runtime_error("Invalid citizen weight");
   }
   if(!part.indices.empty())reader.bytes(part.indices.data(),part.indices.size()*2);
   for(u16 index:part.indices)if(index>=part.samples.size())throw std::runtime_error("Invalid citizen vertex");
  }
  for(int lod=0;lod<3;lod++)for(int k:{0,1})
   soles[lod][k].fit(mesh[lod][Body].samples,k?18:11);
  frames=int(motion[Walk].size());
 }
 struct Look {
  array<vec3,Colors> color;
  float height,width,depth,head,tilt,blink;
  vec3 shape;
  bool mirror,tie,shortSleeves,pack,collar,glasses,jacket;
  int hair;
  Look(u32 id,bool female){
   RNG rng(id+1983u);
   static constexpr u32 shirts[]={0xf4f1e7,0x293340,0xf3f2ef,0x202128,0x304353,0x41494e,
    0x7d8f8e,0x376168,0x8c4d48,0x94b0cb,0x475f80,0x44503c,0x212b39,0xeee7d6,
    0x9a958e,0x464550,0x6b4357,0x42658e,0xc1b099,0xbd7758,0xc6d8e6,0x7d849b};
   static constexpr u32 trousers[]={0x303d50,0x1e2228,0x2a2a2e,0x415572,0x414751,0x1c2226,
    0x364355,0x2c303a,0x51555c,0x7a7064,0xa09279,0x433d3b,0x242627};
   static constexpr u32 hairColors[]={0x242123,0x211d1e,0x211e1b,0x302725,0x1f1e22,
    0x322921,0x241e1b,0x4c372c,0x422c23,0x54433a,0x696460};
   static constexpr u32 bags[]={0x25282c,0x333139,0x262d3b,0x392c26,0x82745f,0x904635,0x4b554b};
   static constexpr u32 umbrellas[]={0x343d50,0x283333,0x813749,0x126b6f,0x3e456e,0x642e3e,0x18202c,0xd1c7b4};
   static constexpr u32 shoes[]={0x272429,0x312c29,0x302a29,0x49484a,0xedece4,0xc7c8c8};
   height=rng.range(.927f,1.046f);
   width=rng.range(.91f,1.115f);
   depth=rng.range(.94f,1.09f);
   head=rng.range(.94f,1.075f);
   color[Fixed]=vec3(1);
   float shade=rng.range(.79f,1.078f);
   if(rng.yes(.104f))shade=rng.range(.54f,.79f);
   color[Skin]={shade,shade*rng.range(.955f,1.046f),shade*rng.range(.91f,1.044f)};
   color[Hair]=rgb(rng.pick(hairColors));color[Top]=rgb(rng.pick(shirts));color[Pants]=rgb(rng.pick(trousers));
   color[Shoes]=rgb(rng.pick(shoes));color[Trim]=rng.yes(.55f)?vec3(.75f):vec3(.133f);
   color[Bag]=rgb(rng.pick(bags));color[Strap]=color[Bag]*.67f;
   color[Cover]=rgb(rng.pick(umbrellas));color[Rim]=rng.yes(.74f)?rgb(0x302b2a):rgb(0x967964);
#ifdef HARBOUR_FILM_MASTER
   // The short's street palette reserves warm reds for signs and vehicles.
   if(color[Cover].r>color[Cover].b*1.14f)color[Cover]=rgb(0x273b4a);
#endif
   color[Outer]=rgb(rng.pick(shirts));color[Lining]=color[Outer]*.68f;
   pack=rng.yes(.29f);collar=!female&&rng.yes(.48f);glasses=rng.yes(.352f);
   hair=female?(rng.yes(.4f)?Tail:rng.yes(.5f)?Bun:Bob):(rng.yes(.52f)?Fringe:Crop);
   jacket=rng.yes(female?.44f:.29f);
   color[Eye]=vec3(1);
   mirror=rng.yes(.5f);tie=rng.yes(.36f);
   shape={rng.range(-1,1),rng.range(-1,1),rng.range(-1,1)};
   tilt=rng.range(-.096f,.096f);blink=rng.f();
   shortSleeves=!jacket&&rng.yes(.62f);
   if(jacket){
    color[female?Top:Outer]=rng.yes(.74f)?rgb(0xeeeae4):rgb(0xb4c3ce);
    color[Lining]=color[female?Outer:Top]*.73f;
   }
  }
 };
 static Pose sample(const vector<Pose>&cycle,float t){
  float phase=fract(t)*float(cycle.size());
  int index=min(int(phase),int(cycle.size())-1);
  const Pose&a=cycle[index],&b=cycle[(index+1)%cycle.size()];
  Pose pose;
  float s=phase-index;
  for(int j=0;j<Bones;j++)pose[j]=a[j]+(b[j]-a[j])*s;
  return pose;
 }
 static mat4x3 headPose(mat4x3 head,const Look&look,bool female,bool phone=false){
  vec3 pivot(0,female?1.553f:1.657f,female?.04f:.05f);
  vec3 fix=head*vec4(pivot,1);
  vec3 across=head[0],forward=head[2];
  float turn=phone?0.f:look.tilt;
  head[0]=(across*cos(turn)-forward*sin(turn))*look.head;
  head[2]=(across*sin(turn)+forward*cos(turn))*(2.f-look.head);
  head[3]+=fix-head*vec4(pivot,1);
  return head;
 }
 void draw(Mesh&m,vec3 p,const mat3&axes,float t,u32 id,bool female,int lod,Clip clip,float seatRise=0,
           bool working=false,const Pose*custom=nullptr,u32 shirt=0xd34f32,
           const anatomy::Ground*pavement=nullptr,float weight=1.f,
           const anatomy::CanopySpace*space=nullptr)const{
  Look look(id,female);
  if(working){
   look.color[Top]=rgb(0x19191b);look.color[Pants]=rgb(0x262428);
   look.color[Hair]=rgb(0x241d19);look.color[Outer]=rgb(0x211c1a);
   look.pack=look.jacket=look.tie=look.collar=false;look.shortSleeves=true;
   look.height=female?1.017f:.986f;look.width=female?.99f:1.04f;
  }
  bool seat=clip==Seat||clip==Browse||clip==Hold;
  bool grip=clip==Grip||clip==GripPhone;
  bool phone=clip==Read||clip==Wait||clip==Browse||clip==GripPhone;
  const auto&cycle=working&&!service.empty()?service:motion[clip];
  Pose pose=custom?*custom:sample(cycle,t);
  if(custom){
   // World-scale poses keep hands aligned with the ball or register.
   look.width=look.height=look.depth=1.f;
   look.pack=look.jacket=look.tie=look.collar=look.mirror=false;
   look.shortSleeves=true;look.color[Top]=rgb(shirt);look.color[Pants]=rgb(0x263344);
  }
  if(clip==Rain)anatomy::shelter(pose,female,t,id);
  pose[4]=headPose(pose[4],look,female,phone);
  float blink=clip<Idle?0.f:1.f-smoothstep(.003f,.025f,abs(fract(t*2+look.blink)-.5f));
  mat3 scale=axes;
  // The grip poses lock onto an upright in carriage coordinates. The
  // caller chooses handedness, and height varies along the pole.
  if(!grip){
   if(look.mirror)scale[0]*=-1.f;
   scale[0]*=look.width;scale[2]*=look.depth;
  }
  float h=look.height;
  scale[1]*=h;
  if(clip<Idle){
   // Body depth changes the length of the shoes, never the length of the
   // stride. Taper the correction from the ankle up to the hip.
   float hip=female?.856f:.935f;
   for(int foot:{11,18}){
    float delta=pose[foot][3].z*(1.f/look.depth-1.f);
    pose[foot][3].z+=delta;
    float slope=delta/(hip-.072f);
    for(int joint=foot-2;joint<foot;joint++){
     pose[joint][1].z-=slope;
     pose[joint][3].z+=slope*hip;
    }
   }
  }else if(seat){
   // Scale from the seat pan. Keep the shoes on the floor.
   float rise=.45f*(1-h)+seatRise;
   p+=axes[1]*rise;
   float adjust=(.011f-rise)/h,knee=female?.466f:.507f;
   for(int shin:{10,17}){
    pose[shin+1][3].y+=adjust;
    pose[shin][1].y-=adjust/(knee-.072f);
    pose[shin][3].y+=knee*adjust/(knee-.072f);
   }
  }
  anatomy::Contact contacts[2];
  bool planted=pavement&&weight>.001f&&clip<Idle;
  if(planted)anatomy::plant(pose,soles[lod],female,scale,p,*pavement,weight,contacts);
  Pose world;
  for(int j=0;j<Bones;j++)world[j]=scale*pose[j];
  anatomy::Umbrella canopy;
  if(clip==Rain&&space)canopy.fit(world[20],p,scale,max(look.width,look.depth),*space);
  // Three rest-space coordinates survive skinning without another vertex
  // attribute. The unused emission channel stores z centred in a 2 m
  // interval. Its index identifies the cut and fabric.
  u32 thread=hash32(id);
  u32 style=working||custom?15u:look.jacket?12u+thread%3u:(thread>>8)%12u;
  float bias=1.f+2.f*float(style+(female?16u:0u));
  if(clip==Rain){
   float shade=smoothstep(.22f,.81f,canopy.open);
   look.color[Skin]*=1.f-.09f*shade;look.color[Hair]*=1.f-.12f*shade;
   look.color[Top]*=1.f-.061f*shade;look.color[Outer]*=1.f-.058f*shade;
  }
  auto part=[&](int section){
   auto&piece=mesh[lod][section];
   u32 base=u32(m.v.size());
   for(auto&v:piece.samples){
    const auto&first=world[v.a];
    vec3 pos=v.p,localNormal=v.n;
    if(section==Umbrella&&canopy.open<1.f)canopy.shape(pos,localNormal);
    if(v.a==4){
     if(v.slot==Skin){
      pos+=look.shape*vec3(v.shape);
      pos.y+=blink*v.shape.w;
      pos.z+=blink*abs(v.shape.w)*.48f;
     }else if(v.slot==Eye){
      // Rotate the gaze down to the screen, keeping the eye inside its lid.
      float y=pos.y-(female?1.553f:1.657f),z=pos.z-(female?.118f:.131f);
      if(phone){pos.y-=.036f*y+.266f*z;pos.z+=.266f*y-.036f*z;}
      pos.z-=.012f*blink;
     }
    }
    vec3 q=first*vec4(pos,1),n=mat3(first)*localNormal;
    if(v.w>0){
     const auto&second=world[v.b];
     q+=(second*vec4(pos,1)-q)*v.w;
     n+=(mat3(second)*localNormal-n)*v.w;
    }
    // Match Vertex packing directly. Avoid six rounded GLM conversions
    // and material construction in the inner loop.
    auto bytes=[](vec3 x){return u32(x.r)|(u32(x.g)<<8)|(u32(x.b)<<16);};
    u32 normal=bytes(unit(n,Y)*127.f+128.5f)^0x808080u;
    u32 tint=bytes(min(v.c*look.color[v.slot],vec3(255))+.5f)|(finish[v.slot]<<24);
    m.v.push_back({p+q,vec2(v.p),normal,tint,v.p.z-bias});
   }
   auto start=m.idx.size();
   m.idx.resize(start+piece.indices.size());
   for(size_t i=0;i<piece.indices.size();i++)m.idx[start+i]=base+piece.indices[i];
  };
  part(Body);
  if(look.shortSleeves)part(Short);else if(!female)part(Long);
  if(female&&look.hair!=Bob)part(Scalp);
  part(look.hair);
  if(look.glasses)part(Specs);
  if(look.collar&&!look.jacket){part(Collar);if(look.tie)part(Tie);}
  if(look.jacket)part(Jacket);
  if(look.pack&&!seat&&clip!=Carry)part(Pack);
  if(clip==Carry)part(Tote);
  if(clip==Rain)part(Umbrella);
  if(phone)part(Phone);
  if(clip==Hold)part(Lap);
  if(working&&!service.empty())implements(m,p,world);
  if(planted)for(auto&shoe:contacts)shoe.shade(m);
 }
 // Accessory bones 19 and 21 carry the cup and tilting milk pitcher.
 // Use the same signed transform when a character is left-handed.
 static void implements(Mesh&m,vec3 p,const Pose&world){
  auto axis=[&](int joint,int k){return unit(world[joint][k]);};
  const Paint china(0xe4ddca,77,.26f),steel(0xb7b5b1,71,.24f),ink(0x28272a,77,.26f);
  vec3 cup=p+world[19][3],up=axis(19,1),c=axis(19,0);
  vec3 jug=p+world[21][3],u=axis(21,1),r=axis(21,0);
  m.tube(cup-up*.044f,cup+up*.032f,.033f,.055f,china,16,true);
  m.tube(cup+up*.032f,cup+up*.033f,.05f,.05f,0x844321,16,true);
  m.tube(cup+up*.033f,cup+up*.034f,.028f,.026f,0xdbbc8b,14,true);
  m.tube(jug-u*.065f,jug+u*.068f,.063f,.051f,ink,18,true);
  m.tube(jug+u*.067f,jug+u*.072f,.053f,.053f,steel,18,true);
  m.tube(jug+u*.072f,jug+u*.073f,.048f,.047f,0xe5ddd4,18,true);
  auto handle=[&](vec3 center,vec3 side,vec3 top,float h,Paint mat){
   vec3 a=center+side*.045f,b=center+side*.09f;
   m.rod(a-top*h,b-top*h,.006f,mat,6);m.rod(b-top*h,b+top*h,.006f,mat,6);
   m.rod(b+top*h,a+top*h,.006f,mat,6);
  };
  handle(cup,c,up,.023f,china);handle(jug,-r,u,.039f,steel);
  vec3 tip=jug+r*.067f+u*.081f;
  m.tube(jug+r*.034f+u*.055f,tip,.021f,.008f,steel,9,true);
  if(dot(u,up)<.658f){
   vec3 base=tip-up*dot(tip-cup-up*.034f,up);
   if(dist(base,cup)<.05f)m.tube(tip,base,.0044f,.0028f,0xe9e0ca,6,true);
  }
 }
};

struct Crowd {
 Cycle people[2];
 void load(){
  string bytes=slurp("data/citizens.hk");
  string data(2*1024*1024,'\0');
  int size=stbi_zlib_decode_buffer(data.data(),int(data.size()),bytes.data(),int(bytes.size()));
  if(size<=0)throw std::runtime_error("Corrupt citizen pack");
  data.resize(size);
  Reader reader(data);
  if(reader.get<u32>()!=0x315a5443u)throw std::runtime_error("Unknown citizen pack");
  for(int i=0;i<2;i++)people[i].load(reader,i==1);
  if(reader.more())throw std::runtime_error("Unexpected citizen data");
  auto extra=slurp("data/baristas.hk");
  Reader motions(extra);
  if(extra.size()!=48004||motions.get<u32>()!=0x31305242u)throw std::runtime_error("Invalid service motion");
  for(auto&rig:people){
   rig.service.resize(40);
   for(auto&pose:rig.service)for(auto&joint:pose)
    for(int row=0;row<3;row++)for(int col=0;col<4;col++)
     joint[col][row]=motions.get<int16_t>()*(1.f/8192);
  }
 }
 static int level(float distance){return distance<4.8f?0:distance<13.f?1:2;}
 struct Outfit {
  bool female=false;
  Cycle::Clip clip=Cycle::Walk;
  Outfit()=default;
  Outfit(u32 id,bool wet){
   RNG rng(id+719);
   female=rng.yes(.5f);
   int kind=rng.i(10);
   clip=wet&&rng.yes(.72f)?Cycle::Rain:kind<2?Cycle::Carry:kind<4?Cycle::Read:Cycle::Walk;
  }
 };
 void walker(Mesh&m,vec3 p,vec3 d,float distance,float t,u32 id,bool wet,
             const anatomy::Ground*pavement=nullptr)const{
  walker(m,p,d,distance,t,id,Outfit(id,wet),pavement,nullptr);
 }
 void walker(Mesh&m,vec3 p,vec3 d,float distance,float t,u32 id,Outfit outfit,
             const anatomy::Ground*pavement,const anatomy::CanopySpace*space)const{
  bool female=outfit.female;
  if(pavement)d=unit(horiz(d),Z);
  float support=pavement?1.f-smoothstep(8.81f,12.71f,distance):0.f;
  people[female].draw(m,p,{out(d),Y,d},2*t,id,female,level(distance),outfit.clip,0,false,nullptr,0,pavement,support,space);
 }
 void idle(Mesh&m,vec3 p,vec3 d,float distance,float seconds,u32 id,bool allowPhone=true)const{
  RNG rng(id+719);
  bool female=rng.yes(.5f);
  float rate=rng.range(.113f,.171f),phase=seconds*rate+rng.f();
  people[female].draw(m,p,{out(d),Y,d},phase,id,female,level(distance),allowPhone&&rng.yes(.51f)?Cycle::Wait:Cycle::Idle);
 }
 // Optional waiting commuters. The track is behind the screen wall, so the
 // same inward normal as Metro::wall keeps people off the tactile strip.
 int platform(Mesh&m,const Metro&station,const Camera&cam,float seconds,
              vector<vec3>&occupied,int budget=3)const{
  if(budget<=0||dist(cam.eye,station.s.platform)>160)return 0;
  int placed=0;
  for(auto screen:station.walls){
   if(screen->sub!=1)continue;
   vec3 a=screen->p[0],b=screen->p[1],axis=unit(horiz(a-b)),inward=out(axis);
   if(abs(a.y-cam.eye.y)>2.8f||dist(foot(cam.eye,a,b),cam.eye)>23)continue;
   float len=dist(a,b);
   u32 key=hash32(u32(station.id)+17u)^hash32(screen->id)^hash32(u32((a.x+40000)*8))^hash32(u32((a.z+40000)*16));
   RNG row(key);
   for(float at=row.range(1.7f,6.f);at<len-1.1f;at+=row.range(8.5f,14.f)){
    u32 id=row.next();
    RNG rng(id);
    vec3 p=a-axis*at+inward*rng.range(1.49f,1.93f);
    float d=distance(cam.eye,p);
    if(d>21||dist(cam.eye,p)<.96f||dot(p-cam.eye,cam.dir)<-.54f)continue;
    if(!cam.intersects(p-vec3(.46f,.1f,.46f),p+vec3(.46f,1.96f,.46f)))continue;
    bool ok=false;
    for(auto f:station.floors){
     if(abs(p.y-f->p.front().y)>.16f||!contains(*f,p))continue;
     if(!contains(*f,p+axis*.34f)||!contains(*f,p-axis*.34f)||
        !contains(*f,p+inward*.4f)||!contains(*f,p-inward*.4f))continue;
     p.y=f->p.front().y+.011f;ok=true;break;
    }
    if(!ok)continue;
    for(auto q:occupied)if(dist(p,q)<1.02f)ok=false;
    for(auto q:station.columns)if(distance(p,q)<1.17f)ok=false;
    for(auto f:station.ramps)if(distance(p,foot(p,f->p[0],f->p[1]))<f->a*.5f+.72f)ok=false;
    for(auto f:station.walls)if(distance(p,foot(p,f->p[0],f->p[1]))<.66f)ok=false;
    if(!ok)continue;
    // Give gates, kiosks, ticket machines and lift entrances space.
    for(const auto&f:station.data)if((f.k==10||f.k==11)&&distance(p,f.p.front())<1.78f)ok=false;
    if(!ok)continue;
    vec3 facing=unit(-inward+axis*rng.range(-.68f,.68f));
    idle(m,p,facing,d,seconds,id);
    m.pane(p+Y*.006f,axis*.75f,inward*.85f,{0x0b1216,SHADOW,1});
    occupied.push_back(p);
    if(++placed==budget)return placed;
   }
  }
  return placed;
 }
 // The frame is coaches::Pose::matrix. Local +X is right, -Z is travel.
 // Reserve the middle of every bay for the player, even before X is pressed.
 int passengers(Mesh&m,const mat4&frame,const Camera&cam,float seconds,u32 carId,
                int quality=2,int budget=16,int grade=2)const{
  if(grade<=0||budget<=0)return 0;
  vec3 center(frame[3]),right(frame[0]),up(frame[1]),axis=-vec3(frame[2]);
  float range=quality==0?11.f:quality==1?17.f:23.f;
  if(len2(cam.eye-center)>sq(range+9.f))return 0;
  struct Rider{vec3 p,f;float d;u32 id;bool stands;float hand;};
  array<Rider,16> riders;
  int count=0;
  for(int bay=0;bay<8;bay++){
   float z=4.32f*(bay/2-1.5f),side=bay%2?1.f:-1.f;
   RNG random(hash32(carId)^hash32(bay+145));
   float first=random.yes(.5f)?1.f:-1.f;
   int size=random.yes(.51f)?2:1;
   bool standing=random.yes(.24f);
   for(int i=0;i<size;i++){
    bool stands=standing&&i==0;
    float offset=stands?.475f:random.range(.594f,.842f);
    u32 id=random.next();
    vec3 p=center+axis*(z+(i?-first:first)*offset)+right*(side*(stands?.72f:1.199f));
    vec3 dp=cam.eye-p;
    float lateral=side*dot(dp,right),along=abs(dot(dp,unit(axis)));
    // Suppress a passenger if the player walks into their legs or body.
    if(along<(stands?.772f:.428f)&&lateral>-(stands?.542f:.771f)&&lateral<.47f)continue;
    float d=length(dp);
    if(d>range||dot(p+up*.9f-cam.eye,cam.dir)<-1.15f)continue;
    vec3 extent=abs(up)+abs(right)*.66f+abs(axis)*(stands?.57f:.38f);
    if(!cam.intersects(p+up*.91f-extent,p+up*.91f+extent))continue;
    vec3 facing=stands?-side*right*.52f-axis*(first*.8541663f):-side*right;
    riders[count++]={p,facing,d,id,stands,first*side};
   }
  }
  std::sort(riders.begin(),riders.begin()+count,[](auto&a,auto&b){return a.d==b.d?a.id<b.id:a.d<b.d;});
  count=min(count,budget);
  for(int i=0;i<count;i++){
   auto&r=riders[i];
   RNG rng(r.id+719);
   bool female=rng.yes(.5f),phone=rng.yes(.56f);
   bool grip=r.stands&&grade==2;
   auto clip=grip?(phone?Cycle::GripPhone:Cycle::Grip):
             r.stands?(phone?Cycle::Wait:Cycle::Idle):
             phone?Cycle::Browse:rng.yes(.41f)?Cycle::Hold:Cycle::Seat;
   // Riders in adjacent bays rarely span enough pixels to justify
   // full facial detail. Reserve the close mesh for the nearest seats.
   int lod=level(r.d*(quality==0?3.1f:quality==1?1.95f:1.43f));
   float rate=rng.range(.117f,.164f),phase=seconds*rate+rng.f();
   vec3 side=cross(r.f,up);
   if(grip)side*=r.hand;
   float rise=grade==2?0.f:.042f;
   vec3 p=r.p+up*(r.stands?.011f:0.f);
   people[female].draw(m,p,{side,up,r.f},phase,r.id,female,lod,clip,rise);
   if(lod<2){
    m.pane(r.p+up*.017f+r.f*(r.stands?.02f:.46f),side*.67f,r.f*.71f,{0x0b1216,SHADOW,1});
    if(!r.stands)m.pane(p+up*(.466f+rise),side*.73f,r.f*.46f,{0x101419,SHADOW,1});
   }
  }
  return count;
 }
};
