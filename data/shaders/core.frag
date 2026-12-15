// First playable frame and driver fallback. This program consumes the same
// buffers, light probes and texture pages as the two detailed materials.
// Keep expensive procedural sub-materials out of the startup dependency tree.
in vec3 P,N,C;
in vec2 uv;
in float E;
flat in int M;
out vec4 frag;
uniform sampler2D letters,windows,landmark,landscape,natureAtlas;
uniform sampler2DArray surfaces,frontage;
uniform sampler3D probeField;
uniform sampler2DShadow solarDepth,zenithDepth;
uniform vec3 volumeOrigin,volumeScale,shopLight,sun,lightCenter;
uniform mat4 solarVP,zenithVP;
uniform float inner;
uniform int inside,numLights,numHoles,doorCount,shaded;
uniform vec4 holes[24],limits[24],doors[24],lights[24],power[24];
uniform vec2 shopAxis[24];

vec3 lightField(vec3 normal,vec3 ambient){
 if(volumeScale.x<=0.)return ambient;
 vec3 rel=P-volumeOrigin;
 if(inside!=0){
  if(shopLight.z<=0.)return ambient;
  vec2 axis=shopLight.xy;
  vec3 local=vec3(dot(rel.xz,axis),rel.y,dot(rel.xz,vec2(axis.y,-axis.x)));
  vec4 lamp=textureLod(probeField,(local*volumeScale).xzy,0.);
  return mix(ambient,ambient*(.3+.21*lamp.a)+lamp.rgb*lamp.rgb*.868,shopLight.z);
 }
 vec3 p=(rel+normal*1.04)*volumeScale;
 vec3 edge=min(p,1.-p);
 float fade=smoothstep(.02,.19,min(edge.x,min(edge.y,edge.z)));
 if(fade<=0.)return ambient;
 float depth=float(textureSize(probeField,0).z);
 p.y=min(p.y*(depth-1.),depth-1.5)/depth;
 vec4 field=textureLod(probeField,p.xzy,0.);
 vec3 bounce=field.rgb/max(.075,field.a);
 return mix(ambient,ambient*.34+bounce*bounce*.84,fade*smoothstep(.055,.41,field.a));
}
void main(){
 vec3 delta=eye-P;
 float dist=length(delta);
 vec3 v=delta/max(.001,dist);
 vec3 n=normalize(N);
 float facing=dot(n,v);
 if(facing<0.)n=-n;
 if(M==73){frag=vec4(C,clamp(E+.22*pow(max(0.,1.-abs(facing)),4.),.039,.92));return;}
 if(M==88){
  vec2 q=uv*2.-1.;
  float r=dot(q,q),bulb=exp(-54.*r);
  frag=vec4(C*(1.4+.84*bulb),clamp(E*(bulb+.329*exp(-7.3*r)),0.,1.));return;
 }
 if(M==61){
  float t=clamp(uv.y,0.,1.);
  float a=abs(uv.x)/(.38+.62*t);
  frag=vec4(C,(1.-smoothstep(.0,.97,a))*(1.-t)*E*(1.-day*.88)*(.54+wet*.52));return;
 }
 if(inside==0&&dist<53.){
  if(hasStationMask!=0&&dist<31.&&inStation(P))discard;
  for(int i=0;i<numHoles;i++){
   vec2 r=holes[i].zw,l=P.xz-holes[i].xy;
   vec4 t=limits[i];
   if(abs(dot(l,r))<t.x&&abs(dot(l,vec2(-r.y,r.x)))<t.y&&P.y>t.z&&P.y<t.w)discard;
  }
 }
 if(M==32||M==33)for(int j=0;j<doorCount;j++){
  vec3 q=P-doors[j].xyz;
  if(q.y>-.1&&q.y<2.22&&length(q.xz)<doors[j].w*.84)discard;
 }
 if(M==32||M==47||M==135){
  float rim=1.-abs(facing);
  float opacity=M==135&&facing<0.?.048:M==47&&E>.5?.027:.121;
  frag=vec4(C+.086*abs(reflect(-v,n).y),opacity+.38*rim*rim*rim);return;
 }
 if(M==27){
  vec2 p=abs(uv*2.-1.);
  if(E<0.){
   float foam=windFacet(P.xz*1.41+time*vec2(.1,-.16)).z;
   float a=1.-smoothstep(.0,.97,abs(uv.x+foam*.32));
   frag=vec4(C,a*clamp(.27+.6*foam,.04,.75));return;
  }
  float a=E<1.5?1.-smoothstep(.0,.93,dot(p,p)):
                (1.-smoothstep(.36,1.,p.x))*(1.-smoothstep(.51,1.,p.y));
  frag=vec4(C,a*(E<1.5?.52:.76));return;
 }
 if(M==24){
  vec2 wave=sin(P.xz*vec2(.31,.53)+time*vec2(1.7,-1.97))*.054;
  wave+=windFacet(P.xz*.617-time*vec2(.37,.16)).xy*(.48+.38*cloud);
  vec3 ray=reflect(-v,normalize(vec3(wave.x,1.,wave.y)));
  vec3 sea=mix(vec3(.026,.095,.117),sky(ray),.24+.52*pow(1.-abs(v.y),3.));
  frag=vec4(sea*(.79+.24*day+.24*ray.y),.96);return;
 }
 if(M==39){frag=vec4(ledDisplay(uv,C,E,dist),0.);return;}
 if(M==59&&min(abs(fract(uv.x+.5)-.5),abs(fract(uv.y+.5)-.5))>.031)discard;
 if(M==26&&length(uv*2.-1.)>.917)discard;
 if(M==19&&texture(letters,uv).r<.46)discard;
 vec3 a=C;
 float emit=max(0.,E),shine=0.;
 if(M<16||M==31||M==49||(M>=53&&M<=57)||(M>=90&&M<=104)){
  int layer=M<16?M:M==31?1:M==49?6:M==57&&E< -23.5?23:M<=57?M-37:M==92||M==93?23:21;
  vec3 b=texture(surfaces,vec3(uv,float(layer))).rgb;
  a*=1.36*b;
  if(M==6||M==5||M==49)a=C*(.44+.63*b.g);
  if(M>=90)emit=0.;
  if(inside==0&&n.y>.72){
   float pool=smoothstep(.52,.9,texture(surfaces,vec3(P.xz*.052,12.)).g);
   a*=1.-wet*(.21+.18*pool);
   shine=wet*(.08+.36*pool);
  }
 }
 if(M==20||M==22||M==89){
  a*=texture(frontage,vec3(uv,M==20?1.:M==22?0.:2.)).rgb;
  if(M!=89)emit=.41;
 }
 if(M==44){a=texture(landmark,uv).rgb;emit=.09;}
 if(M==107)neonGlass(letters,uv,E,a,emit);
 if(M==120){
  if(facing<=0.)discard;
  frag=vec4(harbourSign(landmark,uv,E,C,dist,P.y),0.);return;
 }
 if(M>=140&&M<=147){
  float rough=.82;
  citizenFinish(M,uv,E,P,v,dist,n,a,rough);
  emit=0.;
 }
 if(M==21||M==23||M==45){
  if(M==45&&length(delta.xz)<inner)discard;
  vec2 grid=uv;
  if(M==45&&E<.5)grid.y-=512.*floor(grid.y/512.);
  float roll,suite;
  float lit=flatCircuit(floor(grid),roll,suite)*(1.-day);
  vec2 glass=abs(fract(grid)-.5);
  float panes=1.-smoothstep(.407,.496,max(glass.x,glass.y));
  if(M==21){
   vec2 t=E<-.5?(mod(floor(uv),4.)+.113+.774*fract(uv))*.25:uv;
   a*=texture(windows,t).rgb;
  }else a*=.61-.29*panes;
  if(M==45&&(uv.y<255.||abs(n.y)>.9))lit=0.;
  lit*=1.-smoothstep(.44,1.48,max(fwidth(uv.x),fwidth(uv.y)));
  float bulb=lit*panes;
  a=mix(a,sqrt(flatLamp(suite,roll)),.62*bulb);
  emit=.053+.91*bulb;
 }
 if(M==46||M==63){
  if(M==46&&P.y<.665&&eye.y>.69)discard;
  vec3 land=texture(landscape,(P.xz+vec2(35000.,28000.))/vec2(64000.,48000.)).rgb;
  a=M==46?mapDetail(P.xz,land):C*.81;emit=0.;
 }
 if(M==34){
  vec3 leaf=texture(natureAtlas,uv).rgb;
  if(leaf.b<.37)discard;
  vec2 rg=leaf.rg/leaf.b;
  a*=vec3(rg,.045+.46*rg.g)*(.96-.14*wet);
 }
 if(M==105)emit*=1.-smoothstep(.15,.6,day);
 if(M==58){
  float t=mod(time+(E>3.?27.:0.),54.);
  emit=abs(mod(E,4.)-(t<23.?2.:t<26.?1.:0.))<.25?1.66:0.;
  if(emit==0.)a*=.14;
 }
 if(M==18||M==17||M==28)a*=.65+.54*abs(reflect(-v,n).y);
 float direct=max(0.,dot(n,sun)),openSky=1.;
 if(shaded!=0&&inside==0&&dist<160.){
  vec4 close=vec4(P-lightCenter+n*.24,1.);
  vec3 z=(zenithVP*close).xyz*.5+.5;
  float edge=smoothstep(.37,.49,max(abs(z.x-.5),abs(z.y-.5)));
  openSky=mix(.53+.47*textureLod(zenithDepth,z,0.),1.,edge);
  if(shaded==1)direct*=mix(textureLod(solarDepth,(solarVP*close).xyz*.5+.5,0.),1.,edge);
 }
 vec3 ambient=inside==0?mix(vec3(.043,.061,.101),vec3(.49,.57,.67),day)*(.68+.3*n.y)*openSky:vec3(.36,.39,.42);
 vec3 lighting=lightField(n,ambient);
 if(inside==0)lighting+=vec3(.9,.84,.73)*direct*day*(1.-cloud*.7);
 if(dist<68.)for(int i=0;i<numLights;i++){
  vec3 d=lights[i].xyz-P;
  float span=power[i].w,gain=1.;
  vec2 axis=shopAxis[i];
  if(span>0.){
   gain=smoothstep(-.65,.24,dot(d.xz,vec2(axis.y,-axis.x)));
   d.xz-=clamp(dot(d.xz,axis),-span,span)*axis;
  }
  float d2=dot(d,d);
  float fall=max(0.,1.-d2*lights[i].w);
  vec3 l=d*inversesqrt(max(.001,d2));
  if(span<0.)gain=1.5*smoothstep(.16,.76,l.y-.19*dot(l.xz,axis));
  lighting+=power[i].rgb*gain*fall*fall*(.11+.77*max(0.,dot(l,n)))/(1.+.133*d2);
 }
 if(M==20||M==22)lighting=vec3(.42);
 if(inside==0&&(M==16||M==19))emit*=1.+.86*(1.-day)*smoothstep(.17,.95,emit);
 vec3 color=a*sqrt(max(vec3(.0),lighting+emit*(1.12+.49*emit)));
 vec3 air=inside==0?airColor():vec3(.24,.31,.34);
 if(weather==0&&inside==0)air+=duskHorizon(-v);
 float density=inside==0?airDensity(dist,P.y):.00176;
 frag=vec4(mix(color,air,1.-exp(-dist*density)),shine);
}
