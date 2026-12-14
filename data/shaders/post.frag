in vec2 tc;
out vec4 frag;
uniform sampler2D scene,depthTex,halo,meter;
uniform int adapted;
uniform mat4 vp;
uniform vec2 pixel;
uniform float rain,interior,fade;
uniform int lens,temporalPhase;
float linearDepth(float d){return viewDistance(d);}
uniform int hdr;
float luminance(vec3 x){return dot(x,vec3(.236,.669,.095));}
vec3 antialias(vec3 c,vec2 p){
 // Follow high-contrast subpixel edges, preserving narrow letters and film
 // texture. Avoid blurring across an edge with a local luminance bound.
 vec2 q=.78*pixel;
 vec3 nw=textureLod(scene,p-q,0.).rgb;
 vec3 ne=textureLod(scene,p+vec2(q.x,-q.y),0.).rgb;
 vec3 sw=textureLod(scene,p+vec2(-q.x,q.y),0.).rgb;
 vec3 se=textureLod(scene,p+q,0.).rgb;
 vec4 l=vec4(luminance(nw),luminance(ne),luminance(sw),luminance(se));
 float m=luminance(c);
 float low=min(m,min(min(l.x,l.y),min(l.z,l.w)));
 float high=max(m,max(max(l.x,l.y),max(l.z,l.w)));
 if(high-low<max(.057,.147*high)){
  vec3 b=(nw+ne+sw+se)*.25;
  return c+clamp(.142*(c-b),vec3(-.018),vec3(.018));
 }
 vec2 d=vec2(l.z+l.w-l.x-l.y,l.x+l.z-l.y-l.w);
 float scale=.018+.035*dot(l,vec4(.25));
 vec2 u=clamp(d/(min(abs(d.x),abs(d.y))+scale),vec2(-5.),vec2(5.))*pixel;
 vec3 a=.5*(textureLod(scene,p-u*.167,0.).rgb+textureLod(scene,p+u*.167,0.).rgb);
 vec3 b=.5*a+.25*(textureLod(scene,p-u*.5,0.).rgb+textureLod(scene,p+u*.5,0.).rgb);
 float t=luminance(b);
 float isolated=abs(dot(l,vec4(.25))-m)/max(.001,high-low);
 vec3 edge=(t<low||t>high)?a:b;
 return mix(c,edge,.57+.16*isolated);
}
float contactOcclusion(vec2 p,float depth,float z,inout vec3 bounce,inout vec3 plane){
 // Reconstruct the local tangent plane. A constant-depth difference is not
 // a valid occlusion test on a sloping platform, wall or hillside.
 // The depth buffer uses nearest filtering. Reconstruct points at
 // the centres of its texels. Upscaled neighbours can share one sample.
 vec2 centre=(floor(p/pixel)+.5)*pixel;
 vec3 origin=pointAt(centre,depth);
 vec3 dx=dFdx(origin),dy=dFdy(origin);
 if(z>=112.||depth>=.99999)return 1.;
 if(dot(dx,dx)<1.e-14){
  vec2 q=centre+vec2(pixel.x,0.);
  dx=pointAt(q,textureLod(depthTex,q,0.).x)-origin;
 }
 if(dot(dy,dy)<1.e-14){
  vec2 q=centre+vec2(0.,pixel.y);
  dy=pointAt(q,textureLod(depthTex,q,0.).x)-origin;
 }
 vec3 n=cross(dx,dy);
 n*=inversesqrt(max(1.e-17,dot(n,n)));
 if(dot(n,origin)>0.)n=-n;
 plane=n;
 float radius=mix(.54,1.67,smoothstep(.02,23.,z));
 float screen=clamp(.64*radius/(max(.26,z)*pixel.y),2.,54.);
 float rnd=fract(52.982*fract(dot(vec2(.06711,.005837),gl_FragCoord.xy)));
 float angle=6.283*rnd+float(max(0,temporalPhase))*2.399963;
 vec2 dir=vec2(cos(angle),sin(angle));
 float sum=0.;
 int steps=quality>=3?26:quality>=2?15:8;
 for(int i=0;i<26;i++){
  if(i>=steps)break;
  float t=(float(i)+1.)/float(steps);
  vec2 q=p+dir*pixel*(1.5+screen*t*t);
  float depth2=textureLod(depthTex,q,0.).x;
  vec3 v=pointAt(q,depth2)-origin;
  float l2=dot(v,v)+.00003;
  float normalDot=dot(n,v)*inversesqrt(l2);
  float relative=l2/(radius*radius);
  float sampleOcclusion=max(.0,normalDot-.096);
  float occlusion=sampleOcclusion*max(.0,1.-relative)/(1.+2.*relative);
  sum+=occlusion;
  // Share the occlusion rays with a short-range one-bounce estimate.
  // Bright shopfronts and sunlit walls tint the nearby pavement.
  if(quality>=2&&occlusion>.02&&z<48.){
   vec3 incoming=textureLod(scene,q,2.).rgb;
   bounce+=min(incoming*incoming,vec3(2.2))*occlusion;
  }
  dir=mat2(-.737,.676,-.676,-.737)*dir;
 }
 float ao=sum/float(steps);
 bounce*=3.7/float(steps);
 return clamp(1.-2.41*ao,.445,1.);
}
// Bilinear taps on a half-resolution bright pyramid approximate the
// point spread of the lens. Level is in display units, so the halo
// keeps its angular size as dynamic resolution changes.
vec3 scatter(vec2 p,float level){
 float lod=max(0.,level+log2(1./(pixel.y*900.)));
 vec2 delta=pixel*exp2(lod)*1.3;
 vec2 other=vec2(delta.x,-delta.y);
 return (textureLod(halo,p+delta,lod).rgb+textureLod(halo,p-delta,lod).rgb
        +textureLod(halo,p+other,lod).rgb+textureLod(halo,p-other,lod).rgb)*.25;
}
vec3 film(vec3 x){
 // Shoulder rolloff in scene-referred colour. Keep red neon red when the
 // core exceeds the white point, without clipping the sky and shop glass.
 vec3 y=max(vec3(.0),x)*1.012;
 vec3 a=y*y;
 vec3 mapped=(a*(1.61*a+.72))/(a*(1.54*a+.952)+.43);
 vec3 t=sqrt(max(mapped,vec3(.0)));
 float l=luminance(t);
 float k=smoothstep(.25,1.32,luminance(y));
 t=mix(vec3(l),t,.916+.067*k);
 vec3 shadows=vec3(.986,1.,1.029);
 vec3 highlights=vec3(1.019,1.007,.984);
 t*=mix(shadows,highlights,smoothstep(.04,.83,l));
 t=t*(1.048+.025*t)-.021;
 return t;
}
// A drop is tied to a ground cell and simulation time. A second offset
// lattice lets two expanding rings cross without camera-space swimming.
vec2 rings(vec2 p,float t){
 vec2 cell=floor(p);
 float q=hash(cell+seed);
 vec2 center=vec2(q,hash(cell*.874+.75))*.54+.23;
 vec2 v=fract(p)-center;
 float d=length(v),age=fract(t+q*7.);
 float radius=age*(.112+.118*q);
 float width=clamp(.015+fwidth(d)*.48,.013,.043);
 float a=(d-radius)/width;
 float pulse=a*exp(-a*a*1.52)*smoothstep(.0,.11,age)*(1.-age);
 return v/max(.008,d)*pulse;
}

// A horizon lookup can land on the near handrail of the boat we are
// standing on. Only geometry beyond the water point can reflect in it.
// Soften just the contact interval to keep the true waterline continuous.
float harbourVisible(vec2 uv,float z){
 float surface=linearDepth(textureLod(depthTex,uv,0.).x);
 return smoothstep(.824,.986,surface/max(.01,z));
}

// Intersect the reflected ray with the opaque colour pass. Distances
// along the projected line are homogeneous; at fraction f along that
// line the ray has depth z/(1-f). This needs a single projection rather
// than marching a fresh world-space vector and matrix at every step.
vec3 harbourReflection(vec2 screen,float depth,float z,vec3 colour){
 vec3 p=pointAt(screen,depth),d=normalize(p);
 float range=length(p);
 // The far plane is known to be level. Re-intersect it instead of
 // amplifying quantisation in the 24-bit depth buffer at low angles.
 float errorBound=clamp(.24+range*range*.00000039,.24,3.);
 // Fast has a flat sea and a scaled depth buffer. Solve its intersection
 // even on nearby water to avoid mirrored stair steps between texel rows.
 if(d.y<-.00001&&(quality==0?eye.y>.69:range>82.)&&abs(p.y+eye.y-.69)<errorBound){
  float plane=(eye.y-.69)/(-d.y);
  if(quality==0){
   z*=plane/max(.01,range);
   p=d*plane;
  }else p=mix(p,d*plane,smoothstep(82.,148.,range));
  range=length(p);
 }
 vec2 location=eye.xz+p.xz;
 vec4 chop=harbourChop(location,range,d.y);
 vec2 slope=chop.xy;
 if(quality==0){
  float footprint=range*.00107/max(.08,abs(d.y));
  if(footprint<1.53){
   vec2 q=mat2(1.59,.48,-.56,2.67)*location+slope*10.4+chop.zw*1.623-time*vec2(.433,1.123);
   float detail=1.-smoothstep(.09,1.53,footprint);
   vec3 facet=windFacet(q)*detail;
   slope+=mat2(.914,.407,-.407,.914)*facet.xy*(.71+.552*cloud);
   chop.w=(1.-.43*detail)*chop.w+facet.z;
  }
  // Restore the cool midtones in the eight-bit scene without a film curve.
  colour*=mix(vec3(1.03,1.112,1.264),vec3(1.04),day)*(.994+.229*chop.w);
 }
 if(quality>=2&&rain>.02&&range<41.){
  float wetDrop=rain*(1.-smoothstep(8.,41.,range));
  slope+=rings(location*1.41,time*1.32)*wetDrop*.175;
 }
 vec3 n=normalize(vec3(.733*slope.x,1.,.733*slope.y));
 vec3 ray=reflect(d,n);
 float up=smoothstep(-.096,.076,ray.y);
 ray.y=max(.0014,ray.y);
 vec4 h=vp*vec4(ray,0.);
 vec2 target=h.xy/max(.01,h.w)*.5+.5;
 vec2 delta=target-screen;
 float lowView=1.-smoothstep(39.,225.,eye.y);
 float hit=1.;
 if(quality==0&&range<116.&&lowView>.5){
  // One depth probe where a low saloon would meet the ray. A missed
  // probe keeps the distant reflection, without a screen-space march.
  float height=(4.34+2.06*chop.z+1.6*chop.w)*h.w;
  float t=clamp(height/max(.01,height+z*ray.y),.08,.61);
  float measured=linearDepth(textureLod(depthTex,screen+delta*t,0.).x);
  float f=1.-z/max(.01,measured);
  if(f>.009&&f<t+.071)hit=min(t,f);
 }
 if(quality>0&&range<1220.&&lowView>.01){
  float prev=0.;
  float limit=quality>=2?5.:3.;
  for(int j=0;j<5;j++){
   if(float(j)>=limit)break;
   float t=(float(j)+1.)/limit;
   float sampleAt=.934*t*t;
   vec2 u=screen+delta*sampleAt;
   if(min(min(u.x,1.-u.x),min(u.y,1.-u.y))<.002)break;
   float geometry=linearDepth(textureLod(depthTex,u,0.).x);
   float crossing=1.-z/max(.01,geometry);
   if(crossing>=prev-.027&&crossing<=sampleAt+.018&&geometry<cameraFar*.956){
    float refined=clamp(crossing,prev,sampleAt);
    vec2 candidate=screen+delta*refined;
    float opaque=textureLod(scene,candidate,0.).a;
    if(opaque<.945&&refined>.009){hit=refined;break;}
   }
   prev=sampleAt;
  }
 }
 vec2 u=screen+delta*hit;
 float border=min(min(u.x,1.-u.x),min(u.y,1.-u.y));
 float coverage=smoothstep(.003,.084,border)*up*step(.01,h.w);
 float lod=quality>0?.47+.723*hit+.62*abs(chop.w):day<.6?1.:0.;
 vec4 sampleColour=textureLod(scene,u,lod);
 vec3 spec=sampleColour.rgb;
 float fresnel=pow(max(0.,1.-abs(d.y)),2.35);
 float weight=(.144+.524*fresnel)*coverage*mix(.19,1.,lowView);
 weight*=(1.-smoothstep(.74,.959,sampleColour.a))*harbourVisible(u,z);
 if(quality==0){
  float nearWeight=1.-hit;
  weight=min(1.,weight*(1.044+.52*nearWeight));
  spec*=1.+(.158+.264*nearWeight)*(1.-day);
 }
 vec3 reflected=mix(colour,spec*vec3(.746,.828,.862),weight);
 if(quality==0&&day<.6&&abs(d.y)<.371&&lowView>.01&&range<1750.){
  // Sample the illuminated shoreline only near grazing incidence.
  // Reuse the projected ray and the existing night mipmaps.
  vec4 bank=h+vp[1]*(.018+.046*chop.z+.035*chop.w-ray.y);
  vec2 edge=bank.xy/max(.01,bank.w)*.5+.5;
  float cov=smoothstep(.01,.08,min(min(edge.x,1.-edge.x),min(edge.y,1.-edge.y)));
  vec3 bright=max(vec3(.0),textureLod(scene,edge,1.).rgb-(.153+.39*day));
  float sparkle=smoothstep(-.625,.466,chop.z+.653*chop.w);
  float tail=(1.-smoothstep(.056,.371,abs(d.y)))*cov*(1.-day)*lowView;
  reflected+=bright*tail*(.172+.903*sparkle)*harbourVisible(edge,z);
 }
 if(day<.67&&quality>0&&range<3730.){
  // A second, rougher lobe picks up bright waterfront sources under a
  // wide range of facet angles. Use the actual HDR image, including ships.
  vec3 horizon=vec3(ray.x,.011+.036*chop.z+.031*chop.w,ray.z);
  vec4 shine=vp*vec4(horizon,0.);
  vec2 edge=shine.xy/max(.001,shine.w)*.5+.5;
  float cov=smoothstep(.01,.08,min(min(edge.x,1.-edge.x),min(edge.y,1.-edge.y)));
  vec3 source=textureLod(scene,edge,1.257+abs(chop.z)*.761).rgb;
  vec3 bright=max(vec3(.0),source-(.212+.76*day));
  float sparkle=smoothstep(-.625,.466,chop.z+.653*chop.w);
  float tail=(1.-smoothstep(.067,.578,abs(d.y)))*cov*(1.-day)*mix(.13,1.,lowView);
  reflected+=bright*tail*(.119+.817*sparkle)*harbourVisible(edge,z);
  // A low, luminous source such as a passenger saloon can occupy only
  // one coarse ray interval. Integrate its broader reflection separately
  // at ferry-window height, using the measured depth to reject sky hits.
  if(range<321.&&lowView>.05&&ray.y>.013){
   float t=(4.07+chop.z*3.1)/ray.y;
   float f=t*h.w/max(.001,z+t*h.w);
   vec2 nearUV=screen+delta*f;
   float measured=linearDepth(textureLod(depthTex,nearUV,0.).x);
   float agreement=abs(measured/(z+t*h.w)-1.);
   float glow=1.-smoothstep(.041,.192,agreement);
   float clip=smoothstep(.01,.06,min(min(nearUV.x,1.-nearUV.x),min(nearUV.y,1.-nearUV.y)));
   vec3 picked=textureLod(scene,nearUV,1.854).rgb;
   vec3 windows=max(vec3(.0),picked-(.217+.419*day));
   reflected+=windows*glow*clip*up*lowView*(.334+.705*sparkle)*(1.-smoothstep(215.,321.,range));
  }
 }
 reflected+=max(vec3(.0),spec-vec3(.44+.43*day))*coverage*(.275+.387*fresnel)*mix(.148,1.,lowView);
 return reflected;
}
void main(){
 vec4 raw=textureLod(scene,tc,0.);
 vec3 col=raw.rgb,plane=vec3(0.,1.,0.);
 float depth=texture(depthTex,tc).x,z=linearDepth(depth);
 if(quality>0){
  col=mix(col,antialias(col,tc),temporalPhase>=0?.31:1.);
  vec3 bounce=vec3(0.);
  float ao=contactOcclusion(tc,depth,z,bounce,plane);
  if(z<112.&&depth<.99999){
   col*=mix(ao,1.,smoothstep(68.,112.,z));
   col=sqrt(col*col+(.011+.215*col)*bounce);
  }
 }
 if(raw.a>.959&&z<4600.){
  col=harbourReflection(tc,depth,z,col);
 }else if(raw.a>.935&&z<4600.){
  vec3 p=pointAt(tc,depth);
  vec3 d=normalize(p);
  vec2 q=(p.xz+eye.xz);
  float amp=1.-smoothstep(85.,1600.,z);
  float w1=noise(q*vec2(.27,.98)+time*.35)-.5;
  float w2=noise(q*vec2(.46,2.51)-time*.61)-.5;
  float wave=(w1+w2*.63)*(.32+.68*amp);
  vec3 ray=reflect(d,normalize(vec3(.049*w1,1.,.094*wave)));
  vec4 h=vp*vec4(ray,0.);
  vec2 u=(h.xy/max(.01,h.w)+1.)*.5;
  float coverage=smoothstep(.01,.13,min(min(u.x,1.-u.x),min(u.y,1.-u.y)));
  vec3 spec=textureLod(scene,u,quality>0?1.15+abs(wave)*2.8:day<.6?1.33:0.).rgb;
  float fres=pow(max(0.,1.-abs(d.y)),2.);
  col=mix(col,spec*vec3(.77,.85,.87),coverage*(.13+.48*fres));
  col*=.98+.24*wave;
 }else if(raw.a>.04&&z<236.){
  vec3 p=pointAt(tc,depth),d=normalize(p);
  vec2 q=(p.xz+eye.xz)*1.1;
  float sheen=raw.a;
  float smoothPuddle=smoothstep(.22,.71,sheen);
  float nearWeight=1.-smoothstep(8.,34.,z);
  // Reuse the tangent plane from the occlusion reconstruction. A screen
  // edge, passing wheel or wall must not tip the reflected road upright.
  vec3 up=vec3(0.,1.,0.);
  vec3 surface=mix(up,plane,smoothstep(.907,.994,plane.y)*(1.-smoothstep(32.,85.,z)));
  vec2 slope=vec2(noise(q*4.),noise(q*5.31+23.))-.5;
  slope*=mix(.031,.007,smoothPuddle);
  slope+=(noise(q*1.83)-.5)*vec2(.012,.023);
  if(quality>0&&rain>.01&&interior<.01&&z<34.&&sheen>.16){
   vec2 wave=rings(q*1.18,.98*time)+rings(q*1.36+.56,time*1.447);
   slope+=wave*rain*.266*nearWeight*smoothstep(.16,.71,sheen);
  }
  vec3 n=normalize(surface+vec3(slope.x,0.,slope.y));
  vec3 r=reflect(d,n);
  float hit=0.;vec3 ref=vec3(0.);
  vec4 projected=vp*vec4(r,0.);
  if(quality>0){
   // Homogeneous stepping needs just one matrix product per ray.
   // Bracket and refine the first crossing on a sloped or wet surface.
   vec3 start=vec3((tc*2.-1.)*z,z),delta=projected.xyw;
   float ds=max(.063,z*.035);
   float jitter=hash(gl_FragCoord.xy+float(max(temporalPhase,0))*.7161);
   float t=ds*(1.+jitter),lo=0.;
   int steps=quality==1?17:quality==2?23:29;
   // A damp, rough surface has no sharp long-range reflection. Stop
   // short and let the existing low-frequency fallback carry the sky.
   if(sheen<.112)steps=min(steps,10);
   float growth=quality==1?1.235:quality==2?1.186:1.146;
   for(int i=0;i<29;i++){
    if(i>=steps)break;
    vec3 h=start+t*delta;
    vec2 u=h.xy/h.z*.5+.5;
    if(h.z<=0.||min(u.x,u.y)<.001||max(u.x,u.y)>.999)break;
    float sampleZ=linearDepth(textureLod(depthTex,u,0.).x);
    float dz=h.z-sampleZ;
    if(dz>.015&&dz<max(.27,ds*1.36)&&sampleZ>z-.04){
     if(quality>=2){
      float hi=t;
      for(int pass=0;pass<3;pass++){
       float stepT=(lo+hi)*.5;
       vec3 j=start+stepT*delta;
       vec2 probe=j.xy/j.z*.5+.5;
       float gap=j.z-linearDepth(textureLod(depthTex,probe,0.).x);
       if(gap>.01){hi=stepT;u=probe;}else lo=stepT;
      }
     }
     float blur=clamp(log2(1.+t*mix(.39,.103,smoothPuddle))+.36*(1.-smoothPuddle),0.,3.2);
     ref=textureLod(scene,u,blur).rgb;
     hit=smoothstep(.0,.076,min(min(u.x,1.-u.x),min(u.y,1.-u.y)));break;
    }
    lo=t;t+=ds;ds*=growth;
   }
  }
  vec2 mir=projected.xy/max(.02,projected.w)*.5+.5;
  float edge=smoothstep(-.05,.14,min(min(mir.x,1.-mir.x),min(mir.y,1.-mir.y)));
  vec3 distant=textureLod(scene,clamp(mir,vec2(.002),vec2(.998)),quality>0?3.2:day<.6?1.62:0.).rgb;
  ref=mix(mix(col,distant,edge),ref,hit);
  float grazing=1.-clamp(abs(dot(n,d)),0.,1.);
  float fresnel=.196+.788*grazing*grazing;
  float reflectivity=sheen*fresnel*(1.-smoothstep(152.,236.,z));
  // Mix reflected energy before the film curve, retaining aggregate
  // contrast in the dark part of a reflection.
  col=sqrt(mix(col*col,ref*ref,reflectivity));
 }
 if(quality>0){
  if(quality>=2){
   vec3 core=scatter(tc,.84);
   vec3 aura=scatter(tc,2.38);
   vec3 haze=scatter(tc,4.14);
   vec3 glow=core*.57+aura*.286+haze*.144;
   float amount=weather==5?.212:mix(.144,.061,day);
   if(lens==3){
    glow+=(core*.27+aura*.13)*vec3(1.,.382,.16);
    amount*=1.24;
   }
   col=sqrt(col*col+glow*amount*(hdr==1?1.:2.1));
  }else{
  vec3 bloom=max(vec3(0.),textureLod(scene,tc,2.).rgb-.78)*.32;
  bloom+=max(vec3(0.),textureLod(scene,tc,4.).rgb-.71)*.20;
  bloom+=max(vec3(0.),textureLod(scene,tc,6.).rgb-.59)*.153;
  col+=bloom*(hdr==1?.88:1.18);
  }
 }else if(day<.6){
  vec3 inner=textureLod(scene,tc,1.74).rgb;
  vec3 broad=textureLod(scene,tc,3.98).rgb;
  vec3 glow=max(vec3(.0),inner-.564)*.28+max(vec3(.0),broad-.387)*.109;
  col=sqrt(col*col+glow*glow+glow*.206);
 }
 if(quality==0&&rain>.0&&interior<.99){
  // Stagger the velocity, length and phase between neighbouring drops.
  // This fallback runs on devices without the overhead depth pass.
  vec2 p=tc*vec2(139.,9.1);
  p.x+=p.y*(.69+.043*sin(time*.78));
  float lane=hash(vec2(floor(p.x),19.7));
  p.y+=lane*47.+time*(6.2+lane*4.9);
  float v=hash(floor(p));
  float a=abs(fract(p.x)-(.20+.61*fract(17.2*v)));
  float tail=fract(p.y)*mix(1.14,2.51,lane);
  float streak=smoothstep(.71,1.,v)*(1.-smoothstep(.03,.13,a));
  float visible=smoothstep(.31,2.6,linearDepth(depth))*smoothstep(.0,.11,tail)*(1.-smoothstep(.14,1.,tail));
  col+=vec3(.105,.129,.15)*streak*visible*rain*(1.-interior);
 }
#ifdef STREET_MIST
 if(mistCount>0){
  vec3 mist=lampMist(pointAt(tc,depth),rain);
  col=sqrt(col*col+mist);
 }
#endif
 col=max(col,vec3(.0));
 if(adapted!=0){
  float eyeGain=dot(texelFetch(meter,ivec2(0),0).rg,vec2(256.,1.))/257.;
  // The lens favours structure in darker local surfaces, leaving neon
  // cores, the cloud deck and very distant silhouettes close to nominal.
  float toe=1.-smoothstep(.136,.547,luminance(col));
  float range=1.-.83*smoothstep(82.,593.,z);
  float night=1.-smoothstep(.078,.52,day);
  col*=1.+toe*range*night*(.043+.514*eyeGain)*(1.-interior);
 }
 if(quality>0)col=film(col);
 else col=col*(1.07+.19*col)/(1.+.22*col+.14*col*col);
 if(weather==5&&interior<.99){
  float t=smoothstep(.04,.77,luminance(col));
  vec3 grade=mix(vec3(.94,1.012,1.071),vec3(1.043,1.009,.963),t);
  col=(col*grade-.245)*1.09+.245;
  col=mix(vec3(luminance(col)),col,1.088);
 }
 vec2 v=tc-.5;
 col*=1.-.36*dot(v,v);
 if(temporalPhase<0)col+=(hash(tc/pixel)-.5)*.013;
 frag=vec4(col*fade,1.);
}
