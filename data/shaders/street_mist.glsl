#define STREET_MIST
// Integrate a short volume of suspended water around each lamp. The
// intersection with the scene stops the beam at foreground cars and
// awnings. The same perspective depth tiles as the street shader keep
// the far side of the light out of enclosed arcades and underpasses.
uniform int mistCount;
uniform vec4 mistCentre[4],mistPower[4];
uniform vec3 mistFront;
uniform sampler2DShadow mistShadows;

vec3 lampMist(vec3 visible,float rainfall){
 vec3 sum=vec3(0.);
 float reach=length(visible);
 vec3 ray=visible/max(.001,reach);
 float stop=0.;
 if(mistFront.z<0.){
  float outward=dot(ray.xz,mistFront.xy);
  if(outward<=0.)return sum;
  stop=-mistFront.z/outward;
 }
 for(int i=0;i<4;i++){
  if(i>=mistCount)break;
  // Bound the near, optically dense portion. Fainter outlying scatter
  // is already represented by the graded distance haze.
  vec3 bulb=mistCentre[i].xyz,centre=bulb-vec3(0.,3.72,0.);
  float mid=dot(centre,ray);
  vec3 off=centre-ray*mid;
  float det=41.-dot(off,off);
  if(det<=0.)continue;
  float span=sqrt(det);
  float nearT=max(stop,mid-span),farT=min(reach,mid+span);
  // Clip against the light's near plane before sampling. Rejecting
  // individual random samples at this boundary produced dark pinholes
  // just below the bulb, where the falloff changes most rapidly.
  if(ray.y>.00001)farT=min(farT,(bulb.y-.378)/ray.y);
  if(ray.y<-.00001)nearT=max(nearT,(bulb.y-.378)/ray.y);
  if(nearT>=farT)continue;
  float slot=mistPower[i].w;
  vec2 tile=vec2(mod(slot,2.),floor(.5*slot));
  // Sample the antiderivative of 1 / (1 + k r²) along the ray.
  // This distributes four deterministic visibility taps according to
  // their optical contribution, with more taps close to the source.
  float closest=dot(bulb,ray);
  vec3 lateral=bulb-ray*closest;
  float width=sqrt(1./.281+dot(lateral,lateral));
  float a=atan((nearT-closest)/width);
  float spanAngle=atan((farT-closest)/width)-a;
  float scatter=0.;
  for(int j=0;j<4;j++){
   float t=closest+width*tan(a+(float(j)+.5)*.25*spanAngle);
   vec3 d=bulb-ray*t;
   if(d.y<=.375)continue;
   float range2=dot(d,d);
   float cone=smoothstep(.35,.91,d.y*inversesqrt(range2));
   if(cone<=.001)continue;
   vec2 local=vec2(-d.x,d.z)*(.5/2.4)/d.y;
   if(max(abs(local.x),abs(local.y))>=.491)continue;
   vec3 uvw=vec3((local+.5+tile)*.5,(64./63.)*(1.-.375/d.y)-.00051);
   float visibility=texture(mistShadows,uvw);
   float core=1.-smoothstep(20.,41.,dot(off,off)+(t-mid)*(t-mid));
   scatter+=visibility*cone*core*smoothstep(.375,.68,d.y);
  }
  float weight=(.25*spanAngle/(.281*width))*(.0011+.0052*rainfall)*mistCentre[i].w;
  sum+=mistPower[i].rgb*scatter*weight;
 }
 return sum;
}
