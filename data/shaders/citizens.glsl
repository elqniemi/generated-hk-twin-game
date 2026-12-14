// The index of a two-metre interval in E selects the outfit. Its
// remainder and uv are unsmoothed bind-space metres, shared by every
// animation frame and LOD. Material numbers match Cycle::Finish.
float garmentBand(float d,float halfWidth,float pixel){
 float p=max(.00013,pixel*.57);
 return (1.-smoothstep(max(.0,halfWidth-p),halfWidth+p,abs(d)))*min(1.,halfWidth/p);
}
float garmentRepeat(float u,float spacing,float halfWidth,float pixel){
 float local=(fract(u/spacing+.5)-.5)*spacing;
 return garmentBand(local,halfWidth,pixel)*(1.-smoothstep(.26,.64,pixel/spacing));
}

void citizenFinish(int material,vec2 coord,float key,vec3 world,vec3 v,float dist,
                   inout vec3 n,inout vec3 a,inout float rough){
 float code=floor(-key*.5);
 vec3 p=vec3(coord,key+2.*code+1.);
 float style=mod(code,16.);
 bool female=mod(code,32.)>=16.;
 float detail=1.-smoothstep(5.,12.5,dist);
 float edge=1.-clamp(dot(v,n),0.,1.);
 vec3 footprint=max(vec3(.00016),fwidth(p));
 float x=abs(p.x),y=p.y+(female?.097:.0);
 float height=0.;
 if(material==140){
  // The sleeve follows the A-pose. Continue a woven pattern round the
  // arm and take up a little extra cloth at each shoulder blade.
  float arm=max(.0,x-.183);
  vec2 q=vec2(p.x+p.z*.61,y+.04*p.z-.36*arm);
  q.y+=.007*sin(27.*p.x+8.*p.z)+.004*sin(42.*p.z-12.*p.x);
  vec2 px=max(vec2(.00016),fwidth(q));
  rough=.779;
  if(style>=2.&&style<=4.){
   float span=style==3.?.081:.059;
   float warp=garmentRepeat(q.x,span,span*.133,px.x);
   float weft=garmentRepeat(q.y,span,span*.133,px.y);
   float pin=garmentRepeat(q.x+.34*span,span,.0019,px.x)+garmentRepeat(q.y-.34*span,span,.0019,px.y);
   vec3 tint=style==4.?vec3(.97,.62,.44):vec3(.94,.89,.79);
   a*=1.-.196*warp-.184*weft;
   a=mix(a,tint,min(.39,.267*pin));
  }else if(style==5.||style==6.){
   float stripe=garmentRepeat(q.y,.067,.0105,px.y);
   a=mix(a,style==5.?vec3(.067,.093,.122):vec3(.86,.841,.772),.417*stripe);
  }else if(style==7.||style==8.){
   a*=1.-.232*garmentRepeat(q.x,.018,.00295,px.x);
  }else if(style>=12.&&style<15.){
   // Dark insets and topstitching follow the rolled jacket edge.
   float splice=abs(x-.112-.055*(y-1.11));
   a*=1.-.25*garmentBand(splice,.002,px.x);
   rough=.659;
  }
  float front=smoothstep(.039,.084,p.z);
  float back=1.-smoothstep(-.072,-.015,p.z);
  float yoke=q.y-1.377+.119*x;
  float seam=garmentBand(yoke,.0025,px.y);
  float inset=garmentBand(yoke+.006,.0018,px.y);
  float hem=garmentBand(q.y-.945,.0033,px.y);
  if(style==15.){
   // Staff and team tops keep their authored colour and badge.
   float tape=garmentBand(yoke-.039,.0054,px.y)*smoothstep(.107,.183,x);
   a=mix(a,vec3(.91,.853,.759),tape*.52);
  }
  float neck=y-1.478-.472*x;
  float collar=garmentBand(neck,.014,px.y)*(1.-smoothstep(.05,.101,x))*front;
  a*=1.-.21*collar-.154*hem+(.121*inset-.263*seam)*back;
  if((style>=2.&&style<=4.)||style==15.){
   float shirt=front*(style==15.?smoothstep(1.307,1.343,y):1.);
   float placket=garmentBand(x-.013,.0017,px.x);
   float button=garmentBand(length(vec2(x,(fract((y-1.421)/.094+.5)-.5)*.094)),.0043,max(px.x,px.y));
   a*=1.-.32*shirt*placket;
   a=mix(a,vec3(.873,.851,.791),.827*shirt*button);
  }
#ifndef TRAIL_LITE
  float fabric=1.-smoothstep(.003,.012,max(px.x,px.y));
  // Compression folds at the waist, elbows and shoulder. The normal
  // perturbation is evaluated in screen space on the posed triangle.
  float bend=sin(q.y*82.+x*42.+sin(q.x*24.)*2.);
  float gather=.19+.81*smoothstep(.04,.31,abs(y-1.303)+arm*.35);
  float roll=sin(63.*q.x-11.*q.y+sin(q.y*23.)*1.35);
  float crease=(.52*bend+.48*roll)*gather;
  float slub=(noise(q*vec2(91.,327.))-.5)*fabric;
  a*=1.+detail*(.092*crease+.188*slub)+.057*edge*edge;
  height=.00269*crease+.00033*slub+.00069*(inset-seam)*back+.00088*collar;
#endif
 }else if(material==141){
  // Faded twill with double outseams, a waistband and a knee break.
  rough=.749;
  float knee=garmentBand(y-.484,.083,.162);
  float seam=garmentBand(p.z+.01,.0027,footprint.z)*smoothstep(.103,.149,x);
  float belt=garmentBand(p.y-.979,.010,footprint.y);
  a*=1.+.086*knee-.177*seam-.147*belt;
#ifndef TRAIL_LITE
  float fold=sin(y*103.+p.z*37.+sin(x*38.)*2.);
  float weave=garmentRepeat(y+x*.46,.004,.0011,footprint.y+footprint.x*.46);
  height=.0016*fold*(.22+.78*knee)-.00074*seam;
  a*=1.+.096*weave+.051*fold*(.16+.84*knee)*detail;
#endif
 }else if(material==142){
  rough=.602;
  // The skin mesh already carries face colour, brows and occlusion.
  // Keep the eye socket cool and red light in the cheeks and ears.
  float cheek=y-1.608;
  float face=smoothstep(.054,.11,p.z)*detail;
  float flush=max(0.,1.-abs(x-.043)*23.-abs(cheek)*28.)*face;
  float socket=max(0.,1.-abs(x-.032)*34.-abs(y-1.655)*48.)*face;
  a*=vec3(1.,.98,.967)+flush*vec3(.048,-.057,-.039)-socket*vec3(.208,.19,.16);
  a+=vec3(.041,.012,.008)*edge*edge;
#ifndef TRAIL_LITE
  float freckle=noise(vec2(p.x+p.z*.37,y)*323.)-.5;
  float close=1.-smoothstep(.0008,.0043,max(footprint.x,footprint.y));
  a*=1.+.063*freckle*close;
  height=.00013*freckle*close;
#endif
 }else if(material==143){
  // Broad clumps remain visible after fine fibres become subpixel.
  float flow=p.x*1.12+p.z*.73+.019*sin(y*25.+p.z*22.)+.004*sin(y*37.+p.x*68.);
  float w=max(.00021,fwidth(flow));
  float locks=(noise(vec2(flow*104.,y*16.36))-.5)*2.*(1.-smoothstep(.005,.013,w));
  rough=.466;
#ifndef TRAIL_LITE
  float strand=sin(flow*1473.+sin(flow*51.)*2.)*(1.-smoothstep(.00076,.0024,w));
  locks+=strand*.59;
  height=.00041*locks;
  rough+=.091*locks;
#endif
  a*=1.+.196*locks+.138*edge;
 }else if(material==144){
  rough=.583;
#ifndef TRAIL_LITE
  a*=1.+.073*detail*(noise(vec2(x+p.z*.71,y)*197.)-.5);
#endif
 }else if(material==145){
  // Eight sewn gores. The cut of the valance follows the scalloped
  // edge instead of a circular ring floating inside the hem.
  float radius=length(p.xz);
  float gore=atan(p.x,p.z+1.e-7)*1.273239545;
  float phase=fract(gore);
  float seam=radius*min(phase,1.-phase)*.7854;
  float border=radius+.038*sin(3.14159265*phase)-.568;
  float pixel=max(footprint.x,footprint.z);
  float rib=garmentBand(seam,.0027,pixel);
  float welt=garmentBand(border,.009,pixel);
  float piping=garmentBand(border+.024,.0025,pixel);
  vec3 tape=mix(vec3(.731,.755,.768),vec3(.104,.151,.208),smoothstep(.36,.67,a.r+a.g));
  a*=1.-.327*rib;
  a=mix(a,tape,.57*welt+.72*piping);
  // Wet highlights concentrate on the stretched panel crests.
  float crest=sin(phase*3.14159265);
  rough=.546-wet*(.203+.084*crest);
  a*=1.+.079*crest;
#ifndef TRAIL_LITE
  // Beads collect on the upper surface. View filtering turns them
  // into a smooth wet sheen before their spacing drops below a pixel.
  float clear=(1.-smoothstep(.003,.009,pixel))*wet*smoothstep(.0,.56,n.y);
  vec2 cell=p.xz*53.;
  float phaseDrop=hash(floor(cell));
  vec2 d=fract(cell)-.25-.5*vec2(phaseDrop,fract(phaseDrop*41.11));
  float bead=clear*(1.-smoothstep(.045,.191,length(d)))*step(.395,phaseDrop);
  height=.00087*bead-.00071*rib+.00057*welt+.0057*crest*smoothstep(.16,.53,radius);
  rough-=.172*bead;
  a*=1.+bead*.167;
#endif
 }else if(material==146){
  rough=.312;
 }else{
  rough=.294;
  a+=vec3(.043,.046,.048)*edge;
 }
#ifndef TRAIL_LITE
 // Reconstruct a local relief normal from derivatives of world position
 // and bind-space height, so leaning, turning, and handedness all follow
 // the rig. The determinant guard covers degenerate and edge-on faces.
 vec3 dx=dFdx(world),dy=dFdy(world);
 vec3 u=cross(dy,n),w=cross(n,dx);
 float det=dot(dx,u);
 vec3 slope=u*dFdx(height)+w*dFdy(height);
 n=normalize(n-sign(det)*slope*(detail/max(abs(det),1.e-8)));
#endif
}
