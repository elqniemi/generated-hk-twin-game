// The same texture array serves the desktop and phone paths. The two
// normal components and roughness live in a second array on Balanced+.
uniform sampler2DArray surfaces;
#ifndef TRAIL_LITE
uniform sampler2DArray details;
#endif

vec3 trailScan(vec2 uv,float layer){
 return textureGrad(surfaces,vec3(uv,layer),.79*dFdx(uv),.79*dFdy(uv)).rgb;
}
#ifndef TRAIL_LITE
// Fallen leaves settle on the horizontal faces and collect in pockets
// along the margins. Coordinates are in metres, independent of resolution.
void trailLitter(vec2 q,float edge,float dist,inout vec3 colour){
 if(quality<2||dist>19.)return;
 float footprint=length(fwidth(q));
 vec2 p=q*4.34;
 vec2 cell=floor(p);
 float h=hash(cell+74.1);
 if(h>.094+.39*edge)return;
 float spin=hash(cell+93.);
 vec2 direction=vec2(cos(6.283*spin),sin(6.283*spin));
 vec2 c=fract(p)-.5-.29*(vec2(hash(cell+36.),hash(cell-16.))-.5);
 float size=.106+.211*hash(cell-54.);
 vec2 leaf=vec2(dot(c,direction),dot(c,vec2(direction.y,-direction.x)))/size;
 float bend=leaf.x*leaf.x;
 leaf.y+=.16*bend-.028;
 float signedEdge=max(abs(leaf.x)-1.,abs(leaf.y)-(.24+.12*spin)*(1.-bend));
 float aa=max(.02,.53*footprint*4.34/size);
 float cover=1.-smoothstep(-aa,aa,signedEdge);
 float contact=1.-smoothstep(-aa,.13+aa,signedEdge);
 float spine=1.-smoothstep(.0,.027+aa,abs(leaf.y));
 float weight=(1.-smoothstep(8.,19.,dist))*(1.-smoothstep(.31,.85,aa));
 vec3 pigment=mix(vec3(.267,.139,.043),vec3(.725,.494,.19),hash(cell+5.25));
 pigment*=.891+.203*leaf.y+.132*spine+.226*hash(cell-3.1);
 colour=mix(colour*(1.-.39*contact*weight),pigment*(1.-.23*wet),cover*weight);
}
#endif

// A scan across the rockier shoulders and a second one on the compacted
// bed. Break their periods in world space so the soil doesn't rotate or
// start again at a sharp bend. The gravel weight also drives the normals.
vec3 trailBed(vec2 q,float extent,float surveyed,float rangeToEye,
              inout vec3 n,inout float rough){
 mat2 twist=mat2(.8,-.6,.6,.8);
 vec2 rock=q*.514,earth=twist*(q*.638);
 float patchiness=.59*noise(q*.431)+.41*noise(earth*2.7);
 float gravel=smoothstep(.22,.83,.91*patchiness+.27*extent+.256*surveyed);
 vec3 stone=trailScan(rock,21.);
 vec3 clay=trailScan(earth,22.);
 vec3 bed=mix(clay*vec3(1.039,1.052,1.064),stone*vec3(.923,.901,.851),gravel);
#ifndef TRAIL_LITE
 if(rangeToEye<46.){
  vec3 stoneMap=texture(details,vec3(rock,21.)).rgb;
  vec3 clayMap=texture(details,vec3(earth,22.)).rgb;
  // Source normals use +V upwards. Textures are loaded top down.
  vec2 slope=mix(transpose(twist)*((clayMap.xy-.5)*vec2(1.39,-1.39)),
                 (stoneMap.xy-.5)*vec2(1.58,-1.58),gravel);
  float nearWeight=1.-smoothstep(22.,46.,rangeToEye);
  n=normalize(n+vec3(slope.x,0.,slope.y)*nearWeight);
  float pocket=smoothstep(.42,.79,.78*patchiness+.53*(.65-bed.g));
  rough=mix(.92,mix(clayMap.b,stoneMap.b,gravel)*.62+.31,nearWeight)
        -wet*(.21+.32*pocket);
  bed*=1.-wet*.17*pocket;
  if(quality>=2&&rangeToEye<15.){
   // A narrow band of fine grains, without introducing subpixel hash noise.
   vec2 grit=mat2(.6,.8,-.8,.6)*q*1.94;
   float fine=trailScan(grit,21.).g;
   float base=textureGrad(surfaces,vec3(grit,21.),dFdx(grit)*4.6,dFdy(grit)*4.6).g;
   bed*=1.+clamp((fine-base)*.77,-.17,.155)*(1.-smoothstep(7.,15.,rangeToEye));
  }
 }
#endif
 return bed*(.882+.205*patchiness);
}

float trailGroove(float distanceToCentre,float radius,float pixel){
 float p=max(.00042,.54*pixel);
 return (1.-smoothstep(max(0.,radius-p),radius+p,abs(distanceToCentre)))*min(1.,radius/p);
}

// 90/91 are exposed hillside treads and risers, 92/93 are cut urban
// stairs. 94..102 cover other paths. 103/104 are stone steps. Tread v=0 is the
// nosing. On a riser it is the upper lip, with negative v below it.
// On a path u is in half-widths and v is running distance in metres.
void walkingSurface(int kind,vec2 st,vec3 p,float width,float rangeToEye,
                    float rain,inout vec3 n,inout vec3 a,inout float rough,out float shine){
 bool cutStone=kind>=103;
 bool stair=kind<=93||cutStone,vertical=kind==91||kind==93||kind==104,hill=kind<=91||cutStone;
 bool asphalt=kind==94,slab=kind==95,blocks=(kind>=96&&kind<=98)||kind==102;
 float outside=stair?(hill&&width>0.?1.-min(st.x,width-st.x)/.29:0.):abs(st.x);
 vec2 q=p.xz;
 shine=0.;
 if(kind==99||kind==100){
  a=trailBed(q,abs(st.x),kind==99?-1.:1.,rangeToEye,n,rough)*(1.-.24*rain);
  shine=.09*rain;
  return;
 }
 // Blend grit, weathering and mineral staining at unrelated frequencies.
 // The stone projection is independent of tread length and instance size.
 vec3 side=vertical?normalize(vec3(n.z,0.,-n.x)):vec3(1.,0.,0.);
 vec2 pos=vertical?vec2(dot(p,side),-p.y):q;
 vec2 space=mat2(.8,.6,-.6,.8)*pos;
 float age=.61*noise(q*.75)+.39*noise(space*3.67);
 float damp=smoothstep(.39,.89,.73*age+.38*outside+.23*noise(space*6.28));
 float margin=smoothstep(.48,.98,outside+.49*(age-.58));
 float layer=asphalt?11.:kind==96?18.:kind==97?24.:kind==98?25.:kind==102?17.:23.;
 vec2 scan=pos*(asphalt?.384:blocks?.546:stair?.965:.657);
 if(kind==102)scan=vec2(st.x*max(.01,width),st.y)/1.8;
 vec3 mineral=trailScan(scan,layer);
 float density=dot(mineral,vec3(.318,.543,.139));
 vec3 base=a;
 if(blocks){
  base=mineral*(kind==97?1.19:kind==98?.989:1.027);
 }else if(asphalt){
  base=mineral*vec3(.883,.921,.928);
 }else{
  float aggregate=1.56*(density-.459);
  base*=(hill?.749:.795)+aggregate;
  base+=.34*(mineral-density);
  // Fine transverse broom marks survive only while wider than a pixel.
  if(!vertical){
   float pixel=fwidth(st.y);
   float broom=sin((st.y+.004*noise(space*5.2))*818.);
   base*=1.+.039*broom*(1.-smoothstep(.0018,.0048,pixel))*(slab?1.:.52);
  }
 }
 if(kind==101){
  float panel=floor(st.y/.163);
  float seam=trailGroove((fract(st.y/.163+.5)-.5)*.163,.004,fwidth(st.y));
  float grain=noise(vec2(st.x*max(.4,width)*2.8+panel*1.16,st.y*78.));
  base=mix(vec3(.335,.231,.161),vec3(.59,.451,.328),grain)*(.89+.2*hash(vec2(panel,7.)));
  base*=1.-.63*seam;
 }
 float wear=0.,separation=0.,bevel=0.;
 if(stair&&!vertical){
  float px=fwidth(st.y);
  float chip=.011*(noise(q*24.)-.47)+.008*(density-.49);
  float y=st.y+chip;
  wear=(1.-smoothstep(.019,.12,y))*(1.-.66*margin);
  // Slightly rounded arris catches light before the recessed nonslip cuts.
  bevel=trailGroove(y-.004,.005,px);
  float pitch=hill?.014:.011;
  float row=st.y-(hill?.063:.078);
  float slot=clamp(floor(row/pitch+.5),-1.,1.);
  float groove=trailGroove(row-slot*pitch,hill?.0027:.00215,px);
  float rim=trailGroove(row-slot*pitch-.0033,.0013,px);
  float intact=smoothstep(.19,.62,age+.49*density-.23*margin);
  if(cutStone){
   // Cut blocks stack in running bond. The seams stay in metre space
   // across the top and the short face under each nosing.
   float joint=(fract(st.x/.683+.5)-.5)*.683+chip*.3;
   base*=1.-.41*trailGroove(joint,.004,fwidth(st.x));
   intact*=.27;
  }
  base*=1.+.131*wear+.191*bevel+(.156*rim-.406*groove)*intact;
  separation=groove*.4;
 }else if(vertical){
  float lip=trailGroove(st.y+.008,.007,fwidth(st.y));
  float streak=noise(vec2(pos.x*21.,pos.y*1.8));
  base*=.856+.149*streak+.301*lip;
  if(cutStone)base*=1.-.36*trailGroove((fract(st.x/.683+.5)-.5)*.683,.004,fwidth(st.x));
  base*=1.-.15*smoothstep(.07,.17,-st.y);
 }else if(slab){
  float phase=st.y/2.32;
  float joint=(fract(phase+.5)-.5)*2.32+.002*(density-.47);
  separation=trailGroove(joint,.006,fwidth(st.y));
  float lip=trailGroove(abs(joint)-.009,.003,fwidth(st.y));
  base*=.966+.063*hash(vec2(floor(phase),.5))-.49*separation+.109*lip;
 }
 rough=asphalt?.877:blocks?.823:.79;
#ifndef TRAIL_LITE
 if(rangeToEye<52.){
  vec3 map=texture(details,vec3(scan,layer)).rgb;
  float nearWeight=1.-smoothstep(21.,52.,rangeToEye);
  vec2 slope=(map.xy-.5)*vec2(1.,-1.);
  vec3 turn=vertical?vec3(0.,-1.,0.):vec3(0.,0.,1.);
  vec3 relief=side*slope.x+turn*slope.y;
  if(!vertical&&stair){
   // Surface gradient of the local run coordinate gives a stable
   // outward normal even when the flight turns or runs downhill.
   vec3 dx=dFdx(p),dy=dFdy(p);
   vec3 along=dFdx(st.y)*cross(dy,n)+dFdy(st.y)*cross(n,dx);
   along*=sign(dot(dx,cross(dy,n)));
   relief-=along*(.37*bevel*inversesqrt(max(1.e-14,dot(along,along))));
  }
  n=normalize(n+nearWeight*relief*(blocks?1.38:.96));
  rough=mix(rough,.31+.57*map.b,nearWeight);
  if(quality>=2&&rangeToEye<22.){
   float stain=trailScan(space*.518,12.).r;
   float speck=trailScan(space*2.29,23.).g;
   float fleck=clamp(.65*(speck-.454)+.38*(stain-.52),-.19,.19);
   base*=1.+fleck*(1.-smoothstep(7.,22.,rangeToEye));
  }
 }
#endif
 // Patchy lichens favour damp edges, avoiding a continuous green line.
 float moss=0.;
 if(hill||!stair){
  float clump=.37*noise(pos*2.7)+.33*noise(pos*13.)+.3*noise(pos*48.);
  float colony=.23*damp+.33*margin+.6*clump+1.23*(density-.459);
  moss=smoothstep(.732,1.08,colony)*smoothstep(.38,.72,clump);
  base=mix(base,vec3(.172,.201,.097)*(.62+.95*density),moss*.81);
  base*=.973+.169*(clump-.5);
 }
 base*=.86+.234*age-.074*margin-.135*separation;
 a=base*(1.-(.093+.217*damp)*rain);
#ifndef TRAIL_LITE
 if(!vertical&&(hill||!stair))trailLitter(q,margin,rangeToEye,a);
#endif
 rough=clamp(rough-.095*wear+.14*moss-rain*(.29+.211*damp),.21,.97);
 shine=rain*(vertical?.062:.166+.204*damp)*(1.-.81*moss);
}
