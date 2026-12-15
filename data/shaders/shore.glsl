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
