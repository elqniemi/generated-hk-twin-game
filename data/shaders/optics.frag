// Condensed water on the front element. Beads form, merge into a short
// run under gravity, then empty. Simulate on the finished camera image
// so dirt on the lens never becomes part of a moving wall's history.
uniform float wetLens;
vec3 beadLayer(vec2 p,float frequency,float offset){
 vec2 location=p*frequency+offset;
 vec2 cell=floor(location);
 float id=hash(cell+offset*.13);
 if(id>.41)return vec3(0.);
 float tick=time*(.095+id*.47)+hash(cell+.511);
 float age=fract(tick);
 vec2 sampleID=cell+floor(tick)*vec2(.543,1.237);
 float a=hash(sampleID+2.7),b=hash(sampleID+6.1);
 float flow=smoothstep(.454+.21*a,.965,age);
 vec2 centre=vec2(.225+.55*a,.385+.364*b);
 centre+=vec2(.026*sin(flow*7.+a*6.),-.198-.15*a)*flow;
 float size=(.036+.095*id+.037*b)*smoothstep(.0,.082,age)*(1.-smoothstep(.822,.997,age));
 vec2 delta=fract(location)-centre;
 delta.y*=.9-.24*flow;
 delta.x*=1.+delta.y*1.6;
 float r=dot(delta,delta)/max(size*size,.000001);
 if(r>2.56)return vec3(0.);
 float fill=(1.-smoothstep(.13,2.41,r))*smoothstep(.008,.039,size);
 return vec3(delta/max(size,.012)*fill,fill);
}
vec3 onLens(sampler2D img,vec2 screen,vec2 dimensions,vec3 base,float coating){
 if(wetLens<.012)return base;
 vec2 aspect=vec2(dimensions.x/dimensions.y,1.);
 vec2 p=(screen-.5)*aspect;
 // Keep the focus of the picture readable. Stray beads near the
 // perimeter refract the lamps into small, defocused discs of light.
 float mask=smoothstep(.106,.397,length(p))*wetLens*coating;
 if(mask<.012)return base;
 vec3 lensDrop=beadLayer(p,6.53,7.23)+beadLayer(p,13.2,21.3)*.74;
 if(lensDrop.z<.003)return base;
 vec2 bend=lensDrop.xy/aspect;
 vec2 c=screen-.061*bend;
 vec2 px=vec2(.0031)/aspect;
 vec3 picked=(textureLod(img,c+px,0.).rgb+textureLod(img,c-px,0.).rgb+
              textureLod(img,c+vec2(px.x,-px.y),0.).rgb+textureLod(img,c+vec2(-px.x,px.y),0.).rgb)*.25;
 float rim=clamp(dot(lensDrop.xy,vec2(.42,-1.73)),0.,1.);
 vec3 pooled=picked*(.82+.38*rim)+(.13*picked+.038)*rim;
 return mix(base,pooled,clamp(.65*mask*lensDrop.z,0.,.86));
}

in vec2 tc;
out vec4 frag;
uniform sampler2D source,depthTex;
uniform int lens;
uniform vec2 size,readout;
uniform float softness,shutter;
uniform mat4 previousVP;
uniform vec3 deltaEye;
// The glass stays fixed to the vehicle when the passenger looks around.
// Intersect the actual seat ray with the side or end of its cabin. Opaque
// trim, seats and people have nearer scene depth and stop the ray first.
uniform vec3 cabin;
uniform mat4 vehicle;
uniform float paneRain,glassFocus;
uniform vec3 sweep,windshield,curve;
// Same six-facet crown as the actual screen and the two articulated
// blades. A rain bead grows back according to the last forward *or*
// return stroke at this exact point rather than fading the whole window.
float screenDepth(vec2 at){
 float q=clamp(3.*(at.x/windshield.y+1.),0.,6.);
 float a=floor(q)/3.-1.,b=a+1./3.;
 float shape=mix(1.-a*a,1.-b*b,fract(q));
 float v=clamp((at.y-windshield.x)/windshield.z,0.,1.);
 return curve.x+curve.y*(at.y-windshield.x)+curve.z*(1.-.75132*v)*shape;
}
float sweptWater(vec2 point){
 vec2 v=vec2(abs(point.x)-.024,point.y-windshield.x-.008);
 float r=length(v)/sweep.y,angle=atan(v.y,v.x+.00001);
 float coverage=smoothstep(.115,.131,r)*(1.-smoothstep(.988,1.006,r))*
                smoothstep(.111,.127,angle)*(1.-smoothstep(1.411,1.435,angle));
 float t=acos(clamp(1.-(angle-.117)/.655,-1.,1.))*.15915494;
 float since=min(fract(sweep.x-t),fract(sweep.x+t));
 float refill=smoothstep(.107,.938,since)*.78+.045;
 return mix(1.,refill,coverage);
}
float windowPosition(vec3 offset,out vec2 pane,out float metre,out float clearGlass){
 vec3 d=mat3(vehicle)*offset;
 vec3 eyeLocal=vehicle[3].xyz;
 vec2 t=(cabin.xz-sign(d.xz)*eyeLocal.xz)/max(abs(d.xz),vec2(.0001));
 if(sweep.z>.5&&d.z>.01&&t.y<1.53*t.x){
  for(int j=0;j<3;j++)
   t.y=(screenDepth(eyeLocal.xy+d.xy*t.y)-eyeLocal.z)/d.z;
 }
 float hit=min(t.x,t.y);
 vec3 at=eyeLocal+d*hit;
 pane=vec2(t.x<t.y?at.z:-at.x,-at.y);
 metre=hit*length(d);
 clearGlass=1.;
 if(sweep.z>.5&&t.y<t.x&&d.z>.0)clearGlass=sweptWater(at.xy);
 return hit<.985&&at.y>.31&&at.y<cabin.y-.09?1.:0.;
}

// A bead is a small convex secondary lens. It samples an inverted patch
// of the *moving* street and has a lower rim, a meniscus and a lit cap.
// The two size populations don't line up, even on a flat side window.
vec4 condensation(vec2 pos,float aa,float density,float phase){
 vec2 uv=pos*density+phase;
 vec2 cell=floor(uv);
 float a=hash(cell+phase),b=hash(cell.yx-7.9);
 vec2 d=fract(uv)-(.16+vec2(a,b)*.68);
 float r=(.032+.092*hash(cell.yx+31.8))*(1.+.164*glassFocus);
 d.y*=.67+.27*a;
 d.x+=d.y*(.29-.58*b);
 vec2 local=d/r;
 float edge=clamp(aa*density/r,.045,1.25);
 float m=(1.-smoothstep(1.-edge,1.+edge,length(local)))*smoothstep(.24,.91,hash(cell+12.4));
 return m*vec4(local,1.,smoothstep(.47,1.,length(local)));
}

// Defocused passenger glass. Integrate the street with a rounded iris
// before refracting it through each bead. Sample a footprint proportional
// to the circle of confusion, so the cost is bounded at 4K. In ordinary
// play glassFocus is zero and there is no image pyramid.
vec3 rackStreet(vec3 col,vec2 p,float pane,float ray){
 float radius=glassFocus*min(36.,size.y*.025)*
              clamp(1.-pane/max(ray,.01),0.,1.);
 if(radius<.62)return col;
 float level=clamp(log2(radius*.51),0.,5.);
 vec3 light=vec3(0.);
 // Two interleaved pentagons and a central sample. Expand highlights
 // during the integration to keep tiny neon letters luminous in bokeh.
 vec2 direction=vec2(.9962,.0872);
 int taps=quality>2?10:7;
 mat2 stepAngle=quality>2?mat2(.809017,.587785,-.587785,.809017):
                          mat2(.62349,.781831,-.781831,.62349);
 for(int i=0;i<10;i++){
  if(i>=taps)break;
  vec2 q=p+direction*(radius*(i%2==0?.817:.442))/size;
  vec3 c=textureLod(source,clamp(q,vec2(.001),vec2(.999)),level).rgb;
  vec3 c2=c*c;
  light+=c2*(1.+c2*.92);
  direction=stepAngle*direction;
 }
 vec3 centre=textureLod(source,p,level).rgb;
 light=(light+(centre*centre)*(1.+centre*centre*.92))/float(taps+1);
 vec3 image=sqrt(max(vec3(.0),(sqrt(1.+3.68*light)-1.)/1.84));
 return mix(col,image,smoothstep(.62,2.4,radius));
}

vec3 passengerGlass(vec3 col,vec2 p,vec2 st,float range){
 if(paneRain<.01||range>4.)return col;
 float pixel=max(.00039,range*.93/size.y);
 vec4 drop=condensation(st,pixel,19.1,2.3)+.79*condensation(st,pixel,48.25,.331);
 // Water moves in bursts. The head leaves a much thinner trail with a
 // wavering highlight, always downhill in vehicle coordinates.
 float lane=floor(st.x*9.78);
 float seedling=hash(vec2(lane,3.54));
 float y=st.y*1.78;
 float x=fract(st.x*9.78)-.2-.60*seedling;
 x+=sin(11.9*y+seedling*34.)*.034+sin(y*35.2+lane)*.012;
 float age=time*(.161+.126*seedling)+seedling*17.82;
 float head=fract(y-age+.107*sin(age*6.283)-.5)-.5;
 float tail=exp(-abs(x)*(85.-29.*glassFocus))*smoothstep(-.44,-.01,head)*(1.-smoothstep(.0,.015,head));
 vec2 q=vec2(x*19.,head*59.)/(1.+.41*glassFocus);
 float m=(1.-smoothstep(.74,1.18,length(q)))*smoothstep(.29,.77,seedling);
 drop+=m*vec4(q,1.,smoothstep(.43,1.,length(q)));
 drop.z+=tail*.32*glassFocus;
 float coverage=clamp(drop.z+tail*.54,0.,1.)*paneRain;
 if(coverage<.01)return col;
 vec2 slope=drop.xy/max(.32,drop.z);
 vec2 bend=vec2(slope.x,-slope.y);
 vec3 other=textureLod(source,clamp(p-bend*.072,.002,.998),0.).rgb;
 float glint=smoothstep(.22,.96,dot(slope,vec2(-.49,.8)));
 vec3 rim=vec3(.50,.73,.81)*(.092+.78*glint)*min(1.,drop.w+tail*.55);
 vec3 wet=other*vec3(.91,.966,1.02)+rim*.87;
 if(glassFocus>.0){
  // The shadow at the top contrasts with a bright, inverted lower cap.
  float meniscus=smoothstep(.32,.86,length(slope));
  float shine=smoothstep(.04,.44,slope.y)*(1.-smoothstep(.59,.98,length(slope)));
  float cap=1.-smoothstep(.0,.44,length(slope-vec2(-.21,.47)));
  vec3 spec=vec3(.91,.97,1.)*(shine*.63+cap*.66);
  vec3 sharp=other*(.82-.32*meniscus)+spec+rim*.36;
  wet=mix(wet,sharp,glassFocus);
 }
 return mix(col,wet,min(1.,coverage*(.64+.35*glassFocus-.19*smoothstep(.45,2.,range))));
}


float luma(vec3 x){return dot(x,vec3(.2126,.7152,.0722));}

// Integrate over the shutter after the temporal resolve. Use the actual
// undistorted scene coordinate for depth and velocity. All modes, including
// Fast, need just the preceding camera transform, no extra history image.
vec3 expose(vec3 centre,vec2 p){
 if(shutter<=.0&&cabin.x<=.0)return centre;
 float d=textureLod(depthTex,p,0.).x;
 vec3 ray=pointAt(p,d);
 vec2 coord=vec2(0.);
 float distanceToPane=0.,outside=1.;
 if(cabin.x>.0){
  float drops;
  outside=windowPosition(ray,coord,distanceToPane,drops);
  if(outside>.5){
   if(glassFocus>.0)centre=rackStreet(centre,p,distanceToPane,length(ray));
   centre=mix(centre,passengerGlass(centre,p,coord,distanceToPane),drops);
   if(glassFocus>.045)return centre;
  }
 }
 if(shutter<=.0)return centre;
 vec4 before=previousVP*vec4(ray+deltaEye*outside,1.);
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
 // Keep amber practicals and the blue shadows under a moving canopy
 // apart. The handheld stock remains neutral outside a rainy saloon.
 if(cabin.x>.0&&paneRain>.0&&sweep.z==.0){
  float blue=(1.-smoothstep(.09,.49,l));
  vec3 transfer=(c-vec3(.23)) * vec3(1.34,1.25,1.03)+vec3(.19,.254,.199);
  transfer+=blue*vec3(-.011,.025,.061);
  c=mix(c,transfer,.88*paneRain);
 }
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
