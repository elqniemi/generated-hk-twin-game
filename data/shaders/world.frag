in vec3 P,N,C;
in vec2 uv;
in float E;
flat in int M;
uniform bool transformed;
out vec4 frag;
uniform sampler2DArray lampField;
float streetGlow(vec2 p){
 vec2 a=p/65536.+.5,b=(p-vec2(960.))/12288.+.5,c=(p-vec2(256.,2992.))/4096.+.5;
 float fb=1.-smoothstep(.41,.498,max(abs(b.x-.5),abs(b.y-.5)));
 float fc=1.-smoothstep(.39,.498,max(abs(c.x-.5),abs(c.y-.5)));
 float x=texture(lampField,vec3(a,0.)).r;
 float y=texture(lampField,vec3(b,1.)).r;
 float z=texture(lampField,vec3(c,2.)).r;
 return mix(mix(x,y,fb),z,fc);
}
uniform sampler2D letters,windows,landmark,landscape;
uniform sampler2DArray frontage;
uniform float inner;
uniform int inside,numLights,numHoles;
uniform vec4 lights[24],power[24];
uniform vec2 shopAxis[24];
uniform uvec3 lightMasks[16];
uint lightsAt(vec3 delta){
 if(numLights<=4)return (1u<<uint(numLights))-1u;
 ivec3 cell=ivec3(clamp(delta*vec3(.25,.5,.25)+8.,0.,15.));
 return lightMasks[cell.x].x&lightMasks[cell.y].y&lightMasks[cell.z].z;
}
uniform int doorCount;
uniform vec4 doors[24];
uniform vec4 holes[24],limits[24];
uniform mat4 object;
uniform sampler2DShadow solarDepth,zenithDepth;
uniform vec3 sun,lightCenter;
uniform mat4 solarVP,zenithVP;
uniform float pcfStep,rain,lampTexel;
// Perspective down a street lamp's -Y axis. Its camera has a near
// plane of 3/8 m, a 24 m far plane, and a 2.4:1 horizontal slope.
// Small receiver bias and a bounded soft edge keep the sockets clean.
float lampVisibility(vec3 d,vec3 n,float slot){
 d-=n*.037;
 if(d.y<=.39)return 1.;
 vec2 local=vec2(-d.x,d.z)*(.5/2.4)/d.y;
 float edge=smoothstep(.442,.492,max(abs(local.x),abs(local.y)));
 if(edge>=1.)return 1.;
 vec2 tile=vec2(mod(slot,2.),floor(.5*slot));
 vec3 q=vec3((local+.5+tile)*.5,(64./63.)*(1.-.375/d.y)-.00044);
 vec3 a=vec3(.39,.87,0.)*lampTexel;
 vec3 b=vec3(a.y,-a.x,0.);
 float v=texture(solarDepth,q+a)+texture(solarDepth,q-a)
        +texture(solarDepth,q+b)+texture(solarDepth,q-b);
 return mix(.085+.22875*v,1.,edge);
}
uniform int shaded;
uniform sampler3D probeField;
uniform vec3 volumeOrigin,volumeScale;
// Horizontal axis and strength of a fitted room's local light volume.
// Its shelves remain in the same grid at any street orientation.
uniform vec3 shopLight;
vec4 bouncedLight(vec3 n){
 if(volumeScale.x<=0.)return vec4(0.);
 // Normal bias selects the air side of the surface. The data layout
 // keeps ground rows contiguous in memory (texture axes X, Z, Y).
 vec3 uvw=(P+n*1.04-volumeOrigin)*volumeScale;
 vec3 edge=min(uvw,1.-uvw);
 float fade=smoothstep(.02,.19,min(edge.x,min(edge.y,edge.z)));
 if(fade==0.)return vec4(0.);
 // The top plane contains a local grade survey. Keep even the highest
 // irradiance sample a half texel inside the last light plane.
 float depth=float(textureSize(probeField,0).z);
 uvw.y=min(uvw.y*(depth-1.),depth-1.5)/depth;
 vec4 sampleLight=textureLod(probeField,uvw.xzy,0.);
 vec3 rgb=sampleLight.rgb/max(.075,sampleLight.a);
 return vec4(rgb*rgb,fade*smoothstep(.055,.41,sampleLight.a));
}
// A 1 m lattice, anchored to the same streets as the light field. Linear
// interpolation of the signed wall distance gives a much narrower shadow
// than a mask. The wall is still present when it falls outside the frame.
float wallFoot(float range,bool horizontal,inout vec3 colour,inout float rough,inout float shine){
 vec2 local=(P.xz-volumeOrigin.xz)*volumeScale.xz*2.-1.;
 float strength=(1.-smoothstep(8.,15.,range))*
                (1.-smoothstep(.42,.49,max(abs(local.x),abs(local.y))));
 if(strength<=0.)return 1.;
 vec4 survey=textureLod(probeField,vec3(local+.5,1.),0.);
 float level=dot(survey.rg,vec2(256.,1.))/257.;
 if(level<.003||level>.997)return 1.;
 float height=P.y-volumeOrigin.y-level/volumeScale.y;
 float offset=survey.b*4.-2.;
 float recess=survey.a;
 // Ignore roofs, elevated walkways, platforms and the face of the next
 // building across the lane. A recessed door can lie inside the outline.
 if(horizontal){
  strength*=1.-smoothstep(.29,.64,abs(height));
  if(strength<=0.||offset>1.55)return 1.;
  float gap=max(0.,offset-.058);
  float toe=1.-smoothstep(.006,.29,gap);
  float edge=1.-smoothstep(.08,1.24,gap);
  vec2 q=P.xz+seed*.4;
  float dirt=texture(surfaces,vec3(q*.538,13.)).g;
  float damp=clamp(.19+.57*wet+.25*dirt,0.,1.);
  float stain=strength*edge*damp*smoothstep(.15,.83,dirt+.25*noise(q*4.5));
  colour*=1.-stain*vec3(.195,.161,.181);
  rough=mix(rough,.43,stain*.61);
  shine*=1.-toe*strength*.46;
  return 1.-strength*(.33*toe+.18*recess*edge);
 }
 if(height<-.38||height>2.65||abs(offset)>1.48)return 1.;
 strength*=1.-smoothstep(.51,1.48,abs(offset));
 vec2 face=vec2(dot(P.xz,vec2(N.z,-N.x)),P.y);
 float wash=noise(P.xz*.726+seed);
 float streak=noise(face*vec2(6.7,.43)+wash*.72);
 float mineral=texture(surfaces,vec3(face*vec2(.377,.235),13.)).r;
 float chip=texture(surfaces,vec3(face*vec2(1.48,1.12),12.)).r;
 float age=clamp(.23+.53*wash+.56*(mineral-.39),.16,1.);
 float falloff=1.-smoothstep(.24,2.65,height);
 float wick=.103+.34*age+streak*streak*.219+.23*(chip-.43);
 float damp=1.-smoothstep(-.072,.128,height-wick);
 float chalk=(1.-smoothstep(.014,.093,abs(height-wick)))*smoothstep(.3,.72,chip);
 float runs=smoothstep(.49,.796,streak+.38*(mineral-.44));
 float stain=strength*age*(.49+.51*wet);
 colour*=1.-stain*(damp*vec3(.29,.238,.253)+falloff*runs*vec3(.151,.123,.131));
 colour+=vec3(.086,.082,.064)*chalk*age*strength;
 rough=mix(rough,.396,stain*damp*.86);
 float toe=1.-smoothstep(.065,.392,height);
 return 1.-strength*(.39*toe+.15*falloff*recess);
}
vec3 visibility(vec3 n,float diff,float dist){
 if(shaded==0||dist>202.)return vec3(1.);
 vec3 p=P-lightCenter;
 vec3 q=(solarVP*vec4(p+n*pcfStep*123.,1.)).xyz*.5+.5;
 q.z-=.000027+.000029*(1.-diff);
 float fade=smoothstep(.363,.489,max(abs(q.x-.5),abs(q.y-.5)));
 float lit=1.;
 if(shaded==1&&fade<1.&&diff>.001){
  vec2 stepA=vec2(.932,.407)*pcfStep;
  vec2 stepB=vec2(-stepA.y,stepA.x);
  float a=texture(solarDepth,q+vec3(stepA,0.))+texture(solarDepth,q-vec3(stepA,0.));
  a+=texture(solarDepth,q+vec3(stepB,0.))+texture(solarDepth,q-vec3(stepB,0.));
  lit=mix(a*.25,1.,fade);
 }
 // Approximate the visible sky over a street with samples heading
 // towards the horizon. Each ring tests a higher point on an ascending
 // ray. Weight the azimuth towards the hemisphere faced by a vertical wall.
 vec3 u=(zenithVP*vec4(p+n*.43,1.)).xyz*.5+.5;
 float skyfade=smoothstep(.316,.479,max(abs(u.x-.5),abs(u.y-.5)));
 u.z-=.000346;
 float openSky=texture(zenithDepth,u);
 float visibility=openSky*1.5;
 float weight=1.5;
 vec2 v=vec2(.807,.591);
 float s=quality>=2?1./218.:1./162.;
 vec2 outward=(zenithVP*vec4(n,0.)).xy/(2.*s);
 int rays=quality>=3?23:quality>=2?15:9;
 for(int k=0;k<23;k++){
  if(k>=rays)break;
  float t=(float(k)+.4)/float(rays);
  float sweep=.34+20.*t*t;
  float rise=.29+sweep*(1.56-.95*t);
  float a=clamp(1.+1.47*dot(outward,v),.024,2.);
  visibility+=a*texture(zenithDepth,u+vec3(v*sweep*s,-rise/1410.));
  weight+=a;
  v=mat2(-.73737,.67549,-.67549,-.73737)*v;
 }
 return vec3(lit,mix(visibility/weight,1.,skyfade),mix(openSky,1.,skyfade));
}
// Fixed beads and slower runnels in vertical pane coordinates, in metres.
// The tilt displaces the reflected street only. The transparent buffer
// continues to reveal the aisle behind the sliding pane.
vec3 paneWater(vec2 metres,float distanceToLens,bool facade){
 if(quality<2||rain<.03||distanceToLens>13.)return vec3(0.);
 vec2 footprint=fwidth(metres);
 float pixel=max(footprint.x,footprint.y);
 float fade=(1.-smoothstep(.004,.023,pixel))*(1.-smoothstep(5.,13.,distanceToLens))*rain;
 // A slightly oblique lattice avoids aligning the wall droplets with
 // transoms. Larger beads stretch as they begin to run down the pane.
 vec2 grid=facade?vec2(metres.x-.217*metres.y,metres.y+.217*metres.x)*vec2(35.,32.):metres*vec2(23.,19.);
 vec2 tile=floor(grid);
 float site=hash(tile+seed);
 vec2 center=facade?.145+.71*vec2(hash(tile.yx+.729),hash(tile+4.916)):
                    vec2(site,hash(tile.yx+1.62))*.56+.22;
 vec2 delta=(fract(grid)-center)*vec2(1.,.876);
 float width=clamp(pixel*14.,.012,.154);
 float size=.046+.082*hash(tile-2.85);
 if(facade){
  float mass=hash(tile+9.333);
  size=.044+.101*mass*mass;
  delta.y*=1.26-.539*mass;
  delta.x+=delta.y*(.18*site-.09);
  width=clamp(pixel*21.,.009,.216);
 }
 float drop=(1.-smoothstep(size-width,size+width,length(delta)))*smoothstep(.37,.84,site);
 if(facade)drop*=min(1.,size/max(.004,width));
 // A drop accelerates down a small meandering trail. Randomize speed
 // per strip. The return is outside the profile, so it has no visible jump.
 float lane=floor(metres.x*11.);
 float q=hash(vec2(lane,seed+7.13));
 float y=metres.y*1.89+q*7.;
 float age=time*(.097+.127*q);
 float trace=fract(metres.x*11.)-.26-.48*q+.028*sin(6.11*y+q)+.019*sin(21.*y-5.*q);
 float head=fract(y-age+.037*sin(age*6.28318+q)-.5)-.5;
 if(facade)trace+=sin(y*14.+lane)*.014;
 float run=length(vec2(trace,head*4.18));
 float bead=(1.-smoothstep(.053-width*.53,.069+width*.53,run))*smoothstep(.24,.73,q);
 float trail=exp(-abs(trace)*57.)*smoothstep(-.4,-.01,head)*(1.-smoothstep(-.015,.016,head))*smoothstep(.24,.73,q);
 vec2 tilt=drop*delta/max(size,.02)+bead*vec2(trace,head*3.1)*12.;
 float glint=drop*(.28+max(0.,-.66*tilt.y-.4*tilt.x))+.68*bead+.22*trail;
 if(facade){
  float highlight=clamp(dot(tilt,vec2(-.474,-.88)),0.,1.);
  glint=drop*(.059+highlight*highlight*1.14)+bead*(.19+.57*highlight)+.118*trail;
 }
 return fade*vec3(tilt,glint);
}
vec3 paneWater(vec2 metres,float distanceToLens){
 return paneWater(metres,distanceToLens,false);
}
float seam(vec2 st,float scale){
 vec2 p=abs(fract(st)-.5);
 vec2 w=clamp(fwidth(st)*.65,.0001,.48);
 vec2 v=smoothstep(.5-scale-w,.5-scale+w,p);
 return max(v.x,v.y);
}
// The colour atlases are encoded display values. Evaluate diffuse and
// microfacet reflection in linear light and encode once after illumination.
// Smith's correlated masking term keeps the long grazing lobe on wet roads.
vec3 microfacet(vec3 n,vec3 v,vec3 l,vec3 f0,float roughness){
 float nl=dot(n,l);
 if(nl<=0.)return vec3(0.);
 float nv=max(.025,dot(n,v));
 vec3 h=normalize(v+l);
 float nh=clamp(dot(n,h),0.,1.);
 float vh=clamp(dot(v,h),0.,1.);
 float alpha=max(.042,roughness*roughness);
 float a2=alpha*alpha;
 float den=nh*nh*(a2-1.)+1.;
 float visibility=.5/(nl*sqrt(nv*nv*(1.-a2)+a2)+nv*sqrt(nl*nl*(1.-a2)+a2)+.0001);
 vec3 fresnel=f0+(vec3(1.)-f0)*pow(1.-vh,5.);
 return fresnel*visibility*nl*a2/(den*den+.00002);
}
void main(){
 vec3 delta=eye-P;
 float dist=length(delta);
 vec3 v=delta/max(.001,dist);
 vec3 n=normalize(N);if(dot(v,n)<0.)n=-n;
 if(M==88){
  vec2 q=uv*2.-1.;
  float d2=dot(q,q);
  float spot=exp(-54.*d2);
  float veil=.329*exp(-7.3*d2);
  float ray=.057*exp(-abs(q.y)*38.-abs(q.x)*2.6);
  frag=vec4(C*(1.4+.84*spot),clamp(E*(spot+veil+ray),0.,1.));
  return;
 }
 if(M==73){
  float reflectance=.034+.22*pow(max(0.,1.-abs(dot(v,n))),4.);
  vec3 sheen=mix(C,vec3(.85,.89,.95),reflectance);
  frag=vec4(sheen,clamp(E+reflectance,.039,.92));return;
 }
 if(inside==0&&dist<53.){
  if(hasStationMask!=0&&dist<31.&&inStation(P))discard;
  for(int i=0;i<24;i++){
   if(i>=numHoles)break;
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
 if(M==61){
  float t=clamp(uv.y,0.,1.);
  float a=abs(uv.x)/(.38+.62*t);
  float mask=(1.-smoothstep(.0,.97,a))*(1.-smoothstep(.0,1.,t));
  float grit=texture(surfaces,vec3(P.xz*.691,11.)).g;
  frag=vec4(C*(.89+.31*grit),mask*E*(1.-day*.88)*(.54+wet*.52));
  return;
 }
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
   if(off.y>-.1&&off.y<2.22&&length(off.xz)<doors[d].w*.84)discard;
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
 if(M==135){
  vec3 beads=quality>=2&&rain>.03?paneWater(uv,dist):vec3(0.);
  frag=saloonPane(C,normalize(N),v,beads);return;
 }
 if(M==32||M==47){
  vec3 ray=reflect(-v,n);
  float fres=pow(max(0.,1.-abs(dot(v,n))),3.);
  vec3 booth=vec3(.11,.166,.197)+vec3(.146,.19,.201)*max(0.,ray.y);
  float lamps=smoothstep(.957,.996,sin(ray.y*25.+sin(ray.z*3.35))) * smoothstep(.08,.51,ray.y);
  vec2 pane=P.xz+P.yy;
  float smudge=quality>0?.06*noise(pane*6.)+.012*noise(pane*32.):.028;
  vec3 light=mix(C,booth,.54)+vec3(.44,.54,.56)*lamps;
  float opacity=(M==47?.09:.124)+.37*fres+.11*lamps+smudge;
  if(M==47&&E>.5){
   // Low-iron glazing at observation height. Keep the view through to
   // the harbour. Only the exposed windscreen receives rain directly.
   vec2 glass=vec2(dot(P.xz,vec2(N.z,-N.x)),-P.y);
   vec3 beads=E>1.5?paneWater(glass,dist):vec3(0.);
   light=mix(C,booth,.54)+vec3(.59,.744,.937)*beads.z;
   opacity=min(.72,.022+.348*fres+.18*smudge+.435*beads.z);
  }else if(M==47&&E<-.5){
   ivec3 hint=ivec3(floor(C*255.+.5));
   vec4 survey=vec4(float(hint.x>>1),float(hint.y)*2.,float(hint.z),float(hint.x&1));
   vec3 beads=paneWater(uv,dist);
   if(dot(N,v)>0.){
    vec3 street=reflectedStreet(windows,P,n,v,survey,beads.xy*.095,dist);
    vec3 glow=bouncedLight(n).rgb;
    light=street*(.96+.34*fres)+vec3(.035,.047,.051)+glow*.23;
   }else{
    // At night a shop window seen from inside picks up the ceiling
    // battens. Keep the outside world visible through the gaps.
    light=booth+vec3(.91,.934,1.)*lamps;
   }
   opacity=.083+.416*fres+smudge*.61+lamps*.082;
   light+=vec3(.51,.694,.803)*beads.z;
   opacity=min(.78,opacity+beads.z*.5);
  }
  frag=vec4(light,opacity);return;
 }
 vec3 albedo=C,windowsAtNight=vec3(0.);
 float rough=.82,shine=0.,emit=E,ao=1.;
 vec2 st=uv;
 bool exterior=inside==0;
 bool road=M==0||M==11||M==56||M==57;
 bool rigid=M==57&&E< -23.5;
 bool floorMat=M==6||M==5;
 bool sidewalk=M==1||M==31||(exterior&&M==12&&n.y>.81)||(M>=53&&M<=55);
 if(M>=48&&M<=51){
  vec3 ray=transpose(mat3(object))*reflect(-v,n);
  vec3 local=transpose(mat3(object))*(P-object[3].xyz);
  float fres=pow(max(0.,1.-abs(dot(v,n))),3.);
  vec3 localN=transpose(mat3(object))*n;
  // The train itself is a rectangular light probe. Reflections follow the
  // ceiling tubes, seat backs and side windows as the camera moves.
  float tt=clamp((2.46-local.y)/max(.016,ray.y),0.,10.);
  float tx=(sign(ray.x)*1.455-local.x)/(abs(ray.x)<.001?.001:ray.x);
  float ceiling=step(tt,tx)*smoothstep(.0,.11,ray.y);
  vec3 wall=local+ray*clamp(tx,0.,12.);
  vec3 roof=local+ray*tt;
  float lamp=1.-smoothstep(.081,.21,abs(abs(roof.x)-.802));
  float window=smoothstep(.72,1.04,wall.y)*(1.-smoothstep(1.71,2.1,wall.y));
  float vertical=smoothstep(.028,.079,abs(fract(wall.z/2.16)-.5));
  vec3 cabin=mix(vec3(.593,.611,.607),vec3(.11,.144,.171),window*vertical);
  cabin=mix(vec3(.207,.222,.234),cabin,smoothstep(.0,.53,wall.y));
  cabin=mix(cabin,vec3(.603,.627,.624)+vec3(.57,.597,.61)*lamp,ceiling);
  float gloss=pow(max(0.,dot(normalize(ray+vec3(.0,.1,.0)),vec3(.0,1.,.0))),20.);
  if(M==48){
   float grime=texture(surfaces,vec3(vec2(local.x+local.z,local.y)*vec2(.78,1.96),9.)).r;
   float hair=(hash(floor(vec2(local.x+local.z,local.y)*vec2(23.,873.)))-.5);
   vec3 tint=C*(.52+.22*grime+.032*hair);
   albedo=mix(tint,cabin,.46+.32*fres)+.11*gloss+.052*localN.y;
   rough=.27;
   emit=.273;
  }else if(M==49){
   vec3 rubber=texture(surfaces,vec3(local.xz*.741,6.)).rgb;
   albedo=C*(.61+.56*rubber);
   albedo*=1.-.39*smoothstep(.65,1.126,abs(local.x));
   shine=.094;rough=.57;
  }else if(M==50){
   albedo=mix(C,cabin,.048+.14*fres)+.045*gloss;
   albedo*=.92+.094*max(0.,localN.y);
   rough=.386;emit=.058;
  }else{
   albedo=mix(vec3(.064,.063,.043),C,step(.49,fract(uv.y*18.-uv.x*.48*E)));
   emit=.218;rough=.59;
  }
 }else if(transformed&&M>=77&&M<=79){
  // The movable Macchina chassis uses the gallery's enamel, tyre and
  // carbon IDs. Its clear coat picks up the sky, lamps and sun on the road.
  vec3 ray=reflect(-v,n);
  float edge=pow(1.-clamp(dot(n,v),0.,1.),4.);
  if(M==77){
   rough=.262;shine=.027;
   vec3 tint=mix(vec3(.10,.12,.15),sky(ray),smoothstep(-.012,.62,ray.y));
   albedo=mix(C,tint,.019+.123*edge);
  }else{
   rough=M==78?.73:.39;
   float wear=texture(surfaces,vec3(uv*7.3,11.)).r;
   albedo*=.81+.38*wear;
  }
 }else if(M==44){
  vec3 photo=texture(landmark,uv).rgb;
  float wall=1.-smoothstep(.085,.45,abs(n.y));
  float glass=wall*smoothstep(.14,.54,photo.b);
  vec3 reflected=reflect(-v,n);
  float fres=pow(max(0.,1.-abs(dot(n,v))),3.);
  vec3 haze=mix(vec3(.09,.16,.28),vec3(.39,.642,.86),day);
  albedo=mix(photo,haze*(.68+.37*reflected.y),glass*fres*.53);
  if(E<0.){
   emit=.08-E*(1.-day);
   windowsAtNight=civicLights(P,n,v,C.r,albedo,emit);
   albedo*=mix(vec3(1.,.84,.64),vec3(1.),day);
  }else{
   windowsAtNight=surveyLights(P,n,C,E,photo)*wall;
   emit=.038+.073*day;
   albedo*=mix(vec3(.581,.625,.731),vec3(1.),day);
  }
  rough=.33;
  if(quality>=2&&dist<92.&&wall>.85)
   surveyRelief(landmark,surfaces,P,uv,C,photo,dist,n,albedo,rough);
 }else if(M==45){
  if(length(delta.xz)<inner)discard;
  skylineSurface(uv,P,n,v,C,E,albedo,windowsAtNight);
  emit=.037+.037*day;
  if(abs(n.y)>.9){
   windowsAtNight=vec3(0.);albedo=roofOrtho(P.xz,C*.82,landscape);
   emit=.017;
  }
 }else if(M==63){
  bool aligned=E<-15.5;
  int surface=aligned?0:int(-E+.5);
  emit=0.;
  bool tile=surface==4||surface==9;
  bool alloy=surface==1||surface==6;
  vec3 aggregate=texture(surfaces,vec3(P.xz*.207,3.)).rgb;
  float dirt=texture(surfaces,vec3(P.xz*.053,13.)).r;
  vec3 coating=C*(.52+.64*aggregate+.25*dirt);
  float detail=1.-smoothstep(27.,122.,dist);
  if(alloy){
   float phase=uv.x*5.82;
   float fade=1.-smoothstep(.2,.8,fwidth(phase));
   float slope=sin(phase*6.2832)*fade;
   vec2 alongFace=vec2(dFdx(uv.y),dFdy(uv.y));
   vec3 tangent=dFdx(P)*alongFace.y-dFdy(P)*alongFace.x;
   float orientation=sign(dot(vec2(dFdx(phase),-dFdy(phase)),alongFace.yx));
   n=normalize(n+tangent/max(.000001,length(tangent))*orientation*slope*.173);
   coating*=1.+.129*slope-.24*seam(vec2(uv.x*1.17,uv.y*.27),.019);
   rough=.36;shine=.42;
  }else if(tile){
   vec2 courses=uv*vec2(3.21,4.1);
   courses.x+=.45*floor(courses.y);
   coating*=1.+detail*(.19*hash(floor(courses))-.31*seam(courses,.042)-.14*fract(courses.y));
   rough=.59;
  }else if(surface==3){
   coating=mix(coating,sky(reflect(-v,n)),.54)*(1.-.44*seam(uv*vec2(1.2,.53),.063));
   shine=.77;rough=.22;
  }else if(aligned&&quality>0&&detail>.002){
   roofDeck(surfaces,details,P,uv,C,max(0.,-E-16.),detail,n,coating,rough,shine);
  }else{
   coating*=1.-.13*seam(P.xz/4.2,.008)*detail;
   rough=.74-.32*wet;shine=.23*wet;
  }
  albedo=coating;
  if(surface==0)albedo=mix(coating,roofOrtho(P.xz,coating,landscape),smoothstep(20.,132.,dist));
 }else if(M==46){
  // At skyline distances submerged contours and the sea can share
  // a depth bin. Keep the terrain out of the cached water silhouette.
  if(P.y<.665&&eye.y>.69)discard;
  vec2 loc=(P.xz+vec2(35000.,28000.))/vec2(64000.,48000.);
  vec3 image=mapDetail(P.xz,texture(landscape,loc).rgb);
  // DOPM100 includes the skylight and atmospheric veil of the original
  // photograph. Remove that cyan cast before applying the simulated sky.
  vec3 ground=max(vec3(.018),image*vec3(1.13,.955,1.008)-vec3(.062,.119,.153));
  float vegetation=smoothstep(.025,.132,P.y*.00072+image.g-image.r-.23*image.r);
  vec2 q=P.xz;
  float canopy=.36*noise(q*.016)+.41*noise(q*.084)+.23*noise(q*.267);
  float relief=clamp(.24+.78*n.y,.26,1.);
  vec3 hill=mix(ground*vec3(.8,1.,.86),vec3(.073,.151,.093),vegetation*.46);
  hill*=.38+1.17*canopy;
  vec3 urban=ground*vec3(.86,.917,1.015)*(.56+.72*noise(q*.05));
  albedo=mix(urban,hill,vegetation)*1.12*relief;
  if(max(image.r,max(image.g,image.b))>.957)albedo=vec3(.114,.205,.117)*(.57+canopy*.74);
  emit=.023;rough=.979;
 }else if(M>=34&&M<=38){
  natureMaterial(M,uv,P,N,dist,n,albedo,rough);
  if(M==34){
   // A photograph of many leaves has no single half vector. The crown
   // gets soft hemispherical light and little coherent specular return.
   rough=.97;
   n=normalize(n*vec3(.69,.86,.69)+vec3(0.,.36,0.));
   albedo*=vec3(.915,1.052,.96);
  }
 }else if(M==105){
  // The lens remains a visible opal diffuser in daylight. Emission and
  // its direct and indirect pools follow the same twilight cut-off.
  float strength=1.-smoothstep(.15,.6,day);
  albedo=mix(vec3(.596,.632,.644),C,strength);
  emit=E*strength*1.87;
  rough=.28;
 }else if(M>=90&&M<=104){
  walkingSurface(M,uv,P,-E,dist,exterior?wet:0.,n,albedo,rough,shine);
  emit=max(0.,E);
 }else if(M==60){
  vec2 ground=P.xz;
  float grain=texture(surfaces,vec3(ground*.65,11.)).r;
  float wear=texture(surfaces,vec3(ground*.049,12.)).g;
  float rubber=noise(ground*1.98);
  albedo=C*(.551+.357*grain+.284*wear+.109*rubber);
  rough=.73-.36*wet;
  shine=.23*wet;
 }else if(M==62){
  vec2 p=P.xz;
  vec2 ripple=vec2(noise(p*2.7+time*.62),noise(p*6.2-time*.36))-.5;
  n=normalize(n+vec3(ripple.x,0.,ripple.y)*.265);
  vec2 floorUV=p*6.+ripple*.29;
  float grout=seam(floorUV,.026);
  float caustic=.5+.5*sin(p.y*15.3+7.*noise(p*2.93+time*.35)+3.*sin(p.x*7.9+time));
  albedo=mix(C*(.73+.16*grout+.32*caustic),sky(reflect(-v,n)),.13+.44*pow(1.-abs(dot(n,v)),4.));
  rough=.091;shine=.94;emit=.123;
 }else if(M==52){
  vec2 q=P.xz;
  float grit=texture(surfaces,vec3(q*.853,11.)).r;
  float scatter=.36*noise(q*8.7)+.22*noise(q*41.4)+.44*grit+.18*hash(floor(q*64.));
  float abrasion=1.-smoothstep(.32,.454,scatter);
  albedo=C*(.734+.33*grit)*mix(1.,.66,abrasion);
  rough=.68-.25*wet;
  shine=.18*wet;
 }else if(M<16||M==31||(M>=53&&M<=57)){
  int layer=rigid?23:M==31?1:M>=53?M-37:M;
  vec2 stepX=dFdx(st),stepY=dFdy(st);
  float footprint=(road||sidewalk)?.778:1.;
  vec3 tex=textureGrad(surfaces,vec3(st,float(layer)),stepX*footprint,stepY*footprint).rgb;
  vec3 det=textureGrad(details,vec3(st,float(layer)),stepX,stepY).rgb;
  rough=det.z;
  if(dist<85.&&quality>0){
   vec3 tangent=abs(n.y)>.8?vec3(1,0,0):normalize(cross(vec3(0,1,0),n));
   vec2 slope=(det.xy-.5)*(road?1.9:.7);
   n=normalize(n+(tangent*slope.x+cross(tangent,n)*slope.y)*(1.-smoothstep(42.,85.,dist)));
  }
  albedo*=tex*1.35;
  if(M==9&&inside==1){albedo=C*(.52+.08*tex.g-.17*seam(st*vec2(4.,15.),.075));}
  if(M==7){
   vec2 p=uv*21.;
   albedo=C*(.71+.2*tex.g+.13*hash(floor(p))-.3*seam(p,.028));rough=.28;
  }
  if(floorMat){
   albedo=C*(.46+.6*tex.g-.21*seam(uv*5.,.006));
   shine=.28;rough=.35;
  }
  if(inside==1)fitoutMaterial(M,uv,v,C,tex,E,n,albedo,rough,shine);
  if(road||sidewalk){
   vec2 q=P.xz+seed*.8;
   if(road&&!rigid){
    // Break the repeating tile with a second, rotated scan at a different
    // physical scale and broad variation in aggregate colour.
    vec2 other=mat2(.844,.536,-.536,.844)*(q*.311);
    float mixPatch=smoothstep(.33,.69,noise(q*.092+.27*noise(q*.29)));
    vec3 second=texture(surfaces,vec3(other,19.)).rgb;
    float grit=texture(surfaces,vec3(P.xz*1.73,11.)).g;
    albedo=mix(albedo,C*second*1.28,mixPatch*(M==57?.32:.45));
    albedo*=.829+.233*grit+.178*noise(q*.4);
    if(M==57)albedo*=1.-.15*seam(P.xz*vec2(.34,.181),.0035);
   }else if(M>=53)albedo*=.853+.27*noise(P.xz*.54);
   float carrier=texture(surfaces,vec3(q*.048,11.)).r;
   // Aggregate and grade break the film of water. Standing water
   // collects in local hollows and along the measured drainage edge.
   bool channel=M==12&&E< -16.;
   float wetSurface=noise(q*.35+.46*carrier)+.31*noise(q*1.71)+.106*noise(q*5.7);
   float gradient=1.-abs(normalize(N).y);
   float runoff=smoothstep(.00046,.013,gradient);
   float water=wetSurface-.135*det.z+.05*carrier-.23*runoff;
   float puddle=smoothstep(.724,.932,water+(channel?.29:0.))*wet*wet;
   float spall=texture(surfaces,vec3(P.xz*1.164,12.)).r;
   albedo*=(.73+.306*noise(q*.139)+.263*spall);
   if(road&&!rigid){
    float dust=texture(surfaces,vec3(q*.453,13.)).g;
    float bitumen=smoothstep(.435,.6,dust)*smoothstep(.42,.694,carrier);
    albedo=mix(albedo,albedo*vec3(.617,.592,.578),.77*bitumen);
    rough=clamp(rough+.25*(spall-.56)-.16*bitumen,.23,.91);
    albedo*=vec3(.929,.945,.94);
   }
   // Two physical scales of stone, with a different rotation from the
   // large paving scan. Removing the coarse average keeps the base colour
   // independent of render resolution and of the material's mip level.
   float relief=1.-smoothstep(9.,42.,dist);
   float grit=0.;
   if(quality>0&&relief>.0){
    vec2 chips=mat2(.844,.536,-.536,.844)*(P.xz*.696);
    vec3 scan=vec3(chips,rigid?15.:road?0.:12.);
    vec2 dx=dFdx(chips),dy=dFdy(chips);
    float high=textureGrad(surfaces,scan,dx*.79,dy*.79).g;
    float low=textureGrad(surfaces,scan,dx*5.4,dy*5.4).g;
    grit=clamp((high-low)*2.65,-.31,.27)*relief;
    albedo*=1.+grit;
    float pits=smoothstep(.075,.26,-grit);
    rough=clamp(rough-grit*.31,.18,.95);
    n=normalize(n+vec3(.39*grit,0.,-.18*grit));
    // Damp grit and the mortar between blocks interrupt the clear coat.
    float joint=road?0.:1.-smoothstep(.081,.315,tex.g);
    puddle*=1.-min(.82,.62*pits+.83*joint);
    if(road&&!rigid&&quality>=2){
     // An irregular repaired seam with a softer strip of binder on
     // either side. Use the projected footprint for sub-pixel coverage.
     float warp=noise(q*4.3)*.075+noise(q*16.3)*.028;
     float f=noise(q*vec2(.21,.62)+warp)-.486;
     float band=max(.001,fwidth(f)*.51);
     float repairArea=smoothstep(.39,.674,noise(q*.267));
     float crack=(1.-smoothstep(.001,.0027+band,abs(f)))*min(1.,.003/band)*repairArea*relief;
     float tar=(1.-smoothstep(.002,.016+band,abs(f)))*min(1.,.016/band)*repairArea*relief;
     albedo*=1.-.38*crack-.12*tar;
     rough=mix(rough,.32,tar);
     puddle*=1.-crack;
    }
   }
   albedo*=1.-.245*wet-.142*puddle;
   rough=mix(max(rough,.37),.147,puddle);
   float film=(road?.084:.064)*(.74+.45*spall);
   shine=film*wet+(.31+.255*carrier)*puddle;
   shine*=clamp(1.+grit*1.13,.53,1.11);
   if(abs(N.y)>.675)n=normalize(mix(n,normalize(N)*sign(N.y),.8*puddle));
   if(rigid){
    emit=0.;
    concreteLane(uv,P,dist,n,albedo,rough,shine);
   }
  }
  if(M==10||M==31){
   vec3 image=mapDetail(P.xz,texture(landscape,(P.xz+vec2(35000.,28000.))/vec2(64000.,48000.)).rgb);
   float m=noise(P.xz*.19);
   if(M==31){
    // Separate grass in a courtyard from hardscape using two-sided
    // chroma in the source space. Do not tint mapped roads or paving.
    vec3 aerial=(image-vec3(.056,.069,.045))/vec3(1.16,1.19,1.204);
    float green=min(aerial.g-aerial.r-.003,aerial.g-aerial.b-.011);
    float garden=smoothstep(.002,.047,green+.014*(m-.5))*
                 (1.-smoothstep(.59,.73,aerial.g));
    vec3 lawn=texture(surfaces,vec3(P.xz*.339,10.)).rgb;
    float mottling=.81+.55*noise(P.xz*.11+11.41);
    albedo=mix(albedo*.931,lawn*vec3(.426,.65,.418)*mottling,garden);
    rough=mix(rough,.957,garden);
    shine*=1.-garden;
   }
   image=max(vec3(.026),image*vec3(.95,.858,.908)-vec3(.035,.087,.11));
   if(M==10){
    rough=.945;
    albedo*=vec3(.63,.843,.836)*(.655+.411*m+.113*noise(P.xz*1.6));
   }
   float distanceFade=smoothstep(67.,284.,dist);
   rough=mix(rough,.958,distanceFade);
   shine*=1.-distanceFade;
   albedo=mix(albedo,image*vec3(.9,.934,.913)*(.64+.55*m),distanceFade*.93);
  }
 }else if(M==16&&emit<.02&&quality>=2&&dist<38.){
  // Subtle variations in painted joinery and powder-coated fittings.
  vec2 metric=abs(n.y)>.65?P.xz:vec2(P.x*n.z-P.z*n.x,P.y);
  float patina=texture(surfaces,vec3(metric*vec2(.65,.39),12.)).r;
  float grain=texture(surfaces,vec3(metric*vec2(4.4,6.1),9.)).r;
  albedo*=.88+.149*patina+.094*grain;
  rough=.46+.24*patina;
 }else if(M==107){
  neonGlass(letters,uv,E,albedo,emit);rough=.319;
 }else if(M==106){
  arcadeFinish(P,n,dist,albedo,emit);
  rough=.863;
 }else if(M==108){
  drainFinish(P,uv,E,dist,n,albedo,rough,shine);emit=0.;
 }else if(M>=148&&M<=150){
  ferrySurface(M,uv,v,n,albedo,rough,emit);
 }else if(M>=140&&M<=147){
  citizenFinish(M,uv,E,P,v,dist,n,albedo,rough);
  emit=0.;
 }else if(M>=137&&M<=139){
  vec3 local=transpose(mat3(object))*(P-object[3].xyz);
  windowsAtNight+=starFinish(M,uv,E,local,mat3(object),v,n,albedo,rough,emit);
 }else if(M==136){
  quayFinish(surfaces,P,dist,n,albedo,rough,shine);
 }else if(M>=132&&M<=134){
  marineFinish(M,uv,n,v,albedo,rough);
 }else if(M==17||M==28){
  vec3 r=reflect(-v,n);
  float fres=pow(1.-abs(dot(v,n)),3.);
  vec2 t=r.xy*vec2(62.,28.)+r.zy*vec2(16.,6.);
  vec3 env=mix(vec3(.08,.14,.21),vec3(.38,.51,.63),day)*(.42+.68*noise(floor(t)*.18));
  float sparkle=exterior?step(.98,hash(floor(t)))*.13:0.;
  if(!exterior)env=vec3(.32,.37,.38)*(.35+abs(r.y))+.45*smoothstep(.93,1.,sin(r.x*19.+r.y*8.));
  albedo=mix(albedo,env+sparkle,.43+.45*fres);
  rough=.12;emit+=.26;
 }else if(M==18){
  rough=.26;vec3 r=reflect(-v,n);
  albedo*=.69+.38*abs(r.y)+.17*sin(r.y*15.);
  if(E<-.5){
   // Fluted aluminium tread. The UV origin travels with its pallet.
   // Attenuate the ribs as soon as the grooves become subpixel.
   float x=uv.x*125.,clear=1.-smoothstep(.19,.62,fwidth(x));
   float ridge=cos(6.283185*x);
   albedo*=.89+clear*(.35*ridge+.064*cos(12.56637*x));
   rough=.45-clear*.16*ridge;emit=0.;
  }
 }else if(M==19){
  float a=texture(letters,uv).r;
  if(a<.46)discard;
 }else if(M==89){
  albedo*=texture(frontage,vec3(uv,2.)).rgb;rough=.39;
 }else if(M==20||M==22){
  vec3 tex=texture(frontage,vec3(uv,M==20?1.:0.)).rgb;
  albedo*=tex;rough=.31;
 }else if(M==21||M==23){
  vec3 water=vec3(0.);
  if(exterior&&E<-.5&&quality>=2&&rain>.03&&dist<13.){
   vec3 tangent=vec3(n.z,0.,-n.x);
   vec2 glass=vec2(dot(P,tangent),-P.y);
   water=paneWater(glass,dist,true);
  }
  facadeGlass(windows,M,uv,P,n,v,water.xy*.138,dist,albedo,emit,rough,windowsAtNight);
  if(dot(water,water)>0.){
   float rim=clamp(dot(water.xy,water.xy),0.,1.);
   n=normalize(n+vec3(n.z,0.,-n.x)*water.x*.102-vec3(0.,water.y*.102,0.));
   windowsAtNight=windowsAtNight*(1.-rim*.49)+vec3(.194,.256,.311)*water.z;
  }
 }else if(M==24){
  // The ocean needs overhead pier cover but not the complete street
  // hemisphere, brick, lamp shadow, direct sun and probe lighting loop.
  float cover=1.;
  if(shaded!=0&&dist<103.){
   vec3 zenith=(zenithVP*vec4(P-lightCenter+vec3(0.,.21,0.),1.)).xyz*.5+.5;
   float edge=smoothstep(.31,.482,max(abs(zenith.x-.5),abs(zenith.y-.5)));
   zenith.z-=.00036;
   cover=mix(.53+.47*texture(zenithDepth,zenith),1.,edge);
  }
  frag=vec4(harbourColour(P,v,dist,sun,cover),.98);
  return;
 }else if(M==25){
  // A virtual room ray beyond a real recessed pane. Intersect side walls, floor,
  // blinds and back wall at different depths as the player walks by.
  vec3 r=normalize(cross(vec3(0,1,0),N));
  vec2 ray=vec2(-dot(v,r),v.y)/max(.08,abs(dot(n,v)));
  vec2 walls=(step(vec2(0.),ray)-uv)/(ray+vec2(.0001));
  float hit=min(.84,min(walls.x,walls.y));
  vec2 q=uv+hit*ray;
  float blind=step(.8,uv.y)*.17+.12*smoothstep(.55,.95,sin(q.y*58.));
  albedo*=.64+.35*hit-.2*abs(q.x-.5)-blind;
  albedo+=vec3(.09,.13,.17)*(.5+pow(1.-abs(dot(n,v)),2.));
  emit*=1.-day*.84;
  albedo=mix(albedo,sky(reflect(-v,n)),.09+.33*day);
  rough=.13;
 }else if(M==26){
  vec2 t=uv*2.-1.;
  if(dot(t,t)>.76+noise(uv*15.)*.38)discard;
  albedo*=.68+.46*hash(floor(uv*28.));
 }else if(M==29){
  vec2 p=fract(uv*8.)-.5;
  float b=smoothstep(.24,.32,length(p));
  albedo*=.79+.2*b+.15*p.y;rough=.41;
 }
 if((M==10||M==31||M==38)&&E<-.001){
  foreshore(surfaces,details,P,N,-E,dist,n,albedo,rough,shine);
  emit=0.;
 }
 float contact=1.;
 if(exterior&&quality>=2&&volumeScale.x>0.&&dist<15.&&emit<.09){
  bool paving=(road||sidewalk||M==108)&&N.y>.72;
  bool masonry=abs(N.y)<.29&&((M>=2&&M<=5)||(M>=7&&M<=9)||M==12||M==13||M==14);
  if(paving||masonry)contact=wallFoot(dist,paving,albedo,rough,shine);
 }
 // Keep very thin paint and lettering matt. A small dielectric highlight
 // is enough to read the shape of a handrail against a similar-toned wall.
 vec3 base=max(vec3(.0),albedo);
 base*=base;
 float nv=clamp(dot(n,v),0.,1.);
 float grazing=pow(1.-nv,4.);
 float metal=M==18||M==48?.73:M==9?.27:.0;
 vec3 f0=mix(vec3(.034),base*.78,metal);
 rough=clamp(rough,.125,.98);
 float diff=max(0.,dot(n,sun));
 vec3 irradiance=vec3(0.);
 vec3 reflection=vec3(0.);
 float lampReach=1.;
 if(exterior){
  vec3 light=visibility(n,diff,dist);
  // A solid roof blocks direct rainfall. Keep the more diffuse returning
  // light of wet shoes near open edges. Reuse the zenith sample, so the
  // distinction costs no texture reads, ray casts or readbacks.
  if(shine>.0&&M!=62&&n.y>.65){
   float dry=(1.-light.z)*(1.-.52*light.y);
   if(floorMat){
    rough=mix(rough,.625,.36+.56*dry);
    shine*=.59-.31*dry;
   }else if(road||sidewalk||M==46||M==52||M==60||(M>=90&&M<=104)){
    rough=mix(rough,max(.681,rough),dry);
    shine*=1.-.902*dry;
    base*=1.+wet*.246*dry;
   }
  }
  float exposed=mix(.169,1.,light.y*(.328+.672*light.y));
  float hemi=clamp(.47+.51*n.y,-.0,1.);
  vec3 fromAbove=mix(vec3(.018,.04,.084),vec3(.391,.491,.638),day);
  vec3 fromBelow=mix(vec3(.009,.014,.026),vec3(.149,.15,.152),day);
  if(weather==4)fromAbove*=vec3(1.31,1.,.72);
  if(weather==3)fromAbove*=vec3(.76,.79,.79);
  irradiance=mix(fromBelow,fromAbove,hemi)*exposed;
  vec4 transport=bouncedLight(n);
  vec3 distantBounce=vec3(.098,.063,.041)*(1.-max(0.,n.y))*(.47+.53*light.y)*day*(1.-cloud*.7);
  irradiance+=mix(distantBounce,transport.rgb*(.82-.21*n.y),transport.a);
  reflection+=transport.rgb*transport.a*mix(f0,vec3(.37),grazing)*(1.-rough);
  vec3 direct=weather==4?vec3(1.76,.736,.232):vec3(1.69,1.48,1.27);
  float solar=shaded==2?0.:light.x*(weather==4?.88:day*day)*(1.-cloud*.942);
  irradiance+=diff*direct*solar;
  if(rough<.89&&quality>0){
   reflection+=min(vec3(5.),microfacet(n,v,sun,f0,rough))*direct*solar;
   // Small sky return from the clear coat. The wet ground also receives
   // geometrically traced local reflections in the post pass.
   vec3 reflected=reflect(-v,n);
   float viewSky=smoothstep(-.075,.66,reflected.y)*exposed;
   vec3 indirect=mix(fromBelow*.41,fromAbove,viewSky);
   reflection+=indirect*mix(f0,vec3(.53),grazing)*(1.-rough)*(.66+.26*shine);
   if(M==145)reflection+=fromAbove*viewSky*wet*(.076+.21*grazing);
  }
  // Distant pools follow the same lamp coordinates as the close mesh.
  // Local lights handle the walker's immediate surroundings.
  if(day<.6&&M!=24&&(road||sidewalk||M==46||M==10||P.y<25.)){
   float pool=streetGlow(P.xz);
   // Nearby lamp spill reaches beyond the small direct-light set. Use
   // just the measured low-frequency tail, shaded by overhead cover.
   float local=.107*mix(.28,1.,light.y);
   float weight=mix(local,1.,smoothstep(19.,59.,dist))*pow(1.-day,2.4);
   float energy=pool*pool*1.61+pool*.24;
   vec3 cityLight=vec3(1.,.607,.297)*weight*energy;
   irradiance+=cityLight*(.49+.51*max(0.,n.y));
   reflection+=cityLight*.036;
  }
  if(day<.34){
   // Diffuse sky glow reflected from wet concrete and low cloud. Under a
   // covered walk the cool upper hemisphere gives way to warmer bounce.
   float haze=(1.-smoothstep(.06,.34,day))*(.36+.64*cloud);
   float cavity=(1.-light.y)*(.63+.37*max(0.,n.y));
   irradiance+=mix(vec3(.004,.006,.009),vec3(.013,.012,.011),cavity)*haze;
  }
  if(M==46)irradiance*=.831;
  if(M==34)irradiance=mix(irradiance,fromAbove*.83,day*.36);
  if(M==44)irradiance=mix(irradiance,vec3(.155,.19,.237),.24*day);
 }else{
  irradiance=mix(vec3(.246,.263,.29),vec3(.457,.496,.535),.51+.49*n.y);
  reflection+=vec3(.108,.113,.117)*mix(f0,vec3(.52),grazing)*(1.-rough);
  if(shopLight.z>0.){
   vec3 d=P+n*.202-volumeOrigin;
   vec2 along=shopLight.xy;
   vec3 local=vec3(dot(d.xz,along),d.y,dot(d.xz,vec2(along.y,-along.x)));
   vec4 volume=textureLod(probeField,(local*volumeScale).xzy,0.);
   float strength=shopLight.z;
   lampReach=mix(1.,.51+.49*volume.a,strength);
   vec3 ambient=irradiance*(.3+.21*volume.a)+volume.rgb*volume.rgb*.868;
   irradiance=mix(irradiance,ambient,strength);
   reflection*=lampReach;
  }
 }
 if(dist<68.&&numLights>0){
  uint nearby=lightsAt(-delta);
  for(int pass=0;pass<24;pass++){
   if(nearby==0u)break;
   // The exponent of a single set bit is its exact index in both
   // GLSL 330 and ES 300. Keep the original accumulation order.
   uint bit=nearby&(~nearby+1u);
   nearby^=bit;
   int i=int(floatBitsToUint(float(bit))>>23u)-127;
   vec3 d=lights[i].xyz-P;
   float span=power[i].w;
   float aperture=1.;
   if(span>0.){
    vec2 axis=shopAxis[i];
    float front=dot(d.xz,vec2(axis.y,-axis.x));
    if(front<-.65)continue;
    float along=dot(d.xz,axis);
    d.xz-=clamp(along,-span,span)*axis;
    // The projected width and angular extent of the glass both matter.
    // Fade out round the ends of the window and behind the return wall.
    float overhang=max(0.,abs(along)-span);
    float facing=(front+.71)*inversesqrt(.71+overhang*overhang+(front+.71)*(front+.71));
    aperture=smoothstep(-.65,.24,front)*(.29+.78*facing);
    aperture*=mix(.24,1.52,(1.-day)*(1.-day));
   }
   float d2=dot(d,d),fall=max(0.,1.-d2*lights[i].w);
   if(fall<=0.)continue;
   vec3 l=d*inversesqrt(max(.001,d2));
   if(span<0.){
    float cone=l.y-.19*dot(l.xz,shopAxis[i]);
    if(cone<=.16)continue;
    aperture=smoothstep(.16,.76,cone)*(2.18-.88*cone*cone);
    // Keep an elongated pool along the kerb, with almost no upward
    // spill through the weatherproof back of the fixture.
    aperture*=1.24+.38*abs(dot(l.xz,vec2(-shopAxis[i].y,shopAxis[i].x)));
    if(span< -1.5)aperture*=lampVisibility(d,n,-2.-span);
   }
   vec3 energy=power[i].rgb*lampReach*aperture*fall*fall/(1.+.133*d2);
   float lambert=dot(n,l);
   irradiance+=energy*(.112+.774*max(0.,lambert));
   // Light travels through a wet canopy; the ribs remain opaque. A
   // weaker warm return on skin softens the terminator near shop lamps.
   if(M==145)irradiance+=energy*(.083+.44*max(0.,-lambert));
   if(M==142)irradiance+=energy*vec3(.053,.019,.012)*(1.-abs(lambert));
   if(rough<.86){
    // Widen the specular response for light strips at close range.
    float localRough=clamp(rough+.16/(d2+.62),.265,.87);
    if(span>0.){
     // Use the nearest point to the reflected ray for a continuous
     // highlight that stretches across the width of the window.
     vec2 axis=shopAxis[i];
     vec3 ray=reflect(-v,n);
     float tangent=dot(ray.xz,axis);
     float shift=dot(d,ray)*tangent/max(.095,1.-tangent*tangent);
     vec3 origin=lights[i].xyz-P;
     origin.xz-=axis*clamp(dot(origin.xz,axis)-shift,-span,span);
     l=normalize(origin);
    }
    reflection+=energy*min(vec3(1.67),microfacet(n,v,l,f0,localRough))*.76;
   }
  }
 }
 if(M==20||M==22){
  // Photographed indoor surfaces already contain baked illumination.
  irradiance=vec3(M==20?.36:.47);
  emit=M==20?.46:.31;
  reflection*=.12;
 }
 float emission=max(.0,emit)*(exterior?1.-day*.55:1.);
 // Preserve the spectral colour of neon and LED sources at night. Their
 // energy also feeds the separate radiance pyramid before tone mapping.
 if(exterior&&(M==16||M==19)){
  float night=(1.-day)*(1.-day);
  emission*=1.+night*smoothstep(.17,.95,emit)*(M==19?.816:1.17);
 }
 // The unresolved area of a lit suite still contributes to its pixel.
 // Preserve small sources against the blue-hour sky at panorama range.
 if((M==44||M==45)&&weather==0)windowsAtNight*=1.+1.72*smoothstep(330.,1870.,dist);
 vec3 radiance=base*(irradiance*contact+vec3(emission*(1.12+emission*.49)))+reflection*contact+windowsAtNight;
 vec3 col=sqrt(max(radiance,vec3(.0)));
 if(shine>.0)col+=shine*vec3(.021,.031,.048);
 float density=airDensity(dist,P.y);
 float fog=exterior?1.-exp(-dist*density):1.-exp(-dist*.00176);
 vec3 air=exterior?airColor():vec3(.24,.31,.34);
 if(exterior){
  if(weather==0)air+=duskHorizon(-v);
  float forwardScatter=pow(max(0.,dot(-v,sun)),6.);
  air+=forwardScatter*vec3(.316,.217,.132)*(1.-cloud*.7)*(.3+.7*day);
  // A subtle far-field blue shift helps separate the mountain layers.
  vec3 transmission=exp(-dist*density*vec3(.94,1.,1.099));
  col=mix(air,col,transmission);
 }else col=mix(col,air,fog);
 // The alpha payload is a *floor* reflection mask. Gloss on tilted
 // metal, parcel labels and vertical glass is handled above in world space.
 if(M!=62)shine=min(.89,shine*smoothstep(.67,.934,N.y));
 frag=vec4(col,shine);
}
