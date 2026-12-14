in vec2 tc;
out vec4 frag;
uniform sampler2D source,depthTex;
uniform int lens;
uniform vec2 size,readout;
uniform float softness,shutter;
uniform mat4 previousVP;
uniform vec3 deltaEye;

float luma(vec3 x){return dot(x,vec3(.2126,.7152,.0722));}

// Integrate over the shutter after the temporal resolve. Use the actual
// undistorted scene coordinate for depth and velocity. All modes, including
// Fast, need just the preceding camera transform, no extra history image.
vec3 expose(vec3 centre,vec2 p){
 if(shutter<=.0)return centre;
 float d=textureLod(depthTex,p,0.).x;
 vec4 before=previousVP*vec4(pointAt(p,d)+deltaEye,1.);
 if(before.w<=.01)return centre;
 vec2 v=(.5+.5*before.xy/before.w-p)*shutter;
 float pixels=length(v*size);
 if(pixels<.63)return centre;
 float z=viewDistance(d);
 v*=min(1.,clamp(.015*size.y,7.,18.)/pixels);
 int pairs=quality<=1||pixels<4.?2:pixels<9.?3:5;
 vec3 sum=centre*centre*1.5;
 float weight=1.5;
 for(int k=1;k<=5;k++){
  if(k>pairs)break;
  float t=float(k)/(2.*float(pairs)+.5);
  for(int side=-1;side<=1;side+=2){
   vec2 q=p+float(side)*v*t;
   float z2=viewDistance(textureLod(depthTex,q,0.).x);
   float w=(1.-smoothstep(.032,.19,abs(z-z2)/max(z,.21)))*(1.-1.13*t*t);
   vec3 c=textureLod(source,q,0.).rgb;
   sum+=c*c*w;weight+=w;
  }
 }
 return mix(centre,sqrt(sum/weight),smoothstep(.63,1.9,pixels));
}

// Four off-axis bilinear taps approximate a soft point spread with a
// sharp core. Energy averages in approximately linear light, so highlights
// bloom a little at their edges. Width follows output size, independently
// of the game's dynamic scene resolution.
vec3 lensSample(vec2 p,vec2 shape,vec2 fringe){
 vec3 c=textureLod(source,p,0.).rgb;
 if(softness>.001){
  vec2 stepPx=shape*clamp(size.y/900.,.76,2.)*(.22+1.23*softness)/size;
  vec2 a=stepPx*vec2(.926,.588),b=stepPx*vec2(.588,-.926);
  vec3 c0=textureLod(source,p+a,0.).rgb,c1=textureLod(source,p-a,0.).rgb;
  vec3 c2=textureLod(source,p+b,0.).rgb,c3=textureLod(source,p-b,0.).rgb;
  vec3 light=(c0*c0+c1*c1+c2*c2+c3*c3)*.25;
  c=sqrt(mix(c*c,light,.87*smoothstep(.0,.67,softness)));
 }
 if(lens!=0&&quality>0){
  vec2 d=fringe/size;
  vec2 rb=vec2(textureLod(source,p+d,0.).r,textureLod(source,p-d,0.).b);
  c.rb=mix(c.rb,rb,.34);
 }
 return expose(c,p);
}

vec3 tapeCamera(vec2 q,float r){
 // Smooth barrel projection with an overscan margin. A continuous line
 // timebase avoids quantising the picture to rows or a square noise grid.
 float frame=floor(time*25.);
 float drift=noise(vec2(tc.y*9.7+time*.31,frame*.913))-.5;
 float weave=noise(vec2(tc.y*169.+drift*3.1,frame*1.31))-.5;
 vec2 p=q*(.875+.091*r+.029*r*r)+.5;
 p.x+=(drift*1.38+weave*.66)/1030.;
 p.y+=(hash(vec2(frame,5.1))-.5)*.00057;
 vec3 c=lensSample(p,vec2(1.38,.95),-q*(.85+1.64*r));
 // Analogue colour has less horizontal bandwidth than luminance. Delay
 // only chroma, retaining readable signs and a bright filament core.
 vec2 width=vec2(.00142+.00026*drift,0.);
 vec3 band=.6*textureLod(source,p-width,0.).rgb+.4*textureLod(source,p+width*1.37,0.).rgb;
 float l=luma(c);
 c=vec3(l)+mix(c-l,band-luma(band),.43)*.79;
 c*=vec3(1.044,1.006,.93);
 c=vec3(.041,.045,.056)+c*(.984-.102*c);
 // Moving fine luminance grain, broad colour drift and rare short
 // tracking losses. No fixed-frequency scanline or frame overlay.
 float white=hash(gl_FragCoord.xy+vec2(frame*3.27,-frame*.81))-.5;
 vec2 film=tc*vec2(537.,381.)+vec2(17.,31.)*mod(frame,241.);
 float hiss=noise(vec2(film.x*.72+drift,film.y*.953))-.5;
 float chroma=noise(film*vec2(.18,.37)+white*.071)-.5;
 c+=white*mix(.048,.026,l)+hiss*.042+chroma*vec3(.033,.003,-.026);
 float wave=noise(vec2(frame*.475,tc.y*57.93+drift));
 float dropout=smoothstep(.928,.996,wave)*smoothstep(.53,.87,noise(film*vec2(.043,.87)));
 c+=dropout*(.08+.16*white);
 return c*(1.-.38*r*r-.07*smoothstep(.63,1.,r));
}

vec3 bodyCamera(vec2 q,float r){
 vec2 p=q*(.806+.184*r)+.5+readout*q.y;
 vec3 c=lensSample(p,vec2(1.+r*.24),q*r*2.35);
 float l=luma(c);
 c=mix(vec3(l),c,.87)*vec3(.972,1.016,1.044);
 c=c*(1.09-.065*c)+vec3(.013,.014,.017);
 float frame=floor(time*30.);
 float grain=hash(gl_FragCoord.xy+frame*1.683)-.5;
 c+=grain*mix(.049,.013,day)*(1.-smoothstep(.15,.83,l));
 return c*(1.-.32*r*r);
}

vec3 negative(vec2 q,float r){
 float frame=floor(time*24.);
 vec2 weave=vec2(hash(vec2(frame,17.)),hash(vec2(frame,99.)))-.5;
 vec2 p=.5+q*(.993+.004*r)+weave*.72/size;
 vec3 c=lensSample(p,vec2(1.02),q*r*.92);
 // Halation is a red-sensitive diffusion around bright edges.
 vec2 px=vec2(1.45*max(1.,size.y/810.))/size;
 vec3 bleed=max(textureLod(source,p+px,0.).rgb-.71,0.)+max(textureLod(source,p-px,0.).rgb-.71,0.)
           +max(textureLod(source,p+vec2(px.x,-px.y),0.).rgb-.71,0.)
           +max(textureLod(source,p+vec2(-px.x,px.y),0.).rgb-.71,0.);
 c+=vec3(.132,.049,.016)*luma(bleed)*(1.-luma(c));
 vec3 dye=mat3(1.034,.012,.008, .041,.976,.027, -.014,.006,.88)*c;
 float l=luma(c);
 vec3 shade=mix(vec3(.027,.032,.042),vec3(.019,.011,-.008),smoothstep(.1,.84,l));
 c=shade+dye*(.83+.41*dye-.282*dye*dye);
 c=mix(vec3(luma(c)),c,.91);
 c*=1.-.188*r;
 vec2 grainPos=tc*size/max(1.,size.y/1000.);
 float grain=hash(grainPos+frame*2.125)+hash(grainPos*.823+frame*.716)-1.;
 c+=grain*(.019+.026*sin(clamp(l,0.,1.)*3.14159))+.006*weave.x;
 return c;
}

void main(){
 vec2 q=tc-.5;
 float r=4.*dot(q*size,q*size)/dot(size,size);
 vec3 developed;
 if(lens==0)developed=lensSample(tc,vec2(1.),vec2(0.));
 else if(lens==1)developed=tapeCamera(q,r);
 else if(lens==2)developed=bodyCamera(q,r);
 else developed=negative(q,r);
 frag=vec4(onLens(source,tc,size,developed,lens==2?1.:lens==1?.88:.76),1.);
}
