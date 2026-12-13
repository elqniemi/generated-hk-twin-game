in vec3 P,N,C;
in vec2 uv;
in float E;
flat in int M;
out vec4 frag;
uniform sampler2DArray surfaces,details;
uniform sampler2D letters,shop,windows,poster,landmark,landscape;
uniform float inner;
uniform int inside,numLights,numHoles;
uniform vec4 lights[24],power[24];
uniform int doorCount;
uniform vec4 doors[24];
uniform vec4 holes[24],limits[24];
uniform mat4 object;
uniform sampler2DShadow solarDepth,zenithDepth;
uniform vec3 sun,lightCenter;
uniform mat4 solarVP,zenithVP;
uniform float pcfStep;
uniform int shaded;
vec2 visibility(vec3 n,float diff,float dist){
 if(shaded==0||dist>202.)return vec2(1.);
 vec3 p=P-lightCenter;
 vec3 q=(solarVP*vec4(p+n*pcfStep*123.,1.)).xyz*.5+.5;
 q.z-=.000027+.000029*(1.-diff);
 float fade=smoothstep(.363,.489,max(abs(q.x-.5),abs(q.y-.5)));
 float lit=1.;
 if(fade<1.&&diff>.001){
  vec2 stepA=vec2(.932,.407)*pcfStep;
  vec2 stepB=vec2(-stepA.y,stepA.x);
  float a=texture(solarDepth,q+vec3(stepA,0.))+texture(solarDepth,q-vec3(stepA,0.));
  a+=texture(solarDepth,q+vec3(stepB,0.))+texture(solarDepth,q-vec3(stepB,0.));
  lit=mix(a*.25,1.,fade);
 }
 vec3 u=(zenithVP*vec4(p+n*.94,1.)).xyz*.5+.5;
 float skyfade=smoothstep(.37,.48,max(abs(u.x-.5),abs(u.y-.5)));
 u.z-=.00056;
 vec2 dx=vec2(.006,.011),dy=vec2(-dx.y,dx.x);
 float skyView=texture(zenithDepth,u)*1.6;
 skyView+=texture(zenithDepth,u+vec3(dx,0.))+texture(zenithDepth,u-vec3(dx,0.));
 skyView+=texture(zenithDepth,u+vec3(dy,0.))+texture(zenithDepth,u-vec3(dy,0.));
 u.z-=.003;
 skyView+=texture(zenithDepth,u+vec3(.039,.015,0.))+texture(zenithDepth,u+vec3(-.039,-.015,0.));
 skyView+=texture(zenithDepth,u+vec3(-.015,.039,0.))+texture(zenithDepth,u+vec3(.015,-.039,0.));
 return vec2(lit,mix(skyView/9.6,1.,skyfade));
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
 if(inside==0&&dist<53.){
  if(hasStationMask!=0&&dist<31.&&inStation(P))discard;
  for(int i=0;i<24;i++){
   if(i>=numHoles)break;
   vec2 r=holes[i].zw,l=P.xz-holes[i].xy;
   vec4 t=limits[i];
   if(abs(dot(l,r))<t.x&&abs(dot(l,vec2(-r.y,r.x)))<t.y&&P.y>t.z&&P.y<t.w)discard;
  }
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
  vec2 q=abs(uv*2.-1.);
  float a=E<1.5?1.-smoothstep(.0,.93,dot(q,q)):
              (1.-smoothstep(.36,1.,q.x))*(1.-smoothstep(.51,1.,q.y));
  frag=vec4(C,a*(E<1.5?.52:.76));return;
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
  frag=vec4(light,opacity);return;
 }
 vec3 albedo=C;
 float rough=.82,shine=0.,emit=E,ao=1.;
 vec2 st=uv;
 bool exterior=inside==0;
 bool road=M==0||M==11||M==56||M==57;
 bool floorMat=M==6||M==5;
 bool sidewalk=M==1||M==31||(M>=53&&M<=55);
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
 }else if(M==44){
  vec3 photo=texture(landmark,uv).rgb;
  float glass=(1.-abs(n.y))*smoothstep(.2,.52,photo.b);
  vec3 reflected=reflect(-v,n);
  float fres=pow(max(0.,1.-abs(dot(n,v))),3.);
  vec3 haze=mix(vec3(.09,.16,.28),vec3(.39,.642,.86),day);
  albedo=mix(photo,haze*(.68+.37*reflected.y),glass*fres*.53);
  float column=dot(P.xz,normalize(n.zx*vec2(1.,-1.)+vec2(.0001)));
  vec2 pane=vec2(column/2.5,P.y/3.76);
  float lit=smoothstep(.91,.967,hash(floor(pane)+seed))*(1.-day);
  emit=.11+.85*lit;
  albedo+=vec3(.95,.74,.5)*lit*.66*(1.-seam(pane,.091))*(1.-abs(n.y));
  rough=.33;
 }else if(M==45){
  if(length(delta.xz)<inner)discard;
  vec3 r=reflect(-v,n);
  float variant=hash(floor(C.xy*255.)+seed);
  vec2 pane=uv+vec2(floor(C.r*175.),floor(C.b*245.));
  float k=hash(floor(pane)+seed);
  float isGlass=step(C.r,C.b);
  float slice=hash(vec2(floor(pane.x*.5),variant));
  float lit=step(.73+variant*.2,k)*(1.-day);
  float stripes=seam(vec2(pane.x*.3333,pane.y),.042);
  float frame=seam(pane,mix(.175,.037,isGlass));
  float rim=max(stripes*.83,frame*.7);
  float zone=.75+.27*slice+.13*hash(vec2(floor(pane.y),variant));
  vec3 g=sky(r)*(.14+.45*max(r.y+.5,.0))+C*.34;
  g*=.73+.24*k;
  vec3 concrete=C*zone;
  albedo=mix(mix(C*.3,g,.89),concrete,rim*(1.-.49*isGlass));
  albedo+=vec3(.86,.64,.41)*lit*.72*(1.-rim);
  if(abs(n.y)>.9)albedo=C*.74;
  emit=.11+lit*.92*(1.-rim);
 }else if(M==46){
  vec2 loc=(P.xz+vec2(35000.,28000.))/vec2(64000.,48000.);
  vec3 image=texture(landscape,loc).rgb;
  float vegetation=smoothstep(.011,.082,image.g-image.r);
  vec2 q=P.xz;
  float forest=.31*noise(q*.018)+.59*noise(q*.154)+.24*noise(q*.418);
  float relief=clamp(.17+.85*n.y,.16,1.);
  vec3 hill=mix(image*vec3(.87,.99,.8),vec3(.11,.23,.118),vegetation*.4);
  hill*=.64+.69*forest;
  vec3 urban=image*vec3(.95,.97,1.)*(.79+.44*noise(q*.065));
  albedo=mix(urban,hill,vegetation)*1.32*relief;
  if(max(image.r,max(image.g,image.b))>.957)albedo=vec3(.15,.26,.18)*(.6+forest*.7);
  emit=.052;
 }else if(M>=34&&M<=38){
  natureMaterial(M,uv,P,N,dist,n,albedo,rough);
 }else if(M==52){
  vec2 q=P.xz;
  float grit=texture(surfaces,vec3(q*.853,11.)).r;
  float scatter=.36*noise(q*8.7)+.22*noise(q*41.4)+.44*grit+.18*hash(floor(q*64.));
  float abrasion=1.-smoothstep(.32,.454,scatter);
  albedo=C*(.734+.33*grit)*mix(1.,.66,abrasion);
  rough=.68-.25*wet;
  shine=.18*wet;
 }else if(M<16||M==31||(M>=53&&M<=57)){
  int layer=M==31?1:M>=53?M-37:M;
  vec3 tex=texture(surfaces,vec3(st,float(layer))).rgb;
  vec3 det=texture(details,vec3(st,float(layer))).rgb;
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
   if(road){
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
   float water=noise(q*.34)+.27*noise(q*1.65)+.1*noise(q*6.);
   float puddle=smoothstep(.68,.76,water)*wet;
   albedo*=1.-.33*wet-.14*puddle;
   rough=mix(rough,.05,puddle);
   shine=(road?.32:.16)*wet+.52*puddle;
   n=normalize(mix(n,vec3(0,1,0),.9*puddle));
  }
  if(M==10||M==31){
   vec3 image=texture(landscape,(P.xz+vec2(35000.,28000.))/vec2(64000.,48000.)).rgb;
   float m=noise(P.xz*.19);
   float green=smoothstep(.016,.083,image.g-image.r);
   if(M==10)albedo*=.59+.47*m;
   float distanceFade=smoothstep(69.,423.,dist);
   albedo=mix(albedo,image*vec3(1.13,1.22,1.1)*(.78+.46*m),distanceFade*.93);
  }
 }else if(M==16&&emit<.02&&quality>=2&&dist<38.){
  // Subtle variations in painted joinery and powder-coated fittings.
  vec2 metric=abs(n.y)>.65?P.xz:vec2(P.x*n.z-P.z*n.x,P.y);
  float patina=texture(surfaces,vec3(metric*vec2(.65,.39),12.)).r;
  float grain=texture(surfaces,vec3(metric*vec2(4.4,6.1),9.)).r;
  albedo*=.88+.149*patina+.094*grain;
  rough=.46+.24*patina;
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
 }else if(M==19){
  float a=texture(letters,uv).r;
  if(a<.46)discard;
 }else if(M==20||M==22){
  vec3 tex=M==20?texture(shop,uv).rgb:texture(poster,uv).rgb;
  albedo*=tex;rough=.31;
 }else if(M==21||M==23){
  facadeGlass(windows,M,uv,P,n,v,dist,albedo,emit,rough);
 }else if(M==24){
  vec2 p=P.xz;
  float small=1.-smoothstep(70.,240.,dist);
  vec2 wind=vec2(time*.31,time*.53);
  float swell=noise(p*vec2(.17,.5)-wind*.47);
  float ripple=noise(p*vec2(.53,1.45)+wind*.84);
  float ruffle=noise(p*vec2(1.7,5.4)-wind)*(small+.26);
  float f=.5*swell+.32*ripple+.22*ruffle;
  n=normalize(vec3(.23*(swell-ripple),1.,.54*(f-.49)));
  albedo=mix(vec3(.024,.077,.113),vec3(.081,.277,.317),day)*(.54+.83*f);
  vec3 ref=reflect(-v,n);
  albedo=mix(albedo,sky(ref),.29+.48*pow(1.-abs(dot(n,v)),4.));
  albedo+=vec3(.21,.173,.107)*smoothstep(.926,.98,dot(ref,sun))*exp(-abs(f-.72)*19.);
  emit=.18;rough=.1;shine=.98;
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
 if(exterior){
  vec2 light=visibility(n,diff,dist);
  float exposed=mix(.247,1.,light.y*light.y);
  float hemi=clamp(.47+.51*n.y,-.0,1.);
  vec3 fromAbove=mix(vec3(.018,.04,.084),vec3(.391,.491,.638),day);
  vec3 fromBelow=mix(vec3(.009,.014,.026),vec3(.149,.15,.152),day);
  if(weather==4)fromAbove*=vec3(1.31,1.,.72);
  if(weather==3)fromAbove*=vec3(.76,.79,.79);
  irradiance=mix(fromBelow,fromAbove,hemi)*exposed;
  // Soft warm bounce from sunlit elevations opposite the camera.
  irradiance+=vec3(.072,.048,.033)*(1.-max(0.,n.y))*day*(1.-cloud*.7);
  vec3 direct=weather==4?vec3(1.76,.736,.232):vec3(1.69,1.48,1.27);
  float solar=light.x*(weather==4?.88:day*day)*(1.-cloud*.942);
  irradiance+=diff*direct*solar;
  if(rough<.89&&quality>0){
   reflection+=min(vec3(5.),microfacet(n,v,sun,f0,rough))*direct*solar;
   // Small sky return from the clear coat. The wet ground also receives
   // geometrically traced local reflections in the post pass.
   vec3 reflected=reflect(-v,n);
   float viewSky=smoothstep(-.075,.66,reflected.y)*exposed;
   vec3 indirect=mix(fromBelow*.41,fromAbove,viewSky);
   reflection+=indirect*mix(f0,vec3(.53),grazing)*(1.-rough)*(.66+.26*shine);
  }
  if(M==24){irradiance=vec3(.73);reflection*=.14;}
 }else{
  irradiance=mix(vec3(.246,.263,.29),vec3(.457,.496,.535),.51+.49*n.y);
  reflection+=vec3(.108,.113,.117)*mix(f0,vec3(.52),grazing)*(1.-rough);
 }
 if(dist<68.){
  for(int i=0;i<24;i++){
   if(i>=numLights)break;
   vec3 d=lights[i].xyz-P;
   float d2=dot(d,d),fall=max(0.,1.-d2*lights[i].w);
   if(fall<=0.)continue;
   vec3 l=d*inversesqrt(max(.001,d2));
   vec3 energy=power[i].rgb*fall*fall/(1.+.133*d2);
   irradiance+=energy*(.112+.774*max(0.,dot(n,l)));
   if(rough<.86){
    // Widen the specular response for light strips at close range.
    float localRough=clamp(rough+.16/(d2+.62),.265,.87);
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
 vec3 radiance=base*(irradiance+vec3(emission*(1.12+emission*.49)))+reflection;
 vec3 col=sqrt(max(radiance,vec3(.0)));
 if(shine>.0)col+=shine*vec3(.021,.031,.048);
 float density=weather==0?.00067:weather==1?.000318:weather==2?.000674:weather==3?.00112:.00041;
 float fog=exterior?1.-exp(-dist*density):1.-exp(-dist*.00176);
 vec3 air=exterior?airColor():vec3(.24,.31,.34);
 frag=vec4(mix(col,air,fog),shine);
}
