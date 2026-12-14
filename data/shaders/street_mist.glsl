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
  if(nearT>=farT)continue;
  float slot=mistPower[i].w;
  vec2 tile=vec2(mod(slot,2.),floor(.5*slot));
  float stride=(farT-nearT)*.25;
  float scatter=0.;
  // The stratification travels with the volume, never with frame count.
  float offset=.39+.22*hash(floor(gl_FragCoord.xy));
  for(int j=0;j<4;j++){
   float t=nearT+(float(j)+offset)*stride;
   vec3 d=bulb-ray*t;
   if(d.y<=.39)continue;
   float range2=dot(d,d);
   float cone=smoothstep(.35,.91,d.y*inversesqrt(range2));
   if(cone<=.001)continue;
   vec2 local=vec2(-d.x,d.z)*(.5/2.4)/d.y;
   if(max(abs(local.x),abs(local.y))>=.491)continue;
   vec3 uvw=vec3((local+.5+tile)*.5,(64./63.)*(1.-.375/d.y)-.00051);
   float visibility=texture(mistShadows,uvw);
   float core=1.-smoothstep(20.,41.,dot(off,off)+(t-mid)*(t-mid));
   scatter+=visibility*cone*core/(1.+.281*range2);
  }
  float weight=stride*(.0011+.0052*rainfall)*mistCentre[i].w;
  sum+=mistPower[i].rgb*scatter*weight;
 }
 return sum;
}
