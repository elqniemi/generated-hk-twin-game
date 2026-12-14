// Ozone is modelled in metres in the coordinate system of the ICC crown.
// The same shader shades the lounge, a parallax probe and the floor view.
in vec3 P,N,C;
in vec2 uv;
in float E;
flat in int M;
out vec4 frag;
uniform sampler2DArray surfaces;
uniform sampler2D letters,floorView;
uniform highp samplerCube roomView;
uniform sampler3D irradiance;
uniform vec3 fieldOrigin,fieldScale,probe;
uniform vec2 viewport;
uniform int baking;

float fresnel(float a){
 float q=1.-clamp(a,0.,1.);
 return q*q*q*q*q;
}
vec3 environment(vec3 ray,float rough){
 if(baking==2)return mix(vec3(.037,.038,.071),vec3(.39,.448,.62),.5+.5*ray.y);
 // Intersect the actual room bounds to avoid reflections sliding across
 // the bottle wall and the brass. The open terrace has no ceiling.
 vec3 b=mix(vec3(-16.78,0.,10.72),vec3(16.78,4.19,24.16),step(vec3(0.),ray));
 vec3 t=(b-P)/mix(min(ray,vec3(-.0001)),max(ray,vec3(.0001)),step(vec3(0.),ray));
 vec3 q=P+clamp(min(t.x,min(t.y,t.z)),0.,29.)*ray-probe;
 vec3 colour=textureLod(roomView,q,rough*6.7).rgb;
 float outdoor=smoothstep(23.8,27.,P.z);
 vec3 openSky=mix(vec3(.092,.127,.21),vec3(.55,.636,.81),day)*(.68+.32*ray.y);
 colour=mix(colour,openSky,outdoor*smoothstep(-.4,.15,ray.z));
 return colour*(1.+.93*smoothstep(.72,.989,max(colour.r,max(colour.g,colour.b))));
}
// Layered calcite veins that remain aligned across mitred edges.
vec2 calcite(vec2 q){
 vec2 p=q*vec2(.756,1.05);
 float n=noise(p*.882)+.373*noise(p*2.85)+.127*noise(p*9.18);
 float d=(p.x*.61+p.y*.788)+n+.042*noise(p*27.4)+.011*noise(p*87.);
 float w=min(.35,max(.001,fwidth(d)));
 float l=abs(fract(d+.5)-.5);
 float vein=1.-smoothstep(.0,.017+.76*w,l);
 float spread=1.-smoothstep(.009,.17,l);
 return vec2((vein*.69+spread*.21)*(.18+.82*noise(p*4.85))*(1.-smoothstep(.18,.34,w)),n);
}
vec3 transport(vec3 n){
 vec3 p=P+n*.243+vec3(0.,.042,0.);
 vec4 sampleLight=texture(irradiance,((p-fieldOrigin)*fieldScale).xzy);
 vec3 irradiance=sampleLight.rgb/max(.42,sampleLight.a);
 return irradiance*irradiance;
}
float panel(vec3 p,vec3 n,vec2 halfExtent,float falloff){
 vec3 d=p-P;
 d.xz-=clamp(d.xz,-halfExtent,halfExtent);
 return (.14+.86*max(0.,dot(n,normalize(d+vec3(.0001)))))/(1.+dot(d,d)*falloff);
}
float glint(vec3 dir,vec3 ray,float gloss){
 // Cone filtered specular response of the ceiling and bar coves.
 vec3 d=normalize(dir);
 float q=max(0.,1.-dot(d,ray));
 return 1./(1.+q*gloss);
}
void main(){
 if(baking==1&&P.y<.019)discard;
 vec3 v=normalize(eye-P),n=normalize(N);
 if(dot(v,n)<0.)n=-n;
 if(M==19){
  float d=texture(letters,uv).r;
  if(d<.48)discard;
  frag=vec4(C*(.73+E),.0);return;
 }
 vec3 colour=C;
 vec2 q=abs(n.y)>.71?P.xz:(abs(n.x)>.71?P.zy:P.xy);
 float rough=.64,metal=0.,coat=.0,emit=max(E,0.);
 float outside=smoothstep(23.75,26.24,P.z);
 float nv=abs(dot(n,v)),f=fresnel(nv);
 float seam=0.,damp=0.;
 bool marble=M==120||M==133;
 if(marble||M==121||M==129||M==132){
  vec2 mineral=calcite(q);
  vec3 aggregate=texture(surfaces,vec3(q*.86,5.)).rgb;
  float grain=dot(aggregate,vec3(.33))-.48;
  if(marble){
   if(M==133){
    float px=max(.00001,fwidth(uv.x));
    seam=clamp(min(.0094,.0047+.5*px-uv.x)/px,0.,1.);
   }
   rough=.113+.097*mineral.y+.124*grain;
   colour*=.89+.081*mineral.y+.231*grain;
   colour+=vec3(.104,.09,.089)*mineral.x;
   coat=.41;
  }else if(M==121){
   rough=.238+.164*grain;
   colour*=1.028-.115*mineral.y-.377*mineral.x+.037*grain;
   coat=.211;
  }else{
   rough=.549+grain*.291;
   colour*=.795+.34*aggregate+.056*mineral.y;
   coat=.177*wet;
   if(M==132){
    // Filter the joints analytically so long grazing lines never break
    // into black dashes under the sky lights.
    vec2 grid=(P.xz-vec2(-16.023,24.16))/vec2(1.78,.889);
    vec2 dp=max(fwidth(grid),vec2(.0001));
    vec2 edge=abs(fract(grid+.5)-.5);
    vec2 width=vec2(.0036,.0072);
    vec2 line=clamp(min(2.*width,width+.5*dp-edge)/dp,vec2(0.),vec2(1.));
    seam=max(line.x,line.y);
    colour*=.85+.261*hash(floor(grid));
    damp=wet*smoothstep(.15,.923,noise(q*.548)+.218*noise(q*3.73));
    rough=mix(rough,.258,damp);
    coat=.13+.171*damp;
   }
  }
 }else if(M==122||M==123||M==18){
  float grain=noise(q*vec2(583.,77.));
  rough=(M==123?.049:M==18?.327:.153)+.066*grain;
  metal=M==123?.884:.677;
  coat=M==123?.249:.141;
  colour*=.952+.111*grain;
 }else if(M==124){
  // Heavily polished bevelled facets in the canopy and bottle display.
  rough=.019;coat=.444;metal=.947;
 }else if(M==125||M==126){
  vec3 leather=texture(surfaces,vec3(q*4.57,2.)).rgb;
  float weave=sin(q.x*984.)*sin(q.y*684.);
  colour*=.805+.364*leather+.073*weave*(1.-smoothstep(.0012,.006,length(fwidth(q))));
  colour+=pow(max(.0,1.-nv),3.)*(M==125?.073:.109);
  rough=M==125?.392:.791;
  coat=M==125?.141:.029;
 }else if(M==127||M==17){
  rough=.073;
  coat=M==127?.447:.239;
 }else if(M==128){
  float power=.86+.077*sin(16.44*time+P.z*27.+P.x)+.051*sin(23.61*time+P.x*32.);
  emit*=power;
 }else if(M==130){
  float grain=noise(q*vec2(4.,79.))+.38*noise(q*vec2(11.,487.));
  colour*=.823+.293*grain;rough=.339;coat=.104;
 }else if(M==131){
  float pulse=.5+.5*sin(P.x*5.2+P.z*.64+time*.673);
  colour*=mix(vec3(.68,.75,1.),vec3(.99,.52,1.),pulse);
 }else if(M>=140&&M<=147){
  citizenFinish(M,uv,E,P,v,length(eye-P),n,colour,rough);
  coat=M==143?.076:M==146||M==147?.167:.0;
 }else if(M<16){
  vec3 tile=texture(surfaces,vec3(q*.516,float(M))).rgb;
  colour*=.656+.609*tile;
 }
 float top=.5+.5*n.y;
 float daylight=day*exp(-max(0.,24.-P.z)*.319);
 vec3 sky=vec3(.303,.381,.489)*daylight*(.28+top);
 vec3 light=vec3(.101,.113,.171)*(.68+.33*top)+sky;
 light+=transport(n)*1.13;
 light+=vec3(.884,.638,.473)*panel(vec3(-3.965,2.44,11.32),n,vec2(7.31,.27),.476);
 light+=vec3(.681,.582,.557)*panel(vec3(-3.965,3.546,14.61),n,vec2(7.29,1.15),.263);
 light+=vec3(.132,.276,.699)*panel(vec3(-.12,3.786,20.18),n,vec2(13.13,3.73),.195);
 light+=vec3(.297,.152,.079)*panel(vec3(5.97,3.4,12.34),n,vec2(1.75,1.21),.34);
 float walls=min(abs(16.78-abs(P.x)),abs(P.z-10.72));
 light*=1.-.19*exp(-walls*5.)*(1.-outside);
 light*=1.-.231*exp(-P.y*4.1)*(1.-abs(n.y));
 if(P.y<.199){
  vec2 p=vec2(P.x-clamp(P.x,-11.31,3.37),P.z-15.156);
  light*=1.-.354*exp(-dot(p,p)*3.1)*(1.-P.y*5.);
 }
 vec3 result=colour*light;
 if(coat+metal>.002){
  vec3 ray=reflect(-v,n);
  vec3 spec=environment(ray,rough);
  if((marble||M==132)&&baking==0){
   // A reflection camera below the floor reproduces changing parallax
   // of the furnishings, guests and moving bar staff at the correct angle.
   vec2 st=gl_FragCoord.xy/viewport;
   float mip=clamp(rough*1.93+.014*length(eye-P),.21,2.52);
   if(M==132){
    mip+=.72+.633*noise(q*.753);
    st+=vec2(noise(q*4.83),noise(q*4.81+.722))*.0053-.00265;
   }
   vec3 floorSample=textureLod(floorView,st,mip).rgb;
   spec=mix(spec,floorSample,1.-smoothstep(.61,.96,rough));
   float response=marble?.261+.129*(1.-nv)+.486*f:(.124+.185*f)*damp;
   result+=spec*response;
  }else{
   result=mix(result,spec*(colour*.873+.257),metal*.817);
   result+=spec*(.053*metal+coat*(.224+.788*f))*(1.-.28*rough);
  }
  if(!marble&&M!=124){
   float power=44.+854.*(1.-rough)*(1.-rough);
   vec3 d=vec3(clamp(P.x,-11.,3.2),3.49,14.44)-P;
   vec3 highlight=glint(d,ray,power)*vec3(1.,.839,.615)/(1.+dot(d,d)*.133);
   d=vec3(clamp(P.x,-16.,16.),3.96,23.51)-P;
   highlight+=glint(d,ray,power)*vec3(.32,.566,1.)/(1.+dot(d,d)*.058);
   result+=highlight*(metal+coat+.061)*(1.33-rough);
  }
 }
 if(M==133)result=mix(result,vec3(.69,.468,.282)*(.34+.68*light),seam*.879);
 if(M==132)result*=1.-.633*seam;
 result+=colour*emit;
 frag=vec4(clamp(result,vec3(0.),vec3(12.)),0.);
}
