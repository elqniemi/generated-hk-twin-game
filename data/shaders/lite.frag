// Reduced material path for integrated GPUs and CPU rasterizers. Retain the
// physical geometry, bilingual type, actual photographs and moving doors.
in vec3 P,N,C;
in vec2 uv;
in float E;
flat in int M;
uniform bool transformed;
out vec4 frag;
uniform sampler2D letters,windows,landmark,landscape;
uniform sampler2DArray frontage;
uniform sampler3D probeField;
uniform vec3 volumeOrigin,volumeScale;
uniform float inner;
uniform int inside,numLights,numHoles;
uniform vec4 lights[24],power[24];
uniform vec2 shopAxis[4];
uniform int doorCount;
uniform vec4 doors[24];
uniform vec4 holes[24],limits[24];
uniform vec3 sun;
float border(vec2 tc,float x){
 vec2 p=abs(fract(tc)-.5);
 return smoothstep(.5-x-.04,.5-x+.04,max(p.x,p.y));
}
// Fast shades in display space, so use the square-root probe values
// directly. One trilinear lookup replaces tracing a hemisphere per pixel.
void streetReturn(vec3 normal,float range,inout vec3 light){
 if(volumeScale.x<=0.||range>20.)return;
 vec3 uvw=(P+normal*1.04-volumeOrigin)*volumeScale;
 vec3 edge=min(uvw,1.-uvw);
 float fade=smoothstep(.03,.24,min(edge.x,min(edge.y,edge.z)));
 if(fade<=0.)return;
 float depth=float(textureSize(probeField,0).z);
 uvw.y=min(uvw.y*(depth-1.),depth-1.5)/depth;
 vec4 field=textureLod(probeField,uvw.xzy,0.);
 vec3 indirect=field.rgb/max(.075,field.a);
 light=mix(light,light*(.34+.23*day)+indirect*(.845-.35*day),
           fade*smoothstep(.054,.37,field.a));
 vec2 local=(P.xz-volumeOrigin.xz)*volumeScale.xz*2.-1.;
 float reach=1.-smoothstep(.334,.49,max(abs(local.x),abs(local.y)));
 if(range>12.||reach<=0.)return;
 vec4 grade=textureLod(probeField,vec3(local+.5,1.),0.);
 float ground=dot(grade.rg,vec2(256.,1.))/257.;
 if(ground<=.004||ground>=.996)return;
 float rise=abs(P.y-volumeOrigin.y-ground/volumeScale.y);
 float foot=1.-smoothstep(.037,.83,rise);
 float gap=abs(grade.b*4.-2.);
 float toe=1.-smoothstep(.04,.77,gap);
 light*=1.-reach*foot*(.58*toe+.18*grade.a);
}
void main(){
 vec3 diff=eye-P;
 float dist=length(diff);
 vec3 v=diff/max(.001,dist);
 vec3 n=normalize(N);
 if(dot(v,n)<0.)n=-n;
 if(M==73){
  float reflectance=.034+.22*pow(max(0.,1.-abs(dot(v,n))),4.);
  vec3 sheen=mix(C,vec3(.85,.89,.95),reflectance);
  frag=vec4(sheen,clamp(E+reflectance,.039,.92));return;
 }
 if(inside==0&&dist<53.){
  if(hasStationMask!=0&&dist<31.&&inStation(P))discard;
  // Use the active count as a uniform loop bound. The CPU caps it at 24.
  for(int i=0;i<numHoles;i++){
   vec2 r=holes[i].zw,l=P.xz-holes[i].xy;
   vec4 t=limits[i];
   if(abs(dot(l,r))<t.x&&abs(dot(l,vec2(-r.y,r.x)))<t.y&&P.y>t.z&&P.y<t.w)discard;
  }
 }
 if(M==120){
  if(dot(v,N)<=0.)discard;
  frag=vec4(harbourSign(landmark,uv,E,C,dist,P.y),0.);return;
 }
 if(M==39){frag=vec4(ledDisplay(uv,C,E,dist),0.);return;}
 if(M==59){
  vec2 q=abs(fract(uv+.5)-.5);
  vec2 pixel=max(fwidth(uv),vec2(.0001));
  float mesh=min(q.x,q.y);
  if(mesh>.031||min(pixel.x,pixel.y)>.72)discard;
 }
 if(M==58){
  float t=mod(time+(E>3.?27.:0.),54.);
  int state=t<23.?2:t<26.?1:0;
  bool activeLamp=abs(mod(E,4.)-float(state))<.25;
  float sheen=.024+.046*max(n.y,0.);
  frag=vec4(activeLamp?C*(1.55+.33*(1.-day)):C*.086+sheen,0.);return;
 }
 if(M==32||M==33){
  for(int d=0;d<24;d++){
   if(d>=doorCount)break;
   vec3 off=P-doors[d].xyz;
   if(off.y>-.1&&off.y<2.22&&dot(off.xz,off.xz)<doors[d].w*doors[d].w*.706)discard;
  }
 }
 if(M==27){
  if(E< -3.5){frag=shoreWash(P,uv,E> -4.5,dist);return;}
  if(E< -2.){frag=waterlineShade(C,uv);return;}
  if(E<-.01){frag=wakeScatter(P.xz,uv,-E-.012,dist);return;}
  vec2 q=abs(uv*2.-1.);
  float a=E<1.5?1.-smoothstep(.0,.93,dot(q,q)):
              (1.-smoothstep(.36,1.,q.x))*(1.-smoothstep(.51,1.,q.y));
  frag=vec4(C,a*(E<1.5?.52:.76));return;
 }
 if(M==135){frag=saloonPane(C,normalize(N),v,vec3(0.));return;}
 if(M==32||M==47){
  float rim=1.-abs(dot(v,n));
  if(M==47&&E>.5){frag=vec4(C,.027+.318*rim*rim*rim);return;}
  vec3 colour=M==47&&E<-.5?vec3(.49,.68,.72):C;
  frag=vec4(colour+.086*abs(reflect(-v,n).y),.115+.42*rim*rim);return;
 }
 vec3 a=C,windowsAtNight=vec3(0.);
 float emit=E,shine=0.;
 if(M==44){
  a=texture(landmark,uv).rgb;emit=.14;
  if(E>=0.&&day<.98){
   windowsAtNight=surveyLights(P,n,C,E,a)*(1.-smoothstep(.085,.45,abs(n.y)));
   a*=mix(vec3(.58,.68,.77),vec3(1.),day);
   emit=.08;
  }
  if(E<0.){
   emit=.08-E*(1.-day);
   windowsAtNight=civicLights(P,n,v,C.r,a,emit);
   a*=mix(vec3(1.,.84,.64),vec3(1.),day);
  }
 }else if(M==45||M==23){
  if(M==45&&length(diff.xz)<inner)discard;
  // Identical per-suite circuits in both material programs. Average a
  // distant window across the pixel instead of sampling one bright dot.
  bool office=M==23||E>.5;
  vec2 grid=uv;
  if(!office)grid.y-=512.*floor(grid.y/512.);
  vec2 px=max(vec2(.0001),fwidth(uv));
  float roll,suite,floorKey=.52,lit;
  vec3 lamp;
  if(office)lit=officeCircuit(floor(grid),floor(C.g*255.+.5),roll,suite,floorKey,lamp);
  else{
   lit=flatCircuit(floor(grid),roll,suite);
   lamp=flatLamp(suite,roll);
  }
  float frame=facadeStrip(grid.x,1.,office?.062:.216,px.x);
  float sill=facadeStrip(grid.y+.093,1.,office?.205:.36,px.y);
  float glazing=(1.-frame)*(1.-sill);
  float suites=1.-smoothstep(.24,1.3,max(px.y,px.x*(office?.33:.5)));
  float blinds=1.-smoothstep(.12,.75,fract(grid.y)+.5*roll);
  float block=clusterLight(uv,px,floor(C.xy*255.+.5));
  float cover=mix(.024+.238*block,lit,suites)*(1.-day);
  float style=mod(floor((uv.y-256.)/128.),5.);
  float interval=style==1.?2.:style==3.?4.:style==4.?5.:6.;
  float rib=office&&uv.y>=256.?facadeStrip(grid.x,interval,.108,px.x):0.;
  float light=glazing*(1.-.86*rib)*cover*(.69+.235*floorKey+.146*roll-.32*blinds);
  a=C*(.63-.322*glazing+.19*rib);
  emit=.047+.062*glazing;
  if(uv.y>=255.&&abs(n.y)<.9)
   windowsAtNight=lamp*light*(office?.767:.563)*(1.-day);
  else if(M==23){
   a=mix(a,sqrt(lamp),light);emit+=.66*light;
  }
  if(M==23&&E<-.5&&dist<31.&&inside==0){
   // Follow the moving view across nearby curtain walls. Use the same
   // opposite-building setback encoded for the desktop glass shader.
   int tag=int(floor(-E+.5));
   float d=2.*float((tag>>5)&63);
   float incidence=max(.116,dot(v,n));
   vec3 hit=P+reflect(-v,n)*(d/incidence);
   vec2 panel=vec2(dot(hit,vec3(n.z,0.,-n.x)),-hit.y)*vec2(.121,.078);
   vec3 photo=texture(windows,panel).rgb;
   float facing=(1.-smoothstep(12.,31.,dist))*step(.5,d)*(.38+.45*(1.-incidence));
   a=mix(a,C*(.383+1.16*photo),facing);
  }
  if(M==45&&uv.y<255.){a=C*.72;emit=.017;}
  if(M==45&&abs(n.y)>.9){a=roofOrtho(P.xz,C*.82,landscape);emit=.02;}
 }else if(M==63){
  if(E>-.5||E<-15.5){
   a=roofOrtho(P.xz,C*.88,landscape);
   if(E<-15.5&&dist<97.){
    vec2 px=fwidth(uv);
    float joint=max(facadeStrip(uv.x,2.951,.022,px.x),facadeStrip(uv.y,2.351,.022,px.y));
    float low=step(4.2,-E-16.)*(1.-smoothstep(.064,.63,abs(uv.y-.25)));
    a*=1.-(.22*joint+.18*low)*(1.-smoothstep(42.,97.,dist));
   }
  }else a=C*(.761+.36*texture(surfaces,vec3(P.xz*.19,3.)).r);
  emit=0.;
 }else if(M==46){
  // At skyline distances submerged contours and the sea can share
  // a depth bin. Keep the terrain out of the cached water silhouette.
  if(P.y<.665&&eye.y>.69)discard;
  a=mapDetail(P.xz,texture(landscape,(P.xz+vec2(35000.,28000.))/vec2(64000.,48000.)).rgb);
  float canopy=clamp((a.g-a.r-.017)*6.8+P.y*.0011,0.,1.);
  a=max(vec3(.02),a*vec3(1.08,.97,1.)-vec3(.063,.115,.14));
  a=mix(a,vec3(.083,.153,.102),.32*canopy);
 }else if(M>=34&&M<=38){
  natureLite(M,uv,P,N,dist,n,a);
 }else if(M==105){
  // The lens remains a visible opal diffuser in daylight. Emission and
  // its direct and indirect pools follow the same twilight cut-off.
  float strength=1.-smoothstep(.15,.6,day);
  a=mix(vec3(.596,.632,.644),C,strength);
  emit=E*strength*1.267;
 }else if(M>=90&&M<=104){
  float rough=.82;
  walkingSurface(M,uv,P,-E,dist,inside==0?wet:0.,n,a,rough,shine);
  emit=max(0.,E);
 }else if(M==60){
  a=C*(.78+.36*texture(surfaces,vec3(P.xz*.65,11.)).r);shine=.13*wet;
 }else if(M==62){
  a=C*(.867+.21*noise(P.xz*4.2+time*.42));emit=.18;shine=.86;
 }else if(M==52){
  a*=.758+.35*texture(surfaces,vec3(P.xz*.864,11.)).r;
 }else if(M<16||M==31||M==49||(M>=53&&M<=57)){
  bool rigid=M==57&&E< -23.5;
  int layer=rigid?23:M==31?1:M==49?6:M>=53?M-37:M;
  vec3 b=texture(surfaces,vec3(uv,float(layer))).rgb;
  a*=1.36*b;
  if(M==7)a=C*(.754+.19*b.g-.265*border(uv*21.,.027));
  if(M==5||M==6||M==49){
   a=C*(.44+.63*b.g-.115*border(uv*5.,.019));
   shine=.15;
  }
  if(inside==1)fitoutLite(M,uv,C,E,a);
  if((M==10||M==31)&&dist>69.){
   vec3 tint=mapDetail(P.xz,texture(landscape,(P.xz+vec2(35000.,28000.))/vec2(64000.,48000.)).rgb);
   tint=max(vec3(.026),tint*vec3(.95,.858,.908)-vec3(.035,.087,.11));
   a=mix(a,tint*.83,smoothstep(69.,340.,dist)*.95);
  }
  if((M==1||M==0||M==11||M==12||M==31||M>=53)&&n.y>.72){
   float scan=texture(surfaces,vec3(P.xz*.83,12.)).g;
   float coverage=noise(P.xz*.487)+.27*noise(P.xz*1.63);
   float runoff=smoothstep(.00046,.013,1.-abs(n.y));
   float gutter=M==12&&E< -16.?.29:0.;
   float puddle=smoothstep(.727,.917,coverage+gutter-.23*runoff)*wet;
   a*=(1.-.245*wet-.14*puddle)*(.78+.46*scan);
   shine=wet*(.073+.394*puddle);
  }
  if(rigid){
   emit=0.;
   float rough=.82;
   concreteLane(uv,P,dist,n,a,rough,shine);
  }
 }else if(M==107){
  neonGlass(letters,uv,E,a,emit);
 }else if(M==106){
  arcadeFinish(P,n,dist,a,emit);
 }else if(M==108){
  float rough=.82;
  drainFinish(P,uv,E,dist,n,a,rough,shine);emit=0.;
 }else if(M>=148&&M<=150){
  float rough=.82;
  ferrySurface(M,uv,v,n,a,rough,emit);
 }else if(M>=140&&M<=147){
  float rough=.82;
  citizenFinish(M,uv,E,P,v,dist,n,a,rough);
  emit=0.;
 }else if(M>=137&&M<=139){
  float rough=.82;
  starFinish(M,uv,E,vec3(0.),mat3(1.),v,n,a,rough,emit);
 }else if(M==136){
  float rough=.82;
  quayFinish(surfaces,P,dist,n,a,rough,shine);
 }else if(M>=132&&M<=134){
  float finish=.0;
  marineFinish(M,uv,n,v,a,finish);
 }else if(M==17||M==18||M==28||M==48){
  float y=abs(reflect(-v,n).y);
  if(M==48){a=mix(C,vec3(.21+.55*y),.52);emit=.21;}
  else if(M==18){
   a*=.62+.58*y;
   if(E<-.5){
    float x=uv.x*125.;
    a*=.89+.35*cos(6.283185*x)*(1.-smoothstep(.19,.62,fwidth(x)));emit=0.;
   }
  }
  else a=mix(a,vec3(.28,.39,.45)*(.56+.42*y),.56);
 }else if(transformed&&M==77){
  float edge=1.-clamp(dot(v,n),0.,1.);
  a=mix(C,airColor(),(.033+.17*edge*edge)*max(0.,reflect(-v,n).y));
 }else if(M==51){
  a=mix(vec3(.064,.063,.043),C,step(.49,fract(uv.y*18.-uv.x*.48*E)));
  emit=.218;
 }else if(M==19){
  if(texture(letters,uv).r<.46)discard;
 }else if(M==89){
  a*=texture(frontage,vec3(uv,2.)).rgb;
 }else if(M==20||M==22){
  a*=texture(frontage,vec3(uv,M==20?1.:0.)).rgb;emit=.34;
 }else if(M==21){
  if(emit<-.5){
   // Detailed sashes share one address. Fit a single aperture to it even
   // when the lightweight path skips tracing the room behind the glass.
   vec2 tc=(mod(floor(uv),4.)+.113+.774*fract(uv))*.25;
   a=textureGrad(windows,tc,dFdx(uv)*.1935,dFdy(uv)*.1935).rgb;
   float roll,suite;
   float lamp=flatCircuit(floor(uv),roll,suite)*(1.-day);
   a=mix(a,sqrt(flatLamp(suite,roll)),lamp*.34);
   emit=.073+.438*lamp;
  }else a*=texture(windows,uv).rgb;
  emit+=.106+.47*max(0.,a.r-a.b);
 }else if(M==24){
  frag=vec4(harbourColour(P,v,dist,sun,1.),.98);
  return;
 }else if(M==25){
  a+=vec3(.075,.104,.126)*(.98-dot(n,v)*.38);
  emit*=1.-day*.84;
 }else if(M==26){
  vec2 p=uv*2.-1.;if(dot(p,p)>.84)discard;
 }else if(M==29){
  vec2 p=fract(uv*8.)-.5;a*=.72+.24*step(.077,dot(p,p));
 }
 if((M==10||M==31||M==38)&&E<-.001){
  float rough=.82;
  foreshore(surfaces,surfaces,P,N,-E,dist,n,a,rough,shine);
  emit=0.;
 }
 vec3 light;
 float key=max(0.,dot(n,sun));
 if(inside==0){
  light=mix(vec3(.254,.383,.548),vec3(.87,.96,1.019),day)*(.54+.28*n.y+.09*key);
  if(emit<.16&&!transformed)streetReturn(n,dist,light);
  light+=key*(weather==4?vec3(.81,.47,.23):vec3(.58,.51,.42)*day)*(1.-cloud*.7);
 }else light=vec3(.68,.707,.736)*(.93+.141*n.y);
 // Photographic panels use fixed lighting. Keep the four local
 // lights independently guarded so the compiler can unroll the loop.
 if(M==20||M==22)light=vec3(.62);
 else if(dist<45.)for(int i=0;i<4;i++)if(i<numLights){
  vec3 d=lights[i].xyz-P;
  float span=power[i].w;
  float aperture=.45;
  if(span>0.){
   vec2 axis=shopAxis[i];
   float front=dot(d.xz,vec2(axis.y,-axis.x));
   d.xz-=clamp(dot(d.xz,axis),-span,span)*axis;
   aperture=smoothstep(-.6,.38,front)*mix(.879,.184,day);
  }
  float l=dot(d,d),fall=max(0.,1.-l*lights[i].w);
  if(span<0.){
   float cone=(d.y-.19*dot(d.xz,shopAxis[i]))*inversesqrt(max(.001,l));
   aperture=smoothstep(.16,.76,cone)*(1.77-.78*cone*cone);
  }
  light+=power[i].rgb*fall*fall*aperture/(1.+.15*l);
 }
 if(inside==0&&(M==16||M==19))emit*=1.+.48*(1.-day)*smoothstep(.17,.78,emit);
 // Keep shade colour on the unlit faces of a wet city block. The
 // light is linear, and albedo lives in the display-like working space.
 if(inside==0&&day<.6)light=mix(light,sqrt(max(light,vec3(.0))),.53*(1.-day));
 vec3 col=a*(light+emit);
 if((M==44||M==45||M==23)&&day<.98){
  float gain=weather==0?1.+1.72*smoothstep(330.,1870.,dist):1.;
  col=sqrt(col*col+windowsAtNight*gain);
 }
 float k=inside==0?airDensity(dist,P.y):.002;
 vec3 air=inside==0?airColor():vec3(.24,.31,.34);
 if(weather==0&&inside==0)air+=duskHorizon(-v);
 frag=vec4(mix(col,air,min(1.,dist*k/(1.+dist*k*.77))),shine);
}
