// The two mask channels are linear coverage, not colour and opacity.
// Clamp to the interior of a cell at the selected mip level, so a word
// on an adjacent display never leaks onto a board viewed at an angle.
vec2 harbourMark(sampler2D sheet,vec2 cell,vec2 tc){
 vec2 grid=vec2(2.,8.);
 vec2 dx=dFdx(tc),dy=dFdy(tc);
 float fp=max(length(dx*vec2(512.,128.)),length(dy*vec2(512.,128.)));
 vec2 inset=clamp(fp,1.,32.)*vec2(1./512.,1./128.);
 vec2 address=(cell+clamp(tc,inset,1.-inset))/grid;
 vec2 cover=textureGrad(sheet,address,dx/grid,dy/grid).rg;
 return cover*float(all(lessThanEqual(abs(tc-.5),vec2(.5))));
}

vec3 harbourSign(sampler2D sheet,vec2 tc,float tag,vec3 accent,float range,float elevation){
 int id=int(tag+.5);
 vec2 cell=vec2(id%2,id/2);
 vec2 ink=harbourMark(sheet,cell,tc);
 vec3 paper=vec3(.024,.031,.047),letters=vec3(1.,.98,.93);
 if(id==1)letters=accent;
 if(id==2)paper=vec3(.011,.081,.224);
 if(id==3)paper=vec3(.013,.113,.132);
 if(id==4)paper=vec3(.014,.059,.293);
 if(id==5){paper=vec3(.56,.013,.047);accent=letters;}
 if(id==6)paper=vec3(.014,.104,.284);
 if(id==9)letters=accent;
 if(id==10||id==13)letters=vec3(.35,.754,1.);
 if(id==11)letters=accent;
 if(id==14)paper=vec3(.026,.046,.111);
 if(id==15)paper=vec3(.334,.042,.032);

 // Offset, long holds on three large screens. Cross-fade to a second
 // composition rather than stretching the lettering or flashing to white.
 float w=0.;
 if(id==3||id==4||id==6){
  float period=23.+float(id);
  float t=mod(time+float(id)*8.71,period);
  w=smoothstep(period*.56,period*.62,t)*(1.-smoothstep(period-1.6,period,t));
  vec2 p=tc*vec2(4.,1.);
  vec2 small=harbourMark(sheet,cell,(tc-vec2(.309,.5))/.55+.5);
  vec3 art;
  if(id==3){
   // Sunset behind stacked cut-paper hills.
   float horizon=tc.y+.041*sin(p.x*7.+t*.08)+.053*sin(p.x*2.7);
   float disc=1.-smoothstep(.261,.284,length(p-vec2(3.21,.457)));
   art=mix(vec3(.98,.26,.053),vec3(1.,.64,.238),tc.y)+disc*vec3(.38,.6,.35);
   art=mix(art,vec3(.36,.097,.022),smoothstep(.575,.601,horizon));
   art=mix(art,vec3(.025,.079,.086),smoothstep(.66,.675,horizon-.09*sin(p.x*4.)));
  }else if(id==4){
   // Iridescent arcs behind the electronics campaign.
   vec2 q=p-vec2(3.15,.84);
   float ring=length(q*vec2(.71,1.))+.082*sin(q.x*4.+t*.36);
   float band=exp(-11.*abs(ring-.551));
   art=vec3(.047,.06,.24)+mix(vec3(.885,.236,.80),vec3(.064,.857,1.),tc.y)*band;
   art+=vec3(.26,.22,.46)*exp(-23.*abs(ring-.78));
  }else{
   // Harbour sails in the bank's blue and ice-white palette.
   float x=p.x+.03*sin(t*.51);
   float sail=smoothstep(2.943,2.964,x)*smoothstep(3.101,3.126,x+p.y*.41)*
              (1.-smoothstep(3.11,3.129,x-p.y*.6))*(1.-smoothstep(.801,.82,p.y));
   art=vec3(.037,.278,.69)+vec3(.52,.56,.45)*sail+
       vec3(.103,.211,.24)*smoothstep(.73,.98,p.y+.051*sin(p.x*7.-t*.7));
  }
  paper=mix(paper,mix(paper*.72,art,smoothstep(.454,.772,tc.x)),w);
  ink=mix(ink,small,w);
 }
 vec2 pitch=tc*vec2(768.,192.);
 vec2 footprint=fwidth(pitch);
 float fine=1.-smoothstep(.23,.91,max(footprint.x,footprint.y));
 float led=1.-smoothstep(.28,.483,length(fract(pitch)-.5));
 float seams=1.-min(abs(fract(pitch.x/32.)-.5),abs(fract(pitch.y/32.)-.5))*2.;
 float boards=1.-.26*smoothstep(.945,.989,seams)*(1.-smoothstep(2.,11.,max(footprint.x,footprint.y)));
 float night=1.-smoothstep(.25,.91,day);
 vec3 light=letters*ink.r+accent*ink.g;
 float reach=smoothstep(360.,1810.,range);
 vec3 panel=paper*(.73+.24*night)+light*((.94+.72*night)*(1.+reach*.49));
 panel*=mix(1.,.346+led*1.418,fine)*boards;
 float through=exp(-range*airDensity(range,elevation)*.87);
 float edge=quality==0?1920.:quality==1?3110.:3810.;
 float fade=smoothstep(edge*.78,edge,range);
 return mix(airColor(),mix(panel,vec3(.091,.109,.137),fade),through);
}

// Mong Kok's double-sided signs. Positive channels sample the same
// bilingual glyphs as the shop fascia, with +4 for printed ink. Negative
// channels select continuous tubing, individual lamps, circular tubes,
// acrylic trays and round end caps at intervals of four.
// Shading happens before both renderers' light transport and wet glare.
void neonGlass(sampler2D sheet,vec2 tc,float channel,inout vec3 tint,inout float emission){
 float source=1.-smoothstep(.17,.91,day);
 float power=abs(channel),core=0.,body=1.;
 if(channel>=0.){
  vec2 texels=vec2(textureSize(sheet,0));
  vec2 dx=dFdx(tc),dy=dFdy(tc);
  float area=max(length(dx*texels),length(dy*texels));
  vec2 grid=vec2(80.,round(80.*texels.y/texels.x));
  vec2 cell=tc*grid;
  vec2 edge=min(fract(cell),1.-fract(cell));
  vec2 pad=min(vec2(.114),max(vec2(1.),vec2(.5*area))*grid/texels);
  vec2 safe=(floor(cell)+clamp(fract(cell),pad,1.-pad))/grid;
  float mask=textureGrad(sheet,safe,dx,dy).r;
  if(channel>=4.){
   // Reversed Latin type on the diffuser. Average ink coverage at a
   // distance instead of dropping a whole stroke at the alpha threshold.
   if(mask<.074)discard;
   float ink=smoothstep(.058,.593,mask);
   tint=mix(vec3(.899,.917,.884),tint,ink);
   emission=mix(.479,channel-4.,ink)*(.142+source*.908);
   return;
  }
  float line=mix(smoothstep(.173,.832,mask),clamp(mask*1.145,0.,1.),smoothstep(2.42,5.8,area));
  // Retain a little energy between the strokes when approaching a
  // distant word. Letter edges remain distinct from the external bloom.
  float scatter=0.;
#ifndef TRAIL_LITE
  vec2 p=(floor(cell)+clamp(fract(cell),.096,.904))/grid;
  scatter=textureLod(sheet,p,1.64).r*source;
  scatter*=smoothstep(.004,.069,min(edge.x,edge.y))*(1.-smoothstep(.052,.401,mask));
#endif
  if(line+.265*scatter<.052)discard;
  body=clamp(.321+.706*line+.104*scatter,.192,1.);
  core=line*line*.531;
  // Limit white phosphors before the bloom pass so neighbouring strokes
  // of a small character remain distinct on bright, wet nights.
  float pale=dot(tint,vec3(.236,.686,.078));
  power*=(.112+.91*line+.141*scatter)*(1.-.33*pale);
 }else if(power>=16.){
  float rim=length(tc*2.-1.);
  if(rim>1.)discard;
  tint*=1.-smoothstep(.825,1.,rim)*.41;
  emission=(power-16.)*source;
  return;
 }else if(power>=12.){
  // Reverse-painted perspex darkens where the returns overlap. Lateral
  // fluorescent tubes remain faintly visible through pale, wet acrylic.
  vec2 edge=min(tc,1.-tc);
  float edgeLight=smoothstep(.0,.069,min(edge.x,edge.y));
  float rib=cos(31.4159*tc.y)*(1.-smoothstep(.037,.193,fwidth(tc.y)));
  float seam=0.;
  if(power>=14.){
   power-=2.;
   // Wide boxes join three acrylic sheets. Attenuate the rubber gasket
   // with the pixel footprint before it can sparkle on a moving bus.
   float u=tc.x*3.,pixel=max(.001,fwidth(u));
   float overlap=abs(fract(u+.5)-.5);
   seam=(1.-smoothstep(.004,.004+pixel,overlap))*min(.6,.006/pixel);
  }
  tint*=.778+.219*edgeLight+rib*.028-seam*.483;
  emission=(power-12.)*(.142+source*.908)*(.669+.331*edgeLight+.052*rib-seam*.307);
  return;
 }else{
  float d=abs(tc.y*2.-1.);
  if(power>=8.){
   power-=8.;
   float radius=length(tc*2.-1.);
   d=abs(radius-.942)*17.12;
  }else if(power>=4.){
   power-=4.;
   float u=tc.x*.463;
   float fade=smoothstep(.216,.73,fwidth(u));
   float bulb=length(vec2((fract(u)-.5)*4.41,tc.y*2.-1.));
   d=mix(min(bulb,1.57),d+.204,fade);
  }
  float cover=1.-smoothstep(.71,1.143,d);
  float middle=max(0.,1.-d*d);
  float narrow=1.-smoothstep(.298,.743,fwidth(d));
  if(channel<=-8.&&d>1.)discard;
  core=mix(.494,middle*middle,narrow)*cover;
  body=.337+.631*cover;
  power*=.064+.676*cover+.436*core;
 }
 // White-hot centres, coloured glass on the shoulders. The unclipped
 // spectral source survives into the HDR reflection and bloom passes.
 tint=mix(tint,vec3(1.,.963,.872),(.036+.216*source)*core)*body;
 emission=power*(.154+1.084*source);
#ifdef TRAIL_LITE
 emission*=.894;
#endif
}
