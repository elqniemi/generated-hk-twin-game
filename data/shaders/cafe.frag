// Local, metre-based light transport for Macchina. Geometry is already in
// the room frame. The camera looks up a reconstructed intersection with the
// walls, ceiling and front glazing in the prefiltered six-sided room probe.
in vec3 P,N,C;
in vec2 uv;
in float E;
flat in int M;
out vec4 frag;
uniform sampler2DArray surfaces,canopy;
uniform sampler2D letters;
uniform highp samplerCube roomView;
uniform int baking;
uniform vec3 probe;

float band(float x,float width){
 float dx=max(.00001,fwidth(x));
 return (1.-smoothstep(width-.5*dx,width+.5*dx,abs(fract(x+.5)-.5)))*(1.-smoothstep(.42,.9,dx));
}
vec3 environment(vec3 r,float rough){
 if(baking!=0)return mix(vec3(.21,.17,.15),vec3(.71,.682,.611),clamp(.65+r.y*.5,0.,1.));
 vec3 b=mix(vec3(9.32,0.,.04),vec3(24.58,3.45,10.22),step(vec3(0.),r));
 vec3 t=(b-P)/(sign(r+.000001)*max(vec3(.00001),abs(r)));
 float reach=clamp(min(t.x,min(t.y,t.z)),0.,21.);
 vec3 lookup=P+r*reach-probe;
 vec3 colour=textureLod(roomView,lookup,rough*6.4).rgb;
 // Restore headroom for the opal panels from the filtered low dynamic range cube.
 return colour*(1.+.82*smoothstep(.72,.96,max(colour.r,max(colour.g,colour.b))));
}
float footprint(vec2 at,vec2 extent,float blur){
 vec2 edge=abs(P.xz-at)-extent;
 float outside=length(max(edge,0.));
 return 1.-smoothstep(-.018,blur,outside);
}
float contact(){
 float shadow=.23*footprint(vec2(12.52,1.535),vec2(1.87,.72),.86)
             +.17*footprint(vec2(12.52,1.535),vec2(1.36,.51),.32)
             +.23*footprint(vec2(13.66,4.97),vec2(1.95,1.17),.54)
             +.26*footprint(vec2(13.55,9.),vec2(4.29,1.2),.45)
             +.27*footprint(vec2(15.48,2.41),vec2(.238),.23)
             +.27*footprint(vec2(18.54,7.88),vec2(.43),.36);
 if(P.x>18.){
  vec2 rel=P.xz-vec2(19.40,1.66);
  vec2 q=abs(rel-vec2(1.90,2.65)*clamp(round(rel/vec2(1.90,2.65)),vec2(0),vec2(2,1)));
  shadow+=.29*exp(-dot(q,q*vec2(2.94,1.47)));
  shadow+=.22*exp(-dot(q,q)*22.);
 }
 if(P.z>6.85&&P.z<7.98&&P.x>12.85&&P.x<16.34){
  float distance=length(vec2(mod(P.x-13.13,.584)-.292,P.z-7.37));
  shadow+=.16*exp(-distance*distance*9.5);
 }
 return max(.23,1.-shadow);
}
float furnished(vec3 p,vec3 n){
 if(baking!=0||p.y>=3.044||p.z<.18||p.x<9.3||p.x>24.58)return 1.;
 float shade=0.;
 for(int i=0;i<9;i++){
  float angle=float(i)*.7853981634;
  vec2 slope=vec2(cos(angle),sin(angle))*(i==0?0.:(i%2==1?.63:1.04));
  vec3 q=p+n*.024;
  vec2 st=(q.xz-vec2(16.94,5.1)+slope*q.y)/vec2(24.,18.)+.5;
  float front=texture(canopy,vec3(st,float(i))).r;
  float gap=3.1-4.*front-q.y;
  float vis=smoothstep(.011,.067,gap)*(1.-.56*smoothstep(.34,2.1,gap));
  shade+=vis*smoothstep(-.1,.31,dot(n,normalize(vec3(-slope.x,1.,-slope.y))));
 }
 return clamp(1.-shade*.068,.39,1.);
}
float emitter(vec3 p,vec3 n,vec2 pos,vec2 radius){
 vec3 d=vec3(pos.x,3.32,pos.y)-p;
 vec2 m=max(abs(d.xz)-radius*.66,vec2(0.));
 float intensity=1./(1.+.229*dot(m,m));
 d.xz=sign(d.xz)*m;
 return intensity*(.23+.77*max(dot(n,normalize(d+vec3(.0001))),0.));
}
void main(){
 vec3 n=normalize(N),v=normalize(eye-P);
 if(dot(v,n)<0.)n=-n;
 if(M==19){
  float d=texture(letters,uv).r;
  if(d<.48)discard;
  frag=vec4(C*(.82+E),.0);return;
 }
 vec3 colour=C;
 vec2 q=abs(n.y)>.71?P.xz:(abs(n.x)>.71?P.zy:P.xy);
 float rough=.68,metal=0.,coat=.0;
 float emit=M<64?max(0.,E):0.;
 if(M==81){
  float edge=smoothstep(.0,.13,min(uv.x,uv.y));
  frag=vec4(C*E*(.932+.06*edge),0.);return;
 }
 if(M==80){
  vec2 grid=P.xz*vec2(8.65,2.87);
  grid.y+=.50*floor(grid.x);
  float joint=max(band(grid.x,.013),band(grid.y,.005));
  vec3 aggregate=texture(surfaces,vec3(P.xz*.87,5.)).rgb;
  float dye=hash(floor(grid));
  colour*=.56+.155*dye+.49*aggregate;
  colour=mix(colour,vec3(.68,.631,.562),joint*.83);
  rough=.68-.12*dye;coat=.026;
 }else if(M==71||M==72||M==18){
  rough=clamp(E>.0&&M!=18?E:.35,.092,.872);
  metal=M==72?.41:.62;coat=.124;
  rough=max(rough,M==72?.55:.25);
  float scratch=noise(q*vec2(71.,1284.));
  colour*=.923+.128*scratch+.04*noise(q*vec2(.8,32.));
  if(M==72){
   vec2 dotcell=q/.054;
   float gap=length(fract(dotcell)-.5);
   float aa=clamp(length(fwidth(dotcell))*.46,.02,.22);
   float hole=(1.-smoothstep(.084-aa,.084+aa,gap))*(1.-smoothstep(.31,.97,aa*3.));
   colour*=1.-hole*.944;
   metal*=1.-hole;
  }
 }else if(M==74||M==76){
  rough=E>0.?E:.51;coat=M==74?.18:.046;
  vec3 leather=texture(surfaces,vec3(q*4.74,2.)).rgb;
  float weave=sin(q.x*1134.+sin(q.y*872.))*sin(q.y*972.);
  colour*=.789+.343*leather+.09*weave*(1.-smoothstep(.001,.006,length(fwidth(q))));
  colour+=pow(max(.0,1.-abs(dot(v,n))),3.)*(M==74?.073:.106);
 }else if(M==75||M==83){
  vec2 grain=q*vec2(5.,87.);
  float pores=.59*noise(grain)+.41*noise(grain*3.);
  rough=.397;coat=.142;
  colour*=.887+.119*noise(q*2.7)+.209*(pores-.5);
 }else if(M==77){
  rough=clamp(E,.087,.58);coat=.234;
 }else if(M==78||M==79){
  float wear=noise(q*vec2(249.,165.));
  rough=M==78?.68:.33;coat=M==78?.049:.14;
  colour*=.858+.298*wear;
  if(M==79)colour*=1.-.166*band((q.x-q.y)*268.,.16);
 }else if(M==17||M==85){
  rough=M==85?.43:.156;coat=.242;
  if(M==85)colour*=.88+.12*sin(P.z*254.);
 }else if(M>=140&&M<=147){
  citizenFinish(M,uv,E,P,v,length(eye-P),n,colour,rough);
  coat=M==143?.076:M==146||M==147?.167:.0;
 }else if(M<16){
  vec3 tile=texture(surfaces,vec3(q*.375,float(M))).rgb;
  colour*=.67+tile*.53;rough=.559;
 }
 float ceilingLight=.179*emitter(P,n,vec2(13.72,8.12),vec2(4.33,2.0))
                  +.218*emitter(P,n,vec2(13.14,1.77),vec2(3.63,1.68))
                  +.215*emitter(P,n,vec2(21.38,8.1),vec2(2.92,2.02));
 float direct=max(0.,dot(n,normalize(vec3(.42,.83,-.39))));
 float skydome=smoothstep(-1.,1.,n.y);
 float daylight=day*exp(-max(0.,P.z)*.344)*max(0.,dot(n,normalize(vec3(.152,.46,-1.))));
 vec3 illumination=vec3(1.,.949,.901)*(.381+.176*skydome+.112*direct+ceilingLight*1.08);
 illumination+=vec3(.343,.419,.483)*daylight;
 float walls=min(min(abs(P.x-9.36),abs(P.x-24.52)),min(abs(P.z-10.17),abs(P.z-.07)));
 illumination*=mix(1.-.16*exp(-walls*4.),1.,1.-abs(n.y));
 if(P.y<.103)illumination*=mix(contact(),1.,smoothstep(.014,.103,P.y));
 else if(abs(n.y)<.8)illumination*=1.-.169*exp(-P.y*4.5);
 vec3 light=colour*illumination;
 if(metal+coat>.006){
  vec3 ray=reflect(-v,n);
  vec3 reflection=environment(ray,rough);
  float grazing=pow(max(0.,1.-dot(n,v)),4.);
  bool steel=M==71||M==72||M==18;
  if(steel){
   reflection=mix(reflection,vec3(dot(reflection,vec3(.244,.673,.083))),.37);
   reflection*=mix(.96,.62,rough);
  }
  vec3 polished=mix(colour*illumination,reflection*(C*.852+.293),metal*.585);
  light=polished+reflection*(.08+.063*metal)*metal;
  light+=reflection*(coat*.31+(.083+coat)*grazing)*(1.-.34*rough);
  light+=max(vec3(.0),reflection-.74)*.469*coat;
 }
 light*=furnished(P,n);
 if(P.z<.06&&P.y>2.91&&M==71)light*=.423;
 light+=colour*emit;
 frag=vec4(max(light,vec3(.0)),0.);
}
