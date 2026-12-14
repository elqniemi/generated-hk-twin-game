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
