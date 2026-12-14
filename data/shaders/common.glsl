uniform vec3 eye;
uniform float nearPlane;
float cameraNear(){return nearPlane>0.?nearPlane:.075;}
float viewDistance(float d){
 float n=cameraNear();
 return n/((1.-d)+d*(n/cameraFar));
}
uniform float time,day,wet,cloud,seed;
uniform mat4 invVP;
uniform int quality;
float hash(vec2 v){
 vec3 p=fract(vec3(v.xyx)*vec3(.1031,.1030,.0973));
 p+=dot(p,p.yzx+33.33);
 return fract((p.x+p.y)*p.z);
}
float noise(vec2 p){
 vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
 return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
uniform sampler2D dome;
uniform int weather;
// The same cell address is used by a fitted lower sash and the single
// elevation quad. A neighbour's light shouldn't jump when a mesh streams in.
float facadeCircuit(vec2 cell,uint salt){
 uvec2 c=uvec2(max(cell,vec2(0.)));
 uint a=(c.x*0x9e3779b9u)^(c.y*0x94d049bbu)^uint(floor(seed*100.+.5))^salt;
 a^=a>>16u;a*=0x7feb352du;a^=a>>15u;a*=0x846ca68bu;a^=a>>16u;
 return float(a>>8u)*(1./16777216.);
}
float flatCircuit(vec2 cell, out float roll, out float suite){
 roll=facadeCircuit(cell,0u);
 suite=facadeCircuit(floor(cell*vec2(.5,1.)),31u);
 return smoothstep(.57,.76,suite*.7+roll*.3);
}
vec3 flatLamp(float suite,float roll){
 vec3 warm=mix(vec3(1.,.452,.163),vec3(1.,.817,.463),roll);
 return mix(warm,vec3(.62,.85,1.),smoothstep(.795,.924,suite));
}
float officeCircuit(vec2 cell,float greenByte,out float roll,out float suite,
                    out float floorKey,out vec3 lamp){
 vec2 group=floor(cell/vec2(3.,1.));
 roll=facadeCircuit(cell,0u);
 suite=facadeCircuit(group,99u);
 floorKey=facadeCircuit(vec2(greenByte,cell.y),73u);
 float warm=facadeCircuit(group,27u);
 lamp=mix(vec3(1.,.618,.279),vec3(.631,.827,1.),smoothstep(.23,.69,warm));
 return smoothstep(.57,.74,suite*.599+floorKey*.316+roll*.085);
}

// Area of a repeated narrow strip under the pixel. Once a period is
// subpixel, the visible fraction tends to its exact mean. In particular
// thin bright fins must not flicker or grow thick at skyline distances.
float facadeStrip(float x,float period,float width,float pixel){
 float d=abs(mod(x+.5*period,period)-.5*period);
 pixel=clamp(pixel,.0005,period);
 float halfSpan=.5*(pixel+width);
 // At the seam a broad strip can cover the pixel from both sides.
 float cover=clamp(halfSpan-d,0.,min(width,pixel))+max(halfSpan+d-period,0.);
 return mix(cover/pixel,width/period,smoothstep(period*.67,period,pixel));
}

// Maritime haze scatters the lamps around the harbour. Keep darker skies
// high on the hills and away from the core of the two urban shores.
float airDensity(float range,float elevation){
 // The moist layer over the harbour is shallow. Preserve detail through
 // the foreground and accumulate a denser blue veil on the back hills.
 float high=smoothstep(26.,395.,(elevation+eye.y)*.5);
 float back=smoothstep(2100.,6750.,range);
#ifdef FILM_MASTER
 // Reserve a small amount of contrast in the far foothills for the grade.
 // Near-street haze and all weather dynamics stay unchanged.
 float lens=1.-.31*smoothstep(1650.,7640.,range);
#else
 float lens=1.;
#endif
 if(weather==0)return mix(.00033,.000454,back)*(1.-.313*high)*lens;
 float k=weather==1?.000194:weather==2?.000368:weather==3?.000948:weather==5?.000477:.000335;
 return k*(1.-.236*high)*lens;
}
float harbourSky(){
 float range=length((eye.xz-vec2(1024.,2075.))*vec2(.72,1.));
 return (1.-smoothstep(2100.,12800.,range))*(1.-smoothstep(180.,1280.,eye.y));
}
vec3 airColor(){
 if(weather==0)return vec3(.234,.322,.456);
 if(weather==1)return vec3(.609,.710,.813);
 if(weather==2)return vec3(.082,.107,.177)+vec3(.124,.093,.069)*harbourSky();
 if(weather==3)return vec3(.603,.647,.667);
 if(weather==5)return vec3(.055,.078,.134)+vec3(.143,.118,.123)*harbourSky();
 return vec3(.879,.661,.495);
}

// LED billboards share normalized artwork coordinates, even across a fold.
// Horizontal offsets of 2 select a quieter wash, 4 the light-box grid and
// 6 the curtain of small gold lamps. Filter fine details into their mean
// luminance as they recede below a pixel, to avoid flicker in moving shots.
vec3 ledDisplay(vec2 st,vec3 ink,float intensity,float range){
 vec2 p=vec2(mod(st.x+.5,2.)-.5,st.y);
 float t=time*1.14;
 vec3 panel;
 if(st.x>5.5){
  vec2 grid=p*vec2(71.,23.);
  float strand=hash(vec2(floor(grid.x),4.));
  grid.y+=strand*7.;
  vec2 cell=floor(grid);
  vec2 a=fract(grid)-.5;
  float fade=smoothstep(.25,1.08,max(fwidth(grid.x),fwidth(grid.y)));
  float power=.63+.37*sin(61.*hash(cell)+t*1.76);
  float spot=exp(-dot(a,a)*52.);
  float wire=1.-smoothstep(.017,.079,abs(a.x));
  float glow=mix(.18*wire+power*spot*1.71,.105,fade);
  panel=ink*(.085+glow*(.68+strand*.67))+.032;
 }else if(st.x>3.5){
  vec2 grid=p*vec2(17.,21.);
  vec2 pixel=floor(grid),q=abs(fract(grid)-.5);
  float mask=1.-smoothstep(.314,.377,max(q.x,q.y));
  float fade=smoothstep(.28,1.2,max(fwidth(grid.x),fwidth(grid.y)));
  float band=sin(dot(pixel,vec2(.397,.228))+t*.93+1.6*sin(pixel.y*.17-t*.54));
  float level=smoothstep(-.78,.42,band+.15*hash(pixel));
  vec3 shell=vec3(.082,.083,.105)*(.42+.74*hash(pixel));
  panel=shell+mix(mask,.48,fade)*ink*(.082+level);
 }else{
  vec2 q=p-.5;
  float x=q.x+.24*sin(t*.71);
  float h=q.y+.286*sin(4.3*x-t*.8)+.141*sin(5.5*q.x+t*.63);
  float arc=exp(-h*h*11.);
  float line=exp(-abs(h-.087)*39.);
  float edge=smoothstep(.36,.97,sin(39.*h+t*2.7));
  vec3 glow=mix(ink,ink.brg,.36+.28*sin(3.2*p.x+t*.38));
  panel=st.x>1.5 ? ink*(.56+.21*arc+.114*sin(t*.81+p.x*4.+p.y))
                  : mix(ink*.118,glow,arc)+ink*(.094+.19*edge*arc)+.56*line;
  float filterWidth=fwidth(p.y)*224.;
  panel*=1.-.094*(1.-smoothstep(.1,.48,filterWidth))*(.5+.5*cos(p.y*1407.4));
 }
 return mix(panel*intensity*(1.-day*.17),airColor(),1.-exp(-range*.00053));
}
// Cool cloud tops and the last reflected daylight beneath the western
// cloud deck. Integrate the same low-angle tint into the city haze.
vec3 duskHorizon(vec3 d){
 float west=clamp(dot(d,vec3(-.92,0.,.39)),0.,1.);
 float halo=.348+.652*west*west;
 float angle=d.y+.006-.046*smoothstep(16.,472.,eye.y);
 return vec3(.175,.074,.029)*halo*exp(-abs(angle)*6.37);
}
vec3 sky(vec3 d){
 float facing=weather==4?.871:.224;
 float u=atan(d.x,-d.z)*.15915494+facing+sin(time*.012)*.019;
 float v=acos(clamp(d.y,0.,1.))*.63661977;
 vec3 photo=textureLod(dome,vec2(u,clamp(v,.001,.992)),0.).rgb;
 if(weather==0){
  float luminance=dot(photo,vec3(.26,.64,.1));
  float breaks=smoothstep(.355,.852,luminance);
  vec3 clouds=photo*vec3(.265,.393,.592)+vec3(.009,.025,.077);
  float veil=exp(-abs(d.y-.074)*4.37);
  clouds+=vec3(.111,.04,.034)*veil*breaks;
  return mix(airColor(),clouds,smoothstep(-.044,.151,d.y))+duskHorizon(d)*(.84+.67*breaks);
 }
 if(weather==1)photo=photo*vec3(.93,.989,1.03)+vec3(.025);
 if(weather==2){
  float city=harbourSky();
  photo=photo*vec3(.13,.21,.36)+vec3(.008,.018,.062);
  float veil=exp(-max(0.,d.y)*4.66)*city;
  photo=mix(photo,vec3(.074,.093,.142),.36*city)+vec3(.143,.108,.107)*veil;
  return mix(airColor(),photo,smoothstep(-.02,.244,d.y));
 }
 if(weather==5){
  // Low stratus catches a warmer, localized glow above the two shores.
  float city=harbourSky();
  vec3 clouds=photo*vec3(.105,.146,.209)+vec3(.005,.007,.025);
  clouds+=vec3(.126,.071,.065)*city*exp(-max(0.,d.y)*2.34);
  return mix(airColor(),clouds,smoothstep(.0,.32,d.y));
 }
 if(weather==3)photo*=vec3(.71,.783,.824);
 if(weather==4)photo=photo*vec3(1.,.844,.763)+vec3(.044,.018,.012);
 return mix(airColor(),photo,smoothstep(-.044,.125,d.y));
}
vec3 pointAt(vec2 tc,float depth){
 vec4 p=invVP*vec4(tc*2.-1.,depth*2.-1.,1.);
 return p.xyz/p.w;
}

// A sparse set of 2025 LandsD orthophotos uses a fixed world grid.
// Keep explicit gradients independent of the page slot and apron. The
// derivatives of fract(tile) alone would create very coarse seams at joins.
uniform sampler2DArray district;
uniform sampler2DArray basin;
uniform int hasBasin;
uniform int hasDistrict;
uniform vec2 region;
int districtSlot(vec2 c){return int(dot(mod(c,3.),vec2(1.,3.))+.5);}
bool hasPage(vec2 c){return (hasDistrict&(1<<districtSlot(c)))!=0;}
vec3 mapDetail(vec2 p,vec3 fallback){
 if(hasDistrict==0)return fallback;
 vec2 grid=(p+vec2(5000.,13000.))/vec2(3750.,3000.);
 vec2 cell=floor(grid);
 vec2 delta=abs(region-cell);
 vec2 pixel=grid*vec2(1500.,1200.)/vec2(1536.,1236.);
 vec2 dx=dFdx(pixel),dy=dFdy(pixel);
 if(max(delta.x,delta.y)>1.||!hasPage(cell))return fallback;
 // Fade only at a missing neighbour. Retain the full source image
 // across populated edges. Test the diagonal for re-entrant corners.
 vec2 q=fract(grid);
 vec2 limit=min(q,1.-q)*vec2(3750,3000);
 float edge=148.;
 if(min(limit.x,limit.y)<edge){
  vec2 s=step(vec2(.5),q)*2.-1.;
  if(limit.x<148.&&!hasPage(cell+vec2(s.x,0)))edge=limit.x;
  if(limit.y<148.&&!hasPage(cell+vec2(0,s.y)))edge=min(edge,limit.y);
  if(max(limit.x,limit.y)<148.&&!hasPage(cell+s))edge=min(edge,length(limit));
 }
 float fade=smoothstep(0.,148.,edge)*(1.-smoothstep(2200.,2840.,length(p-eye.xz)));
 if(fade<.0001)return fallback;
 float slot=float(districtSlot(cell));
 vec2 uv=(fract(grid)*vec2(1500,1200)+18.)/vec2(1536.,1236.);
 vec3 observed=textureGrad(district,vec3(uv,slot),dx,dy).rgb;
 if(hasBasin!=0){
  float south=step(3104.,p.y);
  vec2 rel=p-mix(vec2(-362.,2088.),vec2(-944.,3096.),south);
  vec2 shore=min(rel,vec2(2048.,1024.)-rel);
  float inset=min(shore.x,shore.y);
  float weight=smoothstep(9.,61.,inset)*(1.-smoothstep(1240.,2120.,length(p-eye.xz)));
  if(weight>.0001){
   vec3 u=vec3(rel/2048.+vec2(0.,south*.5),0.);
   vec2 deriv=vec2(3750.,3000.)*vec2(1536.,1236.)/vec2(1500.,1200.)/2048.;
   observed=mix(observed,textureGrad(basin,u,dx*deriv,dy*deriv).rgb,weight);
  }
 }
 // Match luminance and chromaticity to the outer 20 m ortho mosaic.
 return mix(fallback,observed*vec3(1.16,1.19,1.204)+vec3(.056,.069,.045),fade);
}

// True orthophotos carry the roof colour and the large-scale pattern of
// rooftop plant. Use a restrained contribution so shadows, vegetation and
// adjoining façades in coarse imagery don't turn the whole roof dark.
vec3 roofOrtho(vec2 p,vec3 finish,sampler2D source){
 vec2 loc=(p+vec2(35000.,28000.))/vec2(64000.,48000.);
 vec3 photo=mapDetail(p,texture(source,loc).rgb);
 vec3 neutral=clamp(photo*vec3(1.12,1.01,1.)-vec3(.06,.099,.125),.09,.86);
 return mix(finish,neutral,.56);
}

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

// A ribbon provides the history of the propeller or moving waterline.
// Turbulence lives in the water's frame, not the ship's, so the irregular
// edges and fine bubbles stay behind while the vessel changes heading.
vec4 wakeScatter(vec2 p,vec2 along,float thrust,float range){
 vec2 drift=time*vec2(.237,-.161);
 float whirl=noise(p*.547+drift*.64);
 float veins=noise(p*1.419+vec2(whirl*1.6,-whirl)+drift);
 float far=smoothstep(66.,286.,range);
 float broken=whirl*.6+veins*.4;
 float lateral=abs(along.x+(broken-.5)*.564);
 float broad=1.-smoothstep(.036,.987,lateral);
 float ridge=1.-smoothstep(.012,.196,abs(lateral-.456));
 float turbulence=smoothstep(.265,.707,broken);
 float foam=mix(.119+1.048*turbulence,.688,far);
 float bubble=0.;
 if(quality>0&&range<181.){
  float fine=noise(p*6.41-drift*2.7+veins*.69);
  float beads=noise(p*17.66+drift*4.413);
  float close=1.-smoothstep(8.,95.,range);
  bubble=(smoothstep(.489,.691,.55*fine+.45*beads+broken*.278-.121)-.271)*close;
  foam+=.627*bubble;
 }else if(quality==0&&range<146.){
  // One fine layer breaks the bow streak into irregular foam pockets.
  float specks=noise(p*11.74+veins*2.58+drift*2.81);
  float nearWeight=1.-smoothstep(24.,146.,range);
  bubble=(smoothstep(.339,.679,.72*specks+.28*veins)-.425)*nearWeight;
  foam=max(.034,foam*(1.+.347*nearWeight+1.43*bubble)+.126*bubble);
 }
 float opacity=(broad*.787+ridge*.242)*thrust*foam;
 vec3 tint=mix(vec3(.334,.465,.51),vec3(.793,.911,.936),sqrt(day));
 tint*=.842+.242*turbulence+.276*bubble;
 return vec4(tint,clamp(opacity,0.,.89));
}
vec4 waterlineShade(vec3 tint,vec2 st){
 float crossHull=1.-smoothstep(.451,1.,abs(st.x));
 float ends=1.-smoothstep(.349,.5,abs(st.y-.5));
 return vec4(tint*(.81+.73*day),crossHull*ends*.716);
}

// Only surveyed vertical seawalls receive this tide stain. Anchor the
// panel joints and mineral runoff to world coordinates across tile cuts.
void quayFinish(sampler2DArray tiles,vec3 p,float range,inout vec3 n,inout vec3 colour,
                inout float rough,inout float shine){
 vec2 q=vec2(abs(n.z)>abs(n.x)?p.x:p.z,p.y);
 float concrete=texture(tiles,vec3(q*.418,12.)).g;
 float close=1.-smoothstep(27.,94.,range);
 float grain=close>.01?texture(tiles,vec3(q*1.196,21.)).g:.5;
 float panel=q.x*.323;
 float seam=abs(fract(panel+.5)-.5);
 float aa=max(.0001,fwidth(panel));
 float joint=(1.-smoothstep(.0012,.0038+aa,seam))*min(1.,.0048/aa);
 float streak=noise(q*vec2(1.86,.216));
 float run=noise(q*vec2(7.84,.417)+streak*.67);
 float salt=smoothstep(.57,.786,.72*streak+.28*run);
 float mark=p.y+.394*concrete-.147*run+.577*(grain-.5);
 float dark=1.-smoothstep(1.184,1.681,mark);
 float moss=1.-smoothstep(.976,1.267,mark);
 float pigment=.741+.861*(concrete-.5)+.335*(grain-.5)+.139*hash(vec2(floor(panel),7.));
 pigment*=1.-.346*joint-.127*salt-.089*streak;
 colour*=max(.22,pigment);
 colour*=mix(vec3(1.),vec3(.512,.597,.566),dark);
 colour*=mix(vec3(1.),vec3(.67,.82,.643),moss);
 n=normalize(n+vec3(-n.z,.419,n.x)*(.226*close*(grain-.5)+joint*.16));
 rough=.856-.427*dark-.16*wet;
 shine=.061*dark;
}

// E on the original terrain carries a shore influence. Preserve the
// separate material and UVs of everything subsequently built on top.
void foreshore(sampler2DArray tiles,sampler2DArray fineTiles,vec3 p,vec3 normal,float influence,float range,
               inout vec3 n,inout vec3 albedo,inout float rough,inout float shine){
 float weight=smoothstep(.041,.63,influence)*(1.-smoothstep(74.,246.,range));
 if(weight<.003)return;
 vec3 axis=abs(normalize(normal));
 vec2 q=mat2(.844,.536,-.536,.844)*p.xz;
 float cluster=noise(q*.314+p.y*vec2(.17,.33));
 float grade=1.-axis.y;
 float rock=smoothstep(.007,.091,grade+.039*(cluster-.5));
 weight*=max(rock,1.-smoothstep(1.61,3.54,p.y+.91*(cluster-.5)));
 if(weight<.003)return;
 // Lay mineral aggregate on the base, then fracture it into irregular
 // dark-edged blocks by warping a wider stone scan at a different scale.
 vec2 var=vec2(cluster,noise(q*.627+vec2(.191,-.633)*p.y))-.5;
 vec2 st=q*.398+vec2(.181,-.267)*p.y;
 float scan=texture(tiles,vec3(st,12.)).g;
 vec2 bed=mat2(.778,-.628,.628,.778)*q+vec2(.137,-.221)*p.y;
 vec2 blocks=bed*vec2(.167,.227)+var*.124;
 vec3 basalt=texture(tiles,vec3(blocks,24.)).rgb;
 // Blend rock projections on steep slopes. Projecting the contour
 // solely from above would stretch it over the steepest part of a fold.
 float cliff=smoothstep(.047,.368,grade)*(1.-smoothstep(41.,98.,range));
 if(quality>0&&cliff>.01){
  vec2 side=vec2(.175,.228);
  vec3 east=texture(tiles,vec3(p.zy*side+var*.167,24.)).rgb;
  vec3 south=texture(tiles,vec3(p.xy*side-var*.129,24.)).rgb;
  basalt=mix(basalt,mix(south,east,smoothstep(.273,.703,axis.x)),cliff*.87);
 }
 float gravel=texture(tiles,vec3(st*1.516,21.)).g;
 float fleck=clamp(.721*(scan-.5)+.72*(gravel-.5),-.317,.31);
 float stone=clamp(.901+.29*cluster+fleck,.47,1.31);
 vec3 sand=vec3(.669,.547,.397)*(.83+.237*cluster+.846*fleck);
 vec3 granite=mix(vec3(.304,.303,.296),vec3(.618,.544,.437),cluster)*stone;
 float lithic=smoothstep(.259,.736,cluster+.412*(scan-.33));
 granite=mix(granite,basalt*(.913+.627*scan+.263*gravel),.186+.518*lithic);
 if(quality>0&&range<67.){
  float detail=1.-smoothstep(27.,67.,range);
  vec2 planar=texture(fineTiles,vec3(blocks,24.)).rg-.5;
  vec2 grains=texture(fineTiles,vec3(st,12.)).rg-.5;
  vec2 relief=vec2(1.,-1.)*(planar*(1.243*lithic+.226)*rock+grains*.956);
  vec3 gradient=vec3(relief.x,.463*relief.y+.25*relief.x,relief.y);
  n=normalize(n+(gradient-n*dot(n,gradient))*(detail*weight));
 }
 vec3 mineral=mix(sand,granite,rock);
 float band=p.y+.213*(cluster-.5)+.11*fleck;
 float damp=1.-smoothstep(.872,1.59,band);
 float weed=1.-smoothstep(.81,1.23,band+.162*gravel);
 mineral*=mix(vec3(1.),vec3(.406,.529,.441),weed);
 mineral*=1.-.262*damp-.12*wet;
 albedo=mix(albedo,mineral,weight);
 rough=mix(rough,.871-.416*damp-.109*wet,weight);
 shine=mix(shine,.08*damp,weight);
}

// At a seawall only a thin rebound survives. Over sloping terrain the
// displaced surface travels up the beach, leaving patches of broken foam.
// World-space noise ties both ends of a strip to the adjacent source edge.
vec4 shoreWash(vec3 p,vec2 st,bool wall,float range){
 float fade=1.-smoothstep(68.,191.,range);
 if(fade<.005)return vec4(0.);
 float distanceFromEdge=st.x+(p.y-.742)*st.y;
 vec2 drift=time*vec2(.191,-.131);
 float pool=noise(p.xz*.627+drift);
 vec2 phase=vec2(dot(p.xz,vec2(.117,.254)),dot(p.xz,vec2(.337,-.126)))-time*vec2(1.656,1.879);
 float pulse=clamp(.467+dot(sin(phase),vec2(.335,.264))+.271*(pool-.5),0.,1.);
 float foam=noise(p.xz*2.114+vec2(pool,-pool)*2.1-drift*1.94);
 float detail=1.-smoothstep(12.,69.,range);
 float bubble=.5;
 if(quality>0&&detail>.01){
  float fine=noise(p.xz*8.367+drift*4.141+foam*.93);
  float beads=noise(p.xz*21.53-drift*5.92);
  bubble=mix(.5,.614*fine+.386*beads,detail);
 }
 float x=distanceFromEdge+.252*(foam-.5)+.172*(pool-.5)+.079*(bubble-.5);
 float lip=(wall?.096:.141)+pulse*(wall?.246:.462);
 float ridge=1.-smoothstep(.017,.19,abs(x-lip));
 float sheet=1.-smoothstep(.028,lip+.248,x);
 float holes=smoothstep(.317,.669,foam*.364+pool*.249+bubble*.387);
 float weight=(.513*ridge+.524*sheet)*(.083+.917*holes)*(.213+.787*pulse);
 float energy=(wall?.42:.818)*(.744+.386*cloud);
 float shade=wall?.32*(1.-smoothstep(.04,.44,distanceFromEdge)):0.;
 float wash=weight*energy;
 float alpha=wash+shade;
 vec3 tint=mix(vec3(.157,.248,.281),vec3(.714,.836,.839),sqrt(day));
 vec3 c=(tint*wash+vec3(.016,.039,.045)*shade)/max(.001,alpha);
 return vec4(c,clamp(alpha*fade,0.,.864));
}

// A triangular noise cell gives both components of the surface slope
// and its signed height from three corner values. The same field drives
// broad wind patches and the ripples resolved in the compositor.
vec3 windFacet(vec2 p){
 vec2 cell=floor(p+(p.x+p.y)*.3660254);
 vec2 a=p-cell+(cell.x+cell.y)*.2113249;
 vec2 side=a.x>a.y?vec2(1.,0.):vec2(0.,1.);
 vec2 b=a-side+.2113249,c=a-.5773503;
 vec3 w=max(vec3(.0),.5-vec3(dot(a,a),dot(b,b),dot(c,c)));
 vec3 g=w*w*(vec3(hash(cell),hash(cell+side),hash(cell+1.))-.5);
 vec2 gradient=a*g.x+b*g.y+c*g.z;
 return vec3(gradient*3.42,dot(g,w)*11.42);
}

// Deep-water dispersion for a crossing harbour sea. xy is the slope,
// z is signed crest height, w is unresolved surface roughness. The first
// two phases and their amplitudes correspond to the displaced vertex grid.
vec4 harbourChop(vec2 p,float range,float elevation){
 float wind=.71+.438*cloud;
 float footprint=range*.00107/max(.08,abs(elevation));
 float aerial=smoothstep(43.,274.,eye.y);
 float offshore=smoothstep(54.,135.,range);
 if(quality==0){
  // Fast reuses the gradient of one current to bend all four phases.
  vec4 phase=vec4(.117,.337,-.936,2.439)*p.x+vec4(.254,-.126,1.379,1.159)*p.y
            -time*vec4(1.656,1.879,4.044,5.147);
  vec3 current=windFacet(mat2(.067,-.033,.026,.097)*p-time*vec2(.041,.059));
  float shear=.79*current.z;
  phase+=current.yxyx*vec4(7.7,9.3,36.1,-43.2);
  vec4 wave=cos(phase+shear*vec4(1.42,2.14,6.17,9.125));
  wave.zw*=1.-smoothstep(vec2(.73,.38),vec2(4.41,2.78),vec2(footprint));
  vec2 slope=vec2(dot(wave,vec4(.012,.017,-.022,.031)),dot(wave,vec4(.026,-.008,.026,.016)));
  // Once the short waves blur together, keep the slopes of the
  // larger gusts to avoid parallel ripples at the horizon.
  slope+=current.xy*(.863*smoothstep(.094,1.26,footprint));
  float gain=(1.-.77*aerial)*(1.-smoothstep(3.,16.,footprint));
  return vec4(-wind*slope,dot(wave,vec4(.214,.187,.136,.096)),.67*shear+.18*wave.z+.129*wave.w)*gain;
 }
 // The long waves spread into irregular packets as wind and current
 // vary across the harbour. The near mesh uses unwarped swell phases.
 vec2 flow=vec2(noise(p*.031+time*vec2(.052,-.014)),
                noise(p*.044-time*vec2(.024,.068)))-.5;
 vec2 q=p+flow*(8.4*offshore);
 const vec4 kx=vec4(.117,.337,-.536,1.036);
 const vec4 kz=vec4(.254,-.126,.671,.592);
 vec4 phase=kx*q.x+kz*q.y-time*vec4(1.656,1.879,2.902,3.421);
 phase.zw+=flow*5.16;
 vec4 crest=sin(phase);
 vec4 amplitude=vec4(.087,.049,.036,.024)*wind*(.849+flow.xyyx*vec4(.82,-.94,.72,-.65));
 vec4 fade=1.-smoothstep(vec4(3.21,2.89,1.58,.89),vec4(16.,13.,6.15,4.42),vec4(footprint));
 vec4 swell=amplitude*fade*cos(phase)*(1.+.263*crest);
 vec2 slope=-vec2(dot(swell,kx),dot(swell,kz));
 float height=dot(crest,fade*vec4(.29,.181,.227,.162));
 float grain=0.;
 if(footprint<3.12){
  // Shorter waves refract around the larger crests. Their directions
  // are deliberately incommensurate to avoid a regular interference grid.
  q+=vec2(crest.x+.46*crest.y,crest.z-.62*crest.w)*.764;
  const vec4 a=vec4(1.723,-1.537,3.169,1.31);
  const vec4 b=vec4(1.418,2.802,-2.16,6.382);
  vec4 ripple=q.x*a+q.y*b-time*vec4(4.679,5.599,6.133,7.994);
  vec4 chop=cos(ripple);
  vec4 shortFade=1.-smoothstep(vec4(.413,.236,.22,.11),vec4(3.12,2.15,1.42,.72),vec4(footprint));
  vec4 shortWave=vec4(.0131,.0093,.0069,.0038)*wind*shortFade*chop;
  slope-=vec2(dot(shortWave,a),dot(shortWave,b));
  height+=dot(shortFade*chop,vec4(.092,.074,.061,.053));
  if(quality>0&&footprint<.745){
   vec2 drift=time*vec2(.376,.701);
   float small=1.-smoothstep(.085,.745,footprint);
   vec2 detail=vec2(noise(q*3.94-drift),noise(q*5.19+drift.yx))-.5;
   slope+=detail*(.124*wind*small);
   grain=dot(detail,vec2(.507,.61))*small;
  }
 }
 if(quality>0&&offshore>.0){
  // Resolve short crosswind ripples into a broader lobe at low angles.
  // Never leave an isolated pair of periodic waves on the distant sea.
  vec2 drift=vec2(.143,-.081)*time;
  vec2 ripple=vec2(noise(q*.367-drift),noise(q*.491+drift.yx))-.5;
  float strength=offshore*(1.-smoothstep(6.,21.,footprint));
  slope+=ripple*(.097*strength);
  grain+=dot(ripple,vec2(.317,.223))*strength;
 }
 return vec4(slope*(1.-.73*aerial),height*(1.-.63*aerial),grain*(1.-.71*aerial));
}

vec3 harbourColour(vec3 p,vec3 toEye,float range,vec3 sunDirection,float visibility){
 vec4 chop=harbourChop(p.xz,range,toEye.y);
 vec3 n=normalize(vec3(chop.x,1.,chop.y));
 vec3 r=reflect(-toEye,n);
 float facing=clamp(dot(n,toEye),.0,1.);
 float grazing=pow(1.-facing,4.);
 vec3 skyLight=quality>0?sky(r):airColor();
 vec3 body=mix(vec3(.015,.052,.081),vec3(.046,.241,.247),day);
 body*=.88+.29*chop.z+.34*chop.w;
 float view=.133+.489*grazing;
 vec3 colour=mix(body,skyLight,view);
 // Surface facets turned away from the sky show the deeper water.
 float exposed=smoothstep(-.116,.068,r.y);
 colour*=.793+.207*exposed;
 float scatter=smoothstep(.466,.819,chop.z+chop.w*.53);
 colour+=vec3(.025,.056,.055)*scatter*(.51+.63*day);
 float alignment=clamp(dot(sunDirection,r),0.,1.);
 float glare=exp2((alignment-1.)*1291.)+.18*exp2((alignment-1.)*111.);
 vec3 sunTint=weather==4?vec3(1.,.643,.302):vec3(1.,.935,.795);
 colour+=sunTint*glare*(weather==4?1.197:1.518*day*day)*(1.-.918*cloud);
 if(quality>0&&eye.y>32.){
  // Patches of sheltered water between gusts are perceptible from
  // towers even when the small waves cover less than a screen pixel.
  vec2 drift=time*vec2(.0071,-.0024);
  vec2 axis=mat2(.921,.39,-.39,.921)*p.xz;
  float gust=noise(axis*vec2(.0064,.0166)-drift);
  float streak=noise(axis*vec2(.0217,.131)+gust*.83-drift*2.7);
  float aerial=smoothstep(32.,193.,eye.y);
  float energy=.211*(gust-.5)+.172*(streak-.5)+.162*chop.w;
  colour*=1.+aerial*energy;
 }
 colour*=visibility;
 float density=weather==1?.000219:weather==3?.00101:.000526;
 return mix(colour,airColor(),1.-exp(-range*density));
}

// The Star Ferry's timber and enamel are addressed in metres on the
// moving hull. Filter the grain, countersinks and perforations in object
// space so a distant row does not crawl through the aisle shot.
float starFastener(vec2 p,float radius,float pixel,float seed){
 vec2 q=p/radius;
 float r=length(q),aa=pixel/radius;
 if(r>1.3+aa)return 0.;
 float t=seed*19.17;
 float slot=abs(dot(q,vec2(cos(t),sin(t))));
 float edge=1.-smoothstep(.88-aa*.29,1.+aa*.51,r);
 float rim=smoothstep(.57,.84,r);
 float turn=dot(q,vec2(.437,-.71));
 float relief=.294+.113*turn+rim*(.17+.54*turn);
 float cut=1.-smoothstep(.057,.104+aa*.39,slot);
 relief*=1.-.91*cut*(1.-smoothstep(.51,.81,r));
 return edge*(relief-.093-.27*smoothstep(.853,.97,r));
}
float starPerforations(vec2 p,float radius,float count,float pixel){
 float turn=mod(atan(p.x,p.y+.0000001)+.6283185,1.256637)-.6283185;
 vec2 wedge=length(p)*vec2(abs(sin(turn)),cos(turn));
 vec2 a=vec2(0.,radius),edge=vec2(.2591,-.6434)*radius;
 float t=clamp(dot(wedge-a,edge)/dot(edge,edge),0.,1.);
 vec2 q=wedge-(a+edge*floor(t*count+.5)/count);
 return 1.-smoothstep(.00129-pixel*.47,.00193+pixel*.58,length(q));
}
// Project the reflected direction onto the two real banks of fluorescent
// tubes. This keeps the long glances of a narrow source on glossy planks
// when the tube itself is outside the camera frustum.
vec3 starLights(vec3 p,vec3 ray,float rough,float cosine){
 bool upper=p.y>4.33;
 float height=upper?6.983:4.083;
 float t=clamp((height-p.y)/max(.001,ray.y),0.,15.);
 vec3 hit=p+t*ray;
 vec2 lamp=vec2(abs(abs(hit.x)-(upper?1.813:2.431)),abs(mod(hit.z+11.31,2.8275)-1.41375));
 float blur=.036+(.034+.41*rough)*rough*t;
 float band=1.-smoothstep(.656-blur,.706+blur,lamp.y);
 float strip=1.-smoothstep(.016,.052+blur,lamp.x);
 strip*=band*smoothstep(.04,.29,ray.y)*(1.-smoothstep(10.47,11.43,abs(hit.z)));
 vec3 light=upper?vec3(.887,.949,1.):vec3(1.,.809,.519);
 vec3 returnLight=light*(strip*6.747/(1.+6.68*blur)+.137*smoothstep(.02,.64,ray.y));
 float x=upper?4.12:4.215;
 float side=max(.0,(x-sign(ray.x)*p.x)/max(.001,abs(ray.x)));
 vec3 window=p+ray*side;
 float h=window.y-(upper?4.42:1.65);
 float opening=smoothstep(.749,1.06,h)*(1.-smoothstep(1.86,2.258,h));
 opening*=1.-smoothstep(10.051,11.36,abs(window.z));
 returnLight+=mix(vec3(.157,.261,.421),vec3(.74,.874,.91),day)*opening;
 float grazing=pow(max(0.,1.-cosine),3.);
 return returnLight*(.036+.391*grazing)*(1.-rough);
}
vec3 starFinish(int material,vec2 st,float code,vec3 p,mat3 axes,vec3 view,
                inout vec3 n,inout vec3 colour,inout float rough,inout float emit){
 vec2 pixel=max(fwidth(st),vec2(.000024));
 float span=max(pixel.x,pixel.y);
 float micro=1.-smoothstep(.00087,.0043,span);
 float nearWork=1.-smoothstep(.009,.051,span);
 vec3 extra=vec3(0.);
 emit=.047;
 if(material==137){
  bool floorBoard=code<-.5;
  float blank=fract(code),wear=0.;
  vec2 q=code>4.?st.yx:st;
  if(floorBoard){
   // Planks run for several metres. A soft caulk line replaces open
   // subpixel gaps. The two sides of the stairway use the same origin.
   bool top=code< -1.5;
   float pitch=top?.108:.137;
   float plank=top?1.536:3.366;
   float row=floor(st.x/pitch);
   float offset=hash(vec2(row,94.82));
   vec2 len=vec2(plank,pitch);
   vec2 address=st.yx/len+vec2(offset,0.);
   blank=hash(floor(address)+vec2(43.,97.));
   vec2 edge=min(fract(address),1.-fract(address))*len;
   vec2 cut=vec2(.00164,.00193);
   vec2 contact=1.-smoothstep(-pixel.yx*.421,cut+pixel.yx*.514,edge);
   contact*=cut/(cut+pixel.yx*.601);
   float seam=max(contact.x,contact.y);
   wear=1.-smoothstep(.61,1.91,abs(st.x));
   colour*=.812+.278*blank+.064*wear;
   colour*=1.-.776*seam;
   // A narrow weathered stripe directly under the scupper and a
   // quieter rub mark following the central line of foot traffic.
   float side=smoothstep(3.683,4.102,abs(st.x));
   colour*=1.-side*.264;
   float path=noise(st*vec2(4.23,1.08));
   wear*=smoothstep(.096,.867,path);
   if(micro>.0){
    vec2 pin=edge-vec2(.021,.0172);
    extra+=vec3(.094,.082,.062)*micro*starFastener(pin,.0036,span,blank);
   }
   q=st.yx;
  }else if(code<1.&&micro>.0&&abs(n.y)>.73){
   // Countersunk slotted heads at each bearer. Their marks stay fixed
   // as the slats pass from the water side into the camera's foreground.
   vec2 pin=vec2(abs(st.x)-.623,st.y);
   extra+=vec3(.353,.253,.122)*micro*starFastener(pin,.0053,span,blank+st.x*.077);
  }
  // The cut of the board bends gently around small knots. Keep the
  // annual rings and the darker pores in this same warped coordinate.
  float bend=0.,knot=0.;
  if(quality>0&&nearWork>.0){
   vec2 knotUV=q*vec2(.814,4.76)+blank*vec2(101.,57.);
   vec2 centre=vec2(.19,.21)+.61*vec2(hash(floor(knotUV)+12.),
                                        hash(floor(knotUV)+76.));
   vec2 delta=(fract(knotUV)-centre)*vec2(10.24,7.39);
   float hollow=dot(delta,delta);
   float curl=1.-smoothstep(.0,1.42,hollow);
   bend=delta.y*curl*.022;
   knot=(1.-smoothstep(.013,.18,hollow))*(.476-.151*cos(91.*hollow));
  }
  q+=vec2(7.86,2.19)*blank;
  float flow=noise(q*vec2(1.417,8.35));
  float w=q.y+bend+.0164*flow+.0049*noise(q*vec2(3.43,19.71));
  float fibre=noise(vec2(q.x*4.116,w*77.39));
  float grain=0.,pores=.5,scratch=0.;
  if(quality>0&&nearWork>.0){
   float band=w*87.04+flow*.67+fibre*.418;
   float ring=sin(band*6.283185);
   grain=(ring+.34*sin(band*12.56637))*(1.-smoothstep(.0018,.0091,floorBoard?pixel.x:pixel.y));
   float warp=w+.00167*noise(vec2(q.x*11.3,w*213.))+.000487*ring;
   pores=noise(vec2(q.x*21.31,warp*412.+q.x*3.991));
   if(micro>.0){
    float fleck=noise(vec2(q.x*104.67+warp*33.81,warp*1015.+q.x*12.61));
    pores=mix(pores,fleck,.337);
    float nick=noise(q*vec2(29.3,804.4)+vec2(-q.y*3.1,q.x*35.2+ring*.196));
    scratch=smoothstep(.821,.977,nick)*micro;
    pores-=.347*smoothstep(.721,.888,fleck);
   }
  }
  float variation=.268*(flow-.5)+.252*(fibre-.5)*nearWork+.103*grain+.459*(pores-.5)*micro;
  colour*=1.+variation-knot*nearWork;
  colour+=vec3(.127,.083,.045)*scratch;
  rough=(floorBoard?.343:.222)+.076*(flow-.44)+.116*(pores-.518)*micro-.04*wear+.247*scratch;
  if(quality>0){
   // A sealed finish has relief in the varnish, much less than raw wood.
   vec3 tangent=floorBoard?axes[0]:code>=2.&&code<3.?axes[1]:axes[2];
   float ridge=(grain*.009+.023*micro*(pores-.5)+.014*(fibre-.5))*nearWork;
   n=normalize(n+(tangent-n*dot(n,tangent))*ridge);
  }
 }else if(material==138){
  vec2 edge=vec2(.2175,.204)-abs(st);
  float inset=min(edge.x,edge.y);
  float pattern=0.;
  if(quality>0&&micro>.0&&dot(st,st)<.0144)
   pattern=max(starPerforations(st,.103,9.,span),starPerforations(st,.079,7.,span));
  float age=noise(st*19.+code*13.);
  colour*=.931+.096*age-.228*(1.-smoothstep(.0,.004,inset))-.841*pattern*micro;
  if(micro>.0){
   vec2 pin=abs(st)-vec2(.199,.185);
   extra+=vec3(.353,.286,.182)*micro*starFastener(pin,.0048,span,code);
  }
  rough=.305+.106*age+.373*pattern;
 }else if(code<-.5){
  // The rolled handrail picks up a narrow dark return from the sill
  // with a broader, cooler band above the horizon.
  vec3 ray=transpose(axes)*reflect(-view,n);
  float wear=noise(st*vec2(208.,1.35));
  vec3 horizon=mix(vec3(.214,.196,.146),vec3(.649,.691,.747),smoothstep(-.156,.116,ray.y));
  float strip=1.-smoothstep(.022,.151,abs(ray.y-.546));
  colour*=.25+.68*horizon+.073*wear;
  extra+=horizon*(.092+.274*strip);
  rough=.174+.117*wear;
  emit=.069;
 }else{
  float wear=noise(st*6.126);
  colour*=.955+.079*wear;
  if(quality>0&&nearWork>.0){
   float paint=noise(st*244.);
   colour*=1.+.081*micro*(paint-.5);
  }
  rough=.316+.162*wear;
  emit=code;
 }
 if(quality>0&&nearWork>.0){
  vec3 ray=transpose(axes)*reflect(-view,n);
  extra+=starLights(p,ray,rough,max(0.,dot(n,view)))*nearWork;
 }
 return extra;
}

// Metric UVs are attached to a moving vessel. Grain, fabric and diamond
// tread stay registered to the fittings even while a crossing accelerates.
void marineFinish(int material,vec2 st,vec3 normal,vec3 view,
                  inout vec3 colour,inout float roughness){
 vec2 pixel=fwidth(st);
 float span=max(pixel.x,pixel.y);
 float detail=1.-smoothstep(.012,.065,span);
 if(material==132){
  float fibre=noise(st*vec2(8.7,.98));
  float line=noise(st*vec2(48.,2.34)+vec2(3.21*fibre,0.));
  float grain=sin(st.x*199.+7.41*fibre+line*4.68);
  float pores=1.-smoothstep(.005,.022,pixel.x);
  float variation=(line-.5)*.136+(fibre-.5)*.208;
  colour*=1.+variation+grain*pores*.054;
  roughness=.387+fibre*.141+.068*line;
 }else if(material==133){
  float clouded=noise(st*18.77);
  float weave=0.;
  if(quality>0&&span<.013){
   vec2 thread=vec2(st.x+st.y*.413,st.y-st.x*.377);
   vec2 yarn=sin(thread*1247.);
   weave=yarn.x*yarn.y*(1.-smoothstep(.0016,.008,span));
  }
  float rim=1.-clamp(dot(view,normal),.0,1.);
  colour*=.931+.124*clouded+.11*weave+.18*rim;
  colour+=vec3(.034,.041,.046)*rim*rim;
  roughness=.829+.098*clouded;
 }else{
  // Raised lozenges in alternating rows of rolled aluminium treadplate.
  vec2 pitch=st*vec2(14.8,28.6);
  float alternate=mod(floor(pitch.y),2.);
  vec2 q=fract(pitch+vec2(.5*alternate,0.))-.5;
  float facet=q.y+q.x*.63*(alternate*2.-1.);
  float r=abs(facet)+abs(q.x)*.333;
  float ridge=1.-smoothstep(.119,.186,r);
  colour*=.89+detail*ridge*(.247-.281*sign(facet))+.159*noise(st*28.);
  roughness=.548-detail*ridge*.27;
 }
}
vec4 saloonPane(vec3 tint,vec3 normal,vec3 view,vec3 beads){
 float angle=dot(normal,view);
 float edge=pow(max(0.,1.-abs(angle)),3.);
 vec3 ray=reflect(-view,normal);
 ray.xz+=beads.xy*.08;
 vec3 glint=mix(tint,airColor(),.38+edge*.46);
 if(quality>0)glint=mix(glint,sky(normalize(ray)),.32*max(.0,ray.y));
 float alpha=.242+.304*day+.224*edge;
 if(angle<.0){
  // Passengers look through the clear face of the tint. A faint
  // overhead strip glances off the pane at grazing angles.
  float strip=smoothstep(.957,.994,sin(ray.y*25.+ray.z))*smoothstep(.12,.53,ray.y);
  glint=tint+vec3(.75,.843,.862)*strip;
  alpha=.047+.198*edge+.056*strip;
 }
 return vec4(glint+vec3(.344,.517,.59)*beads.z,min(.794,alpha+beads.z*.341));
}
